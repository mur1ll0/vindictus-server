"""Pairs the functions of the NA DLL with those of the 1.69 (`match.py [--server]`): writes na/pairs.tsv and na/class_pairs.tsv.

Two builds of the same code base, ten years and one architecture apart, still share texts, constants, imports, call
order and virtual tables. A round scores every candidate by the rare features both sides have (weight = rarity),
keeps the mutual best ones with a clear margin, and feeds them back: a paired callee, caller, table or variable is a
feature of the next round. pairs.tsv: na rva, 1.69 rva, score, evidence. A low score is a lead, not a proof.
"""
import struct
import time
from collections import Counter, defaultdict
from difflib import SequenceMatcher

import rtti
import xref
from pe import Image
from toolchain import DLLS, WORK

MAX_USERS = 24
ROUNDS = 16


def imports(im):
    """{address table slot rva: name}."""
    out, at = {}, im.dirs[1][0]
    while True:
        names, _, _, dll, slots = struct.unpack("<IIIII", im.read(at, 20))
        if not slots:
            return out
        i = 0
        while True:
            value = im.pointer((names or slots) + i * im.ptr)
            if not value:
                break
            ordinal = value >> (8 * im.ptr - 1)
            label = f"#{value & 0xFFFF}" if ordinal else im.cstring((value & 0x7FFFFFFF) + 2).decode("latin-1")
            if ordinal:
                label = im.cstring(dll).decode("latin-1").lower() + label
            out[slots + i * im.ptr] = label
            i += 1
        at += 20


def constant(value):
    """x86 embeds in the instruction the float that x64 loads from memory: both become the same feature."""
    if 0x3A000000 <= value & 0x7FFFFFFF <= 0x4B000000:
        return "f", round(struct.unpack("<f", struct.pack("<I", value))[0], 6)
    return "k", value


class Side:
    def __init__(self, dll):
        self.dll, self.im = dll, Image.load(DLLS[dll])
        self.text, self.rdata = self.im.section(".text"), self.im.section(".rdata")
        thunks = {f[0]: f[3] for f in xref.functions(dll)}
        refs = xref.load(dll)
        self.thunk = {rva: int(t, 16) for rva, t in thunks.items() if t and not t.startswith("ext:")}
        self.refs = {rva: r for rva, r in refs.items() if rva not in thunks or not thunks[rva]}
        self.imports = imports(self.im)
        self.classes = rtti.classes(self.im)
        self.tables = {t.rva: t for c in self.classes.values() for t in c.tables}
        self.table_class = {t.rva: c.name for c in self.classes.values() for t in c.tables}
        starts = sorted(refs)
        self.size = dict(zip(starts, (b - a for a, b in zip(starts, [*starts[1:], self.text.end]))))
        self.fixed, self.moving, self.sequence, self.callers = {}, {}, {}, defaultdict(set)
        self.compared = {}  # Every number a function compares with: thresholds, limits, states.
        cache = {}
        for rva, found in self.refs.items():
            fixed, moving, order, compared = Counter(), set(), [], Counter()
            for _, kind, target in found:
                if kind in "kq":
                    if 0x100 <= target < 0xFFFFFF00:
                        fixed[constant(target)] += 1
                    if kind == "q":
                        compared[target if target < 0x80000000 else target - 2**32] += 1
                    continue
                if kind == "o":
                    continue
                target = self.thunk.get(target, target)
                if target not in cache:
                    cache[target] = self.describe(target)
                known = cache[target]
                if known is None:
                    if self.im.section_at(target) is None if target >= 0 else True:
                        continue
                    moving.add(target)
                    order.append(target)
                    if target in self.refs:
                        self.callers[target].add(rva)
                else:
                    fixed[known] += 1
                    order.append(known)
            self.fixed[rva], self.moving[rva], self.sequence[rva] = set(fixed), moving, order
            self.compared[rva] = compared

    def describe(self, rva):
        """What an address means in any build, or None when only pairing can tell."""
        if rva in self.imports:
            return "i", self.imports[rva]
        s = self.im.section_at(rva) if rva > 0 else None
        if s is None or s.name not in (".rdata", ".data") or rva in self.tables:
            return None
        raw = self.im.cstring(rva, 600)
        if raw and len(raw) >= 3 and all(9 <= c < 127 for c in raw):
            return "s", raw.decode("ascii")
        if s.name == ".rdata":
            wide = self.im.read(rva, 400)
            chars = [c for (c,) in struct.iter_unpack("<H", wide[: len(wide) & ~1])]
            if 0 in chars and chars.index(0) >= 3 and all(9 <= c < 127 for c in chars[: chars.index(0)]):
                return "s", "".join(map(chr, chars[: chars.index(0)]))
            four, = struct.unpack("<f", self.im.read(rva, 4))
            if 1e-5 < abs(four) < 1e8:
                return "f", round(four, 6)
            eight, = struct.unpack("<d", self.im.read(rva, 8))
            if 1e-5 < abs(eight) < 1e8:
                return "f", round(eight, 6)
        return None


class Matcher:
    def __init__(self, new, old):
        self.new, self.old = new, old
        self.pair, self.back, self.score = {}, {}, {}  # na -> 1.69; 1.69 -> itself: both sides name a pair by its 1.69 address
        self.table_pairs, self.class_pairs = {}, {}

    def features(self, side, paired):
        out = {}
        for rva in side.refs:
            f = set(side.fixed[rva])
            f |= {("m", paired[t]) for t in side.moving[rva] if t in paired}
            f |= {("c", paired[c]) for c in side.callers.get(rva, ()) if c in paired}
            out[rva] = f
        return out

    def candidates(self, votes):
        """{(na, 1.69): weight} from shared rare features plus the votes of aligned contexts."""
        a = self.features(self.new, self.pair)
        b = self.features(self.old, self.back)
        users_a, users_b = defaultdict(list), defaultdict(list)
        for users, side in ((users_a, a), (users_b, b)):
            for rva, found in side.items():
                for f in found:
                    users[f].append(rva)
        total = defaultdict(float, votes)
        weight_a, weight_b = defaultdict(float), defaultdict(float)
        for f in users_a.keys() | users_b.keys():
            na, nb = len(users_a.get(f, ())), len(users_b.get(f, ()))
            weight = 1.0 / max(na, nb, 1)
            if max(na, nb) > MAX_USERS:
                continue
            for x in users_a.get(f, ()):
                weight_a[x] += weight
            for y in users_b.get(f, ()):
                weight_b[y] += weight
            for x in users_a.get(f, ()):
                for y in users_b.get(f, ()):
                    total[x, y] += weight
        return total, weight_a, weight_b

    def align(self):
        """Votes for what sits at the same place of two paired functions, and of two paired virtual tables."""
        votes, tables = defaultdict(float), defaultdict(float)
        for n, o in self.pair.items():
            left, right = self.new.sequence.get(n, ()), self.old.sequence.get(o, ())
            if not left or not right or max(len(left), len(right)) > 1500:
                continue
            la = [t if isinstance(t, tuple) else self.pair.get(t, "?" + self.kind(self.new, t)) for t in left]
            lb = [t if isinstance(t, tuple) or t in self.back else "?" + self.kind(self.old, t) for t in right]
            blocks = SequenceMatcher(None, la, lb, autojunk=False).get_matching_blocks()
            for i, j, size in blocks:
                anchored = any(not str(la[i + k]).startswith("?") for k in range(size)) or size == len(la) == len(lb)
                for k in range(size):
                    x, y = left[i + k], right[j + k]
                    if isinstance(x, tuple) or x in self.pair or y in self.back:
                        continue
                    if x in self.new.tables and y in self.old.tables:
                        tables[x, y] += 1.0 if anchored else 0.3
                    else:
                        votes[x, y] += 0.5 if anchored else 0.15
        return votes, tables

    @staticmethod
    def kind(side, rva):
        return "f" if rva in side.refs else "t" if rva in side.tables else "d"

    def pair_tables(self, seen):
        """Tables that share paired functions or constructors; then their free slots, between fixed points."""
        for t in self.new.tables.values():
            for s, rva in enumerate(t.slots):
                if rva in self.pair:
                    for u in self.slot_users.get(self.pair[rva], ()):
                        seen[t.rva, u] += 1.0 / len(self.slot_users[self.pair[rva]])
        for pair, weight in self.family().items():
            seen[pair] += weight
        self.table_pairs = {n: o for n, o in self.mutual(seen, 0.4, 0.75)}
        votes = defaultdict(float)
        for n, o in self.table_pairs.items():
            left, right = self.new.tables[n].slots, self.old.tables[o].slots
            anchors, last = [(-1, -1)], -1
            where = {rva: i for i, rva in enumerate(right)}
            for i, rva in enumerate(left):
                j = where.get(self.pair.get(rva))
                if j is not None and j > last:
                    anchors.append((i, j))
                    last = j
            anchors.append((len(left), len(right)))
            for (i, j), (k, l) in zip(anchors, anchors[1:]):
                if k - i == l - j:
                    for d in range(1, k - i):
                        x, y = left[i + d], right[j + d]
                        if x not in self.pair and y not in self.back:
                            votes[x, y] += 0.5 if k - i <= 9 else 0.25
        return votes

    def family(self):
        """Votes for tables of classes that must correspond: same readable name, or the same place among the bases."""
        votes = Counter()
        for n, o in self.table_pairs.items():
            votes[self.new.table_class[n], self.old.table_class[o]] += 1
        known, used = {}, set()
        for (x, y), _ in votes.most_common():
            if x not in known and y not in used:
                known[x] = y
                used.add(y)
        for name in self.new.classes.keys() & self.old.classes.keys():
            known.setdefault(name, name)
        implied = Counter()
        for x, y in known.items():
            left = [x, *self.new.classes[x].bases] if x in self.new.classes else []
            right = [y, *self.old.classes[y].bases] if y in self.old.classes else []
            fixed = [(i, right.index(known[c])) for i, c in enumerate(left) if known.get(c) in right]
            fixed = [f for k, f in enumerate(fixed) if all(f[1] > g[1] for g in fixed[:k])]
            for (i, j), (k, l) in zip(fixed, [*fixed[1:], (len(left), len(right))]):
                if k - i == l - j:
                    for d in range(1, k - i):
                        implied[left[i + d], right[j + d]] += 1
        self.class_pairs = dict(known)
        for (x, y), n in implied.items():
            if x not in known and y not in used and all(m <= n / 2 for (a, b), m in implied.items() if (a == x) != (b == y)):
                self.class_pairs[x] = y
        out = {}
        for x, y in self.class_pairs.items():
            left = self.new.classes[x].tables if x in self.new.classes else []
            right = self.old.classes[y].tables if y in self.old.classes else []
            if len(left) == len(right):
                for a, b in zip(left, right):
                    out[a.rva, b.rva] = 0.6
            elif left and right and left[0].offset == right[0].offset == 0:
                out[left[0].rva, right[0].rva] = 0.6
        return out

    @staticmethod
    def mutual(total, least, margin):
        """Pairs that are the best of both sides, with the runner-up below margin * best."""
        first, second = {}, {}
        for (x, y), w in total.items():
            for key in (("n", x), ("o", y)):
                if w > first.get(key, (0, None))[0]:
                    second[key] = first.get(key, (0, None))[0]
                    first[key] = (w, (x, y))
                elif w > second.get(key, 0):
                    second[key] = w
        out = {}
        for (side, x), (w, p) in first.items():
            if side == "n" and w >= least and first["o", p[1]][1] == p:
                if max(second.get(("n", x), 0), second.get(("o", p[1]), 0)) <= margin * w:
                    out[p] = w
        return out

    def plausible(self, x, y, weight, own_x, own_y):
        """Weak evidence needs bodies of similar size and most of the rare features in common."""
        if x not in self.new.refs or y not in self.old.refs:
            return (x in self.new.refs) == (y in self.old.refs)
        ratio = self.new.size[x] / max(1, self.old.size[y])
        if weight < 1.5 and not 0.2 < ratio < 6:
            return False
        return weight >= 0.3 * max(own_x, own_y) or weight >= 4

    def run(self):
        self.slot_users = defaultdict(set)
        for t in self.old.tables.values():
            for rva in t.slots:
                self.slot_users[rva].add(t.rva)
        votes = {}
        for n in range(ROUNDS):
            began = time.time()
            total, own_x, own_y = self.candidates(votes)
            total = {p: w for p, w in total.items() if p[0] not in self.pair and p[1] not in self.back}
            least = 0.9 if n < 2 else 0.6 if n < 5 else 0.45
            fresh = {p: w for p, w in self.mutual(total, least, 0.7).items() if self.plausible(*p, w, own_x[p[0]], own_y[p[1]])}
            for (x, y), w in fresh.items():
                self.pair[x], self.back[y], self.score[x] = y, y, w
            votes, seen = self.align()
            for p, w in self.pair_tables(seen).items():
                votes[p] = votes.get(p, 0) + w
            print(f"round {n + 1}: +{len(fresh)} pairs, {sum(x in self.new.refs for x in self.pair)} functions, "
                  f"{len(self.table_pairs)} tables ({time.time() - began:.0f}s)", flush=True)
            if len(fresh) < 50:
                break


def main():
    began = time.time()
    new, old = Side("na"), Side("v169")
    print(f"loaded {len(new.refs)} and {len(old.refs)} functions ({time.time() - began:.0f}s)", flush=True)
    m = Matcher(new, old)
    m.run()
    out = WORK / "na"
    lines = [f"{x:x}\t{y:x}\t{m.score[x]:.2f}\t{'function' if x in new.refs else 'data'}" for x, y in sorted(m.pair.items())]
    (out / "pairs.tsv").write_text("\n".join(lines) + "\n", "utf-8", newline="\n")
    m.family()
    classes = {a: b for a, b in m.class_pairs.items() if a != b}
    (out / "class_pairs.tsv").write_text("".join(f"{a}\t{b}\n" for a, b in sorted(classes.items())), "utf-8", newline="\n")
    print(f"{len(m.pair)} pairs, {len(classes)} classes ({time.time() - began:.0f}s)")


if __name__ == "__main__":
    main()
