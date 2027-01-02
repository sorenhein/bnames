#!/usr/bin/env python3
"""Flag wbf.txt blocks whose country and NBO lines are out of order.

Usage:
  python3 check_order.py wbf.txt report.txt [countries.txt]

Reads only.  The order checked:
  1. The COUNTRY_DEPRECATED lines come right after COUNTRY and are
     sorted alphabetically.
  2. The NBO, NBO_RANK and NBO_INDEX lines are one run, right after
     WBF (and any WBF_DEPRECATED and WBF_DELETED lines).
  3. That run is in the order of the COUNTRY and COUNTRY_DEPRECATED
     lines, by the WBF code of each country (INA for Indonesia).
  4. (Not an order, but it stops 3.)  Each of those NBO lines is of a
     country that the block has.
countries.txt defaults to the one in src/resources.
"""

import os
import re
import sys

NBO_TAGS = ('NBO', 'NBO_RANK', 'NBO_INDEX')
AFTER_WBF = ('WBF_DEPRECATED', 'WBF_DELETED')

KINDS = [
    ('deprecated_place', 'COUNTRY_DEPRECATED not right after COUNTRY'),
    ('deprecated_sort', 'COUNTRY_DEPRECATED not sorted alphabetically'),
    ('nbo_place', 'NBO lines not one run right after WBF'),
    ('nbo_order', 'NBO lines not in the order of the countries'),
    ('nbo_country', 'NBO line of a country that the block does not have'),
]


def read_countries(path):
    codes = {}
    with open(path, encoding='utf-8') as f:
        for line in f:
            if line.startswith('#') or not line.strip():
                continue
            fields = line.rstrip('\n').split(',')
            if len(fields) >= 4 and fields[2] and fields[3]:
                codes[fields[2]] = fields[3]
                for alias in fields[5:6]:
                    for a in alias.split('|'):
                        if a:
                            codes.setdefault(a, fields[3])
    return codes


def tag(line):
    return line.split(' ', 1)[0]


def check(block, codes):
    """The kinds of disorder in a block, each with a detail."""
    found = []
    tags = [tag(x) for x in block]

    # 1.
    c = [k for k, t in enumerate(tags) if t == 'COUNTRY']
    dep = [k for k, t in enumerate(tags) if t == 'COUNTRY_DEPRECATED']
    if dep and c:
        if dep != list(range(c[0] + 1, c[0] + 1 + len(dep))):
            found.append(('deprecated_place', ''))
        names = [block[k].split(' ', 1)[1] for k in dep]
        if names != sorted(names):
            found.append(('deprecated_sort', ', '.join(names)))

    # 2.
    nbo = [k for k, t in enumerate(tags) if t in NBO_TAGS]
    w = [k for k, t in enumerate(tags) if t == 'WBF']
    if nbo and w:
        start = w[0] + 1
        while start < len(tags) and tags[start] in AFTER_WBF:
            start += 1
        if nbo != list(range(start, start + len(nbo))):
            found.append(('nbo_place', ''))

    # 3. and 4.
    order = []
    for k in c + dep:
        name = block[k].split(' ', 1)[1]
        order.append(codes.get(name, '?' + name))
    ranks, missing = [], []
    for k in nbo:
        code = block[k].split(' ', 1)[1][:3]
        if code in order:
            ranks.append(order.index(code))
        else:
            missing.append(block[k])
    if missing:
        found.append(('nbo_country', '; '.join(missing)))
    if ranks != sorted(ranks):
        found.append(('nbo_order', ', '.join(
            block[k].split(' ', 1)[1][:3] for k in nbo)))
    return found


def main():
    if len(sys.argv) not in (3, 4):
        sys.exit(__doc__)
    wbf, report = sys.argv[1:3]
    here = os.path.dirname(os.path.abspath(__file__))
    countries = (sys.argv[3] if len(sys.argv) == 4 else
        os.path.join(here, '..', '..', 'src', 'resources', 'countries.txt'))
    codes = read_countries(countries)

    with open(wbf, encoding='utf-8') as f:
        lines = f.read().split('\n')

    flagged = {k: [] for k, _ in KINDS}
    i, n = 0, len(lines)
    while i < n:
        if not lines[i].startswith('NAME '):
            i += 1
            continue
        j = i
        while j < n and lines[j] != '':
            j += 1
        block = lines[i:j]
        w = [x.split()[1] for x in block if re.fullmatch(r'WBF \d+', x)]
        head = 'line {} | WBF {} | {}'.format(i + 1, w[0] if w else '?',
            block[0][5:])
        for kind, detail in check(block, codes):
            flagged[kind].append(head + (' | ' + detail if detail else ''))
        i = j

    with open(report, 'w', encoding='utf-8') as f:
        f.write('# wbf.txt blocks out of the defined order, by kind.\n')
        f.write('# Made by check_order.py, which changes nothing.\n\n')
        for kind, title in KINDS:
            f.write('## {} ({})\n'.format(title, len(flagged[kind])))
            for line in flagged[kind]:
                f.write(line + '\n')
            f.write('\n')
    for kind, title in KINDS:
        print('{:5d}  {}'.format(len(flagged[kind]), title))


if __name__ == '__main__':
    main()
