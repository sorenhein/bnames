import collections, itertools, re, sys, unicodedata
W = [l.rstrip("\n").split("|") for l in open("leb_out.txt", encoding="utf-8")]
F = [l.rstrip("\n").split("|") for l in open("fest_out.txt", encoding="utf-8")]
FEST_SESSIONS = 3

# Surnames written with spaces, as in the festival.
SPACED = {s.replace(" ", ""): s for s in {x[1] for x in F} if " " in s}
SPACED.update({"ABDELKHALEK": "ABDEL KHALEK", "ABOURJEILI": "ABOU RJEILI",
               "ABOUSLEIMAN": "ABOU SLEIMAN", "ABIAAD": "ABI AAD",
               "ELFADI": "EL FADI"})

# One surname spelled differently in the two sources (or in the
# festival without its space): the spelling to keep.
SAME = {"ABOU-RJEILY": "ABOU RJEILI", "ABOUSLEIMAN": "ABOU SLEIMAN",
        "ANAWATTI": "ANAWATI", "AZRAQ": "AZRAK",
        "DEMERJIAN": "DEMERDJIAN", "EL FADY": "EL FADI",
        "MERHABI": "EL MERHABI", "MERHI": "MERHY",
        "NOUEIWED": "NOUEIHED", "SHAYBOUR": "SHAYBOUB",
        "STOUHI": "STOUHY"}
# Only for one player.
SAME_PLAYER = {("W.", "ASSAAD"): "EL ASSAAD"}

def fold(s):
    return "".join(c for c in unicodedata.normalize("NFD", s.lower())
                   if c.isalpha())

# Weekday genders, guessed from the first names (? if unsure).
GENDER = {}
for l in open("leb_gender.txt", encoding="utf-8"):
    g, *names = l.split()
    for name in names:
        GENDER[name] = g

players = {}          # (first, last, gender) -> [count, sum]
for first, last, n, avg in W:
    last = SPACED.get(last, last)
    last = SAME.get(last, last)
    k = (first, last, GENDER[first])
    c = players.setdefault(k, [0, 0.0])
    c[0] += int(n); c[1] += int(n) * float(avg)

bysur = collections.defaultdict(list)
for (first, last, g) in players:
    bysur[last].append((first, g))

log = collections.defaultdict(list)
for init, last, g, n, avg in F:
    last = SAME_PLAYER.get((init, last), SAME.get(last, last))
    sessions = int(n) * FEST_SESSIONS
    fits = [(f, wg) for f, wg in bysur.get(last, [])
            if init and fold(f).startswith(fold(init.rstrip(".")))]
    cands = [(f, wg) for f, wg in fits if wg in (g, "?")]
    if len(cands) == 1:
        f, wg = cands[0]
        k = (f, last, wg)
        if wg == "?":
            # The festival's gender settles the guess.
            players[(f, last, g)] = players.pop(k)
            bysur[last].remove((f, wg))
            bysur[last].append((f, g))
            log["gender from the festival"].append(f"{f} {last}: {g}")
            k = (f, last, g)
        log["merged"].append(f"{init} {last} ({g}) -> {f} {last}")
    else:
        if len(cands) > 1:
            log["ambiguous"].append(f"{init} {last} ({g}): " +
              ", ".join(f"{f} ({wg})" for f, wg in cands))
        elif fits:
            log["initial fits, gender does not"].append(
                f"{init} {last} ({g}): weekday " +
                ", ".join(f"{f} ({wg})" for f, wg in fits))
        elif bysur.get(last):
            log["same surname, other initial"].append(
                f"{init} {last} ({g}): weekday " +
                ", ".join(f"{f} ({wg})" for f, wg in bysur[last]))
        # Two festival players of other genders stay apart (Mme and
        # Mr SOUEID S.).
        k = (init, last, g)
        if k in players:
            log["festival twice"].append(f"{init} {last}")
    c = players.setdefault(k, [0, 0.0])
    c[0] += sessions; c[1] += sessions * float(avg)

# Surnames a little apart, across all players.
sur = sorted({k[1] for k in players})
def ed(a, b):
    d = list(range(len(b) + 1))
    for i, ca in enumerate(a, 1):
        p, d[0] = d[0], i
        for j, cb in enumerate(b, 1):
            p, d[j] = d[j], min(d[j] + 1, d[j-1] + 1, p + (ca != cb))
    return d[-1]
def core(s):
    return re.sub(r"^(el|al)", "", fold(s))
for a, b in itertools.combinations(sur, 2):
    if a != b and (core(a) == core(b) or
                   (ed(core(a), core(b)) <= 1 and min(len(a), len(b)) > 4)):
        fa = [k[0] for k in players if k[1] == a]
        fb = [k[0] for k in players if k[1] == b]
        log["similar surnames"].append(f"{a} {fa} ~ {b} {fb}")

with open(sys.argv[1], "w") as fo:
    for (first, last, g), (n, s) in sorted(players.items(),
                                        key=lambda kv: (kv[0][1], kv[0][0])):
        fo.write(f"{first}|{last}|{g}|{n}|{s / n:.2f}\n")
print(len(players), "players", file=sys.stderr)
for k, v in log.items():
    print(f"\n{k} ({len(v)}):", file=sys.stderr)
    if k != "merged":
        for x in v: print("  " + x, file=sys.stderr)
