# Running the test with Python 3:
# Command in cppcheck directory:
# PYTHONPATH=./addons python3 -m pytest addons/test/misra_test.py

import pytest
import re
import sys
import os
import json
import subprocess
import ctypes
from types import SimpleNamespace
from unittest import mock

from .util import dump_create, dump_remove, convert_json_output
from addons.misra import C11_STDLIB_IDENTIFIERS, C99_STDLIB_IDENTIFIERS,C90_STDLIB_IDENTIFIERS, isStdLibId, isKeyword

TEST_SOURCE_FILES = [os.path.join('addons','test','misra','misra-test.c')]
REGRESSION_SOURCE_FILE = os.path.join('addons', 'test', 'misra', 'misra-regression-prototypes.c')


def remove_misra_config(s:str):
    ret = ''
    for line in s.splitlines():
        if '[misra-config]' not in line:
            ret += line + '\n'
    return ret


@pytest.fixture(scope="function")
def checker():
    from addons.misra import MisraChecker, MisraSettings, get_args_parser
    parser = get_args_parser()
    args = parser.parse_args([])
    settings = MisraSettings(args)
    return MisraChecker(settings)


# FIXME: files are generates in the source tree so it will cause issues if tests are run with xdist.
@pytest.fixture
def test_files():
    for f in TEST_SOURCE_FILES:
        dump_create(f)
    yield
    for f in TEST_SOURCE_FILES:
        dump_remove(f)


def test_loadRuleTexts_structure(checker):
    checker.loadRuleTexts("./addons/test/misra/misra_rules_structure.txt")
    assert(checker.ruleTexts.get(101, None) is None)
    assert(checker.ruleTexts[102].text == "Rule text.")
    assert(checker.ruleTexts.get(103, None) is None)
    assert(checker.ruleTexts[201].text == "Rule text for 2.1.")
    assert(checker.ruleTexts.get(202, None) is None)


def test_loadRuleTexts_empty_lines(checker):
    checker.loadRuleTexts("./addons/test/misra/misra_rules_empty_lines.txt")
    assert(len(checker.ruleTexts) == 3)
    assert(len(checker.ruleTexts[102].text) == len("Rule text."))


def test_loadRuleTexts_mutiple_lines(checker):
    checker.loadRuleTexts("./addons/test/misra/misra_rules_multiple_lines.txt")
    assert(checker.ruleTexts[101].text == "Multiple lines text.")
    assert(checker.ruleTexts[102].text == "Multiple lines text.")
    assert(checker.ruleTexts[103].text == "Multiple lines text.")
    assert(checker.ruleTexts[104].text == "Should")
    assert(checker.ruleTexts[105].text == "Should starts from lowercase letter.")
    assert(checker.ruleTexts[106].text == "Can contain empty lines.")


def test_verifyRuleTexts(checker, capsys):
    checker.loadRuleTexts("./addons/test/misra/misra_rules_dummy.txt")
    checker.verifyRuleTexts()
    captured = capsys.readouterr().out
    assert("21.3" not in captured)
    assert("1.3" in captured)


def test_rules_misra_severity(checker):
    checker.loadRuleTexts("./addons/test/misra/misra_rules_dummy.txt")
    assert(checker.ruleTexts[1004].misra_severity == 'Mandatory')
    assert(checker.ruleTexts[401].misra_severity == 'Required')
    assert(checker.ruleTexts[1505].misra_severity == 'Advisory')
    assert(checker.ruleTexts[2104].misra_severity == '')


def test_json_out(checker, capsys, test_files):
    sys.argv.append("--cli")
    checker.loadRuleTexts("./addons/test/misra/misra_rules_dummy.txt")
    checker.parseDump("./addons/test/misra/misra-test.c.dump")
    captured = capsys.readouterr()
    captured = captured.out.splitlines()
    sys.argv.remove("--cli")
    json_output = convert_json_output(captured)
    assert("Mandatory" in json_output['c2012-10.4'][0]['extra'])
    assert("Required" in json_output['c2012-21.3'][0]['extra'])
    assert("Advisory" in json_output['c2012-20.1'][0]['extra'])

def test_function_prototype_and_pointer_call_regressions(checker, capsys):
    dump_create(REGRESSION_SOURCE_FILE)
    sys.argv.append("--cli")
    try:
        checker.loadRuleTexts("./addons/test/misra/misra_rules_dummy.txt")
        checker.parseDump(REGRESSION_SOURCE_FILE + ".dump")
        captured = capsys.readouterr().out
        json_output = convert_json_output(captured.splitlines())
        assert "c2012-8.4" not in json_output
        assert "c2012-17.3" not in json_output
    finally:
        sys.argv.remove("--cli")
        dump_remove(REGRESSION_SOURCE_FILE)


def test_rules_cppcheck_severity(checker, capsys, test_files):
    checker.loadRuleTexts("./addons/test/misra/misra_rules_dummy.txt")
    checker.parseDump("./addons/test/misra/misra-test.c.dump")
    captured = capsys.readouterr().err
    assert("(error)" not in remove_misra_config(captured))
    assert("(warning)" not in captured)
    assert("(style)" in captured)

def test_rules_cppcheck_severity_custom(checker, capsys, test_files):
    checker.loadRuleTexts("./addons/test/misra/misra_rules_dummy.txt")
    checker.setSeverity("custom-severity")
    checker.parseDump("./addons/test/misra/misra-test.c.dump")
    captured = capsys.readouterr().err
    assert("(error)" not in remove_misra_config(captured))
    assert("(warning)" not in captured)
    assert("(style)" not in captured)
    assert("(custom-severity)" in captured)

def test_rules_suppression(checker, capsys):
    test_sources = ["addons/test/misra/misra-suppressions1-test.c",
                    "addons/test/misra/misra-suppressions2-test.c"]

    for src in test_sources:
        re_suppressed= r"\[%s\:[0-9]+\]" % src
        dump_create(src, "--suppressions-list=addons/test/misra/suppressions.txt","--inline-suppr")
        checker.parseDump(src + ".dump")
        captured = capsys.readouterr().err
        found = re.search(re_suppressed, captured)
        assert found is None, 'Unexptected output:\n' + captured
        dump_remove(src)

def test_arguments_regression():
    args_ok = ["-generate-table",
               "--rule-texts=./addons/test/assets/misra_rules_multiple_lines.txt",
               "--verify-rule-texts",
               "-t=foo", "--template=foo",
               "--suppress-rules=15.1",
               "--quiet",
               "--cli",
               "--no-summary",
               "--show-suppressed-rules",
               "-P=src/", "--file-prefix=src/",
               "--severity=misra-warning"]
    # Arguments with expected SystemExit
    args_exit = ["--non-exists", "--non-exists-param=42", "-h", "--help"]

    from addons.misra import get_args_parser

    # sys.argv contains all pytest arguments - so clear all existing arguments first and restore afterwards
    sys_argv_old = sys.argv
    sys.argv = [sys.argv[0]]

    try:
        for arg in args_exit:
            sys.argv.append(arg)
            with pytest.raises(SystemExit):
                parser = get_args_parser()
                parser.parse_args()
            sys.argv.remove(arg)

        for arg in args_ok:
            sys.argv.append(arg)
            try:
                parser = get_args_parser()
                parser.parse_args()
            except SystemExit:
                pytest.fail("Unexpected SystemExit with '%s'" % arg)
            sys.argv.remove(arg)
    finally:
        sys.argv = sys_argv_old


def test_read_ctu_info_line(checker):
    assert checker.read_ctu_info_line('{') is None
    assert checker.read_ctu_info_line('{"summary":"123"}') is None
    assert checker.read_ctu_info_line('{"data":123}') is None
    assert checker.read_ctu_info_line('{"summary":"123","data":123}') is not None

@pytest.mark.parametrize('summary,rule,used_first', [
    ('MisraTypedefInfo', 203, False),
    ('MisraTypedefInfo', 203, True),
    ('MisraTagName', 204, False),
    ('MisraTagName', 204, True),
    ('MisraMacro', 205, False),
    ('MisraMacro', 205, True)
])
def test_ctu_unused_declaration(checker, tmp_path, monkeypatch, summary, rule, used_first):
    # The same name declared in two files, unused in a.c and used in b.c
    (tmp_path / 'a.c').write_text('')
    (tmp_path / 'b.c').write_text('')
    monkeypatch.chdir(str(tmp_path))
    unused = {'name': 'X', 'file': 'a.c', 'line': 1, 'column': 13, 'used': False}
    used = {'name': 'X', 'file': 'b.c', 'line': 1, 'column': 13, 'used': True}
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for declaration in ([used, unused] if used_first else [unused, used]):
            f.write(json.dumps({'summary': summary, 'data': [declaration]}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert 'a.c-1-13-%d' % rule in checker.existing_violations
    assert 'b.c-1-13-%d' % rule not in checker.existing_violations

@pytest.mark.parametrize('summary', ['MisraTypedefInfo', 'MisraTagName', 'MisraMacro'])
def test_ctu_declaration_path_spelling(checker, tmp_path, summary):
    # The same declaration in h.h, reached through a relative and an absolute path
    unused = {'name': 'X', 'file': 'h.h', 'line': 1, 'column': 13, 'used': False}
    used = {'name': 'X', 'file': os.path.abspath('h.h'), 'line': 1, 'column': 13, 'used': True}
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for declaration in [unused, used]:
            f.write(json.dumps({'summary': summary, 'data': [declaration]}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert not checker.existing_violations

@pytest.mark.parametrize('summary,rule', [('MisraTypedefInfo', 203), ('MisraTagName', 204), ('MisraMacro', 205)])
@pytest.mark.parametrize('relative_first', [True, False])
def test_ctu_declaration_path_spelling_reported(checker, tmp_path, summary, rule, relative_first):
    # The absolute spelling of h.h is reported, whatever the order of the ctu-info lines
    paths = ['h.h', os.path.abspath('h.h')]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for path in (paths if relative_first else reversed(paths)):
            data = [{'name': 'X', 'file': path, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': summary, 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-%d' % (os.path.abspath('h.h'), rule)}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
@pytest.mark.parametrize('relative_first', [True, False])
def test_ctu_declaration_other_case_reported(checker, tmp_path, monkeypatch, relative_first):
    # The absolute spelling of inc/h.h with another case is reported
    (tmp_path / 'inc').mkdir()
    monkeypatch.chdir(str(tmp_path))
    paths = ['inc/h.h', str(tmp_path / 'INC' / 'h.h')]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for p in (paths if relative_first else reversed(paths)):
            data = [{'name': 'X', 'file': p, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % paths[1]}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
@pytest.mark.parametrize('real_name,other_name', [('h.h', 'H.h'), ('H.h', 'h.h')])
@pytest.mark.parametrize('real_first', [True, False])
def test_ctu_declaration_real_case_reported(checker, tmp_path, real_name, other_name, real_first):
    # Two absolute spellings of a header that differ only by case, the real case is reported
    (tmp_path / real_name).write_text('')
    real = os.path.realpath(str(tmp_path / real_name))
    paths = [real, os.path.join(os.path.dirname(real), other_name)]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for p in (paths if real_first else reversed(paths)):
            data = [{'name': 'X', 'file': p, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % real}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
@pytest.mark.parametrize('real_first', [True, False])
def test_ctu_declaration_real_case_reported_relative(checker, tmp_path, monkeypatch, real_first):
    # Two relative spellings of inc/h.h that differ only by case
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    paths = ['inc/h.h', 'INC/h.h']
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for p in (paths if real_first else reversed(paths)):
            data = [{'name': 'X', 'file': p, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % paths[0]}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
@pytest.mark.parametrize('short_first', [True, False])
def test_ctu_declaration_shortest_before_real_case_reported(checker, tmp_path, monkeypatch, short_first):
    # Two relative spellings of inc/h.h, the shorter one in another case is reported before the longer one in the real case
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    paths = ['INC/h.h', './inc/h.h']
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for p in (paths if short_first else reversed(paths)):
            data = [{'name': 'X', 'file': p, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % paths[0]}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
@pytest.mark.parametrize('real_first', [True, False])
def test_ctu_declaration_real_case_reported_lower_case_drive_absolute(checker, tmp_path, real_first):
    # Two absolute spellings of inc/h.h that differ only by case, the real one with a lower case drive letter
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'inc' / 'h.h').write_text('')
    d = os.path.realpath(str(tmp_path))
    paths = [os.path.join(d[0].lower() + d[1:], 'inc', 'h.h'), os.path.join(d, 'INC', 'h.h')]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for p in (paths if real_first else reversed(paths)):
            data = [{'name': 'X', 'file': p, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % paths[0]}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
@pytest.mark.parametrize('real_first', [True, False])
def test_ctu_declaration_real_case_reported_through_junction(checker, tmp_path, real_first):
    # Two spellings of inc/h.h through the same junction that differ only by case
    (tmp_path / 'real' / 'inc').mkdir(parents=True)
    (tmp_path / 'real' / 'inc' / 'h.h').write_text('')
    (tmp_path / 'sub').mkdir()
    subprocess.run(['cmd', '/c', 'mklink', '/J', str(tmp_path / 'sub' / 'j'), str(tmp_path / 'real')], check=True, stdout=subprocess.DEVNULL)
    paths = [str(tmp_path / 'sub' / 'j' / 'inc' / 'h.h'), str(tmp_path / 'sub' / 'j' / 'INC' / 'h.h')]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for p in (paths if real_first else reversed(paths)):
            data = [{'name': 'X', 'file': p, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % paths[0]}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
@pytest.mark.parametrize('real_first', [True, False])
def test_ctu_declaration_real_case_reported_through_junction_parent_case(checker, tmp_path, real_first):
    # The directory of the junction and the one of its target differ only by case
    (tmp_path / 'Src' / 'lib' / 'inc').mkdir(parents=True)
    (tmp_path / 'Src' / 'lib' / 'inc' / 'h.h').write_text('')
    (tmp_path / 'w' / 'SRC').mkdir(parents=True)
    subprocess.run(['cmd', '/c', 'mklink', '/J', str(tmp_path / 'w' / 'SRC' / 'lib'), str(tmp_path / 'Src' / 'lib')], check=True, stdout=subprocess.DEVNULL)
    paths = [str(tmp_path / 'w' / 'SRC' / 'lib' / 'inc' / 'h.h'), str(tmp_path / 'w' / 'SRC' / 'lib' / 'INC' / 'h.h')]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for p in (paths if real_first else reversed(paths)):
            data = [{'name': 'X', 'file': p, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % paths[0]}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
@pytest.mark.parametrize('junction,target', [('l', 'inc'), (os.path.join('w', 'k'), os.path.join('deep', 'x', 'inc'))])
@pytest.mark.parametrize('real_first', [True, False])
def test_ctu_declaration_real_case_reported_junction_name(checker, tmp_path, junction, target, real_first):
    # Two spellings of h.h through a junction that differ only by the case of their first component
    (tmp_path / target).mkdir(parents=True)
    (tmp_path / target / 'h.h').write_text('')
    (tmp_path / junction).parent.mkdir(exist_ok=True)
    subprocess.run(['cmd', '/c', 'mklink', '/J', str(tmp_path / junction), str(tmp_path / target)], check=True, stdout=subprocess.DEVNULL)
    paths = [str(tmp_path / junction / 'h.h'), str(tmp_path / (junction[0].upper() + junction[1:]) / 'h.h')]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for p in (paths if real_first else reversed(paths)):
            data = [{'name': 'X', 'file': p, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % paths[0]}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
@pytest.mark.parametrize('component', ['directory', 'file'])
@pytest.mark.parametrize('short_first', [True, False])
def test_ctu_declaration_8dot3_spelling_reported(checker, tmp_path, component, short_first):
    # The same header through a Windows 8.3 name (directory or file) and through its long name, the long name is reported
    (tmp_path / 'include_directory').mkdir()
    (tmp_path / 'include_directory' / 'long_header_name.h').write_text('')
    real = os.path.join(os.path.realpath(str(tmp_path)), 'include_directory', 'long_header_name.h')
    long_name = os.path.dirname(real) if component == 'directory' else real
    buf = ctypes.create_unicode_buffer(32768)
    ctypes.windll.kernel32.GetShortPathNameW(long_name, buf, len(buf))
    if not os.path.exists(buf.value) or buf.value.lower() == long_name.lower():
        pytest.skip('8.3 names are not available')
    short = os.path.join(buf.value, 'long_header_name.h') if component == 'directory' else buf.value
    paths = [short, real]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for p in (paths if short_first else reversed(paths)):
            data = [{'name': 'X', 'file': p, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % real}

@pytest.mark.parametrize('order', [(0, 1, 2), (1, 2, 0), (2, 0, 1)])
def test_ctu_declaration_conflict_path_spelling(checker, tmp_path, order):
    # A typedef declared in h.h, reached through two spellings, and in other.h
    paths = ['h.h', os.path.abspath('h.h'), 'other.h']
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for i in order:
            data = [{'name': 'X', 'file': paths[i], 'line': 1, 'column': 13, 'used': True}]
            f.write(json.dumps({'summary': 'MisraTypedefInfo', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-506' % os.path.abspath('h.h'), 'other.h-1-13-506'}

@pytest.mark.parametrize('summary,rule', [('MisraTypedefInfo', 506), ('MisraTagName', 507)])
def test_ctu_declaration_conflict_missing_ctu_info(checker, tmp_path, summary, rule):
    # The same name declared in a.c and in b.c, then a ctu-info file that does not exist
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for path in ['a.c', 'b.c']:
            data = [{'name': 'X', 'file': path, 'line': 1, 'column': 13, 'used': True}]
            f.write(json.dumps({'summary': summary, 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info), str(tmp_path / 'missing.ctu-info')])
    assert checker.existing_violations == {'a.c-1-13-%d' % rule, 'b.c-1-13-%d' % rule}

def test_ctu_declaration_symlink(checker, tmp_path):
    # The same declaration in h.h, reached through a symbolic link
    header = tmp_path / 'h.h'
    header.write_text('')
    try:
        os.symlink(str(header), str(tmp_path / 'link.h'))
    except (OSError, NotImplementedError):
        pytest.skip('symbolic links are not available')
    unused = {'name': 'X', 'file': str(header), 'line': 1, 'column': 13, 'used': False}
    used = {'name': 'X', 'file': str(tmp_path / 'link.h'), 'line': 1, 'column': 13, 'used': True}
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for declaration in [unused, used]:
            f.write(json.dumps({'summary': 'MisraMacro', 'data': [declaration]}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert not checker.existing_violations

@pytest.mark.parametrize('summary', ['MisraTypedefInfo', 'MisraTagName', 'MisraMacro'])
def test_ctu_declaration_link_spelling(checker, tmp_path, monkeypatch, summary):
    # h.h reached through inc and through the link l, used through inc only
    real = str(tmp_path / 'inc' / 'h.h')
    link = str(tmp_path / 'l' / 'h.h')
    monkeypatch.setattr(os.path, 'realpath', lambda path: real if path == link else path)
    used = {'name': 'X', 'file': real, 'line': 1, 'column': 13, 'used': True}
    unused = {'name': 'X', 'file': link, 'line': 1, 'column': 13, 'used': False}
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for declaration in [used, unused]:
            f.write(json.dumps({'summary': summary, 'data': [declaration]}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert not checker.existing_violations

@pytest.mark.parametrize('summary,rule', [('MisraTypedefInfo', 203), ('MisraTagName', 204), ('MisraMacro', 205)])
@pytest.mark.parametrize('link_first', [True, False])
def test_ctu_declaration_link_spelling_reported(checker, tmp_path, monkeypatch, summary, rule, link_first):
    # h.h reached through a link shorter than its real path, the real path is reported
    real = str(tmp_path / 'inc' / 'h.h')
    link = str(tmp_path / 'l' / 'h.h')
    monkeypatch.setattr(os.path, 'realpath', lambda path: real if path == link else path)
    paths = [link, real]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for path in (paths if link_first else reversed(paths)):
            data = [{'name': 'X', 'file': path, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': summary, 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-%d' % (real, rule)}

@pytest.mark.parametrize('short_first', [True, False])
def test_ctu_declaration_shortest_spelling_reported(checker, tmp_path, short_first):
    # Two relative spellings of h.h, the shortest is reported
    paths = ['h.h', os.path.join('a', '..', 'h.h')]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for path in (paths if short_first else reversed(paths)):
            data = [{'name': 'X', 'file': path, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'h.h-1-13-205'}

@pytest.mark.parametrize('a_first', [True, False])
def test_ctu_declaration_same_length_spelling_reported(checker, tmp_path, a_first):
    # Two relative spellings of h.h of the same length, the same one is reported whatever their order
    paths = [os.path.join('a', '..', 'h.h'), os.path.join('b', '..', 'h.h')]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for path in (paths if a_first else reversed(paths)):
            data = [{'name': 'X', 'file': path, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % paths[0]}

@pytest.mark.parametrize('link_first', [True, False])
def test_ctu_declaration_relative_real_spelling_reported(checker, tmp_path, monkeypatch, link_first):
    # h.h reached through an absolute link and a relative spelling of its real path, the relative one is reported
    link = str(tmp_path / 'l' / 'h.h')
    monkeypatch.setattr(os.path, 'realpath', lambda path: os.path.abspath('h.h') if path in (link, 'h.h') else path)
    paths = [link, 'h.h']
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for path in (paths if link_first else reversed(paths)):
            data = [{'name': 'X', 'file': path, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'h.h-1-13-205'}

@pytest.mark.parametrize('link_first', [True, False])
def test_ctu_declaration_link_spelling_reported_linked_directory(checker, tmp_path, monkeypatch, link_first):
    # h.h reached through top/inc and through the shorter top/l, where top and l are links, top/inc/h.h is reported
    top = str(tmp_path / 'top')
    real = str(tmp_path)
    def fake_realpath(path):
        if path.startswith(top):
            path = real + path[len(top):]
        return path.replace(os.path.join(real, 'l'), os.path.join(real, 'inc'))
    monkeypatch.setattr(os.path, 'realpath', fake_realpath)
    paths = [os.path.join(top, 'l', 'h.h'), os.path.join(top, 'inc', 'h.h')]
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for path in (paths if link_first else reversed(paths)):
            data = [{'name': 'X', 'file': path, 'line': 1, 'column': 13, 'used': False}]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-1-13-205' % paths[1]}

def test_ctu_realpath_called_once_per_path(checker, tmp_path, monkeypatch):
    # The same macros in h.h reached from 20 translation units
    (tmp_path / 'h.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    calls = []
    def counting_realpath(path):
        calls.append(path)
        return path
    monkeypatch.setattr(os.path, 'realpath', counting_realpath)
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for _ in range(20):
            data = [{'name': 'M%d' % i, 'file': 'h.h', 'line': i + 1, 'column': 9, 'used': False} for i in range(10)]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert len(checker.existing_violations) == 10
    assert calls == ['h.h']

def test_ctu_macro_header_name_looked_up_once(checker, tmp_path, monkeypatch):
    # 100 headers include <stdint.h>, which exists but is not in the dump
    (tmp_path / 'stdint.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    n = 100
    directives = [SimpleNamespace(file='a.c', linenr=i + 1, column=1, str='#include "h%d.h"' % i) for i in range(n)]
    for i in range(n):
        directives.append(SimpleNamespace(file='h%d.h' % i, linenr=1, column=1, str='#include <stdint.h>'))
        directives.append(SimpleNamespace(file='h%d.h' % i, linenr=2, column=1, str='#define H%d 1' % i))
    samefile = mock.Mock(wraps=os.path.samefile)
    monkeypatch.setattr(os.path, 'samefile', samefile)
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=[])
    active = checker._get_active_directives(cfg)
    assert len([d for d in active if d.str.startswith('#define')]) == n
    assert samefile.call_count <= 2 * n

def test_ctu_macro_absent_header_names_looked_up_once(checker, tmp_path, monkeypatch):
    # 100 headers of one directory, each including a header of its own that is not in the dump
    monkeypatch.chdir(str(tmp_path))
    n = 100
    directives = [SimpleNamespace(file='a.c', linenr=i + 1, column=1, str='#include "h%d.h"' % i) for i in range(n)]
    for i in range(n):
        directives.append(SimpleNamespace(file='h%d.h' % i, linenr=1, column=1, str='#include <s%d.h>' % i))
        directives.append(SimpleNamespace(file='h%d.h' % i, linenr=2, column=1, str='#define H%d 1' % i))
    join = mock.Mock(wraps=os.path.join)
    monkeypatch.setattr(os.path, 'join', join)
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=[])
    active = checker._get_active_directives(cfg)
    assert len([d for d in active if d.str.startswith('#define')]) == n
    assert join.call_count <= 3 * n

def test_ctu_macro_absent_header_names_many_directories(checker, tmp_path, monkeypatch):
    # 100 headers in as many directories, each including a header of its own that is not in the dump
    monkeypatch.chdir(str(tmp_path))
    n = 100
    directives = [SimpleNamespace(file='a.c', linenr=i + 1, column=1, str='#include "d%d/h%d.h"' % (i, i)) for i in range(n)]
    for i in range(n):
        (tmp_path / ('d%d' % i)).mkdir()
        (tmp_path / ('d%d' % i) / ('h%d.h' % i)).write_text('')
        directives.append(SimpleNamespace(file='d%d/h%d.h' % (i, i), linenr=1, column=1, str='#include <s%d.h>' % i))
        directives.append(SimpleNamespace(file='d%d/h%d.h' % (i, i), linenr=2, column=1, str='#define H%d 1' % i))
    exists = mock.Mock(wraps=os.path.exists)
    monkeypatch.setattr(os.path, 'exists', exists)
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=[])
    active = checker._get_active_directives(cfg)
    assert len([d for d in active if d.str.startswith('#define')]) == n
    assert exists.call_count <= 3 * n

def test_ctu_macro_several_definitions(checker, tmp_path):
    config_h = SimpleNamespace(str='#define BUFSIZE 2', file='config.h', linenr=1, column=1)
    defaults_h = SimpleNamespace(str='#define BUFSIZE 5', file='defaults.h', linenr=2, column=1)
    a = SimpleNamespace(macro_usage=[SimpleNamespace(name='BUFSIZE', file='config.h')], directives=[config_h, defaults_h], preprocessor_if_conditions=[])
    b = SimpleNamespace(macro_usage=[], directives=[config_h], preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), a)
    checker.misra_2_5(str(tmp_path / 'b.c.dump'), b)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info'), str(tmp_path / 'b.c.ctu-info')])
    assert not checker.existing_violations

def test_ctu_macro_unused(checker, tmp_path):
    unused = SimpleNamespace(str='#define UNUSED 1', file='h.h', linenr=3, column=9)
    cfg = SimpleNamespace(macro_usage=[], directives=[unused], preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'h.h-3-9-205'}

def test_ctu_macro_same_name_source_and_header(checker, tmp_path, monkeypatch):
    # a.c defines M and includes h.h, which defines M too, the directives of a.c come first
    (tmp_path / 'a.c').write_text('')
    (tmp_path / 'h.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    defined_a = SimpleNamespace(str='#define M 1', file='a.c', linenr=2, column=9)
    defined_h = SimpleNamespace(str='#define M 1', file='h.h', linenr=1, column=9)
    cfg = SimpleNamespace(macro_usage=[], directives=[defined_a, defined_h], preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'a.c-2-9-205', 'h.h-1-9-205'}

@pytest.mark.parametrize('exists', [True, False])
def test_ctu_macro_undef_counts_as_use(checker, tmp_path, monkeypatch, exists):
    # The result is the same when h1.h and h2.h are not found from the current directory, for example with --relative-paths
    if exists:
        for name in ('h1.h', 'h2.h', 'a.c'):
            (tmp_path / name).write_text('')
    monkeypatch.chdir(str(tmp_path))
    defined_1 = SimpleNamespace(str='#define X 1', file='h1.h', linenr=1, column=9)
    defined_2 = SimpleNamespace(str='#define X 2', file='h2.h', linenr=1, column=9)
    undefined = SimpleNamespace(str='#undef X', file='a.c', linenr=3, column=8)
    cfg = SimpleNamespace(macro_usage=[], directives=[defined_1, defined_2, undefined], preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert not checker.existing_violations

@pytest.mark.parametrize('exists', [True, False])
def test_ctu_macro_undef_before_define(checker, tmp_path, monkeypatch, exists):
    # The directives of a.c can come before those of the headers it includes
    if exists:
        for name in ('a.c', 'h.h'):
            (tmp_path / name).write_text('')
    monkeypatch.chdir(str(tmp_path))
    undefined = SimpleNamespace(str='#undef X', file='a.c', linenr=2, column=8)
    defined = SimpleNamespace(str='#define X 1', file='h.h', linenr=1, column=9)
    cfg = SimpleNamespace(macro_usage=[], directives=[undefined, defined], preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert not checker.existing_violations

@pytest.mark.parametrize('exists', [True, False])
def test_ctu_macro_defined_again_after_undef(checker, tmp_path, monkeypatch, exists):
    # h.h not found from the current directory, for example with --relative-paths, gives the same finding
    if exists:
        (tmp_path / 'h.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    defined_1 = SimpleNamespace(str='#define X 1', file='h.h', linenr=1, column=9)
    undefined_1 = SimpleNamespace(str='#undef X', file='h.h', linenr=2, column=8)
    defined_2 = SimpleNamespace(str='#define X 2', file='h.h', linenr=3, column=9)
    undefined_2 = SimpleNamespace(str='#undef X', file='h.h', linenr=4, column=8)
    defined_3 = SimpleNamespace(str='#define X 3', file='h.h', linenr=5, column=9)
    cfg = SimpleNamespace(macro_usage=[], directives=[defined_1, undefined_1, defined_2, undefined_2, defined_3], preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'h.h-5-9-205'}

@pytest.mark.parametrize('result,line', [(1, 2), (0, 4)])
def test_ctu_macro_inactive_branch(checker, tmp_path, monkeypatch, result, line):
    (tmp_path / 'a.c').write_text('')
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef X', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#define M 1', file='a.c', linenr=2, column=9),
                  SimpleNamespace(str='#else', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#define M 2', file='a.c', linenr=4, column=9),
                  SimpleNamespace(str='#endif', file='a.c', linenr=5, column=1)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=result)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'a.c-%d-9-205' % line}

@pytest.mark.parametrize('nested', [
    ['#if 1', '#define M 1', '#endif'],
    ['#if 1', '#endif', '#define M 1'],
    ['#if 1', '#else', '#define M 1', '#endif']])
def test_ctu_macro_nested_in_inactive_branch(checker, tmp_path, nested):
    # the condition of a nested #if in an inactive branch is not evaluated, its #endif and #else do not make the branch active
    lines = ['#if 0'] + nested + ['#endif']
    directives = [SimpleNamespace(str=line, file='a.c', linenr=i + 1, column=9) for i, line in enumerate(lines)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert not checker.existing_violations

def test_ctu_macro_else_nested_in_inactive_branch(checker, tmp_path):
    # #if 0 / #ifdef A / #define N1 / #else / #define N2 / #endif / #else / #define N3 / #endif: only N3 is active
    directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#ifdef A', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#define N1 1', file='a.c', linenr=3, column=9),
                  SimpleNamespace(str='#else', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#define N2 1', file='a.c', linenr=5, column=9),
                  SimpleNamespace(str='#endif', file='a.c', linenr=6, column=1),
                  SimpleNamespace(str='#else', file='a.c', linenr=7, column=1),
                  SimpleNamespace(str='#define N3 1', file='a.c', linenr=8, column=9),
                  SimpleNamespace(str='#endif', file='a.c', linenr=9, column=1)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'a.c-8-9-205'}

def test_ctu_macro_after_nested_endif_in_inactive_branch(checker, tmp_path):
    # #if 0 / #ifdef A / #endif / #define N1 / #endif / #define N2: N1 is still inactive after the nested #endif
    directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#ifdef A', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#define N1 1', file='a.c', linenr=4, column=9),
                  SimpleNamespace(str='#endif', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define N2 1', file='a.c', linenr=6, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'a.c-6-9-205'}

@pytest.mark.parametrize('results,line', [([1], 2), ([0, 1], 4), ([0, 0, 1], 6), ([0, 0, 0], 8)])
def test_ctu_macro_elifdef_branch(checker, tmp_path, results, line):
    # the dump has no result for the conditions after the first one that is true
    directives = [SimpleNamespace(str='#ifdef A', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#define M 1', file='a.c', linenr=2, column=9),
                  SimpleNamespace(str='#elifdef B', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#define M 2', file='a.c', linenr=4, column=9),
                  SimpleNamespace(str='#elifndef C', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 3', file='a.c', linenr=6, column=9),
                  SimpleNamespace(str='#else', file='a.c', linenr=7, column=1),
                  SimpleNamespace(str='#define M 4', file='a.c', linenr=8, column=9),
                  SimpleNamespace(str='#endif', file='a.c', linenr=9, column=1)]
    conditions = [SimpleNamespace(file='a.c', linenr=linenr, result=result) for linenr, result in zip([1, 3, 5], results)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'a.c-%d-9-205' % line}

def test_ctu_macro_spaced_directives(checker, tmp_path):
    # the dump keeps the space of '# if' and '# include'
    directives = [SimpleNamespace(str='# if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#define M 1', file='a.c', linenr=2, column=9),
                  SimpleNamespace(str='# include "h.h"', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='# endif', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#define H 1', file='h.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert not checker.existing_violations

@pytest.mark.parametrize('result', [1, 0])
def test_ctu_macro_header_included_in_branch(checker, tmp_path, result):
    directives = [SimpleNamespace(str='#ifdef X', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "h.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#define H 1', file='h.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=result)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == ({'h.h-1-9-205'} if result else set())

@pytest.mark.parametrize('result,reported', [(1, {'x/config.h-1-9-205'}), (0, {'y/config.h-1-9-205'})])
def test_ctu_macro_header_same_file_name_in_branch(checker, tmp_path, monkeypatch, result, reported):
    # x/config.h is included in the #ifdef X branch, y/config.h in the #else branch
    for name in ('x', 'y'):
        (tmp_path / name).mkdir()
        (tmp_path / name / 'config.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef X', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "x/config.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#else', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include "y/config.h"', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 1', file='x/config.h', linenr=1, column=9),
                  SimpleNamespace(str='#define M 2', file='y/config.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=result)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == reported

@pytest.mark.parametrize('result,reported', [(1, {'x/cfg.h-1-9-205'}), (0, {'y/cfg.h-1-9-205'})])
def test_ctu_macro_nested_header_same_file_name_in_branch(checker, tmp_path, monkeypatch, result, reported):
    # x/inc.h and y/inc.h both include "cfg.h", next to them
    for name in ('x', 'y'):
        (tmp_path / name).mkdir()
        (tmp_path / name / 'inc.h').write_text('')
        (tmp_path / name / 'cfg.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef X', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "x/inc.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#else', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include "y/inc.h"', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#include "cfg.h"', file='x/inc.h', linenr=1, column=1),
                  SimpleNamespace(str='#define M 1', file='x/cfg.h', linenr=1, column=9),
                  SimpleNamespace(str='#include "cfg.h"', file='y/inc.h', linenr=1, column=1),
                  SimpleNamespace(str='#define M 2', file='y/cfg.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=result)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == reported

@pytest.mark.parametrize('include,path,source', [('x/config.h', os.path.join('inc', 'x'), 'a.c'),
                                                ('../x/config.h', os.path.join('p', 'x'), os.path.join('p', 'src', 'a.c'))])
@pytest.mark.parametrize('result', [1, 0])
def test_ctu_macro_header_same_file_name_in_branch_include_dir(checker, tmp_path, monkeypatch, include, path, source, result):
    # <x/config.h> and <y/config.h> are found through an include directory
    y = os.path.join(os.path.dirname(path), 'y')
    for name in (path, y):
        (tmp_path / name).mkdir(parents=True)
        (tmp_path / name / 'config.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef X', file=source, linenr=1, column=1),
                  SimpleNamespace(str='#include <%s>' % include, file=source, linenr=2, column=1),
                  SimpleNamespace(str='#else', file=source, linenr=3, column=1),
                  SimpleNamespace(str='#include <%s>' % include.replace('x/', 'y/'), file=source, linenr=4, column=1),
                  SimpleNamespace(str='#endif', file=source, linenr=5, column=1),
                  SimpleNamespace(str='#define M 1', file=os.path.join(path, 'config.h'), linenr=1, column=9),
                  SimpleNamespace(str='#define M 2', file=os.path.join(y, 'config.h'), linenr=1, column=9)]
    conditions = [SimpleNamespace(file=source, linenr=1, result=result)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'%s-1-9-205' % os.path.join(path if result else y, 'config.h')}

def test_ctu_macro_header_same_file_name_quote_and_angle(checker, tmp_path, monkeypatch):
    # "config.h" next to a.c is included in the inactive branch, <config.h> in the active one, both are checked
    (tmp_path / 'inc').mkdir()
    (tmp_path / 'config.h').write_text('')
    (tmp_path / 'inc' / 'config.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef X', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "config.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#else', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include <config.h>', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 1', file='config.h', linenr=1, column=9),
                  SimpleNamespace(str='#define M 2', file=os.path.join('inc', 'config.h'), linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert '%s-1-9-205' % os.path.join('inc', 'config.h') in checker.existing_violations

@pytest.mark.parametrize('kind,lines', [('if', [2, 4]), ('elif', [2, 4, 6])])
def test_ctu_macro_header_condition_not_evaluated(checker, tmp_path, monkeypatch, kind, lines):
    # y/config.h is not included, but its path ends like the path of <config.h>: the dump has no result for its conditions
    for name in ('x', 'y'):
        (tmp_path / name).mkdir()
        (tmp_path / name / 'config.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    y = {'if': ['#ifdef Z', '#define M 1', '#else', '#define M 2', '#endif'],
         'elif': ['#ifdef Z', '#define M 1', '#elif defined(V)', '#define M 2', '#else', '#define M 3', '#endif']}[kind]
    directives = [SimpleNamespace(str='#ifdef Y', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include <y/config.h>', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include <config.h>', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#define N 1', file='x/config.h', linenr=1, column=9)]
    directives += [SimpleNamespace(str=s, file='y/config.h', linenr=i + 1, column=9) for i, s in enumerate(y)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'x/config.h-1-9-205'} | {'y/config.h-%d-9-205' % line for line in lines}

@pytest.mark.parametrize('results', [[1, 0], [0, 1]])
def test_ctu_macro_condition_evaluated_twice(checker, tmp_path, results):
    # h.h included twice, its include guard is true then false, or false then true
    directives = [SimpleNamespace(str='#ifndef H', file='h.h', linenr=1, column=1),
                  SimpleNamespace(str='#define G 1', file='h.h', linenr=2, column=9),
                  SimpleNamespace(str='#endif', file='h.h', linenr=3, column=1)]
    conditions = [SimpleNamespace(file='h.h', linenr=1, result=result) for result in results]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'h.h-2-9-205'}

@pytest.mark.parametrize('first,second', [('if A', 'elif B'), ('ifdef A', 'elifdef B'), ('ifndef A', 'elifndef B')])
@pytest.mark.parametrize('results,line', [([1], 2), ([0, 1], 4), ([0, 0], 6)])
def test_ctu_macro_elif_branch(checker, tmp_path, monkeypatch, first, second, results, line):
    (tmp_path / 'a.c').write_text('')
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#' + first, file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#define M 1', file='a.c', linenr=2, column=9),
                  SimpleNamespace(str='#' + second, file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#define M 2', file='a.c', linenr=4, column=9),
                  SimpleNamespace(str='#else', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 3', file='a.c', linenr=6, column=9),
                  SimpleNamespace(str='#endif', file='a.c', linenr=7, column=1)]
    conditions = [SimpleNamespace(file='a.c', linenr=linenr, result=result) for linenr, result in zip([1, 3], results)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'a.c-%d-9-205' % line}

def test_ctu_macro_source_file_name_in_inactive_include(checker, tmp_path):
    # the source file is active even when an inactive #include names it
    directives = [SimpleNamespace(str='#define M 1', file='a.c', linenr=1, column=9),
                  SimpleNamespace(str='#if 0', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#include "a.c"', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=4, column=1)]
    conditions = [SimpleNamespace(file='a.c', linenr=2, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'a.c-1-9-205'}

@pytest.mark.parametrize('used,reported', [(True, set()), (False, {'inc/config.h-1-9-205'})])
def test_ctu_macro_forced_header_same_name_as_included_header(checker, tmp_path, used, reported):
    # inc/config.h is forced with --include, src/a.c includes src/config.h: the macro of inc/config.h is used in a.c and not in b.c
    a_directives = [SimpleNamespace(str='#include "config.h"', file='src/a.c', linenr=1, column=1),
                    SimpleNamespace(str='#define LOCAL 1', file='src/config.h', linenr=1, column=9),
                    SimpleNamespace(str='#define BUFSIZE 8', file='inc/config.h', linenr=1, column=9)]
    b_directives = [SimpleNamespace(str='#include "../inc/config.h"', file='src/b.c', linenr=1, column=1),
                    SimpleNamespace(str='#define BUFSIZE 8', file='inc/config.h', linenr=1, column=9)]
    macro_usage = [SimpleNamespace(name='LOCAL', file='src/config.h')]
    if used:
        macro_usage.append(SimpleNamespace(name='BUFSIZE', file='inc/config.h'))
    a = SimpleNamespace(macro_usage=macro_usage, directives=a_directives, preprocessor_if_conditions=[])
    b = SimpleNamespace(macro_usage=[], directives=b_directives, preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), a)
    checker.misra_2_5(str(tmp_path / 'b.c.dump'), b)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info'), str(tmp_path / 'b.c.ctu-info')])
    assert checker.existing_violations == reported

def test_ctu_macro_forced_header_included_in_inactive_branch(checker, tmp_path):
    # h.h is forced with --include and only included in an inactive branch of a.c, which uses its macro
    a_directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                    SimpleNamespace(str='#include "h.h"', file='a.c', linenr=2, column=1),
                    SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                    SimpleNamespace(str='#define OWN 1', file='a.c', linenr=4, column=9),
                    SimpleNamespace(str='#define M 1', file='h.h', linenr=1, column=9)]
    b_directives = [SimpleNamespace(str='#include "h.h"', file='b.c', linenr=1, column=1),
                    SimpleNamespace(str='#define M 1', file='h.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    macro_usage = [SimpleNamespace(name='OWN', file='a.c'), SimpleNamespace(name='M', file='h.h')]
    a = SimpleNamespace(macro_usage=macro_usage, directives=a_directives, preprocessor_if_conditions=conditions)
    b = SimpleNamespace(macro_usage=[], directives=b_directives, preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), a)
    checker.misra_2_5(str(tmp_path / 'b.c.dump'), b)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info'), str(tmp_path / 'b.c.ctu-info')])
    assert not checker.existing_violations

def test_ctu_macro_forced_header_undefined(checker, tmp_path, monkeypatch):
    # h.h is forced with --include and only included in an inactive branch of a.c, which #undefs its macro
    for name in ('a.c', 'b.c', 'h.h'):
        (tmp_path / name).write_text('')
    monkeypatch.chdir(str(tmp_path))
    a_directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                    SimpleNamespace(str='#include "h.h"', file='a.c', linenr=2, column=1),
                    SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                    SimpleNamespace(str='#undef M', file='a.c', linenr=4, column=8),
                    SimpleNamespace(str='#define M 1', file='h.h', linenr=1, column=9)]
    b_directives = [SimpleNamespace(str='#include "h.h"', file='b.c', linenr=1, column=1),
                    SimpleNamespace(str='#define M 1', file='h.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    a = SimpleNamespace(macro_usage=[], directives=a_directives, preprocessor_if_conditions=conditions)
    b = SimpleNamespace(macro_usage=[], directives=b_directives, preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), a)
    checker.misra_2_5(str(tmp_path / 'b.c.dump'), b)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info'), str(tmp_path / 'b.c.ctu-info')])
    assert not checker.existing_violations

def test_ctu_macro_forced_header_undefined_same_name_as_included_header(checker, tmp_path, monkeypatch):
    # inc/config.h is forced with --include, src/a.c includes src/config.h and #undefs the macro of inc/config.h
    for name in ('src/a.c', 'src/b.c', 'src/config.h', 'inc/config.h'):
        (tmp_path / name).parent.mkdir(exist_ok=True)
        (tmp_path / name).write_text('')
    monkeypatch.chdir(str(tmp_path))
    a_directives = [SimpleNamespace(str='#include "config.h"', file='src/a.c', linenr=1, column=1),
                    SimpleNamespace(str='#undef BUFSIZE', file='src/a.c', linenr=2, column=8),
                    SimpleNamespace(str='#define LOCAL 1', file='src/config.h', linenr=1, column=9),
                    SimpleNamespace(str='#define BUFSIZE 8', file='inc/config.h', linenr=1, column=9)]
    b_directives = [SimpleNamespace(str='#include "../inc/config.h"', file='src/b.c', linenr=1, column=1),
                    SimpleNamespace(str='#define BUFSIZE 8', file='inc/config.h', linenr=1, column=9)]
    a = SimpleNamespace(macro_usage=[SimpleNamespace(name='LOCAL', file='src/config.h')], directives=a_directives, preprocessor_if_conditions=[])
    b = SimpleNamespace(macro_usage=[], directives=b_directives, preprocessor_if_conditions=[])
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), a)
    checker.misra_2_5(str(tmp_path / 'b.c.dump'), b)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info'), str(tmp_path / 'b.c.ctu-info')])
    assert not checker.existing_violations

def test_ctu_macro_header_included_by_macro(checker, tmp_path):
    # an #include that does not name its file can include any header
    directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "h.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#define HDR "h.h"', file='a.c', linenr=4, column=9),
                  SimpleNamespace(str='#include HDR', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 1', file='h.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[SimpleNamespace(name='HDR', file='a.c')], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'h.h-1-9-205'}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
def test_ctu_macro_header_included_in_other_case(checker, tmp_path):
    directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "h.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include "H.h"', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#define M 1', file='h.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'h.h-1-9-205'}

def test_ctu_macro_header_included_in_branch_hard_link(checker, tmp_path, monkeypatch):
    # h.h is included as h2.h, a hard link, in an inactive branch first, the dump names it after this inclusion
    (tmp_path / 'h.h').write_text('')
    os.link(str(tmp_path / 'h.h'), str(tmp_path / 'h2.h'))
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef X', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "h2.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include "h.h"', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#define H 1', file='h2.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'h2.h-1-9-205'}

def test_ctu_macro_header_included_in_branch_hard_link_in_subdirectory(checker, tmp_path, monkeypatch):
    # x/h2.h is a hard link of x/h.h, which the dump names after the inactive inclusion
    (tmp_path / 'x').mkdir()
    (tmp_path / 'x' / 'h.h').write_text('')
    os.link(str(tmp_path / 'x' / 'h.h'), str(tmp_path / 'x' / 'h2.h'))
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef X', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "x/h.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include "x/h2.h"', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#define H 1', file=os.path.join('x', 'h.h'), linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'%s-1-9-205' % os.path.join('x', 'h.h')}

def test_ctu_macro_header_included_through_link(checker, tmp_path):
    # y/config.h is first included in the inactive branch, then reached by the link l: no header has a path that ends like l/config.h
    directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "y/config.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#include "x/config.h"', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#include "l/config.h"', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 1', file='x/config.h', linenr=1, column=9),
                  SimpleNamespace(str='#define N 1', file='y/config.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert 'y/config.h-1-9-205' in checker.existing_violations

def test_ctu_macro_header_included_from_parent_directory(checker, tmp_path):
    # h.h next to a.c is included in an inactive branch, ../h.h in the active one
    directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "h.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include "../h.h"', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#define M 1', file='h.h', linenr=1, column=9),
                  SimpleNamespace(str='#define M 2', file=os.path.join('..', 'h.h'), linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'%s-1-9-205' % os.path.join('..', 'h.h')}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
def test_ctu_macro_header_same_file_name_other_case(checker, tmp_path, monkeypatch):
    # x/config.h is included as "x/config.h" and "x/Config.h", y/config.h in an inactive branch
    for name in ('x', 'y'):
        (tmp_path / name).mkdir()
        (tmp_path / name / 'config.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef Y', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "y/config.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include "x/config.h"', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#include "x/Config.h"', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 1', file='x/config.h', linenr=1, column=9),
                  SimpleNamespace(str='#define N 1', file='y/config.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'x/config.h-1-9-205'}

@pytest.mark.skipif(sys.platform != 'win32', reason='requires Windows')
def test_ctu_macro_header_same_file_name_in_other_directory_case(checker, tmp_path):
    # X/config.h is x/config.h, y/config.h is included in the inactive branch only
    directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "x/config.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#include "y/config.h"', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#include "X/config.h"', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 1', file='x/config.h', linenr=1, column=9),
                  SimpleNamespace(str='#define M 2', file='y/config.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'x/config.h-1-9-205'}

def test_ctu_macro_header_included_in_branch_other_file(checker, tmp_path, monkeypatch):
    # h.h, without directives, is next to g.h, which is included in an inactive branch only
    (tmp_path / 'h.h').write_text('')
    (tmp_path / 'g.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef X', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "g.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#include "h.h"', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#define G 1', file='g.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert not checker.existing_violations

def test_ctu_macro_undef_in_inactive_branch(checker, tmp_path):
    directives = [SimpleNamespace(str='#define M 1', file='a.c', linenr=1, column=9),
                  SimpleNamespace(str='#if 0', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#undef M', file='a.c', linenr=3, column=8),
                  SimpleNamespace(str='#endif', file='a.c', linenr=4, column=1)]
    conditions = [SimpleNamespace(file='a.c', linenr=2, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'a.c-1-9-205'}

def test_ctu_macro_undef_after_inactive_define(checker, tmp_path):
    # the #undef follows only an inactive #define, so it comes before every #define and M 2 counts as used
    directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#define M 1', file='a.c', linenr=2, column=9),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#undef M', file='a.c', linenr=4, column=8),
                  SimpleNamespace(str='#define M 2', file='a.c', linenr=5, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[], directives=directives, preprocessor_if_conditions=conditions)
    checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert not checker.existing_violations

def test_ctu_macro_used_in_other_configuration(checker, tmp_path, monkeypatch):
    # M 2 is unused in the configuration where it is defined
    (tmp_path / 'a.c').write_text('')
    monkeypatch.chdir(str(tmp_path))
    directives = [SimpleNamespace(str='#ifdef X', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#define M 1', file='a.c', linenr=2, column=9),
                  SimpleNamespace(str='#endif', file='a.c', linenr=4, column=1),
                  SimpleNamespace(str='#ifndef X', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 2', file='a.c', linenr=6, column=9),
                  SimpleNamespace(str='#endif', file='a.c', linenr=7, column=1)]
    for result, macro_usage in ((1, [SimpleNamespace(name='M', file='a.c')]), (0, [])):
        conditions = [SimpleNamespace(file='a.c', linenr=1, result=result), SimpleNamespace(file='a.c', linenr=5, result=1 - result)]
        cfg = SimpleNamespace(macro_usage=macro_usage, directives=directives, preprocessor_if_conditions=conditions)
        checker.misra_2_5(str(tmp_path / 'a.c.dump'), cfg)
    checker.analyse_ctu_info([str(tmp_path / 'a.c.ctu-info')])
    assert checker.existing_violations == {'a.c-6-9-205'}

@pytest.mark.parametrize('exists,reported', [(True, {'h.h-1-9-205', 'h.h-5-9-205'}), (False, {'h.h-1-9-205'})])
def test_ctu_macro_same_name_same_file_two_lines(checker, tmp_path, monkeypatch, exists, reported):
    # h.h not found from the current directory, for example with --relative-paths: the smallest line is reported
    if exists:
        (tmp_path / 'h.h').write_text('')
    monkeypatch.chdir(str(tmp_path))
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for line in (5, 1):
            declaration = {'name': 'X', 'file': 'h.h', 'line': line, 'column': 9, 'used': False}
            f.write(json.dumps({'summary': 'MisraMacro', 'data': [declaration]}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == reported

@pytest.mark.parametrize('used,reported', [(True, set()), (False, {'%s-1-9-205' % os.path.join('l', 'h.h')})])
@pytest.mark.parametrize('inc_first', [True, False])
def test_ctu_macro_path_not_found(checker, tmp_path, monkeypatch, used, reported, inc_first):
    # Two spellings of h.h that cannot be found from the current directory, for example with --relative-paths
    monkeypatch.chdir(str(tmp_path))
    ctu_info = tmp_path / 'test.ctu-info'
    spellings = [(os.path.join('inc', 'h.h'), used), (os.path.join('l', 'h.h'), False)]
    with open(ctu_info, 'wt') as f:
        for path, path_used in (spellings if inc_first else reversed(spellings)):
            declaration = {'name': 'X', 'file': path, 'line': 1, 'column': 9, 'used': path_used}
            f.write(json.dumps({'summary': 'MisraMacro', 'data': [declaration]}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == reported

@pytest.mark.parametrize('a_first', [True, False])
def test_ctu_macro_path_not_found_first_path_then_smallest_line(checker, tmp_path, monkeypatch, a_first):
    # Two headers that cannot be found from the current directory: the first path is reported, not the smallest line
    monkeypatch.chdir(str(tmp_path))
    ctu_info = tmp_path / 'test.ctu-info'
    definitions = [(os.path.join('a', 'h.h'), 5), (os.path.join('b', 'h.h'), 1)]
    with open(ctu_info, 'wt') as f:
        for path, line in (definitions if a_first else reversed(definitions)):
            declaration = {'name': 'X', 'file': path, 'line': line, 'column': 9, 'used': False}
            f.write(json.dumps({'summary': 'MisraMacro', 'data': [declaration]}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'%s-5-9-205' % os.path.join('a', 'h.h')}

def test_ctu_macro_path_not_found_undef_in_other_summary(checker, tmp_path, monkeypatch):
    # h.h:3 is the last definition of X in the first summary, in the second one g.h #undef's it and defines X again
    monkeypatch.chdir(str(tmp_path))
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for summary in ([('h.h', 3, False)], [('h.h', 3, True), ('g.h', 2, False)]):
            data = [{'name': 'X', 'file': path, 'line': line, 'column': 9, 'used': used} for path, line, used in summary]
            f.write(json.dumps({'summary': 'MisraMacro', 'data': data}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert checker.existing_violations == {'g.h-2-9-205'}

def test_platform(checker):
    test_file = os.path.join('addons','test','misra','misra-test.c')
    dump_create(test_file, "--language=c++")
    checker.parseDump(test_file + ".dump")
    assert checker.is_cpp is True

    dump_create(test_file, "--language=c")
    checker.parseDump(test_file + ".dump")
    assert checker.is_cpp is False

def test_std99_identifiers():
    for headerfile in C90_STDLIB_IDENTIFIERS:
        for identifier in C90_STDLIB_IDENTIFIERS[headerfile]:
            assert identifier in C99_STDLIB_IDENTIFIERS[headerfile], f"{identifier} of C90 not found in C99_STDLIB_IDENTIFIERS"

def test_stdC11_identifiers():
    for headerfile in C90_STDLIB_IDENTIFIERS:
        for identifier in C90_STDLIB_IDENTIFIERS[headerfile]:
            assert identifier in C99_STDLIB_IDENTIFIERS[headerfile], f"{identifier} of C90 not found in C11_STDLIB_IDENTIFIERS"
    for headerfile in C99_STDLIB_IDENTIFIERS:
        for identifier in C99_STDLIB_IDENTIFIERS[headerfile]:
            assert identifier in C11_STDLIB_IDENTIFIERS[headerfile], f"{identifier} of C99 not found in C11_STDLIB_IDENTIFIERS"

def test_isStdLibId():
    # Check that Identifiers from C90 are correctly classified
    assert isStdLibId("assert", 'c89') is True
    assert isStdLibId("assert", 'c99') is True
    assert isStdLibId("assert", 'c11') is True
    assert isStdLibId("assert", 'c23') is True

    # Check that Identifiers from C99 are correctly classified
    assert isStdLibId("UINT32_C", 'c89') is False
    assert isStdLibId("UINT32_C", 'c99') is True
    assert isStdLibId("UINT32_C", 'c11') is True
    assert isStdLibId("UINT32_C", 'c23') is True

    # Check that Identifiers from C11 are correctly classified
    assert isStdLibId("sprintf_s", 'c89') is False
    assert isStdLibId("sprintf_s", 'c99') is False
    assert isStdLibId("sprintf_s", 'c11') is True
    assert isStdLibId("sprintf_s", 'c23') is True

    # Function Defaulting to C99
    assert isStdLibId("assert") is True
    assert isStdLibId("UINT32_C") is True
    assert isStdLibId("sprintf_s") is False

def test_isKeyword():
    # Check that Keywords from C90 are correctly classified
    assert isKeyword("if", 'c89') is True
    assert isKeyword("if", 'c99') is True
    assert isKeyword("if", 'c11') is True
    assert isKeyword("if", 'c23') is True

    # Check that Keywords from C99 are correctly classified
    assert isKeyword("inline", 'c89') is False
    assert isKeyword("inline", 'c99') is True
    assert isKeyword("inline", 'c11') is True
    assert isKeyword("inline", 'c23') is True

    # Check that Keywords from C11 are correctly classified
    assert isKeyword("static_assert", 'c89') is False
    assert isKeyword("static_assert", 'c99') is False
    assert isKeyword("static_assert", 'c11') is True
    assert isKeyword("static_assert", 'c23') is True

    # Function Defaulting to C99
    assert isKeyword("if") is True
    assert isKeyword("inline") is True
    assert isKeyword("static_assert") is False
