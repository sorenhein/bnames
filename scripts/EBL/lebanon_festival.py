import re, html, sys, collections
t = open("/home/shein/data/Countries/Data/lebanon/html/festival.html",
         encoding="latin-1").read()
t = re.sub(r"<[^>]+>", " ", t)
t = html.unescape(t).replace("\xa0", " ")
t = re.sub(r"\s+", " ", t)
ROW = re.compile(r"\| ?(\d+) (ns|eo) ([A-Z]) \| ?(\d+) \| (.+?) ([A-Z][a-z][A-Z][a-z]) "
                 r"?\| ?([\d.]+) \| ?([\d.]+) ?\|")
rows = ROW.findall(t)
# The nationality to keep, as in the four letters: Li, Sy ...
NAT = sys.argv[2] if len(sys.argv) > 2 else "Li"
print(len(rows), "rows", file=sys.stderr)
ranks = [int(r[3]) for r in rows]
missing = sorted(set(range(1, max(ranks) + 1)) - set(ranks))
print("ranks 1..", max(ranks), "missing", missing, file=sys.stderr)
PL = re.compile(r"(Mme |Mlle |Mle |M\. )?([A-Z][A-Z' -]*?[A-Z]) ([A-Z][a-z]?\.(?: ?[A-Z]\.)?)")
# Name fields that do not follow "[Mme] LAST I." (only Lebanese
# players matter; the others are left as they are).
FIX = {
    "Mme MOUMJOGHLIAN T Mme TUTUNJIAN A.":
        [("Mme ", "MOUMJOGHLIAN", "T."), ("Mme ", "TUTUNJIAN", "A.")],
    "Mme CHKAIBANE ATASSI R.":
        [("Mme ", "CHKAIBANE", ""), ("", "ATASSI", "R.")],
    "Mme AZRAQS. Mme FARAH C.":
        [("Mme ", "AZRAQ", "S."), ("Mme ", "FARAH", "C.")],
}
out, odd = [], []
for sec, dir_, grp, rank, names, nat, seance, cumul in rows:
    ps = FIX.get(names) or PL.findall(names)
    if names not in FIX and len(ps) != 2 or names not in FIX and "".join(a + b + " " + c for a, b, c in ps).replace(" ", "") != names.replace(" ", ""):
        odd.append(f"rank {rank}: names '{names}' -> {ps}")
    nats = [nat[:2], nat[2:]]
    for (title, last, init), n in zip(ps, nats):
        if n == NAT:
            out.append((init, last, "F" if title.strip() in ("Mme", "Mlle", "Mle") else "M",
                        rank, seance, cumul))
for o in odd: print("ODD", o, file=sys.stderr)
with open(sys.argv[1], "w") as fo:
    agg = collections.defaultdict(list)
    for init, last, g, rank, seance, cumul in out:
        agg[(init, last, g)].append(float(cumul) / 3)
    for (init, last, g), v in sorted(agg.items(), key=lambda kv: (kv[0][1], kv[0][0], kv[0][2])):
        fo.write(f"{init}|{last}|{g}|{len(v)}|{sum(v) / len(v):.2f}\n")
import collections
print(collections.Counter(r[5] for r in rows).most_common(), file=sys.stderr)
print(len(out), NAT, "players", file=sys.stderr)
