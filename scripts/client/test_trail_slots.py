import unittest

import trail_slots as ts


def trail(index, points='0 1 2 3 4 5'):
    return (f'\t\t\t\t"{index}"\n\t\t\t\t{{\n\t\t\t\t\t"material"\t"Effects/trail_{index}"\n'
            f'\t\t\t\t\t"attack_points"\t\t"{points}"\n\t\t\t\t}}\n')


def weapon(key, model, trails):
    return (f'\t\t"{key}"\n\t\t{{\n\t\t\t"viewmodel"\t"{model}"\n\t\t\t"playermodel"\t"{model}"\n'
            f'\t\t\t"TrailData"\n\t\t\t{{\n{"".join(trails)}\t\t\t}}\n\t\t}}\n')


SCRIPT = ('"WeaponData"\n{\n' + weapon('207', 'models/weapon/_monster/sword/sword_dullahan.mdl', [trail(0), trail(1), trail(2)])
          + weapon('208', 'models\\weapon\\_monster\\etc\\book.mdl', [trail(0)])
          + weapon('209', 'models/weapon/_monster/sword/four.mdl', [trail(i, '0 1 2 3') for i in range(4)]) + '}\n').encode()


class TrailSlotsTest(unittest.TestCase):
    def test_overflows_are_trails_times_the_point_range_over_twelve(self):
        self.assertEqual(ts.overflows(SCRIPT), [
            {'model': 'models/weapon/_monster/sword/sword_dullahan.mdl', 'trails': 3, 'range': 6},
            {'model': 'models/weapon/_monster/sword/four.mdl', 'trails': 4, 'range': 4}])

    def test_the_last_trails_of_a_named_weapon_go_until_it_fits(self):
        data, dropped = ts.limit_trails(SCRIPT, ('models/weapon/_monster/sword/sword_dullahan.mdl',))
        self.assertEqual(dropped, {'models/weapon/_monster/sword/sword_dullahan.mdl': [2]})
        blocks = {b['model']: b for b in ts.trail_blocks(data)}
        self.assertEqual([t[0] for t in blocks['models/weapon/_monster/sword/sword_dullahan.mdl']['trails']], [0, 1])
        self.assertEqual(len(blocks['models/weapon/_monster/sword/four.mdl']['trails']), 4)  # not named: untouched
        self.assertNotIn(b'trail_2"\n\t\t\t\t\t"attack_points"\t\t"0 1 2 3 4 5"', data)
        self.assertEqual(data.count(b'{'), data.count(b'}'))
        again, dropped = ts.limit_trails(data, ('models/weapon/_monster/sword/sword_dullahan.mdl',))
        self.assertEqual((again, dropped), (data, {}))

    def test_a_weapon_without_trail_data_is_an_error(self):
        with self.assertRaises(ts.TrailError):
            ts.limit_trails(SCRIPT, ('models/weapon/none.mdl',))

    def test_events_of_a_dropped_trail_point_at_a_kept_one(self):
        motion = (b'\t"352"\t"AE_WEAPON_ENABLE_TRAIL_POINT\t5 2"\n\t"357"\t"AE_WEAPON_DISABLE_TRAIL_POINT\t5 2"\n'
                  b'\t"10"\t"AE_WEAPON_ENABLE_TRAIL_POINT\t0 0"\n\t"11"\t"AE_WEAPON_ENABLE_TRAIL_POINT\t5 1"\n')
        data, count = ts.remap_trail_events(motion, {2: 1})
        self.assertEqual(count, 2)
        self.assertEqual(data, motion.replace(b'5 2', b'5 1'))


if __name__ == '__main__':
    unittest.main()
