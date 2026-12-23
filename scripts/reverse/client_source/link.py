"""Assembles the generated source and links it back into the DLL: `link.py na|v169 [--verify] [--server]`.

Nothing is copied from the original DLL except raw/ (headers, resources, the VMProtect section, the signature): code
and data come only from the assembled objects, and the relocation table is rebuilt from their relocations. --verify
compares the result with the original byte by byte.
"""
import argparse
import hashlib
import json
import re
import struct
import time
from collections import Counter

import coff
from pe import Image, reloc_blocks
from toolchain import DLLS, WORK, assemble_all

PIECE = re.compile(r"[fd]_([0-9a-f]{8,9})$")


def build_objects(dll, x64):
    """Assembles what changed since the last run."""
    out = WORK / dll
    asm, obj = out / "asm", out / "obj"
    pairs, wanted = [], set()
    for source in sorted(asm.rglob("*.asm")):
        target = obj / source.relative_to(asm).with_suffix(".obj")
        wanted.add(target)
        if not target.exists() or target.stat().st_mtime < source.stat().st_mtime:
            target.parent.mkdir(parents=True, exist_ok=True)
            pairs.append((source, target))
    for stale in set(obj.rglob("*.obj")) - wanted:
        stale.unlink()
    failures = assemble_all(sorted(pairs, key=lambda p: -p[0].stat().st_size), x64)
    if failures:
        count = sum(map(len, failures.values()))
        shown = [f"{s.relative_to(asm)}({e[0]}): {e[1]} {e[2]}" for s, es in failures.items() for e in es[:3]]
        raise SystemExit(f"{count} assembler errors in {len(failures)} files\n" + "\n".join(shown[:20]))
    return sorted(wanted), len(pairs)


class Linker:
    def __init__(self, dll):
        self.out = WORK / dll
        self.layout = json.loads((self.out / "layout.json").read_text("utf-8"))
        self.base, self.x64 = self.layout["base"], self.layout["x64"]
        self.image = bytearray(max(s["rva"] + max(s["vsize"], s["rawsize"]) for s in self.layout["sections"]))
        self.filled = bytearray(len(self.image))
        self.symbols = {"__ImageBase": 0, **self.layout["absolute"]}
        self.relocs = list(self.layout["raw_relocs"])
        self.pieces = []

    def put(self, rva, data):
        self.image[rva:rva + len(data)] = data
        self.filled[rva:rva + len(data)] = b"\1" * len(data)

    def load(self, objects):
        """Places every segment at the address in its name and defines the public symbols."""
        for path in objects:
            _, sections, symbols = coff.read(path.read_bytes())
            place = {}
            for i, s in enumerate(sections, 1):
                m = PIECE.match(s.name)
                if m:
                    place[i] = int(m[1], 16) - self.base
                elif s.size and not s.name.startswith((".debug", ".drectve")):
                    raise SystemExit(f"{path.name}: unexpected section {s.name}")
            for sym in symbols:
                if sym and sym.section in place and sym.storage == 2:
                    if sym.name in self.symbols:
                        raise SystemExit(f"{path.name}: {sym.name} defined twice")
                    self.symbols[sym.name] = place[sym.section] + sym.value
            for i, rva in place.items():
                s = sections[i - 1]
                if s.data:
                    self.put(rva, s.data)
                self.pieces.append((rva, s, symbols, place, path.name))

    def check_sizes(self):
        """A piece that grew would run over its neighbour."""
        pieces = sorted((rva, s.size, name) for rva, s, _, _, name in self.pieces)
        for (a, size, name), (b, _, _) in zip(pieces, pieces[1:]):
            if a + size > b:
                raise SystemExit(f"{name}: the piece at {self.base + a:08x} has {a + size - b} bytes too many")

    def relocate(self):
        x64, base, image = self.x64, self.base, self.image
        for rva, section, symbols, place, name in self.pieces:
            for r in section.relocs:
                sym, at = symbols[r.symbol], rva + r.at
                target = place[sym.section] + sym.value if sym.section in place else self.symbols.get(sym.name)
                if target is None:
                    raise SystemExit(f"{name}: undefined symbol {sym.name}")
                if x64 and r.kind == 1:  # ADDR64
                    value = struct.unpack_from("<Q", image, at)[0] + base + target
                    struct.pack_into("<Q", image, at, value & 0xFFFFFFFFFFFFFFFF)
                    self.relocs.append(at)
                elif not x64 and r.kind == 6:  # DIR32
                    struct.pack_into("<I", image, at, struct.unpack_from("<I", image, at)[0] + base + target & 0xFFFFFFFF)
                    self.relocs.append(at)
                elif (x64 and 4 <= r.kind <= 9) or (not x64 and r.kind == 20):  # REL32, REL32_1..5
                    extra = r.kind - 4 if x64 else 0
                    value = struct.unpack_from("<i", image, at)[0] + target - (at + 4 + extra)
                    struct.pack_into("<i", image, at, value)
                else:
                    raise SystemExit(f"{name}: relocation type {r.kind} not supported")

    def file(self):
        """The DLL: headers, sections, rebuilt relocation table and overlay."""
        raw = self.out / "raw"
        out = bytearray((raw / "headers.bin").read_bytes())
        if self.layout["text_tail"]:
            self.put(self.layout["text_tail"], (raw / ".text.tail.bin").read_bytes())
        holes = 0
        for s in self.layout["sections"]:
            out += bytes(s["raw"] - len(out)) if s["rawsize"] else b""
            if s["name"] == ".reloc":
                body = bytearray(self.reloc_table())
                body += bytes(s["rawsize"] - len(body))
            elif s["source"]:
                body = self.image[s["rva"]:s["rva"] + s["rawsize"]]
                used = min(s["rawsize"], s["vsize"])
                holes += used - sum(self.filled[s["rva"]:s["rva"] + used])
            else:
                body = (raw / f"{s['name']}.bin").read_bytes()
            if len(body) != s["rawsize"]:
                raise SystemExit(f"section {s['name']} has {len(body)} bytes, not {s['rawsize']}")
            out += body
        if holes:
            raise SystemExit(f"{holes} bytes of the source sections are not covered by any object")
        return bytes(out + (raw / "overlay.bin").read_bytes())

    def reloc_table(self):
        table = bytearray(reloc_blocks(self.relocs, 10 if self.x64 else 3))
        padding, at = self.layout["reloc_padding"], 0
        while at < len(table):  # Harmless type-0 filler the original linker left behind.
            page, length = struct.unpack_from("<II", table, at)
            if str(page) in padding and struct.unpack_from("<H", table, at + length - 2)[0] == 0:
                struct.pack_into("<H", table, at + length - 2, padding[str(page)])
            at += length
        return table


def differences(built, original, image):
    where, first = Counter(), {}
    if len(built) != len(original):
        where["size"] = abs(len(built) - len(original))
    if built == original:
        return where, first
    for s in image.sections:
        a, b = built[s.raw:s.raw + s.rawsize], original[s.raw:s.raw + s.rawsize]
        if a != b:
            bad = [i for i, (x, y) in enumerate(zip(a, b)) if x != y]
            where[s.name] = len(bad)
            first[s.name] = [f"{image.base + s.rva + i:08x}" for i in bad[:8]]
    if not where:
        where["headers/overlay"] = 1
    return where, first


def link(dll):
    linker = Linker(dll)
    objects, assembled = build_objects(dll, linker.x64)
    linker.load(objects)
    linker.check_sizes()
    linker.relocate()
    return linker, linker.file(), len(objects), assembled


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dll", choices=DLLS)
    parser.add_argument("--verify", action="store_true", help="fail unless the result equals the original")
    args = parser.parse_args()
    began = time.time()
    linker, built, count, assembled = link(args.dll)
    target = WORK / args.dll / DLLS[args.dll].name
    target.write_bytes(built)
    print(f"{args.dll}: {count} objects ({assembled} assembled), {target}, sha256 {hashlib.sha256(built).hexdigest()[:16]} ({time.time() - began:.0f}s)")
    if args.verify:
        original = DLLS[args.dll].read_bytes()
        image = Image(original)
        where, first = differences(built, original, image)
        want, got = set(image.relocations()), set(linker.relocs)
        if want != got or len(got) != len(linker.relocs):
            print("relocations missing", [hex(image.base + r) for r in sorted(want - got)[:10]], len(want - got),
                  "extra", [hex(image.base + r) for r in sorted(got - want)[:10]], len(got - want), "repeated", len(linker.relocs) - len(got))
        print("IDENTICAL to the original" if not where else f"DIFFERENT: {dict(where)} {first}")
        raise SystemExit(bool(where))
