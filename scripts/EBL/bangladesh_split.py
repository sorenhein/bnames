import re, sys
D = "/home/shein/data/Countries/Data/bangladesh/"
FEMALE = {"Sumaiya", "Hosneyara", "Hawa"}
UNSURE = {"Kawsaine"}
# Names that the last-word rule would split wrongly.
SPLIT = {
    "Abudullah-Al-Mamun": ("Abudullah", "Al-Mamun"),
    "Massum Billa (Noyon)": ("Massum (Noyon)", "Billa"),
    "Das Purnendu Kumar": ("Purnendu Kumar", "Das"),
    "Das Debo Prashad": ("Debo Prashad", "Das"),
    "Ranjan dey Sathi": ("Ranjan Dey", "Sathi"),
    "Kawsaine": ("-", "Kawsaine"),
}
SUR = {"Chowdhury", "Rahman", "Hossain", "Islam", "Haque", "Hoque", "Hasan",
       "Ahasan", "Ahmed"}
# Surnames that may follow another surname-like name.
FAMILY = {"Bhuiyan", "Talukder", "Khan", "Patwary", "Francis"}
out, notes = [], []
for line in open(sys.argv[1], encoding="utf-8"):
    name, title, mp = line.rstrip("\n").split("|")
    # A title written in the name (Engr. Mohammad Rezaul Karim).
    m = re.match(r"((?:Engr|Dr|Prof|Sk|Mrs|Brig)\. )(.*)", name)
    if m:
        title = (title + " " if title else "") + m.group(1).strip()
        name = m.group(2)
        notes.append(f"title from the name: {line.strip()}")
    # Md. is short for Mohammad (README).
    name = re.sub(r"^Md\. ", "Mohammad ", name)
    # Initials written together: A.S.M. -> A. S. M.
    name = re.sub(r"\b([A-Z])\.(?=[A-Z])", r"\1. ", name)
    if name in SPLIT:
        first, last = SPLIT[name]
    else:
        w = name.split()
        if len(w) < 2:
            first, last = "", name
            notes.append(f"one word only: {name}")
        else:
            k = len(w) - 1
            nick = ""
            # A nickname after the surname (Rahman Chowdhury Rajib): with
            # a full given name, it goes last among the given names, in
            # brackets; with only initials, into the surname.
            if (len(w) >= 3 and w[-2] in SUR and w[-1] not in SUR and
                w[-1] not in FAMILY):
                if any(not re.fullmatch(r"[A-Z]\.", x) for x in w[:-2]):
                    nick = w[-1]
                    w = w[:-1]
                    k = len(w) - 1
                else:
                    k -= 1
            # Al belongs to the surname (Al Mamun, Al Banna).
            while k > 1 and w[k-1] in ("Al", "El"):
                k -= 1
            first, last = " ".join(w[:k]), " ".join(w[k:])
            if nick:
                first += f" ({nick})"
    g0 = first.split()[0] if first and first != "-" else last
    g = "F" if g0 in FEMALE else ("?" if g0 in UNSURE else "M")
    out.append(f"{first}|{last}|{title}|{g}|{mp}")
open(sys.argv[2], "w", encoding="utf-8").write("\n".join(out) + "\n")
for n in notes: print("NOTE", n, file=sys.stderr)
