"""Register NA monster entities the 1.69 lacks on a substitute class in a COPY of server.dll (N95, path A).

docs/future/na-content/00-metodo-e-bloqueios.md, section 4: each NA boss is a native class (CNPC_Eochaid,
CNPC_Dullahan...) the 1.69 server.dll (the client's local game server) does not have, so a spawner with
`TemplateName npc_eochaid general` creates nothing. Read evidence (docs/history/session-log.md, N95-1/N95-2):
  * the 1.69 installs 779 factories from static initializers: `EntityFactoryDictionary()` (0x402ff040), then
    `InstallFactory(factory, name)` (vtable +0); the npc_regina one is INSTALLER (0x40a04e90);
  * one class already backs several names in the 1.69 (npc_bat, npc_attackdog, npc_lady on CNPC_NormalMonster;
    npc_vamplord on CNPC_Vampire), each with its own npc_variations.txt block;
  * a factory's Create builds the entity and calls PostConstructor(requested name) (vtable +0x74), so the
    entity's class name, and the npc_variations.txt block it reads, is the name asked for;
  * in the NA (x64, RTTI names obfuscated but shared) the classes below (npc_worm not read) derive straight from the base of
    CNPC_NormalMonster, Lughlamhfada, Regina and Creta (1.69: CHeroes_AI_BaseActor, depth 20 on both sides);
    CNPC_NormalMonster overrides 8 base methods (Lughlamhfada 29, Regina 19, Creta 20): the most generic one.
The patch adds a `.hnpc` section with one factory object per name (the substitute factory's vtable, as
LINK_ENTITY_TO_CLASS makes them) and a stub that runs the npc_regina installation and then installs each name;
the installer's first instruction jumps to it. The network class is the substitute's (the client has it): the
boss walks, uses the attacks its npc_variations.txt and action table give it and dies, without the NA mechanics.
A name the 1.69 data only spawns from another file works the same: projectile.txt `eochaid_bubble_bolt` creates
`npc_worm sperma_red` (create_summon_zacco), whose variation, actions, model and MonsterInfo row the 1.69 has.
Runs after patch_class_routing.py (the end of the server.dll chain); the relocation directory moves into
`.hnpc` with a block for the new pointers. A copy patched with a shorter list is patched again from the backup
that reproduces it byte for byte with that list. Dry-run by default; the unpatched copy is kept next to the DLL.
"""
from __future__ import annotations
import argparse
import json
import os
import re
import struct
import sys
from pathlib import Path

from patch_class_table import Image, align, digest  # noqa: E402
from prepare_lab_client import PreparationError, reject_original  # noqa: E402

SECTION = b'.hnpc\0\0\0'
DICTIONARY = 0x402FF040
INSTALLER = 0x40A04E90
INSTALLER_NAME = 'npc_regina'
SUBSTITUTE = 'npc_normal_monster'
SUBSTITUTE_RTTI = '.?AV?$CEntityFactory@VCNPC_NormalMonster@@@@'
# NA entity -> 1.69 factory whose class runs it (the substitute of each NA class, first cut).
ENTITIES = {
    'npc_eochaid': SUBSTITUTE,      # S3 EP5 boss (CNPC_Eochaid)
    'npc_morbus': SUBSTITUTE,       # S3 EP5-EP7 infected (CNPC_Morbus)
    'npc_dullahan': SUBSTITUTE,     # S3 EP7 raid boss (CNPC_Dullahan)
    'npc_ghost': SUBSTITUTE,        # the Dullahan's soul (CNPC_Ghost)
    'npc_deathfreeze': SUBSTITUTE,  # S3 EP7 sub-bosses (CNPC_DeathFreeze)
    'npc_priest': SUBSTITUTE,       # S3 EP7 priests (CNPC_Priest)
    'npc_worm': SUBSTITUTE,         # the Eochaid's infection, spawned by his bubbles (CNPC_Worm)
    'npc_mimic': SUBSTITUTE,        # S3 EP9 chests that bite (CNPC_Mimic: like CNPC_NormalMonster but for its class id)
}
INSTALL = re.compile(rb'\xe8(....)\x8b\x10\x68(....)\x8b\xc8\x8b\x02\x68(....)\xff\xd0', re.S)


def _string(image: Image, va: int) -> str | None:
    try:
        o = image.offset(va)
    except PreparationError:
        return None
    end = image.data.find(b'\0', o, o + 128)
    return bytes(image.data[o:end]).decode('latin-1') if end > o else None


def installs(image: Image) -> dict[str, tuple[int, int]]:
    """Entity name -> (installing site, factory object) of every `InstallFactory` call through DICTIONARY."""
    out = {}
    for m in INSTALL.finditer(image.data):
        site = _va(image, m.start())
        if site is None or site + 5 + struct.unpack('<i', m.group(1))[0] != DICTIONARY:
            continue
        name = _string(image, struct.unpack('<I', m.group(2))[0])
        if name:
            out.setdefault(name, (site, struct.unpack('<I', m.group(3))[0]))
    return out


def _va(image: Image, offset: int) -> int | None:
    for _, vsize, vaddr, rsize, raw in image.sections():
        if raw <= offset < raw + rsize:
            return image.base + vaddr + offset - raw
    return None


def _dword(image: Image, va: int) -> int:
    return struct.unpack_from('<I', image.data, image.offset(va))[0]


def factory_rtti(image: Image, factory: int) -> str:
    """The RTTI type name of a factory object (vtable[-1] -> complete object locator -> type descriptor)."""
    vtable = _dword(image, factory)
    locator = _dword(image, vtable - 4)
    return _string(image, _dword(image, locator + 12) + 8) or ''


def installer_bytes(name_va: int, factory: int, at: int = INSTALLER) -> bytes:
    """The original installer: InstallFactory(factory, name) through DICTIONARY, then ret."""
    return (b'\xe8' + struct.pack('<i', DICTIONARY - (at + 5)) + b'\x8b\x10\x68' + struct.pack('<I', name_va)
            + b'\x8b\xc8\x8b\x02\x68' + struct.pack('<I', factory) + b'\xff\xd0\xc3')


def plan(data: bytes, entities: dict[str, str] = ENTITIES) -> tuple[bytes, dict, bool]:
    """The patched image, a report and whether the image was already patched."""
    image = Image(data)
    section = next((s for s in image.sections() if s[0] == SECTION), None)
    if section is not None:
        o = image.offset(INSTALLER)
        target = INSTALLER + 5 + struct.unpack_from('<i', image.data, o + 1)[0]
        if image.data[o] != 0xE9 or not section[2] <= target - image.base < section[2] + section[1]:
            raise PreparationError('The .hnpc section exists but the installer does not jump to it; restore the backup.')
        return data, {'already': True, 'stub': hex(target)}, True
    known = installs(image)
    if INSTALLER_NAME not in known or known[INSTALLER_NAME][0] != INSTALLER:
        raise PreparationError(f'Unexpected {INSTALLER_NAME} installer; nothing is patched.')
    regina_name = _dword(image, INSTALLER + 8)
    regina_factory = known[INSTALLER_NAME][1]
    if bytes(image.data[image.offset(INSTALLER):image.offset(INSTALLER) + 24]) != installer_bytes(regina_name, regina_factory):
        raise PreparationError(f'Unexpected bytes at {INSTALLER:#x}; nothing is patched.')
    for name, substitute in entities.items():
        if name in known:
            raise PreparationError(f'{name} already has a factory; nothing is patched.')
        if substitute not in known:
            raise PreparationError(f'Substitute {substitute} has no factory; nothing is patched.')
    if SUBSTITUTE in entities.values() and factory_rtti(image, known[SUBSTITUTE][1]) != SUBSTITUTE_RTTI:
        raise PreparationError(f'{SUBSTITUTE} is not CNPC_NormalMonster here; nothing is patched.')
    if image.table + 40 * (image.count + 1) > min(s[4] for s in image.sections()):
        raise PreparationError('No room for another section header.')

    last = max(image.sections(), key=lambda s: s[2])
    rva = align(last[2] + max(last[1], last[3]), image.section_align)
    base = image.base + rva
    body = bytearray()
    pointers: list[int] = []

    def pointer(value: int) -> None:
        pointers.append(len(body))
        body.extend(struct.pack('<I', value))

    strings, objects, report = {}, {}, {'entities': {}}
    for name in entities:
        strings[name] = base + len(body)
        body.extend(name.encode('ascii') + b'\0')
    body.extend(b'\0' * (align(len(body), 4) - len(body)))
    for name, substitute in entities.items():
        objects[name] = base + len(body)
        pointer(_dword(image, known[substitute][1]))  # the substitute factory's vtable
    body.extend(b'\xcc' * (align(len(body), 16) - len(body)))
    stub = base + len(body)

    def install(name_va: int, factory: int) -> None:
        here = base + len(body)
        body.extend(b'\xe8' + struct.pack('<i', DICTIONARY - (here + 5)) + b'\x8b\x10\x68')
        pointer(name_va)
        body.extend(b'\x8b\xc8\x8b\x02\x68')
        pointer(factory)
        body.extend(b'\xff\xd0')

    install(regina_name, regina_factory)
    for name in entities:
        install(strings[name], objects[name])
        report['entities'][name] = {'substitute': entities[name], 'factory': hex(objects[name]),
                                    'vtable': hex(_dword(image, known[entities[name]][1])), 'name': hex(strings[name])}
    body.extend(b'\xc3')
    body.extend(b'\xcc' * (align(len(body), 16) - len(body)))

    reloc_rva, reloc_size = image.directory(5)
    old_relocs = bytes(image.data[image.offset(image.base + reloc_rva):image.offset(image.base + reloc_rva) + reloc_size])
    reloc_at = len(body)
    pages: dict[int, list[int]] = {}
    for p in pointers:
        pages.setdefault((rva + p) & ~0xFFF, []).append((rva + p) & 0xFFF)
    blocks = b''
    for page, offsets in sorted(pages.items()):
        entries = [0x3000 | o for o in sorted(offsets)] + ([0] if len(offsets) % 2 else [])
        blocks += struct.pack('<II', page, 8 + 2 * len(entries)) + b''.join(struct.pack('<H', e) for e in entries)
    body.extend(old_relocs + blocks)

    raw = align(len(image.data), image.file_align)
    image.data += b'\0' * (raw - len(image.data)) + bytes(body) + b'\0' * (align(len(body), image.file_align) - len(body))
    struct.pack_into('<8sIIIIIIHHI', image.data, image.table + 40 * image.count, SECTION, len(body), rva,
                     align(len(body), image.file_align), raw, 0, 0, 0, 0, 0x60000020)  # code, execute, read
    image.count += 1
    struct.pack_into('<H', image.data, image.pe + 6, image.count)
    struct.pack_into('<I', image.data, image.opt + 56, align(rva + len(body), image.section_align))
    struct.pack_into('<I', image.data, image.opt + 64, 0)
    image.set_directory(5, rva + reloc_at, len(old_relocs) + len(blocks))
    o = image.offset(INSTALLER)
    image.data[o:o + 5] = b'\xe9' + struct.pack('<i', stub - (INSTALLER + 5))
    report.update({'section': hex(base), 'stub': hex(stub), 'pointers': len(pointers), 'installer': hex(INSTALLER)})
    return bytes(image.data), report, False


def installed(data: bytes) -> tuple[str, ...]:
    """The names a patched image installs after INSTALLER_NAME, in the stub's order; empty when not patched."""
    image = Image(data)
    section = next((s for s in image.sections() if s[0] == SECTION), None)
    if section is None:
        return ()
    low = image.base + section[2]
    sites = sorted((site, name) for name, (site, _) in installs(image).items() if low <= site < low + section[1])
    return tuple(name for _, name in sites if name != INSTALLER_NAME)


def unpatched(dll: Path, data: bytes, names: tuple[str, ...]) -> bytes:
    """The backup next to the DLL that gives `data` when patched with `names`: the image to patch again."""
    entities = {name: ENTITIES.get(name, SUBSTITUTE) for name in names}
    for backup in sorted(dll.parent.glob('server.dll.*.pre-npc.bak')):
        source = backup.read_bytes()
        try:
            if plan(source, entities)[0] == data and not installed(source):
                return source
        except PreparationError:
            continue
    raise PreparationError('The copy has an older entity list and no backup reproduces it; restore server.dll first.')


def patch(client_copy: Path, apply: bool = False) -> dict:
    dll = reject_original(client_copy / 'bin' / 'server.dll')
    data = dll.read_bytes()
    before = digest(data)
    names = installed(data)
    if names and names != tuple(ENTITIES):
        data = unpatched(dll, data, names)
    patched, report, already = plan(data)
    backup = dll.with_name(f'server.dll.{digest(data)[:16]}.pre-npc.bak')
    result = {'mode': 'apply' if apply else 'dry-run', 'dll': str(dll), 'before_sha256': before, 'added': [n for n in ENTITIES if n not in names],
              'after_sha256': digest(patched), 'already_patched': already, 'backup': str(backup), **report}
    if apply and not already:
        if not backup.exists():
            backup.write_bytes(data)
        partial = dll.with_suffix('.partial')
        partial.write_bytes(patched)
        os.replace(partial, dll)
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--client-copy', type=Path, required=True)
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    try:
        print(json.dumps(patch(args.client_copy, args.apply), indent=1))
    except PreparationError as error:
        print(json.dumps({'patched': False, 'error': str(error)}))
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
