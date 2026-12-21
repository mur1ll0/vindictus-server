"""Laboratory test contents: staged NA content that only a client copy that asked for it applies.

A content staged by stage_na_content.py under a folder named `lab-<name>` is a client checkpoint, not game
content: apply_lab_content_additions.py leaves it out unless the client copy lists it in
lab-backup/lab-tests.json. The server client tree never lists one, so a test cannot reach a distributed
version; removing the entry and applying again takes the test out of the copy.

  lab-berbhe-town-map (BB-1, docs/future/na-content/02-berbhe-cidade-e-historia.md, T1): the NA town map
  `t04.bsp` (static-prop lump version 7) loads in the 1.69 engine? The Malina block of
  scripts/section_data2.txt points at it, so the Colhen ferry enters Berbhe's map instead of Malina's. Malina
  is unusable in the copy while the test is on.
"""
from __future__ import annotations
import json
import re
from pathlib import Path

import kv_merge

OPT_IN = 'lab-tests.json'
PREFIX = 'lab-'
SLUG = re.compile(r'lab-[a-z0-9][a-z0-9-]{0,60}')
SECTION_DATA = 'scripts/section_data2.txt'
TOWN_MAP_TEST = 'lab-berbhe-town-map'


class LabTestError(ValueError):
    pass


def is_test(slug: str) -> bool:
    return slug.startswith(PREFIX)


def enabled(client_copy: Path) -> frozenset[str]:
    """The test contents this client copy asked for (lab-backup/lab-tests.json)."""
    file = client_copy / 'lab-backup' / OPT_IN
    if not file.is_file():
        return frozenset()
    data = json.loads(file.read_text(encoding='utf-8'))
    if not isinstance(data, list) or not all(isinstance(s, str) and SLUG.fullmatch(s) for s in data):
        raise LabTestError(f'Bad {file}.')
    return frozenset(data)


def set_enabled(client_copy: Path, slugs: frozenset[str] | set[str]) -> None:
    for slug in slugs:
        if not SLUG.fullmatch(slug):
            raise LabTestError(f'A laboratory test is named lab-<name>: {slug}')
    file = client_copy / 'lab-backup' / OPT_IN
    if slugs:
        file.parent.mkdir(exist_ok=True)
        file.write_bytes(json.dumps(sorted(slugs)).encode('utf-8'))
    else:
        file.unlink(missing_ok=True)


def _child(node: kv_merge.Node, key: str) -> kv_merge.Node:
    found = [c for c in node.children if c.block and c.key.lower() == key]
    if len(found) != 1:
        raise LabTestError(f'{SECTION_DATA} has {len(found)} blocks {key}.')
    return found[0]


def town_map_swap(data: bytes, town: str = 'morvan', bsp: str = 't04.bsp', arrival_section: str = 'wharf',
                  arrival: str = 'landmark_return_ship_common2') -> bytes:
    """The town block with every seasonal map entry naming `bsp` and the arrival teleports of its dock section
    naming a landmark the map has (t04 has no landmark_from_colhen)."""
    block = _child(kv_merge.parse(data), town)
    maps = _child(block, 'map')
    teleports = _child(_child(_child(block, 'sections'), arrival_section), 'teleports')
    edits = [(c.start, c.start + len(c.key) + 2, bsp) for c in maps.children if not c.block]
    edits += [(c.start, c.start + len(c.key) + 2, arrival) for c in teleports.children if not c.block]
    if not edits:
        raise LabTestError(f'The block {town} of {SECTION_DATA} names no map.')
    out = bytearray(data)
    for start, end, text in sorted(edits, reverse=True):
        if data[start:start + 1] != b'"' or data[end - 1:end] != b'"':
            raise LabTestError(f'Unquoted key in the block {town} of {SECTION_DATA}.')
        out[start:end] = b'"' + text.encode('latin-1') + b'"'
    return bytes(out)


# test -> 1.69 file -> fix (the signature of apply_lab_content_additions.ORIGINAL_FIXES)
FIXES = {TOWN_MAP_TEST: {SECTION_DATA: lambda data, read: town_map_swap(data)}}


def fixes(tests: frozenset[str]) -> dict:
    """The 1.69 files the enabled tests change, as apply_lab_content_additions fixes."""
    out: dict = {}
    for slug in sorted(tests):
        for path, fix in FIXES.get(slug, {}).items():
            if path in out:
                raise LabTestError(f'Two laboratory tests change {path}.')
            out[path] = fix
    return out
