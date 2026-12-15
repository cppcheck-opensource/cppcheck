// Unit tests for the DOM-free helpers of the Cppcheck Explorer report (JS_LIB in reports/explorer/report.py).
//
// Run through pytest: python -m pytest test/tools/explorer/explorer_js_test.py
// or directly:        EXPLORER_LIB=/path/to/lib.js node --test test/tools/explorer/lib.test.js
// where lib.js contains report.JS_LIB.

'use strict';

const test = require('node:test');
const assert = require('node:assert/strict');

if (!process.env.EXPLORER_LIB)
  throw new Error('EXPLORER_LIB is not set, it should be the path of a file containing report.JS_LIB');
const L = require(process.env.EXPLORER_LIB);

// highlight a whole source file the way the code view does it
function hlLines(lines) {
  const st = { block: false };
  return lines.map(l => L.hl(l, st));
}

test('esc', () => {
  assert.equal(L.esc('<a href="x">\'&\'</a>'), '&lt;a href=&quot;x&quot;&gt;&#39;&amp;&#39;&lt;/a&gt;');
  assert.equal(L.esc(42), '42');
  assert.equal(L.esc(''), '');
});

test('basename', () => {
  assert.equal(L.basename('src/lib/a.cpp'), 'a.cpp');
  assert.equal(L.basename('C:\\src\\a.cpp'), 'a.cpp');
  assert.equal(L.basename('a.cpp'), 'a.cpp');
});

test('cap', () => {
  assert.equal(L.cap('error'), 'Error');
  assert.equal(L.cap(''), '');
});

test('pct', () => {
  assert.equal(L.pct(1, 3), '33%');
  assert.equal(L.pct(1, 20), '5.0%');
  assert.equal(L.pct(3, 3), '100%');
  assert.equal(L.pct(0, 0), '0%');
});

test('fmtShort', () => {
  assert.equal(L.fmtShort(0), '0');
  assert.equal(L.fmtShort(999), '999');
  assert.equal(L.fmtShort(1000), '1k');
  assert.equal(L.fmtShort(1500), '1.5k');
  assert.equal(L.fmtShort(12345), '12k');
});

test('countBy', () => {
  const m = L.countBy(['a', 'b', 'a'], x => x);
  assert.deepEqual([...m.entries()], [['a', 2], ['b', 1]]);
});

test('yAxis', () => {
  assert.deepEqual(L.yAxis(37), { top: 40, ticks: [0, 10, 20, 30, 40] });
  assert.deepEqual(L.yAxis(0), { top: 1, ticks: [0, 1] });
  assert.deepEqual(L.yAxis(4), { top: 4, ticks: [0, 1, 2, 3, 4] });
  for (const max of [1, 7, 99, 1234, 98765]) {
    const { top, ticks } = L.yAxis(max);
    assert.ok(top >= max, `top ${top} < max ${max}`);
    assert.ok(ticks.length >= 2 && ticks.length <= 6, `${ticks.length} ticks for max ${max}`);
  }
});

test('highlightMatch', () => {
  assert.equal(L.highlightMatch('<x>', ''), '&lt;x&gt;');
  // case-insensitive, the text keeps its case
  assert.equal(L.highlightMatch('Null pointer null', 'null'), '<mark>Null</mark> pointer <mark>null</mark>');
  // regex characters in the search are literal
  assert.equal(L.highlightMatch('a.b axb', 'a.b'), '<mark>a.b</mark> axb');
  assert.equal(L.highlightMatch('f(x) [y]', '(x)'), 'f<mark>(x)</mark> [y]');
  // matches and the text around them are escaped
  assert.equal(L.highlightMatch('a<b> <b>', '<b>'), 'a<mark>&lt;b&gt;</mark> <mark>&lt;b&gt;</mark>');
});

test('tipInner is markup for el.dataset.tip', () => {
  assert.equal(L.tipInner('Line 1', [[null, 'uninitvar', 'error']]),
    '<div class="tt-title">Line 1</div><div class="tt-row">uninitvar<b>error</b></div>');
  assert.equal(L.tipInner('t', [['red', 'a', 'b']]),
    '<div class="tt-title">t</div><div class="tt-row"><span class="dot" style="background:red"></span>a<b>b</b></div>');
  // text is escaped
  assert.equal(L.tipInner('a<b', [[null, 'x&y', '"z"']]),
    '<div class="tt-title">a&lt;b</div><div class="tt-row">x&amp;y<b>&quot;z&quot;</b></div>');
});

test('tipHtml is tipInner escaped for a data-tip="..." attribute', () => {
  const rows = [['var(--sev-error)', 'a<b', '1']];
  const attr = L.tipHtml('T"', rows);
  assert.ok(!/[<>"]/.test(attr), attr);
  assert.equal(attr, L.esc(L.tipInner('T"', rows)));
});

test('scanBlock', () => {
  assert.equal(L.scanBlock('int a;', false), false);
  assert.equal(L.scanBlock('int a; /* x', false), true);
  assert.equal(L.scanBlock('/* x */ int a;', false), false);
  assert.equal(L.scanBlock('x */ y', true), false);
  assert.equal(L.scanBlock('still in comment', true), true);
  assert.equal(L.scanBlock('// /*', false), false);
  assert.equal(L.scanBlock('s = "/*";', false), false);
  assert.equal(L.scanBlock('c = \'"\'; /*', false), true);
  assert.equal(L.scanBlock('s = "\\" /*";', false), false);
});

test('hl: tokens', () => {
  assert.equal(L.hl('return x;', { block: false }), '<span class="t-kw">return</span> x;');
  assert.equal(L.hl('int f(void)', { block: false }),
    '<span class="t-ty">int</span> <span class="t-fn">f</span>(<span class="t-ty">void</span>)');
  assert.equal(L.hl('x = 0x1F;', { block: false }), 'x = <span class="t-nu">0x1F</span>;');
  assert.equal(L.hl("x = 1'000'000;", { block: false }), 'x = <span class="t-nu">1&#39;000&#39;000</span>;');
  assert.equal(L.hl('s = "a\\"b";', { block: false }), 's = <span class="t-st">&quot;a\\&quot;b&quot;</span>;');
  assert.equal(L.hl("c = '\\'';", { block: false }), 'c = <span class="t-st">&#39;\\&#39;&#39;</span>;');
  assert.equal(L.hl('x; // a <b>', { block: false }), 'x; <span class="t-co">// a &lt;b&gt;</span>');
});

test('hl: code is escaped', () => {
  assert.equal(L.hl('a<b && c>d', { block: false }), 'a&lt;b &amp;&amp; c&gt;d');
  assert.equal(L.hl('"<script>"', { block: false }), '<span class="t-st">&quot;&lt;script&gt;&quot;</span>');
  assert.equal(L.hl('x'.repeat(3001) + '<', { block: false }), 'x'.repeat(3001) + '&lt;');
});

test('hl: preprocessor', () => {
  assert.equal(L.hl('#include <stdio.h>', { block: false }),
    '<span class="t-pp">#include</span> <span class="t-st">&lt;stdio.h&gt;</span>');
  assert.equal(L.hl('  #  include "a.h"', { block: false }),
    '<span class="t-pp">  #  include</span> <span class="t-st">&quot;a.h&quot;</span>');
  assert.equal(L.hl('#define N 10', { block: false }),
    '<span class="t-pp">#define</span> N <span class="t-nu">10</span>');
});

test('hl: block comment over several lines', () => {
  assert.deepEqual(hlLines(['int a; /* one', 'two', 'three */ int b;']), [
    '<span class="t-ty">int</span> a; <span class="t-co">/* one</span>',
    '<span class="t-co">two</span>',
    '<span class="t-co">three */</span> <span class="t-ty">int</span> b;',
  ]);
  // a comment that ends on the same line does not leak into the next line
  assert.deepEqual(hlLines(['/* x */ a;', 'b;']), ['<span class="t-co">/* x */</span> a;', 'b;']);
  // "/*" inside a string does not start a comment
  assert.deepEqual(hlLines(['s = "/*";', 'b;']), ['s = <span class="t-st">&quot;/*&quot;</span>;', 'b;']);
});

test('hl and scanBlock agree on where block comments end', () => {
  // the code view renders chunks lazily and uses scanBlock() to find the state at the start of a chunk
  const lines = [
    'int a; /* x', 'y */ int b; // /*', 's = "/*"; /* z', '*/', '/**/ c /*', 'd */',
    // a ' that is not a character literal
    "int x = 1'000; /* start of comment", '*/',
    "#include <a'b> /* x", '*/',
    "#include \"a'b\" /* x", '*/',
    "char c = 'a'; /* x", '*/',
    "c = '\\''; /* x", '*/',
    // unterminated literals
    "#error don't /* x", 's = "abc /* x',
    // a line that is too long to highlight
    'x'.repeat(3001) + ' /* x', 'y */ z',
    '/* a */ /* b */ /*', '*/ /* */',
  ];
  const st = { block: false };
  let block = false;
  for (const l of lines) {
    L.hl(l, st);
    block = L.scanBlock(l, block);
    assert.equal(st.block, block, `after line ${JSON.stringify(l)}`);
  }
});

test('scanBlock: digit separators and header names', () => {
  assert.equal(L.scanBlock("int x = 1'000; /* start of comment", false), true);
  assert.equal(L.scanBlock("#include <a'b> /* x", false), true);
  assert.equal(L.scanBlock("int x = 1'000; // /*", false), false);
});

test('hl: a block comment in a long line continues on the next line', () => {
  const st = { block: false };
  L.hl('x'.repeat(3001) + ' /* x', st);
  assert.equal(st.block, true);
  assert.equal(L.hl('y */ z', st), '<span class="t-co">y */</span> z');
});

test('hl: preprocessor line with a line separator character', () => {
  assert.equal(L.hl('#define A   B', { block: false }), '<span class="t-pp">#define</span> A   B');
});
