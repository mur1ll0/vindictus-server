"""The rope hook ("linkrope") sequences of the NA client as small v44 models the 1.69 motion models include.

The NA keeps them in two places (docs of the analysis: .cache/verification/rope-words.md):
  - the 17 rope_* sequences in the battle motion of each class (IDST v45, 19-30 MB);
  - chain_move_*, rope_dash and hang_* in models/npc/s3_actor/pc_actor_motion_<body>.mdl (v44), the models that
    `cc_modify_motion_mdl_by_cutscene meer` adds to the player; the 1.69 has the same four files with 16
    sequences and the same command.
cut() rebuilds a model with only the wanted sequences: same skeleton, attachments, hitboxes, IK chains,
pose parameters and transition nodes, and only the animations, movements, IK rules, weight lists and pose
keys those sequences use, byte for byte. The 1.69 models are not merged with the NA's: they gain one
includemodel (mdl_anim.with_included_model) and keep every sequence of theirs. The include goes in the
battle motion containers, not in the player model: the game takes the motion model from its own table
(battle, battle _ex) and the 1.69's Kalok already includes his duel motion from there.

  rope_motion.py <NA files> <1.69 files> <out folder>    (writes and verifies the cut models)
"""
from __future__ import annotations
import argparse
import math
import struct
import sys
from pathlib import Path

import mdl_anim
import mdl_v45_to_v44
from mdl_anim import ModelError, cstr, i32

ROPE_SEQUENCES = ('rope_aim_begin', 'rope_aim_begin_with_holding', 'rope_aim_during', 'rope_aim_end', 'rope_cancel',
                  'rope_idle', 'rope_idle_slack', 'rope_idle_taut', 'rope_run', 'rope_snatch_boss', 'rope_snatch_prop',
                  'rope_snatch_zacco', 'rope_snatch_zacco_raise', 'rope_throw_immediately', 'rope_walk_slack',
                  'rope_walk_taut', 'rope_withdraw')
CHAIN_SEQUENCES = ('chain_move_begin', 'chain_move_during', 'chain_move_end', 'chain_move_cancle',
                   'chain_move_begin_b', 'chain_move_during_b', 'chain_move_end_b', 'rope_dash',
                   'hang_idle', 'hang_attack')  # in the claws of the Abomination
BODIES = {'lethita': 'male', 'fiona': 'female', 'evy': 'female', 'kalok': 'male', 'kay': 'male', 'vella': 'female',
          'hurk': 'male', 'lynn': 'female', 'arisha': 'female', 'hagie': 'male', 'delia': 'female'}
ACTORS = ('base', 'female', 'hurk', 'kalok')
# Folders the 1.69 does not have: its engine reads them from a pack of their own (C4 MI6).
CLASS_MODEL = 'models/player/_anim/rope/pc_{}_rope_motion.mdl'
ACTOR_MODEL = 'models/npc/s3_actor/rope/pc_actor_rope_motion_{}.mdl'

HEADER = 408
NAME_AT, NAME_SIZE = 12, 64
# mstudioanimdesc_t: name and the relative offsets of its data; what this module does not carry is refused.
ANIM_DATA = {'movement': (20, 24), 'data': (None, 56), 'ikrule': (60, 64)}
ANIM_REFUSED = {'animblock': 52, 'animblockikrule': 68, 'localhierarchy': 72, 'sectionframes': 84}
IK_STRIDE, IK_COMPRESSED, IK_ERROR, IK_ATTACHMENT = 152, 60, 72, 120
# mstudioseqdesc_t
SEQ_GRID, SEQ_BLENDS, SEQ_WEIGHTS, SEQ_POSEKEYS = 60, 56, 156, 160
SEQ_REFUSED = {'events': 24, 'movement': 64, 'autolayers': 148, 'iklocks': 164, 'keyvalues': 176, 'cycleposes': 180}
BONE_POINTERS = (0, 168, 176)  # name, procedural data, surface property


def class_source(name: str) -> str:
    return f'models/player/_anim/{BODIES[name]}/{name}/pc_{name}_battle_motion.mdl'


def actor_source(body: str) -> str:
    return f'models/npc/s3_actor/pc_actor_motion_{body}.mdl'


def v44(data: bytes) -> bytes:
    return mdl_v45_to_v44.convert(data) if mdl_v45_to_v44.is_v45(data) else data


class Cutter:
    def __init__(self, data: bytes):
        self.model = mdl_anim.Model(data)
        self.data = data
        self.anims_at, self.seqs_at = i32(data, mdl_anim.ANIMS_AT + 4), i32(data, mdl_anim.SEQS_AT + 4)
        anims, seqs = i32(data, mdl_anim.ANIMS_AT), i32(data, mdl_anim.SEQS_AT)
        if not (HEADER <= self.anims_at or HEADER > self.anims_at >= 0x180) or self.anims_at >= self.seqs_at:
            raise ModelError('Unexpected order of the animation and sequence descriptions.')
        after = self.seqs_at + mdl_anim.SEQ_STRIDE * seqs
        self.tail = min((i32(data, at) for _c, at in mdl_v45_to_v44.COUNT_INDEX.values() if i32(data, at) >= after),
                        default=len(data))
        for name, (_c, at) in mdl_v45_to_v44.COUNT_INDEX.items():
            if self.anims_at < i32(data, at) < self.tail and name != 'localseq':
                raise ModelError(f'{name} lies among the animation data.')
        # Every known start inside the middle of the file: a block of data ends where the next one starts.
        starts = {self.anims_at, self.seqs_at, self.tail}
        for ad in self.model.anims:
            starts.add(ad + i32(data, ad + 4))
            for count_at, at in ANIM_DATA.values():
                if i32(data, ad + at) and (count_at is None or i32(data, ad + count_at)):
                    starts.add(ad + i32(data, ad + at))
            for rule in self.rules(ad):
                starts.update(rule + i32(data, rule + at) for at in (IK_COMPRESSED, IK_ERROR, IK_ATTACHMENT) if i32(data, rule + at))
        for sd in self.model.sequences.values():
            starts.update(sd + i32(data, sd + at) for at in (4, 8, 28, SEQ_GRID, SEQ_WEIGHTS, SEQ_POSEKEYS, 64, 152, 168, 172, 180)
                          if i32(data, sd + at))
        self.starts = sorted(s for s in starts if s <= self.tail)

    def rules(self, ad: int) -> list[int]:
        at = ad + i32(self.data, ad + 64)
        return [at + IK_STRIDE * k for k in range(i32(self.data, ad + 60))] if i32(self.data, ad + 64) else []

    def block(self, at: int, size: int = 0) -> bytes:
        """The data that starts at `at`, up to the next known start (at least size bytes)."""
        end = next((s for s in self.starts if s > at), self.tail)
        if not self.anims_at < at < self.tail or end - at < size:
            raise ModelError(f'Bad data block at {at}.')
        return self.data[at:end]

    def cut(self, keep, name: str) -> bytes:
        data, model = self.data, self.model
        missing = [s for s in keep if s not in model.sequences]
        if missing:
            raise ModelError(f'No sequences {missing}.')
        wanted = [(s, at) for s, at in model.sequences.items() if s in set(keep)]
        grids, used = {}, set()
        for sequence, sd in wanted:
            for what, at in SEQ_REFUSED.items():
                if i32(data, sd + at):
                    raise ModelError(f'{sequence}: {what} are not carried by the cut.')
            grids[sd] = struct.unpack_from(f'<{i32(data, sd + SEQ_BLENDS)}h', data, sd + i32(data, sd + SEQ_GRID))
            used.update(grids[sd])
        order = sorted(used)
        if not order or not 0 <= order[0] <= order[-1] < len(model.anims):
            raise ModelError('A sequence without its animation.')

        out = bytearray(data[:self.anims_at])
        new_anims = len(out)
        out += b'\0' * (mdl_anim.ANIM_STRIDE * len(order))
        pool, tail_refs = {}, []  # strings and shared blocks already written; fields that point into the tail

        def place(block: bytes, old: int) -> int:
            out.extend(b'\0' * ((old - len(out)) % 16))  # the alignment it had
            out.extend(block)
            return len(out) - len(block)

        def link(field_at: int, owner: int, old: int, block=None):
            """Point the relative offset at field_at (of the structure at owner) at the copy of old."""
            if old >= self.tail:
                tail_refs.append((field_at, owner, old))
                return
            if old not in pool:
                pool[old] = place(self.block(old) if block is None else block, old)
            struct.pack_into('<i', out, field_at, pool[old] - owner)

        def text(field_at: int, owner: int, old_owner: int, old_field: int):
            old = old_owner + i32(data, old_field)
            link(field_at, owner, old, cstr(data, old).encode('latin-1') + b'\0')

        for k in range(len(model.bones)):  # names kept after the descriptions move with them
            at = i32(data, mdl_anim.BONES_AT + 4) + mdl_anim.BONE_STRIDE * k
            for field in BONE_POINTERS:
                if i32(data, at + field) and at + i32(data, at + field) >= self.anims_at:
                    text(at + field, at, at, at + field)
        self.prefix_names(text)

        for k, index in enumerate(order):
            ad, at = model.anims[index], new_anims + mdl_anim.ANIM_STRIDE * k
            for what, field in ANIM_REFUSED.items():
                if i32(data, ad + field):
                    raise ModelError(f'{cstr(data, ad + i32(data, ad + 4))}: {what} is not carried by the cut.')
            out[at:at + mdl_anim.ANIM_STRIDE] = data[ad:ad + mdl_anim.ANIM_STRIDE]
            struct.pack_into('<i', out, at, -at)
            text(at + 4, at, ad, ad + 4)
            for what, (count_at, field) in ANIM_DATA.items():
                count = 1 if count_at is None else i32(data, ad + count_at)
                if not count or not i32(data, ad + field):
                    struct.pack_into('<i', out, at + field, 0)
                    continue
                old = ad + i32(data, ad + field)
                if what == 'ikrule':
                    rules = place(data[old:old + IK_STRIDE * count], old)
                    struct.pack_into('<i', out, at + field, rules - at)
                    for r in range(count):
                        old_rule, rule = old + IK_STRIDE * r, rules + IK_STRIDE * r
                        if i32(data, old_rule + IK_ERROR):
                            raise ModelError('Uncompressed IK errors are not carried by the cut.')
                        if i32(data, old_rule + IK_COMPRESSED):
                            link(rule + IK_COMPRESSED, rule, old_rule + i32(data, old_rule + IK_COMPRESSED))
                        if i32(data, old_rule + IK_ATTACHMENT):
                            text(rule + IK_ATTACHMENT, rule, old_rule, old_rule + IK_ATTACHMENT)
                else:
                    link(at + field, at, old)

        out += b'\0' * (-len(out) % 16)
        new_seqs = len(out)
        out += b'\0' * (mdl_anim.SEQ_STRIDE * len(wanted))
        for k, (_sequence, sd) in enumerate(wanted):
            at = new_seqs + mdl_anim.SEQ_STRIDE * k
            out[at:at + mdl_anim.SEQ_STRIDE] = data[sd:sd + mdl_anim.SEQ_STRIDE]
            struct.pack_into('<i', out, at, -at)
            for field in (4, 8):
                text(at + field, at, sd, sd + field)
            struct.pack_into('<i', out, at + 28, 0)  # no events
            struct.pack_into('<i', out, at + 152, 0)  # no autolayers
            struct.pack_into('<i', out, at + 168, 0)  # no IK locks
            struct.pack_into('<i', out, at + 172, 0)  # no key values
            grid = struct.pack(f'<{len(grids[sd])}h', *(order.index(a) for a in grids[sd]))
            struct.pack_into('<i', out, at + SEQ_GRID, place(grid, 0) - at)
            weights = sd + i32(data, sd + SEQ_WEIGHTS)
            size = 4 * len(model.bones)
            if i32(data, sd + SEQ_WEIGHTS):
                link(at + SEQ_WEIGHTS, at, weights, self.data[weights:weights + size])
            if i32(data, sd + SEQ_POSEKEYS):
                keys = sd + i32(data, sd + SEQ_POSEKEYS)
                size = 4 * sum(struct.unpack_from('<2i', data, sd + 68))
                link(at + SEQ_POSEKEYS, at, keys, self.data[keys:keys + size])

        out += b'\0' * ((self.tail - len(out)) % 16)
        shift = len(out) - self.tail
        out += data[self.tail:]
        for field_at, owner, old in tail_refs:
            struct.pack_into('<i', out, field_at, old + shift - owner)
        for count_at, index_at in mdl_v45_to_v44.COUNT_INDEX.values():
            if i32(data, index_at) >= self.tail:
                struct.pack_into('<i', out, index_at, i32(data, index_at) + shift)
        for table in ('cdtexture', 'localnodename'):  # arrays of offsets from the start of the file
            count_at, index_at = mdl_v45_to_v44.COUNT_INDEX[table]
            at = i32(out, index_at)
            for k in range(i32(out, count_at) if at else 0):
                if i32(out, at + 4 * k) >= self.tail:
                    struct.pack_into('<i', out, at + 4 * k, i32(out, at + 4 * k) + shift)
        struct.pack_into('<ii', out, mdl_anim.ANIMS_AT, len(order), new_anims)
        struct.pack_into('<ii', out, mdl_anim.SEQS_AT, len(wanted), new_seqs)
        struct.pack_into('<ii', out, mdl_anim.INCLUDES_AT, 0, 0)
        label = name.encode('latin-1')
        if len(label) >= NAME_SIZE:
            raise ModelError(f'Model name too long: {name}.')
        out[NAME_AT:NAME_AT + NAME_SIZE] = label.ljust(NAME_SIZE, b'\0')
        struct.pack_into('<i', out, mdl_anim.LENGTH_AT, len(out))
        return bytes(out)

    def prefix_names(self, text):
        """Names of the attachments and hitboxes, whose structures come before the animations."""
        data = self.data
        def move(owner, field):
            if i32(data, owner + field) and owner + i32(data, owner + field) >= self.anims_at:
                text(owner + field, owner, owner, owner + field)
        count, at = i32(data, 240), i32(data, 244)
        for k in range(count if at < self.anims_at else 0):
            move(at + 92 * k, 0)
        count, at = i32(data, 172), i32(data, 176)
        for k in range(count if at < self.anims_at else 0):
            sets = at + 12 * k
            move(sets, 0)
            for b in range(i32(data, sets + 4)):
                move(sets + i32(data, sets + 8) + 68 * b, 32)


def cut(data: bytes, keep, name: str) -> bytes:
    """A v44 model named `name` with only the sequences keep of the model data (v44 or v45)."""
    return Cutter(v44(data)).cut(keep, name)


# ---- verification --------------------------------------------------------------------------------
def grid(model: mdl_anim.Model, sequence: str) -> list[int]:
    data, sd = model.data, model.sequences[sequence]
    return [model.anims[a] for a in struct.unpack_from(f'<{i32(data, sd + SEQ_BLENDS)}h', data, sd + i32(data, sd + SEQ_GRID))]


def largest_difference(a: bytes, b: bytes, sequences) -> tuple[float, float]:
    """Largest distance and quaternion distance between the world transforms of every bone of model a in
    models a and b, at the first, middle and last frame of every animation of the sequences."""
    ma, mb = mdl_anim.Model(v44(a)), mdl_anim.Model(v44(b))
    pairs = [(k, mb.bone(bone['name'])) for k, bone in enumerate(ma.bones)]
    worst = (0.0, 0.0)
    for sequence in sequences:
        left, right = grid(ma, sequence), grid(mb, sequence)
        if len(left) != len(right):
            raise ModelError(f'{sequence}: another blend grid.')
        for ad, bd in zip(left, right):
            frames = i32(ma.data, ad + 16)
            if frames != i32(mb.data, bd + 16):
                raise ModelError(f'{sequence}: another number of frames.')
            ea, eb = ma.entries(ad), mb.entries(bd)
            for frame in sorted({0, frames // 2, frames - 1}):
                for x, y in pairs:
                    p, q = ma.world(ad, x, frame, ea)
                    r, s = mb.world(bd, y, frame, eb)
                    worst = (max(worst[0], math.dist(p, r)), max(worst[1], mdl_anim.q_distance(q, s)))
    return worst


def skeleton_differences(source: bytes, target: bytes) -> list[str]:
    """What the skeleton of source has and target does not have equal: missing bones, other parents or rest poses."""
    a, b = mdl_anim.Model(v44(source)), mdl_anim.Model(v44(target))
    known = {bone['name']: bone for bone in b.bones}
    parent = lambda model, bone: model.bones[bone['parent']]['name'] if bone['parent'] >= 0 else None
    out = []
    for bone in a.bones:
        other = known.get(bone['name'])
        if other is None:
            out.append(f"missing {bone['name']}")
        elif parent(a, bone) != parent(b, other):
            out.append(f"parent {bone['name']}")
        elif math.dist(bone['pos'], other['pos']) > 1e-3 or mdl_anim.q_distance(bone['quat'], other['quat']) > 1e-5:
            out.append(f"rest pose {bone['name']}")
    return out


def jobs() -> list[tuple[str, str, tuple[str, ...]]]:
    """(source game path, cut model game path, sequences) of every model this module writes."""
    return ([(class_source(c), CLASS_MODEL.format(c), ROPE_SEQUENCES) for c in BODIES]
            + [(actor_source(b), ACTOR_MODEL.format(b), CHAIN_SEQUENCES) for b in ACTORS])


def includes() -> dict[str, str]:
    """1.69 motion model -> cut model it must include."""
    out = {}
    for c in BODIES:
        for suffix in ('', '_ex'):
            out[class_source(c).replace('_motion.mdl', f'_motion{suffix}.mdl')] = CLASS_MODEL.format(c)
    out.update({actor_source(b): ACTOR_MODEL.format(b) for b in ACTORS})
    return out


def model_label(path: str) -> str:
    """The name field of studiohdr_t: the path relative to models/, as the game's own files have it."""
    return path[len('models/'):]


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('source', type=Path)
    parser.add_argument('base', type=Path)
    parser.add_argument('out', type=Path)
    args = parser.parse_args()
    bad = 0
    for source, path, sequences in jobs():
        data = (args.source / source).read_bytes()
        made = cut(data, sequences, model_label(path))
        distance, turn = largest_difference(made, data, sequences)
        bones = skeleton_differences(made, (args.base / source).read_bytes())
        bad += distance > 1e-3 or turn > 1e-3
        print(f'{path}: {len(made)} bytes, {len(sequences)} sequences, difference {distance:.6f}/{turn:.6f}, skeleton {bones or "equal"}')
        target = args.out / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(made)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
