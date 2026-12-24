import itertools
import pathlib
import re
import struct
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent / '.deps'))
import capstone  # noqa: E402

import patch_class_routing as routing  # noqa: E402
from patch_class_table import Image  # noqa: E402

LAB = pathlib.Path(__file__).resolve().parents[2] / '.cache/play-client/bin'


def source(name):
    """The .hcls copy the patch starts from: the pre-routing backup once the lab copy is patched."""
    backup = LAB / f'{name}.{routing.EXPECTED[name]}.pre-routing.bak'
    return (backup if backup.is_file() else LAB / name).read_bytes()


class NamesTest(unittest.TestCase):
    def test_hagie_names_become_delia_names_in_the_same_case(self):
        self.assertEqual(routing.delia('scripts/expression/expression_table_hagie'),
                         'scripts/expression/expression_table_delia')
        self.assertEqual(routing.delia('Player.Hagie.'), 'Player.Delia.')
        self.assertEqual(routing.delia('csf/create_lethita.csf'), 'csf/create_lethita.csf')


@unittest.skipUnless((LAB / 'client.dll').is_file() and (LAB / 'server.dll').is_file(),
                     'needs the .hcls laboratory copy in .cache/play-client')
class LabCopyTest(unittest.TestCase):
    """Plans the patch in memory over the lab copy and reads the result back."""

    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def plan(self, name):
        data = source(name)
        image, report = routing.plan_dll(name, data)
        return Image(image), report

    def entry(self, image, table, index):
        return struct.unpack_from('<I', image.data, image.offset(table + 4 * index))[0]

    def test_switches_send_ten_to_delia_and_keep_the_pet_at_28(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            for switch in report['switches']:
                cmp = int(switch['cmp'], 16)
                head = list(self.md.disasm(bytes(image.data[image.offset(cmp):image.offset(cmp) + 20]), cmp))[:3]
                table = int(re.search(r'\+ (0x[0-9a-f]+)\]', head[2].op_str).group(1), 16)
                bound = int(head[0].op_str.split(', ')[1], 16)
                self.assertEqual(bound, routing.PET if switch['pet'] else routing.LAST)
                self.assertEqual(self.entry(image, table, routing.DELIA), int(switch['delia_case'], 16))
                case = int(switch['delia_case'], 16)
                strings = [routing.read_string(image, int(v, 16))
                           for x in self.md.disasm(bytes(image.data[image.offset(case):image.offset(case) + 32]), case)
                           for v in re.findall(r'0x[0-9a-f]{8}', x.op_str)]
                self.assertTrue(any(s and 'delia' in s.lower() for s in strings), switch)
                self.assertFalse(any(s and 'hagie' in s.lower() for s in strings), switch)
                if switch['pet']:
                    original = Image(source(name))
                    old = int(re.search(r'\+ (0x[0-9a-f]+)\]', list(self.md.disasm(
                        bytes(original.data[original.offset(cmp):original.offset(cmp) + 20]), cmp))[2].op_str).group(1), 16)
                    self.assertEqual(self.entry(image, table, routing.PET), self.entry(original, old, 10))

    def test_sample_outfits_give_delia_her_five_commands(self):
        image, report = self.plan('client.dll')
        original = Image(source('client.dll'))
        switch = next(s for s in report['switches'] if s['cmp'] == hex(0x384A3308))
        head = list(self.md.disasm(bytes(image.data[image.offset(0x384A3308):image.offset(0x384A3308) + 20]),
                                   0x384A3308))[:3]
        table = int(re.search(r'\+ (0x[0-9a-f]+)\]', head[2].op_str).group(1), 16)
        for i in range(10):
            self.assertEqual(self.entry(image, table, i), self.entry(original, 0x384A3B24, i))
        case = int(switch['delia_case'], 16)
        code = list(self.md.disasm(bytes(image.data[image.offset(case):image.offset(case) + 0x100]), case))
        end = next(i for i, x in enumerate(code) if x.mnemonic == 'jmp')
        strings = [routing.read_string(image, int(v, 16)) for x in code[:end]
                   for v in re.findall(r'0x[0-9a-f]{8}', x.op_str) if x.mnemonic in ('push', 'mov')]
        commands = [s for s in strings if s and s.startswith('CsfChanged.')]
        buttons = [s for s in strings if s and s.startswith('Button_Costume')]
        self.assertEqual(commands, ['CsfChanged.create_delia'] + [f'CsfChanged.trial_delia{n}' for n in range(1, 5)]
                         + ['CsfChanged.create_delia'])
        self.assertEqual(buttons, [f'Button_Costume{n}' for n in range(5)])
        # The clone rejoins Hagie's tail: doFsCommand(create_delia), then the shared epilogue.
        self.assertEqual(int(code[end].op_str, 16), 0x384A3A1D)

    def test_server_tables_have_delia_at_ten_and_no_null_after_her(self):
        image, report = self.plan('server.dll')
        for table in report['tables']:
            moved = int(table['moved_to'], 16)
            ten = self.entry(image, moved, routing.DELIA)
            self.assertEqual(routing.read_string(image, ten) if ten else None, table['delia'])
            self.assertTrue(all(self.entry(image, moved, i) == self.entry(image, moved, 0)
                                for i in range(routing.LAST + 1, 32)))
        self.assertEqual(bytes(image.data[image.offset(0x405368C5):image.offset(0x405368C5) + 2]), b'\x6a\x1c')

    def test_local_player_setup_accepts_classes_below_the_pet(self):
        image, report = self.plan('client.dll')
        self.assertEqual(report['gates'], ['0x387033d7'])
        self.assertEqual(bytes(image.data[image.offset(0x387033D7):image.offset(0x387033DA)]), b'\x83\xf8\x1c')

    def test_skill_match_table_sends_delia_to_an_eleventh_map(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            lookup, pick, loop, less = routing.MATCH[name]
            delia_map = int(report['match_table']['map'], 16)
            self.assertEqual(struct.unpack_from('<IIIIHHHHI', image.data, image.offset(delia_map)),
                             (less, 0, 0, 0, 0xFFFF, 0, 0xFFFF, 0, 0))
            self.assertEqual(bytes(image.data[image.offset(loop):image.offset(loop) + 3]), bytes((0x83, 0xF9, routing.LAST + 1)))
            for va, size, register in ((lookup, len(routing.MATCH_LOOKUP), 'edi'), (pick, len(routing.MATCH_PICK), 'ebp')):
                code = self.stub_code(image, va)
                text = [f'{x.mnemonic} {x.op_str}' for x in code]
                self.assertIn(f'mov {register}, {delia_map:#x}', text)
                if register == 'ebp':
                    self.assertIn(f'mov dword ptr [esp + 0x10], {delia_map + 4:#x}', text)
                self.assertEqual(code[-1].mnemonic, 'jmp')
                self.assertEqual(int(code[-1].op_str, 16), va + size)

    def test_class_flag_checks_admit_class_ten(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            self.assertEqual(len(report['flag_checks']), len(routing.FLAG_CHECKS[name]))
            for va, _, register, base, default, pop in routing.FLAG_CHECKS[name]:
                jump = next(self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + 5]), va))
                stub = int(jump.op_str, 16)
                code = list(itertools.takewhile(lambda x: x.mnemonic != 'int3', self.md.disasm(
                    bytes(image.data[image.offset(stub):image.offset(stub) + 0x80]), stub)))
                text = [f'{x.mnemonic} {x.op_str}' for x in code]
                self.assertEqual(text[0], f'cmp {register}, {routing.LAST:#x}')
                self.assertEqual(text[1], f'ja {default:#x}')
                item = 'ecx' if base == 'ecx' else 'eax'
                self.assertIn(f'mov al, byte ptr [{item} + {register} + 0x198]', text)
                for extra in routing.EXTRA_CLASSES:  # each extra class reads its own item byte
                    flag = routing.CLASS_FLAGS[extra.index]
                    at = text.index(f'mov al, byte ptr [{item} + {flag:#x}]')
                    self.assertEqual(text[at - 2], f'cmp {register}, {extra.index:#x}')
                self.assertEqual(text.count(f'ret {pop}'), 1 + len(routing.EXTRA_CLASSES))
                self.assertEqual(text[-1], f'jmp {default:#x}')

    def stub_code(self, image, va):
        jump = next(self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + 5]), va))
        stub = int(jump.op_str, 16)
        code = list(itertools.takewhile(lambda x: x.mnemonic != 'int3' and x.bytes != bytes(2), self.md.disasm(
            bytes(image.data[image.offset(stub):image.offset(stub) + 0x200]), stub)))
        # The stub ends at its last jmp or ret; what follows up to the padding is the next stub's data.
        last = max(i for i, x in enumerate(code) if x.mnemonic in ('jmp', 'ret'))
        return code[:last + 1]

    def test_tooltips_name_delia_from_flag_ten(self):
        image, report = self.plan('client.dll')
        self.assertEqual(len(report['tooltips']), len(routing.TOOLTIPS['client.dll']))
        for _, _, join, old in routing.TOOLTIPS['client.dll']:
            code = self.stub_code(image, join)
            text = [f'{x.mnemonic} {x.op_str}' for x in code]
            for extra in routing.EXTRA_CLASSES:
                self.assertEqual(sum(f'{routing.CLASS_FLAGS[extra.index]:#x}]' in t for t in text), 2)
            self.assertFalse(any('0x1a1]' in t for t in text))
            pushed = [int(x.op_str, 16) for x in code if x.mnemonic == 'push' and x.op_str.startswith('0x')]
            self.assertEqual([routing.read_string(image, v) for v in pushed],
                             [f'#GameUI_{extra.name}' for extra in routing.EXTRA_CLASSES])
            self.assertEqual(int(code[-1].op_str, 16), join + len(bytes.fromhex(old)))

    def test_precache_loads_delia_motion_models_first(self):
        image, report = self.plan('server.dll')
        entry, old, precache_model = routing.PRECACHE['server.dll']
        code = self.stub_code(image, entry)
        pushed = [routing.read_string(image, int(x.op_str, 16)) for x in code
                  if x.mnemonic == 'push' and x.op_str.startswith('0x') and int(x.op_str, 16) > 0xFFFF]
        models = [m for extra in routing.EXTRA_CLASSES for m in routing.precache_models(extra)]
        self.assertEqual(pushed[:len(routing.DELIA_PRECACHE)], routing.DELIA_PRECACHE)
        self.assertEqual(pushed, models)
        self.assertEqual(sum(f'call {precache_model:#x}' == f'{x.mnemonic} {x.op_str}' for x in code), len(models))
        self.assertEqual(int(code[-1].op_str, 16), entry + len(bytes.fromhex(old)))

    def test_costume_sends_class_ten_to_the_shadow_column(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            bound, block, after, accessors = routing.COSTUME[name]
            shadow = int(report['costume']['shadow'], 16)
            o = image.offset(shadow)
            self.assertEqual(struct.unpack_from('<i', image.data, o + 0xF0)[0], -1)
            self.assertEqual(struct.unpack_from('<i', image.data, o + 0x2D0 + 11 * 40)[0], -1)
            self.assertEqual(struct.unpack_from('<i', image.data, o + 0xBB8)[0], -1)
            self.assertEqual(bytes(image.data[image.offset(bound):image.offset(bound) + 3]), bytes((0x83, 0xFE, routing.LAST)))
            text = [f'{x.mnemonic} {x.op_str}' for x in self.stub_code(image, block)]
            self.assertIn(f'mov dword ptr [esp + 0x14], {shadow:#x}', text)
            self.assertEqual(text[-1], f'jmp {block + len(routing.COSTUME_BLOCK):#x}')
            text = [f'{x.mnemonic} {x.op_str}' for x in self.stub_code(image, after)]
            self.assertIn(f'cmp dword ptr [esp + 0x14], {shadow:#x}', text)
            self.assertEqual(text[-1], f'jmp {after + 7:#x}')
            for va, old, at in accessors:
                text = [f'{x.mnemonic} {x.op_str}' for x in self.stub_code(image, va)]
                self.assertEqual(text[0], f'cmp dword ptr [esp + {at:#x}], 0xa' if at > 9 else f'cmp dword ptr [esp + {at}], 0xa')
                self.assertIn(f'mov ecx, {shadow:#x}', text)
                self.assertEqual(text[-1], f'jmp {va + len(bytes.fromhex(old)):#x}')

    def test_event_file_reads_delias_shadow_paths(self):
        image, report = self.plan('server.dll')
        va, old, extreme, resume, skip, keep = routing.EVENT_FILE['server.dll']
        shadow = int(report['costume']['shadow'], 16)
        text = [f'{x.mnemonic} {x.op_str}' for x in self.stub_code(image, va)]
        self.assertEqual(text[0], 'cmp esi, 0xa')
        self.assertIn(f'mov ecx, {shadow + 0xC80:#x}', text)
        self.assertIn(f'mov ecx, {shadow + 0xBE0:#x}', text)
        self.assertIn(f'jmp {resume:#x}', text)
        self.assertEqual(text[-3:], ['cmp esi, 9', f'ja {skip:#x}', f'jmp {keep:#x}'])

    def test_server_costume_build_admits_class_ten(self):
        image, report = self.plan('server.dll')
        va = routing.COSTUME_GATE['server.dll']
        self.assertEqual(bytes(image.data[image.offset(va):image.offset(va) + 3]), bytes((0x83, 0xF8, routing.LAST)))

    def test_a_change_of_extreme_mode_reaches_the_extra_classes(self):
        va, bound = 0x40608E0E, bytes((0x83, 0xF8, routing.LAST))
        image, _ = self.plan('server.dll')
        original = Image(source('server.dll'))
        old, new = (bytes(i.data[i.offset(0x40608D80):i.offset(0x40609074)]) for i in (original, image))
        at = va - 0x40608D80
        self.assertEqual(old[at:at + 3], bytes.fromhex('83f809'))
        self.assertEqual(new, old[:at] + bound + old[at + 3:])  # nothing else in the callback
        self.assertEqual(list(self.md.disasm(new[at + 3:at + 9], va + 3))[0].op_str, '0x40609000')  # jg: the next player
        # The two that build her action states and outfit there take the same classes.
        for limit in (0x407EFDBD, routing.COSTUME_GATE['server.dll']):
            self.assertEqual(bytes(image.data[image.offset(limit):image.offset(limit) + 3]), bound)

    def test_class_name_lookup_knows_delia(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            entry, old, compare = routing.CLASS_NAME[name]
            code = self.stub_code(image, entry)
            text = [f'{x.mnemonic} {x.op_str}' for x in code]
            pushed = [routing.read_string(image, int(x.op_str, 16)) for x in code
                      if x.mnemonic == 'push' and x.op_str.startswith('0x')]
            self.assertEqual(pushed, [extra.key for extra in routing.EXTRA_CLASSES])
            self.assertIn(f'call {compare:#x}', text)
            self.assertIn('mov eax, 0xa', text)
            self.assertEqual(text[-1], f'jmp {entry + 5:#x}')

    def test_fallback_entity_is_opt_in(self):
        data = source('server.dll')
        _, plain = routing.plan_dll('server.dll', data)
        self.assertNotIn('fallback_entity', plain)
        image, report = routing.plan_dll('server.dll', data, 'player_fiona')
        image = Image(image)
        push = next(self.md.disasm(bytes(image.data[image.offset(routing.FALLBACK_PUSH):
                                                     image.offset(routing.FALLBACK_PUSH) + 5]), routing.FALLBACK_PUSH))
        self.assertEqual(routing.read_string(image, int(push.op_str, 16)), 'player_fiona')

    def test_player_entity_slots_dispatch_on_the_class(self):
        image, report = self.plan('client.dll')
        name, klass, figure_slot, constant_slots, gate, _ = routing.ENTITY_SLOTS['client.dll']
        table = routing.vtable(image, name)
        original = Image(source('client.dll'))
        for slot in (figure_slot, *constant_slots):
            stub = self.entry(image, table, slot)
            code = list(itertools.takewhile(lambda x: x.mnemonic != 'int3', self.md.disasm(
                bytes(image.data[image.offset(stub):image.offset(stub) + 0x80]), stub)))
            text = [f'{x.mnemonic} {x.op_str}' for x in code]
            self.assertEqual(text[:2], [f'mov eax, dword ptr [ecx + {klass:#x}]', 'cmp eax, 0xa'])
            self.assertEqual(text[-1], f'jmp {self.entry(original, table, slot):#x}')
            if slot == figure_slot:
                self.assertIn(f'call {gate:#x}', text)
                loaded = [int(x.op_str.split(', ')[1], 16) for x in code if x.mnemonic == 'mov' and x.op_str.startswith('eax, 0x')]
                self.assertEqual([routing.read_string(image, v) for v in loaded],
                                 [extra.figure for extra in routing.EXTRA_CLASSES])
            else:
                values = [struct.unpack_from('<f', image.data, image.offset(int(re.search(r'\[(0x[0-9a-f]+)\]', t).group(1), 16)))[0]
                          for t in text if t.startswith('fld')]
                expected = [extra.constants[constant_slots.index(slot)] for extra in routing.EXTRA_CLASSES]
                for value, want in zip(values, expected, strict=True):
                    self.assertAlmostEqual(value, want, places=5)

    def test_miri_gets_her_own_entries(self):
        self.assertEqual([c.key for c in routing.EXTRA_CLASSES], ['delia', 'miri'])
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            for switch in report['switches']:
                case = int(switch['cases'][11], 16)
                self.assertIn('miri', ' '.join(s.lower() for s in switch['strings']))
                cmp = int(switch['cmp'], 16)
                head = list(self.md.disasm(bytes(image.data[image.offset(cmp):image.offset(cmp) + 20]), cmp))[:3]
                table = int(re.search(r'\+ (0x[0-9a-f]+)\]', head[2].op_str).group(1), 16)
                self.assertEqual(self.entry(image, table, 11), case)
            self.assertEqual(len(report['match_table']['maps']), 2)
            self.assertEqual(len(report['costume']['shadows']), 2)
            entry, _, _ = routing.CLASS_NAME[name]
            code = self.stub_code(image, entry)
            pushed = [routing.read_string(image, int(x.op_str, 16)) for x in code
                      if x.mnemonic == 'push' and x.op_str.startswith('0x')]
            self.assertEqual(pushed, ['delia', 'miri'])
            if name == 'server.dll':
                moved = int(report['tables'][0]['moved_to'], 16)
                self.assertEqual(routing.read_string(image, self.entry(image, moved, 11)), 'csf/create_miri.csf')
                self.assertEqual(bytes(image.data[image.offset(routing.COSTUME_GATE[name]):][:3]), b'\x83\xf8\x0b')

    def test_skill_keyword_tables_have_an_entry_up_to_the_pet(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            clamp, array = routing.KEYWORD_TABLES[name]
            tables = report['keyword_tables']
            moved = int(tables['moved_to'], 16)
            self.assertEqual(bytes(image.data[image.offset(clamp):image.offset(clamp) + 11]),
                             bytes.fromhex('83f81c577e07bf1c000000'))
            for at in tables['references']:
                self.assertEqual(struct.unpack_from('<I', image.data, image.offset(int(at, 16)))[0], moved)
            self.assertEqual(bytes(image.data[image.offset(moved):image.offset(moved) + 4 * (routing.PET + 1)]),
                             bytes(4 * (routing.PET + 1)))
            self.assertNotIn(struct.pack('<I', array), bytes(image.data[image.offset(clamp):image.offset(clamp) + 0x70]))

    def test_delia_mechanics_stay_on_delia(self):
        # Guard, standing conditions and Delia's on-hit effects dispatch class 10 only: Miri falls
        # through to the original methods (her own mechanics come with M7).
        stubs = []
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            texts = list(report['guard']['slots']) if 'guard' in report else []
            texts += list(report.get('client_guard', {}).get('slots', []))
            texts += [report['class_conditions']['slot']]
            if 'delia_effects' in report:
                texts.append(report['delia_effects']['hit'])
            for text in texts:
                stub = int(text.rsplit('-> ', 1)[1], 16)
                code = list(itertools.takewhile(lambda x: x.mnemonic != 'jmp', self.md.disasm(
                    bytes(image.data[image.offset(stub):image.offset(stub) + 0x40]), stub)))
                compares = [x.op_str for x in code if x.mnemonic == 'cmp']
                self.assertEqual(compares, ['eax, 0xa'], text)
                stubs.append(text)
        self.assertGreaterEqual(len(stubs), 8)

    def test_skill_class_checks_admit_the_extra_classes(self):
        image, report = self.plan('client.dll')
        for va in routing.CLASS_BITS['client.dll']:
            head = list(self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + 16]), va))[:4]
            self.assertEqual(head[0].mnemonic, 'cmp')
            self.assertTrue(head[0].op_str.endswith(f', {routing.LAST:#x}'), head[0].op_str)
            self.assertEqual(head[1].mnemonic, 'ja')
            code = list(self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + 32]), va))[:8]
            self.assertTrue(any(f'{x.mnemonic} {x.op_str}' == 'shl eax, cl' for x in code))

    def test_class_name_accessors_name_delia(self):
        image, report = self.plan('client.dll')
        for bound, expected in zip(routing.CLASS_STRING_BOUNDS['client.dll'], ('Delia', 'D')):
            code = list(self.md.disasm(bytes(image.data[image.offset(bound - 4):image.offset(bound - 4) + 16]), bound - 4))
            self.assertEqual(f'{code[1].mnemonic} {code[1].op_str}', f'cmp eax, {routing.LAST:#x}')
            table = int(re.search(r'\+ (0x[0-9a-f]+)\]', code[3].op_str).group(1), 16)
            self.assertEqual(routing.read_string(image, self.entry(image, table, 9)), 'Hagie' if expected == 'Delia' else 'H')
            self.assertEqual(routing.read_string(image, self.entry(image, table, routing.DELIA)), expected)

    def test_body_shape_borrows_the_shape_class(self):
        image, report = self.plan('client.dll')
        for va, old, register in routing.SHAPE_CLASS['client.dll']:
            code = self.stub_code(image, va)
            text = [f'{x.mnemonic} {x.op_str}' for x in code]
            shape = routing.OLD_CLASSES.index(routing.EXTRA_CLASSES[0].shape_of)
            self.assertEqual(text[:3][0], f'cmp {register}, 0xa')
            self.assertIn(f'mov {register}, {shape}', text)
            self.assertIn(f'cmp {register}, 9', text)
            self.assertEqual(text[-1], f'jmp {va + len(bytes.fromhex(old)):#x}')

    def test_costume_default_tables_read_the_clone_column(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            clone = routing.OLD_CLASSES.index(routing.EXTRA_CLASSES[0].clone_of)
            for va in routing.CLASS_DEFAULTS[name]:
                text = [f'{x.mnemonic} {x.op_str}' for x in self.stub_code(image, va)]
                self.assertEqual(text[2:5], ['cmp edx, 0xa', text[3], f'mov edx, {clone}'])
                self.assertEqual(text[-2:], ['mov eax, dword ptr [ecx + eax*4]', 'ret 8'])

    def test_class_weapon_lists_give_extra_classes_their_row(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            table = routing.CLASS_WEAPONS[name]
            row = int(report['class_weapons']['rows'][routing.DELIA], 16)
            items, count, grow, size, elements = struct.unpack_from('<IiiiI', image.data, image.offset(row))
            self.assertEqual((count, grow, size, elements), (5, -1, 5, items))
            listed = [routing.read_string(image, struct.unpack_from('<I', image.data, image.offset(items + 4 * i))[0])
                      for i in range(5)]
            weapons = list(routing.EXTRA_CLASSES[0].weapons)
            self.assertEqual(listed[:len(weapons)], weapons)
            self.assertTrue(all(image.data[image.offset(struct.unpack_from('<I', image.data, image.offset(items + 4 * i))[0])] == 0
                                for i in range(len(weapons), 5)))
            self.assertEqual(len(report['class_weapons']['readers']), 5)
            for entry in report['class_weapons']['readers']:
                va = int(entry.split(' -> ')[0], 16)
                text = [f'{x.mnemonic} {x.op_str}' for x in self.stub_code(image, va)]
                self.assertTrue(text[0].endswith(', 0xa'))
                moved = [int(t.split(', ')[1], 16) for t in text if t.startswith('mov ') and t.split(', ')[1].startswith('0x')]
                self.assertEqual((moved[0] * 4 + table) & 0xFFFFFFFF, row)
                self.assertEqual(text[-1], f'jmp {va + 10:#x}')

    def test_class_alias_loads_extra_classes_as_their_clone(self):
        image, report = self.plan('server.dll')
        clone = routing.OLD_CLASSES.index(routing.EXTRA_CLASSES[0].clone_of)
        for va, old in routing.CLASS_ALIAS['server.dll']:
            text = [f'{x.mnemonic} {x.op_str}' for x in self.stub_code(image, va)]
            self.assertEqual(text[0], 'mov eax, dword ptr [esi + 0x1400]')
            self.assertIn(f'mov eax, {clone}', text)
            self.assertEqual(text[-1], f'jmp {va + len(bytes.fromhex(old)):#x}')

    def test_client_spawn_passes_the_extra_class_weapon(self):
        image, report = self.plan('client.dll')
        va, old, join = routing.CLIENT_WEAPON_SWITCH['client.dll']
        code = self.stub_code(image, va)
        text = [f'{x.mnemonic} {x.op_str}' for x in code]
        self.assertEqual(text[:3], ['cmp eax, 0xa', text[1], 'push ebx'])
        pushed = int(text[3].split(' ')[1], 16)
        self.assertEqual(routing.read_string(image, pushed), routing.EXTRA_CLASSES[0].weapons[0])
        self.assertEqual(text[4], f'jmp {join:#x}')
        self.assertEqual(text[-1], f'jmp {va + 5:#x}')

    def test_delia_conditions_get_ids_after_the_169_list(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            tail, name_map, name_insert, id_map, id_insert, bounds = routing.CONDITIONS[name]
            limit = routing.FIRST_NEW_CONDITION + len(routing.CONDITION_NAMES)
            self.assertEqual(limit, routing.CONDITION_SET_BITS)
            for va in bounds:  # cmp ecx, 127; jg: ids up to 127, the last bit of the set
                self.assertEqual(bytes(image.data[image.offset(va):image.offset(va) + 4]), bytes((0x83, 0xF9, 0x7F, 0x7F)))
            jump = next(self.md.disasm(bytes(image.data[image.offset(tail):image.offset(tail) + 5]), tail))
            stub = int(jump.op_str, 16)
            code = list(itertools.takewhile(lambda x: x.mnemonic != 'int3', self.md.disasm(
                bytes(image.data[image.offset(stub):image.offset(stub) + 0x400]), stub)))
            text = [f'{x.mnemonic} {x.op_str}' for x in code]
            # the stub ends with its jump back; what follows may be data, not int3 padding
            text = text[:text.index(f'jmp {tail + 6:#x}') + 1]
            self.assertEqual(text[:2], ['pushal ', 'sub esp, 8'])
            self.assertEqual(sum(t == f'call {name_insert:#x}' for t in text), len(routing.CONDITION_NAMES))
            self.assertEqual(sum(t == f'call {id_insert:#x}' for t in text), len(routing.CONDITION_NAMES))
            names = [routing.read_string(image, int(t.split(', ')[1], 16)) for t in text
                     if t.startswith('mov dword ptr [esp') and int(t.split(', ')[1], 16) > 0x10000]
            self.assertEqual(names[0::2], list(routing.CONDITION_NAMES))
            self.assertEqual(text[-7:-1], ['add esp, 8', 'popal ', 'pop edi', 'mov al, 1', 'pop esi', 'mov esp, ebp'])
            self.assertEqual(text[-1], f'jmp {tail + 6:#x}')

    def test_server_player_constants_dispatch_on_the_class(self):
        image, report = self.plan('server.dll')
        name, klass, _, slots, _, values = routing.ENTITY_SLOTS['server.dll']
        table = routing.vtable(image, name)
        original = Image(source('server.dll'))
        for i, slot in enumerate(slots):
            stub = self.entry(image, table, slot)
            code = list(itertools.takewhile(lambda x: x.mnemonic != 'int3', self.md.disasm(
                bytes(image.data[image.offset(stub):image.offset(stub) + 0x40]), stub)))
            text = [f'{x.mnemonic} {x.op_str}' for x in code]
            self.assertEqual(text[:2], [f'mov eax, dword ptr [ecx + {klass:#x}]', 'cmp eax, 0xa'])
            self.assertEqual(text[-1], f'jmp {self.entry(original, table, slot):#x}')
            address = int(re.search(r'\[(0x[0-9a-f]+)\]', next(t for t in text if t.startswith('fld'))).group(1), 16)
            value = struct.unpack_from('<f', image.data, image.offset(address))[0]
            self.assertAlmostEqual(value, getattr(routing.EXTRA_CLASSES[0], values)[i], places=5)

    def test_guard_keeps_state_and_blocks_for_extra_classes(self):
        image, report = self.plan('server.dll')
        set_slot, get_slot, damage_slot, guarded, forced_off, conditions_of, raise_, lower = routing.GUARD['server.dll']
        table = routing.vtable(image, routing.ENTITY_SLOTS['server.dll'][0])
        guard = report['guard']
        damages = {int(c): int(d, 16) for c, d in guard['damage'].items()}
        bodies = {set_slot: int(guard['set'], 16), get_slot: int(guard['get'], 16), damage_slot: damages[routing.DELIA]}
        for slot, body in bodies.items():
            stub = self.entry(image, table, slot)
            text = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(stub):image.offset(stub) + 40]), stub)][:7]
            self.assertEqual(text[0], 'mov eax, dword ptr [ecx + 0x1400]')
            self.assertEqual(text[3], f'jmp {body:#x}')
            # the Miri too (her Parrying Attack is this endure mode), with her own damage body
            self.assertEqual(text[4], 'cmp eax, 0xb')
            self.assertEqual(text[6], f'jmp {damages[routing.MIRI] if slot == damage_slot else body:#x}')
        def body(va, size):
            return [f'{x.mnemonic} {x.op_str}' for x in itertools.takewhile(
                lambda x: x.mnemonic != 'int3', self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + size]), va))]
        put = body(bodies[set_slot], 0x100)
        self.assertIn(f'call {forced_off:#x}', put)
        self.assertEqual(sum(t == f'call {lower:#x}' for t in put), 2)
        damage = body(bodies[damage_slot], 0xa0)
        self.assertEqual(sum(t == f'call {raise_:#x}' for t in damage), 2)
        self.assertIn(f"push {routing.FIRST_NEW_CONDITION + routing.CONDITION_NAMES.index('AS_Cond_Delia_Guard'):#x}", damage)
        self.assertIn(f"push {routing.FIRST_NEW_CONDITION + routing.CONDITION_NAMES.index('AS_Cond_Delia_Guard_Hit'):#x}", damage)
        self.assertIn('test byte ptr [eax + 0x78], 2', damage)  # a client hit counts when the client guarded it
        self.assertIn(f'call {guarded:#x}', damage)
        self.assertEqual(damage[-1], 'ret 4')
        # Delia's reserved HP forfeit is hers only
        forfeit = int(report['delia_effects']['forfeit'], 16)
        self.assertIn(f'call {forfeit:#x}', damage)
        # the Miri's endure: her effect and sound, then resound (not while Dragon Knight) and resound_stamina
        miri = body(damages[routing.MIRI], 0x140)
        k = routing.MIRI_GUARD['server.dll']
        self.assertNotIn(f'call {forfeit:#x}', miri)
        self.assertNotIn(f'call {guarded:#x}', miri)
        for target in ('effect', 'effect_release', 'sound', 'held', 'unguardable', 'unguardable_info'):
            self.assertEqual(sum(t == f'call {k[target]:#x}' for t in miri), 1, target)
        self.assertEqual(miri[-6:], ['push edi', 'mov ecx, esi', f"call {k['base']:#x}", 'pop edi', 'pop esi', 'ret 4'])
        effects = report['delia_effects']
        strings = [routing.read_string(image, int(v, 16)) for t in miri for v in re.findall(r'0x[0-9a-f]{8}', t)]
        for text in (routing.MIRI_ENDURE_EFFECT, routing.MIRI_GUARD_SOUND, routing.DRAGON_KNIGHT_EFFECT, *routing.MIRI_RESOUND):
            self.assertIn(text, strings)
        self.assertEqual(sum(t == f"call {effects['add_named']}" for t in miri), 2)
        self.assertEqual(sum(t == f"call {effects['level_of']}" for t in miri), 1)
        self.assertEqual(sum(t == f'call {raise_:#x}' for t in miri), 2)
        self.assertIn('test byte ptr [edi + 0x78], 2', miri)

    def test_the_miri_hides_her_flamebreath_dialog_when_she_goes(self):
        image, report = self.plan('client.dll')
        k = routing.FLAMEBREATH_LEAVE['client.dll']
        name = routing.ENTITY_SLOTS['client.dll'][0]
        flame = report['class_conditions']['flamebreath']
        hide, shown = int(flame['hide'], 16), int(flame['shown'], 16)
        stub = self.entry(image, routing.vtable(image, name), k['slot'])
        text = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(stub):image.offset(stub) + 32]), stub)][:5]
        self.assertEqual(text[1], f'cmp eax, {routing.MIRI:#x}')
        self.assertEqual(text[4], f'jmp {k["destructor"]:#x}')
        body = int(text[3].split()[1], 16)
        code = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(body):image.offset(body) + 12]), body)][:4]
        self.assertEqual(code, ['push ecx', f'call {hide:#x}', 'pop ecx', f'jmp {k["destructor"]:#x}'])
        code = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(hide):image.offset(hide) + 0x30]), hide)]
        code = code[:code.index('ret ') + 1]
        self.assertEqual(code[0], f'mov dword ptr [{shown:#x}], 0xffffffff')
        self.assertIn('test eax, eax', code)
        self.assertIn('push 0', code)
        self.assertIn(f"call dword ptr [edx + {routing.FLAMEBREATH['client.dll']['ui_show']:#x}]", code)
        dialog = int(next(t for t in code if t.startswith('push 0x')).split()[1], 16)
        self.assertEqual(routing.read_string(image, dialog), routing.FLAMEBREATH_DIALOG)

    def test_the_miri_s_summoned_models_rise_with_her_bone(self):
        image, report = self.plan('server.dll')
        k = routing.SUMMON_FOLLOW['server.dll']
        conditions = report['class_conditions']
        tick = int(conditions['summon_follow'], 16)
        body = int(conditions['classes'][routing.FLAMEBREATH_CLASS], 16)
        think = self.text_at(image, body, 0x80)
        self.assertIn(f'call {tick:#x}', think[:think.index('ret') + 1])
        code = self.text_at(image, tick, 0xa0)
        code = code[:code.index('ret') + 1]
        bone = int(next(t for t in code if t.startswith('push 0x')).split()[1], 16)
        self.assertEqual(routing.read_string(image, bone), routing.SUMMON_FOLLOW_BONE)
        calls = [t for t in code if t.startswith('call ')]
        self.assertEqual(calls, [f"call {k['lookup_bone']:#x}", f"call {k['bone_position']:#x}", f"call {k['set_abs_origin']:#x}"])
        self.assertIn(f"cmp dword ptr [esi + {k['count']:#x}], 0", code)
        self.assertIn(f"mov eax, dword ptr [esi + {k['list']:#x}]", code)
        self.assertIn(f"mov ecx, dword ptr [{k['entities']:#x}]", code)
        self.assertEqual(code[:5], ['push ebx', 'push esi', 'push edi', 'push ebp', 'mov esi, ecx'])
        self.assertEqual(code[-5:], ['pop ebp', 'pop edi', 'pop esi', 'pop ebx', 'ret'])
        self.assertEqual(code.count('sub esp, 0x18'), 1)
        self.assertEqual(code.count('add esp, 0x18'), 1)

    def test_the_miri_s_summoned_models_follow_her(self):
        image, report = self.plan('server.dll')
        k = routing.SUMMON_PARENT['server.dll']
        thunk = int(report['summon_parent']['thunk'], 16)
        call = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(k['site']):image.offset(k['site']) + 5]), k['site'])]
        self.assertEqual(call, [f'call {thunk:#x}'])
        code = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(thunk):image.offset(thunk) + 0x30]), thunk)]
        code = code[:code.index('ret 4') + 1]
        self.assertEqual(code[:3], ['push dword ptr [esp + 4]', f"call {k['handle']:#x}",
                                    f'cmp dword ptr [edi + 0x1400], {routing.FLAMEBREATH_CLASS:#x}'])
        self.assertEqual(code[4:], ['push -1', 'push -1', 'push edi', 'mov eax, dword ptr [esi]', 'mov ecx, esi',
                                    f"call dword ptr [eax + {k['set_parent']:#x}]", 'ret 4'])

    def test_the_miri_plays_custom_effects_by_her_state(self):
        image, report = self.plan('client.dll')
        k = routing.CUSTOM_EFFECT['client.dll']
        name = routing.ENTITY_SLOTS['client.dll'][0]
        original = self.entry(Image(source('client.dll')), routing.vtable(Image(source('client.dll')), name), k['slot'])
        self.assertEqual(original, k['fire_event'])
        stub = self.entry(image, routing.vtable(image, name), k['slot'])
        body, path = int(report['custom_effect']['body'], 16), int(report['custom_effect']['path'], 16)
        text = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(stub):image.offset(stub) + 32]), stub)][:5]
        self.assertEqual(text, ['mov eax, dword ptr [ecx + 0x18ec]', f'cmp eax, {routing.MIRI:#x}', text[2], f'jmp {body:#x}',
                                f'jmp {original:#x}'])
        self.assertEqual(text[2].split()[0], 'jne')
        code = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(body):image.offset(body) + 0xc0]), body)]
        code = code[:code.index(f'jmp {original:#x}') + 1]
        self.assertEqual(code[:2], ['cmp dword ptr [esp + 0xc], 0x59', f'jne {original:#x}'])
        self.assertIn(f'mov edi, {path:#x}', code)
        self.assertIn(f"test byte ptr [ecx + {routing.FLAMEBREATH['client.dll']['type']:#x}], 1", code)
        self.assertIn(f'cmp edi, {path + routing.CUSTOM_EFFECT_PATH - 1:#x}', code)  # bounded copy
        self.assertEqual(code[-6:], ['mov byte ptr [edi], 0', 'pop edi', 'pop esi', 'mov dword ptr [esp + 0xc], 0x55',
                                     f'mov dword ptr [esp + 0x10], {path:#x}', f'jmp {original:#x}'])
        self.assertNotIn('ecx', ' '.join(t for t in code if not t.startswith('test byte ptr [ecx')))  # this is kept

    def test_client_guard_marks_guarded_hits_for_extra_classes(self):
        image, report = self.plan('client.dll')
        (set_slot, get_slot, damage_slot, copy, unguardable, unguardable_info,
         raise_, test, lower, allocator) = routing.CLIENT_GUARD['client.dll']
        name = routing.ENTITY_SLOTS['client.dll'][0]
        original = Image(source('client.dll'))
        table = routing.vtable(image, name)
        guard = report['guard']
        damages = {int(c): int(d, 16) for c, d in guard['damage'].items()}
        bodies = {set_slot: int(guard['set'], 16), get_slot: int(guard['get'], 16), damage_slot: damages[routing.DELIA]}
        for slot, target in bodies.items():
            stub = self.entry(image, table, slot)
            text = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(stub):image.offset(stub) + 48]), stub)][:8]
            self.assertEqual(text[0], 'mov eax, dword ptr [ecx + 0x18ec]')
            self.assertEqual(text[3], f'jmp {target:#x}')
            self.assertEqual(text[4], 'cmp eax, 0xb')
            self.assertEqual(text[6], f'jmp {damages[routing.MIRI] if slot == damage_slot else target:#x}')
            self.assertEqual(text[7], f'jmp {self.entry(original, routing.vtable(original, name), slot):#x}')
        def body(va, size):
            return [f'{x.mnemonic} {x.op_str}' for x in itertools.takewhile(
                lambda x: x.mnemonic != 'int3', self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + size]), va))]
        put = body(bodies[set_slot], 0x100)
        self.assertEqual(sum(t == f'call {lower:#x}' for t in put), 2)
        self.assertIn('movzx edx, byte ptr [esp + 4]', put)
        damage = body(bodies[damage_slot], 0x140)
        # the Miri's effect path follows this body without padding: stop at its return
        damage = damage[:damage.index('ret 4') + 1]
        for target in (copy, unguardable, unguardable_info, test, int(guard['base'], 16)):
            self.assertIn(f'call {target:#x}', damage)
        self.assertEqual(sum(t == f'call {raise_:#x}' for t in damage), 3)
        for text in (f"push {routing.FIRST_NEW_CONDITION + routing.CONDITION_NAMES.index('AS_Cond_Delia_Guard'):#x}", f"push {routing.FIRST_NEW_CONDITION + routing.CONDITION_NAMES.index('AS_Cond_Delia_Guard_Hit'):#x}", 'push 0x4c', 'push 0x4d', 'or dword ptr [esp + 0x84], 2',
                     f'mov byte ptr [esi + {routing.HIT_IMPACT_SKIP:#x}], 1',
                     f'mov ecx, dword ptr [{allocator:#x}]'):
            self.assertIn(text, damage)
        self.assertEqual(int(guard['base'], 16), self.entry(original, routing.vtable(original, name), damage_slot))
        self.assertEqual(damage[-1], 'ret 4')
        play, release = routing.CLIENT_EFFECT
        self.assertNotIn(f'call {play:#x}', damage)  # Delia plays no endure effect
        # the Miri's guarded hit plays her endure effect, as Fiona's plays hers
        miri = body(damages[routing.MIRI], 0x180)
        self.assertIn(f'call {play:#x}', miri)
        self.assertIn(f'call {release:#x}', miri)
        at = next(i for i, t in enumerate(miri) if t.startswith('mov eax, 0x'))
        # code follows the zeroed damage directly; the path lies outside the body (MI29 crash 0x392204e4)
        self.assertEqual(miri[at - 1], 'fstp dword ptr [esp + 0x54]')
        self.assertFalse(damages[routing.MIRI] <= int(miri[at].split(', ')[1], 16) < damages[routing.MIRI] + 0x180)
        self.assertEqual(routing.read_string(image, int(miri[at].split(', ')[1], 16)), routing.MIRI_ENDURE_EFFECT)
        self.assertEqual(miri[at + 1:at + 7], ['push 0', 'push esi', 'push eax', 'lea ecx, [esp + 0x14]', 'push ecx', f'call {play:#x}'])
        self.assertEqual(miri[-1], 'ret 4')

    def test_think_raises_armor_purge_for_extra_classes(self):
        purge = routing.FIRST_NEW_CONDITION + routing.CONDITION_NAMES.index('As_Cond_Can_Armor_Purge')
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            think, conditions_of, raise_ = routing.CLASS_CONDITIONS[name]
            entity = routing.ENTITY_SLOTS[name][0]
            original = Image(source(name))
            base = self.entry(original, routing.vtable(original, entity), think)
            stub = self.entry(image, routing.vtable(image, entity), think)
            body = int(report['class_conditions']['think'], 16)
            head = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(stub):image.offset(stub) + 48]), stub)][:8]
            self.assertEqual(head[1:4], ['cmp eax, 0xa', head[2], f'jmp {body:#x}'])
            self.assertIn(f'jmp {base:#x}', head)
            text = [f'{x.mnemonic} {x.op_str}' for x in itertools.takewhile(
                lambda x: x.mnemonic != 'int3', self.md.disasm(bytes(image.data[image.offset(body):image.offset(body) + 0x40]), body))]
            # a string may follow the body without padding (SUMMON_FOLLOW_BONE): stop at its return
            text = text[:next((i for i, t in enumerate(text) if t.strip() == 'ret'), len(text)) + 1]
            self.assertEqual(text[2], f'call {base:#x}')
            self.assertIn(f'push {purge:#x}', text)
            self.assertIn(f'call {raise_:#x}', text)
            self.assertEqual(text[-1].strip(), 'ret')
            # The Miri raises her standing conditions in both thinks, never the Delia's.
            miri = int(report['class_conditions']['classes'][11], 16)
            self.assertEqual(head[4:7], ['cmp eax, 0xb', head[5], f'jmp {miri:#x}'])
            text = [f'{x.mnemonic} {x.op_str}' for x in itertools.takewhile(
                lambda x: x.mnemonic != 'int3', self.md.disasm(bytes(image.data[image.offset(miri):image.offset(miri) + 0x80]), miri))]
            pushed = [int(t.split()[1], 16) for t in text if t.startswith('push 0x')]
            self.assertEqual(pushed, [routing.FIRST_NEW_CONDITION + routing.CONDITION_NAMES.index(c)
                                      for c in routing.STANDING_CONDITIONS[11]])
            self.assertEqual(sum(t == f'call {raise_:#x}' for t in text), len(routing.STANDING_CONDITIONS[11]))
            self.assertNotIn(f'push {purge:#x}', text)
            # then her Flamebreath tick
            self.assertIn(f'call {report["class_conditions"]["flamebreath"]["tick"]}', text)

    def text_at(self, image, va, size=0x200):
        return [f'{x.mnemonic} {x.op_str}'.strip() for x in itertools.takewhile(
            lambda x: x.mnemonic != 'int3', self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + size]), va))]

    def assert_miri_conditions(self, code, k, flame):
        """The three Miri conditions: smash with level or transformed, knight with transformed, can_transform
        without it; each is raised or lowered, never left."""
        c = flame['conditions']
        for name in ('smash', 'knight', 'can_transform'):
            self.assertIn(f'push {c[name]:#x}', code)
        self.assertEqual(sum(x == f'call {k["raise"]:#x}' for x in code), 3)
        self.assertEqual(sum(x == f'call {k["lower"]:#x}' for x in code), 3)
        at = code.index(f'push {c["smash"]:#x}')
        self.assertEqual(code[at + 1:at + 3], [f'mov eax, dword ptr [esi + {k["value"]:#x}]', 'or eax, ebx'])
        at = code.index(f'push {c["can_transform"]:#x}')
        self.assertEqual(code[at + 1], 'test ebx, ebx')
        self.assertTrue(code[at + 2].startswith('jne '))

    def test_flamebreath_lives_in_the_fever_gauge_on_the_server(self):
        image, report = self.plan('server.dll')
        k = routing.FLAMEBREATH['server.dll']
        flame = report['class_conditions']['flamebreath']
        c = flame['conditions']
        self.assertEqual(c, {'smash': routing.FIRST_NEW_CONDITION + routing.CONDITION_NAMES.index('As_Cond_Miri_Can_DragonSmash'),
                             'knight': routing.FIRST_NEW_CONDITION + routing.CONDITION_NAMES.index('As_Cond_Miri_DragonKnight'),
                             'can_transform': routing.FIRST_NEW_CONDITION + routing.CONDITION_NAMES.index('As_Cond_Miri_Can_Transform_DragonKnight')})
        self.assertLessEqual(max(c.values()), routing.CONDITION_SET_BITS - 1)
        self.assertNotIn('AS_Cond_Delia_Special_Hold_Skill', routing.CONDITION_NAMES)
        tick, spend, set_level = (int(flame[n], 16) for n in ('tick', 'spend', 'set_level'))
        code = self.text_at(image, tick, 0x300)
        # the Dragon Knight status effect, found by name, decides ebx; m_gaugeType carries it to the client
        self.assertEqual(code[6], f'call {flame["level_of"]}')
        self.assertEqual(routing.read_string(image, int(code[5].split(', ')[1], 16)), routing.DRAGON_KNIGHT_EFFECT)
        self.assertEqual(code[7:10], ['xor ebx, ebx', 'test eax, eax', 'setg bl'])
        self.assertEqual(code[10], f'cmp byte ptr [esi + {k["shown"]:#x}], 0')  # never while a fever gauge is shown
        self.assertIn(f'call {k["set_type"]:#x}', code)
        self.assertIn(f'lea ecx, [esi + {k["type"]:#x}]', code)
        self.assertIn(f'cmp dword ptr [esi + {k["value"]:#x}], {routing.FLAMEBREATH_LEVELS}', code)
        self.assertIn(f'call {set_level:#x}', code)
        # M8c: a new entity (handle at +8 of its entry) starts at FLAMEBREATH_START with the skill learned,
        # and gets resound with the Parrying Attack learned; m_gaugeType = transformed | learned << 1
        self.assertIn('cmp dword ptr [edi + 8], eax', code)
        self.assertIn('mov dword ptr [edi + 8], eax', code)
        self.assertIn(f'cmp dword ptr [esi + {k["value"]:#x}], {routing.FLAMEBREATH_START}', code)
        self.assertIn(f'mov eax, {routing.FLAMEBREATH_START}', code)
        self.assertEqual(sum(x == f'call {k["skill_rank"]:#x}' for x in code), 3)
        pushed = [routing.read_string(image, int(x.split()[1], 16)) for x in code if x.startswith('push 0x') and int(x.split()[1], 16) > 0x10000]
        self.assertEqual(pushed, [routing.PARRYING_SKILL, routing.FLAMEBREATH_SKILL, routing.FLAMEBREATH_SKILL])
        self.assertIn(f'call {flame["add_named"]}', code)
        self.assertIn('lea ecx, [ebx + ecx*2]', code)
        moved = [routing.read_string(image, int(x.split(', ')[1], 16)) for x in code if x.startswith('mov edx, 0x')]
        self.assertIn(routing.MIRI_RESOUND[0], moved)
        self.assertEqual(code.count('xor eax, eax'), 1)  # not learned: level 0
        self.assert_miri_conditions(code, k, flame)
        self.assertEqual(code[-4:], ['pop edi', 'pop esi', 'pop ebx', 'ret'])
        delays = struct.unpack_from('<4f', image.data, image.offset(int(flame['delays'], 16)))
        self.assertEqual(list(delays), [*routing.FLAMEBREATH_RESTORE, *routing.FLAMEBREATH_RESTORE_TRANSFORMED])
        self.assertEqual(self.text_at(image, set_level, 0x20)[-3:], [f'call {k["set"]:#x}', 'add esp, 4', 'ret'])
        spent = self.text_at(image, spend)
        self.assertIn('dec eax', spent)
        self.assertIn(f'test byte ptr [esi + {k["type"]:#x}], 1', spent)  # unlimited while transformed
        # USE_DRAGON_ENERGY at the AE_CUSTOM_MOTION dispatcher entry, for the Miri only
        dispatch = self.text_at(image, int(report['delia_effects']['events'], 16), 0x300)
        self.assertIn(f'call {spend:#x}', dispatch)
        at = dispatch.index(f'call {spend:#x}')
        self.assertEqual(dispatch[at - 3], f'cmp dword ptr [eax + {routing.ENTITY_SLOTS["server.dll"][1]:#x}], {routing.FLAMEBREATH_CLASS:#x}')
        names = [routing.read_string(image, int(x.split()[1], 16)) for x in dispatch if x.startswith('push 0x') and int(x.split()[1], 16) > 0x10000]
        self.assertIn(routing.FLAMEBREATH_SPEND, names)
        # dragonknight_transform is a registered (no-op) effect type
        factories = report['delia_effects']['factories']
        self.assertIn(routing.DRAGON_KNIGHT_TYPE, factories)

    def test_dragon_knight_look_saves_dresses_and_restores(self):
        image, report = self.plan('server.dll')
        k = routing.DRAGON_KNIGHT_LOOK
        flame = report['class_conditions']['flamebreath']
        look = flame['look']
        tick = self.text_at(image, int(flame['tick'], 16), 0x300)
        self.assertIn(f'call {look["look"]}', tick)
        code = self.text_at(image, int(look['look'], 16), 0x180)
        # dress: save, the .csf through the 1.69 loader (cdecl, eight arguments), rebuild; else restore
        self.assertIn(f'call {look["save"]}', code)
        self.assertIn(f'call {look["restore"]}', code)
        self.assertIn(f'call {k["apply"]:#x}', code)
        at = code.index(f'call {k["apply"]:#x}')
        self.assertEqual(code[at + 1], 'add esp, 0x20')
        self.assertEqual(routing.read_string(image, int(code[at - 2].split()[1], 16)), routing.DRAGON_KNIGHT_CSF)
        self.assertEqual(code[at - 1], 'push esi')
        self.assertEqual(code[-3:], ['pop ebp', 'pop edi', 'ret'])
        save = self.text_at(image, int(look['save'], 16), 0x200)
        restore = self.text_at(image, int(look['restore'], 16), 0x300)
        for getter in (k['part_get'], k['color_get'], k['extra_get'], k['body_get'], k['body3_get'], *(g for g, _ in k['face'])):
            self.assertIn(f'call {getter:#x}', save)
        for setter in (k['part_set'], k['armor_broken'], k['broken_set'], k['color_set'], k['extra_set'], k['scale_set'],
                       k['body_set'], k['body3_set'], *(t for _, t in k['face']), k['weapon_refresh'], k['armor_update'], k['rebuild']):
            self.assertIn(f'call {setter:#x}', restore)
        self.assertEqual(restore.count(f'call {k["color_set"]:#x}'), 3)
        self.assertEqual(restore.count(f'call {k["body3_set"]:#x}'), 3)
        self.assertEqual(restore[-2:], ['pop ebx', 'ret'])
        # C4 MI46: the restore breaks a slot only when its armour is broken (not every armoured slot, as the
        # metamorphosis' 0x40814620 test did), with the state the armour gives and no notify
        self.assertNotIn('call 0x40530e10', restore)
        broken = restore.index(f'call {k["armor_broken"]:#x}')
        self.assertEqual(restore[broken - 3:broken], [f'mov ecx, dword ptr [esi + {k["armor"]:#x}]',
                                                      'mov ecx, dword ptr [ecx + 4]', 'push ebx'])
        self.assertEqual(restore[broken + 1:broken + 7], ['movzx eax, al', 'push 0', 'push eax', 'push ebx',
                                                          'mov ecx, esi', f'call {k["broken_set"]:#x}'])
        # dressing clears the slots' broken bytes before the .csf (the suit's `broken` model is null) ...
        unbreak = self.text_at(image, int(look['unbreak'], 16), 0x60)
        self.assertIn(f'call {k["state_get"]:#x}', unbreak)
        clear = unbreak.index(f'call {k["broken_set"]:#x}')
        self.assertEqual(unbreak[clear - 4:clear], ['push 0', 'push 0', 'push ebx', 'mov ecx, esi'])
        self.assertEqual(unbreak[-4:], ['mov eax, ebp', 'pop ebp', 'pop ebx', 'ret'])
        self.assertLess(code.index(f'call {look["save"]}'), code.index(f'call {look["unbreak"]}'))
        self.assertLess(code.index(f'call {look["unbreak"]}'), at)
        # ... and every think while dressed, rebuilding only when a slot was broken meanwhile
        again = code.index(f'call {look["unbreak"]}', at)
        self.assertEqual(code[again + 1:again + 5][0], 'test eax, eax')
        self.assertEqual(code[again + 3:again + 5], ['mov ecx, esi', f'call {k["rebuild"]:#x}'])

    def test_flamebreath_drives_the_miri_skill_dialog_on_the_client(self):
        image, report = self.plan('client.dll')
        k = routing.FLAMEBREATH['client.dll']
        flame = report['class_conditions']['flamebreath']
        tick = int(flame['tick'], 16)
        code = self.text_at(image, tick, 0x300)
        self.assertEqual(code[3:6], ['xor ebx, ebx', f'test byte ptr [esi + {k["type"]:#x}], 1', 'setne bl'])
        # the dialog shows outside town and in the game (not the character selection, M8m) once Flamebreath
        # is learned (m_gaugeType bit 1, M8c)
        town = code.index('xor eax, 1')
        self.assertEqual(code[town + 1], 'test eax, eax')
        out_of_game = int(code[town + 3].split()[1], 16)
        game = self.text_at(image, out_of_game, 0x20)
        self.assertEqual(game[0], f"call {routing.CHAIN['client.dll']['game_state']:#x}")
        self.assertIn(f'call dword ptr [edx + {routing.FLAMEBREATH_OUT_OF_GAME_PREDICATE:#x}]', game)
        shown = code.index('xor eax, 1', town + 1)
        self.assertEqual(code[shown + 1:shown + 4][0], f'test byte ptr [esi + {k["type"]:#x}], 2')
        self.assertEqual(code[shown + 3], 'xor eax, eax')
        self.assert_miri_conditions(code, k, flame)
        for va in (k['local_player'], k['ui'], int(report['class_conditions']['chain']['in_town'], 16)):
            self.assertIn(f'call {va:#x}', code)
        self.assertIn(f'call dword ptr [edx + {k["ui_show"]:#x}]', code)
        self.assertIn(f'call dword ptr [edx + {k["ui_invoke"]:#x}]', code)
        strings = [routing.read_string(image, int(x.split()[1], 16)) for x in code if x.startswith('push 0x') and int(x.split()[1], 16) > 0x10000]
        self.assertEqual(strings, [routing.FLAMEBREATH_DIALOG, routing.FLAMEBREATH_DIALOG + '.SetGaugeLevel'])
        # SetGaugeLevel(level, isDagonKnight): two arguments, a number and a bool
        for line in ('mov dword ptr [esp], 3', 'mov dword ptr [esp + 0x20], 2', 'mov byte ptr [esp + 0x28], bl', 'push 2'):
            self.assertIn(line, code)
        # the visibility starts unknown and is sent again every FLAMEBREATH_RESEND thinks
        self.assertEqual(struct.unpack_from('<i', image.data, image.offset(int(flame['shown'], 16)))[0], -1)
        self.assertTrue(any(x.startswith('dec dword ptr [') for x in code))
        self.assertTrue(any(x.endswith(f', {routing.FLAMEBREATH_RESEND:#x}') and x.startswith('mov dword ptr [') for x in code))
        self.assertEqual(code[-3:], ['pop esi', 'pop ebx', 'ret'])
        # the Miri's think runs it before the chain tick
        body = int(report['class_conditions']['classes'][11], 16)
        think = self.text_at(image, body, 0x80)
        self.assertLess(think.index(f'call {tick:#x}'), think.index(f'call {report["class_conditions"]["chain"]["tick"]}'))

    def test_miri_think_keeps_the_draker_chain(self):
        image, report = self.plan('client.dll')
        think = routing.CLASS_CONDITIONS['client.dll'][0]
        entity = routing.ENTITY_SLOTS['client.dll'][0]
        original = Image(source('client.dll'))
        base = self.entry(original, routing.vtable(original, entity), think)
        stub = self.entry(image, routing.vtable(image, entity), think)
        chain = report['class_conditions']['chain']
        body, tick = int(chain['think'], 16), int(chain['tick'], 16)

        def text(va, size):
            return [f'{x.mnemonic} {x.op_str}'.strip() for x in itertools.takewhile(
                lambda x: x.mnemonic != 'int3', self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + size]), va))]
        head = text(stub, 48)
        # Delia (10) keeps her conditions body; the Miri (11) gets the chain think; the rest the base.
        self.assertEqual(head[4:7], ['cmp eax, 0xb', head[5], f'jmp {body:#x}'])
        think_body = text(body, 0x80)
        think_body = think_body[:think_body.index('ret') + 1]
        self.assertEqual(think_body[:3], ['push esi', 'mov esi, ecx', f'call {base:#x}'])
        self.assertEqual(think_body[-4:], ['mov ecx, esi', f'call {tick:#x}', 'pop esi', 'ret'])
        k = routing.CHAIN['client.dll']
        code = text(tick, 0x500)
        self.assertEqual(code[-1], 'ret')
        self.assertIn(f'lea ecx, [esi + {k["active_weapon"]:#x}]', code)
        # Sweep (player handle), active weapon, cable, arm chain.
        self.assertEqual(code.count(f'call {k["handle_get"]:#x}'), 4)
        drop = int(chain['drop'], 16)
        self.assertEqual(code.count(f'call {drop:#x}'), 4)
        dropped = text(drop, 0x60)
        self.assertEqual(dropped.count(f'call {k["remove"]:#x}'), 2)
        self.assertEqual([c for c in dropped if c.startswith('lea ecx')], ['lea ecx, [edi + 8]', 'lea ecx, [edi + 0x10]'])
        self.assertEqual(dropped[-1], 'ret')
        self.assertIn(f'call dword ptr [eax + {k["lookup_attachment"]:#x}]', code)
        # A point counts only above 0 (-1: model not loaded, and then the weapon is tried again).
        self.assertEqual(sum(c.startswith('jg ') for c in code), 1 + len(routing.CHAIN_PLAYER_ATTACHMENTS))
        self.assertIn('mov dword ptr [edi + 4], 0', code)
        create = len(code) - 1 - code[::-1].index(f'call {k["create"]:#x}')  # the battle cable (the town one comes first)
        # Create(weapon, player, chain_01, hand, width, material, segments, flags, slack, length, 0, 0)
        pushes = code[create - 12:create]
        self.assertEqual(pushes[-4:], ['push eax', 'push ebx', 'push esi', 'push ebp'])
        self.assertEqual(pushes[:2], ['push 0', 'push 0'])
        rope = routing.CHAIN_ROPE
        floats = [struct.unpack('<f', struct.pack('<I', int(p.split()[1], 16)))[0] for p in (pushes[2], pushes[3], pushes[7])]
        self.assertEqual([round(f, 3) for f in floats], [rope['length'], rope['slack'], rope['width']])
        self.assertEqual(pushes[4:6], [f'push {rope["flags"]}', f'push {rope["segments"]:#x}'])
        material = int(pushes[6].split()[1], 16)
        self.assertEqual(routing.read_string(image, material), rope['material'])
        self.assertEqual(code[create + 1:create + 3], ['add esp, 0x30', 'test eax, eax'])
        self.assertEqual(code.count(f'call {k["handle_set"]:#x}'), 2)
        # The arm chain: new C_BaseAnimating, InitializeAsClientEntity(model, 0), FollowEntity(player, 1).
        arm = code.index(f'push {k["animating_size"]:#x}')
        self.assertEqual(code[arm - 2:arm], [f'call {k["precache_model"]:#x}', 'add esp, 4'])
        self.assertEqual(routing.read_string(image, int(code[arm - 3].split()[1], 16)), routing.CHAIN_ARM_MODEL)
        self.assertEqual(code[arm + 1], f'call {k["new"]:#x}')
        self.assertIn(f'call {k["animating"]:#x}', code[arm:])
        init = code.index(f'call dword ptr [eax + {k["initialize"]:#x}]')
        self.assertEqual(routing.read_string(image, int(code[init - 2].split()[1], 16)), routing.CHAIN_ARM_MODEL)
        self.assertEqual(code[init - 3], 'push 0')
        follow = code.index(f'call {k["follow"]:#x}')
        self.assertEqual(code[follow - 3:follow - 1], ['push 1', 'push esi'])
        names = [routing.read_string(image, int(c.split()[1], 16)) for c in code if c.startswith('push 0x')]
        self.assertEqual([n for n in names if n and ('chain' in n.lower() or n.startswith('anim_'))],
                         [routing.CHAIN_WEAPON_ATTACHMENT, routing.CHAIN_TOWN_ATTACHMENT, rope['material'],
                          *routing.CHAIN_PLAYER_ATTACHMENTS, rope['material'], routing.CHAIN_ARM_MODEL, routing.CHAIN_ARM_MODEL])
        self.assertEqual(chain['classes'], [11])

    def test_the_draker_chain_uses_the_weapon_cable_in_town(self):
        image, report = self.plan('client.dll')
        chain = report['class_conditions']['chain']
        k = routing.CHAIN['client.dll']
        town, tick = int(chain['in_town'], 16), int(chain['tick'], 16)
        ins = [f'{x.mnemonic} {x.op_str}'.strip() for x in itertools.takewhile(lambda x: x.mnemonic != 'int3', self.md.disasm(
            bytes(image.data[image.offset(town):image.offset(town) + 0x40]), town))]
        self.assertEqual(ins[0], f'call {k["game_state"]:#x}')
        self.assertIn(f'call dword ptr [edx + {k["in_town_predicate"]:#x}]', ins)
        self.assertEqual(ins[-2:], ['movzx eax, al', 'ret'])
        code = [f'{x.mnemonic} {x.op_str}'.strip() for x in itertools.takewhile(
            lambda x: x.mnemonic != 'int3', self.md.disasm(bytes(image.data[image.offset(tick):image.offset(tick) + 0x500]), tick))]
        creates = [i for i, c in enumerate(code) if c == f'call {k["create"]:#x}']
        self.assertEqual(len(creates), 2)
        first = code[creates[0] - 12:creates[0]]
        self.assertEqual(first[-4:], ['push eax', 'push ebx', 'push ebp', 'push ebp'])
        self.assertEqual(first[5], f'push {routing.CHAIN_TOWN_ROPE["segments"]:#x}')
        slack = struct.unpack('<f', struct.pack('<I', int(first[3].split()[1], 16)))[0]
        self.assertAlmostEqual(slack, routing.CHAIN_TOWN_ROPE['slack'], places=5)
        self.assertIn(f'call {town:#x}', code[:creates[0]])
        self.assertEqual(routing.read_string(image, int(code[code.index(f'call {town:#x}') + 5].split()[1], 16)),
                         routing.CHAIN_TOWN_ATTACHMENT)

    def test_the_draker_chain_follows_the_weapon_visibility(self):
        image, report = self.plan('client.dll')
        chain = report['class_conditions']['chain']
        k = routing.CHAIN['client.dll']
        tick, drop = int(chain['tick'], 16), int(chain['drop'], 16)
        code = [f'{x.mnemonic} {x.op_str}'.strip() for x in itertools.takewhile(
            lambda x: x.mnemonic != 'int3', self.md.disasm(bytes(image.data[image.offset(tick):image.offset(tick) + 0x500]), tick))]
        # right after the active weapon: not drawn -> drop the pair and forget the weapon
        at = code.index('mov ebp, eax')
        self.assertEqual(code[at + 1:at + 6], ['test ebp, ebp', code[at + 2], 'lea ecx, [ebp + 4]', 'mov eax, dword ptr [ecx]',
                                               f'call dword ptr [eax + {k["should_draw"]:#x}]'])
        self.assertEqual(code[at + 6], 'test al, al')
        self.assertEqual(code[at + 8:at + 11], [f'call {drop:#x}', 'mov dword ptr [edi + 4], 0', 'mov dword ptr [edi + 0xc], 0'])
        self.assertNotIn(f'call {k["add_effects"]:#x}', code)
        self.assertEqual(code[-5:], ['pop ebp', 'pop edi', 'pop esi', 'pop ebx', 'ret'])
        # The Draker's entity (C_WeaponGreatSword): its renderable ShouldDraw is false while the owner is in
        # the hot spring (+0x126e), then C_BaseCombatWeapon's, false under EF_NODRAW.
        should_draw = struct.unpack_from('<I', image.data, image.offset(0x38C02F74 + k['should_draw']))[0]
        self.assertEqual(should_draw, 0x3881F640)
        body = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(should_draw):image.offset(should_draw) + 0x30]), should_draw)]
        self.assertIn('cmp byte ptr [eax + 0x126e], 0', body)
        self.assertIn('jmp 0x38051380', body)

    @unittest.skipUnless(any(LAB.glob('engine.dll.*.pre-classflags.bak')), 'needs the engine.dll backup')
    def test_town_states_are_the_engines_own(self):
        engine = Image(next(LAB.glob('engine.dll.*.pre-classflags.bak')).read_bytes())
        # HeroesGameStateManager (GameStateManager001; vtable stored by the static initialiser).
        vtable = 0x4273F90C
        predicate = struct.unpack_from('<I', engine.data, engine.offset(vtable + routing.CHAIN['client.dll']['in_town_predicate']))[0]
        code = list(self.md.disasm(bytes(engine.data[engine.offset(predicate):engine.offset(predicate) + 0x80]), predicate))
        body = list(itertools.takewhile(lambda x: f'{x.mnemonic} {x.op_str}' != 'xor eax, eax', code))
        states = tuple(sorted(int(x.op_str.split(', ')[1], 16) for x in body if x.mnemonic == 'cmp' and x.op_str.startswith('eax, ')))
        self.assertEqual(states, routing.CHAIN_TOWN_STATES)
        self.assertIn('mov edx, dword ptr [eax + 8]', [f'{x.mnemonic} {x.op_str}' for x in body])  # the state getter
        # and the out-of-game predicate the Flamebreath HUD asks (character selection 5, M8m)
        predicate = struct.unpack_from('<I', engine.data, engine.offset(vtable + routing.FLAMEBREATH_OUT_OF_GAME_PREDICATE))[0]
        code = list(self.md.disasm(bytes(engine.data[engine.offset(predicate):engine.offset(predicate) + 0x40]), predicate))
        body = list(itertools.takewhile(lambda x: f'{x.mnemonic} {x.op_str}' != 'xor eax, eax', code))
        states = tuple(sorted(int(x.op_str.split(', ')[1], 0) for x in body if x.mnemonic == 'cmp' and x.op_str.startswith('eax, ')))
        self.assertEqual(states, routing.FLAMEBREATH_OUT_OF_GAME_STATES)

    def test_delia_effects_register_types_commands_and_hooks(self):
        image, report = self.plan('server.dll')
        k = routing.DELIA_EFFECTS['server.dll']
        effects = report['delia_effects']

        def text(va, size):
            return [f'{x.mnemonic} {x.op_str}'.strip() for x in itertools.takewhile(
                lambda x: x.mnemonic != 'int3', self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + size]), va))]
        hook = next(self.md.disasm(bytes(image.data[image.offset(k['hook']):image.offset(k['hook']) + 5]), k['hook']))
        self.assertEqual(f'{hook.mnemonic} {hook.op_str}', f'jmp {effects["register"]}')
        register = text(int(effects['register'], 16), 0xa0)
        self.assertEqual(sum(t == f'call {k["register"]:#x}' for t in register), 6)  # five Delia types + dragonknight_transform
        names = [routing.read_string(image, int(t.split()[1], 16)) for t in register if t.startswith('push 0x')]
        for name in ('stamina_adder_on_attack_time', 'delia_restore_health', 'skill_delia_strong_attack',
                     'damage_modify_to_action', 'restore_equipment_def', routing.DRAGON_KNIGHT_TYPE):
            self.assertIn(name, names)
        for name, factory in effects['factories'].items():
            body = text(int(factory, 16), 0x40)
            self.assertIn(f'call {k["base_ctor"]:#x}', body)
            vt = int(next(t for t in body if t.startswith('mov dword ptr [esi], ')).split(', ')[1], 16)
            slots = [self.entry(image, vt, i) for i in range(7)]
            self.assertEqual(slots[0], k['dtor'])
            relocs = routing.relocations(image)
            self.assertTrue(all(vt + 4 * i in relocs for i in range(7)), name)
        head = next(self.md.disasm(bytes(image.data[image.offset(k['events']):image.offset(k['events']) + 5]), k['events']))
        self.assertEqual(f'{head.mnemonic} {head.op_str}', f'jmp {effects["events"]}')
        events = text(int(effects['events'], 16), 0x300)
        self.assertIn(f'jmp {k["events"] + len(routing.EVENTS_HEAD):#x}', events)
        self.assertEqual(sum(t == f'call {k["strncmp"]:#x}' for t in events), 6)  # 4 + PURGE_ALL_ARMOR + USE_DRAGON_ENERGY
        commands = [routing.read_string(image, int(t.split()[1], 16)) for t in events if t.startswith('push 0x')]
        self.assertIn('PURGE_ALL_ARMOR', commands)
        # PURGE_ALL_ARMOR: slots 4-8 with armour get HP 0 and the broken state without notify
        # (the notify path rebuilds the costume model)
        at = events.index('mov esi, 4')
        worn = k['clothes'] + k['worn_part']
        self.assertEqual(events[at + 1:at + 12], [
            'mov ecx, dword ptr [edi + 0x148c]', 'mov ecx, dword ptr [ecx + 4]', 'push esi', f'call {k["armor_none"]:#x}',
            'test al, al', events[at + 6], 'mov ecx, dword ptr [edi + 0x148c]', 'mov ecx, dword ptr [ecx + 4]', 'push 0',
            'push esi', f'call {k["armor_hp_set"]:#x}'])
        self.assertTrue(events[at + 6].startswith('jne '))
        # the worn part leaves the model: kept (+1) in the entry, network change, then -1
        kept = routing.DELIA_KEPT_PART
        self.assertEqual(events[at + 12], f'cmp dword ptr [edi + esi*4 + {worn:#x}], -1')
        self.assertEqual(events[at + 14:at + 23], [
            f'mov eax, dword ptr [edi + esi*4 + {worn:#x}]', 'inc eax', f'mov dword ptr [ebx + esi*4 + {kept:#x}], eax',
            'lea ecx, [edi + 0x156c]', f'lea edx, [edi + esi*4 + {worn:#x}]', 'push edx', 'mov eax, dword ptr [ecx]',
            'call dword ptr [eax + 4]', f'mov dword ptr [edi + esi*4 + {worn:#x}], 0xffffffff'])
        self.assertEqual(events[at + 23:at + 28], ['push 0', 'push 1', 'push esi', 'mov ecx, edi',
                                                   f'call {k["armor_state"]:#x}'])
        self.assertTrue(events[at + 28].startswith('jmp '))
        # no armour on the slot: with the armour system off (the ship) only the look is hidden
        self.assertEqual(events[at + 29:at + 32], [f'mov ecx, dword ptr [{k["game_state"]:#x}]',
                                                   f'call {k["armor_on"]:#x}', 'test al, al'])
        self.assertTrue(events[at + 32].startswith('jne '))
        self.assertEqual(events[at + 33], f'cmp dword ptr [edi + esi*4 + {worn:#x}], -1')
        self.assertEqual(events[at + 44:at + 46], ['inc esi', 'cmp esi, 9'])
        self.assertEqual(text(0x40814620, 0x10)[2:4], [f'mov ecx, dword ptr [{k["game_state"]:#x}]',
                                                      f'call {k["armor_on"]:#x}'])
        self.assertEqual(events[at - 3:at - 1], ['mov ecx, edi', events[at - 2]])
        self.assertEqual(events[at - 1], 'mov ebx, eax')
        # the costume object: +0x94 is its worn part per slot (0x408154b0 reads it)
        self.assertEqual(text(0x408154B0, 0x14)[3], 'mov eax, dword ptr [ecx + eax*4 + 0x94]')
        self.assertIn(f'call {k["armor_update"]:#x}', events)
        self.assertNotIn('call 0x40530ce0', events)
        self.assertNotIn(f'call {k["costume"]:#x}', events)
        at = events.index(f'call {k["armor_update"]:#x}')
        self.assertEqual(events[at + 1], 'mov byte ptr [ebx + 0x18], 1')
        self.assertEqual(events[at - 3:at - 1], ['lea ecx, [edi + 0x156c]', f'call {k["costume_parts"]:#x}'])
        # a repair (armour state with broken 0) puts a kept part back and asks for a rebuild
        head = next(self.md.disasm(bytes(image.data[image.offset(k['armor_state']):image.offset(k['armor_state']) + 5]),
                                   k['armor_state']))
        self.assertEqual(f'{head.mnemonic} {head.op_str}', f'jmp {effects["restore"]}')
        restore = text(int(effects['restore'], 16), 0xa0)
        self.assertEqual(restore[0], 'cmp byte ptr [esp + 8], 0')
        self.assertIn(f'mov edi, dword ptr [ebx + esi*4 + {kept:#x}]', restore)
        self.assertIn(f'mov dword ptr [ebx + esi*4 + {kept:#x}], 0', restore)
        self.assertIn(f'cmp dword ptr [ecx + esi*4 + {worn:#x}], -1', restore)
        self.assertIn(f'mov dword ptr [ecx + esi*4 + {worn:#x}], edi', restore)
        self.assertIn('mov byte ptr [ebx + 0x18], 1', restore)
        self.assertEqual(restore[-4:-1], ['mov eax, dword ptr [esp + 8]', 'push esi', 'mov esi, ecx'])
        self.assertEqual(restore[-1], f'jmp {k["armor_state"] + 7:#x}')
        # the player's repair: with the armour system off the kept parts come back (look only)
        head = next(self.md.disasm(bytes(image.data[image.offset(k['repair']):image.offset(k['repair']) + 5]), k['repair']))
        self.assertEqual(f'{head.mnemonic} {head.op_str}', f'jmp {effects["repair"]}')
        repair = text(int(effects['repair'], 16), 0xc0)
        self.assertIn(f'call {k["armor_on"]:#x}', repair)
        self.assertIn(f'mov dword ptr [ecx + esi*4 + {worn:#x}], edi', repair)
        self.assertIn('mov byte ptr [ebx + 0x18], 1', repair)
        at = repair.index(f'call {k["costume_parts"]:#x}')
        self.assertEqual(repair[at - 2:at], ['push ecx', 'lea ecx, [ecx + 0x156c]'])
        self.assertEqual(repair[at + 1], 'pop ecx')
        self.assertEqual(repair[-3:], ['fld dword ptr [esp + 4]', 'push ecx', f'jmp {k["repair"] + 5:#x}'])
        relocs = routing.relocations(image)
        at = next(x for x in self.md.disasm(bytes(image.data[image.offset(int(effects['repair'], 16)):
                                                          image.offset(int(effects['repair'], 16)) + 0x40]),
                                            int(effects['repair'], 16)) if x.mnemonic == 'mov' and 'ecx, dword ptr [0x' in
                  f'{x.mnemonic} {x.op_str}')
        self.assertIn(at.address + 2, relocs)
        # the think rebuilds the costume once the animation events are done
        tick = text(int(effects['tick'], 16), 0x60)
        at = tick.index('cmp byte ptr [esi + 0x18], 0')
        self.assertEqual(tick[at + 2:at + 5], ['mov byte ptr [esi + 0x18], 0', 'mov ecx, edi', f'call {k["costume"]:#x}'])
        state = text(k['armor_state'], 0x30)
        self.assertIn('call 0x405465d0', state)  # the rebuild, skipped when the third argument is 0
        self.assertIn('cmp byte ptr [esp + 0x10], 0', state)
        entity = routing.ENTITY_SLOTS['server.dll'][0]
        stub = self.entry(image, routing.vtable(image, entity), k['hit_slot'])
        head = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(stub):image.offset(stub) + 32]), stub)][:4]
        self.assertEqual(head[3], f'jmp {effects["on_hit"]}')
        think = text(int(report['class_conditions']['think'], 16), 0x40)
        self.assertIn(f'call {effects["tick"]}', think)
        damage = text(int(report['guard']['damage'][routing.DELIA], 16), 0xc0)
        self.assertIn(f'call {effects["forfeit"]}', damage)

    def test_item_mask_carries_bit_ten(self):
        image, report = self.plan('client.dll')
        va, old = routing.ITEM_MASK['client.dll']
        stub = int(report['item_mask'].split(' -> ')[1], 16)
        head = next(self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + 5]), va))
        self.assertEqual(f'{head.mnemonic} {head.op_str}', f'jmp {stub:#x}')
        text = [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[image.offset(stub):image.offset(stub) + 0x20]), stub)]
        self.assertIn(f'cmp byte ptr [ecx + {routing.DELIA_FLAG:#x}], 0', text)
        self.assertIn('add eax, 0x400', text)

    def test_immediately_frame_key_is_frame_zero(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            va, strcmp = routing.FRAME_KEYS[name]
            stub = int(report['frame_keys'].split(' -> ')[1], 16)
            head = next(self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + 5]), va))
            self.assertEqual(f'{head.mnemonic} {head.op_str}', f'jmp {stub:#x}')
            code = list(self.md.disasm(bytes(image.data[image.offset(stub):image.offset(stub) + 0x30]), stub))
            key = int(code[0].op_str, 16)
            self.assertEqual(routing.read_string(image, key), '$immediately$')
            text = [f'{x.mnemonic} {x.op_str}' for x in code]
            self.assertIn(f'call {strcmp:#x}', text)
            self.assertIn('xor esi, esi', text)
            self.assertIn(f'jmp {va + routing.FRAME_KEY_DONE:#x}', text)
            self.assertIn('mov ecx, dword ptr [esp + 0xa0]', text)
            self.assertIn(f'jmp {va + 7:#x}', text)

    def test_item_copy_carries_delia_flag(self):
        image, report = self.plan('client.dll')
        va, _, new = routing.ITEM_COPY['client.dll']
        code = self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + len(new)]), va)
        self.assertEqual([f'{x.mnemonic} {x.op_str}'.strip() for x in code],
                         ['mov ecx, dword ptr [edi + 0x1cc]', 'nop', 'mov dword ptr [esi + 0x1cc], ecx'])

    def test_extra_classes_must_be_contiguous(self):
        miri = routing.ExtraClass(12, 'miri', 'hagie', 'female', 'x.fig', (1.0, 1.0), 3)
        with self.assertRaises(routing.PreparationError):
            routing.check_classes(routing.EXTRA_CLASSES + (miri,))

    def code(self, image, va, size=0x400):
        return list(self.md.disasm(bytes(image.data[image.offset(va):image.offset(va) + size]), va))

    def strings(self, image, code):
        return [routing.read_string(image, int(v, 16)) for x in code for v in re.findall(r'0x[0-9a-f]{8}', x.op_str)]

    def test_creation_grid_client_runs_the_na_v3_flow(self):
        image, report = self.plan('client.dll')
        k, grid = routing.CREATION_GRID['client.dll'], report['creation_grid']
        # Both dialog handlers are registered at UI start-up, before the FeatureMatrix arrives.
        self.assertEqual([x.mnemonic for x in self.code(image, k['register_test'][0], 2)], ['nop', 'nop'])
        register = self.code(image, int(grid['register'].split('-> ')[1], 16), 25)
        self.assertEqual(f'{register[-1].mnemonic} {register[-1].op_str}', f'jmp {k["register_v2"]:#x}')
        self.assertEqual(register[-2].mnemonic, 'call')
        self.assertEqual(self.code(image, k['register_failed'][0], 6)[0].op_str, hex(k['register_v2']))
        operand = lambda site: routing.read_string(image, self.entry(image, site[0] + 1, 0))
        self.assertEqual(operand(k['map_operand']), 'changemap lobby_beautyshop_change')
        self.assertEqual(operand(k['start_camera']),
                         'gameui_hide;cc_minimap_hide;npc_character_create;force_start_touch trigger_cam_midview')
        self.assertEqual(operand(k['start_invoke']), 'NewCharacterDialogS3.OnReadyCreation')
        self.assertNotIn('leave_command', k)
        # The handler answers OnStartCreation and every Select<Class>, Delia included, then falls
        # back to the original GameStart/Back body.
        stub = int(grid['handler'].split('-> ')[1], 16)
        self.assertEqual(f'{self.code(image, k["handler"][0], 5)[0].op_str}', hex(stub))
        handler = self.code(image, stub, 0x600)
        names = self.strings(image, handler)
        for i, key in routing.creation_names():
            self.assertIn(f'Select{key.capitalize()}', names)
            self.assertIn(f'npc_character_create_select {i}', names)
        self.assertNotIn('NewCharacterDialogS3.OnReadyCreation', names)  # the map-ready slot sends it
        self.assertIn(f'jmp {k["handler_rest"]:#x}', [f'{x.mnemonic} {x.op_str}' for x in handler])
        # GameStart: state 11 with the grid, the prologue (8) without it.
        transition = self.code(image, int(grid['transition'].split('-> ')[1], 16), 0x30)
        self.assertEqual([x.op_str for x in transition if x.mnemonic == 'mov' and x.op_str.startswith('eax, 0x')
                          or x.op_str in ('eax, 8',)], ['eax, 8', f'eax, {routing.CREATION_STATE:#x}'])
        enter = self.code(image, int(grid['enter'].split('-> ')[1], 16), 0xa0)
        self.assertIn('changemap lobby_beautyshop_body', self.strings(image, enter))
        self.assertIn(f'call {k["player_class"]:#x}', [f'{x.mnemonic} {x.op_str}' for x in enter])
        # Customization Back: one more transition (CharacterCreationState -> grid) in the copied table.
        old, new = grid['transitions'].split(' -> ')
        count = int(old.split('[')[1][:-1])
        copy = int(new.split('[')[0], 16)
        self.assertEqual(self.entry(image, k['transitions'][2] + 1, 0), copy)
        self.assertEqual(self.entry(image, k['transitions'][0] + 1, 0), count + 1)
        state, name, handler = (self.entry(image, copy + 12 * count, i) for i in range(3))
        self.assertEqual((state, routing.read_string(image, name)), (routing.CREATION_STATE, 'CharacterCreation_Back'))
        self.assertIn(f'mov eax, {k["grid_state"]}', [f'{x.mnemonic} {x.op_str}' for x in self.code(image, handler, 0x20)])
        dialog = self.code(image, int(grid['dialog'].split('-> ')[1], 16), 0x60)
        self.assertIn('CharacterCreation_Back', self.strings(image, dialog))
        ops = [f'{x.mnemonic} {x.op_str}' for x in dialog]
        back_to = ops.index(f'jmp {k["dialog_rest"]:#x}')
        self.assertEqual(ops[back_to - 1], 'mov ecx, esi')  # the original's `mov esi, ecx` follows
        self.assertNotIn('filled', grid)
        # After Create, the grid flow changes to the inn before Tieve's dialogue.
        inn = k['inn_vtable']
        enter = self.code(image, self.entry(image, inn, 1), 0x40)
        self.assertIn('scaleform_fade_out 1.5;changemap create_character', self.strings(image, enter))
        ready = [f'{x.mnemonic} {x.op_str}' for x in self.code(image, self.entry(image, inn, 4), 0x30)]
        self.assertIn('jmp 0x38526620', ready)
        # The inn marks the prologue (Go to town's prologue branch); the customization does not.
        at = ready.index(f'call {k["set_prologue"]:#x}')
        self.assertEqual(ready[at - 3], 'push 1')
        enter = [f'{x.mnemonic} {x.op_str}' for x in self.code(image, int(grid['enter'].split('-> ')[1], 16), 0x80)]
        self.assertNotIn(f'call {k["set_prologue"]:#x}', enter)
        self.assertNotIn('to_town', grid)
        # Customization open: movement bits cleared, emotion switched at once, flag cleared on leave.
        ops = [f'{x.mnemonic} {x.op_str}' for x in self.code(image, int(grid['input'].split('-> ')[1], 16), 0x40)]
        self.assertIn('and dword ptr [edi + 0x28], 0xfffff9e7', ops)
        self.assertIn(f'jmp {k["input_rest"]:#x}', ops)
        ops = [f'{x.mnemonic} {x.op_str}' for x in self.code(image, int(grid['emotion'].split('-> ')[1], 16), 0xa0)]
        for target in ('request', 'merge', 'kv_delete', 'set_state'):
            self.assertIn(f'call {k[target]:#x}', ops)
        ops = [f'{x.mnemonic} {x.op_str}' for x in self.code(image, int(grid['leave'].split('-> ')[1], 16), 0x14)]
        self.assertIn(f'jmp {k["leave"][0] + 6:#x}', ops)

    def test_creation_grid_server_registers_the_scene_commands(self):
        image, report = self.plan('server.dll')
        k, grid = routing.CREATION_GRID['server.dll'], report['creation_grid']
        stub = int(grid['init'].split('-> ')[1], 16)
        init = self.code(image, stub, 0x50)
        self.assertEqual([int(x.op_str, 16) for x in init if x.mnemonic == 'call'], [k['ctor'], k['ctor']])
        # ConCommand(name, callback, help = name, ...) for each command, in order.
        self.assertEqual([s for s in self.strings(image, init) if s],
                         ['npc_character_create'] * 2 + ['npc_character_create_select'] * 2)
        for va, _ in k['activity']:
            self.assertEqual(routing.read_string(image, self.entry(image, va + 1, 0)), 'ACT_CHARACTER_CREATION_SELECTED_S3')
        choose = self.code(image, int(grid['npc_character_create_select'], 16), 0x800)
        names = self.strings(image, choose)
        for _, key in routing.creation_names():
            self.assertIn(f'npc_{key}', names)
        helpers = {int(x.op_str, 16) for x in choose if x.mnemonic == 'call' and x.op_str.startswith('0x')}
        calls = {f'{x.mnemonic} {x.op_str}' for va in helpers for x in self.code(image, va, 0x30)}
        self.assertIn(f'call dword ptr [eax + {k["teleport"]:#x}]', calls)
        self.assertIn(f'call {k["find"]:#x}', calls)

    def test_every_new_pointer_is_relocated(self):
        for name in ('client.dll', 'server.dll'):
            image, report = self.plan(name)
            relocs = routing.relocations(image)
            section = int(report['section']['va'], 16)
            inside = [va for va in relocs if va >= section]
            self.assertEqual(len(inside), report['section']['pointers'])


if __name__ == '__main__':
    unittest.main()
