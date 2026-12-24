"""Open more Season 3 regions on the ship board of a COPY of client.dll (N95-2a).

The board (QuestDistrictSelection.gfx) draws questSet_30..34, but client.dll activates only the regions of
a static list (`0x3826e0b0`: per board type and district kind, a count and an int array; the Season 3 list
is {30, 31, 32, 33} at 0x38b45344 and 0x38b45388). `activateMapArea` (isActived, isNew, isToday) is called
only for those, so QuestSet 34 (Rohorran Prairie, the S3 EP5 quests, the Eochaid raid) stays drawn and
disabled whatever the quests say. Read evidence (docs/history/session-log.md, N95-2a): `0x38275560` builds
the board; for each listed set it calls `0x3826fa40` (a quest of the character in the set whose Feature the
client enables) and then `QuestDistrictSelection.activateMapArea`; the movie disables an area whose
`isActived` is false; in the running laboratory client the character's quest list holds
quest_s3_ep5_eochaid and QuestInfo gives it QuestSet 34 and S3EP5_X1 (enabled: CurrentVer >= value).

The patch adds a `.hqds` section with the list DISTRICTS and points both Season 3 sites at it (count byte
and array address; the address dword is already in the relocation directory). Runs at the end of the
client.dll chain (after patch_client_launcher_login.py). Dry-run by default; the input is kept next to the DLL.
"""
from __future__ import annotations
import argparse
import json
import os
import struct
import sys
from pathlib import Path

from patch_class_table import Image, align, digest  # noqa: E402
from prepare_lab_client import PreparationError, reject_original  # noqa: E402

SECTION = b'.hqds\0\0\0'
ORIGINAL = (30, 31, 32, 33)
DISTRICTS = (30, 31, 32, 33, 34, 35, 36, 37, 38)  # 34 Rohorran Prairie (S3 EP5), 35 Berbhe (S3 EP6) and 36 Donegal (S3 EP7):
# the NA board movie's MC_Area35 and MC_Area36 (N95-4); 37 Jardin (Arcana, S3 EP8) and 38 Aidan (S3 EP9)
# have their areas from gfx_patch.with_board_region, as the NA's movie stops at 36
# lists of before: such a copy gets the new list in the same section
OLDER = ((30, 31, 32, 33, 34, 36), (30, 31, 32, 33, 34, 35, 36), (30, 31, 32, 33, 34, 35, 36, 37))
# `mov edx, [esp+0xc]; mov dword [edx], COUNT; mov eax, ARRAY; ret` of the two Season 3 lists.
SITES = {0x3826E0EA: 0x38B45344, 0x3826E131: 0x38B45388}
HEAD = bytes.fromhex('8b54240cc702')


def site_bytes(count: int, array: int) -> bytes:
    return HEAD + struct.pack('<I', count) + b'\xb8' + struct.pack('<I', array) + b'\xc3'


def plan(data: bytes, districts: tuple[int, ...] = DISTRICTS) -> tuple[bytes, dict, bool]:
    image = Image(data)
    section = next((s for s in image.sections() if s[0] == SECTION), None)
    if section is not None:
        array = image.base + section[2]
        found = struct.unpack_from('<I', image.data, image.offset(min(SITES)) + len(HEAD))[0]
        listed = struct.unpack_from(f'<{min(found, 16)}i', image.data, section[4])
        if listed != districts and listed in OLDER:
            struct.pack_into(f'<{len(districts)}i', image.data, section[4], *districts)
            if section[1] == 4 * len(listed):  # still the section's only content
                index = next(i for i, s in enumerate(image.sections()) if s[0] == SECTION)
                struct.pack_into('<I', image.data, image.table + 40 * index + 8, 4 * len(districts))
            for va in SITES:
                o = image.offset(va)
                if bytes(image.data[o:o + 16]) != site_bytes(len(listed), array):
                    raise PreparationError('The .hqds section exists but a district site differs; restore the backup.')
                image.data[o:o + 16] = site_bytes(len(districts), array)
            return bytes(image.data), {'array': hex(array), 'districts': list(districts), 'was': list(listed)}, False
        for va in SITES:
            o = image.offset(va)
            if bytes(image.data[o:o + 16]) != site_bytes(len(districts), array):
                raise PreparationError('The .hqds section exists but a district site differs; restore the backup.')
        return data, {'already': True, 'array': hex(array)}, True
    for va, array in SITES.items():
        o = image.offset(va)
        if bytes(image.data[o:o + 16]) != site_bytes(len(ORIGINAL), array):
            raise PreparationError(f'Unexpected bytes at {va:#x}; nothing is patched.')
        if struct.unpack_from(f'<{len(ORIGINAL)}i', image.data, image.offset(array)) != ORIGINAL:
            raise PreparationError(f'Unexpected district list at {array:#x}; nothing is patched.')
    if image.table + 40 * (image.count + 1) > min(s[4] for s in image.sections()):
        raise PreparationError('No room for another section header.')
    last = max(image.sections(), key=lambda s: s[2])
    rva = align(last[2] + max(last[1], last[3]), image.section_align)
    body = struct.pack(f'<{len(districts)}i', *districts)
    raw = align(len(image.data), image.file_align)
    image.data += b'\0' * (raw - len(image.data)) + body + b'\0' * (align(len(body), image.file_align) - len(body))
    struct.pack_into('<8sIIIIIIHHI', image.data, image.table + 40 * image.count, SECTION, len(body), rva,
                     align(len(body), image.file_align), raw, 0, 0, 0, 0, 0x40000040)  # initialized data, read
    image.count += 1
    struct.pack_into('<H', image.data, image.pe + 6, image.count)
    struct.pack_into('<I', image.data, image.opt + 56, align(rva + len(body), image.section_align))
    struct.pack_into('<I', image.data, image.opt + 64, 0)
    array = image.base + rva
    for va in SITES:
        o = image.offset(va)
        image.data[o:o + 16] = site_bytes(len(districts), array)
    return bytes(image.data), {'array': hex(array), 'districts': list(districts), 'sites': [hex(v) for v in SITES]}, False


def patch(client_copy: Path, apply: bool = False) -> dict:
    dll = reject_original(client_copy / 'bin' / 'client.dll')
    data = dll.read_bytes()
    patched, report, already = plan(data)
    kind = 'pre-districtlist' if 'was' in report else 'pre-districts'  # pre-districts is always the 1.69 list
    backup = dll.with_name(f'client.dll.{digest(data)[:16]}.{kind}.bak')
    result = {'mode': 'apply' if apply else 'dry-run', 'dll': str(dll), 'before_sha256': digest(data),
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
