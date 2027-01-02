#!/usr/bin/env python3
"""Give WBF players the NBO number of a country from its national list.

Usage:
  python3 add_nbo.py COUNTRY pairs.txt wbf.txt out.txt [countries.txt]

COUNTRY is the display name as in wbf.txt and countries.txt, such as
Australia.  pairs.txt is either a piece of a wbf_reverse.txt or
wbf_match.txt report (an "ID n | ..." line followed by a "  WBF m | ..."
line), or plain lines "ID WBF".  countries.txt defaults to the one in
src/resources.

For each pair, in the block of WBF m:
  1. COUNTRY_DEPRECATED COUNTRY is added unless the block already has
     COUNTRY or COUNTRY_DEPRECATED COUNTRY.  It goes into the run of
     COUNTRY_DEPRECATED lines after COUNTRY, before the first one that
     sorts after it.
  2. A placeholder NBO CODE&... becomes NBO CODE<n>, with CODE the WBF
     code of the country (INA for Indonesia) and n the ID without
     leading zeros.  Without one, NBO CODE<n> is added among the NBO,
     NBO_RANK and NBO_INDEX lines in the order of the COUNTRY and
     COUNTRY_DEPRECATED lines, or after WBF if there are none.  An NBO
     number of the country that is already there is left alone (and
     reported if it differs).

Nothing else changes.  A summary and the unusual cases go to stdout.
"""

import os
import re
import sys
from collections import Counter

NBO_RE = re.compile(r'^(NBO|NBO_RANK|NBO_INDEX) ([A-Z]{3})')


def read_countries(path):
    """Display name -> WBF code."""
    codes = {}
    with open(path, encoding='utf-8') as f:
        for line in f:
            if line.startswith('#') or not line.strip():
                continue
            fields = line.rstrip('\n').split(',')
            if len(fields) >= 4 and fields[2] and fields[3]:
                codes[fields[2]] = fields[3]
    return codes


def read_pairs(path):
    """[(ID, WBF number)] from a report piece or plain pairs."""
    pairs = []
    id_pending = None
    with open(path, encoding='utf-8') as f:
        for line in f:
            m = re.match(r'^ID (\S+) \|', line)
            if m:
                id_pending = m.group(1)
                continue
            m = re.match(r'^\s+WBF (\d+) \|', line)
            if m and id_pending is not None:
                pairs.append((id_pending, m.group(1)))
                id_pending = None
                continue
            m = re.match(r'^\s*(\S+)\s+(\d+)\s*$', line)
            if m:
                pairs.append((m.group(1), m.group(2)))
    return pairs


def clean_id(i):
    return str(int(i)) if i.isdigit() else i


def add_deprecated(block, country, notes):
    """Step 1.  Returns True if a line was added."""
    c = [k for k, x in enumerate(block) if x.startswith('COUNTRY ')]
    if not c:
        notes.append('no COUNTRY line')
        return False
    if block[c[0]] == 'COUNTRY ' + country:
        return False
    k = c[0] + 1
    while k < len(block) and block[k].startswith('COUNTRY_DEPRECATED '):
        name = block[k][len('COUNTRY_DEPRECATED '):]
        if name == country:
            return False
        if name > country:
            break
        k += 1
    # Also look past k, as the run need not be sorted.
    j = k
    while j < len(block) and block[j].startswith('COUNTRY_DEPRECATED '):
        if block[j] == 'COUNTRY_DEPRECATED ' + country:
            return False
        j += 1
    block.insert(k, 'COUNTRY_DEPRECATED ' + country)
    return True


def set_nbo(block, country, code, num, codes, notes):
    """Step 2.  Returns 'replace', 'add', 'same' or 'differs'."""
    real = re.compile(r'^NBO ' + code + r'(?!&)(\S+)$')
    holder = re.compile(r'^NBO ' + code + r'&\d+$')
    for k, x in enumerate(block):
        if holder.match(x):
            block[k] = 'NBO ' + code + num
            return 'replace'
    for x in block:
        m = real.match(x)
        if m:
            if m.group(1) == num:
                return 'same'
            notes.append('has ' + x + ', list ID ' + num)
            return 'differs'

    # The countries in block order, as WBF codes.
    order = []
    for x in block:
        if x.startswith('COUNTRY ') or x.startswith('COUNTRY_DEPRECATED '):
            name = x.split(' ', 1)[1]
            order.append(codes.get(name))
    rank = order.index(code) if code in order else len(order)

    w = [k for k, x in enumerate(block) if re.fullmatch(r'WBF \d+', x)]
    nbo = [k for k, x in enumerate(block) if NBO_RE.match(x)]
    pos = None
    for k in nbo:
        other = NBO_RE.match(block[k]).group(2)
        if other not in order:
            notes.append('NBO of a country not in the block: ' + block[k])
            continue
        if order.index(other) > rank:
            pos = k
            break
    if pos is None:
        pos = (nbo[-1] + 1) if nbo else (w[0] + 1)
    block.insert(pos, 'NBO ' + code + num)
    return 'add'


def main():
    if len(sys.argv) not in (5, 6):
        sys.exit(__doc__)
    country, pairs_file, wbf_in, wbf_out = sys.argv[1:5]
    here = os.path.dirname(os.path.abspath(__file__))
    countries_file = (sys.argv[5] if len(sys.argv) == 6 else
        os.path.join(here, '..', '..', 'src', 'resources', 'countries.txt'))

    codes = read_countries(countries_file)
    if country not in codes:
        sys.exit(country + ' is not a display name in ' + countries_file)
    code = codes[country]

    pairs = read_pairs(pairs_file)
    want = {}
    for i, w in pairs:
        if w in want and want[w] != clean_id(i):
            print('WBF', w, 'has two IDs:', want[w], clean_id(i))
        want[w] = clean_id(i)
    ids = Counter(want.values())
    for i, n in ids.items():
        if n > 1:
            print('ID', i, 'is given to', n, 'WBF players')

    with open(wbf_in, encoding='utf-8') as f:
        lines = f.read().split('\n')

    out, count, seen = [], Counter(), set()
    i, n = 0, len(lines)
    while i < n:
        if not lines[i].startswith('NAME '):
            out.append(lines[i])
            i += 1
            continue
        j = i
        while j < n and lines[j] != '':
            j += 1
        block = lines[i:j]
        w = [x.split()[1] for x in block if re.fullmatch(r'WBF \d+', x)]
        if w and w[0] in want:
            seen.add(w[0])
            notes = []
            if add_deprecated(block, country, notes):
                count['COUNTRY_DEPRECATED added'] += 1
            count['NBO ' + set_nbo(block, country, code, want[w[0]],
                codes, notes)] += 1
            for note in notes:
                print('WBF', w[0], block[0][5:] + ':', note)
        out.extend(block)
        i = j

    for w in want:
        if w not in seen:
            print('WBF', w, 'not found')

    with open(wbf_out, 'w', encoding='utf-8') as f:
        f.write('\n'.join(out))

    print(len(want), 'pairs;', ', '.join(
        k + ' ' + str(v) for k, v in sorted(count.items())))


if __name__ == '__main__':
    main()
