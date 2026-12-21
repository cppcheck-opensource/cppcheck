#!/usr/bin/env python3
"""Test the JavaScript code of the Cppcheck Explorer report (reports/explorer/report.py) with node."""

import importlib.util
import os
import shutil
import subprocess
import sys

import pytest

TEST_DIR = os.path.dirname(os.path.abspath(__file__))
ROOT_DIR = os.path.dirname(os.path.dirname(os.path.dirname(TEST_DIR)))
REPORT_PY = os.path.join(ROOT_DIR, 'reports', 'explorer', 'report.py')

NODE = shutil.which('node')
pytestmark = pytest.mark.skipif(NODE is None, reason='node is not installed')

XML = '''<?xml version="1.0" encoding="UTF-8"?>
<results version="2">
    <cppcheck version="2.19 dev"/>
    <errors>
        <error id="uninitvar" severity="error" msg="Uninitialized variable: x" verbose="Uninitialized variable: x" cwe="457">
            <location file="a.cpp" line="3" column="12" info="Uninitialized variable: x"/>
            <symbol>x</symbol>
        </error>
        <error id="unusedVariable" severity="style" msg="Unused variable: y" verbose="Unused variable: y" cwe="563">
            <location file="a.cpp" line="2" column="9"/>
            <symbol>y</symbol>
        </error>
    </errors>
</results>
'''


def load_report():
    spec = importlib.util.spec_from_file_location('explorer_report', REPORT_PY)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def run_node(args, env=None):
    p = subprocess.run([NODE] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                       universal_newlines=True, env=env, check=False)
    assert p.returncode == 0, p.stdout
    return p.stdout


def test_lib(tmp_path):
    lib = tmp_path / 'lib.js'
    lib.write_text(load_report().JS_LIB, encoding='utf-8')
    env = dict(os.environ, EXPLORER_LIB=str(lib))
    run_node(['--test', os.path.join(TEST_DIR, 'lib.test.js')], env=env)


def test_generated_report_js_syntax(tmp_path):
    (tmp_path / 'a.cpp').write_text('int f() {\n    int y;\n    int x; return x;\n}\n', encoding='utf-8')
    (tmp_path / 'results.xml').write_text(XML, encoding='utf-8')
    out = tmp_path / 'report'
    subprocess.run([sys.executable, REPORT_PY, str(tmp_path / 'results.xml'), '-o', str(out),
                    '--source-dir', str(tmp_path)], check=True, stdout=subprocess.PIPE)
    for f in ('report.js', os.path.join('data', 'results.js')):
        run_node(['--check', str(out / f)])
