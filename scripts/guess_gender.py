#!/usr/bin/env python3
"""Add a Gender field (M, F or ?) after Title in a national players.txt.

The gender of a player comes from, in this order:
  1. the EBL file: a player whose WBF (or WBF_DEPRECATED) number of the
     country is the player's ID in the list, with GENDER M or F;
  2. a noble title in the given names (Gräfin -> F, Graf -> M) or a
     female form of a title (Dipl.-Biologin);
  3. given_genders.txt in the country directory, if there is one:
     lines Name|M, Name|F or Name|? (to keep a name uncertain), to
     settle a given name by hand;
  4. the first given name, by how often it is M and F among the EBL
     players of the German-speaking countries, else among all: at
     least 2 of one, and at most a fifth as many of the other;
  5. a clear German ending of the name (-hild, -trud, -a ... for F,
     -bert, -fried, -helm ... for M), if the EBL file has the name at
     most once, and then not the other way;
  and for a hyphenated name the first piece (Hans-Jürgen as Hans) if
  the whole is not clear, and the second given name if the first one
  says nothing at all.
Otherwise it is ?.  It is also ? if the given name clearly contradicts
the EBL gender.  The uncertain ones, grouped by given name, the ones by
ending only, and the contradictions are written to a report.

Usage:
  guess_gender.py EBL_FILE COUNTRY_DIR WBF_CODE [--write]

e.g. guess_gender.py ~/data/EBL/ebl.txt ~/data/Countries/Data/germany GER

Without --write, players.txt is left alone and the result goes to
players.gender.txt next to it.  fields.txt must list the fields of
players.txt; Gender is added after Title (or First).
"""

import sys
import unicodedata
from collections import defaultdict
from pathlib import Path

GERMAN_SPEAKING = {"Germany", "Austria", "Switzerland"}

FEMALE_TITLES = {"Gräfin", "Freifrau", "Freiin", "Prinzessin", "Baronin",
                 "Fürstin", "Herzogin"}
MALE_TITLES = {"Graf", "Freiherr", "Prinz", "Baron", "Fürst", "Herzog"}

EBL_TITLES = {"Dr.", "Prof.", "PD", "Dr.-Ing.", "med.", "jur.", "Mag.",
              "Hofrat", "Capt", "Baron", "Count", "Lady"}

KINDS = ("from the EBL file", "from the title", "from the given name",
         "from the ending", "uncertain")

UMLAUTS = {"ä": "ae", "ö": "oe", "ü": "ue", "ß": "ss",
           "Ä": "ae", "Ö": "oe", "Ü": "ue"}


def keys(name):
    """The lookup keys of a given name: umlauts as two letters and as
    one (Jürgen -> juergen, jurgen), accents dropped, letters only."""
    out = []
    for long_form in (True, False):
        s = "".join(UMLAUTS[c] if long_form and c in UMLAUTS else c
                    for c in name)
        s = unicodedata.normalize("NFKD", s)
        s = "".join(c for c in s if c.isalpha() and ord(c) < 128).lower()
        if s and s not in out:
            out.append(s)
    return out


def ebl_given_names(name):
    """The given names of an EBL NAME: the words before the surname in
    capitals, without titles, initials and alternatives in brackets."""
    words = name.split()
    given = []
    in_brackets = False
    for w in words:
        if w.startswith("("):
            in_brackets = not w.endswith(")")
            continue
        if in_brackets:
            in_brackets = not w.endswith(")")
            continue
        if w in EBL_TITLES:
            continue
        letters = [c for c in w if c.isalpha()]
        if len(letters) >= 2 and all(c.isupper() for c in letters):
            break
        if w.endswith(".") or len(letters) < 2:
            continue
        given.append(w)
    return given


def read_ebl(fname, wbf_code):
    """Gender by member number of wbf_code, and given-name counts."""
    by_number = {}
    counts_local = defaultdict(lambda: [0, 0])
    counts_all = defaultdict(lambda: [0, 0])

    def finish(block):
        gender = block.get("GENDER")
        if gender not in ("M", "F"):
            gender = None
        for w in block.get("WBF", []):
            if w.startswith(wbf_code) and w[len(wbf_code):].isdigit():
                no = str(int(w[len(wbf_code):]))
                by_number.setdefault(no, []).append(
                    (gender, block.get("EBL"), block.get("NAME")))
        if not gender or "NAME" not in block:
            return
        given = ebl_given_names(block["NAME"])
        if not given:
            return
        countries = {block.get("COUNTRY")} | set(block.get("OLD", []))
        local = bool(countries & GERMAN_SPEAKING)
        for g in given[:2]:
            # Hyphenated names count as a whole and by their first piece.
            for form in {g, g.split("-")[0]}:
                for k in keys(form):
                    counts_all[(k, given.index(g))][gender == "F"] += 1
                    if local:
                        counts_local[(k, given.index(g))][gender == "F"] += 1

    block = {}
    for line in open(fname, encoding="utf-8"):
        line = line.rstrip("\n")
        if not line.strip():
            if block:
                finish(block)
            block = {}
            continue
        tag, _, value = line.partition(" ")
        if tag in ("WBF", "WBF_DEPRECATED"):
            block.setdefault("WBF", []).append(value)
        elif tag == "COUNTRY_DEPRECATED":
            block.setdefault("OLD", []).append(value)
        elif tag in ("NAME", "COUNTRY", "GENDER", "EBL"):
            block[tag] = value
    if block:
        finish(block)
    return by_number, counts_local, counts_all


# Clear endings of German given names, longest first.  Not -e, -n or -er,
# which go both ways (Heike, Uwe; Karin, Jan; Peter, Esther).
FEMALE_ENDINGS = ("hild", "hilde", "trud", "traud", "gard", "gart", "run",
                  "git", "grit", "rid", "lind", "linde", "burg", "gund",
                  "ine", "ina", "ette", "elle", "iane", "ike", "ika", "ilke",
                  "elke", "ola", "ela", "ia", "a")
MALE_ENDINGS = ("bert", "brecht", "fried", "frid", "helm", "olf", "ulf",
                "rich", "hard", "mund", "wald", "bald", "mut", "old", "rad",
                "win", "mar", "o", "us")
MALE_EXCEPTIONS = {"luca", "andrea", "nikola", "sascha", "mischa", "joshua",
                   "elia", "jona", "kosta", "noah", "ilja", "akira", "mustafa",
                   "attila", "ezra", "costa", "dana", "maria"}
FEMALE_EXCEPTIONS = {"dagmar", "waltraud", "gertrud", "irmgard", "heidemar",
                     "margo", "juno", "cleo", "ilo", "lilo", "ingo"}


def by_ending(name):
    """M, F or None, by a clear ending."""
    k = keys(name)
    if not k:
        return None
    s = k[-1]
    if s in MALE_EXCEPTIONS:
        return None if s in ("andrea", "maria", "dana") else "M"
    if s in FEMALE_EXCEPTIONS:
        return "M" if s == "ingo" else "F"
    for e in FEMALE_ENDINGS:
        if s.endswith(e) and len(s) > len(e) + 1:
            return "F"
    for e in MALE_ENDINGS:
        if s.endswith(e) and len(s) > len(e) + 1:
            return "M"
    return None


def by_counts(name, counts_local, counts_all):
    """M, F, None (not known at all) or ? (known, but not clear), with
    the counts used."""
    best = None
    for counts in (counts_local, counts_all):
        m = f = 0
        for k in keys(name):
            # As a first given name, else in any place.
            c = counts.get((k, 0)) or counts.get((k, 1))
            if c:
                m, f = max((m, f), tuple(c), key=sum)
        if m + f == 0:
            continue
        if m >= 2 and f * 5 <= m:
            return "M", (m, f)
        if f >= 2 and m * 5 <= f:
            return "F", (m, f)
        if best is None:
            best = ("?", (m, f))
    return best if best else (None, (0, 0))


def decide(g, overrides, counts_local, counts_all):
    """M, F, ? (unclear) or None (nothing known), with why."""
    for k in keys(g):
        if k in overrides:
            return overrides[k], f"{g}: given_genders.txt"
    res, c = by_counts(g, counts_local, counts_all)
    counted = f"{g}: M {c[0]}, F {c[1]}"
    if res in ("M", "F"):
        return res, counted
    end = by_ending(g)
    if end and c[0] + c[1] <= 1 and (c[0] + c[1] == 0 or
                                    (end == "F") == (c[1] == 1)):
        return end, counted + ", by ending"
    return res, counted


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    write = "--write" in sys.argv
    if len(args) != 3:
        sys.exit(__doc__)
    ebl_file, country_dir, wbf_code = args
    country_dir = Path(country_dir)

    fields_file = country_dir / "fields.txt"
    fields_lines = fields_file.read_text(encoding="utf-8").split("\n")
    start = fields_lines.index("players.txt:")
    fields = []
    for line in fields_lines[start + 1:]:
        if not line.strip():
            break
        fields.append(line.split()[0])
    if "Gender" in fields:
        sys.exit("players.txt already has a Gender field")
    after = "Title" if "Title" in fields else "First"
    pos = fields.index(after) + 1
    i_first = fields.index("First")
    i_title = fields.index("Title") if "Title" in fields else None
    i_id = fields.index("ID")

    by_number, counts_local, counts_all = read_ebl(ebl_file, wbf_code)

    overrides = {}
    ofile = country_dir / "given_genders.txt"
    if ofile.exists():
        for line in ofile.read_text(encoding="utf-8").split("\n"):
            line = line.split("#")[0].strip()
            if line:
                name, _, g = line.partition("|")
                for k in keys(name.strip()):
                    overrides[k] = g.strip()

    out_lines = []
    uncertain = defaultdict(list)       # By first given name
    by_end = []
    conflicts = []
    tally = defaultdict(int)
    players_file = country_dir / "players.txt"
    for line in players_file.read_text(encoding="utf-8").split("\n"):
        if not line:
            out_lines.append(line)
            continue
        values = line.split("|")
        if len(values) != len(fields):
            sys.exit("Wrong number of fields: " + line)

        given = values[i_first].split()
        title = values[i_title] if i_title is not None else ""

        # The name says, by title or by given name.
        by_name, why, uncertain_name = None, "", ""
        titles = set(given) | set(title.split())
        if titles & FEMALE_TITLES or title.endswith("in"):
            by_name, why = "F", "title"
        elif titles & MALE_TITLES:
            by_name, why = "M", "title"
        else:
            names = [g for g in given if g not in MALE_TITLES | FEMALE_TITLES]
            for n, g in enumerate(names[:2]):
                res, why = decide(g, overrides, counts_local, counts_all)
                if res is None and "-" in g:
                    res, why = decide(g.split("-")[0], overrides,
                                      counts_local, counts_all)
                elif res == "?" and "-" in g:
                    res1, why1 = decide(g.split("-")[0], overrides,
                                        counts_local, counts_all)
                    if res1 in ("M", "F"):
                        res, why = res1, why1
                if res is None:
                    continue              # Nothing known: try the next one
                by_name = res
                if n == 1:
                    why += " (second given name)"
                break
            if by_name is None:
                by_name, why = "?", "given name not in the EBL file"
            uncertain_name = names[0] if names else ""

        # The EBL file says, by the WBF number.
        ebl = by_number.get(values[i_id], [])
        ebl_genders = {g for g, _, _ in ebl if g}
        if len(ebl_genders) == 1:
            gender = ebl_genders.pop()
            if by_name in ("M", "F") and by_name != gender:
                conflicts.append(f"{line} | EBL {gender} ({ebl[0][1]} "
                                 f"{ebl[0][2]}) | name says {by_name}, "
                                 f"{why}")
                gender = "?"
                tally["uncertain"] += 1
            else:
                tally["from the EBL file"] += 1
        else:
            gender = by_name
            tally["from the title" if why == "title" else
                  "uncertain" if gender == "?" else
                  "from the ending" if why.endswith("by ending") else
                  "from the given name"] += 1
            if gender == "?":
                uncertain[uncertain_name].append(f"{line} | {why}")
            elif why.endswith("by ending"):
                by_end.append(f"{gender} | {line} | {why}")

        values.insert(pos, gender)
        out_lines.append("|".join(values))

    report = country_dir / "gender_uncertain.txt"
    with open(report, "w", encoding="utf-8") as out:
        out.write("# The players of players.txt with Gender ?, and those\n"
                  "# whose gender is only guessed from the given name.\n"
                  "# Made by scripts/guess_gender.py.\n"
                  "# Each line: the line of players.txt (before Gender) | "
                  "why\n\n")
        for k in KINDS:
            out.write(f"# {k}: {tally[k]}\n")
        n = sum(len(v) for v in uncertain.values())
        out.write(f"\n## Uncertain, Gender ?, by the first given name: "
                  f"{n} players, {len(uncertain)} names\n"
                  "## To settle a name, add Name|M or Name|F to "
                  "given_genders.txt and rerun.\n")
        for name, lines in sorted(uncertain.items(),
                                  key=lambda x: (-len(x[1]), x[0])):
            out.write(f"\n{name or '(none)'} ({len(lines)})\n")
            for line in lines:
                out.write("  " + line + "\n")
        out.write(f"\n## By the ending of the given name only, to check "
                  f"({len(by_end)})\n")
        out.write("\n".join(sorted(by_end, key=lambda x: x.split("|")[-1]))
                  + "\n")
        out.write(f"\n## Gender ?, as the given name contradicts the EBL "
                  f"gender ({len(conflicts)})\n")
        out.write("\n".join(conflicts) + "\n")

    target = players_file if write else country_dir / "players.gender.txt"
    target.write_text("\n".join(out_lines), encoding="utf-8")
    if write:
        k = fields_lines.index(after, start)
        fields_lines.insert(k + 1, "Gender")
        fields_file.write_text("\n".join(fields_lines), encoding="utf-8")

    for k in KINDS:
        print(f"{k}: {tally[k]}")
    print(f"conflicts with the EBL file: {len(conflicts)}")
    print(f"wrote {target} and {report}")


if __name__ == "__main__":
    main()
