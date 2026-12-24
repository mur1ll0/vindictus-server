"""Names every function that carries evidence of what it is: `names.py na|v169 [--server]` writes names.tsv.

Evidence, strongest first: Ghidra's library signatures, a "Class::Method" text only that function mentions, a command
or message registered with the function as its handler, the slot of a virtual table (RTTI), the tables a constructor
stores, and, for the NA, the paired 1.69 function (pairs.tsv, match.py). The original RTTI names of the NA are
scrambled, so there the pairs also name the classes (class_pairs.tsv) and, in server.dll, the name a class returns from
one of its first virtual methods (type information of networked and scripted classes).
Columns: rva, symbol, title for the comment, file group. The address closes every symbol: names never collide.
"""
import argparse
import re
from collections import defaultdict

import rtti
import xref
from pe import Image
from toolchain import DLLS, MODULE, WORK

METHOD = re.compile(r"^\s*\[?((?:\w+::)*[A-Za-z_]\w+::~?[A-Za-z_]\w+)\b(?!::)")
IDENTIFIER = re.compile(r"^[+-]?[A-Za-z_][\w.]{2,60}$")
GENERIC = re.compile(r"^(FUN_|thunk_FUN_|Unwind@|Catch|entry$|caseD_|switch|LAB_|SUB_)")
SPOKEN = re.compile(r"^(C[A-Z]\w*[a-z]\w*|[A-Z][a-z]+[A-Z]\w*)$")  # CNPC_Habitant, SnatchControllerHabitant
LIBRARY = re.compile(r"^(std|stdext|__|Concurrency|google|CryptoPP|boost|stlp_std|_STL|ATL|DName|UnDecorator|icu)")


def clean(text, limit=70):
    text = re.sub(r"\W+", "_", text.replace("~", "dtor_").replace("`", "")).strip("_")
    return (text[:limit].rstrip("_") or "x") if not text[:1].isdigit() else "_" + text[:limit]


def group_of(cls):
    """Relative path, without extension, of the file of a class."""
    folder = "lib" if LIBRARY.match(cls) else "tmpl" if "<" in cls else "class"
    return f"{folder}/{clean(cls, 90)}"


def lineage(classes):
    """{function rva: (class, table offset, slot)}: the least derived class that has it in that slot, None if unrelated ones share it."""
    seen = defaultdict(list)
    for c in classes.values():
        for t in c.tables:
            for i, rva in enumerate(t.slots):
                seen[rva].append((c.name, t.offset, i))
    owner = {}
    for rva, uses in seen.items():
        users = {u[0] for u in uses}
        first = min(uses, key=lambda u: (len(classes[u[0]].bases), u[1], u[2]))
        related = all(first[0] == u or first[0] in classes[u].bases for u in users)
        if related:
            owner[rva] = first
            continue
        # Siblings that inherit it from a base whose own table was not emitted (abstract): name the common base.
        common = set.intersection(*(set(classes[u].bases) | {u} for u in users))
        slots = {u[2] for u in uses}
        if common and len(slots) == 1:
            base = max(common, key=lambda b: (len(classes[b].bases) if b in classes else 0, b))
            owner[rva] = (base, first[1], first[2])
        else:
            owner[rva] = None
    return owner


class Namer:
    def __init__(self, dll):
        self.dll, self.im = dll, Image.load(DLLS[dll])
        self.refs = xref.load(dll)
        self.classes = rtti.classes(self.im)
        self.functions = {f[0]: f for f in xref.functions(dll)}
        self.text = self.im.section(".text")
        self.names = {}  # rva: (symbol without address, title, class or None)
        self.renamed = {}
        path = WORK / dll / "class_pairs.tsv"
        if path.exists():
            self.renamed = dict(line.split("\t")[:2] for line in path.read_text("utf-8").splitlines())
        if dll == "na" and MODULE != "client":  # The published source of client.dll was generated without this rule.
            self.renamed |= self.spoken()

    def spoken(self, first_slots=20):
        """{scrambled class: name} from a virtual method of its own that only returns a class name."""
        out, taken = {}, set(self.renamed.values())
        for c in self.classes.values():
            if c.name in self.renamed or not c.tables:
                continue
            inherited = {rva for b in c.bases if b in self.classes for t in self.classes[b].tables for rva in t.slots}
            for rva in c.tables[0].slots[:first_slots]:
                refs = self.refs.get(rva, ())
                text = self.string(refs[0][2]) if len(refs) == 1 and refs[0][1] == "a" and rva not in inherited else None
                if text and SPOKEN.match(text) and text not in taken:
                    out[c.name] = text
                    taken.add(text)
                    break
        return out

    def code(self, rva):
        return self.text.rva <= rva < self.text.end

    def string(self, rva):
        s = self.im.section_at(rva)
        if s is None or s.name not in (".rdata", ".data"):
            return None
        raw = self.im.cstring(rva, 400)
        if not raw or len(raw) < 3 or any(c < 9 or c > 126 for c in raw):
            return None
        return raw.decode("ascii")

    def give(self, rva, symbol, title, cls):
        if rva in self.refs and rva not in self.names:
            self.names[rva] = (symbol, title, cls)
            return True
        return False

    def real(self, cls):
        return self.renamed.get(cls, cls)

    def library(self):
        for rva, name, namespace, thunk, *_ in self.functions.values():
            if thunk.startswith("ext:"):
                self.give(rva, "imp_" + clean(thunk[4:].split("::")[-1]), "import " + thunk[4:], None)
            elif not GENERIC.match(name) and "`vftable'" not in name:
                full = name if namespace == "Global" else f"{namespace}::{name}"
                self.give(rva, clean(full), full, namespace if namespace != "Global" else None)

    def texts(self):
        """A "Class::Method" string (log or __FUNCTION__) that a single function mentions."""
        users, spoken = defaultdict(set), defaultdict(list)
        for rva, refs in self.refs.items():
            for _, kind, target in refs:
                if kind == "a":
                    s = self.string(target)
                    m = METHOD.match(s) if s and "::" in s else None
                    if m:
                        users[m[1]].add(rva)
                        if m[1] not in spoken[rva]:
                            spoken[rva].append(m[1])
        for rva, said in spoken.items():
            if len(said) == 1 and len(users[said[0]]) == 1:
                self.give(rva, clean(said[0]), f"{said[0]} (text)", said[0].rsplit("::", 1)[0])

    def handlers(self):
        """name + callback handed over together: console commands, user messages, UI commands."""
        found = defaultdict(set)
        for refs in self.refs.values():
            last = None  # The code address waiting for its neighbour.
            for at, kind, target in refs:
                if kind == "a" and self.code(target) and target in self.refs:
                    last = (at, "code", target)
                elif kind == "a":
                    s = self.string(target)
                    if s and IDENTIFIER.match(s) and last and at - last[0] <= 24:
                        found[last[2]].add(s)
                    last = None
                elif kind in "cj":
                    last = None
        for rva, texts in found.items():
            if len(texts) == 1:
                text = next(iter(texts))
                self.give(rva, "on_" + clean(text), f'handler registered as "{text}"', None)

    def virtuals(self):
        for rva, owner in lineage(self.classes).items():
            if owner is None:
                self.give(rva, "folded", "body shared by unrelated classes", None)
                continue
            cls, offset, slot = owner
            real = self.real(cls)
            at = f"_at{offset:x}" if offset else ""
            self.give(rva, f"{clean(real)}{at}_v{slot}", f"{real} virtual {slot}" + (f" of the table at +{offset:#x}" if offset else ""), real)

    def constructors(self):
        """A function that stores tables belongs to the most derived class among them."""
        table_class = {t.rva: (c, t.offset) for c in self.classes.values() for t in c.tables}
        for rva, refs in self.refs.items():
            stored = [table_class[t][0] for _, k, t in refs if k == "a" and t in table_class]
            if not stored:
                continue
            best = max(stored, key=lambda c: len(c.bases))
            if all(c.name == best.name or c.name in best.bases for c in stored):
                real = self.real(best.name)
                self.give(rva, clean(real) + "_ctor", f"{real} constructor or destructor", real)

    def pairs(self):
        path = WORK / self.dll / "pairs.tsv"
        if self.dll != "na" or not path.exists():
            return
        old = {}
        for line in (WORK / "v169" / "names.tsv").read_text("utf-8").splitlines():
            rva, symbol, title, group = line.split("\t")
            old[int(rva, 16)] = (symbol, title, group)
        base = Image.load(DLLS["v169"]).base
        for line in path.read_text("utf-8").splitlines():
            na, v169, score, _ = line.split("\t")
            na, v169 = int(na, 16), int(v169, 16)
            if v169 in old:
                symbol, title, group = old[v169]
                self.names.pop(na, None)
                self.give(na, symbol.rsplit("_", 1)[0], f"{title}; 1.69 {base + v169:08x} ({score})", "=" + group if group else None)

    def run(self):
        self.library()
        self.texts()
        self.handlers()
        self.virtuals()
        self.constructors()
        self.pairs()
        base = self.im.base
        lines, groups = [], {}
        for rva in sorted(self.names):
            symbol, title, cls = self.names[rva]
            group = "" if not cls else cls[1:] if cls.startswith("=") else group_of(cls)
            group = groups.setdefault(group.lower(), group)  # Windows folds case in file names.
            lines.append(f"{rva:x}\t{symbol}_{base + rva:08x}\t{title}\t{group}")
        (WORK / self.dll / "names.tsv").write_text("\n".join(lines) + "\n", "utf-8", newline="\n")
        return len(lines), len(groups)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dll", choices=DLLS)
    dll = parser.parse_args().dll
    namer = Namer(dll)
    named, files = namer.run()
    print(f"{dll}: {named} of {len(namer.refs)} functions named, {len(namer.classes)} classes, {files} files")
