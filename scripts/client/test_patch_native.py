"""Tests of patch_native.py with small made-up DLLs."""
import shutil
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import patch_native as native  # noqa: E402


def dll(sections: tuple[bytes, ...], body: bytes) -> bytes:
    header = bytearray(1024)
    header[60:64] = (64).to_bytes(4, 'little')
    header[70:72] = len(sections).to_bytes(2, 'little')
    header[84:86] = (224).to_bytes(2, 'little')
    for i, name in enumerate(sections):
        at = 64 + 24 + 224 + 40 * i
        header[at:at + 8] = name.ljust(8, b'\0')
    return bytes(header) + body


BEFORE = dll((b'.text', b'.reloc'), bytes(range(256)) * 40 + b'signature')
AFTER = dll((b'.text', b'.reloc', b'.hsrc'), bytes(range(256)) * 20 + b'jump' + bytes(range(4, 256)) + bytes(range(256)) * 19 + b'our code' * 300)


class PatchNativeTest(unittest.TestCase):
    def setUp(self):
        self.tmp = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.tmp)
        self.packed = self.tmp / 'native'
        (self.tmp / 'copy/bin').mkdir(parents=True)
        self.dll = self.tmp / 'copy/bin/client.dll'
        self.dll.write_bytes(BEFORE)
        (self.tmp / 'copy/bin/server.dll').write_bytes(BEFORE)

    def test_the_kept_result_goes_on_and_comes_off(self):
        native.pack('client.dll', BEFORE, AFTER, self.packed)
        self.assertFalse(native.patch(self.tmp / 'copy', 'client.dll', packed=self.packed)['already_patched'])
        self.assertEqual(self.dll.read_bytes(), BEFORE)  # dry run
        native.patch(self.tmp / 'copy', 'client.dll', True, self.packed)
        self.assertEqual(self.dll.read_bytes(), AFTER)
        self.assertTrue(native.patch(self.tmp / 'copy', 'client.dll', True, self.packed)['already_patched'])
        native.undo(self.tmp / 'copy', self.packed)
        self.assertEqual(self.dll.read_bytes(), BEFORE)

    def test_a_newer_code_replaces_an_older_one(self):
        native.pack('client.dll', BEFORE, AFTER, self.packed)
        native.patch(self.tmp / 'copy', 'client.dll', True, self.packed)
        newer = AFTER + b'more'
        native.pack('client.dll', BEFORE, newer, self.packed)
        native.patch(self.tmp / 'copy', 'client.dll', True, self.packed)
        self.assertEqual(self.dll.read_bytes(), newer)

    def test_refuses_another_dll_and_a_damaged_file(self):
        path = native.pack('client.dll', BEFORE, AFTER, self.packed)
        with self.assertRaisesRegex(native.NativePatchError, 'missing'):
            native.written(self.packed / 'client.dll.0.json.gz', 'client.dll', BEFORE)
        with self.assertRaisesRegex(native.NativePatchError, 'is not of this'):
            native.written(path, 'server.dll', BEFORE)
        with self.assertRaisesRegex(native.NativePatchError, 'is not of this'):
            native.written(path, 'client.dll', BEFORE + b'x')

    def test_only_what_changed_is_kept(self):
        self.assertLess(sum(len(data) for _, data in native.runs(BEFORE, AFTER)), 2600)
        self.assertEqual(native.runs(BEFORE, BEFORE), [])


if __name__ == '__main__':
    unittest.main()
