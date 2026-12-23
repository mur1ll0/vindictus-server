"""Compares rules between the NA and the 1.69, in client.dll or, with --server, in server.dll.

compare.py <address or part of a symbol>   both pseudo-C bodies of a pair, as a diff with neutral names
compare.py --report                        rules.tsv: every confident pair whose constants, values or texts differ
"""
import argparse
import difflib
import re
from collections import Counter

import match
from split_c import read_names, read_pairs
from toolchain import WORK

TYPES = {"undefined8": "undefined4", "longlong": "int", "ulonglong": "uint", "undefined4": "undefined4"}


def rows(dll):
    out = []
    for line in (WORK / dll / "index.tsv").read_text("utf-8").splitlines()[1:]:
        out.append(line.split("\t"))
    return out


def body(dll, row):
    lines = (WORK / dll / row[3]).read_text("utf-8").splitlines()[int(row[4]) - 1:]
    end = next((i for i, l in enumerate(lines) if l == "}"), len(lines) - 1)
    return lines[: end + 1]


def neutral(lines, twin):
    """Text without what always differs: addresses of paired functions, pointer width, local numbering."""
    out = []
    for line in lines:
        line = re.sub(r"\b\w+_([0-9a-f]{8,9})\b", lambda m: twin.get(m[1], "?" if re.match(r"DAT|PTR|s_|u_|LAB", m[0]) else m[0]), line)
        line = re.sub(r"\b([a-z]{1,4})Var\d+\b|\b(?:local|uStack|iStack|fStack|in_stack)_\w+\b|\bparam_\d+\b", "v", line)
        for a, b in TYPES.items():
            line = re.sub(rf"\b{a}\b", b, line)
        out.append(re.sub(r"\s+", " ", line).strip())
    return [l for l in out if l and l not in "{}"]


def show(query):
    index = {dll: rows(dll) for dll in ("na", "v169")}
    q = query.lower().removeprefix("0x")
    hits = [(dll, r) for dll, all_rows in index.items() for r in all_rows if r[0] == q] or \
           [(dll, r) for dll, all_rows in index.items() for r in all_rows if q in r[1].lower() or q in r[2].lower()]
    if not hits:
        raise SystemExit("nothing found")
    if len(hits) > 1:
        for dll, r in hits[:60]:
            print(f"{dll}\t{r[0]}\t{r[2] or r[1]}\t{r[3]}:{r[4]}\tother {r[5]} {r[6]}")
        print(f"{len(hits)} matches")
        return
    dll, row = hits[0]
    if not row[5]:
        print(f"{dll} {row[0]} {row[2]}: no pair in the other DLL\n" + "\n".join(body(dll, row)))
        return
    other = "v169" if dll == "na" else "na"
    twin_row = next(r for r in index[other] if r[0] == row[5])
    old, new = (row, twin_row) if dll == "v169" else (twin_row, row)
    print(f"1.69 {old[0]} {old[2]}  {old[3]}:{old[4]}\nNA   {new[0]} {new[2]}  {new[3]}:{new[4]}\nscore {row[6]}")
    twin = {r[0]: f"fn{r[5]}" for r in index["na"] if r[5]} | {r[0]: f"fn{r[0]}" for r in index["v169"] if r[5]}
    print("\n".join(difflib.unified_diff(neutral(body("v169", old), twin), neutral(body("na", new), twin), "1.69", "NA", lineterm="", n=2)))


def report(least):
    """Only what a rule is made of: numbers compared or assigned, float values and texts."""
    new, old = match.Side("na"), match.Side("v169")
    names = read_names("v169")
    out = []
    for n, o, score in read_pairs():
        if score < least or n not in new.refs or o not in old.refs:
            continue
        a, b = (Counter(f for f in side.fixed[r] if f[0] in "kfs") for side, r in ((new, n), (old, o)))
        a.update({("q", v): c for v, c in new.compared[n].items() if v not in (0, 1, -1)})
        b.update({("q", v): c for v, c in old.compared[o].items() if v not in (0, 1, -1)})
        gained, lost = sorted((a - b), key=str), sorted((b - a), key=str)
        if not gained and not lost:
            continue
        shared = len(a & b)
        text = lambda items: " | ".join(repr(v) if k == "s" else f"cmp {v}" if k == "q" else str(v) for k, v in items)[:600]
        symbol, title, group = names.get(o, (f"F_{old.im.base + o:08x}", "", ""))
        out.append((group or "~", symbol, f"{new.im.base + n:x}", f"{score:.2f}", str(shared), text(lost), text(gained)))
    out.sort()
    path = WORK / "rules.tsv"
    path.write_text("class\t1.69\tNA\tscore\tshared\tonly in 1.69\tonly in NA\n" + "\n".join("\t".join(r) for r in out) + "\n", "utf-8", newline="\n")
    print(f"{len(out)} pairs differ in constants or texts: {path}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("query", nargs="?")
    parser.add_argument("--report", action="store_true")
    parser.add_argument("--least", type=float, default=1.0, help="lowest pair score the report accepts")
    args = parser.parse_args()
    if args.report:
        report(args.least)
    elif args.query:
        show(args.query)
    else:
        parser.error("give an address, a name or --report")
