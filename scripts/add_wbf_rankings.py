#!/usr/bin/env python3
"""Add the WBF rankings to the player file (wbf.txt) as one line per list.

Usage:
    add_wbf_rankings.py WBF_FILE RANKINGS_DIR DATE OUT_FILE

RANKINGS_DIR holds open.txt, mixed.txt, senior.txt and women.txt, each
|-separated with the header WBF|Rank|Title|Name|Country|MP|PP (EBL is
accepted for WBF, the same numbers), as made by parse_wbf_rankings.py
and matched by names.  DATE is the ranking's, as YYYY-MM.

Each ranked player's block gets, after its GENDER line and in this
order, a line per list it is in:

    WBF_OPEN 2025-12|41|WGM|1387.05|12.0

with date|rank|title|MP|PP, the title empty if none and MP and PP as
written in the ranking.  The women's files have an extra W on their
titles (WWGM); it is taken off here (WGM).

A block that already has the line of a list gets it replaced if the
date is the same, so the script can be run again.  An older or newer
date is an error.  So is a number that is not a WBF number in the file,
a number twice in one list, or a bad title.  On any error nothing is
written.  The result goes to OUT_FILE, which may be WBF_FILE itself.
"""

import os
import re
import sys
from collections import Counter

LISTS = [("open", "WBF_OPEN"), ("mixed", "WBF_MIXED"),
         ("senior", "WBF_SENIOR"), ("women", "WBF_WOMEN")]
TAG_ORDER = [tag for _, tag in LISTS]

TITLES = {
    "open": {"WGM", "WLM", "WIM", "WM"},
    "mixed": {"WGM", "WLM", "WIM", "WM"},
    "senior": {"SGM", "SLM", "SIM", "SM"},
    "women": {"WGM", "WLM", "WIM", "WM"},
}

HEADERS = {"WBF|Rank|Title|Name|Country|MP|PP",
           "EBL|Rank|Title|Name|Country|MP|PP"}
NUMBER_RE = re.compile(r"^\d+(\.\d+)?$")


def read_list(path, name, errors):
    """{wbf: line value without the date} for one ranking file."""
    with open(path, encoding="utf-8") as f:
        lines = f.read().splitlines()
    if not lines or lines[0].strip() not in HEADERS:
        errors.append(f"{path}: unexpected header")
        return {}

    values = {}
    for lineno, line in enumerate(lines[1:], 2):
        if not line.strip():
            continue
        parts = line.split("|")
        where = f"{path} line {lineno}"
        if len(parts) != 7:
            errors.append(f"{where}: {len(parts)} fields")
            continue
        wbf, rank, title, _name, _country, mp, pp = \
            (p.strip() for p in parts)
        if not wbf.isdigit():
            errors.append(f"{where}: WBF number '{wbf}'")
            continue
        if not rank.isdigit():
            errors.append(f"{where}: rank '{rank}'")
            continue
        if name == "women" and title:
            if not title.startswith("W"):
                errors.append(f"{where}: women's title '{title}' "
                              "without the extra W")
                continue
            title = title[1:]
        if title and title not in TITLES[name]:
            errors.append(f"{where}: title '{title}'")
            continue
        if not NUMBER_RE.match(mp) or not NUMBER_RE.match(pp):
            errors.append(f"{where}: MP '{mp}' or PP '{pp}'")
            continue
        if wbf in values:
            errors.append(f"{where}: WBF {wbf} again")
            continue
        values[wbf] = f"{rank}|{title}|{mp}|{pp}"
    return values


def split_blocks(text):
    """The file as a list of blocks, each a list of lines, with the
    lines between blocks (blank, comments) kept as their own items."""
    return re.split(r"(\n\n+)", text)


def main():
    if len(sys.argv) != 5:
        sys.exit(__doc__)
    wbf_file, rank_dir, date, out_file = sys.argv[1:]
    if not re.fullmatch(r"(19|20)\d\d-(0[1-9]|1[0-2])", date):
        sys.exit(f"Bad date {date}, should be YYYY-MM")

    errors = []
    rankings = {}               # tag -> {wbf: value}
    for name, tag in LISTS:
        rankings[tag] = read_list(os.path.join(rank_dir, name + ".txt"),
                                  name, errors)

    with open(wbf_file, encoding="utf-8") as f:
        text = f.read()
    pieces = split_blocks(text)

    # The blocks by their WBF number.
    by_wbf = {}
    for i, piece in enumerate(pieces):
        m = re.search(r"^WBF (\d+)$", piece, re.M)
        if m:
            by_wbf[m.group(1)] = i

    for tag, values in rankings.items():
        for wbf in values:
            if wbf not in by_wbf:
                errors.append(f"{tag}: WBF {wbf} is not in {wbf_file}")

    added, replaced = Counter(), Counter()
    for wbf, i in by_wbf.items():
        new = {tag: f"{tag} {date}|{rankings[tag][wbf]}"
               for tag in TAG_ORDER if wbf in rankings[tag]}
        lines = pieces[i].split("\n")
        if not new and not any(line.split(" ", 1)[0] in TAG_ORDER
                               for line in lines):
            continue

        kept = []
        for line in lines:
            tag = line.split(" ", 1)[0]
            if tag in TAG_ORDER:
                old_date = line[len(tag) + 1:].split("|", 1)[0]
                if old_date != date:
                    errors.append(f"WBF {wbf}: {tag} of {old_date}, not "
                                  f"{date}")
                elif tag in new:
                    replaced[tag] += 1
                    continue
                else:
                    errors.append(f"WBF {wbf}: {tag} of {date} is no "
                                  "longer in the ranking")
            kept.append(line)

        g = next((k for k, line in enumerate(kept)
                  if line.startswith("GENDER ")), None)
        if g is None:
            errors.append(f"WBF {wbf}: no GENDER line")
            continue
        insert = [new[tag] for tag in TAG_ORDER if tag in new]
        for tag in new:
            added[tag] += 1
        pieces[i] = "\n".join(kept[:g + 1] + insert + kept[g + 1:])

    if errors:
        for e in errors[:50]:
            print(e)
        if len(errors) > 50:
            print(f"... {len(errors) - 50} more")
        sys.exit(f"{len(errors)} errors, nothing written")

    with open(out_file, "w", encoding="utf-8") as f:
        f.write("".join(pieces))

    for _, tag in LISTS:
        print(f"{tag:11} {len(rankings[tag]):5} in the ranking, "
              f"{added[tag] - replaced[tag]:5} added, "
              f"{replaced[tag]:5} replaced")
    players = sum(1 for wbf in by_wbf
                  if any(wbf in rankings[t] for t in TAG_ORDER))
    print(f"{players} players with at least one list, written to {out_file}")


if __name__ == "__main__":
    main()
