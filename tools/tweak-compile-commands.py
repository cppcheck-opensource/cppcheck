#!/usr/bin/env python3
#
# Tweaks a compile_commands.json file: for every build command that has a
# --sysroot or -isysroot argument, the sysroot-relative include paths are
# spelled out explicitly and the --sysroot/-isysroot arguments are then
# removed. Like gcc, the last -isysroot is used if there is one, otherwise
# the last --sysroot. This is useful since a compiler resolves these paths
# relative to the sysroot internally, but a tool consuming
# compile_commands.json (such as Cppcheck) does not.
#
#  * -I and -isystem paths that start with '=' or '$SYSROOT' get that prefix
#    replaced with the sysroot (like gcc does).
#  * The default system include directory of the sysroot (SYSROOT/usr/include)
#    is added as an -isystem argument, unless the command has -nostdinc (then
#    gcc does not search the system include directories).
#
# Other -I and -isystem paths are not changed; like gcc, they are not
# relative to the sysroot.
#
# Example:
#   --sysroot /a/b -isystem /opt/x -I=/usr/include/foo
#   =>
#   -isystem /opt/x -I/a/b/usr/include/foo -isystem /a/b/usr/include
#
# Optionally, --isystem-to-i converts -isystem arguments to -I, which can be
# useful since Cppcheck otherwise treats -isystem headers as "system"
# headers and skips some checks in them. Paths whose folder name matches one
# of the --exclude-folder values are left as -isystem. For example, with
# --isystem-to-i --exclude-folder lib1:
#   -isystem /opt/x -isystem /path/lib1/include
#   =>
#   -I /opt/x -isystem /path/lib1/include
#
# Optionally, --remove-include-path removes -I arguments whose path contains
# the given path. For example, with --remove-include-path /path/lib1:
#   -I /opt/x -I /path/lib1/include
#   =>
#   -I /opt/x
#
# Usage:
#   tools/tweak-compile-commands.py compile_commands.json -o out.json
#   tools/tweak-compile-commands.py -i compile_commands.json
#   tools/tweak-compile-commands.py -i compile_commands.json --isystem-to-i --exclude-folder lib1
#   tools/tweak-compile-commands.py -i compile_commands.json --remove-include-path /path/lib1
#
# With neither -o nor -i, the result is written to stdout.

import argparse
import json
import shlex
import sys


def sysroot_option(tokens, i):
    """If tokens[i] is a --sysroot or -isysroot option, return
    (option name, value, number of tokens), otherwise None."""
    tok = tokens[i]
    for opt in ('--sysroot', '-isysroot'):
        if tok == opt:
            if i + 1 < len(tokens):
                return (opt, tokens[i + 1], 2)
            return None
        if opt == '--sysroot' and tok.startswith('--sysroot='):
            return (opt, tok[len('--sysroot='):], 1)
        if opt == '-isysroot' and tok.startswith('-isysroot'):
            return (opt, tok[len('-isysroot'):], 1)
    return None


def find_sysroot(tokens):
    """Return the sysroot that gcc uses for header files: the last -isysroot
    if there is one, otherwise the last --sysroot."""
    found = {}
    i = 0
    while i < len(tokens):
        opt = sysroot_option(tokens, i)
        if opt is None:
            i += 1
            continue
        found[opt[0]] = opt[1]
        i += opt[2]
    return found.get('-isysroot', found.get('--sysroot'))


def join_sysroot(sysroot, path):
    return sysroot.rstrip('/') + '/' + path.lstrip('/')


def sysroot_relative_path(path):
    """If path is explicitly sysroot-relative ('=dir' or '$SYSROOT/dir'), return
    the part after the prefix, otherwise None."""
    if path.startswith('='):
        return path[1:]
    if path.startswith('$SYSROOT'):
        return path[len('$SYSROOT'):]
    return None


def resolve_sysroot_prefix(path, sysroot):
    rel = sysroot_relative_path(path)
    if rel is None:
        return path
    return join_sysroot(sysroot, rel)


def is_include_option(tok):
    return tok.startswith('-I') or tok.startswith('-isystem')


def resolve_sysroot_include_prefixes(tokens, sysroot):
    """Replace '=' / '$SYSROOT' prefixes of -I and -isystem paths with sysroot."""
    result = []
    i = 0
    n = len(tokens)
    while i < n:
        tok = tokens[i]
        if tok in ('-I', '-isystem') and i + 1 < n:
            result.append(tok)
            result.append(resolve_sysroot_prefix(tokens[i + 1], sysroot))
            i += 2
            continue
        for opt in ('-isystem', '-I'):
            if tok.startswith(opt) and tok != opt:
                tok = opt + resolve_sysroot_prefix(tok[len(opt):], sysroot)
                break
        result.append(tok)
        i += 1
    return result


def add_sysroot_default_include(tokens, sysroot):
    """Add '-isystem SYSROOT/usr/include' after the last include option (gcc
    searches the system include directories after all -I/-isystem
    directories). If there is no include option it is added where the
    --sysroot argument is."""
    path = join_sysroot(sysroot, '/usr/include')
    for i, tok in enumerate(tokens):
        if tok in ('-I', '-isystem') and i + 1 < len(tokens) and tokens[i + 1] == path:
            return tokens
        if tok in ('-I' + path, '-isystem' + path):
            return tokens
    pos = None
    sysroot_pos = len(tokens)
    i = 0
    n = len(tokens)
    while i < n:
        tok = tokens[i]
        if tok in ('-I', '-isystem') and i + 1 < n:
            pos = i + 2
            i += 2
            continue
        if is_include_option(tok):
            pos = i + 1
        elif sysroot_option(tokens, i) is not None:
            sysroot_pos = min(sysroot_pos, i)
        i += 1
    if pos is None:
        pos = sysroot_pos
    return tokens[:pos] + ['-isystem', path] + tokens[pos:]


def remove_sysroot_arg(tokens):
    result = []
    i = 0
    while i < len(tokens):
        opt = sysroot_option(tokens, i)
        if opt is None:
            result.append(tokens[i])
            i += 1
        else:
            i += opt[2]
    return result


def is_excluded(path, exclude_folders):
    parts = path.replace('\\', '/').split('/')
    return any(part in exclude_folders for part in parts if part)


def convert_isystem_to_i(tokens, exclude_folders):
    result = []
    i = 0
    n = len(tokens)
    while i < n:
        tok = tokens[i]
        if tok == '-isystem' and i + 1 < n:
            path = tokens[i + 1]
            result.append(tok if is_excluded(path, exclude_folders) else '-I')
            result.append(path)
            i += 2
            continue
        if tok.startswith('-isystem') and tok != '-isystem':
            path = tok[len('-isystem'):]
            result.append(tok if is_excluded(path, exclude_folders) else '-I' + path)
            i += 1
            continue
        result.append(tok)
        i += 1
    return result


def matches_remove_path(path, remove_paths):
    normalized = path.replace('\\', '/')
    return any(remove_path.replace('\\', '/') in normalized for remove_path in remove_paths)


def remove_include_paths(tokens, remove_paths):
    result = []
    i = 0
    n = len(tokens)
    while i < n:
        tok = tokens[i]
        if tok == '-I' and i + 1 < n:
            path = tokens[i + 1]
            if matches_remove_path(path, remove_paths):
                i += 2
                continue
            result.append(tok)
            result.append(path)
            i += 2
            continue
        if tok.startswith('-I') and tok != '-I':
            path = tok[len('-I'):]
            if matches_remove_path(path, remove_paths):
                i += 1
                continue
            result.append(tok)
            i += 1
            continue
        result.append(tok)
        i += 1
    return result


def tweak_entry(entry, isystem_to_i, exclude_folders, remove_include_path):
    if 'command' in entry:
        tokens = shlex.split(entry['command'])
    elif 'arguments' in entry:
        tokens = entry['arguments']
    else:
        return False

    changed = False

    sysroot = find_sysroot(tokens)
    if sysroot is not None:
        tokens = resolve_sysroot_include_prefixes(tokens, sysroot)
        if '-nostdinc' not in tokens:
            tokens = add_sysroot_default_include(tokens, sysroot)
        tokens = remove_sysroot_arg(tokens)
        changed = True

    if isystem_to_i:
        new_tokens = convert_isystem_to_i(tokens, exclude_folders)
        if new_tokens != tokens:
            tokens = new_tokens
            changed = True

    if remove_include_path:
        new_tokens = remove_include_paths(tokens, remove_include_path)
        if new_tokens != tokens:
            tokens = new_tokens
            changed = True

    if not changed:
        return False

    if 'command' in entry:
        entry['command'] = shlex.join(tokens)
    else:
        entry['arguments'] = tokens
    return True


def main():
    parser = argparse.ArgumentParser(
        description='Tweak --sysroot, -isystem and -I arguments of build commands in a compile_commands.json file.')
    parser.add_argument('compile_commands', help='path to the compile_commands.json file to read')
    group = parser.add_mutually_exclusive_group()
    group.add_argument('-o', '--output', help='write the result to this file instead of stdout')
    group.add_argument('-i', '--in-place', action='store_true', help='overwrite the input file with the result')
    parser.add_argument('--isystem-to-i', action='store_true',
                         help='convert -isystem arguments to -I (except excluded folders)')
    parser.add_argument('--exclude-folder', action='append', default=[], metavar='FOLDER',
                         help='folder name to keep as -isystem when using --isystem-to-i; can be given multiple times')
    parser.add_argument('--remove-include-path', action='append', default=[], metavar='PATH',
                         help='remove -I arguments whose path contains PATH; can be given multiple times')
    args = parser.parse_args()

    with open(args.compile_commands, encoding='utf-8') as f:
        entries = json.load(f)

    changed = 0
    for entry in entries:
        if tweak_entry(entry, args.isystem_to_i, args.exclude_folder, args.remove_include_path):
            changed += 1

    out = json.dumps(entries, indent=2) + '\n'

    if args.in_place:
        with open(args.compile_commands, 'w', encoding='utf-8') as f:
            f.write(out)
    elif args.output:
        with open(args.output, 'w', encoding='utf-8') as f:
            f.write(out)
    else:
        sys.stdout.write(out)

    print('tweaked {} of {} entries'.format(changed, len(entries)), file=sys.stderr)


if __name__ == '__main__':
    main()
