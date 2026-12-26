"""Tests of the DLL source tools: `py -3.13 -m unittest discover -s scripts/reverse/client_source` tests them on
client.dll and, with SOURCE_MODULE=<name> in the environment, on another DLL of toolchain.MODULES.

The parts that need the proprietary DLLs or their generated source skip without them; a skip is not evidence.
"""
import collections
import os
import re
import struct
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from typing import NamedTuple

import masm
import native
from match import constant
from pe import Image, reloc_blocks
from shapes import Shapes
from toolchain import DLLS, MODULE, ROOT, WORK, msvc

LAB = ROOT / ".cache" / "play-client" / "bin" / f"{MODULE}.dll"
SOURCE = WORK / "v169" / "layout.json"
KITS = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Windows Kits" / "10"


class Case(NamedTuple):
    """The example of <module>-native/tests that the NativeTest runs."""
    source: str
    replaced: list
    pages: set  # Where the patched DLL differs from its input, outside the new section.
    entry: str
    good: str  # Declaration that matches the function at `entry`, and one that pops the wrong size.
    bad: str
    popped: str


NATIVE = {
    "client": Case("envelope.cpp", ["380fc3c0", "386edd20"], {0xFC000, 0x6ED000}, "380fc3c0", "float, __stdcall, (float, float, float, float a)",
                   "float, __cdecl, (float, float, float, float a)", "pops 16 bytes and this declaration pops 0"),
    "server": Case("registration.cpp", ["408f36a0", "40a390cc", "40adfb3c"], {0x8F3000, 0xA39000, 0xADF000}, "408f36a0",
                   "float, __cdecl, (float, float, float a)", "float, __stdcall, (float, float, float a)", "pops 0 bytes and this declaration pops 12"),
    "engine": Case("buffer.cpp", ["421b9710", "42440cb0"], {0x1B9000, 0x440000}, "42440cb0", "float, __fastcall, (void*, void*, float a)",
                   "float, __cdecl, (void*, void*, float a)", "pops 4 bytes and this declaration pops 0"),
}.get(MODULE)


class ModuleTest(unittest.TestCase):
    def chosen(self, *arguments, module=None):
        env = {k: v for k, v in os.environ.items() if k != "SOURCE_MODULE"} | ({"SOURCE_MODULE": module} if module else {})
        code = "import sys, toolchain; print(toolchain.WORK.name, *(p.name for p in toolchain.DLLS.values()), *sys.argv[1:])"
        run = subprocess.run([sys.executable, "-c", code, *arguments], capture_output=True, text=True, env=env, cwd=Path(__file__).parent)
        return run.stdout.strip() or run.stderr.strip()

    def test_client_is_the_default_and_the_others_have_their_own_folder(self):
        self.assertEqual(self.chosen("na"), "client-source client.dll client.dll na")
        self.assertEqual(self.chosen("na", "--server", "--verify"), "server-source server.dll server.dll na --verify")
        self.assertEqual(self.chosen(module="server"), "server-source server.dll server.dll")
        self.assertEqual(self.chosen("--module", "engine", "v169"), "engine-source engine.dll engine.dll v169")
        self.assertIn("must be one of client, server", self.chosen("--module", "tier9"))
        self.assertIn("not nothing", self.chosen("na", "--module"))

    @unittest.skipUnless(DLLS["v169"].exists(), "needs the original DLLs")
    def test_the_image_base_is_the_one_of_the_1_69(self):
        self.assertEqual(Image.load(DLLS["v169"]).base, native.BASE)


class FormatTest(unittest.TestCase):
    def line(self, code, x64=False, symbols=None):
        insn = next(masm.decoder(x64).disasm(bytes.fromhex(code), 0x1000))
        return masm.line(insn, symbols or {})

    def test_numbers_never_start_with_a_letter(self):
        self.assertEqual([masm.number(v) for v in (0, 9, 10, 0xFF, -16)], ["0", "9", "0ah", "0ffh", "-10h"])

    def test_relocated_fields_become_symbols(self):
        self.assertEqual(self.line("8b0d00a0c838", symbols={0x38C8A000: "D_38c8a000"}), "mov ecx, DWORD PTR [D_38c8a000]")
        self.assertEqual(self.line("6800a0c838", symbols={0x38C8A000: "D_38c8a000"}), "push OFFSET D_38c8a000")

    def test_rip_relative_uses_the_symbol(self):
        self.assertEqual(self.line("488b0510000000", True, {0x1017: "D_1"}), "mov rax, QWORD PTR [D_1]")

    def test_x87_and_sign_extension(self):
        self.assertEqual(self.line("dec1"), "faddp st(1), st(0)")
        self.assertEqual(self.line("48c7c0ffffffff", True), "mov rax, -1")

    def test_shapes_keep_the_size_class_of_the_fields(self):
        md, text = masm.decoder(False), "add esp, 8"
        short, long = (next(md.disasm(bytes.fromhex(c), 0)) for c in ("83c408", "81c408000000"))
        self.assertNotEqual(masm.shape(short, text), masm.shape(long, text))

    def test_ml_tells_which_encodings_it_reproduces(self):
        with tempfile.TemporaryDirectory() as tmp:
            shapes = Shapes(Path(tmp, "s.json"), False)
            shapes.learn({"good": ("mov eax, 5", bytes.fromhex("b805000000")), "other": ("mov edi, edi", bytes.fromhex("89ff")),
                          "bad": ("mov eax, nonsense nonsense", b"\0")})
            self.assertEqual(shapes.known, {"good": True, "other": False, "bad": False})

    def test_float_immediate_equals_float_in_memory(self):
        self.assertEqual(constant(0x3F800000), ("f", 1.0))
        self.assertEqual(constant(0x1234), ("k", 0x1234))

    def test_relocation_blocks(self):
        self.assertEqual(reloc_blocks([0x1004, 0x2000, 0x1001], 3), struct.pack("<IIHHIIHH", 0x1000, 12, 0x3001, 0x3004, 0x2000, 12, 0x3000, 0))


@unittest.skipUnless(all(p.exists() for p in DLLS.values()), "needs the original DLLs")
class ReferenceTest(unittest.TestCase):
    def test_relocation_sites_survive_encoding(self):
        for path in DLLS.values():
            image = Image.load(path)
            sites = image.relocations()
            self.assertEqual(len(reloc_blocks(sites, 10 if image.x64 else 3)), image.dirs[5][1])

    def test_the_rebuilt_dlls_equal_the_originals(self):
        for dll, path in DLLS.items():
            built = WORK / dll / path.name
            if not built.exists():
                self.skipTest(f"run link.py {dll} first")
            self.assertEqual(built.read_bytes(), path.read_bytes(), dll)


def build(source, out, x64=False):
    """Program of a test source, 32-bit unless asked."""
    machine = "x64" if x64 else "x86"
    tools = msvc().parents[1]
    version = sorted(p.name for p in (KITS / "Include").iterdir() if (p / "ucrt").exists())[-1]
    include = [tools / "include", *(KITS / "Include" / version / k for k in ("ucrt", "um", "shared"))]
    library = [tools / "lib" / machine, *(KITS / "Lib" / version / k / machine for k in ("ucrt", "um"))]
    program = out / f"{source.stem}_{machine}.exe"
    run = subprocess.run([str(msvc() / machine / "cl.exe"), "/nologo", "/O2", "/EHsc", "/std:c++20", *(f"/I{i}" for i in include), f"/Fo{out}\\",
                          f"/Fe{program}", str(source), "/link", *(f"/LIBPATH:{p}" for p in library)],
                         capture_output=True, text=True, errors="replace")
    if run.returncode:
        raise AssertionError(run.stdout + run.stderr)
    return program


@unittest.skipUnless(NATIVE and SOURCE.exists() and DLLS["v169"].exists(), "needs an example and the generated 1.69 source")
class NativeTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory(prefix="native-test-")
        cls.addClassCleanup(cls.tmp.cleanup)
        cls.dir = Path(cls.tmp.name)
        tests = ROOT / f"{MODULE}-native" / "tests"
        cls.source = tests / NATIVE.source
        cls.harness = build(tests / "harness.cpp", cls.dir)

    def check(self, target, name, reference=None):
        after, replaced = native.apply(target, [self.source])
        self.assertEqual(sorted(replaced), NATIVE.replaced)
        original, patched = self.dir / f"{name}-before.dll", self.dir / f"{name}-after.dll"
        original.write_bytes(reference or DLLS["v169"].read_bytes())
        patched.write_bytes(after)
        run = subprocess.run([str(self.harness), str(original), str(patched)], capture_output=True, text=True, timeout=60)
        self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
        self.assertRegex(run.stdout, r"\b\d{4,} comparisons, 0 wrong")
        return after

    def test_replacements_run_on_the_original(self):
        after = Image(self.check(DLLS["v169"].read_bytes(), "original"))
        self.assertEqual(after.sections[-1].name, ".hsrc")

    @unittest.skipUnless(LAB.exists(), "needs the laboratory copy")
    def test_replacements_run_on_the_laboratory_dll_whose_header_is_full(self):
        before = LAB.read_bytes()
        if Image(before).sections[-1].name == ".hsrc":
            self.skipTest("the laboratory DLL already has our code")
        image, after = Image(before), Image(self.check(before, "lab"))
        self.assertEqual([s[:6] for s in after.sections[:-1]], [s[:6] for s in image.sections])
        for s in image.sections:  # Only the entries and pointers change.
            old, new = image.read(s.rva, s.rawsize), after.read(s.rva, s.rawsize)
            changed = {s.rva + i for i in range(0, len(old), 4096) if old[i:i + 4096] != new[i:i + 4096]}
            self.assertLessEqual(changed, NATIVE.pages, s.name)

    @unittest.skipUnless(MODULE == "client", "the example whose original has a constant to change is the client one")
    def test_an_original_another_patch_changed_inside_keeps_the_change(self):
        """A copy of the generated source lost the class limit another step writes in 0x387033b0: no Delia or Miri entered a town."""
        self.check(DLLS["v169"].read_bytes(), "untouched")
        self.assertEqual(native.apply.detours, [])
        data = bytearray(DLLS["v169"].read_bytes())
        at = Image(data).offset(0x6EDD36 + 1)  # mov eax, 2: what 0x386edd20 answers for 3, past the bytes of its entry.
        self.assertEqual(data[at], 2)
        data[at] = 7
        self.check(bytes(data), "inside", reference=bytes(data))  # The harness asks both for 3: the changed function and ours, which calls its original.
        self.assertEqual(native.apply.detours, ["386edd20"])
        near = Image(data).offset(0x6EDD2E + 1)  # mov eax, 3: the answer for the other kinds, within the bytes of the entry that are compared.
        self.assertEqual(data[near], 3)
        data[near] = 9  # As the bound of the conditions the chain writes at 0x387de55b, which the functions of condition_sets.cpp keep.
        self.check(bytes(data), "near", reference=bytes(data))
        self.assertEqual(native.apply.detours, ["386edd20"])

    def test_refuses_a_function_another_patch_changed(self):
        data = bytearray(DLLS["v169"].read_bytes())
        data[Image(data).offset(int(NATIVE.entry, 16) - native.BASE)] ^= 1
        alone = self.written("alone.cpp", f"REPLACE({NATIVE.entry}, {NATIVE.good}) {{ return a; }}")  # No ORIGINAL: nothing would keep what the other patch did.
        with self.assertRaisesRegex(native.NativeError, "already changed"):
            native.apply(bytes(data), [alone])

    def written(self, name, body):
        path = self.dir / name
        path.write_text(f'#include "{MODULE}169.h"\n{body}\n', "ascii")
        return path

    def test_refuses_a_convention_that_would_break_the_stack(self):
        bad = self.written("convention.cpp", f"REPLACE({NATIVE.entry}, {NATIVE.bad}) {{ return a; }}")
        with self.assertRaisesRegex(native.NativeError, NATIVE.popped):
            native.apply(DLLS["v169"].read_bytes(), [bad])

    @unittest.skipUnless(MODULE == "server", "the example that ends in a jump to the function after it is the server one")
    def test_a_function_that_ends_in_a_jump_is_not_measured_by_the_next_one(self):
        ends = self.written("ends.cpp", "ORIGINAL(407ee350, void, __fastcall, (void*, void*));\n"
                            "REPLACE(407ee350, void, __fastcall, (void* self, void*)) { original_407ee350(self, nullptr); }")
        native.apply(DLLS["v169"].read_bytes(), [ends])  # 407ee62b jmp 0x407f04b0, then 407ee630, which pops 8

    @unittest.skipUnless(MODULE == "server", "the example with pointers is the server one")
    def test_refuses_an_address_without_a_function_pointer_and_a_pointer_another_patch_changed(self):
        bad = self.written("slot.cpp", "SLOT(40a390cd, void, __cdecl, (void)) {}")
        with self.assertRaisesRegex(native.NativeError, "does not hold a pointer to a function"):
            native.apply(DLLS["v169"].read_bytes(), [bad])
        data = bytearray(DLLS["v169"].read_bytes())
        data[Image(data).offset(0xA390CC)] ^= 0x10
        with self.assertRaisesRegex(native.NativeError, "pointer at 40a390cc was already changed"):
            native.apply(bytes(data), [self.source])

    def test_refuses_undefined_names_and_a_second_application(self):
        bad = self.written("bad.cpp", f'extern "C" float nothing(float);\nREPLACE({NATIVE.entry}, {NATIVE.good}) {{ return nothing(a) + 1.0f; }}')
        with self.assertRaisesRegex(native.NativeError, "undefined symbol _nothing"):
            native.apply(DLLS["v169"].read_bytes(), [bad])
        once, _ = native.apply(DLLS["v169"].read_bytes(), [self.source])
        with self.assertRaisesRegex(native.NativeError, "already has .hsrc"):
            native.apply(once, [self.source])


@unittest.skipUnless(MODULE in ("client", "server") and SOURCE.exists() and DLLS["v169"].exists() and LAB.exists(), "needs the generated 1.69 source and the laboratory copy")
class ReleaseTest(unittest.TestCase):
    """The sources of {client,server}-native/src, in a DLL loaded with its real dependencies: global constructors run."""

    def test_our_classes_are_registered(self):
        with tempfile.TemporaryDirectory(prefix="native-release-", ignore_cleanup_errors=True) as tmp:
            program = build(ROOT / f"{MODULE}-native" / "tests" / {"client": "classes.cpp", "server": "entities.cpp"}[MODULE], Path(tmp))
            for name, before in ("original", DLLS["v169"]), ("laboratory", LAB):
                data = before.read_bytes()
                if Image(data).sections[-1].name != ".hsrc":
                    data = native.apply(data, sorted((ROOT / f"{MODULE}-native" / "src").glob("*.cpp")))[0]
                dll = Path(tmp) / f"{name}.dll"
                dll.write_bytes(data)
                run = subprocess.run([str(program), str(dll), f"{LAB.parent};{LAB.parents[1]}"], capture_output=True, text=True, timeout=60)
                self.assertEqual(run.returncode, 0, name + run.stdout + run.stderr)
                self.assertRegex(run.stdout, r"\b\d{3,} (network classes|checks), 0 wrong")


@unittest.skipUnless(MODULE == "engine" and SOURCE.exists() and DLLS["v169"].exists() and LAB.exists(), "needs the generated 1.69 source and the laboratory copy")
class ItemsTest(unittest.TestCase):
    """The sources of engine-native/src: the real engine.dll, loaded with its dependencies, reads the item database of the laboratory."""

    def test_the_items_say_the_same_and_share_the_dyeable_parts(self):
        with tempfile.TemporaryDirectory(prefix="native-items-", ignore_cleanup_errors=True) as tmp:
            tmp = Path(tmp)
            (tmp / "sql").mkdir()
            (tmp / "sql/heroes.db3").write_bytes((LAB.parents[1] / "sql/heroes.db3").read_bytes())  # A copy: SQLite opens it for writing
            program = build(ROOT / "engine-native/tests/items.cpp", tmp)
            sources = sorted((ROOT / "engine-native/src").glob("*.cpp"))
            original, laboratory = DLLS["v169"].read_bytes(), LAB.read_bytes()
            if Image(laboratory).sections[-1].name != ".hsrc":
                laboratory = native.apply(laboratory, sources)[0]
            cases = [("original", original, ["original"]), ("ours", native.apply(original, sources)[0], []), ("laboratory", laboratory, [])]
            for layer3 in LAB.parent.glob("engine.dll.*.pre-hunksize.bak"):  # The layer with the Miri and no NA stages: this source alone
                data, replaced = native.apply(layer3.read_bytes(), [ROOT / "engine-native/src/dyeable_parts.cpp"])
                self.assertEqual(sorted(replaced), ["42296810", "4229c110"])
                cases.append(("layer 3", data, []))
            said = {}
            for name, data, more in cases:
                dll = tmp / f"{name}.dll"
                dll.write_bytes(data)
                run = subprocess.run([str(program), str(dll), f"{LAB.parent};{LAB.parents[1]}", str(tmp), *more], capture_output=True, text=True, timeout=120)
                self.assertEqual(run.returncode, 0, name + run.stdout + run.stderr)
                self.assertRegex(run.stdout, r"\b\d{5,} checks, 0 wrong")
                line = re.search(r"(\d+ items) .*, (\d+ rows), (-?\d+) MB, digest (\w+)\s+(\d+ blocks left)", run.stdout)
                said[name] = line.group(1, 2, 4, 5), int(line[3])
            self.assertEqual({what for what, _ in said.values()}, {said["original"][0]})
            for name in list(said)[1:]:
                self.assertLess(said[name][1], said["original"][1] / 4, said)


NA_BIN = DLLS["na"].parent


@unittest.skipUnless(MODULE == "stdshader_dx9" and SOURCE.exists() and DLLS["v169"].exists(), "needs the 1.69 DLL and its generated source")
class ShaderClassTest(unittest.TestCase):
    """Our shader classes live in a copy of the table of Heroes_Armor_DX9 (100a554c): the material system calls each slot the
    way it calls the original, so each of our functions must take off the stack what the one of its slot does. The fallback
    took nothing and the original takes the values: the first material of the shader left the stack 4 bytes off and the game
    closed in materialsystem.dll (Aes Sidhe, 25/12/2026)."""

    SLOTS = {"name": 0, "fallback": 1, "size": 2, "parameter": 6, "help": 7, "kind": 8, "initial": 9, "flags": 14,
             "shader_flags": 15, "init": 16, "init_instance": 17, "elements": 18}

    def popped(self, code, at, what):
        for insn in native.masm.decoder(False).disasm(code, at):
            if insn.mnemonic == "ret":
                return insn.operands[0].imm if insn.operands else 0
        return None  # Ends in a jump to another function, which takes off what it takes.

    def test_each_function_pops_what_the_original_of_its_slot_pops(self):
        image = Image(DLLS["v169"].read_bytes())
        table = struct.unpack("<19I", image.read(0x100A554C - native.BASE, 76))
        with tempfile.TemporaryDirectory(prefix="native-shader-", ignore_cleanup_errors=True) as tmp:
            obj = native.compile_sources([ROOT / "stdshader_dx9-native" / "src" / "heroes_pbs.cpp"], Path(tmp))[0]
            _, sections, symbols = native.coff.read(obj.read_bytes())
        seen = collections.Counter()
        for symbol in symbols:
            found = symbol and re.match(r"\?(\w+)@\?\$Shader@", symbol.name)
            if not found or found[1] not in self.SLOTS or symbol.section < 1:
                continue
            original = table[self.SLOTS[found[1]]]
            ours = self.popped(sections[symbol.section - 1].data[symbol.value:], 0, symbol.name)
            seen[found[1]] += 1
            if ours is not None:
                self.assertEqual(ours, self.popped(image.read(original - native.BASE, 0x400), original, found[1]), symbol.name)
        self.assertEqual(set(seen), set(self.SLOTS))


@unittest.skipUnless(MODULE in ("stdshader_dx9", "datacache") and SOURCE.exists() and all(p.exists() for p in DLLS.values()), "needs both DLLs and the generated 1.69 source")
class SameAsTheNaTest(unittest.TestCase):
    """What the NA DLL does (x64) and what the 1.69 does with our C++ (x86): one program, built for each, one output."""

    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory(prefix="native-same-", ignore_cleanup_errors=True)
        cls.addClassCleanup(cls.tmp.cleanup)
        cls.programs = {}
        source = ROOT / f"{MODULE}-native" / "tests" / {"stdshader_dx9": "calls.cpp", "datacache": "paths.cpp"}[MODULE]
        ours, _ = native.apply(DLLS["v169"].read_bytes(), sorted((ROOT / f"{MODULE}-native" / "src").glob("*.cpp")))
        for side, folder, data in ("na", NA_BIN, DLLS["na"].read_bytes()), ("ours", DLLS["v169"].parent, ours), ("original", DLLS["v169"].parent, DLLS["v169"].read_bytes()):
            out = Path(cls.tmp.name) / side
            out.mkdir()
            for name in "tier0.dll", "vstdlib.dll":
                (out / name).write_bytes((folder / name).read_bytes())
            (out / DLLS["v169"].name).write_bytes(data)
            cls.programs[side] = build(source, out, side == "na"), out / DLLS["v169"].name

    def output(self, side, *arguments):
        program, dll = self.programs[side]
        run = subprocess.run([str(program), str(dll), *arguments], capture_output=True, text=True, timeout=100)
        self.assertEqual(run.returncode, 0, side + run.stdout[-400:])
        return run.stdout.splitlines()

    @unittest.skipUnless(MODULE == "stdshader_dx9", "shaders")
    def test_the_pbs_shaders_make_the_same_calls(self):
        for name in "Heroes_PBS", "Heroes_PBS_DX9", "Heroes_PBS_Texture_Transition", "Heroes_PBS_Texture_Transition_DX9":
            with self.subTest(name):
                na, ours = self.output("na", name, "3000"), self.output("ours", name, "3000")
                self.assertEqual(next(((i, a, b) for i, (a, b) in enumerate(zip(na, ours)) if a != b), None), None)
                self.assertEqual(len(na), len(ours))
                if name.endswith("DX9"):  # The cases reach the draw, the height fog and the transition.
                    for what in "pixel index", "height range", "load cube", "alpha test", *(["pixel c23"] if "Transition" in name else []):
                        self.assertGreater(sum(what in line for line in ours), 200, what)

    @unittest.skipUnless(MODULE == "datacache", "models")
    def test_companion_files_of_long_names(self):
        na, ours = self.output("na", "20000"), self.output("ours", "20000")
        self.assertEqual(ours, na)
        self.assertGreater(sum(line.startswith("45") and len(line) > 90 for line in ours), 5000)
        self.assertEqual(self.output("original", "20000", "44"), self.output("ours", "20000", "44"))
        self.assertNotEqual(self.output("original", "20000"), na)

    @unittest.skipUnless(MODULE == "datacache", "models")
    def test_vertex_files_of_version_5(self):
        program = build(ROOT / "datacache-native/tests/vertices.cpp", Path(self.tmp.name))
        ran = {side: subprocess.run([str(program), str(self.programs[side][1]), "500"], capture_output=True, text=True, timeout=60) for side in ("ours", "original")}
        self.assertRegex(ran["ours"].stdout, r"^\d{4,} comparisons, 0 wrong")
        self.assertEqual(ran["ours"].returncode, 0)
        self.assertRegex(ran["original"].stdout, r"comparisons, 500 wrong")  # Refused: only the version 5 ones.


if __name__ == "__main__":
    unittest.main()
