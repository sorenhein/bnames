#!/usr/bin/env python3
# Split the Indian names into First|Last|Title, with flags for odd ones.
import re
import sys

SRC = sys.argv[1]

# Title words, normalized.  Multi-word ranks are kept as several words.
TITLE = {
    'dr': 'Dr.', 'prof': 'Prof.', 'capt': 'Capt', 'col': 'Col.',
    'lt': 'Lt.', 'maj': 'Maj.', 'brig': 'Brig.', 'cdr': 'Cdr',
    'wg': 'Wg', 'gp': 'Gp', 'cmde': 'Cmde', 'lt.col': None,
}
GENDER_WORD = {'mrs': 'F', 'mr': 'M', 'smt': 'F', 'miss': 'F', 'ms': 'F'}


def fix_case(w):
    if w.isupper() and len(w) > 3:
        return w.capitalize()
    if w[0].islower():
        return w[0].upper() + w[1:]
    return w


def process(raw):
    flags = []
    s = raw
    s = s.replace('??', ' ')
    s = re.sub(r'\[\s*K P Das\s*\]', '', s)
    # Brackets with a title: [Dr.], [Lt.Col.], [Mrs]
    s = re.sub(r'\[\s*([^\]]*)\]', r' \1 ', s)
    s = s.replace('*', ' ')
    s = re.sub(r'\s0$', '', s)
    s = s.replace('Lt.Col.', 'Lt. Col.')
    # Split joined initials with dots: A.V. -> A. V., V.G.Dr. -> V. G. Dr.
    s = re.sub(r'\b([A-Z])\.(?=[A-Za-z])', r'\1. ', s)
    s = re.sub(r'\bDr\.(?=[A-Za-z])', 'Dr. ', s)
    words = s.split()
    allcaps = all(w.isupper() for w in words if len(w) > 1)

    title, gender, rest = [], None, []
    air = False
    for i, w in enumerate(words):
        k = w.lower().rstrip('.')
        if k == 'air' and i + 1 < len(words) and \
                words[i+1].lower() == 'cmde':
            title.append('Air')
            continue
        if k in TITLE and TITLE[k]:
            # Gp Capt, Wg Cdr, Lt Col only as titles together.
            title.append(TITLE[k])
            continue
        if k in GENDER_WORD:
            gender = GENDER_WORD[k]
            continue
        # The F after Mrs in some entries.
        if w == 'F' and gender == 'F':
            continue
        rest.append(w)

    out = []
    for w in rest:
        if w.startswith('(') and w.endswith(')'):
            out.append('(' + fix_case(w[1:-1]) + ')')
            continue
        if allcaps and len(w) > 1:
            w = w.capitalize() if len(w) > 3 else w
        # Joined initials in capitals: RK, VVM, SK, PK, YM.
        if re.fullmatch(r'[A-Z]{2,3}', w) and w not in ('Om',):
            out.extend(c + '.' for c in w)
            continue
        if re.fullmatch(r'[A-Za-z]', w):
            out.append(w.upper() + '.')
            continue
        if re.fullmatch(r'[A-Z]\.', w):
            out.append(w)
            continue
        out.append(fix_case(w))

    # A nickname in brackets after the surname: T Majumdar (Tapan).
    if len(out) >= 2 and out[-1].startswith('('):
        nick = out.pop()
        out.insert(len(out) - 1, nick)

    # Trailing initials go before the given names: Puttaswamy Gowda H. N.
    trail = []
    while len(out) > 1 and re.fullmatch(r'[A-Z]\.', out[-1]):
        trail.insert(0, out.pop())
    if trail:
        out = trail + out
        flags.append('trailing initials moved')

    if not out:
        return None, None, ' '.join(title), gender, ['empty']
    if len(out) == 1:
        first, last = '-', out[0]
        flags.append('one name')
    elif len(out) >= 3 and out[-2] == 'De':
        first, last = ' '.join(out[:-2]), ' '.join(out[-2:])
    else:
        first, last = ' '.join(out[:-1]), out[-1]
    if re.fullmatch(r'[A-Z]\.', last):
        flags.append('surname is an initial')
    if 'Mrs' in raw and not raw.lstrip().startswith('Mrs') and \
            not re.search(r'^\S+ Mrs', raw.strip()) and \
            not re.search(r'^(\S\.? )+Mrs', raw.strip()):
        flags.append('Mrs in an odd place')
    return first, last, ' '.join(title), gender, flags


if __name__ == '__main__':
    for n, line in enumerate(open(SRC), 1):
        f = line.rstrip('\n').split('|')
        first, last, title, gender, flags = process(f[0])
        print('\t'.join([str(n), f[0], first or '', last or '',
                         title, gender or '', '; '.join(flags)]))
