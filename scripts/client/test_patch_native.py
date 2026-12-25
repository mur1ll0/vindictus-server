"""Tests of patch_native.py with small made-up DLLs."""
import shutil
import sys
import tempfile
import unittest
from unittest import mock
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
        for name in native.DLLS[1:]:
            (self.tmp / 'copy/bin' / name).write_bytes(BEFORE)

    def test_the_kept_result_goes_on_and_comes_off(self):
        native.pack('client.dll', BEFORE, AFTER, self.packed)
        self.assertFalse(native.patch(self.tmp / 'copy', 'client.dll', packed=self.packed)['already_patched'])
        self.assertEqual(self.dll.read_bytes(), BEFORE)  # dry run
        native.patch(self.tmp / 'copy', 'client.dll', True, self.packed)
        self.assertEqual(self.dll.read_bytes(), AFTER)
        self.assertTrue(native.patch(self.tmp / 'copy', 'client.dll', True, self.packed)['already_patched'])
        native.undo(self.tmp / 'copy', self.packed)
        self.assertEqual(self.dll.read_bytes(), BEFORE)

    def test_the_shared_dlls_go_with_the_miri(self):
        import build_client_version as recipe
        for name in native.SHARED_DLLS:
            native.pack(name, BEFORE, AFTER, self.packed)
        copy = self.tmp / 'copy'
        with mock.patch.object(native.patch, '__defaults__', (False, self.packed)), \
                mock.patch.object(native.undo, '__defaults__', (self.packed, native.DLLS)):
            self.assertEqual([s[0] for s in recipe.shared_native_steps(copy, ('delia', 'miri'))], list(native.SHARED_DLLS))
            self.assertEqual([(copy / 'bin' / d).read_bytes() for d in native.DLLS], [BEFORE, BEFORE, BEFORE, AFTER, AFTER])
            with mock.patch.object(native.without, '__defaults__', (self.packed,)):
                self.assertEqual(recipe.shared_native_steps(copy, ('delia',)), [])
        self.assertEqual([(copy / 'bin' / d).read_bytes() for d in native.DLLS], [BEFORE] * 5)

    def test_a_stage_layer_puts_our_code_on_the_three_dlls_of_the_chains(self):
        import build_client_version as recipe
        self.assertEqual(native.STAGE_DLLS, ('client.dll', 'server.dll', 'engine.dll'))
        for name in native.STAGE_DLLS:
            native.pack(name, BEFORE, AFTER, self.packed)
        copy, seen = self.tmp / 'copy', []
        with mock.patch.object(native.patch, '__defaults__', (False, self.packed)), \
                mock.patch.object(native.undo, '__defaults__', (self.packed, native.DLLS)), \
                mock.patch.object(native.without, '__defaults__', (self.packed,)), \
                mock.patch.object(recipe, 'stage_dll_patches', lambda out: seen.append([(out / 'bin' / d).read_bytes() for d in native.STAGE_DLLS]) or []):
            for _ in range(2):  # The second time over DLLs that have it: the patches see those of before.
                self.assertEqual([s[:2] for s in recipe.stage_dll_steps(copy)], [(d, 'patch_native.py') for d in native.STAGE_DLLS])
                self.assertEqual([(copy / 'bin' / d).read_bytes() for d in native.STAGE_DLLS], [AFTER] * 3)
        self.assertEqual(seen, [[BEFORE] * 3] * 2)

    def test_the_class_layer_with_the_miri_has_its_two_dlls_only(self):
        import build_client_version as recipe
        self.assertEqual(native.CLASS_SOURCES, {'client.dll': ('market_items.cpp',), 'engine.dll': ('dyeable_parts.cpp',)})
        for dll, sources in native.CLASS_SOURCES.items():
            for name in sources:
                self.assertTrue((native.ROOT / f'{Path(dll).stem}-native/src' / name).is_file(), name)
            native.pack(dll, BEFORE, AFTER, self.packed)
        copy = self.tmp / 'copy'
        with mock.patch.object(native.patch, '__defaults__', (False, self.packed)), mock.patch.object(native.without, '__defaults__', (self.packed,)):
            for version in 1, 2, 4:  # The stage layer has a step of its own.
                self.assertEqual(recipe.class_native_steps(copy, version), [])
            self.assertEqual([s[:2] for s in recipe.class_native_steps(copy, 3)], [(d, 'patch_native.py') for d in ('client.dll', 'engine.dll')])
            self.assertTrue(all(s[2]['already_patched'] for s in recipe.class_native_steps(copy, 3)))
        self.assertEqual([(copy / 'bin' / d).read_bytes() for d in native.STAGE_DLLS], [AFTER, BEFORE, AFTER])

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
