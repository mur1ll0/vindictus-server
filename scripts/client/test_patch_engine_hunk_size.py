import pathlib
import struct
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent / '.deps'))
import capstone  # noqa: E402

import patch_engine_hunk_size as hunk  # noqa: E402
from patch_class_table import Image  # noqa: E402
from prepare_lab_client import PreparationError  # noqa: E402

LAB = pathlib.Path(__file__).resolve().parents[2] / '.cache/play-client/bin'


def source():
    backups = sorted(LAB.glob('engine.dll.*.pre-hunksize.bak'))
    return (backups[0] if backups else LAB / 'engine.dll').read_bytes()


class BytesTest(unittest.TestCase):
    def test_only_the_size_changes(self):
        self.assertEqual((hunk.ORIGINAL[0], hunk.PATCHED[0]), (0x68, 0x68))  # push imm32
        self.assertEqual(struct.unpack('<I', hunk.ORIGINAL[1:])[0], 48 * 1024 * 1024)
        self.assertEqual(struct.unpack('<I', hunk.PATCHED[1:])[0], 128 * 1024 * 1024)


@unittest.skipUnless((LAB / 'engine.dll').is_file(), 'needs the laboratory copy in .cache/play-client')
class LabCopyTest(unittest.TestCase):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    def disasm(self, data, va, length):
        image = Image(data)
        o = image.offset(va)
        return [f'{x.mnemonic} {x.op_str}' for x in self.md.disasm(bytes(image.data[o:o + length]), va)]

    def test_the_site_is_the_hunk_initialization(self):
        code = self.disasm(source(), 0x421ebf10, 0x1b)
        self.assertEqual(code, ['push 0x10', 'push 0x280000', 'push 0x8000', 'push 0x3000000',
                                f'mov ecx, {hunk.HUNK:#x}', 'call 0x42445f30'])
        # the allocator of 'lighting data' uses the same stack
        self.assertEqual(self.disasm(source(), 0x421ebe40, 0x11)[2:4], ['push eax', f'mov ecx, {hunk.HUNK:#x}'])

    def test_patched_reserves_128_mb_and_is_idempotent(self):
        data, already = hunk.plan(source())
        self.assertFalse(already)
        self.assertEqual(self.disasm(data, hunk.SITE, 5), ['push 0x8000000'])
        again, already = hunk.plan(data)
        self.assertTrue(already)
        self.assertEqual(again, data)
        self.assertEqual(len([i for i, (a, b) in enumerate(zip(source(), data)) if a != b]), 1)

    def test_unknown_bytes_are_refused(self):
        for at in (hunk.SITE + 4, hunk.SITE + 5):
            image = Image(source())
            image.data[image.offset(at)] ^= 0x55
            with self.assertRaises(PreparationError):
                hunk.plan(bytes(image.data))


if __name__ == '__main__':
    unittest.main()
