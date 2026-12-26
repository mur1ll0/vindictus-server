"""Replaces functions of a 1.69 DLL by C++ of ours: `native.py [--module <name>] --in <dll> --out <dll>`.

Compiles <module>-native/src/*.cpp (client-native, server-native, engine-native) for x86 and links the objects into a
new section of the given DLL (the original or one already patched by scripts/client). A function defined with REPLACE(address, ...) takes the
place of the one at that address: the original entry becomes a jump. One defined with SLOT(address, ...) takes the place
of the function pointer stored at that address: a slot of a virtual table, a callback, an entry of the table of global
constructors (where new classes register themselves). Names ending in an address resolve to it, so the C++ calls the
DLL's functions and uses its variables; ORIGINAL(address, ...) is a private copy of the body being replaced, assembled
from the generated source. Any entry or pointer that no longer has its original value is refused: another patch owns it.
A function another step of the chain changed inside (a class limit, a detour) keeps that change: its ORIGINAL is the
function in place, reached past the entry by its first instructions moved to the new section (Builder.detour).
"""
import argparse
import bisect
import hashlib
import json
import re
import struct
import subprocess
import tempfile
from collections import defaultdict
from pathlib import Path
from typing import NamedTuple

import coff
import masm
from link import PIECE
from pe import Image, reloc_blocks
from toolchain import DLLS, LOW_PRIORITY, MODULE, MODULES, ROOT, WORK, msvc

SOURCES = ROOT / f"{MODULE}-native"
SECTION = b".hsrc"
FLAGS = 0xE0000060  # Code and data, read, write, execute: one section holds everything.
NAME = re.compile(r"^[_@]?(?:(replace|original|slot)_|\w*?_?)([0-9a-f]{8})(?:@\d+)?$")
BASE = MODULES[MODULE]


class NativeError(RuntimeError):
    pass


class Taken(NamedTuple):
    """A place of our objects that holds the address of a function of ours: what somebody will call without the linker knowing how."""
    site: int
    function: int
    code: bool  # An instruction; otherwise a word of a table built by the compiler.
    file: str


class Linked(NamedTuple):
    functions: dict  # {rva: name} of our functions.
    data: list       # (rva, end, name, file) of our variables, sorted.
    taken: list


class Ends(NamedTuple):
    """How a function leaves the stack and what it takes from its caller."""
    pops: int | None   # None: it ends in a jump whose target is not known here.
    slot: int | None   # Offset in a virtual table of the method it ends in, when it ends in one.
    reads: int         # Bytes of the arguments read through a frame.
    this: bool         # Reads ECX, or EDX, as the caller left them.
    edx: bool


def ends(image, rva):
    """Follows the function to its ends, jumps to other functions included: they take off what the caller of this one pushed."""
    md, todo, seen, rets = masm.decoder(False), [(rva, frozenset(("ecx", "edx")), False)], set(), {}
    slot, reads, alive, loaded = None, 0, set(), {}
    while todo and len(seen) < 20000:
        at, live, frame = todo.pop()
        while (at, live, frame) not in seen:
            seen.add((at, live, frame))
            insn = next(md.disasm(image.read(at, 16), at), None)
            if insn is None or insn.mnemonic == "int3":
                break
            name, ops = insn.mnemonic, insn.operands
            if live:
                read, written = ({FULL.get(md.reg_name(r), "") for r in group} for group in insn.regs_access())
                same = name in ("xor", "sub", "sbb") and len(ops) == 2 and ops[0].type == ops[1].type == 1 and ops[0].reg == ops[1].reg
                if name != "push" and not same:  # A push of either keeps it or makes room.
                    alive |= live & read
                live = frozenset() if name == "call" else live - written
            if name == "mov" and insn.op_str == "ebp, esp":
                frame = True
            for op in ops:
                if op.type == 3 and md.reg_name(op.mem.base or 0) not in ("esp", None) and not op.mem.index:
                    if md.reg_name(op.mem.base) == "ebp" and frame and op.mem.disp >= 8 and name != "lea":
                        reads = max(reads, op.mem.disp // 4 * 4 - 4)
                    elif name == "mov" and op is ops[1] and ops[0].type == 1:
                        loaded[md.reg_name(ops[0].reg)] = op.mem.disp
            if name == "ret":
                rets[at] = ops[0].imm if ops else 0
                break
            target = masm.branch_target(insn)
            if name == "jmp":
                if target is None and ops[0].type == 1:
                    slot = loaded.get(md.reg_name(ops[0].reg))
                elif target is None and ops[0].mem.base and not ops[0].mem.index:
                    slot = ops[0].mem.disp
                if target is None:
                    break
                at = target
                continue
            if name[0] == "j" and target is not None:
                todo.append((target, live, frame))
            at += insn.size
    return Ends(rets[min(rets, key=lambda a: (a < rva, a))] if rets else None, None if rets else slot, reads, "ecx" in alive, "edx" in alive)


FULL = {part: full for full in ("ecx", "edx") for part in (full, full[1:], full[1] + "l", full[1] + "h")}


def compile_sources(sources, out):
    """x86 objects of our C++; no CRT start-up, exceptions, RTTI or stack cookies, which the DLL does not provide."""
    cl = msvc() / "x86" / "cl.exe"
    include = msvc().parents[1] / "include"
    objects = []
    for source in sources:
        obj = out / (source.stem + ".obj")
        run = subprocess.run([str(cl), "/nologo", "/c", "/O2", "/Oi", "/Oy-", "/W4", "/WX", "/GS-", "/GR-", "/EHs-c-", "/Zl", "/Gy", "/Zc:threadSafeInit-",
                              "/arch:SSE2", "/fp:precise", "/std:c++20", f"/I{SOURCES / 'include'}", f"/I{include}", f"/Fo{obj}", str(source)],
                             capture_output=True, text=True, errors="replace", creationflags=LOW_PRIORITY)
        if run.returncode:
            raise NativeError(f"{source.name}:\n{run.stdout}{run.stderr}")
        objects.append(obj)
    return objects


def library_names():
    """{name: rva} of the runtime functions Ghidra recognised in the DLL (memcpy, _ftol2_sse...), when unique."""
    found = defaultdict(set)
    for line in (WORK / "v169" / "export" / "functions.tsv").read_text("utf-8").splitlines():
        rva, name, namespace, thunk, *_ = line.split("\t")
        if namespace == "Global" and not thunk:
            found[name.lstrip("_")].add(int(rva, 16))
    return {n: next(iter(r)) for n, r in found.items() if len(r) == 1}


def make_room(data, image):
    """Header space for one more section: when the table is full, the PE header slides over the unused DOS stub."""
    end = image.table + 40 * (len(image.sections) + 1)
    first = min(s.raw for s in image.sections if s.rawsize)
    if end <= min(first, image.headers_size):
        return
    size = image.table + 40 * len(image.sections) - image.pe
    if 0x40 + size + 40 > min(first, image.headers_size):
        raise NativeError("no header space for another section")
    block = bytes(data[image.pe:image.pe + size])
    data[0x40:image.pe + size] = bytes(image.pe + size - 0x40)
    data[0x40:0x40 + size] = block
    struct.pack_into("<I", data, 60, 0x40)


class Builder:
    def __init__(self, target):
        self.image = Image(target)
        if self.image.x64 or self.image.base != BASE:
            raise NativeError(f"only the 1.69 {MODULE}.dll is patched; the NA one is a reference")
        if any(s.name == SECTION.decode() for s in self.image.sections):
            raise NativeError(f"the DLL already has {SECTION.decode()}: start from the copy before it")
        self.source = Image.load(DLLS["v169"])
        last = self.image.sections[-1]
        self.start = -(-last.end // self.image.section_align) * self.image.section_align
        self.body = bytearray()
        self.relocs, self.replaced, self.slots, self.pieces = [], {}, {}, []
        self.copies, self.library, self.sites, self.detours, self.moved_sites, self.starts = {}, None, None, [], None, None
        self.ours = 0  # Pieces of our objects: they come first, the copies of originals after them.

    def add(self, data, size, align=16):
        self.body += bytes(-len(self.body) % align)
        rva = self.start + len(self.body)
        self.body += data + bytes(size - len(data))
        return rva

    def load(self, path):
        machine, sections, symbols = coff.read(Path(path).read_bytes())
        if machine != 0x14C:
            raise NativeError(f"{path}: not an x86 object")
        place, dropped = {}, set()
        for i, s in enumerate(sections, 1):
            if s.name.startswith((".debug", ".drectve", ".chks64", ".llvm")) or not s.size:
                dropped.add(i)
            elif s.name.startswith((".CRT", ".tls", ".xdata")):
                raise NativeError(f"{path}: section {s.name} needs run-time support the DLL lacks (global constructor, TLS or exception)")
            else:
                place[i] = self.add(s.data, s.size)
        public = {}
        for sym in symbols:
            if sym and sym.section in place and sym.storage == 2:
                public[sym.name] = place[sym.section] + sym.value
                m = NAME.match(sym.name)
                if m and m[1] in ("replace", "slot"):
                    self.check_convention(sym.name)
                    rva, taken = int(m[2], 16) - BASE, self.slots if m[1] == "slot" else self.replaced
                    if rva in taken:
                        raise NativeError(f"{m[2]} replaced twice")
                    taken[rva] = public[sym.name]
        self.pieces.append((Path(path).name, sections, symbols, place))
        self.ours += 1
        return public

    @staticmethod
    def objects(rva):
        """Objects that may hold a function: its own file first, then all of them (merged entries)."""
        folder = WORK / "v169" / "obj"
        group = f"text/text_{BASE + (rva & ~0xFFFF):08x}"
        for line in (WORK / "v169" / "names.tsv").read_text("utf-8").splitlines():
            f = line.split("\t")
            if f[0] == f"{rva:x}":
                group = f[3] or group
        likely = folder / f"{group}.obj"
        if likely.exists():
            yield likely
        yield from (p for p in folder.rglob("*.obj") if p != likely)

    def original(self, rva):
        """Copy of an original function in the new section, taken from its generated object."""
        if rva in self.copies:
            return self.copies[rva]
        layout = json.loads((WORK / "v169" / "layout.json").read_text("utf-8"))
        if rva in layout["fixed"]:
            raise NativeError(f"{BASE + rva:08x} depends on its address and cannot be copied")
        wanted = f"f_{BASE + rva:08x}"
        for path in self.objects(rva):
            raw = path.read_bytes()
            if wanted.encode() not in raw:
                continue
            _, sections, symbols = coff.read(raw)
            index = next((i for i, s in enumerate(sections, 1) if s.name == wanted), None)
            if index is None:
                continue
            place = {i: int(PIECE.match(s.name)[1], 16) - BASE for i, s in enumerate(sections, 1) if PIECE.match(s.name)}
            section = sections[index - 1]
            if self.image.read(rva, section.size) != self.source.read(rva, section.size):
                self.copies[rva] = self.detour(rva, section.size)
                return self.copies[rva]
            place[index] = self.copies[rva] = self.add(section.data, section.size)
            keep = [s if i == index else s._replace(relocs=[]) for i, s in enumerate(sections, 1)]
            self.pieces.append((path.name, keep, symbols, place))
            return self.copies[rva]
        raise NativeError(f"no function starts at {BASE + rva:08x} in the generated source")

    def detour(self, rva, size):
        """Way into a function that another step of the chain changed inside, where a copy of the generated source would
        lose that change: its first instructions, moved, then a jump to the rest of the function, in place."""
        self.detours.append(rva)
        if rva not in self.replaced:
            return rva  # Its entry stays as the chain left it: the function itself.
        code, name = self.image.read(rva, size), f"{BASE + rva:08x}"
        moved, calls = 0, {}  # {offset of a moved relative call or jump: its target}
        for insn in masm.decoder(False).disasm(code[:32], rva):
            target = masm.branch_target(insn)
            if target is not None and insn.size == 5 and code[moved] in (0xE8, 0xE9) and not rva <= target < rva + size:
                calls[moved] = target
            elif target is not None or insn.mnemonic[0] == "j" or insn.mnemonic in ("ret", "retf", "int3"):
                raise NativeError(f"{name} was changed by another patch and starts with a {insn.mnemonic}, which cannot be moved")
            moved += insn.size
            if moved >= 5:
                break
        if moved < 5:
            raise NativeError(f"{name} was changed by another patch and its first instructions cannot be read")
        for insn in masm.decoder(False).disasm(code, rva):
            target = masm.branch_target(insn)
            if target is not None and insn.mnemonic != "call" and rva <= target < rva + moved:
                raise NativeError(f"{name} was changed by another patch and jumps back into its first instructions")
        if self.moved_sites is None:
            self.moved_sites = set(self.image.relocations())
        at = self.add(code[:moved] + b"\xE9" + bytes(4), moved + 5)
        struct.pack_into("<i", self.body, at - self.start + moved + 1, rva + moved - (at + moved + 5))
        for offset, target in calls.items():
            struct.pack_into("<i", self.body, at - self.start + offset + 1, target - (at + offset + 5))
        self.relocs += [at + site - rva for site in range(rva, rva + moved - 3) if site in self.moved_sites]
        return at

    def pointed(self, rva):
        """The function whose pointer the original DLL keeps at an address."""
        text, target = self.source.section(".text"), self.source.pointer(rva) - BASE
        if self.sites is None:
            self.sites = set(self.source.relocations())
        if rva not in self.sites or not text.rva <= target < text.end:
            raise NativeError(f"{BASE + rva:08x} does not hold a pointer to a function")
        return target

    def end_of(self, rva):
        """Where the next function of the generated source starts: a jump to it or past it leaves the function."""
        if self.starts is None:
            lines = (WORK / "v169" / "index.tsv").read_text("utf-8").splitlines()[1:]
            self.starts = sorted(int(line.split("\t", 1)[0], 16) - BASE for line in lines if line)
        at = bisect.bisect_right(self.starts, rva)
        return min(self.starts[at], rva + 0x4000) if at < len(self.starts) else rva + 0x4000

    def check_convention(self, name):
        """The declared convention must pop what the function it stands for pops, or the stack breaks at the first call."""
        m = NAME.match(name)
        size = re.search(r"@(\d+)$", name)
        if not m or not re.match(r"[_@](replace|original|slot|client|server|engine|stdshader|datacache|studiorender)_", name):  # A name of the generated source has no convention.
            return
        declared = 0 if not size else int(size[1]) if name[0] == "_" else max(int(size[1]) - 8, 0)
        rva = int(m[2], 16) - BASE
        if m[1] == "slot":
            rva = self.pointed(rva)
        reached, end = rva, self.end_of(rva)  # The furthest place the function jumps to: past it, a jump is its end.
        for insn in masm.decoder(False).disasm(self.source.read(rva, end - rva), rva):
            if insn.mnemonic == "int3":
                return  # Ends in a jump: nothing to compare with.
            if insn.mnemonic.startswith("j"):
                inside = insn.op_str.startswith("0x") and rva <= int(insn.op_str, 16) < end
                if inside:
                    reached = max(reached, int(insn.op_str, 16))
                elif insn.mnemonic == "jmp" and insn.address + insn.size > reached and insn.op_str.startswith("0x"):
                    return
            if insn.mnemonic == "ret":
                popped = insn.operands[0].imm if insn.operands else 0
                if popped != declared:
                    raise NativeError(f"{name}: the original function pops {popped} bytes and this declaration pops {declared}; "
                                      "use __cdecl for 0, __stdcall or __fastcall (this, unused, ...) otherwise")
                return

    def resolve(self, name, public):
        if name in public:
            return public[name]
        if name == "__ImageBase":
            return 0
        m = NAME.match(name)
        if m:
            if self.source.section_at(int(m[2], 16) - BASE) == self.source.section(".text"):
                self.check_convention(name)
            rva = int(m[2], 16) - BASE
            if not 0 < rva < self.source.sections[-1].end:
                raise NativeError(f"{name}: the address is outside the DLL")
            return self.original(rva) if m[1] == "original" else rva
        if self.library is None:
            self.library = library_names()
        bare = re.sub(r"@\d+$", "", name).lstrip("_@")
        if bare in self.library:
            return self.library[bare]
        raise NativeError(f"undefined symbol {name}: name it with its address or avoid the run-time library")

    def link(self, public):
        done = 0
        while done < len(self.pieces):  # Copies of originals join the list while it is walked.
            label, sections, symbols, place = self.pieces[done]
            done += 1
            for i, s in enumerate(sections, 1):
                if i not in place:
                    continue
                for r in s.relocs:
                    sym, at = symbols[r.symbol], place[i] + r.at
                    target = place[sym.section] + sym.value if sym.section in place else self.resolve(sym.name, public)
                    where = at - self.start
                    value, = struct.unpack_from("<I", self.body, where)
                    if r.kind == 6:  # DIR32
                        value += BASE + target
                        self.relocs.append(at)
                    elif r.kind == 20:  # REL32
                        value += target - (at + 4)
                    else:
                        raise NativeError(f"{label}: relocation type {r.kind} not supported")
                    struct.pack_into("<I", self.body, where, value & 0xFFFFFFFF)

    def listing(self, public):
        """What of ours the linked section holds, for the check of the functions whose address somebody keeps."""
        functions, data, taken = {}, [], []
        for label, sections, symbols, place in self.pieces[:self.ours]:
            starts = {}
            for sym in symbols:
                if sym and sym.section in place and sym.name[0] in "?@_":
                    if sections[sym.section - 1].flags & 0x20:
                        functions.setdefault(place[sym.section] + sym.value, sym.name)
                    else:
                        starts.setdefault(sym.section, {})[sym.value] = sym.name
            for i, names in starts.items():
                bounds = [*sorted(names), sections[i - 1].size]
                data += [(place[i] + a, place[i] + b, names[a], label) for a, b in zip(bounds, bounds[1:])]
        for label, sections, symbols, place in self.pieces[:self.ours]:
            for i in place:
                for r in sections[i - 1].relocs:
                    sym = symbols[r.symbol]
                    target = place[sym.section] + sym.value if sym.section in place else public.get(sym.name)
                    if r.kind == 6 and target in functions:
                        taken.append(Taken(place[i] + r.at, target, bool(sections[i - 1].flags & 0x20), label))
        return Linked(functions, sorted(data), taken)

    def finish(self):
        image = self.image
        sites = set(image.relocations())
        text = self.source.section(".text")
        data = bytearray(image.data)
        for rva in sorted(self.replaced):
            if not text.rva <= rva < text.end:
                raise NativeError(f"{BASE + rva:08x} is not code of the DLL")
            if rva not in self.detours and image.read(rva, 16) != self.source.read(rva, 16):  # A detour has looked at its first instructions.
                raise NativeError(f"the function at {BASE + rva:08x} was already changed by another patch")
            at = image.offset(rva)
            data[at:at + 5] = b"\xE9" + struct.pack("<i", self.replaced[rva] - (rva + 5))
            sites -= set(range(rva - 3, rva + 5))  # The loader must not rebase bytes of the jump.
        for rva, ours in sorted(self.slots.items()):
            if image.pointer(rva) != self.source.pointer(rva) or rva not in sites:
                raise NativeError(f"the pointer at {BASE + rva:08x} was already changed by another patch")
            struct.pack_into("<I", data, image.offset(rva), BASE + ours)
        table = reloc_blocks(sites | set(self.relocs), 3)
        table_rva = self.add(table, len(table))
        size = len(self.body)
        align = image.file_align
        tail = max(s.raw + s.rawsize for s in image.sections)
        del data[tail:]  # The signature no longer holds.
        make_room(data, image)
        moved = Image(data)
        raw = -(-tail // align) * align
        data += bytes(raw - len(data)) + self.body + bytes(-size % align)
        struct.pack_into("<8sIIIIIIHHI", data, moved.table + 40 * len(moved.sections), SECTION, size, self.start, -(-size // align) * align, raw, 0, 0, 0, 0, FLAGS)
        struct.pack_into("<H", data, moved.pe + 6, len(moved.sections) + 1)
        struct.pack_into("<I", data, moved.opt + 56, -(-(self.start + size) // image.section_align) * image.section_align)
        struct.pack_into("<I", data, moved.opt + 64, 0)  # The loader ignores the checksum of a DLL like this.
        struct.pack_into("<II", data, moved.dirs_at + 8 * 4, 0, 0)
        struct.pack_into("<II", data, moved.dirs_at + 8 * 5, table_rva, len(table))
        return bytes(data)


def apply(target, sources):
    """(patched bytes, {replaced function or pointer address: new address})."""
    builder = Builder(target)
    public = {}
    with tempfile.TemporaryDirectory(prefix="native-") as tmp:
        for obj in compile_sources(sources, Path(tmp)):
            public |= builder.load(obj)
        if not builder.replaced and not builder.slots:
            raise NativeError("no source defines a REPLACE or a SLOT")
        builder.link(public)
    apply.detours = [f"{BASE + a:08x}" for a in sorted(builder.detours)]  # Of the last call: originals kept in place.
    apply.linked = builder.listing(public)
    return builder.finish(), {f"{BASE + a:08x}": f"{BASE + b:08x}" for a, b in sorted((builder.replaced | builder.slots).items())}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--in", dest="source", type=Path, default=DLLS["v169"], help="DLL to patch (default: the original 1.69)")
    parser.add_argument("--out", type=Path, required=True)
    parser.add_argument("sources", nargs="*", type=Path, help="default: src/*.cpp of <module>-native")
    args = parser.parse_args()
    if args.out.resolve() in {p.resolve() for p in (*DLLS.values(), args.source)}:
        parser.error("--out must not overwrite the input or a reference DLL")
    before = args.source.read_bytes()
    sources = args.sources or sorted((SOURCES / "src").glob("*.cpp"))
    if not sources:
        parser.error(f"no C++ in {SOURCES / 'src'}")
    after, replaced = apply(before, sources)
    args.out.write_bytes(after)
    digest = lambda raw: hashlib.sha256(raw).hexdigest()
    print(json.dumps({"before_sha256": digest(before), "after_sha256": digest(after), "replaced": replaced, "in_place": apply.detours}, indent=1))


if __name__ == "__main__":
    try:
        main()
    except NativeError as error:
        raise SystemExit(f"native: {error}")
