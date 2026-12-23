import pathlib
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent / '.deps'))
import capstone  # noqa: E402

import patch_npc_entities as npc  # noqa: E402
from patch_class_routing import relocations  # noqa: E402
from patch_class_table import Image  # noqa: E402
from prepare_lab_client import PreparationError  # noqa: E402

LAB = pathlib.Path(__file__).resolve().parents[2] / '.cache/play-client/bin'


def source() -> bytes:
    backups = sorted(LAB.glob('server.dll.*.pre-npc.bak'))
    return (backups[0] if backups else LAB / 'server.dll').read_bytes()


@unittest.skipUnless((LAB / 'server.dll').is_file(), 'needs the laboratory copy in .cache/play-client')
class LabCopyTest(unittest.TestCase):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)

    @classmethod
    def setUpClass(cls):
        cls.data = source()
        cls.patched, cls.report, cls.already = npc.plan(cls.data)
        cls.image = Image(cls.patched)

    def code(self, va, length):
        o = self.image.offset(va)
        return [f'{i.mnemonic} {i.op_str}'.strip() for i in self.md.disasm(bytes(self.image.data[o:o + length]), va)]

    def dword(self, va):
        return struct.unpack_from('<I', self.image.data, self.image.offset(va))[0]

    def test_the_169_shares_classes_between_names_and_has_none_of_the_na_ones(self):
        found = npc.installs(Image(self.data))
        self.assertEqual(len(found), 779)
        vtable = lambda name: struct.unpack_from('<I', self.data, Image(self.data).offset(found[name][1]))[0]  # noqa: E731
        self.assertEqual({vtable(n) for n in ('npc_normal_monster', 'npc_bat', 'npc_attackdog', 'npc_lady')}, {0x40B63DD4})
        self.assertEqual(npc.factory_rtti(Image(self.data), found['npc_normal_monster'][1]), npc.SUBSTITUTE_RTTI)
        self.assertFalse(set(npc.ENTITIES) & set(found))

    def test_installer_jumps_to_a_stub_that_installs_regina_then_each_name(self):
        self.assertFalse(self.already)
        stub = int(self.report['stub'], 16)
        self.assertEqual(self.code(npc.INSTALLER, 5), [f'jmp {stub:#x}'])
        lines = self.code(stub, 23 * (1 + len(npc.ENTITIES)) + 1)  # 23 bytes per install, then ret
        installs = [lines[i:i + 7] for i in range(0, 7 * (1 + len(npc.ENTITIES)), 7)]
        names, factories = [], []
        for block in installs:
            self.assertEqual(block[0], f'call {npc.DICTIONARY:#x}')
            self.assertEqual((block[1], block[3], block[4], block[6]), ('mov edx, dword ptr [eax]', 'mov ecx, eax',
                                                                        'mov eax, dword ptr [edx]', 'call eax'))
            names.append(npc._string(self.image, int(block[2].split()[1], 16)))
            factories.append(int(block[5].split()[1], 16))
        self.assertEqual(lines[7 * (1 + len(npc.ENTITIES))], 'ret')
        self.assertEqual(names, ['npc_regina'] + list(npc.ENTITIES))
        self.assertEqual(factories[0], 0x40CF6280)  # the npc_regina factory, as before
        self.assertEqual({self.dword(f) for f in factories[1:]}, {0x40B63DD4})  # each a CNPC_NormalMonster factory

    def test_every_new_pointer_is_relocated_and_the_old_ones_stay(self):
        old = relocations(Image(self.data))
        new = relocations(self.image)
        self.assertTrue(old <= new)
        added = new - old
        self.assertEqual(len(added), self.report['pointers'])
        section = int(self.report['section'], 16)
        self.assertTrue(all(section <= va < section + 0x1000 for va in added))

    def test_patched_copy_is_recognized_and_bad_input_refused(self):
        again, report, already = npc.plan(self.patched)
        self.assertTrue(already)
        self.assertEqual(again, self.patched)
        broken = bytearray(self.data)
        broken[Image(self.data).offset(npc.INSTALLER) + 1] ^= 0xFF
        with self.assertRaises(PreparationError):
            npc.plan(bytes(broken))
        with self.assertRaises(PreparationError):
            npc.plan(self.data, {'npc_regina': npc.SUBSTITUTE})  # a name the 1.69 already has

    def test_a_copy_with_a_shorter_list_is_patched_again_from_its_backup(self):
        older = {name: npc.SUBSTITUTE for name in list(npc.ENTITIES)[:-1]}
        old = npc.plan(self.data, older)[0]
        self.assertEqual(npc.installed(old), tuple(older))
        self.assertEqual(npc.installed(self.patched), tuple(npc.ENTITIES))
        self.assertEqual(npc.installed(self.data), ())
        with tempfile.TemporaryDirectory() as folder:
            bin_folder = pathlib.Path(folder) / 'bin'
            bin_folder.mkdir()
            dll = bin_folder / 'server.dll'
            dll.write_bytes(old)
            with self.assertRaises(PreparationError):  # no backup gives this image
                npc.patch(pathlib.Path(folder))
            (bin_folder / f'server.dll.{npc.digest(self.data)[:16]}.pre-npc.bak').write_bytes(self.data)
            report = npc.patch(pathlib.Path(folder), apply=True)
            self.assertEqual(report['added'], [list(npc.ENTITIES)[-1]])
            self.assertEqual(dll.read_bytes(), self.patched)
            self.assertTrue(npc.patch(pathlib.Path(folder), apply=True)['already_patched'])


class BytesTest(unittest.TestCase):
    def test_installer_template(self):
        code = npc.installer_bytes(0x40B71E00, 0x40CF6280)
        self.assertEqual(len(code), 24)
        self.assertEqual(code[-3:], b'\xff\xd0\xc3')
        self.assertEqual(struct.unpack_from('<i', code, 1)[0], npc.DICTIONARY - (npc.INSTALLER + 5))


if __name__ == '__main__':
    unittest.main()
