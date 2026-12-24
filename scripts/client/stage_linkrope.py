"""Stage the client files of the NA rope hook (item, weapon and ammunition "linkrope") for the 1.69 client.

The same layout and manifest as a stage content (stage_na_content.py, content-assets.json), read by
apply_lab_content_additions.py:
  files    new files: the cut motion models (rope_motion.py), commonmotion_rope.txt, common_state_rope.txt,
           weapon_linkrope.txt, the chain sounds, the item icon and whatever those name that the 1.69 lacks;
  replace  1.69 files with insertions only: the motion containers (one includemodel), the event scripts of the
           classes (the include and the Rope* activations of the NA's own blocks), the player action states
           (one include). The Miri's come from her staged class files, which the replacement swaps;
  merge    shared scripts that other layers also add blocks to (kv_merge.py).
Every text insertion is a line of the NA file, put after the line it follows there; no 1.69 line goes away
(only_adds checks it on every staged text).

The words the scripts use come with our C++ (scripts/client/patch_native.py): both go into a client together.
  stage_linkrope.py [--out .cache/private-assets/content/s3-linkrope]
"""
from __future__ import annotations
import argparse
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'content'))
import kv_merge  # noqa: E402
import mdl_anim  # noqa: E402
import rope_motion  # noqa: E402
import stage_na_class as sc  # noqa: E402
import stage_na_content as content  # noqa: E402

SLUG = 's3-linkrope'
STAGED = content.STAGING / SLUG
MIRI_ROOT = content.STAGING.parent / 'classes/miri'
CLASSES = tuple(rope_motion.BODIES)
ANIM = 'models/player/_anim/'
EVENTS = ANIM + 'commonmotion_rope.txt'
STATES = 'scripts/actionstate/common_state_rope.txt'
COMMON_MOTION, SOCIAL_GROUPS = ANIM + 'commonmotion.txt', ANIM + 'commonmotion_social_seqgroup.txt'
DELIA_GROUPS = tuple(ANIM + f'female/delia/pc_delia_motion{e}_seqgroup.txt' for e in ('', '_ex'))
MIRI_GROUPS_EX = ANIM + 'female/miri/pc_miri_motion_ex_seqgroup.txt'
ETC, SOUNDS = 'scripts/actionstate/common_state_etc.txt', 'scripts/game_sounds_heroes_player.txt'
NEW_FILES = (EVENTS, STATES, 'scripts/weapon_linkrope.txt', 'sound/action/action_chain_move_01.wav',
             'sound/action/action_chain_move_02.wav', 'scaleform/item_icon/hookshot_linkrope.tga',
             'effects/m3_20_token_01.efx', 'effects/m3_20_token_01_temp.efx')  # mark on the anchor (client-native/src/linkrope.cpp)
# The five the 1.69 lacks and the action states play; rope_dash is not in the NA's group.
GROUP_SEQUENCES = ('chain_move_begin', 'chain_move_during', 'chain_move_cancle', 'chain_move_end', 'chain_move_begin_b')
MOTION_BLOCKS = GROUP_SEQUENCES + ('rope_dash', 'hang_idle', 'hang_attack')  # hang_*: the player the Abomination holds
ROPE_LINE = re.compile(rb'AE_ACTIVATE_STATE_CHANGE_CONDITION\s+Rope\w|AE_(?:DE)?ACTIVATE_SHADOW_STATE\s+CheckRope\w', re.I)
ROPE_INCLUDE = re.compile(rb'common(?:motion|_state)_rope\.txt', re.I)
# Blocks whose blocks hold the lines: the shared line groups of an event script, the root of an action state file.
CONTAINERS = ('$ref_group$', 'playeractionstate')
# Fiona holds the kick key for her shield: a player who may only kick (Arcana, EP8) kicks from there too. No rope either:
# this content is the one that replaces her action states. Her NA _ex file does not have it; the 1.69 plays with both.
ONLY_KICK, KICK_STATE = b'"As_Cond_Only_Kick"', ('playeractionstate', 'shadowstate', 'shieldmoving')
FIONA_STATES = 'scripts/actionstate/player_action_state_fiona{}.txt'


class RopeError(ValueError):
    pass


def active(text: bytes) -> bytes:
    """text without its comments (a // inside quotes stays)."""
    return re.sub(rb'("[^"\r\n]*")|//[^\r\n]*', lambda m: m.group(1) or b'', text)


def normal(text: bytes, node: kv_merge.Node) -> bytes:
    return b' '.join(active(text[node.start:node.end]).split()).lower()


def rope_lines(text: bytes) -> int:
    body = active(text)
    return len(ROPE_LINE.findall(body)) + len(ROPE_INCLUDE.findall(body))


def wanted(text: bytes, node: kv_merge.Node) -> bool:
    body = active(text[node.start:node.end])
    return bool(ROPE_LINE.search(body) or (not node.block and ROPE_INCLUDE.search(body)))


def with_rope_lines(base: bytes, source: bytes) -> tuple[bytes, list[str], list[str]]:
    """base with the rope lines of the blocks of source it also has, each after the line it follows in source
    (at the start of the block when none of the lines before it exists in base). Returns the text, the blocks
    changed and the blocks of source with rope lines that base does not have."""
    inserts: list[tuple[int, int, bytes]] = []
    changed, absent, left_out = [], [], []

    def lines(at: int) -> int:
        end = base.find(b'\n', at)
        return len(base) if end < 0 else end + 1

    def fill(target: kv_merge.Node, block: kv_merge.Node, name: str):
        have: dict[bytes, list[kv_merge.Node]] = {}
        for child in target.children:
            have.setdefault(normal(base, child), []).append(child)
        added = False
        for k, child in enumerate(block.children):
            if not wanted(source, child) or normal(source, child) in have:
                continue
            if any(c.block for c in child.children):
                raise RopeError(f'{name}: rope lines deeper than an event of the block.')
            anchor = next((have[normal(source, before)][-1] for before in reversed(block.children[:k])
                           if normal(source, before) in have), None)
            at = lines(anchor.end) if anchor else lines(base.index(b'{', target.start))
            if at > target.close:
                raise RopeError(f'{name}: the block closes on the line of its last entry.')
            start = kv_merge._line_start(source, child.start)
            start = start if not source[start:child.start].strip() else child.start
            inserts.append((at, len(inserts), source[start:child.end] + b'\r\n'))
            added = True
        if added:
            changed.append(name)

    def walk(target: kv_merge.Node, block: kv_merge.Node, prefix: str):
        blocks: dict[str, list[kv_merge.Node]] = {}
        for child in target.children:
            if child.block:
                blocks.setdefault(child.key.lower(), []).append(child)
        seen: dict[str, int] = {}
        for child in block.children:
            if not child.block:
                continue
            key = child.key.lower()
            nth = seen[key] = seen.get(key, -1) + 1
            if not rope_lines(source[child.start:child.end]):
                continue
            same = blocks.get(key, [])
            if nth >= len(same):
                absent.append(prefix + child.key)
                left_out.append(rope_lines(source[child.start:child.end]))
            elif key in CONTAINERS:
                walk(same[nth], child, prefix + child.key + '/')
            else:
                fill(same[nth], child, prefix + child.key)

    walk(kv_merge.parse(base), kv_merge.parse(source), '')
    out = bytearray(base)
    for at, _order, line in sorted(inserts, reverse=True):
        out[at:at] = line
    if rope_lines(bytes(out)) < rope_lines(source) - sum(left_out):
        raise RopeError('Rope lines of the NA script were not carried.')
    return bytes(out), changed, absent


def with_only_kick(base: bytes, source: bytes) -> bytes:
    """base with the way out of Fiona's shield state that asks ONLY_KICK, after the ones it has."""
    def ways(text: bytes) -> list[kv_merge.Node]:
        node = kv_merge.parse(text)
        for key in KICK_STATE:
            node = next((c for c in node.children if c.block and c.key.lower() == key), None)
            if node is None:
                raise RopeError(f'No {key} block for the kick condition.')
        return [c for c in node.children if c.block and c.key.lower() == 'success_condition']

    new = [source[kv_merge._line_start(source, c.start):c.end] for c in ways(source) if ONLY_KICK in source[c.start:c.end]]
    have = ways(base)
    if len(new) != 1 or not have:
        raise RopeError(f'{len(new)} kick conditions in the NA script, {len(have)} ways out in the 1.69 one.')
    if any(ONLY_KICK in base[c.start:c.end] for c in have):
        return base
    at = base.index(b'\n', have[-1].end) + 1
    return base[:at] + new[0] + b'\r\n' + base[at:]


def blocks_only(source: bytes, names: tuple[str, ...]) -> bytes:
    """The top-level blocks `names` of an NA script, in their order there, as a script of their own."""
    root = kv_merge.parse(source)
    found = [c for c in root.children if c.block and c.key.lower() in names]
    if sorted(c.key.lower() for c in found) != sorted(names):
        raise RopeError(f'The NA script lacks {sorted(set(names) - {c.key.lower() for c in found})}.')
    return b''.join(source[c.start:c.end] + b'\r\n' for c in found)


def rope_group(source: bytes) -> bytes:
    """The NA's "rope" sequence group with only GROUP_SEQUENCES: the NA also lists every ladder sequence there,
    which would change how the 1.69 climbs (super armor, and the battle idle at the end)."""
    root = kv_merge.parse(source)
    group = next((c for c in root.children if c.block and c.key.lower() == 'rope'), None)
    if group is None:
        raise RopeError('The NA script has no rope group.')
    named = {c.value.lower() for c in group.children if c.key.lower() == 'sequence'}
    if not set(GROUP_SEQUENCES) <= named:
        raise RopeError('The NA rope group lacks chain sequences.')
    kept = [c for c in group.children if c.key.lower() != 'sequence' or c.value.lower() in GROUP_SEQUENCES]
    return b'"rope"\r\n{\r\n' + b''.join(b'\t' + source[c.start:c.end] + b'\r\n' for c in kept) + b'}\r\n'


def only_adds(base: bytes, changed: bytes) -> bool:
    """Whether every line of base is still in changed, in order."""
    rest = iter(changed.splitlines())
    return all(any(line == other for other in rest) for line in base.splitlines())


def merged(base: bytes, source: bytes, needles: tuple[str, ...]) -> bytes:
    out, report = kv_merge.merge(base, source, needles)
    if report['conflicts'] or not report['blocks'] + report['lines']:
        raise RopeError(f'Merge of {needles}: {report}.')
    return out


def event_scripts(root: Path, name: str, body: str) -> list[str]:
    """Event scripts of a class under a tree, by game path (without the sequence groups)."""
    folder = f'{ANIM}{body}/{name}'
    return sorted(f'{folder}/{p.name.lower()}' for p in (root / folder).glob('*.txt') if 'seqgroup' not in p.name.lower())


class Stage:
    def __init__(self, na_root: Path, lab_root: Path, miri_root: Path, out: Path):
        self.na_root, self.lab_root, self.miri_root, self.out = na_root, lab_root, miri_root, out
        self.files, self.replaces, self.merges = [], [], []
        self.absent: dict[str, list[str]] = {}

    def na(self, path: str) -> bytes:
        return (self.na_root / path).read_bytes()

    def write(self, path: str, data: bytes) -> dict:
        target = self.out / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        return {'sha256': sc.sha256(data), 'bytes': len(data)}

    def new(self, path: str, data: bytes, source: str):
        if (self.lab_root / path).exists():
            raise RopeError(f'The 1.69 already has {path}.')
        self.files.append({'path': path, 'source': source, 'source_sha256': sc.sha256(self.na(source)),
                           'converted': data != self.na(source), **self.write(path, data)})

    def replace(self, path: str, base: Path, data: bytes, source: str):
        original = base.read_bytes()
        if data == original:
            return
        self.replaces.append({'path': path, 'source': source, 'source_sha256': sc.sha256(original),
                              'in_169': (self.lab_root / path).exists(), **self.write('replace/' + path, data)})

    def merge(self, path: str, data: bytes, needles: tuple[str, ...], source: str):
        base = (self.lab_root / path).read_bytes()
        if not only_adds(base, merged(base, data, needles)):
            raise RopeError(f'{path}: the merge changes 1.69 lines.')
        self.write('merge/' + path, data)
        self.merges.append({'path': path, 'source': source, 'source_sha256': sc.sha256(self.na(source)),
                            'needles': list(needles)})

    def text(self, path: str, base: Path, source: str):
        original = base.read_bytes()
        data, _changed, absent = with_rope_lines(original, self.na(source))
        if path in (FIONA_STATES.format(''), FIONA_STATES.format('_ex')):
            data = with_only_kick(data, self.na(FIONA_STATES.format('')))
        if not only_adds(original, data):
            raise RopeError(f'{path}: a 1.69 line would be lost.')
        if absent:
            self.absent[path] = absent
        self.replace(path, base, data, f'{path} + rope lines of the NA {source}')

    def motions(self):
        for source, path, sequences in rope_motion.jobs():
            data = rope_motion.cut(self.na(source), sequences, rope_motion.model_label(path))
            distance, turn = rope_motion.largest_difference(data, self.na(source), sequences)
            if distance > 1e-3 or turn > 1e-3:
                raise RopeError(f'{path}: the animation differs from the NA ({distance}, {turn}).')
            self.new(path, data, source)
        for path, include in rope_motion.includes().items():
            base = self.lab_root / path
            data = base.read_bytes()
            have = {s.lower() for s in mdl_anim.Model(data).sequences}
            cut = mdl_anim.Model((self.out / include).read_bytes()).sequences
            if have & set(cut):
                raise RopeError(f'{path} already has {sorted(have & set(cut))}.')
            self.replace(path, base, mdl_anim.with_included_model(data, include), f'{path} + includemodel {include}')
        for suffix in ('', '_ex'):  # the Miri's containers are the NA's, whole
            path = f'{ANIM}female/miri/pc_miri_battle_motion{suffix}.mdl'
            file = self.miri_root / path
            if file.exists() and set(rope_motion.ROPE_SEQUENCES) - set(mdl_anim.Model(file.read_bytes()).sequences):
                raise RopeError(f'{path} lacks rope sequences.')

    def scripts(self):
        for name in CLASSES:
            for path in event_scripts(self.lab_root, name, rope_motion.BODIES[name]):
                if (self.na_root / path).exists():
                    self.text(path, self.lab_root / path, path)
            for suffix in ('', '_ex'):
                path = f'scripts/actionstate/player_action_state_{name}{suffix}.txt'
                self.text(path, self.lab_root / path, path)
        if self.miri_root.is_dir():
            for path in event_scripts(self.miri_root, 'miri', 'female') + [
                    f'scripts/actionstate/player_action_state_miri{e}.txt' for e in ('', '_ex')]:
                # her _ex scripts are staged from the full ones: the NA's are another class's (stage_na_class.extreme_scripts)
                self.text(path, self.miri_root / path, path.replace('_ex.txt', '.txt'))
            groups = self.miri_root / MIRI_GROUPS_EX
            group = rope_group(self.na(SOCIAL_GROUPS))
            self.replace(MIRI_GROUPS_EX, groups, merged(groups.read_bytes(), group, ('chain_move',)),
                         f'{MIRI_GROUPS_EX} + the rope group')

    def shared(self):
        self.merge(COMMON_MOTION, blocks_only(self.na(COMMON_MOTION), MOTION_BLOCKS), ('chain_move', 'rope_dash', 'hang_'), COMMON_MOTION)
        for path in (SOCIAL_GROUPS, *DELIA_GROUPS):
            self.merge(path, rope_group(self.na(path)), ('chain_move',), path)
        self.merge(ETC, self.na(ETC), ('s3ropeaction', 'hangidle', 'hangattack'), ETC)
        self.merge(SOUNDS, self.na(SOUNDS), ('action_chain_move',), SOUNDS)

    def dependencies(self) -> list[str]:
        """Bring what the staged scripts name and the 1.69 lacks; returns what neither tree has."""
        missing = set()
        exists = lambda p: (self.lab_root / p).exists() or (self.na_root / p).exists()  # noqa: E731
        queue = [(r['path'], (self.out / r['path']).read_bytes()) for r in self.files]
        queue.append((COMMON_MOTION, (self.out / 'merge' / COMMON_MOTION).read_bytes()))
        done = {r['path'] for r in self.files}
        while queue:
            path, data = queue.pop()
            needs = sc.dependencies(path, data, exists)
            if path in (EVENTS, COMMON_MOTION):
                needs = list(needs) + content.event_effects(data)
            for need in needs:
                if need in done or (self.lab_root / need).exists():
                    continue
                if not (self.na_root / need).exists():
                    missing.add(need)
                    continue
                done.add(need)
                source = rope_motion.v44(self.na(need))
                if need.endswith('.vtf'):
                    source = content.texture_standard.standardize(source)
                self.new(need, source, need)
                queue.append((need, source))
        return sorted(missing)


def stage(na_root: Path, lab_root: Path, miri_root: Path, out: Path) -> dict:
    work = Stage(na_root, lab_root, miri_root, out)
    work.motions()
    for path in NEW_FILES:
        work.new(path, work.na(path), path)
    work.scripts()
    work.shared()
    missing = work.dependencies()
    texts = content.content_text(work.na(content.TEXT_SOURCE), ('linkrope', 'revive_invincible_habitant_raid'))  # item; status of who falls
    (out / content.TEXT_FILE).write_bytes(json.dumps(texts, indent=0, ensure_ascii=False).encode('utf-8'))
    by_path = lambda r: r['path']  # noqa: E731
    manifest = {'format_version': 1, 'content': SLUG, 'text_tokens': len(texts), 'source_root': str(na_root), 'files': sorted(work.files, key=by_path),
                'replace': sorted(work.replaces, key=by_path), 'merge': sorted(work.merges, key=by_path),
                'missing': missing, 'blocks_not_in_169': dict(sorted(work.absent.items()))}
    (out / content.MANIFEST).write_bytes(json.dumps(manifest, indent=1).encode('utf-8'))
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--na-root', type=Path, default=sc.NA_ROOT)
    parser.add_argument('--lab-root', type=Path, default=sc.LAB_ROOT)
    parser.add_argument('--miri-root', type=Path, default=MIRI_ROOT)
    parser.add_argument('--out', type=Path, default=STAGED)
    args = parser.parse_args()
    try:
        manifest = stage(args.na_root, args.lab_root, args.miri_root, args.out)
    except (RopeError, mdl_anim.ModelError, kv_merge.MergeError, OSError) as error:
        print(json.dumps({'staged': False, 'error': str(error)}))
        return 2
    print(json.dumps({'staged': True, 'out': str(args.out),
                      **{k: len(manifest[k]) for k in ('files', 'replace', 'merge')}, 'missing': manifest['missing'],
                      'bytes': sum(r['bytes'] for k in ('files', 'replace') for r in manifest[k]),
                      'blocks_not_in_169': sum(map(len, manifest['blocks_not_in_169'].values()))}))
    return 0


if __name__ == '__main__':
    sys.exit(main())
