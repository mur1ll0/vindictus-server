"""What uses a text, an address or a class, and whether it exists on the other side.

refs.py na|v169 <text>                 functions that mention a string containing the text, with file and line
refs.py na|v169 <address>              who refers to an address (function or data), and what the function there uses
refs.py na|v169 <address> --missing    everything reachable from the function by direct calls that has no pair (--depth)
refs.py na|v169 <text> --class         classes whose name contains the text: bases, tables, constructors and own slots,
                                       with the slot each one has in the same base class on the other side
refs.py na|v169 <class> --fields       data maps of a class: saved fields, map keys, inputs and outputs with their offsets,
                                       its network table (names and offsets) when it has one of its own, and the numbers of
                                       the activities, conditions, tasks and schedules it registers
Add --server for server.dll. An address is a VA of the DLL named.
"""
import argparse
import json
import re
from collections import defaultdict

import xref
from names import Namer
from pe import Image
from split_c import OTHER, read_names, read_pairs
from toolchain import DLLS, WORK

# typedescription_t of the engine: offsets of name, offset, size and flags, external name, input function; entry size.
FIELD = {True: (8, 16, 24, 32, 48, 88), False: (4, 8, 16, 20, 28, 52)}
KINDS = ("void", "float", "string", "vector", "quaternion", "int", "bool", "short", "char", "color32", "embedded", "custom", "classptr",
         "ehandle", "edict", "position", "time", "tick", "modelname", "soundname", "input", "function", "vmatrix", "vmatrix_worldspace",
         "matrix3x4_worldspace", "interval", "modelindex", "materialindex", "vector2d")
FLAGS = ((2, "save"), (4, "key"), (8, "input"), (16, "output"), (32, "table"), (64, "ptr"), (128, "override"))


class Index:
    def __init__(self, dll):
        self.dll, self.twin = dll, None
        self.names = Namer(dll)  # Strings and classes; the names come from the files already written.
        self.im, self.refs, self.classes = self.names.im, self.names.refs, self.names.classes
        self.known = read_names(dll)
        self.pair = {(n if dll == "na" else o): (o if dll == "na" else n, s) for n, o, s in read_pairs()}
        exported = xref.functions(dll)
        self.thunks = {f[0]: f[3] for f in exported}
        self.sizes = {f[0]: sum(int(b, 16) - int(a, 16) for a, b in (r.split("-") for r in f[6].split(","))) for f in exported if f[6]}
        self.where = {}
        path = WORK / dll / "index.tsv"
        if path.exists():
            for line in path.read_text("utf-8").splitlines()[1:]:
                f = line.split("\t")
                self.where[int(f[0], 16) - self.im.base] = f"{f[3]}:{f[4]}"
        self.other_base = Image.load(DLLS[OTHER[dll]]).base
        self.users = defaultdict(set)
        for rva, refs in self.refs.items():
            for _, kind, target in refs:
                if kind in "caj":
                    self.users[target].add(rva)
        self.tables = {t.rva: (c.name, t.offset) for c in self.classes.values() for t in c.tables}
        self.slots = defaultdict(list)
        for c in self.classes.values():
            for t in c.tables:
                for i, target in enumerate(t.slots):
                    self.slots[target].append((c.name, t.offset, i))

    def real(self, target):
        """The function behind a thunk."""
        seen = set()
        while self.thunks.get(target) and not self.thunks[target].startswith("ext:") and target not in seen:
            seen.add(target)
            target = int(self.thunks[target], 16)
        return target

    def label(self, rva):
        symbol, title, _ = self.known.get(rva, ("", "", ""))
        twin = self.pair.get(rva)
        mate = f"{OTHER[self.dll]} {self.other_base + twin[0]:x} ({twin[1]:.2f})" if twin else "no pair"
        return f"{self.im.base + rva:x} {title or symbol or 'F'} [{self.sizes.get(rva, 0)} bytes, {mate}] {self.where.get(rva, '')}".rstrip()

    def text(self, rva):
        s = self.names.string(rva)
        return json.dumps(s[:90]) if s else None

    def by_text(self, wanted):
        wanted = wanted.lower()
        for target in sorted(self.users):
            s = None if self.names.code(target) else self.names.string(target)
            if s and wanted in s.lower():
                print(f"{self.im.base + target:x} {json.dumps(s[:120])}")
                for user in sorted(self.users[target]):
                    print("    " + self.label(user))

    def by_address(self, rva):
        for user in sorted(self.users.get(rva, ())):
            print("used by " + self.label(user))
        for cls, offset, slot in self.slots.get(rva, ())[:12]:
            print(f"slot {slot} of {self.names.real(cls)} at +{offset:#x}")
        if rva not in self.refs:
            return
        print(self.label(rva))
        for at, kind, target in self.refs[rva]:
            note = f"{self.im.base + at:x}  {kind}  "
            if kind in "kqo":
                continue
            if target in self.tables:
                note += f"{self.im.base + target:x} table of {self.names.real(self.tables[target][0])} at +{self.tables[target][1]:#x}"
            elif target in self.refs:
                note += self.label(self.real(target))
            else:
                note += f"{self.im.base + target:x} {self.text(target) or ''}"
            print(note)

    def missing(self, rva, depth):
        seen, line = {rva}, [rva]
        for level in range(depth + 1):
            following = []
            for f in line:
                if level and f in self.pair:
                    continue
                print("  " * level + self.label(f))
                for _, kind, target in self.refs.get(f, ()):
                    target = self.real(target)
                    if kind in "cj" and target in self.refs and target not in seen:
                        seen.add(target)
                        following.append(target)
            line = following

    def described(self, at):
        """Entries of the typedescription_t array at an address, up to the first thing that is not one."""
        im, (name, offset, size, external, function, step) = self.im, FIELD[self.im.x64]
        out = []
        while im.section_at(at) and im.section_at(at + step):
            label = self.names.string(im.pointer(at + name) - im.base) if im.pointer(at + name) else None
            kind = int.from_bytes(im.read(at, 4), "little")
            if label is None or kind >= len(KINDS):
                break
            flags = int.from_bytes(im.read(at + size + 2, 2), "little")
            outer = self.names.string(im.pointer(at + external) - im.base) if im.pointer(at + external) else None
            out.append((KINDS[kind], label, int.from_bytes(im.read(at + offset, 4), "little"), int.from_bytes(im.read(at + size, 2), "little"),
                        "+".join(n for bit, n in FLAGS if flags & bit), outer, im.pointer(at + function)))
            at += step
        return out

    def fields(self, cls):
        """The start-up functions that mention a class name, or the record that holds it, also mention its field array."""
        seen, printed, step = set(), set(), FIELD[self.im.x64][-1]
        wanted, users = {cls, "DT_" + cls, "DT_" + cls[1:], "DT_" + cls[1:].upper()}, defaultdict(set)
        for target, found in self.users.items():
            if not self.names.code(target) and self.names.string(target) in wanted:
                users[target] |= found
        for site in self.im.relocations():
            if self.im.section_at(site).name == ".data" and self.names.string(self.im.pointer(site) - self.im.base) in wanted:
                for near in (site - 2 * self.im.ptr, site - self.im.ptr, site):  # {array, count, name} of a data map; a table's name alone.
                    users[site] |= self.users.get(near, set())
        for target in sorted(users):
            for f in sorted(users[target]):
                pending = []
                for _, kind, a in self.refs[f]:
                    if kind == "a":
                        section = self.im.section_at(a)
                        rows = [r for start in (a, a + step) for r in self.described(start)] if section and section.name == ".data" and a not in seen else []
                        seen.add(a)
                        for kind_name, label, offset, size, flags, outer, function in dict.fromkeys(rows):
                            if not flags or function and not self.names.code(function - self.im.base):
                                continue
                            print(f"  {flags:12} {kind_name:10} {label} +{offset:#x}" + (f" [{size}]" if size > 1 else "")
                                  + (f' "{outer}"' if outer else "") + (f" -> {function:x}" if function else ""))
                        text = self.names.string(a)
                        if text and re.fullmatch(r"[A-Za-z_]\w{2,}(\[\d+\])?", text) and text not in ("baseclass", "should_never_see_this", cls):
                            pending = [text]
                    elif kind == "k" and pending and 8 < a < 0x10000:
                        pending.append(a)
                    elif kind == "c":
                        if len(pending) > 1 and pending[0] not in printed:
                            printed.add(pending[0])
                            value = max(pending[1:])
                            print(f"  id           {pending[0]} = {value}" if pending[0].isupper() else f"  net          {pending[0]} +{value:#x}")
                        pending = []

    def slot_map(self, cls):
        """(1.69 or NA class, {slot here: (slot there, proved)}) of the first table of a class both sides have.

        Proved: the functions of both slots are a pair. The others sit between two proved slots at equal distance.
        """
        if self.twin is None:
            self.twin = Index(OTHER[self.dll])
        there = {self.twin.names.real(c.name): c for c in self.twin.classes.values()}.get(self.names.real(cls.name))
        if there is None or not there.tables or not cls.tables:
            return None, {}
        left, right = cls.tables[0].slots, there.tables[0].slots
        where = defaultdict(list)
        for j, f in enumerate(right):
            where[self.twin.real(f)].append(j)
        found = [(i, where[self.pair[self.real(f)][0]][0]) for i, f in enumerate(left)
                 if self.real(f) in self.pair and len(where.get(self.pair[self.real(f)][0], ())) == 1]
        best = []  # Longest run that grows on both sides: (length, previous) per anchor.
        for k, (_, j) in enumerate(found):
            best.append(max(((best[m][0] + 1, m) for m in range(k) if found[m][1] < j), default=(1, None)))
        k = max(range(len(best)), key=lambda n: best[n][0]) if best else None
        anchors = []
        while k is not None:
            anchors.append(found[k])
            k = best[k][1]
        anchors.reverse()
        out = {i: (j, True) for i, j in anchors}
        for (i, j), (k, l) in zip([(-1, -1), *anchors], [*anchors, (len(left), len(right))]):
            if k - i == l - j:
                out |= {i + d: (j + d, False) for d in range(1, k - i)}
        return there.name, out

    def by_class(self, wanted):
        built = defaultdict(set)
        for table in self.tables:
            built[table] = self.users.get(table, set())
        for c in self.classes.values():
            name = self.names.real(c.name)
            if wanted.lower() not in name.lower() and wanted.lower() not in c.name.lower():
                continue
            print(f"class {name} ({c.name}) : {' < '.join(self.names.real(b) for b in c.bases)}")
            for t in c.tables:
                print(f"  table {self.im.base + t.rva:x} at +{t.offset:#x}, {len(t.slots)} slots")
                for user in sorted(built[t.rva]):
                    print("    built by " + self.label(user))
                base = next((self.classes[b] for b in c.bases if b in self.classes and self.classes[b].tables), None)
                there, slots = self.slot_map(base) if base and not t.offset else (None, {})
                own = [(i, f) for i, f in enumerate(t.slots) if len({u[0] for u in self.slots[f]}) == 1]
                for i, f in own:
                    j, proved = slots.get(i, (None, None))
                    inherited = f" ({'=' if proved else '~'} slot {j} of {OTHER[self.dll]} {there})" if j is not None else ""
                    print(f"    slot {i}{inherited}: " + self.label(self.real(f)))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dll", choices=("na", "v169"))
    parser.add_argument("query")
    parser.add_argument("--class", dest="cls", action="store_true")
    parser.add_argument("--fields", action="store_true")
    parser.add_argument("--missing", action="store_true")
    parser.add_argument("--depth", type=int, default=2)
    args = parser.parse_args()
    index = Index(args.dll)
    try:
        address = int(args.query, 16) - index.im.base
    except ValueError:
        address = -1
    if args.fields:
        index.fields(args.query)
    elif args.cls:
        index.by_class(args.query)
    elif address < 0 or index.im.section_at(address) is None:
        index.by_text(args.query)
    elif args.missing:
        index.missing(address, args.depth)
    else:
        index.by_address(address)
