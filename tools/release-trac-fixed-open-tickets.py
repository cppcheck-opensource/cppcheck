#!/usr/bin/env python3
"""Check that Trac tickets referenced by commits since the last tag are closed.

Runs `git log <latest tag>..HEAD`, extracts referenced Trac ticket numbers
from each commit message (e.g. "Fix #15028", "Trac #5935", "ticket 8442"),
looks up each ticket's status on trac.cppcheck.net, and prints the full
commit message for any commit whose ticket is not closed.

Trac does not allow anonymous ticket export, so the script prompts for a Trac
username and password and logs in first.
"""

import argparse
import csv
import getpass
import http.cookiejar
import io
import re
import subprocess
import sys
import urllib.error
import urllib.parse
import urllib.request

TRAC_BASE = 'https://trac.cppcheck.net'

# Applied (in order) to the commit message with the trailing GitHub PR
# reference (e.g. "(#8851)") stripped from the subject line.
TICKET_PATTERNS = [
    re.compile(r'\btrac\s*#?\s*(\d+)\b', re.IGNORECASE),
    re.compile(r'\bticket\s*#?\s*(\d+)\b', re.IGNORECASE),
    re.compile(r'#(\d+)\b'),
]

# GitHub appends "(#NNNN)" (the PR number) to the end of squash-merged
# commit subjects; strip it so it isn't mistaken for a Trac ticket ref.
PR_SUFFIX = re.compile(r'\s*\(#\d+\)\s*$')


def latest_tag():
    r = subprocess.run(
        ['git', 'describe', '--tags', '--abbrev=0'],
        capture_output=True, text=True, check=False,
    )
    if r.returncode == 0:
        return r.stdout.strip()

    # 'git describe' requires the tag to be an ancestor of HEAD, which can
    # fail on a shallow clone. Fall back to the highest version tag.
    print('Warning: git describe failed, falling back to highest version tag '
          f'({r.stderr.strip()})', file=sys.stderr)
    r = subprocess.run(
        ['git', 'tag', '--sort=-v:refname'],
        capture_output=True, text=True, check=True,
    )
    tags = r.stdout.splitlines()
    if not tags:
        print('Error: no tags found', file=sys.stderr)
        sys.exit(1)
    return tags[0]


def get_commits(rev_range):
    out = subprocess.run(
        ['git', 'log', rev_range, '--format=%H%x1f%B%x1e'],
        capture_output=True, text=True, check=True,
    ).stdout
    commits = []
    for chunk in out.split('\x1e'):
        chunk = chunk.strip('\n')
        if not chunk:
            continue
        h, msg = chunk.split('\x1f', 1)
        commits.append((h, msg))
    return commits


def extract_ticket_numbers(message):
    # Ticket references live in the commit subject; the body can contain
    # unrelated "#N" text (e.g. stack trace frames like "#0 0x...") that
    # would otherwise be mistaken for ticket refs.
    subject = message.splitlines()[0] if message else ''
    subject = PR_SUFFIX.sub('', subject)
    found = []
    for pat in TICKET_PATTERNS:
        for m in pat.finditer(subject):
            n = m.group(1)
            if n not in found:
                found.append(n)
    return found


def trac_login():
    """Prompt for Trac credentials, log in and return an opener with the session cookie."""
    jar = http.cookiejar.CookieJar()
    opener = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(jar))
    login_url = f'{TRAC_BASE}/login'

    try:
        with opener.open(login_url, timeout=15) as resp:
            page = resp.read().decode('utf-8', errors='replace')
    except OSError as e:
        print(f'Error: could not open the Trac login page: {e}', file=sys.stderr)
        sys.exit(1)
    m = re.search(r'name="__FORM_TOKEN" value="([^"]+)"', page)
    if not m:
        print('Error: could not find the form token on the Trac login page', file=sys.stderr)
        sys.exit(1)

    print('Trac username: ', end='', file=sys.stderr, flush=True)
    username = input()
    password = getpass.getpass('Trac password: ')

    data = urllib.parse.urlencode({
        '__FORM_TOKEN': m.group(1),
        'referer': TRAC_BASE,
        'username': username,
        'password': password,
    }).encode()
    try:
        with opener.open(login_url, data=data, timeout=15):
            pass
    except OSError as e:
        print(f'Error: Trac login failed: {e}', file=sys.stderr)
        sys.exit(1)

    if not any(c.name == 'trac_auth' for c in jar):
        print('Error: Trac login failed', file=sys.stderr)
        sys.exit(1)
    return opener


def ticket_status(opener, ticket_id, cache):
    if ticket_id in cache:
        return cache[ticket_id]
    url = f'{TRAC_BASE}/ticket/{ticket_id}?format=csv'
    try:
        with opener.open(url, timeout=15) as resp:
            data = resp.read().decode('utf-8-sig')
    except urllib.error.URLError as e:
        print(f'Warning: failed to fetch ticket #{ticket_id}: {e}', file=sys.stderr)
        cache[ticket_id] = None
        return None
    row = next(csv.DictReader(io.StringIO(data)), None)
    status = row['status'] if row else None
    cache[ticket_id] = status
    return status


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--from-tag', help='starting tag/rev (default: latest tag)')
    parser.add_argument('--to', default='HEAD', help='ending rev (default: HEAD)')
    args = parser.parse_args()

    from_rev = args.from_tag or latest_tag()
    rev_range = f'{from_rev}..{args.to}'
    print(f'Checking commits in {rev_range}', file=sys.stderr)

    commits = get_commits(rev_range)
    opener = None  # log in on the first ticket lookup, so no credentials are needed without tickets
    cache = {}
    checked_tickets = set()
    open_commits = 0

    for h, msg in commits:
        tickets = extract_ticket_numbers(msg)
        for t in tickets:
            checked_tickets.add(t)
            if opener is None:
                opener = trac_login()
            status = ticket_status(opener, t, cache)
            if status is None:
                print(f'--- Ticket #{t} status UNKNOWN (commit {h[:10]}) ---')
                print(msg.rstrip('\n'))
                print()
                open_commits += 1
            elif status != 'closed':
                print(f'--- Ticket #{t} is OPEN (status: {status}) (commit {h[:10]}) ---')
                print(msg.rstrip('\n'))
                print()
                open_commits += 1

    print(f'Checked {len(checked_tickets)} ticket(s) referenced in {len(commits)} commit(s).', file=sys.stderr)
    if open_commits:
        print(f'{open_commits} commit(s) reference a ticket that is not closed.', file=sys.stderr)
        sys.exit(1)
    print('All referenced tickets are closed.', file=sys.stderr)


if __name__ == '__main__':
    main()
