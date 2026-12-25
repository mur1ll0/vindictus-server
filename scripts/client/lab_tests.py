"""Laboratory test contents: staged NA content that only a client copy that asked for it applies.

A content staged by stage_na_content.py under a folder named `lab-<name>` is a client checkpoint, not game
content: apply_lab_content_additions.py leaves it out unless the client copy lists it in
lab-backup/lab-tests.json. The server client tree never lists one, so a test cannot reach a distributed
version; removing the entry and applying again takes the test out of the copy.

There is no test today. A test that the operator takes into the game is staged again under a common name: the town of
Berbhe was `lab-berbhe-town` until 25/12/2026 and is `s3-berbhe-town` in stage_na_content.py since, its place in the
order of the contents giving the same packs.
"""
from __future__ import annotations
import json
import re
from pathlib import Path

OPT_IN = 'lab-tests.json'
PREFIX = 'lab-'
SLUG = re.compile(r'lab-[a-z0-9][a-z0-9-]{0,60}')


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
