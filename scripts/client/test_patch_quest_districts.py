import pathlib
import struct
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent / '.deps'))
import capstone  # noqa: E402

import patch_quest_districts as qd  # noqa: E402
from patch_class_routing import relocations  # noqa: E402
from patch_class_table import Image  # noqa: E402
from prepare_lab_client import PreparationError  # noqa: E402

LAB = pathlib.Path(__file__).resolve().parents[2] / '.cache/play-client/bin'


def source() -> bytes:
    backups = sorted(LAB.glob('client.dll.*.pre-districts.bak'))
    return (backups[0] if backups else LAB / 'client.dll').read_bytes()


@unittest.skipUnless((LAB / 'client.dll').is_file(), 'needs the laboratory copy in .cache/play-client')
class LabCopyTest(unittest.TestCase):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    @classmethod
    def setUpClass(cls):
        cls.data = source()
        cls.patched, cls.report, cls.already = qd.plan(cls.data)

    def code(self, data, va):
        image = Image(data)
        o = image.offset(va)
        return [f'{i.mnemonic} {i.op_str}'.strip() for i in self.md.disasm(bytes(image.data[o:o + 16]), va)]

    def test_the_169_lists_only_regions_30_to_33_for_season_3(self):
        image = Image(self.data)
        for va, array in qd.SITES.items():
            self.assertEqual(self.code(self.data, va), ['mov edx, dword ptr [esp + 0xc]', 'mov dword ptr [edx], 4',
                                                        f'mov eax, {array:#x}', 'ret'])
            self.assertEqual(struct.unpack_from('<4i', image.data, image.offset(array)), (30, 31, 32, 33))
            self.assertIn(va + 11, relocations(image))  # the array address is relocated: no new block needed

    def test_both_sites_point_at_the_new_list(self):
        self.assertFalse(self.already)
        array = int(self.report['array'], 16)
        image = Image(self.patched)
        for va in qd.SITES:
            self.assertEqual(self.code(self.patched, va), ['mov edx, dword ptr [esp + 0xc]',
                                                           f'mov dword ptr [edx], {len(qd.DISTRICTS)}',
                                                           f'mov eax, {array:#x}', 'ret'])
        self.assertEqual(struct.unpack_from(f'<{len(qd.DISTRICTS)}i', image.data, image.offset(array)), qd.DISTRICTS)
        self.assertEqual(qd.DISTRICTS[:4], qd.ORIGINAL)
        self.assertIn(34, qd.DISTRICTS)
        self.assertIn(35, qd.DISTRICTS)
        self.assertIn(36, qd.DISTRICTS)
        self.assertIn(37, qd.DISTRICTS)
        self.assertIn(38, qd.DISTRICTS)

    def test_a_copy_with_the_older_list_ends_like_a_new_one(self):
        for older in qd.OLDER:
            before = qd.plan(self.data, older)[0]
            after, report, already = qd.plan(before)
            self.assertFalse(already)
            self.assertEqual(report['was'], list(older))
            self.assertEqual(after, self.patched)

    def test_patched_copy_is_recognized_and_bad_input_refused(self):
        again, _, already = qd.plan(self.patched)
        self.assertTrue(already)
        self.assertEqual(again, self.patched)
        broken = bytearray(self.data)
        broken[Image(self.data).offset(min(qd.SITES)) + 6] = 9
        with self.assertRaises(PreparationError):
            qd.plan(bytes(broken))


if __name__ == '__main__':
    unittest.main()
