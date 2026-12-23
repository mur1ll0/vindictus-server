"""Writes the pseudo-C of one DLL by class, with our names: `split_c.py na|v169 [--server]`.

Input: export/pseudo-*.jsonl (ExportPseudoC.java), names.tsv and na/pairs.tsv. Output: <dll>/c/<group>.c, next to the
assembly of the same name, and <dll>/index.tsv (address, symbol, title, C file, line, address in the other DLL, score).
The pseudo-C is for reading and comparing: Ghidra guesses types, so it does not compile back into the DLL. The source
that rebuilds the DLL is asm/.
"""
import argparse
import json
import re
import shutil
from collections import defaultdict

from pe import Image
from toolchain import DLLS, WORK
from xref import functions

CALLED = re.compile(r"\b(?:thunk_)?FUN_([0-9a-f]{8,9})\b")
OTHER = {"na": "v169", "v169": "na"}


def read_names(dll):
    path = WORK / dll / "names.tsv"
    return {int(f[0], 16): f[1:] for f in (line.split("\t") for line in path.read_text("utf-8").splitlines())}


def read_pairs():
    """[(na rva, 1.69 rva, score)] of functions."""
    path = WORK / "na" / "pairs.tsv"
    if not path.exists():
        return []
    rows = (line.split("\t") for line in path.read_text("utf-8").splitlines())
    return [(int(n, 16), int(o, 16), float(score)) for n, o, score, kind in rows if kind == "function"]


def pseudo(dll):
    """{rva: C text or None when the decompiler failed}; the last run wins."""
    out = {}
    parts = sorted((WORK / dll / "export").glob("pseudo-*.jsonl"), key=lambda p: int(p.stem.split("-")[1]))
    for part in parts:
        with part.open(encoding="utf-8") as lines:
            for line in lines:
                try:
                    row = json.loads(line)
                except json.JSONDecodeError:
                    continue  # Cut by an interrupted run and exported again later.
                out[int(row["rva"], 16)] = row.get("c")
    return out


def split(dll):
    base, other_base = Image.load(DLLS[dll]).base, Image.load(DLLS[OTHER[dll]]).base
    names, bodies = read_names(dll), pseudo(dll)
    names_other = read_names(OTHER[dll]) if (WORK / OTHER[dll] / "names.tsv").exists() else {}
    paired = {(n if dll == "na" else o): (o if dll == "na" else n, s) for n, o, s in read_pairs()}
    symbol = lambda rva: names[rva][0] if rva in names else f"F_{base + rva:08x}"
    files, index, failed = defaultdict(list), [], 0
    for f in functions(dll):
        rva = f[0]
        if rva not in bodies:
            continue
        title, group = names[rva][1:] if rva in names else ("", "")
        files[group or f"text/text_{base + (rva & ~0xFFFF):08x}"].append((rva, title))
    out = WORK / dll / "c"
    shutil.rmtree(out, ignore_errors=True)
    for name, members in files.items():
        lines = [f"// {DLLS[dll].name} ({dll}): {name}. Pseudo-C for reading; the source that rebuilds the DLL is asm/{name}.asm."]
        for rva, title in sorted(members):
            lines += ["", f"// {base + rva:08x} {title}".rstrip()]
            partner = ""
            if rva in paired:
                target, score = paired[rva]
                partner = f"{other_base + target:08x}"
                known = names_other.get(target)
                lines.append(f"// {OTHER[dll]}: {partner} {known[0] if known else ''} (score {score:.2f})")
            index.append(f"{base + rva:08x}\t{symbol(rva)}\t{title}\tc/{name}.c\t{len(lines) + 1}\t{partner}\t{paired[rva][1] if partner else ''}")
            body = bodies[rva]
            if body is None:
                failed += 1
                lines.append("// The decompiler gave up on this one: read the assembly.")
                continue
            lines += CALLED.sub(lambda m: symbol(int(m[1], 16) - base), body).strip().splitlines()
        path = out / f"{name}.c"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text("\n".join(lines) + "\n", "utf-8", newline="\n")
    index.sort()
    (WORK / dll / "index.tsv").write_text("address\tsymbol\ttitle\tfile\tline\tother\tscore\n" + "\n".join(index) + "\n", "utf-8", newline="\n")
    print(f"{dll}: {len(index)} functions in {len(files)} files, {failed} not decompiled, {sum(1 for i in index if i.split(chr(9))[5])} paired")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dll", choices=DLLS)
    split(parser.parse_args().dll)
