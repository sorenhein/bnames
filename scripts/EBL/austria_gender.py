import re, sys, collections
D = "/home/shein/data/Countries/Data/"
# Gender dictionary from Germany's list (first given name)
cnt = collections.defaultdict(collections.Counter)
for l in open(D + "germany/players.txt", encoding="utf-8"):
    f = l.rstrip("\n").split("|")
    if len(f) > 4 and f[4] in ("M", "F") and f[2]:
        cnt[f[2].split()[0].split("-")[0].lower()][f[4]] += 1
gdict = {}
for n, c in cnt.items():
    tot = sum(c.values())
    g, k = c.most_common(1)[0]
    if k / tot >= 0.9:
        gdict[n] = g
extra = dict(l.split() for l in open(sys.argv[1]) if l.strip()) \
  if len(sys.argv) > 1 else {}
gdict.update({k.lower(): v for k, v in extra.items()})

TIT = {"DI","KR","HR","MR","SR","BA","MA","DKFM","iR","med","Mag","Prof",
       "Dr","Ing","MMag","Dr,","Hofrat","Oberst","Pharm"}
def is_title(t):
    if t in TIT: return True
    if re.fullmatch(r"[A-Z]\.", t): return False     # initial
    return "." in t

raw = open(D + "austria/players.txt", encoding="utf-8-sig").read()
out, unk = [], collections.Counter()
for l in raw.replace("\r", "").split("\n"):
    if not l.strip(): continue
    name, pid, club, mp = l.split("|")
    last, rest = name.split(", ", 1)
    toks = rest.split()
    tit = []
    while toks and is_title(toks[-1]):
        tit.insert(0, toks.pop())
    title = " ".join(tit).replace("Dr,", "Dr.")
    first = " ".join(toks)
    key = first.split()[0].split("-")[0].lower() if first else ""
    g = gdict.get(key, "?")
    if g == "?": unk[first] += 1
    out.append([first, last, title, g, pid,
                ("AUT" + str(int(club))) if club else "", mp])
with open(sys.argv[2] if len(sys.argv) > 2 else "/dev/stdout", "w") as fo:
    for r in out: fo.write("|".join(r) + "\n")
for n, k in sorted(unk.items()): print("UNK", k, n, file=sys.stderr)
