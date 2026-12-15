
# Report

## Overview

This folder contains a script report.py that converts a cppcheck xml report into a html report.

Only the python standard libraries are used. No extra dependencies shall be needed.

The html report is interactive, there are toggle buttons and stuff. 

## Performance

Very important. The report needs to be responsive for large projects with thousands of warnings. It's preferable that multiple files are created instead of a single HTML that contains everything.

## Themes

There will be different themes. light/dark/etc

## Dashboard

A dashboard shows an overview of warnings. The dashboard is designed for a team-leader that wants to see status. The dashboard should primarily present information in graphs.

### Sections

- Executive summary: A text summary. Green/Red Badge if there are undefined behavior. A Green/red badge if there are security/safety issues (misra/cert). The badge is gray if misra/cert was not checked.
- Product filter strip:  Buttons per "product". Products are guessed from the directory (src/core/ becomes "Core"), or set with --product-map. Clicking one filters the whole dashboard. Hide this if all source files are in the same folder.
- If several reports are provided we can show trend graphs.
- Show graphs both for "new" warnings and "all" warnings.
- 5 KPI tiles: Errors, warnings, style+perf+portability, total and affected files, with "+N vs previous".
- Quality trend over time: Line chart of total/errors/warnings across snapshots (--history DIR or --snapshot). With "new" warnings selected it shows the new warnings in each report, compared with the report before. Hide this if there is only 1 result file.
- Warnings by product: Bar chart. Hide this if there is only one product, or if a product is selected.
- Risk domain breakdown: Bar chart of IDs grouped into made-up groups ("Memory & Crash Safety", "Security", "Maintainability"…) by keyword matching or by CWE.
- If there are metrics then show some summary about that.

## Result details

There is a result details view. All results are shown here. It's possible to toggle different warnings severities. It's possible to toggle IDs.

All warnings are shown in a list and if a warning is clicked the related code is shown in a tab.

## Metrics

If there are metrics, a metrics report.

# Baseline : New and old warnings

Each warning has a hash in the xml report, if old baseline report(s) are provided then those warnings are "old". A warning in a new report is "new" if its hash does not match any baseline warning.

It should be indicated in the dashboard how many new/old warnings there are. It should be possible to see if warnings are new in the results view and it should be possible to hide old warnings.

## Classification/guideline mode (MISRA, CERT, Cppcheck Premium)

When the XML has classification attributes, the report switches to a different mode:

- In the results list the severity is replaced by Classification and Guideline columns. Click on a column header to sort.
- A filter bar for Mandatory, Required, Advisory, Document, Disapplied and L1/L2/L3 replaces the severity filter. Classifications that are not used in the report are disabled.
- The dashboard graphs and KPI tiles use the classification instead of the severity, and there is a graph of the most violated guidelines.
- The severity is still shown in the warning details.


# Usage

    cppcheck --xml ... 2> results.xml
    python3 report.py results.xml -o cppcheck-report

    # mark new/old warnings by comparing with a previous report
    python3 report.py results.xml --baseline old-results.xml -o cppcheck-report

    # trend graphs: older reports in a directory (results-2026-05-01.xml, ...)
    python3 report.py results.xml --history history -o cppcheck-report

    # metrics (Cppcheck Premium)
    cppcheck --premium=metrics --xml-version=3 ... 2> results.xml
    python3 report.py results.xml -o cppcheck-report

Then open `cppcheck-report/index.html` in a browser.

Options:

 * `-o DIR`, `--output-dir DIR` directory where the report is written (default: cppcheck-report)
 * `--xml FILE` xml report (xml files can also be given as positional arguments)
 * `--baseline FILE` baseline xml report, warnings that are not in the baseline are new (can be given several times). `--old` is an alias. If it is not given, the newest `--history`/`--snapshot` report is used.
 * `--history DIR` directory with older xml reports for the trend graphs. They are ordered by the date in the file name (`results-2026-05-01.xml`), or by file time.
 * `--snapshot FILE` older xml report for the trend graphs (can be given several times, oldest first)
 * `--product-map FILE` json file that maps path prefixes to product names: `{"src/core": "Core", "lib/net": "Network"}`. Without it, products are guessed from the first directory below the common source directory (`src/core/x.cpp` becomes "Core").
 * `--metrics-thresholds FILE` json file with metric thresholds, overrides the defaults: `{"cyclomaticComplexity": {"max": 15}, "HISCOMF": {"min": 10}}`
 * `--source-dir DIR` where the source files are located (can be given several times). By default the current directory and the directories of the xml files are searched.
 * `--source-encoding ENCODING` encoding of the source files (default: utf-8)
 * `--title TITLE` report title
 * `--theme THEME` default theme: light, apple, microsoft, dark, midnight, solarized (the viewer can switch theme in the report)

## Report directory

    index.html          open this in a browser
    report.css
    report.js
    data/results.js     all warnings, trend data
    data/metrics.js     metrics (if the xml has metrics), loaded when needed
    data/src/<n>.js     source code, one file per source file, loaded when it is shown

The report works directly from the file system (no web server needed). Copy the whole directory to share it.

## Combining several XML files

Multiple xml files can be provided: `--xml file1.xml --xml file2.xml`. Duplicate warnings (same hash and location) are only shown once.

## Metric thresholds

The default thresholds are the HIS limits (same as Cppcheck Premium `HISReport.py`):

| Metric | Id | Threshold |
|---|---|---|
| Cyclomatic complexity v(G) | cyclomaticComplexity | max 10 |
| Statements STMT | HISStmt | max 50 |
| Execution paths PATH | HISPath | max 80 |
| Nesting depth LEVEL | HISLevel | max 4 |
| Called functions CALLS | HISCall | max 7 |
| Calling functions CALLING | HISCalling | max 5 |
| Parameters PARAM | HISParam | max 5 |
| Return points RETURN | HISReturn | max 1 |
| Goto statements GOTO | HISGoto | max 0 |
| Language scope VOCF | HISVOCF | max 4 (computed from HISVocf_N / HISVocf_D) |
| Comment density COMF % | HISCOMF | min 20 (computed from HISComment / HISStmtFile) |

They can be changed with `--metrics-thresholds`.

