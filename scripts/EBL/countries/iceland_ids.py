#!/usr/bin/env python3
"""Iceland: give each player of players.txt a member number from the
person search of urslit.bridge.is (as collected by get_players.py).

Usage: python3 iceland_ids.py players.txt out.txt flags.txt
         responses.jsonl...

players.txt: ID|rank|First|Last|Gender|club|bronze|silver|gold|sum|
             years|legacy|name
The ID (the points site's row number) is replaced by the member
number, or left empty, and a last column says how it was found:
  FED    the number at Bridgesamband Islands (the federation)
  CLUB   the one plain club number of the person, used by no one else
  (empty) no good number; the reason is in flags.txt.

Each person record of the search has club memberships, each with a
memberId.  Within one record the memberIds always agree, and agree
with the federation's.  A person may have several records.  A plain
number (no +) used only by spellings of one name is taken as the
person's member number; + numbers are the clubs' own.

A list player is matched to the records with the same name (accents,
dots and spaces aside); if there are none, to those with the same
first and last word (the site often has a middle initial that the
list lacks).  Several candidate numbers are narrowed down by the
player's club.
"""
import collections, json, re, sys, unicodedata

FED = "Bridgesamband Íslands"
inp, outp, flagp, *resps = sys.argv[1:]


def plain(s):
    s = unicodedata.normalize("NFD", s)
    s = "".join(c for c in s if not unicodedata.combining(c)).lower()
    return re.sub(r"[\s.]+", " ", s).strip()


def club_key(s):
    """Bridgefélag Hafnarfjarðar ~ Bridgefélag Hafnarfjordur."""
    w = [x for x in plain(s).replace("ð", "d").split()
         if x not in ("bridgefelag", "bridgeklubbur", "og", "i", "bf", "b")]
    return w[0][:6] if w else ""


persons = {}
for f in resps:
    with open(f, encoding="utf-8") as fh:
        for line in fh:
            for p in json.loads(line)["json"]:
                persons[p["personId"]] = p


def record_number(p):
    """(number, kind) of a record: the federation's, else a plain one."""
    ms = p.get("memberships", [])
    fed = {m["memberId"] for m in ms if m["site"] == FED}
    if fed:
        return min(fed), "FED"
    ids = {m["memberId"] for m in ms}
    plainids = [i for i in ids if i.isdigit()]
    if len(plainids) == 1:
        return plainids[0], "CLUB"
    if ids and all(i.startswith("+") for i in ids):
        return None, "PLUS"
    return None, "NONE"


def similar(a, b):
    """Spellings of one name: same first word, and last words that
    agree in 5 letters or where one is short for the other (Reynir H
    for Reynir Helgason)."""
    a = [x for x in plain(a).split() if x not in ("jr", "sr")]
    b = [x for x in plain(b).split() if x not in ("jr", "sr")]
    if not (a and b) or a[0] != b[0]:
        return False
    x, y = a[-1], b[-1]
    return x[:5] == y[:5] or (len(x) <= 3 and y.startswith(x)) or \
        (len(y) <= 3 and x.startswith(y))


# Who uses each number, and the keys to find records by name.
users = collections.defaultdict(set)
fed_users = collections.defaultdict(set)
for p in persons.values():
    for m in p.get("memberships", []):
        users[m["memberId"]].add(p["displayName"].strip())
        if m["site"] == FED:
            fed_users[m["memberId"]].add(p["displayName"].strip())
by_full = collections.defaultdict(list)
by_fl = collections.defaultdict(list)
for p in persons.values():
    w = plain(p["displayName"]).split()
    if not w:
        continue
    by_full[" ".join(w)].append(p)
    by_fl[w[0] + " " + w[-1]].append(p)

rows = []
with open(inp, encoding="utf-8") as fh:
    for line in fh:
        rows.append(line.rstrip("\n").split("|"))

flags = []
result = []
for r in rows:
    rank, first, last, club, orig = r[1], r[2], r[3], r[5], r[12]
    last = re.sub(r" (Jr|Sr)\.$", "", last)
    name = f"{first} {last}"
    w = plain(name).split()
    recs = by_full.get(" ".join(w), [])
    how = "name"
    if not recs and plain(orig) != plain(name):
        recs = by_full.get(plain(orig), [])
    if not recs and len(w) >= 2:
        recs = by_fl.get(w[0] + " " + w[-1], [])
        how = "first+last"
    if not recs:
        result.append(("", "", f"NO RECORD   | {rank} {name}"))
        continue

    cands = collections.defaultdict(lambda: {"kind": "", "clubs": set()})
    kinds = collections.Counter()
    for p in recs:
        num, kind = record_number(p)
        kinds[kind] += 1
        if num is None:
            continue
        c = cands[num]
        if kind == "FED" or not c["kind"]:
            c["kind"] = kind
        c["clubs"] |= {club_key(m["site"]) for m in p["memberships"]}
    # A number someone else uses is no good.
    # A federation number is the person's whatever clubs do with it;
    # only another federation holder would make it shared.
    shared = {n: sorted(u for u in (fed_users[n] if c["kind"] == "FED"
                                    else users[n]) if not similar(u, name))
              for n, c in cands.items()}
    good = {n: c for n, c in cands.items() if not shared[n]}
    fed = {n: c for n, c in good.items() if c["kind"] == "FED"}
    pick = fed or good
    def ck_in(club, c):
        return club_key(club) in c["clubs"]
    if len(pick) > 1:
        ck = club_key(club)
        byclub = {n: c for n, c in pick.items() if ck in c["clubs"]}
        if len(byclub) == 1:
            pick = byclub
    desc = "; ".join(
        f"{n} {c['kind']}" + (f" also {', '.join(shared[n])}"
                              if shared[n] else "")
        for n, c in sorted(cands.items()))
    if len(pick) == 1:
        n, c = next(iter(pick.items()))
        result.append((n, c["kind"], None, how, ck_in(club, c)))
        if how != "name":
            flags.append(f"FIRST+LAST  | {rank} {name} -> {n} {c['kind']}"
                         f" | {sorted({p['displayName'] for p in recs})}")
    elif len(pick) > 1:
        result.append(("", "", f"SEVERAL     | {rank} {name} | {club}"
                       f" | {desc}"))
    elif cands:
        result.append(("", "", f"SHARED      | {rank} {name} | {desc}"))
    else:
        result.append(("", "", f"{'ONLY +' if kinds['PLUS'] else 'NO NUMBER'}"
                       f"{'':5} | {rank} {name}"))

result = [x if len(x) == 5 else x + ("", False) for x in result]
# Several list players with the same number: the one matched by the
# whole name, else the one in a club of the number; else none.
claim = collections.defaultdict(list)
for i, x in enumerate(result):
    if x[0]:
        claim[x[0]].append(i)
winner = {}
for n, ix in claim.items():
    if len(ix) == 1:
        winner[n] = ix[0]
        continue
    for test in (lambda i: result[i][3] == "name",
                 lambda i: result[i][4],
                 lambda i: result[i][3] == "name" and result[i][4]):
        w = [i for i in ix if test(i)]
        if len(w) == 1:
            winner[n] = w[0]
            break
with open(outp, "w", encoding="utf-8") as out:
    stats = collections.Counter()
    for i, (r, (n, kind, flag, how, inclub)) in enumerate(zip(rows, result)):
        if n and winner.get(n) != i:
            others = [rows[j][1] + " " + rows[j][2] + " " + rows[j][3]
                      for j in claim[n] if j != i]
            lost = "lost to" if n in winner else "also"
            flag = f"TWO PLAYERS | {r[1]} {r[2]} {r[3]} | {n} {lost} " + \
                   ", ".join(others)
            n, kind = "", ""
        if flag:
            flags.append(flag)
        stats[kind or "none"] += 1
        out.write("|".join([n] + r[1:] + [kind]) + "\n")
with open(flagp, "w", encoding="utf-8") as fh:
    for f in sorted(flags, key=lambda s: (s.split("|")[0],
                                         int(s.split("|")[1].split()[0]))):
        fh.write(f + "\n")
kinds = collections.Counter(f.split("|")[0].strip() for f in flags)
print(len(persons), "person records;", dict(stats), dict(kinds))
