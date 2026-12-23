import pathlib
import unittest

import bsp_entities
import eochaid_fixes as fixes
import kv_merge
from test_bsp_entities import bsp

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
\t\t\t"mode_attack_lv1"\r
\t\t\t{\r
\t\t\t\t"weight"\t"0"\r
\t\t\t\t"exit_conditions"\r
\t\t\t\t{\r
\t\t\t\t\t"lasted_over"\t"mode_attack_lv1 90"\r
\t\t\t\t}\r
\t\t\t}\r
\t\t\t"weak_point_0"\r
\t\t\t{\r
\t\t\t\t"points"\r
\t\t\t\t{\r
\t\t\t\t}\r
\t\t\t\t"num_flinches_to_break"\t"1"\r
\t\t\t\t"flinch_sequence"\t""\r
\t\t\t\t"action_filter"\t"hookshot"\r
\t\t\t\t"drop_item"\t"1"\r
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
"eochaid_set_pm_mode"
{
\t"0"
\t{
\t\t"event"\t"AE_NPC_ENABLE_SUPER_ARMOR_NO_DOWN_MODE"
\t\t"is_finally"\t"1"
\t}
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
        # the 30 % exit of mode_pm_lv1 and everything else before the freed mode stay
        self.assertEqual(out.count(b'hp_percentage less 30'), 1)
        self.assertEqual(VARIATIONS.replace(b'"value"\t"hp_percentage less 30"', b'"do_action"\t"eochaid_pm_change_lv1"', 1)
                         .replace(b'\t\t\t\t"enter_conditions"\r\n\t\t\t\t{\r\n\t\t\t\t\t"do_action"\t"eochaid_pm_climb_end"\r\n'
                                  b'\t\t\t\t\t"do_action"\t"eochaid_pm_climb_end_01"\r\n\t\t\t\t}\r\n', b'').split(b'"mode_attack_lv1"')[0],
                         out.split(b'"mode_attack_lv1"')[0])

    def test_the_spear_takes_the_parasite_off_and_the_free_mode_follows(self):
        out = fixes.variations(VARIATIONS)
        general = block(kv_merge.parse(out), 'npc_variations', 'npc_eochaid', 'general')
        first, again = ({c.key: c.value for c in block(general, f'weak_point_{n}').children if not c.block} for n in (0, 1))
        self.assertEqual(first, {'num_flinches_to_break': '1', 'flinch_sequence': 'eochaid_pm_weak_broken_end',
                                 'action_filter': 'javelin_piercing_catacomb', 'drop_item': '1'})
        self.assertEqual(again, {**first, 'num_flinches_to_break': '9999', 'pre_break_conditions': '0', 'drop_item': '0'})
        self.assertTrue(block(general, 'weak_point_1', 'points').block)
        enter = block(general, 'mode_attack_lv1', 'enter_conditions')
        self.assertEqual([(c.key, c.value) for c in enter.children], [('do_action', 'eochaid_pm_weak_broken_end')])
        self.assertEqual(out.count(b'\n'), out.count(b'\r\n'))

    def test_another_weak_point_is_refused(self):
        with self.assertRaises(fixes.FixError):
            fixes.variations(VARIATIONS.replace(b'"hookshot"', b'"other"'))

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
        general = block(kv_merge.parse(out), 'npc_variations', 'npc_eochaid', 'general')
        self.assertEqual(block(general, 'weak_point_1', 'points', 'eye', 'members').children[0].value, 'pm_eye')
        self.assertEqual(out.count(b'eochaid_pm_climb_end_01'), data.count(b'eochaid_pm_climb_end_01') - 1)


class MotionTest(unittest.TestCase):
    def test_the_infection_enables_both_supply_boxes(self):
        out = fixes.motion(MOTION)
        lv1 = block(kv_merge.parse(out), 'eochaid_pm_change_lv1')
        triggers = [c.value for c in lv1.children if not c.block and c.value.startswith('AE_ENABLE_TRIGGER')]
        self.assertEqual(triggers, ['AE_ENABLE_TRIGGER\ttrigger_givehook1', 'AE_ENABLE_TRIGGER\ttrigger_givehook2'])
        self.assertIsNone(fixes.motion(out))

    def test_the_infection_sequences_end_outside_the_no_down_mode(self):
        root = kv_merge.parse(fixes.motion(MOTION))
        for name in fixes.INFECTION_SEQUENCES:
            end = [e.value for c in block(root, name).children if c.block and c.key == '$endframe-1' for e in c.children if e.key == 'event']
            self.assertEqual(end, ['AE_NPC_DISABLE_SUPER_ARMOR_NO_DOWN_MODE'])

    def test_the_boxes_go_off_when_he_gets_up(self):
        out = fixes.common_motion(b'"eochaid_pm_weak_broken_end"\n{\n}\n')
        off = [e.value for c in block(kv_merge.parse(out), fixes.BROKEN).children for e in c.children if e.key == 'event']
        self.assertEqual(off, ['AE_DISABLE_TRIGGER\ttrigger_givehook1', 'AE_DISABLE_TRIGGER\ttrigger_givehook2'])
        self.assertIsNone(fixes.common_motion(out))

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
        common = (LAB / fixes.COMMON_MOTION).read_bytes()
        self.assertIsNone(fixes.common_motion(fixes.common_motion(common)))
        self.assertIn(b'\r\n' if b'\r\n' in data else b'\n', out)


class MapTest(unittest.TestCase):
    BOXES = ''.join(f'{{\n"itemclass" "hookshot_eochaid_normal"\n"count" "3"\n"targetname" "trigger_givehook{n}"\n'
                    '"classname" "trigger_givesubweapon"\n}\n' for n in (1, 2))

    def test_both_boxes_give_the_spear(self):
        out = fixes.supply_map(bsp(self.BOXES))
        self.assertEqual(bsp_entities.entity_text(out).count('"itemclass" "javelin_piercing_catacomb"'), 2)
        self.assertIsNone(fixes.supply_map(out))

    def test_a_map_without_them_is_refused(self):
        with self.assertRaises(bsp_entities.BspError):
            fixes.supply_map(bsp(self.BOXES.replace('givehook2', 'other')))


if __name__ == '__main__':
    unittest.main()
