# Running the test with Python 3:
# Command in cppcheck directory:
# PYTHONPATH=./addons python3 -m pytest addons/test/misra_test.py

import pytest
import re
import sys
import os
import json
from types import SimpleNamespace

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
    ('MisraTagName', 204, True)
])
def test_ctu_unused_declaration(checker, tmp_path, summary, rule, used_first):
    # The same name declared in two files, unused in a.c and used in b.c
    unused = {'name': 'X', 'file': 'a.c', 'line': 1, 'column': 13, 'used': False}
    used = {'name': 'X', 'file': 'b.c', 'line': 1, 'column': 13, 'used': True}
    ctu_info = tmp_path / 'test.ctu-info'
    with open(ctu_info, 'wt') as f:
        for declaration in ([used, unused] if used_first else [unused, used]):
            f.write(json.dumps({'summary': summary, 'data': [declaration]}) + '\n')
    checker.analyse_ctu_info([str(ctu_info)])
    assert 'a.c-1-13-%d' % rule in checker.existing_violations
    assert 'b.c-1-13-%d' % rule not in checker.existing_violations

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

def test_ctu_macro_several_definitions(checker, tmp_path):
    config_h = SimpleNamespace(str='#define BUFSIZE 2', file='config.h', linenr=1, column=1)
    defaults_h = SimpleNamespace(str='#define BUFSIZE 5', file='defaults.h', linenr=2, column=1)
    a = SimpleNamespace(macro_usage=[SimpleNamespace(name='BUFSIZE')], directives=[config_h, defaults_h], preprocessor_if_conditions=[])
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

def test_ctu_macro_header_included_by_macro(checker, tmp_path):
    # an #include that does not name its file can include any header
    directives = [SimpleNamespace(str='#if 0', file='a.c', linenr=1, column=1),
                  SimpleNamespace(str='#include "h.h"', file='a.c', linenr=2, column=1),
                  SimpleNamespace(str='#endif', file='a.c', linenr=3, column=1),
                  SimpleNamespace(str='#define HDR "h.h"', file='a.c', linenr=4, column=9),
                  SimpleNamespace(str='#include HDR', file='a.c', linenr=5, column=1),
                  SimpleNamespace(str='#define M 1', file='h.h', linenr=1, column=9)]
    conditions = [SimpleNamespace(file='a.c', linenr=1, result=0)]
    cfg = SimpleNamespace(macro_usage=[SimpleNamespace(name='HDR')], directives=directives, preprocessor_if_conditions=conditions)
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
