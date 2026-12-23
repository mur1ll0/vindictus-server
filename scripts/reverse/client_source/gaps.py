"""Code Ghidra did not reach: `gaps.py na|v169 [--server]` writes export/missed.tsv, the entries CreateMissed.java defines.

A gap holds a function when, after its padding, it decodes without error up to a return or jump and every relocated
pointer in it sits in an instruction field. Jump tables and data fail that test.
"""
import argparse
from array import array
from bisect import bisect_left

import gen_asm
import masm
from pe import Image
from toolchain import DLLS, WORK

ENDS = ("ret", "jmp")


def regions(dll):
    """[(start, end)] of .text that no instruction covers."""
    im = Image.load(DLLS[dll])
    text = im.section(".text")
    at, out = text.rva, []
    for a, b in gen_asm.read_ranges(WORK / dll / "export" / "code.tsv"):
        if not text.rva <= a < text.end:
            continue
        if a > at:
            out.append((at, a))
        at = max(at, b)
    if at < text.rva + text.vsize:
        out.append((at, text.rva + text.vsize))
    return im, out


def find(dll):
    im, gaps = regions(dll)
    sites, md = array("I", im.relocations()), masm.decoder(im.x64)
    gen_asm.G.update(image=im, sites=sites)
    entries, covered, total = [], 0, 0
    for start, end in gaps:
        raw = im.read(start, end - start)
        at = start
        while at < end:
            while at < end and raw[at - start] in (0xCC, 0x90):
                at += 1
            if at >= end:
                break
            i = bisect_left(sites, at)
            last, ok, first = None, True, at
            for insn in md.disasm(raw[at - start:], im.base + at):
                rva = insn.address - im.base
                if insn.mnemonic == "int3":
                    break
                while i < len(sites) and sites[i] < rva + insn.size:
                    if gen_asm.fields(rva, insn) is None:
                        ok = False
                    i += 1
                if not ok:
                    break
                last, at = insn, rva + insn.size
            total += at - first
            if ok and last is not None and last.mnemonic.split()[-1] in ENDS and at - first >= 1:
                entries.append(first)
                covered += at - first
            else:  # Data or a broken decode: resume after the next padding.
                k = raw.find(b"\xCC", max(at, first + 1) - start)
                total += (k if k >= 0 else len(raw)) - (at - start)
                at = start + k if k >= 0 else end
    (WORK / dll / "export" / "missed.tsv").write_text("".join(f"{e:x}\n" for e in entries), "ascii", newline="\n")
    size = sum(b - a for a, b in gaps)
    print(f"{dll}: {len(gaps)} gaps, {size} bytes, {total} not padding; {len(entries)} missed functions with {covered} bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dll", choices=DLLS)
    find(parser.parse_args().dll)
