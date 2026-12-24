import io
import json
import struct
import tempfile
import unittest
import unittest.mock
import zipfile
from pathlib import Path

import kv_merge
import stage_na_content as snc

MOTION = (b'"motion"\n{\n'
          b'\t"0"\n\t{\n\t\t"event"\t"AE_CL_PLAY_EFFECT\tfoo"\n\t}\n'
          b'\t"12"\n\t{\n\t\t"event"\t"AE_WE_LACK_THIS_ONE\tmode_pm_lv1"\n\t\t"is_finally"\t"1"\n\t}\n'
          b'\t// __AEE__ "12"\t{\t"event"\t"AE_WE_LACK_THIS_ONE\tmode_pm_lv1"\t} __AEE__\n'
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
			"accessory"
			{
				"crown"	"models\\monster\\kobold\\kobold3_crown.mdl"
			}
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
    game = struct.pack('<i', 1) + struct.pack('<iiiii', int.from_bytes(b'sprp', 'big'), 0, 6, sprp_at, len(names))
    data = bytearray(b'VBSP' + struct.pack('<i', 20) + bytes(16 * 64) + bytes(4))
    struct.pack_into('<ii', data, 8 + 16 * 43, header, len(strings))
    struct.pack_into('<ii', data, 8 + 16 * 35, game_at, len(game) + len(names))
    struct.pack_into('<ii', data, 8, len(data) + len(strings) + len(game) + len(names), len(entities))
    return bytes(data) + strings + game + names + entities


def with_pak(data: bytes, files: dict[str, bytes]) -> bytes:
    """The BSP with a pak lump (40) holding `files`, as vbsp stores the cubemap-patched materials."""
    packed = io.BytesIO()
    with zipfile.ZipFile(packed, 'w', zipfile.ZIP_STORED) as pak:
        for name, content in files.items():
            pak.writestr(name, content)
    out = bytearray(data)
    struct.pack_into('<ii', out, 8 + 16 * 40, len(out), len(packed.getvalue()))
    return bytes(out) + packed.getvalue()


PATCH = b'"patch"\n{\n\t"include"\t\t"materials/DULLAHAN/WALL.vmt"\n\t"replace"\n\t{\n\t\t"$envmap"\t\t"maps/3_23/c1_2_3"\n\t}\n}\n'


class EventTest(unittest.TestCase):
    def test_unknown_event_blocks_and_comments_leave(self):
        data, removed = snc.without_unknown_events(MOTION, {'AE_CL_PLAY_EFFECT'})
        self.assertEqual(removed, ['AE_WE_LACK_THIS_ONE'])
        self.assertNotIn(b"AE_WE_LACK", data)
        self.assertIn(b'"event"\t"AE_CL_PLAY_EFFECT\tfoo"', data)
        self.assertIn(b'__AEE__ "0"', data)
        self.assertEqual(data.count(b'{'), data.count(b'}'))

    def test_known_events_come_from_dll_strings(self):
        path = Path(tempfile.mkdtemp()) / 'server.dll'
        path.write_bytes(b'MZ\0\0AE_CL_PLAY_EFFECT\0junk AE_SNATCH_EVENT\0AE_partial')
        known = snc.known_events([path, path.with_name('missing.dll')])
        ours = snc.known_events([path.with_name('missing.dll')])  # client-native/include/anim_events.h and server-native/src
        self.assertIn('AE_WEAPON_PLAY_SEQUENCE', ours)
        self.assertEqual(known - ours, {'AE_CL_PLAY_EFFECT', 'AE_SNATCH_EVENT'})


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


class TownStateTest(unittest.TestCase):
    def test_a_state_the_169_lacks_takes_its_169_name(self):
        # Berbhe's inn (BB-2): `cc_change_town_state t04_inn` closed the client; the inn state is t01_inn
        entities = (b'{\n"OnStartTouch" "command,Command,cc_change_town_state t04_inn,1,-1"\n'
                    b'"OnStartTouch" "command,Command,cc_change_town_state square,1,-1"\n}\n')
        data = bsp(['a'], [], entities)
        out = snc.town_states_as_169(data)
        self.assertEqual(len(out), len(data))
        self.assertIn(b'cc_change_town_state t01_inn,1,-1', out)
        self.assertIn(b'cc_change_town_state square,1,-1', out)
        self.assertEqual(snc.town_states_as_169(out), out)
        self.assertEqual(out.replace(b't01_inn', b't04_inn'), data)

    def test_an_unknown_state_is_refused(self):
        with self.assertRaises(snc.StageError):
            snc.town_states_as_169(bsp([], [], b'{\n"OnTrigger" "command,Command,cc_change_town_state t05_pub,0,-1"\n}\n'))


class EmbeddedTest(unittest.TestCase):
    def test_the_pak_lump_files_by_game_path(self):
        data = with_pak(bsp(['maps/3_23/dullahan/wall_1_2_3'], []), {'materials/maps/3_23/Dullahan/Wall_1_2_3.vmt': PATCH})
        self.assertEqual(snc.bsp_embedded(data), {'materials/maps/3_23/dullahan/wall_1_2_3.vmt': PATCH})
        self.assertEqual(snc.bsp_embedded(bsp([], [])), {})
        self.assertEqual(snc.bsp_embedded(b'not a map'), {})

    def test_a_broken_pak_lump_is_refused(self):
        data = bytearray(bsp([], []) + b'x' * 64)
        struct.pack_into('<ii', data, 8 + 16 * 40, len(data) - 64, 64)
        with self.assertRaises(snc.StageError):
            snc.bsp_embedded(bytes(data))


def prop_bsp(version: int, entry: int, count: int = 3) -> bytes:
    """A VBSP with a static-prop lump of `count` props of `entry` bytes (the first 60 are the prop number repeated)
    and a second game lump after it."""
    names = struct.pack('<i', 1) + b'models/a.mdl'.ljust(128, b'\0')
    leaves = struct.pack('<i', 2) + bytes(4)
    head = names + leaves + struct.pack('<i', count) + b'HEAD' + bytes(range(16)) * count
    props = b''.join(bytes([k + 1]) * 60 + b'\xee' * (entry - 60) for k in range(count))
    lump = head + props
    game_at = 8 + 16 * 64 + 4
    sprp_at = game_at + 4 + 20 * 2
    other = b'OTHER-LUMP'
    game = (struct.pack('<i', 2) + struct.pack('<iiiii', int.from_bytes(b'sprp', 'big'), 0, version, sprp_at, len(lump))
            + struct.pack('<iiiii', int.from_bytes(b'dprp', 'big'), 0, 4, sprp_at + len(lump), len(other)))
    data = bytearray(b'VBSP' + struct.pack('<i', 20) + bytes(16 * 64) + bytes(4))
    struct.pack_into('<ii', data, 8 + 16 * 35, game_at, len(game) + len(lump) + len(other))
    return bytes(data) + game + lump + other


class StaticPropTest(unittest.TestCase):
    def lump(self, data: bytes) -> tuple[int, bytes, bytes]:
        game_at = struct.unpack_from('<i', data, 8 + 16 * 35)[0]
        _, _, version, at, size = struct.unpack_from('<iiiii', data, game_at + 4)
        _, _, _, other_at, other_size = struct.unpack_from('<iiiii', data, game_at + 24)
        return version, data[at:at + size], data[other_at:other_at + other_size]

    def test_newer_lumps_get_the_169_entries(self):
        want = self.lump(prop_bsp(6, 60))
        for version, entry in ((7, 64), (8, 72)):
            source = prop_bsp(version, entry)
            out = snc.static_props_as_169(source)
            self.assertEqual(len(out), len(source))
            self.assertEqual(self.lump(out), want)  # version 6, the 1.69 bytes, the next lump where it was
            self.assertNotIn(b'\xee', self.lump(out)[1])

    def test_a_169_lump_and_other_files_stay_as_they_are(self):
        data = prop_bsp(6, 60)
        self.assertIs(snc.static_props_as_169(data), data)
        self.assertEqual(snc.static_props_as_169(b'IDST'), b'IDST')

    def test_an_unknown_layout_is_refused(self):
        with self.assertRaises(snc.StageError):
            snc.static_props_as_169(prop_bsp(9, 76))
        with self.assertRaises(snc.StageError):
            snc.static_props_as_169(prop_bsp(7, 68))
        with self.assertRaises(snc.StageError):
            snc.static_props_as_169(bsp([], ['models/a.mdl']).replace(struct.pack('<ii', 0, 6), struct.pack('<ii', 0, 7), 1))


class TownMapTest(unittest.TestCase):
    NA = (b'"colhen"\r\n{\r\n\t"map"\r\n\t{\r\n\t\t"t01.bsp"\t"MapSelectDefault"\r\n\t}\r\n}\r\n'
          b'"berbe"\r\n{\r\n\t"map"\r\n\t{\r\n\t\t"MapSelectDefault"\r\n\t\t{\r\n\t\t\t"map"\t"t04.bsp"\r\n\t\t\t"partition"\t"t04.bsp"\r\n\t\t}\r\n'
          b'\t\t"MapSelectHalloween"\r\n\t\t{\r\n\t\t\t"map"\t"t04_halloween.bsp"\r\n\t\t}\r\n'
          b'\t\t"MapSelectWinter"\r\n\t\t{\r\n\t\t\t"map"\t"t04_winter.bsp"\r\n\t\t}\r\n'
          b'\t\t"MapSelectWinterWithoutColhen"\r\n\t\t{\r\n\t\t\t"map"\t"t04_winter.bsp"\r\n\t\t}\r\n\t}\r\n'
          b'\t"sections"\r\n\t{\r\n\t\t"inn"\r\n\t\t{\r\n\t\t\t"map"\t"x"\r\n\t\t}\r\n\t}\r\n}\r\n')

    def maps(self, data: bytes, town: str) -> list:
        node = next(c for c in kv_merge.parse(data).children if c.key == town)
        return [(c.key, c.value) for c in next(c for c in node.children if c.key == 'map').children]

    def test_the_na_map_block_becomes_the_169_pairs(self):
        out = snc.town_maps_as_169(self.NA, {'t04.bsp', 't04_winter.bsp'})
        self.assertEqual(self.maps(out, 'berbe'), [('t04.bsp', 'MapSelectDefault'), ('t04.bsp', 'MapSelectSpring'),
                                                   ('t04.bsp', 'MapSelectHalloween'), ('t04_winter.bsp', 'MapSelectWinter')])
        self.assertEqual(self.maps(out, 'colhen'), [('t01.bsp', 'MapSelectDefault')])  # already the 1.69 layout
        berbe = next(c for c in kv_merge.parse(out).children if c.key == 'berbe')
        self.assertEqual([c.key for c in berbe.children], ['map', 'sections'])
        self.assertIn(b'"inn"', out)
        self.assertEqual(snc.town_maps_as_169(out, set()), out)


class LobbyMapTest(unittest.TestCase):
    BASE = (b'"combat"\r\n{\r\n\t"colhen"\r\n\t{\r\n\t\t"lobby_multiplayer"\t"MapSelectDefault"\r\n'
            b'\t\t"lobby_multiplayer_winter"\t"MapSelectWinter"\r\n\t}\r\n\t"morvan"\r\n\t{\r\n'
            b'\t\t"lobby_multiplayer_morvan"\t"MapSelectDefault"\r\n\t}\r\n}\r\n'
            b'"expedition"\r\n{\r\n\t"colhen"\r\n\t{\r\n\t\t"s3_lobby_multiplayer"\t"MapSelectDefault"\r\n\t}\r\n}\r\n'
            b'"other"\r\n{\r\n\t"morvan"\r\n\t{\r\n\t\t"x"\t"y"\r\n\t}\r\n}\r\n')

    def test_a_new_town_takes_the_docks_of_another_under_every_root_that_has_it(self):
        source = snc.lobby_maps_as_169(self.BASE, 'berbe', 'colhen')
        merged, report = kv_merge.merge(self.BASE, source, ('berbe',))
        self.assertEqual((report['blocks'], report['conflicts']), (2, []))
        root = kv_merge.parse(merged)
        towns = {top.key: {t.key: [(c.key, c.value) for c in t.children] for t in top.children} for top in root.children}
        self.assertEqual(towns['combat']['berbe'], towns['combat']['colhen'])
        self.assertEqual(towns['expedition']['berbe'], [('s3_lobby_multiplayer', 'MapSelectDefault')])
        self.assertEqual(list(towns['other']), ['morvan'])
        self.assertEqual(towns['combat']['morvan'], [('lobby_multiplayer_morvan', 'MapSelectDefault')])
        with self.assertRaises(snc.StageError):  # applied twice, or a town nobody has
            snc.lobby_maps_as_169(merged, 'berbe', 'colhen')
        with self.assertRaises(snc.StageError):
            snc.lobby_maps_as_169(self.BASE, 'berbe', 'rochest')


class VariationTest(unittest.TestCase):
    def test_whole_class_or_used_variations_with_their_base(self):
        models = snc.variation_models(VARIATIONS, {'npc_dullahan': None, 'npc_kobold': {'saw'}})
        self.assertEqual(models, {'models/monster/dullahan/dullahan.mdl', 'models/monster/dullahan/dullahan_general.mdl',
                                  'models/monster/kobold/kobold.mdl', 'models/monster/kobold/kobold3_saw.mdl',
                                  'models/monster/kobold/kobold3_crown.mdl'})


class StageTest(unittest.TestCase):
    def setUp(self):
        # the scene files the real content names (N95-7) are not in
        # these small NA trees
        without = unittest.mock.patch.dict(snc.CONTENTS['s3-ep7-donegal-dullahan'], {'files': (), 'fixes': {}})
        without.start()
        self.addCleanup(without.stop)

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
        self.assertEqual(manifest['stripped_events'], {'models/monster/dullahan/_dullahan_attack_motion.txt': ['AE_WE_LACK_THIS_ONE']})
        self.assertEqual([m['path'] for m in manifest['merge']], ['scripts/npc_variations.txt'])
        # the NA board movie replaces the 1.69 one (not a new file); its texture comes along
        self.assertEqual([(r['path'], r['in_169']) for r in manifest['replace']],
                         [('scaleform/questdistrictselection.gfx', True), ('scaleform/questdistrictselection_i1e.dds', False)])
        self.assertEqual((out / 'replace/scaleform/questdistrictselection.gfx').read_bytes(), b'GFX-NA')
        self.assertFalse(any(f['path'].startswith('scaleform/questdistrict') for f in manifest['files']))
        self.assertEqual((out / 'maps/3_23/3_23.bsp').read_bytes(), files['maps/3_23.bsp'])
        self.assertEqual(json.loads((out / snc.MANIFEST).read_text())['content'], 's3-ep7-donegal-dullahan')

    def test_a_boss_of_the_169_takes_the_modes_and_moves_of_the_na(self):
        root = Path(tempfile.mkdtemp())
        na, lab, out = root / 'na', root / 'lab', root / 'out'
        motion = 'models/monster/eochaid/_eochaid_attack_motion.txt'
        for base, data in ((na, b'"npc_variations"\n{\n\t"npc_eochaid"\n\t{\n\t\t"new"\t"1"\n\t}\n}\n'),
                           (lab, b'"npc_variations"\n{\n\t"npc_eochaid"\n\t{\n\t\t"old"\t"1"\n\t}\n}\n')):
            (base / 'models/monster/eochaid').mkdir(parents=True)
            (base / 'scripts').mkdir()
            (base / 'scripts/npc_variations.txt').write_bytes(data)
            (base / motion).write_bytes(MOTION if base is na else b'"old"\n{\n}\n')
        dll = root / 'client.dll'
        dll.write_bytes(b'AE_CL_PLAY_EFFECT\0')
        with unittest.mock.patch.dict(snc.CONTENTS['s3-ep5-ben-chenner-eochaid'], {'maps': ()}):
            manifest = snc.stage('s3-ep5-ben-chenner-eochaid', na, lab, out, {'npc_eochaid': None}, [dll])
        self.assertEqual([(r['path'], r['in_169']) for r in manifest['replace']], [(motion, True)])
        self.assertEqual(manifest['stripped_events'], {motion: ['AE_WE_LACK_THIS_ONE']})
        self.assertNotIn(b"AE_WE_LACK", (out / 'replace' / motion).read_bytes())
        merge, = manifest['merge']
        self.assertIn('=npc_eochaid', merge['needles'])
        merged, _ = kv_merge.merge((lab / merge['path']).read_bytes(), (out / 'merge' / merge['path']).read_bytes(), tuple(merge['needles']))
        self.assertIn(b'"new"', merged)
        self.assertNotIn(b'"old"', merged)

    def test_a_content_rewrites_its_own_files(self):
        root = Path(tempfile.mkdtemp())
        na, lab, out = root / 'na', root / 'lab', root / 'out'
        for rel, data in {'models/monster/dullahan/a.txt': b'NA', 'models/monster/dullahan/b.txt': b'NA',
                          'scripts/npc_variations.txt': VARIATIONS}.items():
            (na / rel).parent.mkdir(parents=True, exist_ok=True)
            (na / rel).write_bytes(data)
        (lab / 'scripts').mkdir(parents=True)
        (lab / 'scripts/npc_variations.txt').write_bytes(b'"npc_variations"\n{\n}\n')
        fixes = {'models/monster/dullahan/a.txt': lambda data: data + b'+LAB', 'models/monster/dullahan/b.txt': lambda data: None,
                 'scripts/npc_variations.txt': lambda data: data + b'// lab\n'}
        with unittest.mock.patch.dict(snc.CONTENTS['s3-ep7-donegal-dullahan'], {'fixes': fixes}):
            manifest = snc.stage('s3-ep7-donegal-dullahan', na, lab, out, {}, [])
        self.assertEqual((out / 'models/monster/dullahan/a.txt').read_bytes(), b'NA+LAB')
        self.assertEqual({f['path'][-5:]: f['converted'] for f in manifest['files']}, {'a.txt': True, 'b.txt': False})
        self.assertEqual((out / 'merge/scripts/npc_variations.txt').read_bytes(), VARIATIONS + b'// lab\n')

    def test_a_rewrite_takes_other_files_of_the_na(self):
        root = Path(tempfile.mkdtemp())
        (root / 'b.gfx').write_bytes(b'LATER')
        spec = {'fixes': {'a.gfx': (lambda data, later: data + later, ('b.gfx',))}}
        self.assertEqual(snc.fixed(spec, 'a.gfx', b'NA+', {'b.gfx': root / 'b.gfx'}), b'NA+LATER')
        with self.assertRaises(snc.StageError):
            snc.fixed(spec, 'a.gfx', b'NA+', {})

    def test_the_base_of_a_material_the_map_patches_comes_along(self):
        # Berbhe (BB-2): the floor is `maps/t04/.../stone_floor_g_<x>_<y>_<z>`, a patch inside the BSP over a base
        # material the 1.69 lacks; without the base the engine drew the floor in wireframe
        root = Path(tempfile.mkdtemp())
        na, lab, out = root / 'na', root / 'lab', root / 'out'
        files = {
            'maps/3_23.bsp': with_pak(bsp(['maps/3_23/dullahan/wall_1_2_3'], []),
                                      {'materials/maps/3_23/dullahan/wall_1_2_3.vmt': PATCH,
                                       'materials/maps/3_23/c1_2_3.vtf': b'VTF-CUBEMAP'}),
            'materials/dullahan/wall.vmt': b'"LightmappedGeneric" { "$basetexture" "dullahan/wall" }',
            'materials/dullahan/wall.vtf': b'VTF',
        }
        for rel, data in files.items():
            (na / rel).parent.mkdir(parents=True, exist_ok=True)
            (na / rel).write_bytes(data)
        lab.mkdir()
        manifest = snc.stage('s3-ep7-donegal-dullahan', na, lab, out, {}, [])
        self.assertEqual({f['path'] for f in manifest['files']},
                         {'maps/3_23/3_23.bsp', 'materials/dullahan/wall.vmt', 'materials/dullahan/wall.vtf'})
        self.assertEqual(manifest['missing'], [])

    def test_gear_by_path_globs_and_only_the_named_maps(self):
        # the Abomination gear (N95-6b): weapon models and the armour folder by glob, neither a map the content does not
        # name (the raid's, left out of the maps here) nor the monster of the same folder name; player_costume.txt merges by the armour's model
        # folder, the other scripts by the content's needles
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
        gear = {**snc.CONTENTS['s3-ep6-berbhe-abominacao'], 'maps': ('3_20?',), 'files': ()}
        with unittest.mock.patch.dict(snc.CONTENTS, {'s3-ep6-berbhe-abominacao': gear}):
            manifest = snc.stage('s3-ep6-berbhe-abominacao', na, lab, out, {}, [])
        self.assertEqual({f['path'] for f in manifest['files']},
                         {'models/weapon/greatsword/greatsword_s3_ep6.mdl', 'models/armor/eochaid/pc_male_eochaid_upper.mdl'})
        merges = {m['path']: m['needles'] for m in manifest['merge']}
        needles = list(snc.CONTENTS['s3-ep6-berbhe-abominacao']['needles'])
        self.assertEqual(merges, {'scripts/npc_variations.txt': needles, 'scripts/weapon_greatsword.txt': needles,
                                  'scripts/player_costume.txt': ['models/armor/eochaid/']})

    def test_an_na_map_beside_the_169_one_of_the_same_name(self):
        # Ein Lacher (N95-12): only the NA map has the mode's start, and the ordinary battle keeps the 1.69's
        root = Path(tempfile.mkdtemp())
        na, lab, out = root / 'na', root / 'lab', root / 'out'
        patch = 'materials/maps/3_04/wall_1_2_3.vmt'
        files = {'maps/3_04.bsp': with_pak(bsp([], []), {patch: PATCH, 'materials/maps/3_04/c1_2_3.vtf': b'VTF'}),
                 'maps/minimap/3_04_minimap.vdf': b'VDF', 'scaleform/panel.gfx': b'GFX', 'scaleform/loading/3_04.dds': b'DDS',
                 snc.TEXT_SOURCE: '"lang"\n{\n"Tokens"\n{\n"HEROES_EQUALQUEST_A"\t"{0:rarityitem} x{1}"\n"HEROES_EVENT_EQUALQUEST_KOKR"\t"\uc544"\n"HEROES_OTHER"\t"x"\n}\n}\n'.encode('utf-16')}
        for rel, data in files.items():
            (na / rel).parent.mkdir(parents=True, exist_ok=True)
            (na / rel).write_bytes(data)
        (lab / 'maps/3_04').mkdir(parents=True)
        (lab / 'maps/3_04/3_04.bsp').write_bytes(b'1.69')
        content = {**snc.CONTENTS['ein-lacher'], 'maps_as': {'3_04_equal': '3_04'}, 'files': ('scaleform/panel.gfx',), 'made': {},
                   'own_text': {'HEROES_OURS': 'Ours.'}}
        with unittest.mock.patch.dict(snc.CONTENTS, {'ein-lacher': content}):
            manifest = snc.stage('ein-lacher', na, lab, out, {}, [])
        self.assertEqual({f['path'] for f in manifest['files']},
                         {'maps/3_04_equal/3_04_equal.bsp', 'maps/minimap/3_04_equal_minimap.vdf', 'scaleform/panel.gfx',
                          'scaleform/loading/3_04_equal.dds'})
        # the cube maps under both names (the walls' materials name the first, what moves asks for the second)
        self.assertEqual(snc.bsp_embedded((out / 'maps/3_04_equal/3_04_equal.bsp').read_bytes()),
                         {patch: PATCH, 'materials/maps/3_04/c1_2_3.vtf': b'VTF', 'materials/maps/3_04_equal/c1_2_3.vtf': b'VTF'})
        self.assertEqual(json.loads((out / snc.TEXT_FILE).read_text(encoding='utf-8')),
                         {'HEROES_EQUALQUEST_A': '{0:item} x{1}', 'HEROES_OURS': 'Ours.'})
        with unittest.mock.patch.dict(snc.CONTENTS, {'ein-lacher': {**content, 'maps_as': {'3_99_equal': '3_99'}}}):
            with self.assertRaises(snc.StageError):
                snc.stage('ein-lacher', na, lab, out, {}, [])

    PICTURES = ('scaleform/loading/3_23.dds', 'scaleform/loading/3_23_1.dds', 'maps/minimap/3_23_minimap.vdf',
                'maps/minimap/3_23_a_minimap.dds', 'maps/minimap/3_23_b_minimap.vdf', 'maps/minimap/3_23_b_minimap.dds')

    def map_with_pictures(self):
        """The NA tree of one map with a second floor, and an empty laboratory."""
        root = Path(tempfile.mkdtemp())
        minimap = lambda name: f'"m"\n{{\n\t"map_image_path"\t"img://maps/minimap/{name}_minimap.dds"\n}}\n'.encode()
        files = {'maps/3_23.bsp': bsp([], [], b'"OnStartTouch" "command,Command,load_minimap 3_23_b,0,-1"\n'
                                              b'"OnStartTouch" "command,Command,load_minimap 3_99,0,-1"\0'),
                 **{p: b'DDS' for p in self.PICTURES if p.endswith('.dds')},
                 'maps/minimap/3_23_minimap.vdf': minimap('3_23_a'), 'maps/minimap/3_23_b_minimap.vdf': minimap('3_23_b'),
                 # not of this map: another one, and a name that only starts the same way
                 'scaleform/loading/3_23_01.dds': b'DDS', 'scaleform/loading/3_23_night.dds': b'DDS', 'maps/minimap/3_24_minimap.vdf': minimap('3_24')}
        for rel, data in files.items():
            (root / 'na' / rel).parent.mkdir(parents=True, exist_ok=True)
            (root / 'na' / rel).write_bytes(data)
        (root / 'lab').mkdir()
        return root / 'na', root / 'lab', root / 'out'

    def test_a_map_comes_with_its_loading_screen_and_the_minimap_of_each_floor(self):
        # EP4 to EP9 and Berbhe were staged without them: the client asks for them by name, no lump says so
        na, lab, out = self.map_with_pictures()
        manifest = snc.stage('s3-ep7-donegal-dullahan', na, lab, out, {}, [])
        self.assertEqual({f['path'] for f in manifest['files']}, {'maps/3_23/3_23.bsp', *self.PICTURES})
        self.assertEqual(manifest['missing'], [])
        # the 1.69 wins where it has one
        (lab / 'scaleform/loading').mkdir(parents=True)
        (lab / 'scaleform/loading/3_23.dds').write_bytes(b'1.69')
        manifest = snc.stage('s3-ep7-donegal-dullahan', na, lab, out.parent / 'again', {}, [])
        self.assertNotIn('scaleform/loading/3_23.dds', {f['path'] for f in manifest['files']})

    def test_the_pictures_can_be_added_to_a_staged_content_and_nothing_else_changes(self):
        na, lab, out = self.map_with_pictures()
        full = snc.stage('s3-ep7-donegal-dullahan', na, lab, out, {}, [])
        old = {**full, 'files': [f for f in full['files'] if f['path'] not in self.PICTURES]}
        for rel in self.PICTURES:
            (out / rel).unlink()
        (out / snc.MANIFEST).write_text(json.dumps(old, indent=1), encoding='utf-8')
        before = {p: p.read_bytes() for p in out.rglob('*') if p.is_file() and p.name != snc.MANIFEST}
        self.assertEqual(set(snc.add_map_pictures(out, na, lab)), set(self.PICTURES))
        self.assertEqual(json.loads((out / snc.MANIFEST).read_text(encoding='utf-8')), full)  # as if staged now
        self.assertEqual({p: p.read_bytes() for p in before}, before)
        self.assertEqual(snc.add_map_pictures(out, na, lab), [])

    def test_a_marker_the_169_client_has_nothing_for_stops_the_staging(self):
        root = Path(tempfile.mkdtemp())
        text = root / 'na' / snc.TEXT_SOURCE
        text.parent.mkdir(parents=True)
        text.write_bytes('"lang"\n{\n"Tokens"\n{\n"HEROES_EQUALQUEST_A"\t"{0:craftskill} {1}"\n}\n}\n'.encode('utf-16'))
        (root / 'lab').mkdir()
        content = {**snc.CONTENTS['ein-lacher'], 'maps_as': {}, 'files': (), 'made': {}}
        with unittest.mock.patch.dict(snc.CONTENTS, {'ein-lacher': content}):
            with self.assertRaises(snc.StageError):
                snc.stage('ein-lacher', root / 'na', root / 'lab', root / 'out', {}, [])
        content['own_text'] = {'HEROES_EQUALQUEST_A': '{1}'}  # our own line settles it
        with unittest.mock.patch.dict(snc.CONTENTS, {'ein-lacher': content}):
            snc.stage('ein-lacher', root / 'na', root / 'lab', root / 'out', {}, [])

    def test_a_file_built_from_na_files_that_stay_out(self):
        root = Path(tempfile.mkdtemp())
        (root / 'na/scaleform').mkdir(parents=True)
        (root / 'lab').mkdir()
        (root / 'na/scaleform/a.dds').write_bytes(b'A')
        content = {**snc.CONTENTS['ein-lacher'], 'maps_as': {}, 'files': (),
                   'made': {'scaleform/new.dds': (lambda a, b: a + b, ('scaleform/a.dds', 'scaleform/b.dds'))}}
        with unittest.mock.patch.dict(snc.CONTENTS, {'ein-lacher': content}):
            with self.assertRaises(snc.StageError):
                snc.stage('ein-lacher', root / 'na', root / 'lab', root / 'out', {}, [])
            (root / 'na/scaleform/b.dds').write_bytes(b'B')
            files = snc.stage('ein-lacher', root / 'na', root / 'lab', root / 'out', {}, [])['files']
        self.assertEqual([(f['path'], f['sha256']) for f in files], [('scaleform/new.dds', snc.sc.sha256(b'AB'))])
        self.assertEqual((root / 'out/scaleform/new.dds').read_bytes(), b'AB')

    def test_the_markers_only_the_na_client_fills_in_become_the_169_ones(self):
        for line, wanted in {'{0:rarityitem} x{1}': '{0:item} x{1}', '{0:rarityitem:}?': '{0:item:}?', 'Say, {:name_relationship}.': 'Say, {:name}.',
                             '{:Name:}, {MARREC:NPC:s}': '{:name:}, {MARREC:npc:s}', '{0:D2} {a_b:item:s} {:maxlevel} %d [npc]{1}[/npc]':
                             '{0:D2} {a_b:item:s} {:maxlevel} %d [npc]{1}[/npc]'}.items():
            self.assertEqual(snc.na_text.as_169(line), wanted)
        self.assertEqual(snc.na_text.lost_markers({'B': '{2:time}', 'A': '{0:craftgrade}', 'C': '{0:item} time'}), ['A', 'B'])

    def test_a_renamed_map_needs_its_pak_lump_at_the_end(self):
        with self.assertRaises(snc.StageError):
            snc.map_under_name(bsp(['a'], ['b']), '3_04', '3_04_equal')

    def test_unknown_content_is_refused(self):
        with self.assertRaises(snc.StageError):
            snc.stage('nope', Path('.'), Path('.'), Path('.'))



class TextTest(unittest.TestCase):
    def test_content_tokens_from_the_na_resource(self):
        raw = ('"lang"\r\n{\r\n"Tokens"\r\n{\r\n"GameUI_Heroes_Quest_Set_36"\t"Donegal"\r\n'
               '"heroes_monster_npc_dullahan_general"\t"Dullahan"\r\n"Other"\t"x"\r\n}\r\n}\r\n').encode('utf-16')
        self.assertEqual(snc.content_text(raw, ('quest_set_36', 'npc_dullahan')),
                         {'GameUI_Heroes_Quest_Set_36': 'Donegal', 'heroes_monster_npc_dullahan_general': 'Dullahan'})

    def test_effects_of_an_event_script_are_followed_with_either_slash(self):
        script = (b'"CS_x"\n{\n\t"0"\t"AE_CL_PLAY_EFFECT\teffects\\cutscene\\S3_dullahan\\wind_start.efx"\n'
                  b'\t"5"\t"AE_CL_BEGIN_EFFECT\teffects/monster/a.efx bone_1 x"\n}\n')
        self.assertEqual(snc.event_effects(script), ['effects/cutscene/s3_dullahan/wind_start.efx', 'effects/monster/a.efx'])

    def test_the_cutscene_camera_gets_the_scene_animations_once(self):
        names = [b'models/editor/_anim/TU_S5-1.mdl', b'models/editor/_anim/old.mdl']
        table = 0x160
        body = bytearray(table + 8 * len(names))
        body[:4] = b'IDST'
        struct.pack_into('<i', body, 4, 44)
        for i, name in enumerate(names):
            struct.pack_into('<ii', body, table + 8 * i, 0, len(body) - (table + 8 * i))
            body += name + b'\0'
        struct.pack_into('<ii', body, snc.INCLUDE_COUNT, len(names), table)
        struct.pack_into('<i', body, snc.MDL_LENGTH, len(body))
        out = snc.camera_with_cutscenes(bytes(body), ['models/editor/_anim/s3_ch2_ep3_dullahan.mdl', 'models/editor/_anim/tu_s5-1.mdl'])
        count, index = struct.unpack_from('<ii', out, snc.INCLUDE_COUNT)
        read = [out[index + 8 * i + struct.unpack_from('<i', out, index + 8 * i + 4)[0]:].split(b'\0')[0] for i in range(count)]
        self.assertEqual(read, names + [b'models/editor/_anim/s3_ch2_ep3_dullahan.mdl'])  # the one it had is not repeated
        self.assertEqual(struct.unpack_from('<i', out, snc.MDL_LENGTH)[0], len(out))
        self.assertEqual(out[:len(body)][8:snc.MDL_LENGTH], bytes(body)[8:snc.MDL_LENGTH])
        self.assertEqual(snc.camera_with_cutscenes(out, ['models/editor/_anim/s3_ch2_ep3_dullahan.mdl']), out)

    def test_keys_the_imported_rows_name_come_without_a_needle(self):
        raw = ('"lang"\r\n{\r\n"Tokens"\r\n{\r\n"HEROES_QUEST_GOAL_648300"\t"Defeat Eviscerator"\r\n'
               '"HEROES_QUEST_GOAL_1"\t"x"\r\n}\r\n}\r\n').encode('utf-16')
        rows = [[(648300, 'quest_s3_ep7_saw_free_battle', 'HEROES_QUEST_GOAL_648300', 'kill npc_kobold saw', None)]]
        keys = snc.row_keys(rows)
        self.assertEqual(keys, {'heroes_quest_goal_648300'})  # a quest id or a target is not a text key
        self.assertEqual(snc.content_text(raw, (), keys), {'HEROES_QUEST_GOAL_648300': 'Defeat Eviscerator'})

    def test_a_quest_brings_its_banner_and_the_portrait_of_its_client(self):
        self.assertEqual(snc.quest_files([('quest_s3_ep7_saw_free_battle', 'MACHINA'), ('quest_x', None)]),
                         {'scaleform/target_monster/quest_s3_ep7_saw_free_battle_target.tga',
                          'scaleform/client_portrait/quest_client_machina.tga',
                          'scaleform/target_monster/quest_x_target.tga'})

    def test_a_status_effect_brings_what_it_draws_and_its_icon(self):
        self.assertEqual(snc.status_files([{'Type': 'ghost_teleport', 'IconType': 'Status_dot1', 'Duration': 3,
                                            'StartEFX': 'effects\\monster\\S3_ghost\\warning_spawn.efx', 'EndEFX': None},
                                           {'Type': 'freeze_player_second_1', 'IconType': None, 'StartEFX': None}]),
                         {'effects/monster/s3_ghost/warning_spawn.efx', 'scaleform/status_effect_icon/status_dot1.tga'})

    def test_text_repair_takes_the_na_english_of_the_korean_lines(self):
        def text(**lines):
            return '"lang"\r\n{\r\n"Tokens"\r\n{\r\n' + ''.join(f'"{k}"\t"{v}"\r\n' for k, v in lines.items()) + '}\r\n}\r\n'

        korean = '\uc5ec\uad00'
        english = text(INN=korean, DONE='Forge', SAME=korean, GONE=korean, BLANK=korean, ITEM=korean + ' {0:item}',
                       WHO='{CAT:npc:\uc640} %d', SALE=korean + ' 10%', ONLY=korean)
        european = text(INN='Tavern', DONE='Forge', ONLY='Only', EU=korean)
        na = text(Inn='Inn', DONE='Smithy', SAME=korean, BLANK=' ', ITEM='Got {0:rarityitem}', WHO='%d with {CAT:npc}',
                  SALE='10% Discount', ONLY='Lone', EU='Europe')
        with tempfile.TemporaryDirectory() as temp:
            root, out = Path(temp) / 'na', Path(temp) / 'out'
            (root / snc.TEXT_SOURCE).parent.mkdir(parents=True)
            (root / snc.TEXT_SOURCE).write_bytes(na.encode('utf-16'))
            manifest = snc.stage_text_repair(root, [english, european], out)
            self.assertEqual(json.loads((out / snc.TEXT_FILE).read_text(encoding='utf-8')),
                             {'Inn': 'Inn', 'WHO': '%d with {CAT:npc}', 'SALE': '10% Discount', 'ONLY': 'Lone', 'EU': 'Europe'})
            self.assertEqual(json.loads((out / snc.MANIFEST).read_text(encoding='utf-8')), manifest)
        self.assertEqual(manifest['skipped'], {'blank in the NA': 1, 'no NA line': 1, 'other placeholders': 1,
                                               'untranslated in the NA': 1})
        self.assertEqual(manifest['skipped_placeholders'], ['item'])

if __name__ == '__main__':
    unittest.main()
