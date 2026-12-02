#!/usr/bin/env python3
"""Test the Python side of the Cppcheck Explorer report (reports/explorer/report.py)."""

import importlib.util
import os
import subprocess
import sys

TEST_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(os.path.dirname(os.path.dirname(TEST_DIR)))
REPORT_PY = os.path.join(ROOT_DIR, 'reports', 'explorer', 'report.py')


def load_report():
    spec = importlib.util.spec_from_file_location('explorer_report', REPORT_PY)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


report = load_report()


def result(id, msg, files=('a.cpp',), hash=''):
    return {'id': id, 'msg': msg, 'hash': hash,
            'locations': [{'file': f, 'line': 1, 'column': 1, 'info': ''} for f in files]}


def test_result_key_hash():
    assert report.result_key(result('uninitvar', 'x', hash='123')) == report.result_key(result('uninitvar', 'y', ('b.cpp',), hash='123'))
    assert report.result_key(result('uninitvar', 'x', hash='123')) != report.result_key(result('uninitvar', 'x', hash='456'))


def test_result_key_without_hash():
    # without hash the message and files are used
    assert report.result_key(result('missingInclude', 'a.h')) == report.result_key(result('missingInclude', 'a.h'))
    assert report.result_key(result('missingInclude', 'a.h')) != report.result_key(result('missingInclude', 'b.h'))
    assert report.result_key(result('missingInclude', 'a.h')) != report.result_key(result('missingInclude', 'a.h', ('b.cpp',)))


def test_result_key_checkers_report():
    # the checkersReport message differs between xml versions and cppcheck versions
    v2 = result('checkersReport', 'Active checkers: 176/189 (use --checkers-report=<filename> to see details)', ())
    v3 = result('checkersReport', 'Active checkers: 176/189', ())
    upgrade = result('checkersReport', 'Active checkers: 180/195', ())
    assert report.result_key(v2) == report.result_key(v3) == report.result_key(upgrade)


def xml(checkers_msg, xml_version=2):
    return '''<?xml version="1.0" encoding="UTF-8"?>
<results version="%d">
    <cppcheck version="2.19 dev"/>
    <errors>
        <error id="uninitvar" severity="error" msg="Uninitialized variable: x" verbose="Uninitialized variable: x" cwe="457" hash="111">
            <location file="a.cpp" line="3" column="12"/>
        </error>
        <error id="missingIncludeSystem" severity="information" msg="Include file: &lt;x.h&gt; not found." verbose="Include file: &lt;x.h&gt; not found."/>
        <error id="checkersReport" severity="information" msg="%s" verbose="%s"/>
    </errors>
</results>
''' % (xml_version, checkers_msg, checkers_msg)


def run_report(tmp_path, new_xml, old_xml):
    (tmp_path / 'new.xml').write_text(new_xml, encoding='utf-8')
    (tmp_path / 'old.xml').write_text(old_xml, encoding='utf-8')
    p = subprocess.run([sys.executable, REPORT_PY, str(tmp_path / 'new.xml'), '--baseline', str(tmp_path / 'old.xml'),
                        '-o', str(tmp_path / 'out')],
                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, universal_newlines=True, check=False)
    assert p.returncode == 0, p.stdout
    return p.stdout


def test_baseline_checkers_report_v2_v3(tmp_path):
    # same warnings, only the checkersReport message differs
    out = run_report(tmp_path,
                     xml('Active checkers: 176/189', 3),
                     xml('Active checkers: 176/189 (use --checkers-report=&lt;filename&gt; to see details)', 2))
    assert '(3 warnings, 0 new, 0 fixed' in out


def test_baseline_checkers_report_upgrade(tmp_path):
    # more checkers after a cppcheck upgrade
    out = run_report(tmp_path, xml('Active checkers: 180/195'), xml('Active checkers: 176/189'))
    assert '(3 warnings, 0 new, 0 fixed' in out


def test_baseline_new_and_fixed(tmp_path):
    old = xml('Active checkers: 176/189')
    new = old.replace('hash="111"', 'hash="222"').replace('x.h', 'y.h')
    out = run_report(tmp_path, new, old)
    assert '(3 warnings, 2 new, 2 fixed' in out
