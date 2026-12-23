"""Writes the MASM source of one DLL: `gen_asm.py na|v169 [--server]`.

Every function is its own segment, every address is a symbol, and the segment name carries the original address, so
link.py puts each piece back in place. Whatever MASM cannot reproduce byte for byte is written as DB with the
instruction in the comment. Input: export/functions.tsv and export/code.tsv (ExportMap.java), names.tsv (names.py,
optional). Output (local only, the source is proprietary): .cache/<module>-source/<dll>/asm, layout.json, raw/.
"""
import argparse
import json
import shutil
import struct
import time
from array import array
from bisect import bisect_left, bisect_right
from collections import defaultdict
from concurrent.futures import ProcessPoolExecutor

import masm
from pe import Image
from shapes import HEAD32, HEAD64, SEGMENT, Shapes
from toolchain import DLLS, JOBS, WORK

SOURCE_DATA = (".rdata", ".data", "STLPORT_")
BLOCK = 0x10000  # Functions without a known class: one file per 64 KB of addresses.
DATA_FILE = 0x20000
PRINTABLE = frozenset(range(0x20, 0x7F)) | {9, 10, 13}

G = {}  # Per-process state: image, relocation sites, code cells, and in the second pass labels and names.


def setup(dll, state):
    im = Image.load(DLLS[dll])
    G.update(image=im, md=masm.decoder(im.x64), sites=array("I", im.relocations()), text=im.section(".text"), **state)


def items(start, end):
    """Yields (rva, insn or None, size) covering [start, end): instructions, and data pieces cut at relocations.

    Decoding restarts at every cell (function entries, run bounds), so the result does not depend on `start`. A
    relocated pointer never begins inside an opcode: where the code map says otherwise it is a jump table.
    """
    im, sites, cells, md = G["image"], G["sites"], G["cells"], G["md"]
    c = bisect_right(cells, start) - 1
    at = start
    while at < end:
        stop = min(cells[c + 1] if c + 1 < len(cells) else end, end)
        if not G["is_code"][c]:
            yield from data_items(at, stop)
            at = stop
        while at < stop:
            i = bisect_left(sites, at)
            site = sites[i] if i < len(sites) else end
            if site == at:
                yield from data_items(at, min(at + im.ptr, stop))
                at = min(at + im.ptr, stop)
                continue
            for insn in md.disasm(im.read(at, stop - at), im.base + at):
                if site < at + insn.size and fields(at, insn) is None:
                    break
                yield at, None if insn.mnemonic == "int3" else insn, insn.size  # int3 is padding, not code.
                at += insn.size
                while site < at:
                    i += 1
                    site = sites[i] if i < len(sites) else end
                if site == at:
                    break
            else:
                if at < stop:  # Undecodable: one byte as data, then try again.
                    yield at, None, 1
                    at += 1
                continue
            if site > at:  # Broke on a pointer that starts inside the opcode.
                yield from data_items(at, min(site, stop))
                at = min(site, stop)
        c += 1


def make_cells(runs, entries, lo, hi, sites, ptr):
    """Partition of [lo, hi) at every run bound and function entry, and whether each cell is code."""
    bounds = sorted({lo, *(v for run in runs for v in run if lo < v < hi), *(e for e in entries if lo < e < hi)})
    inside = {site + k for site in sites for k in range(1, ptr)}  # A bound cannot split a relocated pointer.
    bounds = [b for b in bounds if b not in inside]
    starts = [r[0] for r in runs]
    code = []
    for b in bounds:
        r = bisect_right(starts, b) - 1
        code.append(r >= 0 and runs[r][0] <= b < runs[r][1])
    return bounds, code


def data_items(at, end):
    sites, ptr = G["sites"], G["image"].ptr
    i = bisect_left(sites, at)
    while at < end:
        site = sites[i] if i < len(sites) else end
        if site == at and at + ptr <= end:
            yield at, None, ptr
            at += ptr
            i += 1
        else:
            stop = min(site if site > at else at + 1, end)
            yield at, None, stop - at
            at = stop


def fields(rva, insn):
    """[(offset in the instruction, target rva, addend-free value)] of its relocated fields; None when one is odd."""
    sites, im = G["sites"], G["image"]
    i, out = bisect_left(sites, rva), []
    while i < len(sites) and sites[i] < rva + insn.size:
        at = sites[i] - rva
        if at not in (insn.encoding.disp_offset, insn.encoding.imm_offset) and at != insn.size - im.ptr:
            return None
        if at + im.ptr > insn.size:
            return None
        out.append((at, im.pointer(sites[i])))
        i += 1
    return out


def branch_form(insn):
    b = bytes(insn.bytes)
    if len(b) == 5 and b[0] == 0xE8:
        return "call {}"
    if len(b) == 5 and b[0] == 0xE9:
        return "jmp NEAR PTR {}"
    if len(b) == 2 and (b[0] == 0xEB or b[0] & 0xF0 == 0x70):
        return insn.mnemonic + " SHORT {}"
    if len(b) == 6 and b[0] == 0x0F and b[1] & 0xF0 == 0x80:
        return insn.mnemonic + " NEAR PTR {}"
    if len(b) == 2 and 0xE0 <= b[0] <= 0xE3:
        return insn.mnemonic + " {}"
    return None


def render(rva, insn, name):
    """(text or None, shape, bytes to expect, targets). name(value) gives the symbol of an address."""
    found = fields(rva, insn)
    if found is None:
        return None, None, None, []
    symbols, want = {}, bytearray(insn.bytes)
    for at, value in found:
        symbols[value] = name(value)
        want[at:at + G["image"].ptr] = bytes(G["image"].ptr)
    rip = masm.rip_target(insn) if G["image"].x64 else None
    if rip is not None:
        symbols[rip] = name(rip)
        want[insn.encoding.disp_offset:insn.encoding.disp_offset + 4] = bytes(4)
    text = masm.line(insn, symbols)
    return text, masm.shape(insn, text), bytes(want), list(symbols)


def scan(span):
    """First pass over [start, end): item starts, every referenced address, short branches and new shapes."""
    starts, targets, shorts, samples = array("I"), set(), [], {}
    im = G["image"]
    placeholder = lambda value: f"D_{value & 0xFFFFFFFF:08x}"
    for rva, insn, size in items(*span):
        starts.append(rva)
        if insn is None:
            if size == im.ptr and G["sites"][min(bisect_left(G["sites"], rva), len(G["sites"]) - 1)] == rva:
                targets.add(im.pointer(rva))
            continue
        target = masm.branch_target(insn)
        if target is not None:
            targets.add(target)
            if size == 2:
                shorts.append((rva, target - im.base))
            continue
        text, key, want, refs = render(rva, insn, placeholder)
        targets.update(refs)
        if key is not None and key not in G["known"] and key not in samples:
            samples[key] = (text, want)
    return starts, targets, shorts, samples


def symbol(value):
    """Symbol expression of an address (absolute), always resolvable by link.py."""
    im = G["image"]
    rva = value - im.base
    got = G["names"].get(rva)
    if got:
        return got
    s = im.section_at(rva) if rva >= 0 else None
    if s is None:
        return f"__ImageBase{'+' if rva >= 0 else '-'}{masm.number(abs(rva))}"
    if s.name == ".text":  # Inside an instruction: the label of its start plus an offset.
        at = G["starts"][bisect_right(G["starts"], rva) - 1]
        return f"{G['names'][at]}+{rva - at}"
    raise KeyError(hex(value))


def string_at(rva):
    """Text of the string at an address, for comments."""
    raw = G["image"].read(rva, 160)
    end = raw.find(b"\0")
    if end >= 4 and all(c in PRINTABLE for c in raw[:end]):
        return raw[:end].decode("ascii")
    wide = raw[: len(raw) & ~1]
    text = []
    for (c,) in struct.iter_unpack("<H", wide):
        if c == 0:
            break
        if c not in PRINTABLE:
            return None
        text.append(chr(c))
    return "".join(text) if len(text) >= 4 else None


def comment(rva, targets):
    parts = [f"{G['image'].base + rva:08x}"]
    for t in targets:
        s = G["image"].section_at(t - G["image"].base)
        text = string_at(t - G["image"].base) if s and s.name in SOURCE_DATA else None
        if text:
            parts.append(json.dumps(text[:100], ensure_ascii=True))
    return " ".join(parts)


def db(raw):
    return "DB " + ",".join(masm.number(b) for b in raw)


def data_lines(rva, size, code):
    """Lines of one data piece that contains no label and no relocation."""
    raw = G["image"].read(rva, size)
    if size > 3 and len(set(raw)) == 1:
        yield f"    DB {size} DUP({masm.number(raw[0])})"
        return
    if code:
        for i in range(0, size, 16):
            yield "    " + db(raw[i:i + 16])
        return
    at = 0
    while at < size:
        end = at
        while end < size and raw[end] in PRINTABLE:
            end += 1
        if end - at >= 4 and end < size and raw[end] == 0:
            parts, i = [], at
            while i < end:
                j = i
                while j < end and raw[j] >= 0x20 and j - i < 100:
                    j += 1
                if j > i:
                    parts.append('"' + raw[i:j].decode("ascii").replace('"', '""') + '"')
                else:
                    parts.append(str(raw[j]))
                    j += 1
                i = j
            for i in range(0, len(parts), 4):
                yield "    DB " + ",".join(parts[i:i + 4]) + (",0" if i + 4 >= len(parts) else "")
            at = end + 1
            continue
        end = at
        while end < size and raw[end] == 0:
            end += 1
        if end - at >= 8:
            yield f"    DB {end - at} DUP(0)"
            at = end
            continue
        if (rva + at) % 4 == 0 and size - at >= 4:
            value, = struct.unpack_from("<I", raw, at)
            real, = struct.unpack_from("<f", raw, at)
            note = f"\t; {real:.7g}" if value and 1e-6 < abs(real) < 1e9 else ""
            yield f"    DD {masm.number(value)}{note}"
            at += 4
        else:
            stop = min(size, at + 4 - (rva + at) % 4)
            yield "    " + db(raw[at:stop])
            at = stop


def code_unit(start, end):
    """(lines, symbols used, relocatable, counters) of one function."""
    im, names, known = G["image"], G["names"], G["known"]
    lines, used, movable, asm, raw = [], set(), True, 0, 0
    text_end = im.base + G["text"].end

    def name(value):
        got = symbol(value)
        used.add(got.split("+")[0].split("-")[0])
        return got

    for rva, insn, size in items(start, end):
        label = names.get(rva)
        if label:
            lines.append(f"{label} LABEL NEAR")
        cut = [r for r in range(rva + 1, rva + size) if r in names] if insn is None and size > im.ptr else []
        if insn is None:
            i = bisect_left(G["sites"], rva)
            if size == im.ptr and i < len(G["sites"]) and G["sites"][i] == rva:
                lines.append(f"    {'DQ' if im.x64 else 'DD'} {'' if im.x64 else 'OFFSET '}{name(im.pointer(rva))}")
                continue
            for lo, hi in zip([rva, *cut], [*cut, rva + size]):
                if lo != rva:
                    lines.append(f"{names[lo]} LABEL NEAR")
                lines.extend(data_lines(lo, hi - lo, True))
            continue
        target, form = masm.branch_target(insn), None
        if target is not None:
            form = branch_form(insn)
            if form and im.section_at(target - im.base):
                asm += 1
                lines.append(f"    {form.format(name(target))}\t; {im.base + rva:08x}")
                continue
            movable = False
        else:
            text, key, _, refs = render(rva, insn, name)
            if text is not None and known.get(key):
                asm += 1
                lines.append(f"    {text}\t; {comment(rva, refs)}")
                if im.x64 and any(op.type == 3 and op.mem.base != 41 and im.base + op.mem.disp < text_end
                                  and op.mem.disp >= G["text"].rva and op.mem.index for op in insn.operands):
                    movable = False  # Switch table addressed by RVA: right only at the original address.
                continue
            if im.x64 and masm.rip_target(insn) is not None:
                movable = False
        raw += 1
        note = f"\t; {im.base + rva:08x} {insn.mnemonic} {insn.op_str}"
        sites, at = G["sites"], rva
        i = bisect_left(sites, rva)
        while i < len(sites) and sites[i] < rva + size:
            if sites[i] > at:
                lines.append("    " + db(im.read(at, sites[i] - at)) + note)
            lines.append(f"    {'DQ ' if im.x64 else 'DD OFFSET '}{name(im.pointer(sites[i]))}")
            at, note = sites[i] + im.ptr, ""
            i += 1
        if at < rva + size:
            lines.append("    " + db(im.read(at, rva + size - at)) + note)
    return lines, used, movable, asm, raw


def write_code(job):
    path, units = job
    im, names = G["image"], G["names"]
    body, used, fixed, asm, raw = [], set(), [], 0, 0
    for start, end in units:
        lines, refs, movable, a, r = code_unit(start, end)
        seg = f"f_{im.base + start:08x}"
        title = G["titles"].get(start)
        body.append(f"\n; ---- {title or names[start]}  ({end - start} bytes)")
        body.append(f"{seg} {SEGMENT[im.x64]}")
        body.extend(lines)
        body.append(f"{seg} ENDS")
        used |= refs
        asm += a
        raw += r
        if not movable:
            fixed.append(start)
    write_file(path, units, body, used)
    return asm, raw, fixed


def write_data(job):
    path, start, end, bss = job
    im, names, labels, sites = G["image"], G["names"], G["labels"], G["sites"]
    body, used = [], set()
    kind = ("SEGMENT BYTE 'BSS'" if im.x64 else "SEGMENT BYTE PUBLIC FLAT 'BSS'") if bss else SEGMENT[im.x64].replace("CODE", "DATA")
    seg = f"d_{im.base + start:08x}"
    body.append(f"{seg} {kind}")
    i, at = bisect_left(labels, start), start
    while at < end:
        if i < len(labels) and labels[i] == at:
            body.append(f"{names[at]} LABEL BYTE\t; {im.base + at:08x}")
            i += 1
        stop = min(labels[i] if i < len(labels) else end, end)
        if bss:
            body.append(f"    DB {stop - at} DUP(?)")
            at = stop
            continue
        while at < stop:
            k = bisect_left(sites, at)
            site = sites[k] if k < len(sites) else end
            if site == at and at + im.ptr <= stop:
                value = im.pointer(at)
                got = symbol(value)
                used.add(got.split("+")[0].split("-")[0])
                text = string_at(value - im.base)
                body.append(f"    {'DQ ' if im.x64 else 'DD OFFSET '}{got}" + (f"\t; {json.dumps(text[:100])}" if text and not got.startswith("f") else ""))
                at += im.ptr
            else:
                cut = min(site if site > at else at + 1, stop)
                body.extend(data_lines(at, cut - at, False))
                at = cut
    body.append(f"{seg} ENDS")
    write_file(path, [(start, end)], body, used)


def write_file(path, spans, body, used):
    im, names, labels = G["image"], G["names"], G["labels"]
    own = [names[labels[i]] for lo, hi in spans for i in range(bisect_left(labels, lo), bisect_left(labels, hi))]
    mine = set(own)
    head = [HEAD64 if im.x64 else HEAD32 + "OPTION DOTNAME\n"]
    for s in sorted(used - mine):
        head.append(f"EXTERN {s}:{'NEAR' if s in G['code_names'] else 'BYTE'}\n")
    head += [f"PUBLIC {s}\n" for s in own]
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("".join(head) + "\n".join(body) + "\nEND\n", "ascii", newline="\n")


def read_ranges(path):
    return [tuple(int(v, 16) for v in line.split("\t")[:2]) for line in path.read_text("utf-8").splitlines()]


def merge_units(entries, shorts, starts, lo, hi):
    """Unit bounds: function entries at item starts, minus those a 2-byte branch jumps across."""
    known = set(starts)
    bounds = sorted({lo, *(e for e in entries if lo <= e < hi and e in known)})
    drop = set()
    for source, target in shorts:
        a, b = bisect_right(bounds, source) - 1, bisect_right(bounds, target) - 1
        if a != b:
            drop.update(bounds[min(a, b) + 1:max(a, b) + 1])
    bounds = [b for b in bounds if b not in drop]
    return list(zip(bounds, [*bounds[1:], hi])), len(drop)


def generate(dll, limit=None):
    began = time.time()
    out = WORK / dll
    export = out / "export"
    im = Image.load(DLLS[dll])
    text = im.section(".text")
    hi = min(text.rva + (limit or text.vsize), text.rva + text.vsize)
    runs = [(a, min(b, hi)) for a, b in read_ranges(export / "code.tsv") if text.rva <= a < hi]
    functions = [line.split("\t") for line in (export / "functions.tsv").read_text("utf-8").splitlines()]
    entries = {int(f[0], 16) for f in functions}
    names, titles, groups = {}, {}, {}
    if (out / "names.tsv").exists():
        for line in (out / "names.tsv").read_text("utf-8").splitlines():
            rva, name, title, group = line.split("\t")
            names[int(rva, 16)], titles[int(rva, 16)] = name, title
            if group:
                groups[int(rva, 16)] = group
    shapes = Shapes(WORK / f"shapes-{'x64' if im.x64 else 'x86'}.json", im.x64)

    cells, is_code = make_cells(runs, entries, text.rva, hi, [r for r in im.relocations() if text.rva <= r < hi], im.ptr)
    state = {"cells": array("I", cells), "is_code": is_code, "known": shapes.known}
    cuts = sorted({text.rva, *(e for e in entries if text.rva <= e < hi)})
    step = max(1, len(cuts) // (JOBS * 8))
    edges = [*cuts[::step], hi]
    starts, targets, shorts, samples = array("I"), set(), [], {}
    with ProcessPoolExecutor(JOBS, initializer=setup, initargs=(dll, state)) as pool:
        for s, t, sh, sa in pool.map(scan, zip(edges, edges[1:])):
            starts.extend(s)
            targets |= t
            shorts += sh
            samples.update(sa)
    print(f"{dll}: {len(starts)} items, {len(targets)} targets, {len(samples)} new shapes ({time.time() - began:.0f}s)", flush=True)
    shapes.learn(samples)
    print(f"{dll}: shapes known {len(shapes.known)}, not reproducible {sum(not v for v in shapes.known.values())} ({time.time() - began:.0f}s)", flush=True)

    sites = im.relocations()
    raw_sections = [s for s in im.sections if s.name != ".text" and s.name not in SOURCE_DATA]
    for site in sites:  # Pointers in data and in the sections kept as bytes.
        if not text.rva <= site < text.end:
            targets.add(im.pointer(site))
    units, merged = merge_units(entries, shorts, starts, text.rva, hi)
    unit_starts = {u[0] for u in units}
    rvas = {t - im.base for t in targets}
    rvas |= unit_starts | {e for e in entries if text.rva <= e < hi}
    item_set, labels, absolute, code_names = set(starts), [], {}, set()
    entry_point = struct.unpack_from("<I", im.data, im.opt + 16)[0]
    for rva in sorted(rvas):
        s = im.section_at(rva) if rva > 0 else None
        if s is None:
            continue
        va = f"{im.base + rva:08x}"
        if s.name == ".text":
            if rva >= hi:
                names[rva] = absolute_name = f"X_{va}"
                absolute[absolute_name] = rva
                code_names.add(absolute_name)
                continue
            if rva not in item_set:
                inner = starts[bisect_right(starts, rva) - 1]
                if inner not in rvas:
                    names.setdefault(inner, f"L_{im.base + inner:08x}")
                    code_names.add(names[inner])
                    labels.append(inner)
                names.pop(rva, None)
                continue
            names.setdefault(rva, f"{'F' if rva in entries or rva in unit_starts else 'L'}_{va}")
            code_names.add(names[rva])
        elif s in raw_sections:
            names[rva] = f"V_{va}"
            absolute[names[rva]] = rva
            if s.code:
                code_names.add(names[rva])
            continue
        else:
            names.setdefault(rva, f"D_{va}")
        labels.append(rva)
    labels = sorted(set(labels))
    kept = set(labels)
    names = {r: n for r, n in names.items() if r in kept or n in absolute}

    asm = out / "asm"
    if asm.exists():
        shutil.rmtree(asm)
    files = defaultdict(list)
    for unit in units:
        group = groups.get(unit[0])
        files[f"{group}.asm" if group else f"text/text_{im.base + unit[0] - (unit[0] % BLOCK):08x}.asm"].append(unit)
    jobs = sorted(((asm / name, spans) for name, spans in files.items()), key=lambda j: -sum(b - a for a, b in j[1]))
    data_jobs = []
    for s in im.sections:
        if s.name not in SOURCE_DATA:
            continue
        filled, at = min(s.vsize, s.rawsize), s.rva
        while at < s.rva + filled:
            i = bisect_left(labels, at + DATA_FILE)
            stop = min(labels[i] if i < len(labels) else s.rva + filled, s.rva + filled)
            data_jobs.append((asm / "data" / f"{s.name.strip('._').lower()}_{im.base + at:08x}.asm", at, stop, False))
            at = stop
        if s.vsize > s.rawsize:
            data_jobs.append((asm / "data" / f"{s.name.strip('._').lower()}_bss.asm", s.rva + filled, s.rva + s.vsize, True))
    state |= {"known": shapes.known, "names": names, "labels": array("I", labels), "starts": starts, "titles": titles, "code_names": code_names}
    total, fallback, fixed = 0, 0, []
    with ProcessPoolExecutor(JOBS, initializer=setup, initargs=(dll, state)) as pool:
        done = pool.map(write_data, data_jobs)
        for a, r, f in pool.map(write_code, jobs, chunksize=4):
            total, fallback = total + a, fallback + r
            fixed += f
        list(done)

    raw_dir = out / "raw"
    shutil.rmtree(raw_dir, ignore_errors=True)
    raw_dir.mkdir()
    (raw_dir / "headers.bin").write_bytes(im.data[:im.headers_size])
    tail = max(s.raw + s.rawsize for s in im.sections)
    (raw_dir / "overlay.bin").write_bytes(im.data[tail:])
    for s in raw_sections:
        (raw_dir / f"{s.name}.bin").write_bytes(im.data[s.raw:s.raw + s.rawsize])
    if hi < text.end:
        (raw_dir / ".text.tail.bin").write_bytes(im.read(hi, text.rva + text.rawsize - hi))
    rva, size = im.dirs[5]
    at, padding = im.offset(rva), {}
    end = at + size
    while at + 8 <= end:
        page, length = struct.unpack_from("<II", im.data, at)
        last, = struct.unpack_from("<H", im.data, at + length - 2)
        if last and last >> 12 == 0:
            padding[page] = last
        at += length
    layout = {
        "base": im.base, "x64": im.x64, "file_size": len(im.data), "text_tail": hi if hi < text.end else None,
        "sections": [{"name": s.name, "rva": s.rva, "vsize": s.vsize, "raw": s.raw, "rawsize": s.rawsize,
                      "source": s.name == ".text" or s.name in SOURCE_DATA} for s in im.sections],
        "absolute": absolute, "fixed": sorted(fixed), "entry_point": entry_point, "reloc_padding": padding,
        "raw_relocs": [r for r in sites if not (text.rva <= r < hi) and im.section_at(r).name not in SOURCE_DATA],
        "units": len(units), "instructions": total, "fallback": fallback,
    }
    (out / "layout.json").write_text(json.dumps(layout), "utf-8", newline="\n")
    print(f"{dll}: {len(units)} units ({merged} entries merged), {len(jobs)} code files, {len(data_jobs)} data files, "
          f"{total} instructions as text, {fallback} as DB, {len(fixed)} units tied to their address ({time.time() - began:.0f}s)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dll", choices=DLLS)
    parser.add_argument("--limit", type=lambda v: int(v, 0), help="only the first bytes of .text (quick test)")
    args = parser.parse_args()
    generate(args.dll, args.limit)
