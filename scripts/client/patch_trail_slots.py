"""Raise the weapon-trail slots of a COPY of client.dll from 12 to 18, the NA client's number. Dry-run by default.

A weapon entity (C_WeaponMeleeBase and what derives from it) keeps two lists of 12 trail handles, +0xdd4 and
+0xe10, and 0x38827f90 writes the first one without a bound: a weapon script with 3 trails over 6 attack points
(the NA's Dullahan sword) wrote past it and closed the client at 0x38827fd6 (N95-3). The study with every field,
reader and allocation is docs/future/client-trail-slots-study.md (design a).

What changes, all in place, without a new section and without touching a relocated dword:
- both lists move past the largest class of the family (0xf08): +0xf10 and +0xf58, 18 handles each;
- the instructions that name a list, count its slots or walk both lists at a fixed distance;
- the constructor (0x38826a10) fills the new lists with -1, and still the old area, so that a reader left behind
  would find "no trail" there;
- the slot writer refuses an index outside the list (`cmp esi, 18; jae`), which neither client does;
- every `operator new` of the family asks for 0xfa0 bytes (one left behind would let the constructor write past
  its block), and the class registrations name the same size.
"""
from __future__ import annotations
import argparse
import json
import os
import sys
from pathlib import Path

from patch_class_table import Image, digest
from prepare_lab_client import PreparationError, reject_original

SLOTS = 18
LIST1, LIST2, SIZE = 0xf10, 0xf58, 0xfa0
# (address, original, patched): the instructions of the two lists
INSTRUCTIONS = (
    (0x38811d10, '8db3d40d0000', '8db3100f0000'),
    (0x38811d16, 'bf0c000000', 'bf12000000'),
    (0x38826d2a, '8d8c86d40d0000', '8d8c86100f0000'),
    (0x38826d47, '83f80c', '83f812'),
    (0x38826d4c, '8d8c86100e0000', '8d8c86580f0000'),
    (0x38826eed, '83f80b', '83f811'),
    (0x38826ef2, '8d8c86d40d0000', '8d8c86100f0000'),
    (0x38826f5e, '83f80b', '83f811'),
    (0x38826f63, '8d8c86100e0000', '8d8c86580f0000'),
    (0x38826fed, '83f80b', '83f811'),
    (0x38826ff2, '8d8c86d40d0000', '8d8c86100f0000'),
    (0x3882706a, '8db5100e0000', '8db5580f0000'),
    (0x38827070, 'bb0c000000', 'bb12000000'),
    (0x38827075, '8b4ec4', '8b4eb8'),
    (0x38827115, '8db3100e0000', '8db3580f0000'),
    (0x3882711b, 'bf0c000000', 'bf12000000'),
    (0x38827120, '8b4ec4', '8b4eb8'),
    (0x388271b5, '8db3100e0000', '8db3580f0000'),
    (0x388271bb, 'bf0c000000', 'bf12000000'),
    (0x388271c0, '8b4ec4', '8b4eb8'),
    (0x38827255, '8db3d40d0000', '8db3100f0000'),
    (0x3882725b, 'bf0c000000', 'bf12000000'),
    (0x388272c5, '8db3100e0000', '8db3580f0000'),
    (0x388272cb, 'bf0c000000', 'bf12000000'),
    (0x3882745c, '8db7d40d0000', '8db7100f0000'),
    (0x38827462, 'bd0c000000', 'bd12000000'),
    (0x388274b5, '8db7100e0000', '8db7580f0000'),
    (0x388274bb, 'bd0c000000', 'bd12000000'),
    (0x38827e55, '8db3d40d0000', '8db3100f0000'),
    (0x38827e5b, 'bf0c000000', 'bf12000000'),
    (0x38827ea5, '8db3100e0000', '8db3580f0000'),
    (0x38827eab, 'bf0c000000', 'bf12000000'),
    (0x38827fd6, '8b84b7d40d0000', '8b84b7100f0000'),
    (0x38828069, '898cb7d40d0000', '898cb7100f0000'),
    (0x38828076, 'c784b7d40d0000ffffffff', 'c784b7100f0000ffffffff'),
    (0x388280ed, '8d9c87100e0000', '8d9c87580f0000'),
    (0x38828104, '837c24100c', '837c241012'),
    (0x38828189, '8db7d40d0000', '8db7100f0000'),
    (0x3882818f, 'bb0c000000', 'bb12000000'),
    (0x388281e5, '8db7100e0000', '8db7580f0000'),
    (0x388281eb, 'bb0c000000', 'bb12000000'),
    (0x3882828e, '83fa0c', '83fa12'),
    (0x38828297, 'b80c000000', 'b812000000'),
)
ALLOCATIONS = {
    0xe50: (0x38827391, 0x388273d0, 0x38828b41, 0x38828ba1, 0x3882c8e1, 0x3882c9a1, 0x3882ca71, 0x3882cb41,
            0x3882cc11, 0x3882cce1, 0x3882cdb1, 0x3882ce81, 0x3882cf51, 0x3882d021, 0x3882d0f1, 0x3882d1c1,
            0x3882d311, 0x3882d3e1, 0x3882d791, 0x3882d831, 0x3882d8d1, 0x3882d971, 0x3882da11, 0x3882dab1,
            0x3882db51, 0x3882dbf1, 0x3882dc91, 0x3882dd31, 0x3882ddd1, 0x3882de71, 0x3882df11),
    0xe58: (0x38811991, 0x38811a01),
    0xe80: (0x38817991, 0x388179d0),
    0xe90: (0x38735ae1, 0x38735b20),
    0xe98: (0x38736bd1, 0x38736c10),
    0xea0: (0x3882a3d1, 0x3882a410),
    0xee8: (0x388259b1, 0x388259f0),
    0xf08: (0x38816c01, 0x38816c40, 0x38816ce1, 0x38816d71),
}
REGISTRATIONS = {
    0xe50: (0x388273ff, 0x38828bef, 0x3882c9ef, 0x3882cabf, 0x3882cb8f, 0x3882cc5f, 0x3882cd2f, 0x3882cdff,
            0x3882cecf, 0x3882cf9f, 0x3882d06f, 0x3882d13f, 0x3882d20f, 0x3882d35f, 0x3882d42f, 0x38abe5ec,
            0x38abe79c, 0x38abec9c, 0x38abed5c, 0x38abee1c, 0x38abeedc, 0x38abef9c, 0x38abf05c, 0x38abf11c,
            0x38abf1dc, 0x38abf29c, 0x38abf35c, 0x38abf41c, 0x38abf4dc, 0x38abf59c),
    0xe58: (0x38811a5f, 0x38abcc8c),
    0xe80: (0x388179ff, 0x38abd17c),
    0xe90: (0x38735b4f, 0x38ab782c),
    0xe98: (0x38736c3f, 0x38ab797c),
    0xea0: (0x3882a43f, 0x38abe8ec),
    0xee8: (0x38825a1f, 0x38abe22c),
    0xf08: (0x38816c6f, 0x38816d2f, 0x38abcddc, 0x38abce9c),
}
# C_WeaponMeleeBase's constructor: 24 `mov [esi + slot], eax` -> three `rep stosd` (eax = -1) and a jump over the rest
CONSTRUCTOR = (0x38826a3c, (
    '8986d40d00008986d80d00008986dc0d00008986e00d00008986e40d00008986e80d00008986ec0d00008986f00d0000'
    '8986f40d00008986f80d00008986fc0d00008986000e00008986100e00008986140e00008986180e000089861c0e0000'
    '8986200e00008986240e00008986280e000089862c0e00008986300e00008986340e00008986380e000089863c0e0000'), (
    '578dbed40d0000b90c000000f3ab8dbe100e0000b90c000000f3ab8dbe100f0000b924000000f3ab5feb659090909090'
    '909090909090909090909090909090909090909090909090909090909090909090909090909090909090909090909090'
    '909090909090909090909090909090909090909090909090909090909090909090909090909090909090909090909090'))
# the slot writer: the attack-point count in a shorter form, then the bound on the index
GUARD = (0x38827fa0, (
    '83bf4c0e000000740f8b8f4c0e00008b018b5034ffd2eb0233c03bd80f8dc0000000568bb7080e00000faf7424142bb7'
    '040e000003f3'), (
    '8b8f4c0e000033c085c974058b01ff50343bd80f8dc9000000568bb7080e00000faf7424142bb7040e000003f383fe12'
    '0f83ab000000'))


def push(size: int) -> bytes:
    return b'\x68' + size.to_bytes(4, 'little')


def sites() -> list[tuple[int, bytes, bytes]]:
    """Every place that changes: address, original bytes, patched bytes."""
    out = [(at, bytes.fromhex(old), bytes.fromhex(new)) for at, old, new in (*INSTRUCTIONS, CONSTRUCTOR, GUARD)]
    # the constructor writes the lists of every class, so all of them get the same size
    out += [(at, push(size), push(SIZE)) for table in (ALLOCATIONS, REGISTRATIONS)
            for size, places in table.items() for at in places]
    return sorted(out)


def plan(data: bytes) -> tuple[bytes, bool]:
    """Return the patched image and whether it was already patched. All sites are original or all are patched."""
    image = Image(data)
    found = [bytes(image.data[(o := image.offset(at)):o + len(old)]) for at, old, _ in sites()]
    if all(now == new for now, (_, _, new) in zip(found, sites())):
        return data, True
    for now, (at, old, _) in zip(found, sites()):
        if now != old:
            raise PreparationError(f'Unexpected bytes at {at:#x}; nothing is patched.')
    for at, old, new in sites():
        o = image.offset(at)
        image.data[o:o + len(old)] = new
    return bytes(image.data), False


def patch(client_copy: Path, apply: bool = False) -> dict:
    dll = reject_original(client_copy / 'bin' / 'client.dll')
    if not dll.is_file():
        raise PreparationError('The client copy must contain bin/client.dll.')
    data = dll.read_bytes()
    image, already = plan(data)
    backup = dll.with_name(f'client.dll.{digest(data)[:16]}.pre-trailslots.bak')
    result = {'mode': 'apply' if apply else 'dry-run', 'dll': str(dll), 'already_patched': already,
              'before_sha256': digest(data), 'after_sha256': digest(image), 'sites': len(sites()),
              'slots': SLOTS, 'backup': str(backup)}
    if apply and not already:
        if not backup.exists():
            backup.write_bytes(data)
        partial = dll.with_suffix('.partial')
        partial.write_bytes(image)
        os.replace(partial, dll)
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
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
