"""Raise the engine's map memory (the hunk) from 48 MB to 128 MB in a COPY of engine.dll. Dry-run by default.

Memory_Init (0x421ebf10) reserves the hunk, the stack every map lump is loaded on:
`g_HunkMemoryStack.Init(0x3000000, 0x8000, 0x280000, 0x10)` on the CMemoryStack at 0x42bb367c. Hunk_AllocName
(0x421ebe40 -> CMemoryStack::Alloc 0x42446050) commits pages inside that reserve and returns NULL beyond it; the
lighting loader (0x4211159d, name 'lighting data') copies the lump into the result without a test.

The NA map 3_23 (the Dullahan raid, S3 EP7) has a lighting lump (8) of 54,981,044 bytes: more than the whole
reserve. The 1.69 client closed at "Loading map 3_23" with an access violation at 0x4258ae57 (the CRT block
copy, destination 0, about 55 MB left: operator report of 2026-12-22, N95-3). Every other staged map stays
under the 48 MB (the largest lighting lumps: 3_23_ending 29 MB, 3_22e 22 MB).

Only the first argument changes: `push 0x3000000` -> `push 0x8000000`. The reserve is address space, not memory;
pages are committed as a map needs them.
"""
from __future__ import annotations
import argparse
import json
import os
import sys
from pathlib import Path

from patch_class_table import Image, digest
from prepare_lab_client import PreparationError, reject_original

SITE = 0x421ebf1c
HUNK = 0x42bb367c
# push 0x3000000 (48 MB); the next instruction is `mov ecx, HUNK`
ORIGINAL = bytes.fromhex('6800000003')
# push 0x8000000 (128 MB)
PATCHED = bytes.fromhex('6800000008')
NEXT = bytes.fromhex('b97c36bb42')


def plan(data: bytes) -> tuple[bytes, bool]:
    """Return the patched image and whether it was already patched."""
    image = Image(data)
    o = image.offset(SITE)
    site = bytes(image.data[o:o + len(ORIGINAL)])
    if bytes(image.data[o + len(ORIGINAL):o + len(ORIGINAL) + len(NEXT)]) != NEXT:
        raise PreparationError(f'{SITE:#x} is not the hunk initialization; nothing is patched.')
    if site == PATCHED:
        return data, True
    if site != ORIGINAL:
        raise PreparationError(f'Unexpected bytes at {SITE:#x}; nothing is patched.')
    image.data[o:o + len(PATCHED)] = PATCHED
    return bytes(image.data), False


def patch(client_copy: Path, apply: bool = False) -> dict:
    dll = reject_original(client_copy / 'bin' / 'engine.dll')
    if not dll.is_file():
        raise PreparationError('The client copy must contain bin/engine.dll.')
    data = dll.read_bytes()
    image, already = plan(data)
    backup = dll.with_name(f'engine.dll.{digest(data)[:16]}.pre-hunksize.bak')
    result = {'mode': 'apply' if apply else 'dry-run', 'dll': str(dll), 'already_patched': already,
              'before_sha256': digest(data), 'after_sha256': digest(image), 'site': hex(SITE),
              'backup': str(backup)}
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
