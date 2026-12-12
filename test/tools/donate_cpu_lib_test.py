#!/usr/bin/env python
#
# Cppcheck - A tool for static C/C++ code analysis
# Copyright (C) 2007-2026 Cppcheck team.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with this program.  If not, see <http://www.gnu.org/licenses/>.

import io
import sys
import tarfile

import pytest

from donate_cpu_lib import *

def _test_library_includes(tmpdir, libs, content, libinc_obj=None):
    if libinc_obj is None:
        library_includes = LibraryIncludes()
    else:
        library_includes = libinc_obj

    src_file = os.path.join(str(tmpdir), "file.cpp")
    with open(src_file, 'w') as f:
        f.write(content)
    libs.sort()
    libs_found = library_includes.get_libraries(str(tmpdir))
    libs_found.sort()
    assert libs == libs_found

def test_library_includes(tmpdir):
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd'], '')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd'], '#include <stdio.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'boost'], '#include <boost/regex.hpp>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'python'], '#include "Python.h"')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'libcerror', 'lua', 'opengl', 'qt'], '#include <QApplication>\n#include <GL/gl.h>\r#include "lua.h"\r\n#include <libcerror.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'microsoft_sal'], '  #include <sal.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'googletest'], '\t#include <gtest/gtest.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'microsoft_atl'], '  \t  #include <atlbase.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'cairo'], '\t  #include <cairo.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'gtk'], '  \t#include <glib-object.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'gtk'], '  \t #include <glib.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'gtk'], ' # include <glib/gi18n.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'gtk'], '#include <gdk/gdkkeysyms.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'bsd'], '#include <sys/uio.h>\r\n')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'libcurl'], '#include <curl/curl.h>\r')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'sqlite3'], '#include <sqlite3.h>\n')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'openmp'], '#  include <omp.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'mfc'], '#\tinclude <afxwin.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'ruby'], '#  \tinclude "ruby.h"')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'zlib'], '#\t  include <zlib.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'pcre'], '#include<pcre.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'pcre'], '#include  "pcre.h"')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'opengl'], '#include\t  <GL/glut.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'nspr'], '#include\t"prtypes.h"')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'lua'], '#include  \t<lua.h>')
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'microsoft_gsl'], '#include <gsl/gsl>')

def test_match_multiple_time(tmpdir):
    libinc = LibraryIncludes()

    # there was a bug that we would only match each library once successfully
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'zlib'], '#include <zlib.h>', libinc)
    _test_library_includes(tmpdir, ['posix', 'gnu', 'bsd', 'zlib'], '#include <zlib.h>', libinc)

def test_get_assertion_failures():
    assert get_assertion_failures('') == []
    assert get_assertion_failures('Checking file.cpp ...\n') == []
    glibc_msg = "cppcheck: build/symboldatabase.cpp:6760: bool Variable::arrayDimensions(const Settings&, bool&): Assertion `dimension_.tok->values().size() == 1' failed."
    # the program name is removed
    msg = "build/symboldatabase.cpp:6760: bool Variable::arrayDimensions(const Settings&, bool&): Assertion `dimension_.tok->values().size() == 1' failed."
    assert get_assertion_failures('Checking file.cpp ...\n' + glibc_msg + '\n') == [msg]
    # same message twice => reported once
    assert get_assertion_failures(glibc_msg + '\n' + glibc_msg + '\n') == [msg]
    # not an assertion failure message
    assert get_assertion_failures("Assertion `x' failed.\n") == []
    assert get_assertion_failures("file.cpp:1:2: style: Assertion `x' failed. [id]\n") == []

def _write_script(path, content):
    with open(path, 'wt') as f:
        f.write('#!/usr/bin/env python3\nimport sys\n' + content)
    os.chmod(path, 0o755)

def _scan_package_assertion_failures(tmpdir, monkeypatch, gdb_stdout):
    # -j2 run: two child processes crash with an assertion failure
    _write_script(os.path.join(str(tmpdir), 'cppcheck'),
                  'sys.stderr.write("cppcheck: lib/checkb.cpp:20: void checkB(): Assertion `y\' failed.\\n"\n'
                  '                 "cppcheck: lib/checka.cpp:10: void checkA(): Assertion `x == 1\' failed.\\n"\n'
                  '                 "src/a.c:0:0: error: Internal error: Child process crashed with signal 6 [cppcheckError]\\n"\n'
                  '                 "src/b.c:0:0: error: Internal error: Child process crashed with signal 6 [cppcheckError]\\n")\n'
                  'sys.exit(1)\n')
    # gdb run on src/a.c
    _write_script(os.path.join(str(tmpdir), 'gdb'),
                  'sys.stdout.write({!r})\n'.format(gdb_stdout) +
                  'sys.stderr.write("cppcheck: lib/checka.cpp:10: void checkA(): Assertion `x == 1\' failed.\\n")\n')
    monkeypatch.setenv('PATH', str(tmpdir) + os.pathsep + os.environ['PATH'])
    monkeypatch.setattr('donate_cpu_lib.__jobs', '-j2')
    returncode, stacktrace, _, _, _, _ = scan_package(str(tmpdir), str(tmpdir), [])
    assert returncode == -6
    return stacktrace

@pytest.mark.skipif(sys.platform == 'win32', reason='uses executable Python scripts as fake cppcheck and gdb')
def test_scan_package_assertion_failure(tmpdir, monkeypatch):
    # only the assertion failure from the gdb run is put in the stack trace
    stacktrace = _scan_package_assertion_failures(tmpdir, monkeypatch,
                                                  'Checking src/a.c ...\n\nProgram received signal SIGABRT, Aborted.\n'
                                                  '#0  0x00007ffff7845b7e in abort () from /lib/x86_64-linux-gnu/libc.so.6\n')
    assert stacktrace == 'Checking src/a.c ...\n\n' \
                         "lib/checka.cpp:10: void checkA(): Assertion `x == 1' failed.\n" \
                         'Program received signal SIGABRT, Aborted.\n' \
                         '#0  0x00007ffff7845b7e in abort () from /lib/x86_64-linux-gnu/libc.so.6\n'

@pytest.mark.skipif(sys.platform == 'win32', reason='uses executable Python scripts as fake cppcheck and gdb')
def test_scan_package_assertion_failure_no_gdb_stacktrace(tmpdir, monkeypatch):
    # no stack trace from gdb => the assertion failures from the first run are used
    stacktrace = _scan_package_assertion_failures(tmpdir, monkeypatch, '')
    assert stacktrace == "lib/checkb.cpp:20: void checkB(): Assertion `y' failed.\n" \
                         "lib/checka.cpp:10: void checkA(): Assertion `x == 1' failed.\n" \
                         'src/a.c:0:0: error: Internal error: Child process crashed with signal 6 [cppcheckError]\n' \
                         'src/b.c:0:0: error: Internal error: Child process crashed with signal 6 [cppcheckError]\n'

def _add_tar_member(tf, name, linkname=None, linktype=tarfile.SYMTYPE, dirmode=None, content=b'int x;\n'):
    info = tarfile.TarInfo(name)
    data = b''
    if dirmode is not None:
        info.type = tarfile.DIRTYPE
        info.mode = dirmode
    elif linkname is not None:
        info.type = linktype
        info.linkname = linkname
    else:
        data = content
        info.size = len(data)
    tf.addfile(info, io.BytesIO(data))

def test_unpack_package_outside_temp(tmpdir):
    work_path = str(tmpdir)
    outside_path = os.path.join(work_path, 'outside')
    os.mkdir(outside_path)
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        _add_tar_member(tf, 'pkg/main.c')
        _add_tar_member(tf, 'pkg/../../outside/dotdot.c')
        _add_tar_member(tf, 'pkg/inc.h', linkname=outside_path)
        _add_tar_member(tf, 'pkg/inc.h/symlink.c')

    temp_path, source_found = unpack_package(work_path, tgz)
    assert source_found
    assert os.path.isfile(os.path.join(temp_path, 'pkg', 'main.c'))
    assert os.listdir(outside_path) == []

def test_unpack_package_duplicate_name(tmpdir):
    work_path = str(tmpdir)
    outside_path = os.path.join(work_path, 'outside')
    os.mkdir(outside_path)
    outside_file = os.path.join(outside_path, 'target.c')
    with open(outside_file, 'w', encoding='utf-8') as f:
        f.write('int y;\n')
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        # a harmless member followed by a link with the same name that points outside temp
        _add_tar_member(tf, 'pkg/sym.c')
        _add_tar_member(tf, 'pkg/sym.c', linkname=outside_file)
        _add_tar_member(tf, 'pkg/hard.c')
        _add_tar_member(tf, 'pkg/hard.c', linkname='../outside/target.c', linktype=tarfile.LNKTYPE)
        # a link inside temp followed by a same-named link that only looks inside when resolved through the first one
        _add_tar_member(tf, 'pkg/inc.h', linkname='a/b/c')
        _add_tar_member(tf, 'pkg/inc.h', linkname='../../outside')

    temp_path, source_found = unpack_package(work_path, tgz)
    assert source_found
    for name in ('sym.c', 'hard.c'):
        path = os.path.join(temp_path, 'pkg', name)
        assert os.path.isfile(path)
        assert not os.path.islink(path)
        assert not os.path.samefile(path, outside_file)
    real_temp_path = os.path.realpath(temp_path)
    inc_path = os.path.realpath(os.path.join(temp_path, 'pkg', 'inc.h'))
    assert os.path.commonpath([real_temp_path, inc_path]) == real_temp_path
    assert os.listdir(outside_path) == ['target.c']

def test_unpack_package_link_redirected_later(tmpdir):
    work_path = str(tmpdir)
    outside_path = os.path.join(work_path, 'outside')
    os.mkdir(outside_path)
    with open(os.path.join(outside_path, 'secret.c'), 'w', encoding='utf-8') as f:
        f.write('int secret;\n')
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        _add_tar_member(tf, 'pkg/src/main.c')
        # 'd.h' does not exist yet, so this target is resolved as temp/outside and looks harmless
        _add_tar_member(tf, 'pkg/l.h', linkname='d.h/../../outside')
        # turns the missing component into a link, which redirects 'l.h' out of temp
        _add_tar_member(tf, 'pkg/d.h', linkname='.')
        # a link that stays inside the package is still extracted
        _add_tar_member(tf, 'pkg/include/main.c', linkname='../src/main.c')

    temp_path, source_found = unpack_package(work_path, tgz)
    assert source_found
    real_temp_path = os.path.realpath(temp_path)
    for name in ('l.h', 'd.h'):
        path = os.path.join(temp_path, 'pkg', name)
        if os.path.lexists(path):
            assert os.path.commonpath([real_temp_path, os.path.realpath(path)]) == real_temp_path
    inc_path = os.path.join(temp_path, 'pkg', 'include', 'main.c')
    if os.path.islink(inc_path):
        assert os.path.samefile(inc_path, os.path.join(temp_path, 'pkg', 'src', 'main.c'))
    assert os.listdir(outside_path) == ['secret.c']

def test_unpack_package_hardlink_missing_target(tmpdir):
    work_path = str(tmpdir)
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        _add_tar_member(tf, 'pkg/main.c')
        # the target is neither on disk nor in the archive, so tarfile raises KeyError instead of OSError
        _add_tar_member(tf, 'pkg/copy.c', linkname='pkg/missing.c', linktype=tarfile.LNKTYPE)

    temp_path, source_found = unpack_package(work_path, tgz)
    assert source_found
    assert os.path.isfile(os.path.join(temp_path, 'pkg', 'main.c'))
    assert not os.path.lexists(os.path.join(temp_path, 'pkg', 'copy.c'))

# the target of the hardlink is not extracted itself: 'pkg/a.txt' because of its extension,
# 'pkg/a.c' because the run only looks at C++ files
@pytest.mark.parametrize('target,link,kwargs', [('pkg/a.txt', 'pkg/b.c', {}),
                                                ('pkg/a.c', 'pkg/b.cpp', {'cpp_only': True})])
def test_unpack_package_hardlink_to_unextracted_target(tmpdir, target, link, kwargs):
    work_path = str(tmpdir)
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        _add_tar_member(tf, target)
        _add_tar_member(tf, link, linkname=target, linktype=tarfile.LNKTYPE)

    temp_path, source_found = unpack_package(work_path, tgz, **kwargs)
    assert source_found
    # the content of the target member is still extracted under the name of the hardlink
    link_path = os.path.join(temp_path, link)
    assert os.path.isfile(link_path)
    assert not os.path.islink(link_path)
    with open(link_path, encoding='utf-8') as f:
        assert f.read() == 'int x;\n'
    assert not os.path.lexists(os.path.join(temp_path, target))

# a hardlink target is archived in front of the link, so a later member with the same name does
# not hold its content, and a target that is a hardlink itself has to be followed
@pytest.mark.parametrize('members,link', [
    # 'pkg/a.txt' is a regular file here and a symlink further down the archive
    ([('pkg/a.txt', None, None), ('pkg/b.c', 'pkg/a.txt', tarfile.LNKTYPE),
      ('pkg/a.txt', 'x', tarfile.SYMTYPE)], 'pkg/b.c'),
    # 'pkg/c.c' is a hardlink to a hardlink
    ([('pkg/a.txt', None, None), ('pkg/b.txt', 'pkg/a.txt', tarfile.LNKTYPE),
      ('pkg/c.c', 'pkg/b.txt', tarfile.LNKTYPE)], 'pkg/c.c')])
def test_unpack_package_hardlink_target_lookup(tmpdir, members, link):
    work_path = str(tmpdir)
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        for name, linkname, linktype in members:
            if linkname is None:
                _add_tar_member(tf, name)
            else:
                _add_tar_member(tf, name, linkname=linkname, linktype=linktype)

    temp_path, source_found = unpack_package(work_path, tgz)
    assert source_found
    link_path = os.path.join(temp_path, link)
    assert os.path.isfile(link_path)
    assert not os.path.islink(link_path)
    with open(link_path, encoding='utf-8') as f:
        assert f.read() == 'int x;\n'

def test_unpack_package_hardlink_content_over_existing_file(tmpdir):
    work_path = str(tmpdir)
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        _add_tar_member(tf, 'pkg/a.c')
        # extracted as a real hardlink, so 'a.c' and 'b.c' share their content
        _add_tar_member(tf, 'pkg/b.c', linkname='pkg/a.c', linktype=tarfile.LNKTYPE)
        _add_tar_member(tf, 'pkg/t.txt', content=b'int z;\n')
        # the target is not extracted itself, so the content is written under the name of the
        # hardlink, which must not write through the link that is already there
        _add_tar_member(tf, 'pkg/b.c', linkname='pkg/t.txt', linktype=tarfile.LNKTYPE)

    temp_path, source_found = unpack_package(work_path, tgz)
    assert source_found
    for name, content in (('a.c', 'int x;\n'), ('b.c', 'int z;\n')):
        with open(os.path.join(temp_path, 'pkg', name), encoding='utf-8') as f:
            assert f.read() == content

def _store_link_target_on_member(monkeypatch):
    # Python before 3.12, and before the extraction filters were backported, prepared the link
    # target on the archive member itself, so a member that is extracted again later as the
    # fallback for a missing hardlink target reuses the target it was given the first time.
    extract = tarfile.TarFile.extract

    def extract_storing_link_target(self, member, path='', **kwargs):
        if not isinstance(member, str) and member.islnk():
            member._link_target = os.path.join(path, member.linkname)
        return extract(self, member, path, **kwargs)

    monkeypatch.setattr(tarfile.TarFile, 'extract', extract_storing_link_target)

def test_unpack_package_hardlink_redirected_target(tmpdir, monkeypatch):
    _store_link_target_on_member(monkeypatch)
    work_path = str(tmpdir)
    outside_path = os.path.join(work_path, 'outside')
    os.mkdir(outside_path)
    outside_file = os.path.join(outside_path, 'secret.c')
    with open(outside_file, 'w', encoding='utf-8') as f:
        f.write('int secret;\n')
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        _add_tar_member(tf, 'pkg/main.c')
        # 'd.h' does not exist yet, so this target is resolved as temp/outside/secret.c and looks harmless
        _add_tar_member(tf, 'pkg/h1.h', linkname='pkg/d.h/../../outside/secret.c', linktype=tarfile.LNKTYPE)
        # turns the missing component into a link, which redirects the target stored for 'h1.h' out of temp
        _add_tar_member(tf, 'pkg/d.h', linkname='.')
        # not on disk, so tarfile falls back to extracting the 'pkg/h1.h' member with its stored target
        _add_tar_member(tf, 'pkg/h2.c', linkname='pkg/h1.h', linktype=tarfile.LNKTYPE)
        # writes through that hardlink, into the file outside of temp
        _add_tar_member(tf, 'pkg/h2.c')

    temp_path, source_found = unpack_package(work_path, tgz)
    assert source_found
    assert os.path.isfile(os.path.join(temp_path, 'pkg', 'main.c'))
    for name in ('h1.h', 'h2.c'):
        path = os.path.join(temp_path, 'pkg', name)
        if os.path.lexists(path):
            assert not os.path.samefile(path, outside_file)
    with open(outside_file, encoding='utf-8') as f:
        assert f.read() == 'int secret;\n'

def test_unpack_package_link_in_readonly_dir(tmpdir):
    work_path = str(tmpdir)
    outside_path = os.path.join(work_path, 'outside')
    os.mkdir(outside_path)
    with open(os.path.join(outside_path, 'secret.c'), 'w', encoding='utf-8') as f:
        f.write('int secret;\n')
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        _add_tar_member(tf, 'pkg/main.c')
        # redirected out of temp by the next member, like in test_unpack_package_link_redirected_later
        _add_tar_member(tf, 'pkg/x.h/l.h', linkname='d.h/../../../outside')
        _add_tar_member(tf, 'pkg/x.h/d.h', linkname='.')
        # a directory member with a header-like name makes the folder read-only after the links exist
        _add_tar_member(tf, 'pkg/x.h', dirmode=0o555)

    temp_path, source_found = unpack_package(work_path, tgz)
    assert source_found
    assert os.path.isfile(os.path.join(temp_path, 'pkg', 'main.c'))
    real_temp_path = os.path.realpath(temp_path)
    for name in ('l.h', 'd.h'):
        path = os.path.join(temp_path, 'pkg', 'x.h', name)
        if os.path.lexists(path):
            assert os.path.commonpath([real_temp_path, os.path.realpath(path)]) == real_temp_path
    assert os.listdir(outside_path) == ['secret.c']

# 0o311 cannot be listed, 0o644 can be listed but its entries cannot be told apart from links
@pytest.mark.parametrize('dirmode', [0o311, 0o644])
def test_unpack_package_link_in_inaccessible_dir(tmpdir, dirmode):
    work_path = str(tmpdir)
    outside_path = os.path.join(work_path, 'outside')
    os.mkdir(outside_path)
    with open(os.path.join(outside_path, 'secret.c'), 'w', encoding='utf-8') as f:
        f.write('int secret;\n')
    tgz = os.path.join(work_path, 'temp.tgz')
    with tarfile.open(tgz, 'w:gz') as tf:
        _add_tar_member(tf, 'pkg/main.c')
        # redirected out of temp by the next member, like in test_unpack_package_link_redirected_later
        _add_tar_member(tf, 'pkg/q.h/l.h', linkname='d.h/../../../outside')
        _add_tar_member(tf, 'pkg/q.h/d.h', linkname='.')
        # a directory member with a header-like name takes the read or search bit off the folder
        # that holds the links, after they have been extracted
        _add_tar_member(tf, 'pkg/q.h', dirmode=dirmode)

    temp_path, source_found = unpack_package(work_path, tgz)
    assert source_found
    assert os.path.isfile(os.path.join(temp_path, 'pkg', 'main.c'))
    real_temp_path = os.path.realpath(temp_path)
    # the folder has to be accessible to see whether an escaping link was left in it
    dir_path = os.path.join(temp_path, 'pkg', 'q.h')
    os.chmod(dir_path, 0o755)
    for name in ('l.h', 'd.h'):
        path = os.path.join(dir_path, name)
        if os.path.lexists(path):
            assert os.path.commonpath([real_temp_path, os.path.realpath(path)]) == real_temp_path
    assert os.listdir(outside_path) == ['secret.c']
