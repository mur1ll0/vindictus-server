"""Laboratory test contents: staged NA content that only a client copy that asked for it applies.

A content staged by stage_na_content.py under a folder named `lab-<name>` is a client checkpoint, not game
content: apply_lab_content_additions.py leaves it out unless the client copy lists it in
lab-backup/lab-tests.json. The server client tree never lists one, so a test cannot reach a distributed
version; removing the entry and applying again takes the test out of the copy.

  lab-berbhe-town (BB-2, docs/future/na-content/02-berbhe-cidade-e-historia.md): Berbhe as a fourth town. The
  NA map `t04.bsp` with its static-prop lump in the 1.69 layout, the town's block of scripts/section_data2.txt
  and the ferryman's lines; the way in is `cc_enter_berbe_from_colhen` (patch_town_routing.py on the copy's
  client.dll) and the Colhen ferryman's script (scripts/content/npc_script_additions.py). Malina stays as it is.
"""
from __future__ import annotations
import json
import re
from pathlib import Path

OPT_IN = 'lab-tests.json'
PREFIX = 'lab-'
SLUG = re.compile(r'lab-[a-z0-9][a-z0-9-]{0,60}')
TOWN_TEST = 'lab-berbhe-town'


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


# test -> 1.69 file -> fix (the signature of apply_lab_content_additions.ORIGINAL_FIXES); none today
FIXES: dict[str, dict] = {}


def fixes(tests: frozenset[str]) -> dict:
    """The 1.69 files the enabled tests change, as apply_lab_content_additions fixes."""
    out: dict = {}
    for slug in sorted(tests):
        for path, fix in FIXES.get(slug, {}).items():
            if path in out:
                raise LabTestError(f'Two laboratory tests change {path}.')
            out[path] = fix
    return out
