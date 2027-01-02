#!/usr/bin/env python3
"""Add an NZ Bridge rank as a strength_title column to players.txt.

Usage: python3 new_zealand_rank.py players.txt out.txt

The input is the written NZ players.txt,
  ID|First|Last|Gender|club|region|MP_A|MP_B|MP_C|MP_total
and the rank is appended as a last column.  Hand edits are kept,
since every other column is copied as it is.  A line that already
has 11 columns gets its last column replaced.

The rank comes from A+B (C points are left out) and the A points:
NZ Bridge, The ABC of Masterpoints for beginners (August 2023), with
Emerald and Platinum Grand Master from nzbridge.co.nz/ranking.
Stars (50 more A+B without enough A to move up) are left out.
"""

import sys

# (name, A+B at least, A at least), from the highest down.
RANKS = [
    ("Platinum Grand Master", 10000, 7500),
    ("Emerald Grand Master", 8000, 6000),
    ("Gold Grand Master", 4000, 2500),
    ("Silver Grand Master", 2500, 1250),
    ("Grand Master", 1000, 500),
    ("Life Master", 500, 250),
    ("National Master", 350, 175),
    ("Master", 200, 100),
    ("Provincial Master", 100, 50),
    ("Local Master", 50, 0),
    ("Club Master", 20, 0),
    ("Certificate of Proficiency", 5, 0),
]


def rank(a, b):
    for name, total, amin in RANKS:
        if a + b >= total and a >= amin:
            return name
    return "Novice"


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    bad = 0
    with open(sys.argv[1], encoding="utf-8") as fin, \
            open(sys.argv[2], "w", encoding="utf-8") as fout:
        for n, line in enumerate(fin, 1):
            f = line.rstrip("\n").split("|")
            if len(f) == 11:
                f = f[:10]
            if len(f) != 10:
                print(f"line {n}: {len(f)} columns, copied as it is")
                fout.write(line)
                bad += 1
                continue
            try:
                title = rank(float(f[6]), float(f[7]))
            except ValueError:
                print(f"line {n}: MP_A '{f[6]}' or MP_B '{f[7]}'")
                title = ""
                bad += 1
            fout.write("|".join(f + [title]) + "\n")
    if bad:
        print(f"{bad} lines to look at")


if __name__ == "__main__":
    main()
