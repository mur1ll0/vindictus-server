import struct
import sys
import tempfile
import unittest
from pathlib import Path

import patch_trail_slots as p
from patch_class_table import Image, digest
from prepare_lab_client import PreparationError

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(Path(__file__).resolve().parent / '.deps'))
BIN = ROOT / '.cache/play-client/bin'
CONSTRUCTOR, NEW = 0x38826a10, 0x380528b0


def unpatched() -> bytes | None:
    """The laboratory client.dll before this patch: its own backup, or the file itself."""
    for path in [*sorted(BIN.glob('client.dll.*.pre-trailslots.bak')), BIN / 'client.dll']:
        if path.is_file():
            data = path.read_bytes()
            try:
                if not p.plan(data)[1]:
                    return data
            except PreparationError:
                pass
    return None


DATA = unpatched()


@unittest.skipIf(DATA is None, 'no laboratory client.dll')
class PatchTrailSlots(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        import capstone
        cls.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        cls.after = p.plan(DATA)[0]
        cls.image = Image(cls.after)
        name, vsize, vaddr, rsize, raw = next(s for s in cls.image.sections() if s[0].rstrip(b'\0') == b'.text')
        cls.text_va, cls.text_raw, cls.text_size = cls.image.base + vaddr, raw, min(vsize, rsize)

    def code(self, start, stop):
        o = self.image.offset(start)
        return list(self.md.disasm(bytes(self.after[o:o + stop - start]), start))

    def branches_to(self, target):
        """Every rel32 call or jmp in .text that lands on `target`."""
        out, stop = [], self.text_raw + self.text_size
        for opcode in (b'\xe8', b'\xe9'):
            i = self.after.find(opcode, self.text_raw, stop)
            while i >= 0:
                at = self.text_va + i - self.text_raw
                if (at + 5 + struct.unpack_from('<i', self.after, i + 1)[0]) & 0xffffffff == target:
                    out.append(at)
                i = self.after.find(opcode, i + 1, stop)
        return sorted(out)

    def start_of(self, at):
        """The function around `at`: functions start 16-aligned after int3 padding (one byte is enough)."""
        start = at & ~15
        while self.after[self.image.offset(start) - 1] != 0xcc:
            start -= 16
        return start

    def test_only_the_listed_sites_change(self):
        self.assertEqual(len(p.sites()), 138)
        self.assertEqual(len(self.after), len(DATA))
        rebuilt = bytearray(self.after)
        previous = 0
        for at, old, new in p.sites():
            self.assertEqual(len(old), len(new))
            self.assertGreaterEqual(at, previous)  # no two sites overlap
            previous = at + len(old)
            o = self.image.offset(at)
            rebuilt[o:o + len(old)] = old
        self.assertEqual(bytes(rebuilt), DATA)

    def test_patching_twice_changes_nothing_and_unknown_bytes_are_refused(self):
        self.assertEqual(p.plan(self.after), (self.after, True))
        for at, old, _ in (p.sites()[0], p.sites()[70], p.sites()[-1]):
            broken = bytearray(DATA)
            broken[self.image.offset(at)] ^= 0xff
            with self.assertRaises(PreparationError):
                p.plan(bytes(broken))
        half = bytearray(DATA)  # one site patched, the rest not
        at, old, new = p.sites()[0]
        o = self.image.offset(at)
        half[o:o + len(new)] = new
        with self.assertRaises(PreparationError):
            p.plan(bytes(half))

    def test_no_changed_byte_belongs_to_a_relocation(self):
        rva, size = self.image.directory(5)
        o = self.image.offset(self.image.base + rva)
        end, relocated = o + size, set()
        while o < end:
            page, length = struct.unpack_from('<II', self.after, o)
            if not length:
                break
            for (entry,) in struct.iter_unpack('<H', self.after[o + 8:o + length]):
                if entry >> 12 == 3:
                    relocated.update(range(self.image.base + page + (entry & 0xfff), self.image.base + page + (entry & 0xfff) + 4))
            o += length
        self.assertGreater(len(relocated), 100000)
        changed = {at + i for at, old, new in p.sites() for i in range(len(old)) if old[i] != new[i]}
        self.assertFalse(changed & relocated)

    def test_the_lists_fit_past_every_class_and_the_distance_fits_a_byte(self):
        self.assertGreaterEqual(p.LIST1, max(p.ALLOCATIONS))
        self.assertEqual(p.LIST2, p.LIST1 + 4 * p.SLOTS)
        self.assertGreaterEqual(p.SIZE, p.LIST2 + 4 * p.SLOTS)
        self.assertLessEqual(4 * p.SLOTS, 0x80)

    def test_no_list_function_names_the_old_lists_or_twelve_slots(self):
        # the list functions of the family, whole; the constructor keeps its fill of the old area
        for start, stop in ((0x38811cb0, 0x38811d60), (0x38826cc0, 0x38828400)):
            for i in self.code(start, stop):
                for old in (*range(0xdd4, 0xe04, 4), *range(0xe10, 0xe40, 4)):
                    self.assertNotIn(f'{old:#x}', i.op_str, f'{i.address:#x} {i.mnemonic} {i.op_str}')
                self.assertNotIn('- 0x3c]', i.op_str, f'{i.address:#x}')
        for at, _, new in p.sites():
            if len(new) == 5 and new[0] in range(0xb8, 0xc0):
                self.assertEqual(int.from_bytes(new[1:], 'little'), p.SLOTS)

    def test_the_constructor_empties_the_old_and_the_new_lists(self):
        at, _, new = p.CONSTRUCTOR
        code = self.code(at, at + 0x2b)
        fills, edi, count = [], None, None
        for i in code:
            if i.mnemonic == 'lea':
                edi = int(i.op_str.split('+ ')[1].rstrip(']'), 16)
            elif i.mnemonic == 'mov':
                count = int(i.op_str.split(', ')[1], 16)
            elif i.mnemonic.startswith('rep'):
                fills.append((edi, count))
        self.assertEqual(fills, [(0xdd4, 12), (0xe10, 12), (p.LIST1, 2 * p.SLOTS)])
        self.assertEqual((code[-1].mnemonic, int(code[-1].op_str, 16)), ('jmp', at + len(new) // 2))

    def test_the_slot_writer_refuses_an_index_outside_the_list(self):
        at, _, new = p.GUARD
        code = self.code(at, at + len(new) // 2)
        self.assertEqual(sum(i.size for i in code), len(new) // 2)
        self.assertEqual([(i.mnemonic, i.op_str) for i in code[-2:]],
                         [('cmp', f'esi, {p.SLOTS:#x}'), ('jae', '0x38828081')])
        self.assertEqual([i.op_str for i in code if i.mnemonic == 'jge'], ['0x38828082'])
        self.assertEqual([i.mnemonic for i in self.code(0x38828081, 0x38828087)], ['pop', 'pop', 'pop', 'ret'])

    def test_every_way_to_the_constructor_allocates_the_new_size(self):
        """Follow each caller of the base constructor back to its `operator new`; a derived constructor is
        followed to its own callers. An allocation left at the old size would corrupt memory."""
        news, seen, queue = set(self.branches_to(NEW)), {CONSTRUCTOR}, [CONSTRUCTOR]
        allocated, dead = set(), []
        while queue:
            constructor = queue.pop()
            callers = self.branches_to(constructor)
            if not callers:
                dead.append(constructor)
            for caller in callers:
                start = self.start_of(caller)
                before = [i.address for i in self.code(start, caller) if i.address in news]
                if before:  # a factory: push size; call operator new; ...; call constructor
                    push = before[-1] - 5
                    o = self.image.offset(push)
                    self.assertEqual(self.after[o:o + 5], b'\x68' + struct.pack('<I', p.SIZE), f'{caller:#x} -> {push:#x}')
                    allocated.add(push)
                elif start not in seen:
                    seen.add(start)
                    queue.append(start)
        self.assertEqual(len(self.branches_to(CONSTRUCTOR)), 50)
        self.assertEqual(allocated, {at for places in p.ALLOCATIONS.values() for at in places})
        for constructor in dead:  # a constructor nothing calls: not stored as a pointer either
            self.assertNotIn(struct.pack('<I', constructor), self.after)

    def test_the_copy_is_patched_with_a_backup(self):
        with tempfile.TemporaryDirectory() as tmp:
            client = Path(tmp) / 'copy'
            (client / 'bin').mkdir(parents=True)
            dll = client / 'bin/client.dll'
            dll.write_bytes(DATA)
            self.assertEqual(p.patch(client)['mode'], 'dry-run')
            self.assertEqual(dll.read_bytes(), DATA)
            result = p.patch(client, True)
            self.assertEqual(dll.read_bytes(), self.after)
            self.assertEqual(Path(result['backup']).read_bytes(), DATA)
            self.assertEqual(digest(self.after), result['after_sha256'])
            self.assertTrue(p.patch(client, True)['already_patched'])


if __name__ == '__main__':
    unittest.main()
