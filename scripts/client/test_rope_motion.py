import math
import struct
import unittest

import mdl_anim as a
import rope_motion as r
from test_mdl_anim import BASE_POS, BONES, synthetic

FRAMES = 5


def track(seed: int) -> dict[int, tuple]:
    return {bone: ([(0.01 * f * (bone + 1), 0.02 * seed, -0.01 * f) for f in range(FRAMES)],
                   [tuple(c + 0.25 * f * seed for c in BASE_POS[bone]) for f in range(FRAMES)]) for bone in range(len(BONES))}


def source_model() -> bytes:
    """Four sequences; `walk` blends the animations of `walk` and `run`, with pose keys, an IK rule and a weight
    list it shares with `idle`, and the file ends with a transition node table, as the game's."""
    data = bytearray(synthetic({'idle': track(1), 'other': track(2), 'walk': track(3), 'run': track(4)}))
    model = a.Model(bytes(data))

    def put(owner: int, field: int, raw: bytes):
        data.extend(b'\0' * (-len(data) % 4))
        struct.pack_into('<i', data, owner + field, len(data) - owner)
        data.extend(raw)

    walk, idle = model.sequences['walk'], model.sequences['idle']
    struct.pack_into('<i', data, walk + r.SEQ_BLENDS, 2)
    struct.pack_into('<2i', data, walk + 68, 2, 1)
    put(walk, r.SEQ_GRID, struct.pack('<2h', 3, 2))
    put(walk, r.SEQ_POSEKEYS, struct.pack('<3f', -1.0, 1.0, 0.0))
    put(walk, r.SEQ_WEIGHTS, struct.pack('<4f', 1.0, 0.5, 0.25, 0.0))
    struct.pack_into('<i', data, idle + r.SEQ_WEIGHTS, walk + a.i32(data, walk + r.SEQ_WEIGHTS) - idle)
    ad = model.anims[2]
    struct.pack_into('<i', data, ad + 60, 1)
    put(ad, 64, struct.pack('<2i', 7, 1).ljust(r.IK_STRIDE, b'\0'))
    rule = ad + a.i32(data, ad + 64)
    put(rule, r.IK_COMPRESSED, b'compressed error')
    data.extend(b'\0' * (-len(data) % 4))
    table = len(data)
    data.extend(struct.pack('<i', table + 4) + b'node\0\0\0\0')
    struct.pack_into('<i', data, 248, 1)
    struct.pack_into('<i', data, 256, table)
    struct.pack_into('<ii', data, a.INCLUDES_AT, 1, table)
    struct.pack_into('<i', data, a.LENGTH_AT, len(data))
    return bytes(data)


class RopeMotionTests(unittest.TestCase):
    def setUp(self):
        self.data = source_model()
        self.made = r.cut(self.data, ('walk', 'idle'), 'player/x.mdl')
        self.model = a.Model(self.made)

    def test_only_the_wanted_sequences_and_their_animations_stay(self):
        self.assertEqual(list(self.model.sequences), ['idle', 'walk'])
        self.assertEqual([a.cstr(self.made, at + a.i32(self.made, at + 4)) for at in self.model.anims], ['@idle', '@walk', '@run'])
        self.assertEqual([b['name'] for b in self.model.bones], list(BONES))
        self.assertLess(len(self.made), len(self.data))
        self.assertEqual(a.i32(self.made, a.LENGTH_AT), len(self.made))
        self.assertEqual(a.included_models(self.made), [])
        self.assertEqual(a.cstr(self.made, r.NAME_AT), 'player/x.mdl')

    def test_every_transform_equals_the_source(self):
        distance, turn = r.largest_difference(self.made, self.data, ('idle', 'walk'))
        self.assertEqual((distance, round(turn, 6)), (0.0, 0.0))

    def test_a_wrong_animation_is_noticed(self):
        renamed = bytearray(self.made)
        grid = self.model.sequences['walk'] + a.i32(self.made, self.model.sequences['walk'] + r.SEQ_GRID)
        struct.pack_into('<2h', renamed, grid, 1, 2)  # the two blends exchanged
        self.assertGreater(r.largest_difference(bytes(renamed), self.data, ('walk',))[0], 0.1)

    def test_blend_grid_pose_keys_and_shared_weights_follow(self):
        walk, idle = self.model.sequences['walk'], self.model.sequences['idle']
        at = lambda owner, field: owner + a.i32(self.made, owner + field)
        self.assertEqual(struct.unpack_from('<2h', self.made, at(walk, r.SEQ_GRID)), (2, 1))
        self.assertEqual(struct.unpack_from('<3f', self.made, at(walk, r.SEQ_POSEKEYS)), (-1.0, 1.0, 0.0))
        self.assertEqual(struct.unpack_from('<4f', self.made, at(walk, r.SEQ_WEIGHTS)), (1.0, 0.5, 0.25, 0.0))
        self.assertEqual(at(walk, r.SEQ_WEIGHTS), at(idle, r.SEQ_WEIGHTS))

    def test_ik_rules_and_the_tables_after_the_sequences_follow(self):
        ad = self.model.anims[1]
        rule = ad + a.i32(self.made, ad + 64)
        self.assertEqual(struct.unpack_from('<2i', self.made, rule), (7, 1))
        error = rule + a.i32(self.made, rule + r.IK_COMPRESSED)
        self.assertEqual(self.made[error:error + 16], b'compressed error')
        self.assertEqual(a.cstr(self.made, a.i32(self.made, a.i32(self.made, 256))), 'node')

    def test_what_the_cut_does_not_carry_is_refused(self):
        with self.assertRaises(a.ModelError):
            r.cut(self.data, ('missing',), 'x.mdl')
        walk = a.Model(self.data).sequences['walk']
        for field in (r.SEQ_REFUSED['autolayers'], r.SEQ_REFUSED['events']):
            data = bytearray(self.data)
            struct.pack_into('<i', data, walk + field, 1)
            with self.assertRaises(a.ModelError):
                r.cut(bytes(data), ('walk',), 'x.mdl')
            r.cut(bytes(data), ('idle',), 'x.mdl')  # another sequence's layers do not matter
        with self.assertRaises(a.ModelError):
            r.cut(self.data, ('walk',), 'x' * 64)

    def test_skeleton_differences(self):
        self.assertEqual(r.skeleton_differences(self.made, self.data), [])
        moved = bytearray(self.data)
        bones = a.i32(self.data, a.BONES_AT + 4)
        struct.pack_into('<f', moved, bones + a.BONE_STRIDE + 32, math.pi)
        struct.pack_into('<i', moved, bones + 3 * a.BONE_STRIDE + 4, 0)
        self.assertEqual(r.skeleton_differences(self.made, bytes(moved)), [f'rest pose {BONES[1]}', f'parent {BONES[3]}'])

    def test_jobs_and_includes_name_the_same_models(self):
        made = {path for _source, path, _sequences in r.jobs()}
        self.assertEqual(set(r.includes().values()), made)
        self.assertEqual(len(r.includes()), 2 * len(r.BODIES) + len(r.ACTORS))
        self.assertTrue(all(len(r.model_label(p)) < r.NAME_SIZE for p in made))


if __name__ == '__main__':
    unittest.main()
