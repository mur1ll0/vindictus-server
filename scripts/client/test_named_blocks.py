import struct
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

import audit_monsters as audit
import kv_merge
import named_blocks as nb
import stage_na_content as content

PROJECTILES = b'''"shot"\r\n{\r\n\t"model"\t"models/weapon/a.mdl" // "models/weapon/old.mdl"\r\n\t"on_collide_world"\r\n\t{\r\n\t\t"play" "Boom.Small"\r\n\t}\r\n}
"other"\r\n{\r\n\t"x" "shot"\r\n}\r\n'''
SOUNDS = b'"Other"\n{\n}\n"Boom.Small"\n{\n\t"rndwave"\n\t{\n\t\t"wave" "^monster\\boom.wav"\n\t}\n}\n'


def model(sequences=(), includes=()) -> bytes:
    data = bytearray(b'IDST' + struct.pack('<i', 44) + bytes(400))
    struct.pack_into('<ii', data, 188, len(sequences), len(data))
    table = len(data)
    data += bytes(212 * len(sequences))
    for i, name in enumerate(sequences):
        row = table + 212 * i
        struct.pack_into('<i', data, row + 4, len(data) - row)
        data += name.encode() + b'\0'
    return content.with_includes(bytes(data), list(includes))


class BlocksTest(unittest.TestCase):
    def test_top_blocks_and_the_ones_inside_a_single_root(self):
        self.assertEqual(sorted(nb.blocks(PROJECTILES)), [b'other', b'shot'])
        self.assertEqual(sorted(nb.blocks(b'"table"\n{\n"a"\n{\n}\n"b"\n{\n"c"\n{\n}\n}\n}')), [b'a', b'b'])

    def test_closure_follows_names_through_the_tables_and_a_name_two_tables_share(self):
        tables = {'p': nb.blocks(PROJECTILES), 's': nb.blocks(SOUNDS), 'area': {b'shot': b'"shot" { }'}}
        found = nb.closure({b'shot'}, tables)
        self.assertEqual({t: sorted(n) for t, n in found.items()}, {'p': [b'shot'], 'area': [b'shot'], 's': [b'boom.small']})

    def test_files_of_a_block_without_the_commented_ones(self):
        self.assertEqual(nb.files(PROJECTILES), ['models/weapon/a.mdl'])
        self.assertEqual(nb.files(SOUNDS), ['sound/monster/boom.wav'])

    def test_words_and_includes_of_an_event_script(self):
        script = b'"$header$"\n{\n"$include$" "models/m/_attack.txt"\n}\n"a"\n{\n// "1" "AE_THROW_PROJECTILE none"\n"1" "AE_THROW_PROJECTILE Shot 1"\n}'
        self.assertEqual(nb.includes(script), ['models/m/_attack.txt'])
        self.assertEqual(nb.event_words(script), {b'shot', b'1'})


class ExactNeedleTest(unittest.TestCase):
    def test_only_the_named_block_goes_in(self):
        merged, report = kv_merge.merge(b'"first"\r\n{\r\n}\r\n', PROJECTILES, ('"shot"',))
        self.assertEqual(sorted(nb.blocks(merged)), [b'first', b'shot'])
        self.assertEqual(report['blocks'], 1)
        self.assertEqual(kv_merge.merge(merged, PROJECTILES, ('"shot"',))[0], merged)

    def test_inside_the_root_block_of_a_table(self):
        table = b'"areas"\r\n{\r\n\t"a"\r\n\t{\r\n\t}\r\n\t"b"\r\n\t{\r\n\t}\r\n}\r\n'
        merged, _ = kv_merge.merge(b'"areas"\r\n{\r\n\t"a"\r\n\t{\r\n\t}\r\n}\r\n', table + b'', ('"b"',))
        self.assertEqual(sorted(nb.blocks(merged)), [b'a', b'b'])


class OwnMotionsTest(unittest.TestCase):
    def test_a_model_takes_a_copy_of_the_newer_animations(self):
        data = model(includes=['models/m/_anim/attack.mdl', 'models\\m\\_anim\\walk.mdl'])
        out, copies = content.own_motions('models/monster/m/rock.mdl', data, lambda p: p.endswith('attack.mdl'))
        self.assertEqual(content.include_names(out), ['models/m/_anim/attack_na.mdl', 'models\\m\\_anim\\walk.mdl'])
        self.assertEqual(copies, {'models/m/_anim/attack_na.mdl': 'models/m/_anim/attack.mdl'})
        self.assertEqual(content.own_motions('models/monster/m/rock.mdl', data, lambda p: False), (data, {}))

    def test_an_event_script_too(self):
        out, copies = content.own_motions('models/monster/m/rock.txt', b'"$include$"\t"models/m/_attack.txt"\r\n', lambda p: True)
        self.assertEqual(out, b'"$include$"\t"models/m/_attack_na.txt"\r\n')
        self.assertEqual(copies, {'models/m/_attack_na.txt': 'models/m/_attack.txt'})

    def test_newer_means_a_sequence_the_169_lacks(self):
        self.assertTrue(content.newer('a.mdl', model(['idle', 'roll']), model(['idle'])))
        self.assertFalse(content.newer('a.mdl', model(['idle']), model(['idle', 'roll'])))
        self.assertTrue(content.newer('a.txt', b'"a"\n{\n}\n"b"\n{\n}\n', b'"a"\n{\n}\n'))


class AuditTest(unittest.TestCase):
    def test_what_a_monster_still_lacks(self):
        with TemporaryDirectory() as folder:
            root = Path(folder)

            def side(name, files):
                for rel, data in files.items():
                    (root / name / rel).parent.mkdir(parents=True, exist_ok=True)
                    (root / name / rel).write_bytes(data)
                return audit.Side({rel: root / name / rel for rel in files})
            variation = b'"npc_variations"\n{\n"npc_x"\n{\n"boss"\n{\n"model" "models/monster/x.mdl"\n"ai_action" "roll 1"\n}\n}\n"npc_y"\n{\n}\n}\n'
            common = {'scripts/npc_variations.txt': variation, 'models/monster/x.mdl': model(includes=['models/monster/m.mdl']),
                      'models/monster/x.txt': b'"$header$"\n{\n"$include$" "models/monster/_m.txt"\n}\n'}
            na = side('na', {**common, 'scripts/action_table_npc.txt': b'"roll"\n{\n}\n"z"\n{\n}\n', 'models/monster/m.mdl': model(['roll']),
                             'models/monster/_m.txt': b'"roll"\n{\n"1" "AE_CL_PLAYSOUND x"\n}\n"y"\n{\n}\n'})
            new = side('new', {**common, 'scripts/action_table_npc.txt': b'"z"\n{\n}\n"w"\n{\n}\n', 'models/monster/m.mdl': model(['idle']),
                               'models/monster/_m.txt': b'"y"\n{\n}\n"q"\n{\n}\n'})
            gaps = audit.audit({('npc_x', 'boss'): 'here', ('npc_x', 'none'): 'there'}, na, new, {('npc_x', 'none')})
            self.assertEqual(gaps, {
                'npc_x boss (here)': ['events roll of models/monster/_m.txt', 'motion roll', 'name roll of scripts/action_table_npc.txt',
                                      'row MonsterInfo npc_x boss'],
                'npc_x none (there)': ['variation npc_x none']})
            self.assertEqual(audit.audit({('npc_x', 'boss'): 'here'}, na, na, {('npc_x', 'boss')}), {})


if __name__ == '__main__':
    unittest.main()
