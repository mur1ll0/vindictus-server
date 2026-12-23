"""References of every function: `xref.py na|v169 [--server]` writes xrefs.pickle, the input of names.py and match.py.

{unit rva: [(instruction rva, kind, target or value)]}, kind: "c" direct call, "j" jump out of the unit, "a" address of
code or data, "k" immediate constant, "q" immediate of a comparison, "o" displacement of a memory operand (structure offset).
"""
import argparse
import pickle
import time
from array import array
from concurrent.futures import ProcessPoolExecutor

from capstone import x86

import gen_asm
import masm
from pe import Image
from toolchain import DLLS, JOBS, WORK


def functions(dll):
    """[(rva, name, namespace, thunk, convention, prototype, body)] exported by Ghidra."""
    out = []
    for line in (WORK / dll / "export" / "functions.tsv").read_text("utf-8").splitlines():
        f = line.split("\t")
        out.append((int(f[0], 16), *f[1:]))
    return out


def unit_refs(span):
    im, sites = gen_asm.G["image"], gen_asm.G["sites"]
    out, ptr = {}, im.ptr
    for start, end in span:
        found = []
        for rva, insn, size in gen_asm.items(start, end):
            if insn is None:
                i = gen_asm.bisect_left(sites, rva)
                if size == ptr and i < len(sites) and sites[i] == rva:
                    found.append((rva, "a", im.pointer(rva) - im.base))
                continue
            target = masm.branch_target(insn)
            if target is not None:
                target -= im.base
                if insn.mnemonic == "call":
                    found.append((rva, "c", target))
                elif not start <= target < end:
                    found.append((rva, "j", target))
                continue
            values = {im.pointer(sites[i]) for i in range(gen_asm.bisect_left(sites, rva), gen_asm.bisect_left(sites, rva + size))}
            rip = masm.rip_target(insn) if im.x64 else None
            if rip is not None:
                values.add(rip)
            found += [(rva, "a", v - im.base) for v in sorted(values)]
            for op in insn.operands:
                if op.type == x86.X86_OP_IMM and op.imm not in values:
                    found.append((rva, "q" if insn.mnemonic == "cmp" else "k", op.imm & 0xFFFFFFFF))
                elif op.type == x86.X86_OP_MEM and op.mem.disp and op.mem.disp not in values and rip is None \
                        and op.mem.base not in (0, x86.X86_REG_ESP, x86.X86_REG_EBP, x86.X86_REG_RSP):
                    found.append((rva, "o", op.mem.disp))
        out[start] = found
    return out


def build(dll):
    im = Image.load(DLLS[dll])
    text = im.section(".text")
    hi = text.rva + text.vsize
    entries = sorted({f[0] for f in functions(dll) if text.rva <= f[0] < hi} | {text.rva})
    runs = gen_asm.read_ranges(WORK / dll / "export" / "code.tsv")
    cells, is_code = gen_asm.make_cells(runs, entries, text.rva, hi, [r for r in im.relocations() if text.rva <= r < hi], im.ptr)
    units = list(zip(entries, [*entries[1:], hi]))
    step = max(1, len(units) // (JOBS * 8))
    state = {"cells": array("I", cells), "is_code": is_code}
    refs = {}
    with ProcessPoolExecutor(JOBS, initializer=gen_asm.setup, initargs=(dll, state)) as pool:
        for part in pool.map(unit_refs, [units[i:i + step] for i in range(0, len(units), step)]):
            refs.update(part)
    (WORK / dll / "xrefs.pickle").write_bytes(pickle.dumps(refs, protocol=5))
    return refs


def load(dll):
    return pickle.loads((WORK / dll / "xrefs.pickle").read_bytes())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dll", choices=DLLS)
    began = time.time()
    dll = parser.parse_args().dll
    refs = build(dll)
    print(f"{dll}: {len(refs)} units, {sum(map(len, refs.values()))} references ({time.time() - began:.0f}s)")
