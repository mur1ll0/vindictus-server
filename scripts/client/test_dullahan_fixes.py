import pathlib
import unittest

import bsp_entities
import dullahan_fixes as fixes
import kv_merge
from test_bsp_entities import bsp
from test_eochaid_fixes import block

ROOT = pathlib.Path(__file__).resolve().parents[2]
NA = pathlib.Path('F:/Games/vindictus/hfsExtracted')
STAGED = ROOT / '.cache/private-assets/content/s3-ep7-donegal-dullahan'

VARIATIONS = b'''"npc_variations"\r
{\r
\t"npc_dullahan"\r
\t{\r
\t\t"general"\r
\t\t{\r
\t\t\t"mode_attack_ice"\r
\t\t\t{\r
\t\t\t\t"weight"\t"0"\r
\t\t\t}\r
\t\t\t"mode_attack_low"\r
\t\t\t{\r
\t\t\t\t"weight"\t"0"\r
\t\t\t\t"exit_conditions"\r
\t\t\t\t{\r
\t\t\t\t\t"value"\t"hp_percentage less 30"\r
\t\t\t\t}\r
\t\t\t\t"exit_mode"\t"mode_attack_low_health"\r
\t\t\t}\r
\t\t\t"mode_attack_last_lv1"\r
\t\t\t{\r
\t\t\t\t"weight"\t"0"\r
\t\t\t}\r
\t\t\t"weak_point_0"\r
\t\t\t{\r
\t\t\t\t"action_filter"\t""\r
\t\t\t}\r
\t\t\t"summon_zacco"\r
\t\t\t{\r
\t\t\t\t"zacco"\r
\t\t\t\t{\r
\t\t\t\t\t"type"\t"npc_ghost general"\r
\t\t\t\t}\r
\t\t\t}\r
\t\t}\r
\t\t"general"\r
\t\t{\r
\t\t\t"difficulty"\t"999"\r
\t\t}\r
\t}\r
}\r
'''


def event(frame, name):
    return f'\t"{frame}"\n\t{{\n\t\t"event"\t"{name}"\n\t\t"is_finally"\t"1"\n\t}}\n'


ON, OFF = 'AE_NPC_ENABLE_SUPER_ARMOR_NO_DOWN_MODE', 'AE_NPC_DISABLE_SUPER_ARMOR_NO_DOWN_MODE'
MOTION = ''.join(f'"{name}"\n{{\n{body}}}\n' for name, body in (
    ('dullahan_threat_ice', event(80, 'AE_ENABLE_TRIGGER\ttrig_head_break') + event(0, ON) + event('$endframe', ON)),
    ('dullahan_sword_change', event(0, ON)),
    ('mode_attack_set_02', event(0, ON) + '\t// __AEE__ "$endframe"\t{\t"event"\t"' + OFF + '"\t} __AEE__\n'),
    ('mode_attack_set_03', event(1, 'AE_ENABLE_TRIGGER\ttrig_head_break') + event(0, ON) + event('$endframe', OFF)),
    ('dullahan_ghost_escape', event('$endframe', OFF)),
    ('dullahan_ghost_fusion', event(0, ON) + event('$endframe', OFF)))).encode()


def events(data, name):
    """(frame, event) of a sequence, single lines and blocks."""
    out = []
    for c in block(kv_merge.parse(data), name).children:
        if c.block:
            out += [(c.key, e.value) for e in c.children if e.key == 'event']
        else:
            out.append((c.key, c.value))
    return out


class VariationsTest(unittest.TestCase):
    def test_the_bomb_splits_him_and_time_brings_the_soul_back(self):
        out = fixes.variations(VARIATIONS)
        general = block(kv_merge.parse(out), 'npc_variations', 'npc_dullahan', 'general')
        soul = {c.key: c.value for c in block(general, 'weak_point_1').children if not c.block}
        self.assertEqual((soul['action_filter'], soul['flinch_sequence'], soul['num_flinches_to_break'], soul['drop_item']),
                         ('sticky_bomb_dullahan', 'dullahan_ghost_escape', '9999', '0'))
        self.assertEqual(block(general, 'weak_point_1', 'points', 'Soul', 'members').children[0].value, 'head')
        split = block(general, 'mode_attack_low')
        self.assertEqual([(c.key, c.value) for c in block(split, 'enter_conditions').children], [('do_action', 'dullahan_ghost_escape')])
        self.assertEqual([(c.key, c.value) for c in block(split, 'exit_conditions').children], [('lasted_over', 'mode_attack_low 85')])
        self.assertEqual([c.value for c in split.children if c.key == 'exit_mode'], ['mode_ghost_fusion'])
        fusion = block(general, 'mode_ghost_fusion')
        self.assertEqual([(c.key, c.value) for c in block(fusion, 'exit_conditions').children], [('do_action', 'dullahan_ghost_fusion')])
        self.assertEqual([c.value for c in fusion.children if c.key == 'exit_mode'], ['mode_attack_ice'])
        self.assertEqual(out.count(b'\n'), out.count(b'\r\n'))
        self.assertIsNone(fixes.variations(out))

    def test_another_layout_is_refused(self):
        for old, new in ((b'less 30', b'less 20'), (b'npc_ghost general', b'npc_ghost other'), (b'weak_point_0', b'weak_point_1')):
            with self.assertRaises(fixes.FixError):
                fixes.variations(VARIATIONS.replace(old, new))


class MotionTest(unittest.TestCase):
    def test_the_split_and_the_fusion(self):
        out = fixes.motion(MOTION)
        self.assertIn(('210', 'AE_NPC_SUMMON_ZACCO\t-1 1 200 0'), events(out, 'dullahan_ghost_escape'))
        fusion = events(out, 'dullahan_ghost_fusion')
        self.assertIn(('1', 'AE_NPC_KILL_ALL_SUMMONED_ZACCO'), fusion)
        self.assertEqual([e for _, e in fusion if e.startswith('AE_ENABLE_TRIGGER')],
                         [f'AE_ENABLE_TRIGGER\ttrig_bomb{n}' for n in (1, 2, 3, 4)])
        split = [e for _, e in events(out, 'mode_attack_set_03') if 'TRIGGER' in e]
        self.assertEqual(sorted(split), [f'AE_DISABLE_TRIGGER\ttrig_bomb{n}' for n in (1, 2, 3, 4)])
        self.assertIn(('80', 'AE_ENABLE_TRIGGER\ttrig_head_break'), events(out, 'dullahan_threat_ice'))  # the first switch stays
        self.assertIsNone(fixes.motion(out))

    def test_the_ice_sequences_end_outside_the_no_down_mode(self):
        out = fixes.motion(MOTION)
        for name in fixes.ICE_SEQUENCES:
            state = [(f, e) for f, e in events(out, name) if 'NO_DOWN' in e]
            self.assertEqual(state, [('0', ON), ('$endframe', OFF)])


class MapTest(unittest.TestCase):
    def test_the_plates_give_the_new_item(self):
        plate = '{\n"itemclass" "spiritbomb"\n"count" "1"\n"targetname" "trig_bomb1"\n"classname" "trigger_givesubweapon"\n}\n'
        out = fixes.soul_bomb_map(bsp(plate))
        self.assertIn('"itemclass" "sticky_bomb_dullahan"', bsp_entities.entity_text(out))
        self.assertIsNone(fixes.soul_bomb_map(out))


@unittest.skipUnless((NA / 'scripts/npc_variations.txt').is_file(), 'needs the extracted NA client')
class NaFilesTest(unittest.TestCase):
    def test_the_na_variation(self):
        data = (NA / 'scripts/npc_variations.txt').read_bytes()
        out = fixes.variations(data)
        self.assertIsNotNone(out)
        self.assertIsNone(fixes.variations(out))

    def test_the_na_motion(self):
        out = fixes.motion((NA / fixes.MOTION).read_bytes())
        self.assertIsNotNone(out)
        self.assertIsNone(fixes.motion(out))


if __name__ == '__main__':
    unittest.main()
