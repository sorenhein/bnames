import re, html, sys, collections
D = "/home/shein/data/Countries/Data/lebanon/html/"
FILES = ["dimanche", "lundi", "mardi", "mercredi", "jeudi", "vendredi", "samedi"]
stats = collections.OrderedDict()
# Spellings of one player's surname, merged into the second.
SURNAME_FIX = {"SCHOUCAIR": "SHOUCAIR", "KREIDIE": "KREIDIEH"}
odd = []
def cells(row):
    cs = re.findall(r"(?is)<t[dh][^>]*>(.*?)</t[dh]>", row)
    return [re.sub(r"\s+", " ", html.unescape(re.sub(r"<[^>]+>", " ", c))).strip()
            for c in cs]
def split_player(s, where):
    w = s.split()
    i = 0
    while i < len(w) and w[i].upper() == w[i] and re.search(r"[A-Z]", w[i]):
        i += 1
    if i == len(w) and len(w) >= 2:
        i = 1
        odd.append(f"{where}: all capitals '{s}'")
    last, first = " ".join(w[:i]), " ".join(w[i:])
    last = SURNAME_FIX.get(last, last)
    if not last or not first:
        odd.append(f"{where}: cannot split '{s}'")
    return first, last
for f in FILES:
    t = open(D + f + ".html", encoding="latin-1").read()
    n = 0
    for row in re.findall(r"(?is)<tr[^>]*>(.*?)</tr>", t):
        c = cells(row)
        names = [x for x in c if " -" in x or "- " in x]
        if not names:
            continue
        nm = names[0]
        k = c.index(nm)
        pct = next((x for x in c[k+1:] if re.fullmatch(r"\d+[.,]\d+", x)), None)
        if pct is None:
            odd.append(f"{f}: no percentage in {c}")
            continue
        p = float(pct.replace(",", "."))
        halves = [h.strip() for h in nm.split(" -")]
        halves = [h for h in halves if h]
        if len(halves) != 2:
            odd.append(f"{f}: pair '{nm}' has {len(halves)} players")
        for h in halves:
            key = split_player(h, f)
            stats.setdefault(key, []).append(p)
        n += 1
    print(f, n, "pairs", file=sys.stderr)
out = sorted(stats.items(), key=lambda kv: (kv[0][1], kv[0][0]))
with open(sys.argv[1], "w") as fo:
    for (first, last), ps in out:
        fo.write(f"{first}|{last}|{len(ps)}|{sum(ps)/len(ps):.2f}\n")
print(len(out), "players", file=sys.stderr)
for o in odd: print("ODD", o, file=sys.stderr)
