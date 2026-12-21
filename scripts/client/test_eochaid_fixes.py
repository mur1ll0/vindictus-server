import pathlib
import unittest

import eochaid_fixes as fixes
import kv_merge

LAB = pathlib.Path(__file__).resolve().parents[2] / '.cache/play-client/hfs_extracted'

VARIATIONS = b'''"npc_variations"\r
{\r
\t"npc_eochaid"\r
\t{\r
\t\t"general"\r
\t\t{\r
\t\t\t"mode_change_lv1"\r
\t\t\t{\r
\t\t\t\t"weight"\t"0"\r
\t\t\t\t"exit_conditions"\r
\t\t\t\t{\r
\t\t\t\t\t"value"\t"hp_percentage less 30"\r
\t\t\t\t}\r
\t\t\t\t"exit_mode"\t"mode_pm_lv1"\r
\t\t\t}\r
\t\t\t"mode_pm_lv1"\r
\t\t\t{\r
\t\t\t\t"weight"\t"0"\r
\t\t\t\t"enter_conditions"\r
\t\t\t\t{\r
\t\t\t\t\t"do_action"\t"eochaid_pm_climb_end"\r
\t\t\t\t\t"do_action"\t"eochaid_pm_climb_end_01"\r
\t\t\t\t}\r
\t\t\t\t"exit_conditions"\r
\t\t\t\t{\r
\t\t\t\t\t"value"\t"hp_percentage less 30"\r
\t\t\t\t}\r
\t\t\t\t"exit_mode"\t"mode_change_lv2"\r
\t\t\t}\r
\t\t}\r
\t\t"general"\r
\t\t{\r
\t\t\t"difficulty"\t"999"\r
\t\t}\r
\t}\r
}\r
'''

MOTION = b'''"eochaid_pm_change_lv1"
{
\t"1"
\t{
\t\t"event"\t"AE_SV_TELEPATHY\t#Heroes_Message_eochaid_change_lv1"
\t\t"is_finally"\t"1"
\t}
\t"0"\t"AE_CL_PLAYSOUND\teochaid.threat.pm"
}
"eochaid_pm_change_lv2"
{
\t"1"\t"AE_ENABLE_TRIGGER\ttrigger_givehook1"
\t"1"\t"AE_ENABLE_TRIGGER\ttrigger_givehook2"
}
'''


def block(node, *path):
    for key in path:
        node = next(c for c in node.children if c.block and c.key == key)
    return node


class VariationsTest(unittest.TestCase):
    def test_infection_mode_exits_after_its_action_and_the_climb_condition_goes(self):
        out = fixes.variations(VARIATIONS)
        general = block(kv_merge.parse(out), 'npc_variations', 'npc_eochaid', 'general')
        change = block(general, 'mode_change_lv1', 'exit_conditions')
        self.assertEqual([(c.key, c.value) for c in change.children], [('do_action', 'eochaid_pm_change_lv1')])
        pm = block(general, 'mode_pm_lv1')
        self.assertEqual([c.key for c in pm.children], ['weight', 'exit_conditions', 'exit_mode'])
        # the 30 % exit of mode_pm_lv1 and everything else stay; only these two places change
        self.assertEqual(out.count(b'hp_percentage less 30'), 1)
        self.assertEqual(VARIATIONS.replace(b'"value"\t"hp_percentage less 30"', b'"do_action"\t"eochaid_pm_change_lv1"', 1)
                         .replace(b'\t\t\t\t"enter_conditions"\r\n\t\t\t\t{\r\n\t\t\t\t\t"do_action"\t"eochaid_pm_climb_end"\r\n'
                                  b'\t\t\t\t\t"do_action"\t"eochaid_pm_climb_end_01"\r\n\t\t\t\t}\r\n', b''), out)

    def test_twice_is_once(self):
        self.assertIsNone(fixes.variations(fixes.variations(VARIATIONS)))

    def test_another_exit_is_refused(self):
        with self.assertRaises(fixes.FixError):
            fixes.variations(VARIATIONS.replace(b'"value"\t"hp_percentage less 30"\r\n\t\t\t\t}\r\n\t\t\t\t"exit_mode"\t"mode_pm_lv1"',
                                                b'"value"\t"hp_percentage less 50"\r\n\t\t\t\t}\r\n\t\t\t\t"exit_mode"\t"mode_pm_lv1"'))

    @unittest.skipUnless((LAB / fixes.VARIATIONS).is_file(), 'needs the extracted 1.69 scripts')
    def test_the_169_file(self):
        data = (LAB / fixes.VARIATIONS).read_bytes()
        out = fixes.variations(data)
        self.assertIsNotNone(out)
        self.assertIsNone(fixes.variations(out))
        self.assertEqual(len(data) - len(out) > 0, True)
        self.assertEqual(out.count(b'eochaid_pm_climb_end_01'), data.count(b'eochaid_pm_climb_end_01') - 1)


class MotionTest(unittest.TestCase):
    def test_the_infection_enables_both_supply_boxes(self):
        out = fixes.motion(MOTION)
        lv1 = block(kv_merge.parse(out), 'eochaid_pm_change_lv1')
        triggers = [c.value for c in lv1.children if not c.block and c.value.startswith('AE_ENABLE_TRIGGER')]
        self.assertEqual(triggers, ['AE_ENABLE_TRIGGER\ttrigger_givehook1', 'AE_ENABLE_TRIGGER\ttrigger_givehook2'])
        self.assertTrue(out.endswith(MOTION[MOTION.index(b'"eochaid_pm_change_lv2"'):]))
        self.assertIsNone(fixes.motion(out))

    def test_without_the_lv2_boxes_nothing_is_invented(self):
        with self.assertRaises(fixes.FixError):
            fixes.motion(MOTION.replace(b'AE_ENABLE_TRIGGER', b'AE_DISABLE_TRIGGER'))

    @unittest.skipUnless((LAB / fixes.MOTION).is_file(), 'needs the extracted 1.69 models')
    def test_the_169_file(self):
        data = (LAB / fixes.MOTION).read_bytes()
        out = fixes.motion(data)
        self.assertIsNotNone(out)
        self.assertIsNone(fixes.motion(out))
        self.assertEqual(out.count(b'AE_ENABLE_TRIGGER\ttrigger_givehook1'), 2)
        self.assertIn(b'\r\n' if b'\r\n' in data else b'\n', out)


if __name__ == '__main__':
    unittest.main()
