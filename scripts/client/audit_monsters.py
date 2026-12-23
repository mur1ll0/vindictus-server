"""What the monsters of the reconstructed sectors still lack in the client: each `npc_class variation` a sector of
stage_additions.json spawns is followed, as the NA has it, to its block, its actions, its weapon, the event scripts of
its models and the projectiles, areas and sounds they name; every name the NA defines and the 1.69 with the staged
contents does not is a gap to import (HK3; docs/future/na-content/04, 3.3).

    py -3.13 scripts/client/audit_monsters.py --quests "^quest_s3_ep6_"

Read-only. Exit status 1 when something is missing.
"""
from __future__ import annotations
import argparse
import json
import re
import sys
from pathlib import Path

import apply_lab_content_additions as lab
import kv_merge
import named_blocks
import stage_na_class as sc
import stage_na_content as na_content

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'content'))
import stage_imports  # noqa: E402

VARIATIONS = na_content.VARIATIONS


def spawned(spec: dict, quests: str) -> dict[tuple[str, str], str]:
    """(class, variation) -> the first sector that spawns it."""
    out: dict = {}
    for sector in spec.get('sectors', []):
        if not re.search(quests, sector['quest']) or sector.get('same_as'):
            continue
        for entity in stage_imports.sector_entities(sector):
            template = dict(map(tuple, entity)).get('TemplateName')
            if template:
                out.setdefault(tuple(template.split()), f"{sector['quest']} {sector['bsp']}")
    return out


class Side:
    """One client's scripts and files by game path; `merges` puts the staged contents over the 1.69."""

    def __init__(self, files: dict[str, Path], merges=()):
        self.files, self.merges, self.cache = files, merges, {}

    def read(self, rel: str) -> bytes:
        if rel not in self.cache:
            text = self.files[rel].read_bytes() if rel in self.files else b''
            for path, source, needles in self.merges:
                if path == rel and text:
                    text, _ = kv_merge.merge(text, source.read_bytes(), needles)
            self.cache[rel] = text
        return self.cache[rel]


def event_scripts(side: Side, model: str) -> list[str]:
    out, queue = [], [model[:-4] + '.txt']
    while queue:
        rel = queue.pop()
        if rel not in out and rel in side.files:
            out.append(rel)
            queue += named_blocks.includes(side.read(rel))
    return out


def motions(side: Side, model: str) -> set[str]:
    """The model and the animation models it includes."""
    out, queue = set(), [model]
    while queue:
        rel = queue.pop()
        rel = rel if rel.startswith('models/') else 'models/' + rel
        if rel in out or rel not in side.files or not rel.endswith('.mdl'):
            continue
        out.add(rel)
        queue += sc.include_models(side.read(rel))
    return out


def sequences(side: Side, model: str) -> set[bytes]:
    key = f'{model}#'
    if key not in side.cache:
        side.cache[key] = na_content.sequence_names(side.read(model))
    return side.cache[key]


def audit(wanted: dict, na: Side, new: Side, rows: set[tuple[str, str]]) -> dict[str, list[str]]:
    """`npc_class variation (sector)` -> what it lacks: its block, its MonsterInfo row, a file or a named block."""
    tables = {rel: named_blocks.blocks(na.read(rel)) for rel in na_content.named_tables(na.files) if rel in new.files}
    have = {rel: named_blocks.blocks(new.read(rel)) for rel in tables}
    new_root = kv_merge.parse(new.read(VARIATIONS))
    gaps: dict[str, list[str]] = {}
    kept: dict[str, set[bytes]] = {}  # event script of both sides -> sequences only the NA's has
    for (klass, name), where in sorted(wanted.items()):
        lack = [] if (klass, name) in rows else [f'row MonsterInfo {klass} {name}']
        if not na_content.variation_nodes(new_root, {klass: {name}}):
            lack.append(f'variation {klass} {name}')
        needs, words, models = set(), set(), set()
        for node in na_content.variation_nodes(new_root, {klass: {name}}):
            block = new.read(VARIATIONS)[node.start:node.end]
            words |= named_blocks.block_words(block)
            needs |= set(named_blocks.files(block))
            script, kind = na_content.monster_weapon(block)
            if script in na.files:
                weapon, ours = (na_content.weapon_entry(s.read(script), kind) for s in (na, new))
                needs |= set(weapon)
                if weapon and weapon != ours:
                    lack.append(f'weapon {script} {kind}: {ours} instead of {weapon}')
        for model in sorted(needs):
            scripts = event_scripts(na, model)
            needs.update(scripts)
            models |= motions(na, model)
            for rel in scripts:  # a script the 1.69 has stays its own
                words |= named_blocks.event_words(new.read(rel))
                needs |= set(na_content.event_effects(new.read(rel)))
        needs |= models
        reached = named_blocks.closure(words, tables)
        blows = {n for found in reached.values() for n in found}
        ours_events = {n for m in models for rel in event_scripts(new, m) for n in named_blocks.blocks(new.read(rel))}
        for rel in sorted(needs):
            if rel in na.files and rel in new.files and rel.endswith('.txt') and rel not in kept:
                kept[rel] = set(named_blocks.blocks(na.read(rel))) - set(named_blocks.blocks(new.read(rel)))
            lack += [f'events {n.decode("latin-1")} of {rel}' for n in kept.get(rel, set()) & blows - ours_events]
        ours = set().union(*(sequences(new, m) for model in needs if model in models for m in motions(new, model)))
        lack += [f'motion {n.decode("latin-1")}' for n in blows & set().union(*(sequences(na, m) for m in models)) - ours]
        for table, found in reached.items():
            lack += [f'name {n.decode("latin-1")} of {table}' for n in found if n not in have[table]]
            needs |= {rel for n in found for rel in named_blocks.files(have[table].get(n, b''))}  # a block of the 1.69 keeps its own files
        lack += [f'file {rel}' for rel in needs if rel in na.files and rel not in new.files]
        if lack:
            gaps[f'{klass} {name} ({where})'] = sorted(set(lack))
    return gaps


def monster_rows(imports: Path) -> set[tuple[str, str]]:
    import sqlite3  # noqa: PLC0415
    from contextlib import closing  # noqa: PLC0415
    import content_additions  # noqa: PLC0415
    out: set = set()
    for path in [content_additions.SERVER_DATABASE, *sorted(imports.glob('*.db3'))]:
        with closing(sqlite3.connect(f'file:{path}?mode=ro', uri=True)) as db:
            if db.execute("SELECT 1 FROM sqlite_master WHERE name='MonsterInfo'").fetchone():
                out |= {tuple(r) for r in db.execute('SELECT Class, Variation FROM MonsterInfo')}
    return out


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--quests', default='.')
    parser.add_argument('--na-root', type=Path, default=sc.NA_ROOT)
    parser.add_argument('--lab-root', type=Path, default=sc.LAB_ROOT)
    args = parser.parse_args()
    na_files, lab_files = sc.game_files(args.na_root), sc.game_files(args.lab_root)
    staged = {path: file for path, file, _ in lab.content_asset_files()}
    new = Side({**lab_files, **staged}, lab.content_merges())
    gaps = audit(spawned(stage_imports.load_spec(), args.quests), Side(na_files), new, monster_rows(stage_imports.IMPORTS))
    print(json.dumps(gaps, indent=1))
    return 1 if gaps else 0


if __name__ == '__main__':
    sys.exit(main())
