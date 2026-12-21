import json
import struct
import tempfile
import unittest
from pathlib import Path

import stage_na_content as snc

MOTION = (b'"motion"\n{\n'
          b'\t"0"\n\t{\n\t\t"event"\t"AE_CL_PLAY_EFFECT\tfoo"\n\t}\n'
          b'\t"12"\n\t{\n\t\t"event"\t"AE_EOCHAID_FORCE_AI_MODE\tmode_pm_lv1"\n\t\t"is_finally"\t"1"\n\t}\n'
          b'\t// __AEE__ "12"\t{\t"event"\t"AE_EOCHAID_FORCE_AI_MODE\tmode_pm_lv1"\t} __AEE__\n'
          b'\t// __AEE__ "0"\t{\t"event"\t"AE_CL_PLAY_EFFECT\tfoo"\t} __AEE__\n'
          b'}\n')

VARIATIONS = b'''"npc_variations"
{
	"npc_dullahan"
	{
		"base"
		{
			"model"	"models\\monster\\dullahan\\dullahan.mdl"
		}
		"general"
		{
			"base"	"base"
			"model"	"models\\monster\\dullahan\\dullahan_general.mdl"
		}
	}
	"npc_kobold"
	{
		"base"
		{
			"model"	"models/monster/kobold/kobold.mdl"
		}
		"saw"
		{
			"base"	"base"
			"model"	"models/monster/kobold/kobold3_saw.mdl"
		}
		"other"
		{
			"model"	"models/monster/kobold/kobold_other.mdl"
		}
	}
}
'''


def bsp(materials: list[str], props: list[str], entities: bytes = b'') -> bytes:
    """A VBSP 20 header with lump 43 (TexDataStringData), lump 35 (one `sprp` game lump) and lump 0 (entities)."""
    header = 8 + 16 * 64 + 4
    strings = b''.join(m.encode() + b'\0' for m in materials)
    names = struct.pack('<i', len(props)) + b''.join(p.encode().ljust(128, b'\0') for p in props)
    game_at = header + len(strings)
    sprp_at = game_at + 4 + 20
    game = struct.pack('<i', 1) + struct.pack('<iiiii', int.from_bytes(b'sprp', 'big'), 0, 7, sprp_at, len(names))
    data = bytearray(b'VBSP' + struct.pack('<i', 20) + bytes(16 * 64) + bytes(4))
    struct.pack_into('<ii', data, 8 + 16 * 43, header, len(strings))
    struct.pack_into('<ii', data, 8 + 16 * 35, game_at, len(game) + len(names))
    struct.pack_into('<ii', data, 8, len(data) + len(strings) + len(game) + len(names), len(entities))
    return bytes(data) + strings + game + names + entities


class EventTest(unittest.TestCase):
    def test_unknown_event_blocks_and_comments_leave(self):
        data, removed = snc.without_unknown_events(MOTION, {'AE_CL_PLAY_EFFECT'})
        self.assertEqual(removed, ['AE_EOCHAID_FORCE_AI_MODE'])
        self.assertNotIn(b'AE_EOCHAID', data)
        self.assertIn(b'"event"\t"AE_CL_PLAY_EFFECT\tfoo"', data)
        self.assertIn(b'__AEE__ "0"', data)
        self.assertEqual(data.count(b'{'), data.count(b'}'))

    def test_known_events_come_from_dll_strings(self):
        path = Path(tempfile.mkdtemp()) / 'server.dll'
        path.write_bytes(b'MZ\0\0AE_CL_PLAY_EFFECT\0junk AE_SNATCH_EVENT\0AE_partial')
        self.assertEqual(snc.known_events([path, path.with_name('missing.dll')]), {'AE_CL_PLAY_EFFECT', 'AE_SNATCH_EVENT'})


class BspTest(unittest.TestCase):
    def test_materials_and_static_props(self):
        data = bsp(['Nature/Grass01', 'models\\Props\\Rock'], ['models/props/rock_01.mdl', 'Models\\Tree.mdl'])
        self.assertEqual(snc.bsp_dependencies(data), ['materials/nature/grass01.vmt', 'materials/models/props/rock.vmt',
                                                      'models/props/rock_01.mdl', 'models/tree.mdl'])
        self.assertEqual(snc.bsp_dependencies(b'IDST'), [])

    def test_files_the_entity_lump_names(self):
        entities = (b'{\n"classname" "prop_dynamic"\n"model" "Models\\Objects\\Town\\Gear_A.mdl"\n}\n'
                    b'{\n"classname" "env_sprite"\n"model" "sprites/fires/fire08.vmt"\n}\n'
                    b'{\n"classname" "trigger_once"\n"model" "*12"\n}\n'
                    b'{\n"classname" "color_correction"\n"filename" "materials/correction/t04_color.raw"\n}\n'
                    b'{\n"classname" "ambient_generic"\n"message" "bgm/bgm_berbe.wav"\n}\n')
        self.assertEqual(snc.bsp_dependencies(bsp(['Nature/Grass01'], [], entities)),
                         ['models/objects/town/gear_a.mdl', 'materials/sprites/fires/fire08.vmt',
                          'materials/correction/t04_color.raw', 'materials/nature/grass01.vmt'])


class VariationTest(unittest.TestCase):
    def test_whole_class_or_used_variations_with_their_base(self):
        models = snc.variation_models(VARIATIONS, {'npc_dullahan': None, 'npc_kobold': {'saw'}})
        self.assertEqual(models, {'models/monster/dullahan/dullahan.mdl', 'models/monster/dullahan/dullahan_general.mdl',
                                  'models/monster/kobold/kobold.mdl', 'models/monster/kobold/kobold3_saw.mdl'})


class StageTest(unittest.TestCase):
    def test_stage_copies_what_the_169_lacks_in_its_layout(self):
        root = Path(tempfile.mkdtemp())
        na, lab, out = root / 'na', root / 'lab', root / 'out'
        files = {
            'maps/3_23.bsp': bsp(['dullahan/floor'], ['models/props/dullahan_pillar.mdl']),
            'maps/3_23.txt': b'minimap',
            'maps/3_15.bsp': bsp([], []),
            'materials/dullahan/floor.vmt': b'"LightmappedGeneric" { "$basetexture" "dullahan/floor" }',
            'materials/dullahan/floor.vtf': b'VTF',
            'models/monster/dullahan/_dullahan_attack_motion.txt': MOTION,
            'scripts/npc_variations.txt': VARIATIONS,
            'sound/monster/dullahan/roar.wav': b'RIFF',
            'scaleform/questdistrictselection.gfx': b'GFX-NA',
            'scaleform/questdistrictselection_i1e.dds': b'DDS-NA',
        }
        for rel, data in files.items():
            (na / rel).parent.mkdir(parents=True, exist_ok=True)
            (na / rel).write_bytes(data)
        (lab / 'scripts').mkdir(parents=True)
        (lab / 'scripts/npc_variations.txt').write_bytes(b'"npc_variations"\n{\n}\n')
        (lab / 'maps/3_15').mkdir(parents=True)
        (lab / 'scaleform').mkdir(parents=True)
        (lab / 'scaleform/questdistrictselection.gfx').write_bytes(b'GFX-169')
        dll = root / 'client.dll'
        dll.write_bytes(b'AE_CL_PLAY_EFFECT\0')
        manifest = snc.stage('s3-ep7-donegal-dullahan', na, lab, out, {'npc_dullahan': None}, [dll])
        paths = {f['path'] for f in manifest['files']}
        self.assertEqual(paths, {'maps/3_23/3_23.bsp', 'materials/dullahan/floor.vmt', 'materials/dullahan/floor.vtf',
                                 'models/monster/dullahan/_dullahan_attack_motion.txt', 'sound/monster/dullahan/roar.wav'})
        # the variation models are not in this NA tree: only the BSP's static prop is reported
        self.assertEqual(manifest['missing'], ['models/props/dullahan_pillar.mdl'])
        self.assertEqual(manifest['stripped_events'], {'models/monster/dullahan/_dullahan_attack_motion.txt': ['AE_EOCHAID_FORCE_AI_MODE']})
        self.assertEqual([m['path'] for m in manifest['merge']], ['scripts/npc_variations.txt'])
        # the NA board movie replaces the 1.69 one (not a new file); its texture comes along
        self.assertEqual([(r['path'], r['in_169']) for r in manifest['replace']],
                         [('scaleform/questdistrictselection.gfx', True), ('scaleform/questdistrictselection_i1e.dds', False)])
        self.assertEqual((out / 'replace/scaleform/questdistrictselection.gfx').read_bytes(), b'GFX-NA')
        self.assertFalse(any(f['path'].startswith('scaleform/questdistrict') for f in manifest['files']))
        self.assertEqual((out / 'maps/3_23/3_23.bsp').read_bytes(), files['maps/3_23.bsp'])
        self.assertEqual(json.loads((out / snc.MANIFEST).read_text())['content'], 's3-ep7-donegal-dullahan')

    def test_item_only_content_by_path_globs_and_script_needles(self):
        # the Abomination gear (N95-6b): weapon models and the armour folder by glob, no monster, map or shared
        # script; player_costume.txt merges by the armour's model folder, the weapon scripts by the content's needles
        root = Path(tempfile.mkdtemp())
        na, lab, out = root / 'na', root / 'lab', root / 'out'
        files = {
            'models/weapon/greatsword/greatsword_s3_ep6.mdl': b'MDL',
            'models/armor/eochaid/pc_male_eochaid_upper.mdl': b'MDL',
            'models/monster/eochaid/eochaid.mdl': b'MDL',
            'effects/s3_ep6_cutscene.efx': b'EFX',
            'maps/3_21.bsp': bsp([], []),
            'scripts/npc_variations.txt': VARIATIONS,
            'scripts/player_costume.txt': b'"x"\n{\n}\n',
            'scripts/weapon_greatsword.txt': b'"x"\n{\n}\n',
        }
        for rel, data in files.items():
            (na / rel).parent.mkdir(parents=True, exist_ok=True)
            (na / rel).write_bytes(data)
        (lab / 'scripts').mkdir(parents=True)
        for name in ('npc_variations.txt', 'player_costume.txt', 'weapon_greatsword.txt'):
            (lab / 'scripts' / name).write_bytes(b'"x"\n{\n}\n')
        manifest = snc.stage('s3-ep6-berbhe-abominacao', na, lab, out, {}, [])
        self.assertEqual({f['path'] for f in manifest['files']},
                         {'models/weapon/greatsword/greatsword_s3_ep6.mdl', 'models/armor/eochaid/pc_male_eochaid_upper.mdl'})
        merges = {m['path']: m['needles'] for m in manifest['merge']}
        self.assertEqual(merges, {'scripts/weapon_greatsword.txt': ['s3_ep6'],
                                  'scripts/player_costume.txt': ['models/armor/eochaid/']})

    def test_unknown_content_is_refused(self):
        with self.assertRaises(snc.StageError):
            snc.stage('nope', Path('.'), Path('.'), Path('.'))



class TextTest(unittest.TestCase):
    def test_content_tokens_from_the_na_resource(self):
        raw = ('"lang"\r\n{\r\n"Tokens"\r\n{\r\n"GameUI_Heroes_Quest_Set_36"\t"Donegal"\r\n'
               '"heroes_monster_npc_dullahan_general"\t"Dullahan"\r\n"Other"\t"x"\r\n}\r\n}\r\n').encode('utf-16')
        self.assertEqual(snc.content_text(raw, ('quest_set_36', 'npc_dullahan')),
                         {'GameUI_Heroes_Quest_Set_36': 'Donegal', 'heroes_monster_npc_dullahan_general': 'Dullahan'})

if __name__ == '__main__':
    unittest.main()
