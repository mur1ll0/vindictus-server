import pathlib
import struct
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent / '.deps'))
import capstone  # noqa: E402

import patch_town_routing as tr  # noqa: E402
from patch_class_routing import relocations  # noqa: E402
from patch_class_table import Image  # noqa: E402
from prepare_lab_client import PreparationError  # noqa: E402

LAB = pathlib.Path(__file__).resolve().parents[2] / '.cache/play-client/bin'


def source() -> bytes:
    backups = sorted(LAB.glob('client.dll.*.pre-towns.bak'))
    return (backups[0] if backups else LAB / 'client.dll').read_bytes()


class LayoutTest(unittest.TestCase):
    def test_every_absolute_address_is_a_relocation(self):
        layout, edits, report = tr.build(0x39000000)
        body = bytes(layout.body)
        inside = [o for o in range(0, len(body) - 3) if 0x39000000 <= struct.unpack_from('<I', body, o)[0] < 0x39000000 + len(body)]
        self.assertTrue(set(inside) <= set(layout.pointers))  # no address of the section outside the list
        self.assertEqual(len(layout.pointers), 13)
        self.assertEqual(body[:6 + 27], b'berbe\0cc_enter_berbe_from_colhen\0')
        self.assertEqual([va for va, _, _ in edits], [tr.TOWN_CALL, tr.CALLBACK_FIELD, tr.ATEXIT_CALL, tr.REGION_CALL,
                                                      tr.BOARD_LISTS])
        self.assertEqual(report['regions'], {'berbe': 4})
        self.assertEqual(sorted(report['commands']), ['cc_enter_berbe_from_colhen'])


@unittest.skipUnless((LAB / 'client.dll').is_file(), 'needs the laboratory copy in .cache/play-client')
class LabCopyTest(unittest.TestCase):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    @classmethod
    def setUpClass(cls):
        cls.data = source()
        cls.patched, cls.report, cls.already = tr.plan(cls.data)

    def code(self, data, va, size):
        image = Image(data)
        o = image.offset(va)
        return [f'{i.mnemonic} {i.op_str}'.strip() for i in self.md.disasm(bytes(image.data[o:o + size]), va) if i.mnemonic != 'int3']

    def test_the_169_goes_to_malina_only(self):
        self.assertFalse(self.already)
        self.assertNotIn(b'cc_enter_berbe_from_colhen', self.data)
        self.assertEqual(self.code(self.data, 0x3852EF80, 0x15), ['push 1', f'push {tr.MORVAN:#x}', f'call {tr.SET_TOWN:#x}',
                                                                 'add esp, 8', 'mov eax, 0x11', 'ret'])
        self.assertEqual(self.code(self.data, 0x38AA6020, 0x29), [
            'push 0', 'push 0', f'push {tr.HELP:#x}', f'push {tr.MORVAN_CALLBACK:#x}', 'push 0x38b7dac4', 'mov ecx, 0x38e5e3a0',
            f'call {tr.CONSTRUCTOR:#x}', 'push 0x38ace7a0', f'call {tr.ATEXIT:#x}', 'pop ecx', 'ret'])
        self.assertIn(tr.CALLBACK_FIELD, relocations(Image(self.data)))  # the callback address moves with the image

    def test_the_ship_board_reads_the_new_town_as_colhen(self):
        # the 1.69 knows the town codes 0, 2 and 3 there; code 4 took Colhen's Season 2 list for every season
        self.assertEqual(self.code(self.data, tr.BOARD_LISTS, 8), ['mov eax, dword ptr [esp + 4]', 'test eax, eax',
                                                                  f'jne {tr.BOARD_OTHER:#x}'])
        self.assertEqual(self.code(self.data, tr.BOARD_COLHEN, 4), ['mov eax, dword ptr [esp + 8]'])
        self.assertEqual(self.code(self.data, tr.BOARD_OTHER, 3), ['cmp eax, 2'])
        stub = int(self.report['board_stub'], 16)
        self.assertEqual(self.code(self.patched, tr.BOARD_LISTS, 8), [f'jmp {stub:#x}', 'nop', 'nop', 'nop'])
        self.assertEqual(self.code(self.patched, stub, 0x1c), [
            'mov eax, dword ptr [esp + 4]', 'cmp eax, 4', f'jne {stub + 0xf:#x}', 'xor eax, eax', 'mov dword ptr [esp + 4], eax',
            'test eax, eax', f'jne {tr.BOARD_OTHER:#x}', f'jmp {tr.BOARD_COLHEN:#x}'])
        self.assertFalse(set(range(tr.BOARD_LISTS, tr.BOARD_LISTS + 8)) & set(relocations(Image(self.data))))

    def test_the_new_command_reuses_the_malina_transition(self):
        variable, town_stub = int(self.report['variable'], 16), int(self.report['town_stub'], 16)
        morvan_stub, init_stub = int(self.report['morvan_stub'], 16), int(self.report['init_stub'], 16)
        callback = int(self.report['commands']['cc_enter_berbe_from_colhen'], 16)
        section = int(self.report['section'], 16)
        image = Image(self.patched)
        o = image.offset(section)
        self.assertEqual(bytes(image.data[o:o + 33]), b'berbe\0cc_enter_berbe_from_colhen\0')
        self.assertEqual(self.code(self.patched, 0x3852EF80, 0x15)[2], f'call {town_stub:#x}')
        self.assertEqual(self.code(self.patched, town_stub, 0x1c), [
            f'mov eax, dword ptr [{variable:#x}]', 'test eax, eax', f'je {town_stub + 0x17:#x}', 'mov dword ptr [esp + 4], eax',
            f'mov dword ptr [{variable:#x}], 0', f'jmp {tr.SET_TOWN:#x}'])
        self.assertEqual(self.code(self.patched, morvan_stub, 15), [f'mov dword ptr [{variable:#x}], 0', f'jmp {tr.MORVAN_CALLBACK:#x}'])
        self.assertEqual(self.code(self.patched, callback, 15), [f'mov dword ptr [{variable:#x}], {section:#x}', f'jmp {tr.MORVAN_CALLBACK:#x}'])
        registration = self.code(self.patched, 0x38AA6020, 0x29)
        self.assertEqual(registration[3], f'push {morvan_stub:#x}')
        self.assertEqual(registration[8], f'call {init_stub:#x}')
        init = self.code(self.patched, init_stub, 0x22)
        self.assertEqual(init[:5], ['push 0', 'push 0', f'push {tr.HELP:#x}', f'push {callback:#x}', f'push {section + 6:#x}'])
        self.assertEqual(init[6:], [f'call {tr.CONSTRUCTOR:#x}', f'jmp {tr.ATEXIT:#x}'])
        self.assertEqual(struct.unpack_from('<I', image.data, image.offset(variable))[0], 0)  # null = Malina

    def test_the_town_gets_the_next_region_code_in_both_maps(self):
        # the 1.69 registers colhen 0, field1 1, rochest 2 and morvan 3; its last insert is the one routed
        self.assertEqual(self.code(self.data, 0x388A2C71, 10), [f'mov edi, {tr.MORVAN:#x}', 'mov esi, 3'])
        self.assertEqual(self.code(self.data, tr.REGION_CALL, 5), [f'call {tr.INSERT_CODE:#x}'])
        stub, section = int(self.report['region_stub'], 16), int(self.report['section'], 16)
        self.assertEqual(self.code(self.patched, tr.REGION_CALL, 5), [f'call {stub:#x}'])
        self.assertEqual(self.code(self.patched, stub, 0x48), [
            'push dword ptr [esp + 4]', f'call {tr.INSERT_CODE:#x}',
            'mov eax, dword ptr [esp + 4]', f'mov dword ptr [eax], {section:#x}', 'mov dword ptr [eax + 4], 4', 'push eax',
            f'mov ecx, {tr.NAME_MAP:#x}', f'call {tr.INSERT_NAME:#x}',
            'mov eax, dword ptr [esp + 4]', 'mov dword ptr [eax], 4', f'mov dword ptr [eax + 4], {section:#x}', 'push eax',
            f'mov ecx, {tr.CODE_MAP:#x}', f'call {tr.INSERT_CODE:#x}', 'ret 4'])

    def test_the_relocation_directory_keeps_every_entry_and_gains_the_new_ones(self):
        before, after = relocations(Image(self.data)), relocations(Image(self.patched))
        self.assertTrue(before <= after)
        section = int(self.report['section'], 16)
        self.assertEqual(len(after - before), self.report['pointers'])
        self.assertTrue(all(section <= va < section + 0x100 for va in after - before))

    def test_patched_copy_is_recognized_and_bad_input_refused(self):
        again, _, already = tr.plan(self.patched)
        self.assertTrue(already)
        self.assertEqual(again, self.patched)
        broken = bytearray(self.data)
        broken[Image(self.data).offset(tr.TOWN_CALL)] = 0x90
        with self.assertRaises(PreparationError):
            tr.plan(bytes(broken))
        tampered = bytearray(self.patched)
        tampered[Image(self.patched).offset(tr.ATEXIT_CALL) + 1] ^= 1
        with self.assertRaises(PreparationError):
            tr.plan(bytes(tampered))


if __name__ == '__main__':
    unittest.main()
