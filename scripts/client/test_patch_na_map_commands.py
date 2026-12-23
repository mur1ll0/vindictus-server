import re
import struct
import sys
import unittest
from pathlib import Path

import patch_na_map_commands as p
from patch_class_table import Image
from prepare_lab_client import PreparationError

sys.path.insert(0, str(Path(__file__).resolve().parent / '.deps'))
BIN = Path(__file__).resolve().parents[2] / '.cache/play-client/bin'
REGISTERS = ('eax', 'ecx', 'edx', 'ebx', 'esp', 'ebp', 'esi', 'edi')


def lab(dll: str) -> bytes | None:
    """The laboratory DLL without this patch: its backup, or the file itself."""
    for path in [*sorted(BIN.glob(f'{dll}.*.pre-mapcommands.bak')), BIN / dll]:
        if path.is_file() and not p.plan_done(data := path.read_bytes(), dll):
            return data
    return None


DATA = {dll: lab(dll) for dll in p.DLLS}


class Machine:
    """Runs the section's code over the patched image: the instructions it uses, nothing else. `calls` maps an
    address to a function (machine) -> bytes of arguments the callee pops; a jump to an address in `stops` ends."""
    STACK = 0x10000

    def __init__(self, data: bytes, calls: dict, stops=()):
        import capstone
        self.md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
        self.image, self.calls, self.stops = Image(data), calls, set(stops)
        self.memory: dict[int, int] = {}
        self.r = dict.fromkeys(REGISTERS, 0) | {'esp': self.STACK}
        self.flag = (0, 0)

    def byte(self, at):
        return self.memory[at] if at in self.memory else self.image.data[self.image.offset(at)]

    def load(self, at, size=4):
        return int.from_bytes(bytes(self.byte(at + i) for i in range(size)), 'little')

    def store(self, at, value, size=4):
        for i, b in enumerate((value & (1 << 8 * size) - 1).to_bytes(size, 'little')):
            self.memory[at + i] = b

    def text(self, at):
        out = b''
        while b := self.byte(at + len(out)):
            out += bytes([b])
        return out.decode()

    def push(self, value):
        self.r['esp'] -= 4
        self.store(self.r['esp'], value)

    def pop(self):
        self.r['esp'] += 4
        return self.load(self.r['esp'] - 4)

    def address(self, op):
        total = 0
        for part in re.search(r'\[(.+)\]', op)[1].replace('- ', '+ -').split(' + '):
            reg, _, scale = part.partition('*')
            total += self.r[reg] * int(scale or 1) if reg in self.r else int(part, 16)
        return total & 0xffffffff

    def get(self, op):
        if '[' in op:
            return self.load(self.address(op), {'b': 1, 'w': 2}.get(op[0], 4))
        if op == '-1':
            return 0xffffffff
        return self.r[op] if op in self.r else self.r['eax'] & 0xff if op == 'al' else int(op, 16) & 0xffffffff

    def put(self, op, value):
        if '[' in op:
            self.store(self.address(op), value, 1 if op[0] == 'b' else 4)
        else:
            self.r[op] = value & 0xffffffff

    def run(self, at):
        """Execute until the outermost `ret` (returns None) or a jump to a stop (returns it)."""
        depth = self.r['esp']
        for _ in range(400):
            if at in self.stops:
                return at
            o = self.image.offset(at)
            x = next(self.md.disasm(bytes(self.image.data[o:o + 16]), at))
            m, ops, at = x.mnemonic, x.op_str.split(', '), at + x.size
            if m == 'call':
                target = self.get(ops[0])
                self.r['esp'] += self.calls[target](self) or 0
            elif m == 'jmp':
                at = self.get(ops[0])
                if at in self.calls:  # tail call: the callee returns to our caller
                    self.r['esp'] += self.calls[at](self) or 0
                    return None
            elif m in ('je', 'jne'):
                at = self.get(ops[0]) if (self.flag[0] == self.flag[1]) == (m == 'je') else at
            elif m == 'ret':
                assert self.r['esp'] == depth, 'unbalanced stack'
                return None
            elif m == 'push':
                self.push(self.get(ops[0]))
            elif m == 'pop':
                self.put(ops[0], self.pop())
            elif m == 'mov':
                self.put(ops[0], self.get(ops[1]))
            elif m == 'lea':
                self.put(ops[0], self.address(ops[1]))
            elif m == 'and':
                self.put(ops[0], self.get(ops[0]) & self.get(ops[1]))
            elif m == 'xor':
                self.put(ops[0], self.get(ops[0]) ^ self.get(ops[1]))
            elif m == 'cmp':
                self.flag = (self.get(ops[0]), self.get(ops[1]))
            elif m == 'test':
                self.flag = (self.get(ops[0]) & self.get(ops[1]), 0)
            elif m != 'nop':
                raise AssertionError(f'{m} {x.op_str}')
        raise AssertionError('no end')


PLAYER, OTHER, CONDITION, ENGINE, VTABLE, TEXT = 0x100000, 0x200000, 0x300000, 0x400000, 0x500000, 0x600000


@unittest.skipIf(None in DATA.values(), 'no laboratory DLLs')
class PatchNaMapCommands(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.after = {dll: p.plan(data, dll) for dll, data in DATA.items()}

    def machine(self, dll, argument='1', memory=None, argc=2, player=PLAYER, valid=1):
        """The game around the section: engine, the player who asks and two player objects of different handles."""
        s, sent = p.DLLS[dll], []

        def result(value, pops=0):
            def call(machine):
                machine.r['eax'] = value
                machine.r['ecx'] = machine.r['edx'] = 0xdeadbeef  # what a call may destroy
                return pops
            return call

        def server_command(machine):
            sent.append(machine.text(machine.load(machine.r['esp'])))
            self.assertEqual(machine.load(machine.r['esp'] + 4), 1)
            return 8
        calls = {VTABLE + 1: result(argc), VTABLE + 2: result(TEXT, 4), VTABLE + 3: server_command, VTABLE + 4: result(valid),
                 s['player']: result(player)}
        m = Machine(self.after[dll][0], calls)
        m.memory.update(memory or {})
        for at, value in ((s['engine'], ENGINE), (ENGINE, VTABLE), (VTABLE + s['argc'], VTABLE + 1), (VTABLE + s['argv'], VTABLE + 2),
                          (PLAYER + s['handle'], 0x00a5c001), (OTHER + s['handle'], 0x00a60001), (CONDITION + s['owner'], PLAYER)):
            m.store(at, value)
        if s['server_command'] is not None:
            m.store(VTABLE + s['server_command'], VTABLE + 3)
        if s['player_test'] is not None:
            m.store(PLAYER, VTABLE)
            m.store(VTABLE + s['player_test'], VTABLE + 4)
        for i, b in enumerate(argument.encode() + b'\0'):
            m.memory[TEXT + i] = b
        return m, sent

    def ask(self, dll, argument, memory=None, **k):
        """The command, as the map runs it. Returns (what is left in memory, lines sent to the server)."""
        m, sent = self.machine(dll, argument, memory, **k)
        m.r.update(ebx=0x11, esi=0x22, edi=0x33, ebp=0x44)
        m.run(int(self.after[dll][1]['callback'], 16))
        self.assertEqual([m.r[x] for x in ('ebx', 'esi', 'edi', 'ebp')], [0x11, 0x22, 0x33, 0x44])
        table = int(self.after[dll][1]['table'], 16)
        return {a: b for a, b in m.memory.items() if table <= a < table + 4 * p.PLAYERS}, sent

    def allowed(self, dll, memory, owner=PLAYER):
        """Whether the condition turns on when the ground is not jumpable."""
        s = p.DLLS[dll]
        cleared = []
        m, _ = self.machine(dll, memory=memory)

        def clear(machine):
            cleared.append((machine.r['ecx'], machine.load(machine.r['esp'])))
            return 4
        m.calls[s['clear_condition']] = clear
        m.stops = {s['allow'], s['refuse'] + 9}
        m.store(CONDITION + s['owner'], owner)
        m.r.update(esi=CONDITION, edi=0x777)
        end = m.run(s['refuse'])
        self.assertEqual((m.r['esi'], m.r['edi'], m.r['esp']), (CONDITION, 0x777, m.STACK))
        self.assertEqual(cleared, [] if end == s['allow'] else [(0x777, 0x6f)])
        return end == s['allow']

    def test_flag_allows_the_leap_until_the_trigger_is_left(self):
        for dll in p.DLLS:
            with self.subTest(dll):
                self.assertFalse(self.allowed(dll, {}))
                on, sent = self.ask(dll, '1')
                self.assertTrue(self.allowed(dll, on))
                off, sent_off = self.ask(dll, '0', on)
                self.assertFalse(self.allowed(dll, off))
                self.assertEqual((sent, sent_off), ((['cc_jumpable_set 1\n'], ['cc_jumpable_set 0\n']) if dll == 'client.dll' else ([], [])))

    def test_only_the_player_who_asked(self):
        """The other object has the same entity index and another serial: a player who came back, or the next map's."""
        for dll in p.DLLS:
            with self.subTest(dll):
                self.assertFalse(self.allowed(dll, self.ask(dll, '1')[0], OTHER))

    def test_without_argument_or_player_nothing_changes(self):
        for dll in p.DLLS:
            for case in ({'argc': 1}, {'argc': 3}, {'player': 0}, *([{'valid': 0}] if p.DLLS[dll]['player_test'] else [])):
                with self.subTest(dll, **case):
                    self.assertEqual(self.ask(dll, '1', **case), ({}, []))

    def test_take_off_turns_it_off(self):
        for dll, s in p.DLLS.items():
            with self.subTest(dll):
                m, _ = self.machine(dll, memory=self.ask(dll, '1')[0])
                seen = []
                m.calls[s['set_ground']] = lambda machine: seen.append((machine.r['ecx'], machine.load(machine.r['esp'])))
                m.r['ecx'] = PLAYER
                m.push(0)
                o = m.image.offset(s['takeoff_call'])
                stub = s['takeoff_call'] + 5 + struct.unpack_from('<i', m.image.data, o + 1)[0]
                self.assertEqual((m.image.data[o], stub), (0xe8, int(self.after[dll][1]['takeoff'], 16)))
                m.run(stub)
                self.assertEqual(seen, [(PLAYER, 0)])
                self.assertFalse(self.allowed(dll, m.memory))

    def test_command_is_registered(self):
        for dll, s in p.DLLS.items():
            with self.subTest(dll):
                made, after = [], []
                m, _ = self.machine(dll)

                def constructor(machine):
                    a = [machine.load(machine.r['esp'] + 4 * i) for i in range(5)]
                    made.append((machine.text(a[0]), a[1], machine.text(a[2]), a[3], a[4]))
                    return 20
                m.calls |= {s['constructor']: constructor, s['atexit']: lambda machine: after.append(machine.load(machine.r['esp']))}
                m.push(0x1234)
                m.run(int(self.after[dll][1]['register'], 16))
                report = self.after[dll][1]
                self.assertEqual(made, [(name, int(code, 16), '', 0, 0) for name, code in
                                        zip(report['commands'], [report['callback'], *report.get('reopen_callbacks', [])], strict=True)])
                self.assertEqual(made[0][0], s['command'])
                self.assertEqual(after, [0x1234])

    def test_the_rooms_not_drawn_stay_shut(self):
        data, report, _ = self.after['server.dll']
        site, disable, reset = p.DLLS['server.dll']['reopen'], *(int(x, 16) for x in report['reopen_callbacks'])
        self.assertEqual(report['commands'][1:], ['combat_status_update_trigger_disable', 'combat_status_update_trigger_reset'])
        m, _ = self.machine('server.dll')
        m.stops = {site + 6}

        def reopens():
            m.r.update(eax=0xffffffff, ecx=0x700000, ebx=0x11, esp=m.STACK)
            m.push(0xabc)     # the player, popped by the callee
            m.push(0x1234)    # return address
            end = m.run(site)
            if end is None:
                self.assertEqual((m.r['ebx'], m.load(m.r['esp'])), (0x11, 0x1234))
                return False
            self.assertEqual((end, m.r['ebx'], m.load(m.r['esp']), m.flag), (site + 6, 0x700000, 0x11, (0xffffffff, 0xffffffff)))
            return True
        self.assertTrue(reopens())
        m.r['esp'] = m.STACK
        m.run(disable)
        self.assertFalse(reopens())
        m.r['esp'] = m.STACK
        m.run(reset)
        self.assertTrue(reopens())

    def test_patched_twice_is_the_same_and_other_bytes_are_refused(self):
        for dll, (data, _, already) in self.after.items():
            with self.subTest(dll):
                self.assertFalse(already)
                again, _, done = p.plan(data, dll)
                self.assertTrue(done and again == data)
                broken = bytearray(DATA[dll])
                broken[Image(broken).offset(p.DLLS[dll]['refuse'])] ^= 1
                with self.assertRaises(PreparationError):
                    p.plan(bytes(broken), dll)

    def test_every_pointer_is_relocated(self):
        for dll, (data, report, _) in self.after.items():
            with self.subTest(dll):
                image = Image(data)
                rva, size = image.directory(5)
                o = image.offset(image.base + rva)
                end, fixed = o + size, set()
                while o < end:
                    page, block = struct.unpack_from('<II', data, o)
                    fixed |= {image.base + page + (e & 0xfff) for e in struct.unpack_from(f'<{(block - 8) // 2}H', data, o + 8) if e >> 12 == 3}
                    o += block
                layout, _, _ = p.build(int(report['at'], 16), dll)
                self.assertEqual(o, end)
                self.assertTrue({layout.va + at for at in layout.pointers} <= fixed)
                self.assertGreater(len(fixed), 100000)


if __name__ == '__main__':
    unittest.main()
