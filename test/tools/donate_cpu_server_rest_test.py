import html
from importlib import import_module
import json
import re
import time
import warnings

import pytest

# the tests need the requirements of the server (donate-cpu-server-requirements.txt) and httpx
pytest.importorskip('fastapi')
pytest.importorskip('jinja2')
pytest.importorskip('uvicorn')
pytest.importorskip('httpx')

with warnings.catch_warnings():
    # newer Starlette versions warn that 'httpx2' should be used instead of 'httpx'
    warnings.filterwarnings('ignore', message='.*httpx2')
    from fastapi.testclient import TestClient  # pylint: disable=wrong-import-position

server = import_module('donate-cpu-server-rest')

PKG_A = 'ftp://ftp.de.debian.org/debian/pool/main/a/aaa/aaa_1.0.orig.tar.gz'
PKG_B = 'ftp://ftp.de.debian.org/debian/pool/main/b/bbb/bbb_1.0.orig.tar.gz'
PKG_C = 'ftp://ftp.de.debian.org/debian/pool/main/c/ccc/ccc_1.0.orig.tar.xz'

RESULT_CRASH = '''{url}
cppcheck-options: --library=posix
platform: Linux-7
python: 3.14.4
client-version: 1.3.67
compiler: g++ 15
cppcheck: head {old}
head-info: abc
count: Crash! 5
elapsed-time: -1.0 3.0
head results:
Program received signal SIGSEGV, Segmentation fault.
0x000055 in Foo::bar (this=0x0) at lib/foo.cpp:12
12	  return x->y;
#0  0x000055 in Foo::bar (this=0x0) at lib/foo.cpp:12
#1  0x000066 in main (argc=1) at cli/main.cpp:3

aaa/x.c:1:1: error: <script>alert(1)</script> [syntaxError]
diff:
'''.format(url=PKG_A, old=server.OLD_VERSION)

# crash with an assertion failure message before the ' received signal ' line (donate-cpu 1.4.2)
ASSERTION = "build/symboldatabase.cpp:6760: bool Variable::arrayDimensions(const Settings&, bool&): Assertion `x == 1' failed."
RESULT_CRASH_ASSERTION = '''{url}
cppcheck: head {old}
count: Crash! 5
elapsed-time: -6.0 3.0
head results:
Checking bbb/x.cpp ...

{assertion}
Program received signal SIGABRT, Aborted.
0x00007fdd4b3b569c in ?? () from /lib/x86_64-linux-gnu/libc.so.6
#0  0x00007fdd4b3b569c in ?? () from /lib/x86_64-linux-gnu/libc.so.6
#1  0x00007fdd4b349420 in abort () from /lib/x86_64-linux-gnu/libc.so.6
#2  0x0000562c2c38806f in Variable::arrayDimensions (this=0x562c53552490) at build/symboldatabase.cpp:6760

diff:
'''.format(url=PKG_B, old=server.OLD_VERSION, assertion=ASSERTION)

INFO = '''{url}
cppcheck: head {old}
info messages:
aaa/x.c:1:1: information: --check-library: There is no matching configuration for function foo() [checkLibraryFunction]
aaa/x.c:2:1: information: --check-library: There is no matching configuration for function foo() [checkLibraryFunction]
aaa/x.c:3:1: information: --check-library: Function bar() should have <noreturn> configuration [checkLibraryNoReturn]
aaa/x.c:4:1: information: --check-library: There is no matching configuration for unsigned int [checkLibraryCheckType]
'''.format(url=PKG_A, old=server.OLD_VERSION)

# result file as written by donate-cpu-server.py
RESULT_FILE_C = '''2026-11-01 10:00
{url}
cppcheck: head {old}
count: 3 2
elapsed-time: 10.0 2.0
head results:
ccc/a.c:1:2: error: Array 'a[2]' accessed at index 2, which is out of bounds. [arrayIndexOutOfBounds]
ccc/b.c:4:1: error: There is an unknown macro here somewhere. Configuration is required. If FOO is a macro then please configure it. [unknownMacro]

diff:
head ccc/a.c:1:2: error: Array 'a[2]' accessed at index 2, which is out of bounds. [arrayIndexOutOfBounds]
{old} ccc/c.c:1:2: style: blah [knownConditionTrueFalse]
'''.format(url=PKG_C, old=server.OLD_VERSION)


@pytest.fixture(name='work_path')
def fixture_work_path(tmp_path):
    (tmp_path / 'donated-results').mkdir()
    (tmp_path / 'packages.txt').write_text('\n'.join([PKG_A, PKG_B, PKG_C]) + '\n')
    (tmp_path / 'donated-results' / 'ccc').write_text(RESULT_FILE_C)
    return tmp_path


@pytest.fixture(name='client')
def fixture_client(work_path):
    app = server.create_app(str(work_path), rescan_interval=0.2)
    with TestClient(app) as client:
        for _ in range(100):
            if client.get('/api/v1/status').json()['index_ready']:
                break
            time.sleep(0.05)
        yield client


def test_parse_result():
    entry = server.parse_result(RESULT_FILE_C)
    assert entry['date'] == '2026-11-01 10:00'
    assert entry['url'] == PKG_C
    assert entry['versions'] == ['head', server.OLD_VERSION]
    assert entry['count'] == ['3', '2']
    assert entry['elapsed'] == [10.0, 2.0]
    assert entry['head_ids'] == {'arrayIndexOutOfBounds': 1, 'unknownMacro': 1}
    assert entry['diff'] == {'arrayIndexOutOfBounds': [0, 1], 'knownConditionTrueFalse': [1, 0]}
    assert entry['names'] == {'unknownMacro': {'FOO': 1}}
    assert entry['crash'] is None


def test_parse_crash():
    entry = server.parse_result('2026-11-27 10:00\n' + RESULT_CRASH)
    assert entry['crash'] == {
        'assertions': [],
        'crash_line': '0x000055 in Foo::bar (this=0x0) at lib/foo.cpp:12',
        'code_line': '12\t  return x->y;',
        'stack_trace': ['#0 Foo::bar(...) at lib/foo.cpp:12', '#1 main(...) at cli/main.cpp:3'],
    }
    assert entry['head_ids'] == {'syntaxError': 1}


def test_parse_crash_assertion():
    entry = server.parse_result('2026-11-27 10:00\n' + RESULT_CRASH_ASSERTION)
    assert entry['crash'] == {
        'assertions': [ASSERTION],
        'crash_line': '0x00007fdd4b3b569c in ?? () from /lib/x86_64-linux-gnu/libc.so.6',
        'code_line': '',
        'stack_trace': ['#0 ?? (...) from /lib/x86_64-linux-gnu/libc.so.6',
                        '#1 abort (...) from /lib/x86_64-linux-gnu/libc.so.6',
                        '#2 Variable::arrayDimensions(...) at build/symboldatabase.cpp:6760'],
    }
    # the "Checking" line is not an assertion failure
    entry = server.parse_result('2026-11-27 10:00\n' + RESULT_CRASH_ASSERTION.replace(ASSERTION + '\n', ''))
    assert entry['crash']['assertions'] == []


def test_crash_report_assertion(client):
    assert client.post('/api/v1/results', content=RESULT_CRASH).status_code == 201
    assert client.post('/api/v1/results', content=RESULT_CRASH_ASSERTION).status_code == 201
    crash = client.get('/api/v1/reports/crash').json()
    assert [g['assertions'] for g in crash['stack_traces']] == [[], [ASSERTION]]
    assert [(p['package'], p['head_assert']) for p in crash['packages']] == [('aaa', False), ('bbb', True)]
    page = client.get('/crash.html').text
    assert page.count('>Assert failed<') == 1
    assert '>Crash/Assertion failure<' not in page


def test_crash_report_old_crash_assertion(client):
    # old version crashed too => it might be the same assertion failure
    result = RESULT_CRASH_ASSERTION.replace('count: Crash! 5', 'count: Crash! Crash!')
    assert client.post('/api/v1/results', content=result).status_code == 201
    page = client.get('/crash.html').text
    assert page.count('>Assert failed<') == 1
    assert page.count('>Crash/Assertion failure<') == 1
    assert "Variable::arrayDimensions(const Settings&amp;, bool&amp;): Assertion `x == 1&#39; failed." in page


def test_parse_info():
    entry = server.parse_info('2026-11-27 10:00\n' + INFO)
    assert entry['info_ids'] == {'checkLibraryFunction': 2, 'checkLibraryNoReturn': 1, 'checkLibraryCheckType': 1}
    assert entry['names'] == {
        'checkLibraryFunction': {'foo()': 2},
        'checkLibraryNoReturn': {'bar()': 1},
        'checkLibraryCheckType': {'unsigned int': 1},
    }


def test_existing_results_are_indexed(client):
    assert client.get('/api/v1/status').json()['results'] == 1
    data = client.get('/api/v1/reports/time').json()
    assert [p['package'] for p in data['packages']] == ['ccc']
    assert data['packages'][0]['factor'] == 5.0


def test_packages(client):
    assert client.get('/api/v1/versions').json() == {'versions': ['head', server.OLD_VERSION]}
    assert client.get('/api/v1/packages').json() == {'count': 3}
    assert client.post('/api/v1/packages/next').json() == {'index': 0, 'url': PKG_A}
    assert client.get('/api/v1/packages/2').json() == {'index': 2, 'url': PKG_C}
    assert client.get('/api/v1/packages/9').status_code == 404
    assert client.post('/api/v1/nodata', json={'url': PKG_B}).status_code == 200
    # PKG_B is not handed out any more
    assert [client.post('/api/v1/packages/next').json()['index'] for _ in range(3)] == [2, 0, 2]


def test_upload(client):
    r = client.post('/api/v1/results', content=RESULT_CRASH + '\nDONE')
    assert r.status_code == 201 and r.json()['package'] == 'aaa'
    assert client.post('/api/v1/info', content=INFO).status_code == 201

    crash = client.get('/api/v1/reports/crash').json()
    assert [p['package'] for p in crash['packages']] == ['aaa']
    assert crash['stack_traces'][0]['packages'] == ['aaa']
    assert client.get('/api/v1/reports/crash?packages_only=true').text == PKG_A + '\n'

    names = client.get('/api/v1/reports/names/checkLibraryFunction').json()
    assert names['names'] == [{'name': 'foo()', 'count': 2}]


def test_upload_errors(client, work_path):
    wrong_version = RESULT_CRASH.replace('head ' + server.OLD_VERSION, 'head 1.0')
    assert client.post('/api/v1/results', content=wrong_version).status_code == 422
    assert client.post('/api/v1/results', content='ftp://evil/x/../../y.tar.gz\nfoo').status_code == 400
    unknown = RESULT_CRASH.replace('/aaa/aaa_1.0', '/zzz/zzz_1.0')
    assert client.post('/api/v1/results', content=unknown).status_code == 404

    # too large data removes the existing result
    big = PKG_C + '\ncppcheck: head ' + server.OLD_VERSION + '\n' + 'x' * server.MAX_RESULT_SIZE
    assert client.post('/api/v1/results', content=big).status_code == 413
    assert not (work_path / 'donated-results' / 'ccc').exists()


def test_files_written_by_old_server_are_picked_up(client, work_path):
    (work_path / 'donated-results' / 'aaa').write_text('2026-11-27 10:00\n' + RESULT_CRASH)
    for _ in range(100):
        if client.get('/api/v1/status').json()['results'] == 2:
            break
        time.sleep(0.05)
    assert client.get('/api/v1/status').json()['results'] == 2


def test_html_pages(client):
    client.post('/api/v1/results', content=RESULT_CRASH)
    client.post('/api/v1/info', content=INFO)
    pages = ['/', '/crash.html', '/timeout.html', '/stale.html', '/diff.html', '/diff-knownConditionTrueFalse',
             '/head.html', '/headinfo.html', '/head-syntaxError', '/headtoday-syntaxError', '/headinfo-checkLibraryFunction', '/triage.html',
             '/latest.html', '/time_lt.html', '/time_gt.html', '/time_slow.html', '/clients.html',
             '/check_library_function_report.html', '/check_library_check_type_report.html', '/unknown_macro.html',
             '/value_flow_bailout_incomplete_var.html']
    for page in pages:
        r = client.get(page)
        assert r.status_code == 200, page
        assert r.headers['content-type'].startswith('text/html'), page
        assert '<script>' not in r.text, page

    assert '&lt;script&gt;' in client.get('/head-syntaxError').text
    assert client.get('/head-syntaxError?pkgs=1').text == PKG_A + '\n'
    assert 'unknownMacro' in client.get('/head.html').text


def test_html_name_pages(client):
    client.post('/api/v1/info', content=INFO)
    assert 'Function bar() should have' in client.get('/check_library-bar%28%29').text
    # '+' is a space, as in the links of donate-cpu-server.py
    assert 'configuration for unsigned int' in client.get('/check_library-unsigned+int').text
    assert 'please configure it' in client.get('/unknown_macro-FOO').text


def test_html_name_pages_packages_link(client):
    # the "packages.txt" link must give the same name as the page
    info = INFO + 'aaa/x.c:5:1: information: --check-library: There is no matching configuration for function operator+() [checkLibraryFunction]\n'
    assert client.post('/api/v1/info', content=info).status_code == 201
    for path in ['/check_library-operator%2B%28%29', '/check_library-unsigned+int']:
        page = client.get(path).text
        assert 'href="{}?pkgs=1"'.format(path) in page, path
        assert client.get(path + '?pkgs=1').text == PKG_A + '\n', path


def test_safe_path(tmp_path):
    directory = str(tmp_path)
    assert server.safe_path(directory, 'pkg') == str(tmp_path / 'pkg')
    assert server.safe_path(directory + '/', 'pkg') == str(tmp_path / 'pkg')
    for name in ('', '.', '..', '../pkg', 'a/b', '/etc/passwd', 'a/../../pkg'):
        with pytest.raises(ValueError):
            server.safe_path(directory, name)


def test_upload_invalid_package_name(work_path):
    # even if such an url is in packages.txt, nothing is written outside the result path
    url = 'ftp://ftp.de.debian.org/debian/pool/main/x/../x.orig.tar.gz'
    with open(str(work_path / 'packages.txt'), 'at') as f:
        f.write(url + '\n')
    app = server.create_app(str(work_path), rescan_interval=0.2)
    with TestClient(app) as client:
        data = RESULT_CRASH.replace(PKG_A, url)
        assert client.post('/api/v1/results', content=data).status_code == 400
        assert client.post('/api/v1/info', content=data).status_code == 400
    assert sorted(p.name for p in work_path.iterdir()) == ['donated-results', 'packages.txt', 'report-index']


def test_raw_files(client):
    client.post('/api/v1/info', content=INFO)
    r = client.get('/ccc')
    assert r.status_code == 200 and r.text == RESULT_FILE_C
    assert client.get('/info_output/aaa').status_code == 200
    assert client.get('/nonexistent').status_code == 404
    assert client.get('/..%2F..%2Fetc%2Fpasswd').status_code == 404


WARNING_OOB = "ccc/a.c:1:2: error: Array 'a[2]' accessed at index 2, which is out of bounds. [arrayIndexOutOfBounds]"
WARNING_MACRO = 'ccc/b.c:4:1: error: There is an unknown macro here somewhere. Configuration is required. ' \
                'If FOO is a macro then please configure it. [unknownMacro]'
WARNING_OLD = server.OLD_VERSION + ' ccc/c.c:1:2: style: blah [knownConditionTrueFalse]'


def triage(warning, verdict, url=PKG_C):
    return {'url': url, 'warning': warning, 'verdict': verdict}


def triage_warnings(work_path):
    return [item['warning'] for item in json.loads((work_path / 'triage.json').read_text())]


def upload_triage(client):
    r = client.post('/api/v1/triage', json=[
        triage('head ' + WARNING_OOB, 'Unintentional ; True positive - not a False positive \u00e5'),
        triage(WARNING_MACRO, 'Intentional ; False positive - x'),
        triage(WARNING_OLD, 'False positive'),
        triage(WARNING_OOB + '\n' + WARNING_OLD, 'rephrazed')])
    assert r.status_code == 200
    assert r.json() == {'added': 4, 'updated': 0, 'unchanged': 0, 'skipped': 0}


def test_triage_report(client):
    upload_triage(client)
    data = client.get('/api/v1/reports/triage').json()
    assert data['head']['message_ids'] == {
        'arrayIndexOutOfBounds': {'tp': 1, 'fp': 0, 'other': 1, 'tp_ratio': 1.0, 'fp_ratio': 0.0},
        'unknownMacro': {'tp': 0, 'fp': 1, 'other': 0, 'tp_ratio': 0.0, 'fp_ratio': 1.0},
    }
    assert data['head']['total'] == {'tp': 1, 'fp': 1, 'other': 1, 'tp_ratio': 0.5, 'fp_ratio': 0.5}
    assert list(data['old']['message_ids']) == ['knownConditionTrueFalse']
    text = client.get('/triage.html').text
    assert '/head-arrayIndexOutOfBounds' in text and '/diff-knownConditionTrueFalse' in text and '50%' in text


def test_triage_results(client):
    upload_triage(client)

    def get(query):
        return client.get('/api/v1/triage/results' + query).json()['results']

    assert len(get('')) == 4
    assert get('?verdict=fp&section=head') == [{
        'package': 'ccc', 'url': PKG_C, 'message_id': 'unknownMacro', 'section': 'head', 'warning': WARNING_MACRO,
        'verdict': 'fp', 'verdict_text': 'Intentional ; False positive - x'}]
    assert [r['warning'] for r in get('?verdict=fp&section=old')] == [WARNING_OLD]
    assert [r['verdict'] for r in get('?message_id=arrayIndexOutOfBounds')] == ['tp', 'other']
    assert get('?verdict=fp&message_id=arrayIndexOutOfBounds') == []
    for path in ('/api/v1/triage/results', '/triage_results.html'):
        assert client.get(path + '?verdict=x').status_code == 422
        assert client.get(path + '?section=x').status_code == 422


def test_triage_results_html(client):
    upload_triage(client)
    client.post('/api/v1/triage', json=[triage(WARNING_MACRO, 'False positive - <script>')])
    # the links in the triage report show as many results as the number that is clicked
    links = re.findall(r'<a href="(/triage_results[^"]+)">(\d+)</a>', client.get('/triage.html').text)
    assert len(links) == 8
    for href, count in links:
        r = client.get(html.unescape(href))
        assert r.status_code == 200
        assert '<p>{} triage results.</p>'.format(count) in r.text
    text = client.get('/triage_results.html?verdict=fp&section=head&message_id=unknownMacro').text
    assert 'False positives: unknownMacro' in text and 'ccc/b.c:4:1' in text and 'href="/ccc"' in text
    assert '&lt;script&gt;' in text and '<script>' not in text
    assert '/api/v1/triage/results?verdict=fp&amp;section=head&amp;message_id=unknownMacro' in text
    assert client.get('/triage_results.html').status_code == 200


def test_triage_merge(client, work_path):
    upload_triage(client)
    # with and without 'head' is the same warning, and notes are ignored
    r = client.post('/api/v1/triage', json=[
        triage(WARNING_OOB + '\nccc/a.c:1:1: note: array a [arrayIndexOutOfBounds]', 'False positive'),
        triage(WARNING_OLD, 'False positive'),
        triage('ccc/a.c:1:1: note: array a', 'True positive'),
        triage('no message id', 'True positive'),
        triage(WARNING_OOB, 'True positive', PKG_C.replace('ccc_1.0', 'ccc_9.0')),
        triage(WARNING_OOB, 'True positive', 'http://example.com/x.tar.gz')])
    assert r.json() == {'added': 0, 'updated': 1, 'unchanged': 1, 'skipped': 4}
    assert len(triage_warnings(work_path)) == 4
    assert client.get('/api/v1/reports/triage').json()['head']['total']['fp'] == 2

    # the triage results are loaded after a restart
    with TestClient(server.create_app(str(work_path), rescan_interval=0.2)) as client2:
        assert client2.get('/api/v1/reports/triage').json()['head']['total']['fp'] == 2


def test_triage_upload_errors(client, work_path, monkeypatch):
    for data in ('', '{}', '[{"url": "x"}]', '[{"url": "x", "warning": 1, "verdict": "x"}]', '[1'):
        assert client.post('/api/v1/triage', content=data).status_code == 422
    monkeypatch.setattr(server, 'MAX_TRIAGE_SIZE', 10)
    assert client.post('/api/v1/triage', json=[triage(WARNING_OOB, 'True positive')]).status_code == 413
    assert not (work_path / 'triage.json').exists()


def test_triage_broken_file(work_path):
    for text in ('[{', '[1]', '[{"url": "x"}]', '{"a": 1}'):
        (work_path / 'triage.json').write_text(text)
        with pytest.raises(RuntimeError):
            server.create_app(str(work_path))
        assert (work_path / 'triage.json').read_text() == text


def test_triage_removed_when_results_are_uploaded(client, work_path):
    upload_triage(client)
    results = RESULT_FILE_C.split('\n', 1)[1]

    # results for another package, or same results => nothing is removed
    assert client.post('/api/v1/results', content=RESULT_CRASH).status_code == 201
    assert client.post('/api/v1/results', content=results).status_code == 201
    assert len(triage_warnings(work_path)) == 4

    # a missing warning says nothing if there was a crash or a timeout
    for count in ('Crash! 2', '3 TO!'):
        data = results.replace('count: 3 2', 'count: ' + count).replace(WARNING_OOB, '')
        assert client.post('/api/v1/results', content=data).status_code == 201
        assert len(triage_warnings(work_path)) == 4

    # the old warning is not in the diff anymore
    data = results.replace(WARNING_OLD + '\n', '')
    assert client.post('/api/v1/results', content=data).status_code == 201
    assert triage_warnings(work_path) == [WARNING_OOB, WARNING_MACRO]

    data = data.replace(WARNING_OOB, WARNING_OOB.replace(':1:2:', ':2:2:'))
    assert client.post('/api/v1/results', content=data).status_code == 201
    assert triage_warnings(work_path) == [WARNING_MACRO]
    assert client.get('/api/v1/reports/triage').json()['head']['total']['fp'] == 1


def test_triage_removed_when_old_server_stores_results(client, work_path):
    upload_triage(client)
    (work_path / 'donated-results' / 'ccc').write_text(RESULT_FILE_C.replace(WARNING_MACRO, ''))
    for _ in range(100):
        if len(triage_warnings(work_path)) == 3:
            break
        time.sleep(0.05)
    assert WARNING_MACRO not in triage_warnings(work_path)
    assert len(triage_warnings(work_path)) == 3


def test_triage_removed_when_package_url_changes(work_path):
    new_url = PKG_C.replace('ccc_1.0', 'ccc_1.1')
    with open(str(work_path / 'packages.txt'), 'at') as f:
        f.write(new_url + '\n')
    with TestClient(server.create_app(str(work_path), rescan_interval=0.2)) as client:
        upload_triage(client)
        results = RESULT_FILE_C.split('\n', 1)[1].replace(PKG_C, new_url)
        assert client.post('/api/v1/results', content=results).status_code == 201
    assert triage_warnings(work_path) == []


def suggestions(client):
    r = client.get('/api/v1/triage/suggestions')
    assert r.status_code == 200
    assert r.json()['complete'] is True
    return r.json()['warnings']


def result_file(head, diff, count='3 2', url=PKG_C):
    return '2026-11-01 10:00\n{}\ncppcheck: head {}\ncount: {}\nelapsed-time: 1.0 1.0\nhead results:\n{}\n\ndiff:\n{}\n'.format(
        url, server.OLD_VERSION, count, '\n'.join(head), '\n'.join(diff))


def style(line, message_id='id1'):
    return 'ccc/a.c:{}:1: style: x [{}]'.format(line, message_id)


def test_triage_suggestions(client):
    assert suggestions(client) == [
        {'message_id': 'arrayIndexOutOfBounds', 'section': 'diff', 'package': 'ccc', 'url': PKG_C, 'warning': 'head ' + WARNING_OOB},
        {'message_id': 'knownConditionTrueFalse', 'section': 'diff', 'package': 'ccc', 'url': PKG_C, 'warning': WARNING_OLD},
        {'message_id': 'unknownMacro', 'section': 'head', 'package': 'ccc', 'url': PKG_C, 'warning': WARNING_MACRO},
    ]
    # the suggestions can be uploaded when there is a verdict; after that they are not suggested anymore
    items = [dict(w, verdict='True positive') for w in suggestions(client)]
    assert client.post('/api/v1/triage', json=items[:1]).json()['added'] == 1
    assert [w['warning'] for w in suggestions(client)] == [WARNING_OLD, WARNING_MACRO]
    assert client.post('/api/v1/triage', json=items[1:]).json()['added'] == 2
    assert suggestions(client) == []


def test_triage_suggestions_triaged(client):
    upload_triage(client)
    assert suggestions(client) == []


def test_triage_suggestions_selection(client, work_path, monkeypatch):
    head = [style(n) for n in range(1, 31)] + [style(n, 'id2') for n in range(1, 31)] + [style(7, 'id2')]
    head += ['ccc/a.c:1:1: debug: x [dbg]', 'ccc/a.c:9:1: note: x [id1]']
    diff = ['head ' + style(n) for n in (1, 2)] + [server.OLD_VERSION + ' ' + style(99)]
    diff += ['head ' + style(n, 'id2') for n in range(1, 21)]
    client.post('/api/v1/results', content=result_file(head, diff).split('\n', 1)[1])
    client.post('/api/v1/triage', json=[triage(style(2), 'False positive')])

    first = suggestions(client)
    id1 = [w for w in first if w['message_id'] == 'id1']
    id2 = [w for w in first if w['message_id'] == 'id2']
    assert len(first) == 10 and len(id1) == 5 and len(id2) == 5
    # all the diff warnings without triage result, and then head warnings. No duplicates.
    assert {w['warning'] for w in id1 if w['section'] == 'diff'} == {'head ' + style(1), server.OLD_VERSION + ' ' + style(99)}
    assert len({w['warning'] for w in id1 if w['section'] == 'head'} - {style(1), style(2)}) == 3
    # enough warnings in the diff
    assert {w['section'] for w in id2} == {'diff'}
    assert len({w['warning'] for w in id2}) == 5

    # same list the same day, new random list the next day
    assert suggestions(client) == first
    monkeypatch.setattr(server, 'today_str', lambda: '2100-01-01')
    lists = [suggestions(client)]
    assert suggestions(client) == lists[0]
    for day in range(2, 7):
        monkeypatch.setattr(server, 'today_str', lambda day=day: '2100-01-0{}'.format(day))
        lists.append(suggestions(client))
    assert any(x != first for x in lists)


@pytest.mark.parametrize('old,new', [
    ('count: 3 2', 'count: Crash! 2'),
    ('count: 3 2', 'count: 3 TO!'),
    ('cppcheck: head ' + server.OLD_VERSION, 'cppcheck: head 1.0'),
    ('ccc_1.0', 'ccc_9.0')])
def test_triage_suggestions_ignored_results(work_path, old, new):
    # incomplete results, results for another old version, unknown package url
    assert old in RESULT_FILE_C
    (work_path / 'donated-results' / 'ccc').write_text(RESULT_FILE_C.replace(old, new))
    with TestClient(server.create_app(str(work_path), rescan_interval=0.2)) as client:
        for _ in range(100):
            if client.get('/api/v1/status').json()['index_ready']:
                break
            time.sleep(0.05)
        assert client.get('/api/v1/status').json()['results'] == 1
        assert suggestions(client) == []


def test_triage_suggestions_index_not_ready(work_path):
    # without lifespan the index is not built => incomplete and not reused
    client = TestClient(server.create_app(str(work_path)))
    data = client.get('/api/v1/triage/suggestions').json()
    assert data['complete'] is False and data['warnings'] == []
    with client:
        for _ in range(100):
            if client.get('/api/v1/status').json()['index_ready']:
                break
            time.sleep(0.05)
        assert len(suggestions(client)) == 3


def test_random_order():
    rng = server.random.Random(1)
    assert list(server.random_order(0, rng)) == []
    orders = {tuple(server.random_order(4, rng)) for _ in range(1000)}
    assert len(orders) == 24
    assert all(sorted(order) == [0, 1, 2, 3] for order in orders)
