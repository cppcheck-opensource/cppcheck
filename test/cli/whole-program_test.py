import glob
import os
import pytest
import json
import shutil
from testutils import cppcheck
import xml.etree.ElementTree as ET

__script_dir = os.path.dirname(os.path.abspath(__file__))

# TODO: use dedicated addon
# TODO: test CheckNullPointer
# TODO: test CheckUninitVar
# TODO: test CheckBufferOverrun


def __create_compile_commands(dir, entries):
    j = []
    for e in entries:
        f = os.path.basename(e)
        obj = {
            'directory': os.path.dirname(os.path.abspath(e)),
            'command': 'gcc -c {}'.format(f),
            'file': f
        }
        j.append(obj)
    compile_commands = os.path.join(dir, 'compile_commmands.json')
    with open(compile_commands, 'wt') as f:
        f.write(json.dumps(j))
    return compile_commands


def test_addon_suppress_inline():
    args = [
        '-q',
        '--addon=misra',
        '--template=simple',
        '--enable=information,style',
        '--inline-suppr',
        '--error-exitcode=1',
        'whole-program/whole1.c',
        'whole-program/whole2.c'
    ]
    ret, stdout, stderr = cppcheck(args, cwd=__script_dir)
    lines = stderr.splitlines()
    assert lines == []
    assert stdout == ''
    assert ret == 0, stdout


def test_addon_suppress_inline_project(tmpdir):
    compile_db = __create_compile_commands(tmpdir, [
        os.path.join(__script_dir, 'whole-program', 'whole1.c'),
        os.path.join(__script_dir, 'whole-program', 'whole2.c')
    ])

    args = [
        '-q',
        '--addon=misra',
        '--template=simple',
        '--enable=information,style',
        '--inline-suppr',
        '--error-exitcode=1',
        '--project={}'.format(compile_db)
    ]
    ret, stdout, stderr = cppcheck(args, cwd=__script_dir)
    lines = stderr.splitlines()
    assert lines == []
    assert stdout == ''
    assert ret == 0, stdout


# TODO: remove overrides when this is fully working
def __test_suppress_inline(extra_args):
    args = [
        '-q',
        '--template=simple',
        '--enable=information,style',
        '--inline-suppr',
        '--error-exitcode=1',
        'whole-program/odr1.cpp',
        'whole-program/odr2.cpp'
    ]

    args += extra_args

    ret, stdout, stderr = cppcheck(args, cwd=__script_dir)
    lines = stderr.splitlines()
    assert lines == []
    assert stdout == ''
    assert ret == 0, stdout


def test_suppress_inline():
    __test_suppress_inline(['-j1', '--no-cppcheck-build-dir'])


@pytest.mark.xfail(strict=True)
def test_suppress_inline_j():
    __test_suppress_inline(['-j2', '--no-cppcheck-build-dir'])


def test_suppress_inline_builddir(tmp_path):
    build_dir = tmp_path / 'b1'
    os.mkdir(build_dir)
    __test_suppress_inline(['--cppcheck-build-dir={}'.format(build_dir), '-j1'])


def test_suppress_inline_builddir_cached(tmp_path):
    build_dir = tmp_path / 'b1'
    os.mkdir(build_dir)
    __test_suppress_inline(['--cppcheck-build-dir={}'.format(build_dir), '-j1'])
    __test_suppress_inline(['--cppcheck-build-dir={}'.format(build_dir), '-j1'])


def test_suppress_inline_builddir_j(tmp_path):
    build_dir = tmp_path / 'b1'
    os.mkdir(build_dir)
    __test_suppress_inline(['--cppcheck-build-dir={}'.format(build_dir), '-j2'])


def test_inline_suppr_builddir_j_cached(tmp_path):
    build_dir = tmp_path / 'b1'
    os.mkdir(build_dir)
    __test_suppress_inline(['--cppcheck-build-dir={}'.format(build_dir), '-j2'])
    __test_suppress_inline(['--cppcheck-build-dir={}'.format(build_dir), '-j2'])


# TODO: remove overrides when it is fully working
def __test_suppress_inline_project(tmp_path, extra_args):
    compile_db = __create_compile_commands(str(tmp_path), [
        os.path.join(__script_dir, 'whole-program', 'odr1.cpp'),
        os.path.join(__script_dir, 'whole-program', 'odr2.cpp')
    ])

    args = [
        '-q',
        '--template=simple',
        '--enable=information,style',
        '--inline-suppr',
        '--error-exitcode=1',
        '--project={}'.format(compile_db)
    ]

    args += extra_args

    ret, stdout, stderr = cppcheck(args, cwd=__script_dir)
    lines = stderr.splitlines()
    assert lines == []
    assert stdout == ''
    assert ret == 0, stdout



def test_suppress_inline_project(tmp_path):
    __test_suppress_inline_project(tmp_path, ['-j1', '--no-cppcheck-build-dir'])


@pytest.mark.xfail(strict=True)
def test_suppress_inline_project_j(tmp_path):
    __test_suppress_inline_project(tmp_path, ['-j2', '--no-cppcheck-build-dir'])


def test_suppress_inline_project_builddir(tmp_path):
    build_dir = tmp_path / 'b1'
    os.mkdir(build_dir)
    __test_suppress_inline_project(tmp_path, ['--cppcheck-build-dir={}'.format(build_dir), '-j1'])


def test_suppress_inline_project_builddir_cached(tmp_path):
    build_dir = tmp_path / 'b1'
    os.mkdir(build_dir)
    __test_suppress_inline_project(tmp_path, ['--cppcheck-build-dir={}'.format(build_dir), '-j1'])
    __test_suppress_inline_project(tmp_path, ['--cppcheck-build-dir={}'.format(build_dir), '-j1'])


def test_suppress_inline_project_builddir_j(tmp_path):
    build_dir = tmp_path / 'b1'
    os.mkdir(build_dir)
    __test_suppress_inline_project(tmp_path, ['--cppcheck-build-dir={}'.format(build_dir), '-j2'])


def test_suppress_inline_project_builddir_j_cached(tmp_path):
    build_dir = tmp_path / 'b1'
    os.mkdir(build_dir)
    __test_suppress_inline_project(tmp_path, ['--cppcheck-build-dir={}'.format(build_dir), '-j2'])
    __test_suppress_inline_project(tmp_path, ['--cppcheck-build-dir={}'.format(build_dir), '-j2'])


@pytest.mark.parametrize("builddir", (False,True))
def test_addon_rerun(tmp_path, builddir):
    """Rerun analysis and ensure that misra CTU works; with and without build dir"""
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={id}',
        'whole-program']
    # do not use the injection because the directory needs to survive runs
    if builddir:
        args.append('--cppcheck-build-dir=' + str(tmp_path))
    else:
        args.append('--no-cppcheck-build-dir')
    _, _, stderr = cppcheck(args, cwd=__script_dir)
    assert 'misra-c2012-5.8' in stderr
    _, _, stderr = cppcheck(args, cwd=__script_dir)
    assert 'misra-c2012-5.8' in stderr

def test_addon_builddir_use_ctuinfo(tmp_path):
    """Test that ctu-info files are used when builddir is used"""
    args = [
        '--cppcheck-build-dir=' + str(tmp_path),
        '--addon=misra',
        '--enable=style',
        '--template={id}',
        'whole-program']
    _, _, stderr = cppcheck(args, cwd=__script_dir)
    assert 'misra-c2012-5.8' in stderr
    with open(tmp_path / 'whole1.a1.ctu-info', 'wt'):
        pass
    with open(tmp_path / 'whole2.a1.ctu-info', 'wt'):
        pass
    _, _, stderr = cppcheck(args, cwd=__script_dir)
    assert 'misra-c2012-5.8' not in stderr


@pytest.mark.parametrize("builddir", (False,True))
def test_addon_no_artifacts(tmp_path, builddir):
    """Test that there are no artifacts left after analysis"""
    shutil.copyfile(os.path.join(__script_dir, 'whole-program', 'whole1.c'), tmp_path / 'whole1.c')
    shutil.copyfile(os.path.join(__script_dir, 'whole-program', 'whole2.c'), tmp_path / 'whole2.c')
    build_dir = str(tmp_path / 'b1')
    os.mkdir(build_dir)
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={id}',
        str(tmp_path)]
    if builddir:
        args.append('--cppcheck-build-dir=' + build_dir)
    _, _, stderr = cppcheck(args, cwd=__script_dir)
    assert 'misra-c2012-5.8' in stderr
    files = []
    for f in glob.glob(str(tmp_path / '*')):
        if os.path.isfile(f):
            files.append(os.path.basename(f))
    files.sort()
    assert ' '.join(files) == 'whole1.c whole2.c'


@pytest.mark.parametrize('sources', [['a.c', 'b.c'], ['b.c', 'a.c']])
def test_addon_misra_2_5_same_name_two_files(tmp_path, sources):
    (tmp_path / 'a.c').write_text('#define M 1\nvoid fa(void);\n')
    (tmp_path / 'b.c').write_text('#define M 2\nextern int gb[M];\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}'] + sources
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert 'a.c:1:misra-c2012-2.5' in stderr.splitlines()
    assert 'b.c:1:misra-c2012-2.5' not in stderr.splitlines()


def test_addon_misra_2_5_source_and_header(tmp_path):
    # a.c and the header it includes both define M, neither is used
    (tmp_path / 'h.h').write_text('#define M 1\n')
    (tmp_path / 'a.c').write_text('#include "h.h"\n#define M 1\nvoid fa(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        'a.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert sorted(l for l in stderr.splitlines() if l.endswith('2.5')) == ['a.c:2:misra-c2012-2.5', 'h.h:1:misra-c2012-2.5']


@pytest.mark.parametrize('option,line', [('-DX', 2), ('-UX', 4)])
def test_addon_misra_2_5_inactive_branch(tmp_path, option, line):
    (tmp_path / 'a.c').write_text('#ifdef X\n#define M 1\n#else\n#define M 2\n#endif\nint f(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        option,
        'a.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert [l for l in stderr.splitlines() if l.endswith('2.5')] == ['a.c:%d:misra-c2012-2.5' % line]


def test_addon_misra_2_5_undef_in_inactive_branch(tmp_path):
    (tmp_path / 'a.c').write_text('#define M 1\n#if 0\n#undef M\n#endif\nvoid fa(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--suppress=misra-c2012-20.5',
        '--template={file}:{line}:{id}',
        'a.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert [l for l in stderr.splitlines() if l.endswith('2.5')] == ['a.c:1:misra-c2012-2.5']


def test_addon_misra_2_5_used_in_other_configuration(tmp_path):
    (tmp_path / 'a.c').write_text('#ifdef X\n#define M 1\nextern int ga[M];\n#endif\n#ifndef X\n#define M 2\n#endif\nvoid fa(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        'a.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert [l for l in stderr.splitlines() if l.endswith('2.5')] == ['a.c:6:misra-c2012-2.5']


def test_addon_misra_2_5_header_in_inactive_branch(tmp_path):
    (tmp_path / 'h.h').write_text('#define M 1\n')
    (tmp_path / 'a.c').write_text('#if 0\n#include "h.h"\n#endif\nvoid fa(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        'a.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert [l for l in stderr.splitlines() if l.endswith('2.5')] == []


def test_addon_misra_2_5_fallback_definition(tmp_path):
    (tmp_path / 'config.h').write_text('#define BUFSIZE 2\n')
    (tmp_path / 'defaults.h').write_text('#ifndef BUFSIZE\n#define BUFSIZE 5\n#endif\n')
    (tmp_path / 'a.c').write_text('#include "config.h"\n#include "defaults.h"\nint x = BUFSIZE;\n')
    (tmp_path / 'b.c').write_text('#include "config.h"\nint b1(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={id}',
        'a.c',
        'b.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert 'internalError' not in stderr
    assert 'misra-c2012-2.5' not in stderr


def test_addon_misra_2_5_header_path_spelling(tmp_path):
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'src').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('#define HM 3\n')
    (tmp_path / 'src' / 'a.c').write_text('#include "h.h"\nint a1(void);\n')
    (tmp_path / 'src' / 'b.c').write_text('#include "../inc/h.h"\nint b1 = HM;\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={id}',
        '-I' + str(tmp_path / 'inc'),
        'src/a.c',
        'src/b.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert 'internalError' not in stderr
    assert 'misra-c2012-2.5' not in stderr


def test_addon_misra_2_5_header_relative_paths(tmp_path):
    # The header paths of the dump are relative to the -rp directory, not to the current one
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'src').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('#define HM 3\n')
    (tmp_path / 'src' / 'a.c').write_text('#include "h.h"\nint a1(void);\n')
    (tmp_path / 'src' / 'b.c').write_text('#include "../inc/h.h"\nint b1 = HM;\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={id}',
        '-I' + str(tmp_path / 'inc'),
        '-rp=' + str(tmp_path),
        'a.c',
        'b.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path / 'src'))
    assert 'internalError' not in stderr
    assert 'misra-c2012-2.5' not in stderr


def test_addon_misra_2_5_header_relative_paths_defined_again(tmp_path):
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'src').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('#define HM 1\n#undef HM\n#define HM 2\n')
    (tmp_path / 'src' / 'a.c').write_text('#include "h.h"\nint a1(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={line}:{id}',
        '-I' + str(tmp_path / 'inc'),
        '-rp=' + str(tmp_path),
        'a.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path / 'src'))
    assert [l for l in stderr.splitlines() if l.endswith('2.5')] == ['3:misra-c2012-2.5']


@pytest.mark.parametrize('suppression,reported', [
    ([], True),
    (['--suppress=misra-c2012-2.5:inc/h.h'], False),
    (['--suppress=misra-c2012-2.5:l/h.h'], True)])
@pytest.mark.parametrize('sources', [['src/a.c', 'src/b.c'], ['src/b.c', 'src/a.c']])
def test_addon_misra_2_5_header_link_spelling(tmp_path, sources, suppression, reported):
    # a.c reaches inc/h.h through the link l, b.c directly: the path through no link is reported, in any file order
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'src').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('#define M 1\n')
    (tmp_path / 'src' / 'a.c').write_text('#include "../l/h.h"\nvoid fa(void);\n')
    (tmp_path / 'src' / 'b.c').write_text('#include "../inc/h.h"\nvoid fb(void);\n')
    try:
        os.symlink('inc', str(tmp_path / 'l'), target_is_directory=True)
    except (OSError, NotImplementedError):
        pytest.skip('symbolic links are not available')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        '--error-exitcode=1'] + suppression + sources
    ret, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert [l for l in stderr.splitlines() if l.endswith('2.5')] == (['%s:1:misra-c2012-2.5' % os.path.join('inc', 'h.h')] if reported else [])
    assert ret == (1 if reported else 0)


@pytest.mark.parametrize('sources', [['a.c', 'b.c'], ['b.c', 'a.c']])
def test_addon_misra_2_5_header_dotdot_spelling(tmp_path, sources):
    # a.c reaches inc/h.h through the absolute -I, b.c through ../inc/h.h: the absolute path is reported, ../inc/h.h does not match it
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'src').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('#define HM 3\n')
    (tmp_path / 'src' / 'a.c').write_text('#include "h.h"\nint a1(void);\n')
    (tmp_path / 'src' / 'b.c').write_text('#include "../inc/h.h"\nint b1(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        '-I' + str(tmp_path / 'inc'),
        '--suppress=misra-c2012-2.5:../inc/h.h'] + sources
    _, _, stderr = cppcheck(args, cwd=str(tmp_path / 'src'))
    lines = [l for l in stderr.splitlines() if l.endswith('2.5')]
    assert len(lines) == 1
    assert os.path.isabs(lines[0])
    assert lines[0].replace('\\', '/').endswith('/inc/h.h:1:misra-c2012-2.5')


@pytest.mark.parametrize('sources', [['p/src/a.c', 'p/src/b.c'], ['p/src/b.c', 'p/src/a.c']])
def test_addon_misra_2_5_header_link_spelling_relative_paths(tmp_path, sources):
    # The header paths of the dump are relative to the -rp directory, not to the current one: no link is counted for them
    (tmp_path / 'p' / 'inc').mkdir(parents=True)
    (tmp_path / 'p' / 'src').mkdir()
    (tmp_path / 'p' / 'inc' / 'h.h').write_text('#define M 1\n')
    (tmp_path / 'p' / 'src' / 'a.c').write_text('#include "../l/h.h"\nvoid fa(void);\n')
    (tmp_path / 'p' / 'src' / 'b.c').write_text('#include "../inc/h.h"\nvoid fb(void);\n')
    try:
        os.symlink('inc', str(tmp_path / 'p' / 'l'), target_is_directory=True)
    except (OSError, NotImplementedError):
        pytest.skip('symbolic links are not available')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        '-rp=p'] + sources
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert [l for l in stderr.splitlines() if l.endswith('2.5')] == ['%s:1:misra-c2012-2.5' % os.path.join('l', 'h.h')]


@pytest.mark.parametrize('sources', [['a.c', 'b.c'], ['b.c', 'a.c']])
def test_addon_misra_2_5_header_relative_paths_first_path_smallest_line(tmp_path, sources):
    # Two headers with the same name that define HM, unused. Their paths in the dump are relative to -rp,
    # so they are not found from src: the first path is reported, not the smallest line
    (tmp_path / 'a').mkdir()
    (tmp_path / 'b').mkdir()
    (tmp_path / 'src').mkdir()
    (tmp_path / 'a' / 'h.h').write_text('\n\n\n\n#define HM 1\n')
    (tmp_path / 'b' / 'h.h').write_text('#define HM 1\n')
    (tmp_path / 'src' / 'a.c').write_text('#include "a/h.h"\nint a1(void);\n')
    (tmp_path / 'src' / 'b.c').write_text('#include "b/h.h"\nint b1(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        '-I' + str(tmp_path),
        '-rp=' + str(tmp_path)] + sources
    _, _, stderr = cppcheck(args, cwd=str(tmp_path / 'src'))
    assert 'internalError' not in stderr
    assert [l for l in stderr.splitlines() if l.endswith('2.5')] == ['%s:5:misra-c2012-2.5' % os.path.join('a', 'h.h')]


def test_addon_misra_2_5_header_rp_shorter_than_include(tmp_path):
    # -rp strips inc/sub: the dump names the active header config.h while the #include writes sub/config.h
    (tmp_path / 'inc' / 'sub').mkdir(parents=True)
    (tmp_path / 'other').mkdir()
    (tmp_path / 'inc' / 'sub' / 'config.h').write_text('#define N1 1\n')
    (tmp_path / 'other' / 'config.h').write_text('#define N2 1\n')
    (tmp_path / 'a.c').write_text('#if 0\n#include "other/config.h"\n#endif\n#include <sub/config.h>\nint f(void);\n')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        '-Iinc',
        '-rp=inc/sub',
        'a.c']
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert [l for l in stderr.splitlines() if l.endswith('2.5')] == ['config.h:1:misra-c2012-2.5']


@pytest.mark.parametrize('sources', [['src/a.c', 'src/b.c'], ['src/b.c', 'src/a.c']])
def test_addon_misra_5_6_header_link_spelling(tmp_path, sources):
    # T is used in a.c, b.c reaches the typedef through the link l
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'src').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('typedef int T;\n')
    (tmp_path / 'src' / 'a.c').write_text('#include "../inc/h.h"\nextern T ta;\n')
    (tmp_path / 'src' / 'b.c').write_text('#include "../l/h.h"\nvoid fb(void);\n')
    try:
        os.symlink('inc', str(tmp_path / 'l'), target_is_directory=True)
    except (OSError, NotImplementedError):
        pytest.skip('symbolic links are not available')
    args = [
        '--addon=misra',
        '--enable=style',
        '--template={file}:{line}:{id}',
        '--error-exitcode=1'] + sources
    ret, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert [l for l in stderr.splitlines() if 'misra-c2012-' in l] == []
    assert ret == 0


@pytest.mark.parametrize('suppression,reported', [
    ([], True),
    (['--suppress=misra-c2012-5.7:inc/other.h', '--error-exitcode=1'], False)])
@pytest.mark.parametrize('sources', [['src/a.c', 'src/b.c', 'src/c.c'], ['src/c.c', 'src/b.c', 'src/a.c']])
def test_addon_misra_unmatched_suppression_header_link_spelling(tmp_path, sources, suppression, reported):
    # The 5.7 of h.h is reported under inc/h.h only, so the inline suppression read through l/h.h matches nothing
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'src').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('// cppcheck-suppress misra-c2012-5.7\nstruct S { int x; };\n')
    (tmp_path / 'inc' / 'other.h').write_text('struct S { long y; };\n')
    (tmp_path / 'src' / 'a.c').write_text('#include "../inc/h.h"\nextern struct S a1;\n')
    (tmp_path / 'src' / 'b.c').write_text('#include "../l/h.h"\nextern struct S b1;\n')
    (tmp_path / 'src' / 'c.c').write_text('#include "../inc/other.h"\nextern struct S c1;\n')
    try:
        os.symlink('inc', str(tmp_path / 'l'), target_is_directory=True)
    except (OSError, NotImplementedError):
        pytest.skip('symbolic links are not available')
    args = [
        '--addon=misra',
        '--enable=information,style',
        '--inline-suppr',
        '--suppress=checkersReport',
        '--template={file}:{line}:{id}'] + suppression + sources
    ret, _, stderr = cppcheck(args, cwd=str(tmp_path))
    expected = ['%s:2:unmatchedSuppression' % os.path.join('l', 'h.h')]
    if reported:
        expected.insert(0, '%s:1:misra-c2012-5.7' % os.path.join('inc', 'other.h'))
    assert stderr.splitlines() == expected
    assert ret == (0 if reported else 1)


@pytest.mark.parametrize('sources', [['src/a.c', 'src/b.c'], ['src/b.c', 'src/a.c']])
def test_addon_misra_unmatched_suppression_link_spelling(tmp_path, sources):
    # The two suppressions matched the false 2.3 and 5.6 of h.h under l/h.h, there is no finding left for them
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'src').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('typedef int T;\n')
    (tmp_path / 'src' / 'a.c').write_text('#include "../inc/h.h"\nextern T ta;\n')
    (tmp_path / 'src' / 'b.c').write_text('#include "../l/h.h"\nvoid fb(void);\n')
    try:
        os.symlink('inc', str(tmp_path / 'l'), target_is_directory=True)
    except (OSError, NotImplementedError):
        pytest.skip('symbolic links are not available')
    args = [
        '--addon=misra',
        '--enable=information,style',
        '--suppress=checkersReport',
        '--suppress=misra-c2012-2.3',
        '--suppress=misra-c2012-5.6',
        '--template={file}:{line}:{id}'] + sources
    _, _, stderr = cppcheck(args, cwd=str(tmp_path))
    assert stderr.splitlines() == ['nofile:0:unmatchedSuppression']


def __test_checkclass(extra_args):
    args = [
        '-q',
        '--template=simple',
        '--enable=information,style',
        '--error-exitcode=1',
        'whole-program/odr1.cpp',
        'whole-program/odr2.cpp',
        'whole-program/odr3.cpp'
    ]

    args += extra_args

    ret, stdout, stderr = cppcheck(args, cwd=__script_dir)
    lines = stderr.splitlines()
    assert lines == [
        "whole-program{}odr1.cpp:6:1: error: The one definition rule is violated, different classes/structs have the same name 'C' [ctuOneDefinitionRuleViolation]".format(os.path.sep)
    ]
    assert stdout == ''
    assert ret == 1, stdout


def test_checkclass():
    __test_checkclass(['-j1'])


@pytest.mark.xfail(strict=True) # TODO: check error
def test_checkclass_j():
    __test_checkclass(['-j2', '--no-cppcheck-build-dir'])


def test_checkclass_builddir(tmpdir):
    build_dir = os.path.join(tmpdir, 'b1')
    os.mkdir(build_dir)
    __test_checkclass(['--cppcheck-build-dir={}'.format(build_dir)])


def test_checkclass_builddir_j(tmpdir):
    build_dir = os.path.join(tmpdir, 'b1')
    os.mkdir(build_dir)
    __test_checkclass(['-j2', '--cppcheck-build-dir={}'.format(build_dir)])


def __test_checkclass_project(tmpdir, extra_args):
    odr_file_1 = os.path.join(__script_dir, 'whole-program', 'odr1.cpp')

    compile_db = __create_compile_commands(tmpdir, [
        odr_file_1,
        os.path.join(__script_dir, 'whole-program', 'odr2.cpp')
    ])

    args = [
        '-q',
        '--template=simple',
        '--enable=information,style',
        '--error-exitcode=1',
        '--project={}'.format(compile_db)
    ]

    args += extra_args

    ret, stdout, stderr = cppcheck(args, cwd=__script_dir)
    lines = stderr.splitlines()
    assert lines == [
        "{}:6:1: error: The one definition rule is violated, different classes/structs have the same name 'C' [ctuOneDefinitionRuleViolation]".format(odr_file_1)
    ]
    assert stdout == ''
    assert ret == 1, stdout


def test_checkclass_project(tmpdir):
    __test_checkclass_project(tmpdir, ['-j1'])


@pytest.mark.xfail(strict=True) # TODO: check error
def test_checkclass_project_j(tmpdir):
    __test_checkclass_project(tmpdir, ['-j2', '--no-cppcheck-build-dir'])


def test_checkclass_project_builddir(tmpdir):
    build_dir = os.path.join(tmpdir, 'b1')
    os.mkdir(build_dir)
    __test_checkclass_project(tmpdir, ['-j1', '--cppcheck-build-dir={}'.format(build_dir)])


def test_checkclass_project_builddir_j(tmpdir):
    build_dir = os.path.join(tmpdir, 'b1')
    os.mkdir(build_dir)
    __test_checkclass_project(tmpdir, ['-j2', '--cppcheck-build-dir={}'.format(build_dir)])

def test_ctu_odr_config():
    args = [
        '-q',
        '-j1',
        '--template=simple',
        '--enable=information,style',
        '--error-exitcode=1',
        'whole-program/odr_cfg1.cpp',
        'whole-program/odr_cfg2.cpp'
    ]

    ret, stdout, stderr = cppcheck(args, cwd=__script_dir)
    lines = stderr.splitlines()
    assert lines == [
        "whole-program{}odr_cfg1.cpp:2:1: error: The one definition rule is violated, different classes/structs have the same name 'S' [ctuOneDefinitionRuleViolation]".format(os.path.sep)
    ]
    assert stdout == ''
    assert ret == 1, stdout


def __test_nullpointer_file0(extra_args):
    args = [
        '-q',
        '--xml',
        '--error-exitcode=1',
        'whole-program/nullpointer1.cpp'
    ]

    args += extra_args

    ret, stdout, stderr = cppcheck(args, cwd=__script_dir)
    results = ET.fromstring(stderr)
    file0 = ''
    for e in results.findall('errors/error[@id="ctunullpointer"]'):
        file0 = e.attrib['file0']

    assert ret == 1, stdout if stdout else stderr
    assert stdout == ''
    assert file0 == 'whole-program/nullpointer1.cpp', stderr


def test_nullpointer_file0():
    __test_nullpointer_file0(['-j1'])


@pytest.mark.xfail(strict=True) # no CTU without builddir
def test_nullpointer_file0_j():
    __test_nullpointer_file0(['-j2', '--no-cppcheck-build-dir'])


def test_nullpointer_file0_builddir_j(tmpdir):
    build_dir = os.path.join(tmpdir, 'b1')
    os.mkdir(build_dir)
    __test_nullpointer_file0(['-j2', '--cppcheck-build-dir={}'.format(build_dir)])

# TODO: this only succeeded because it depedent on the bugged unqiue message handling
@pytest.mark.parametrize("single_file", [
    False,
    pytest.param(True, marks=pytest.mark.xfail(strict=True)),
])
def test_nullpointer_out_of_memory(tmpdir, single_file):
    """Ensure that there are not duplicate warnings related to memory/resource allocation failures
       https://trac.cppcheck.net/ticket/13521
    """
    code1 = 'void f(int* p) { *p = 0; }\n'
    code2 = 'int main() { int* p = malloc(10); f(p); return 0; }\n'
    if single_file:
        with open(tmpdir / 'test.c', 'wt') as f:
            f.write(code1 + code2)
    else:
        with open(tmpdir / 'header.h', 'wt') as f:
            f.write('void f(int* p);\n')
        with open(tmpdir / 'test1.c', 'wt') as f:
            f.write('#include "header.h"\n' + code1)
        with open(tmpdir / 'test2.c', 'wt') as f:
            f.write('#include "header.h"\n' + code2)
    args = [
        '--cppcheck-build-dir=.',
        '--enable=style',
        '.']
    _, _, stderr = cppcheck(args, cwd=tmpdir)
    results = []
    for line in stderr.splitlines():
        if line.endswith(']'):
            results.append(line[line.find('['):])

    if single_file:
        # the bug is found and reported using normal valueflow analysis
        # ctu finding is not reported
        assert results == ['[nullPointerOutOfMemory]']
    else:
        # the bug is found using ctu analysis
        assert results == ['[ctunullpointerOutOfMemory]']


def __test_nullpointer_nested_call(tmpdir, extra_args):
    with open(tmpdir / 'header.h', 'wt') as f:
        f.write('void wrapper(int *p);\n')
    with open(tmpdir / 'test1.c', 'wt') as f:
        f.write('#include "header.h"\n'
                'int g;\n'
                'void deref(int *p) { g = *p; }\n'
                'void wrapper(int *p) { deref(p); }\n')
    with open(tmpdir / 'test2.c', 'wt') as f:
        f.write('#include "header.h"\n'
                'void f(void) { wrapper(0); }\n')

    args = [
        '-q',
        '--template=simple',
        '--error-exitcode=1',
        'test1.c',
        'test2.c'
    ]

    args += extra_args

    ret, stdout, stderr = cppcheck(args, cwd=tmpdir)
    lines = stderr.splitlines()
    assert lines == [
        'test1.c:3:27: error: Null pointer dereference: p [ctunullpointer]'
    ]
    assert stdout == ''
    assert ret == 1, stdout


def test_nullpointer_nested_call(tmpdir):
    __test_nullpointer_nested_call(tmpdir, ['-j1'])


def test_nullpointer_nested_call_builddir_cached(tmpdir):
    build_dir = os.path.join(tmpdir, 'b1')
    os.mkdir(build_dir)
    __test_nullpointer_nested_call(tmpdir, ['-j1', '--cppcheck-build-dir={}'.format(build_dir)])
    __test_nullpointer_nested_call(tmpdir, ['-j1', '--cppcheck-build-dir={}'.format(build_dir)])


def test_nullpointer_nested_call_builddir_j(tmpdir):
    build_dir = os.path.join(tmpdir, 'b1')
    os.mkdir(build_dir)
    __test_nullpointer_nested_call(tmpdir, ['-j2', '--cppcheck-build-dir={}'.format(build_dir)])
