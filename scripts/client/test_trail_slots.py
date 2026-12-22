import unittest
from pathlib import Path

import trail_slots as ts

NA_SCRIPTS = Path('F:/Games/vindictus/hfsExtracted/scripts')


def trail(index, points='0 1 2 3 4 5'):
    line = f'\t\t\t\t\t"attack_points"\t\t"{points}"\n' if points else ''
    return f'\t\t\t\t"{index}"\n\t\t\t\t{{\n\t\t\t\t\t"material"\t"Effects/trail_{index}"\n{line}\t\t\t\t}}\n'


def weapon(key, model, trails):
    return (f'\t\t"{key}"\n\t\t{{\n\t\t\t"viewmodel"\t"{model}"\n\t\t\t"playermodel"\t"{model}"\n'
            f'\t\t\t"TrailData"\n\t\t\t{{\n{"".join(trails)}\t\t\t}}\n\t\t}}\n')


SWORD = 'models/weapon/_monster/sword/sword_dullahan.mdl'
SCRIPT = ('"WeaponData"\n{\n' + weapon('207', SWORD, [trail(i) for i in range(3)])
          + weapon('208', 'models\\weapon\\_monster\\etc\\book.mdl', [trail(0, None)])
          + weapon('209', 'models/weapon/_monster/etc/ball.mdl', [trail(i, '0 1 2 3') for i in range(5)])
          + weapon('210', 'models/weapon/_monster/sword/four.mdl', [trail(i) for i in range(4)]) + '}\n').encode()


class TrailSlotsTest(unittest.TestCase):
    def test_the_blocks_name_the_model_and_the_points_of_each_trail(self):
        blocks = ts.trail_blocks(SCRIPT)
        self.assertEqual([(b['model'].rsplit('/', 1)[1], len(b['trails'])) for b in blocks],
                         [('sword_dullahan.mdl', 3), ('book.mdl', 1), ('ball.mdl', 5), ('four.mdl', 4)])
        self.assertEqual(blocks[1]['trails'], [[0]])  # no attack_points: point 0
        with self.assertRaises(ts.TrailError):
            ts.trail_blocks(b'"TrailData" { "0" {')

    def test_the_highest_slot_follows_the_cut_of_the_client(self):
        sword = [list(range(6))] * 3
        self.assertEqual(ts.highest_slot(sword, 12), 13)  # what closed the 1.69
        self.assertEqual(ts.highest_slot(sword), 17)
        self.assertEqual(ts.highest_slot([[2, 3], [2, 3]]), 3)  # the lowest point is slot 0
        self.assertEqual(ts.highest_slot([[]]), -1)

    def test_only_a_slot_outside_the_list_is_an_overflow(self):
        # 5 x 4 = 20 is over 18, but the cut keeps every slot inside; 4 x 6 is cut to 4 per trail and reaches 17
        self.assertEqual(ts.overflows(SCRIPT), [])
        self.assertEqual([o['highest_slot'] for o in ts.overflows(SCRIPT, 12)], [13, 14])

    @unittest.skipUnless(NA_SCRIPTS.is_dir(), 'needs the extracted NA files')
    def test_no_na_weapon_script_goes_over_the_list(self):
        scripts = sorted(NA_SCRIPTS.glob('weapon_*.txt'))
        self.assertGreater(len(scripts), 20)
        self.assertEqual({s.name: found for s in scripts if s.name not in ts.OWN_LIST
                          and (found := ts.overflows(s.read_bytes()))}, {})


if __name__ == '__main__':
    unittest.main()
