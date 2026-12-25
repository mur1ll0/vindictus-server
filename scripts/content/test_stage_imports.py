import json
import shutil
import sqlite3
import tempfile
import unittest
from contextlib import closing
from pathlib import Path

import stage_imports as si


def base_db(path=':memory:'):
    db = sqlite3.connect(path)
    db.executescript("""
        CREATE TABLE FeatureMatrix (Feature TEXT, [EN-EU] TEXT, [EN-EU-X-GM] TEXT, [ZH-TW-X-GM] TEXT);
        INSERT INTO FeatureMatrix VALUES ('CurrentVer','3.09.00','3.09.00','3.01.01'), ('S3EP5','3.09.00','3.09.00',NULL),
            ('MaxLevel','90','90','90'), ('S3EP1','3.01.00','3.01.00','3.01.00');
        CREATE TABLE LevelUpExpInfo (Level INT, RequiredExp INT, Feature TEXT);
        INSERT INTO LevelUpExpInfo VALUES (89, 10, 'S3EP1'), (90, 20, 'Disable'), (91, 30, 'Disable'), (95, 40, 'Disable');
        CREATE TABLE QuestInfo (ID TEXT, QuestSet INT, AutoReveal TEXT, Feature TEXT);
        INSERT INTO QuestInfo VALUES ('quest_old', 30, 'False', 'S3EP1'), ('quest_s3_ep5_eochaid', 34, 'False', 'S3EP5');
        CREATE TABLE QuestDifficultyInfo (QuestID TEXT, Difficulty INT, MinLevel INT, Feature TEXT);
        CREATE TABLE QuestGoalInfo (ID INT, QuestID TEXT, Target TEXT, XP INT);
        CREATE TABLE MonsterInfo (Identifier INT, Class TEXT, Variation TEXT, Difficulty INT, HP1 INT, ATK INT, DEF INT,
                                  HP2 INT, HP3 INT, HP4 INT, HP5 INT);
        INSERT INTO MonsterInfo VALUES (803, 'npc_lughlamhfada', 'general', -1, 2000, 100, 50, 0, 0, 0, 0);
        CREATE TABLE ItemClassInfo (ItemClass TEXT, Category TEXT, ClassRestriction INT, RequiredSkill TEXT, RequiredSkillRank INT, Feature TEXT);
        INSERT INTO ItemClassInfo VALUES ('combine_wpart1_lv90_regina_5_1', 'COMBINE_PART', 2047, NULL, 0, NULL),
            ('combine_wpart1_lv95_dullahan_5_1', 'COMBINE_PART', 2047, NULL, 0, NULL), ('etc_regina_head_acc', 'RAREITEM', 2047, NULL, 0, NULL),
            ('sealed_power_dullahan', 'RAREITEM', 2047, NULL, 0, NULL), ('enchant_scroll', 'ENCHANT_SCROLL', 2047, NULL, 0, NULL),
            ('greatsword_lughlamhfada', 'WEAPON', 64, 'skill_hurk_greatsword_mastery', 11, NULL),
            ('upper_old', 'TUNIC', 2, NULL, 0, NULL);
        CREATE TABLE EquipItemInfo (ItemClass TEXT, EquipClass TEXT, CostumeType INT, ATK INT);
        CREATE TABLE Sectors (QuestID TEXT, Sequence INT, SectorID INT, BSPName TEXT, SubSector TEXT, Weight INT,
                              MinPropItemNum INT, MaxPropItemNum INT, GoldDropTotal INT, GoldDropPerProp INT);
        INSERT INTO Sectors VALUES ('quest_s3_ep4_lughlamhfada', 1, 14100, '3_15', NULL, 100, 0, 0, 0, 0);
        CREATE TABLE SectorGroupInfo (QuestID TEXT, FromGroup INT, FromSector INT, FromTrigger TEXT, ToGroup INT, ToSpawnPoint TEXT, Feature TEXT);
        CREATE TABLE Entity (ID INT, SectorID INT);
        INSERT INTO Entity VALUES (1, 14100);
        CREATE TABLE EntityAttribute (EntityID INT, Name TEXT, Value TEXT);
        INSERT INTO EntityAttribute VALUES (1, 'classname', 'trigger_once');
        CREATE TABLE MonsterDropItemInfo (MonsterID INT, QuestID TEXT, Difficulty INT, ItemClassEX TEXT, Weight INT,
                                          IsAbsolute TEXT, IsRequiredClass TEXT, IsUniqueDrop TEXT, Feature TEXT);
        INSERT INTO MonsterDropItemInfo VALUES (781, NULL, 99, 'combine_wpart1_lv90_regina_5_1', 340, 'True', 'False', 'False', NULL),
            (781, NULL, 99, 'etc_regina_head_acc', 800, 'True', 'False', 'False', NULL),
            (781, NULL, 1, 'combine_wpart1_lv90_regina_5_1', 300, 'True', 'False', 'False', NULL);
    """)
    return db


def na_db(path):
    db = sqlite3.connect(path)
    db.executescript("""
        CREATE TABLE QuestInfo (ID TEXT, QuestSet INT, AutoReveal INT, IsRaid INT, Feature TEXT);
        INSERT INTO QuestInfo VALUES ('quest_s3_ep7_dullahan', 36, 1, 1, 'S3EP7&&!S4EP4'), ('quest_s3_ep7_dullahan', 36, 0, 1, 'S4EP4'),
            ('quest_s3_ep5_eochaid', 34, 0, 1, 'S3EP5'), ('quest_other', 1, 0, 0, NULL),
            ('quest_s3_ep7_dullahan_equal', 36, 0, 1, 'S4EP4');
        CREATE TABLE QuestDifficultyInfo (QuestID TEXT, Difficulty INT, MinLevel INT, ProperMinLevel INT, Feature TEXT);
        INSERT INTO QuestDifficultyInfo VALUES ('quest_s3_ep7_dullahan', 1, 95, 95, NULL), ('quest_s3_ep7_dullahan', 1, 99, 99, 'S4EP1'),
            ('quest_s3_ep7_dullahan_equal', 1, 95, 95, NULL);
        CREATE TABLE QuestGoalInfo (ID INT, QuestID TEXT, Target TEXT, XP INT, ExtendLimitTime INT);
        INSERT INTO QuestGoalInfo VALUES (700, 'quest_s3_ep7_dullahan', 'kill npc_dullahan general', 2400000, 0),
            (701, 'quest_s3_ep7_dullahan_equal', 'kill npc_dullahan general', 2400000, 0);
        CREATE TABLE MonsterInfo (Identifier INT, Class TEXT, Variation TEXT, Difficulty INT, HP1 INT, ATK INT, DEF INT,
                                  HP2 INT, HP3 INT, HP4 INT, HP5 INT, Down_Damage INT, Feature TEXT);
        CREATE TABLE ItemClassInfo (ItemClass TEXT, Category TEXT, ClassRestriction TEXT, RequiredSkill TEXT, RequiredSkillRank INT,
                                    Draft INT, Feature TEXT);
        INSERT INTO ItemClassInfo VALUES ('greatsword_dullahan', 'WEAPON', 'hurk', NULL, 0, 1, NULL),
            ('upper_dullahan_cloth', 'TUNIC', 'female', NULL, 0, 1, NULL), ('teide_dullahan', 'WEAPON', 'grimden', NULL, 0, 1, NULL),
            ('combine_apart2_lv95_5_1', 'COMBINE_PART', 'all', NULL, 0, 1, NULL), ('avatar_dullahan', 'AVATAR_X', 'all', NULL, 0, 1, NULL);
        CREATE TABLE EquipItemInfo (ItemClass TEXT, EquipClass TEXT, CostumeType INT, ATK INT, Feature TEXT);
        INSERT INTO EquipItemInfo VALUES ('greatsword_dullahan', 'GREATSWORD', 10011, 14800, NULL), ('teide_dullahan', 'TEIDE', 1, 1, NULL);
        INSERT INTO MonsterInfo VALUES (976, 'npc_dullahan', 'general', -1, 10000, 400, 100, 0, 0, 0, 0, 1, 'S4EP1&&!S4EP4'),
            (976, 'npc_dullahan', 'general', -1, 8000, 400, 100, 0, 0, 0, 0, 1, '!S4EP1&&!S4EP4'),
            (989, 'npc_ghost', 'general', -1, 5000, 200, 100, 0, 0, 0, 0, 1, NULL),
            (803, 'npc_lughlamhfada', 'general', -1, 4000, 200, 100, 0, 0, 0, 0, 1, '!S4EP1&&!S4EP4');
    """)
    db.commit()
    return db


SPEC = {
    'era': ['S3EP7'],
    'contents': [{'slug': 's3-ep7-test', 'quests': '^quest_s3_ep7_', 'feature': 'S3EP7', 'monsters': [['npc_ghost', None]],
                  'scale_from': ['npc_lughlamhfada', 'general'],
                  'set': {'QuestInfo': {'quest_s3_ep7_dullahan': {'QuestSet': 37}}},
                  'items': '(_dullahan|_lv95)', 'counterpart': [['_dullahan', '_lughlamhfada']]}],
    'feature_rows': [{'Feature': 'S3EP7', 'template': 'S3EP5'}, {'Feature': 'S3EP7_FREE', 'template': 'S3EP5', 'enabled': False}],
    'feature_values': {'MaxLevel': {'from': '90', 'to': '95'}},
    'level_exp': {'levels': [90, 91], 'feature': 'S3EP1'},
    'sectors': [{'quest': 'quest_s3_ep7_dullahan', 'sector': 17100, 'bsp': '3_23',
                 'entities': [[['classname', 'trigger_once'], ['targetname', 'trig_boss']],
                              [['classname', 'npc_template_maker'], ['TemplateName', 'npc_dullahan general']]]}],
    'drops': [{'monster': 976, 'template': 781, 'replace': [['lv90_regina', 'lv95_dullahan']],
               'extra': [['sealed_power_dullahan', 800]]}],
}


class ExpressionTest(unittest.TestCase):
    def test_era_expressions(self):
        era = {'s3ep7'}
        self.assertTrue(si.holds(None, era))
        self.assertTrue(si.holds('S3EP7&&!S4EP4', era))
        self.assertFalse(si.holds('S4EP4', era))
        self.assertTrue(si.holds('!S4EP1&&!S4EP4', era))
        self.assertTrue(si.holds('(S4EP1||S3EP7)', era))
        with self.assertRaises(si.StageImportError):
            si.holds('__import__("os")', era)

    def test_enabled_features_follow_current_version(self):
        db = base_db()
        enabled = si.enabled_features(db)
        self.assertIn('s3ep5', enabled)
        self.assertIn('maxlevel', enabled)
        self.assertNotIn('s3ep7', enabled)


class BuildTest(unittest.TestCase):
    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        na_db(self.dir / 'na.db3').close()
        base = base_db(str(self.dir / 'base.db3'))
        base.commit()
        base.close()
        self.result = si.build('s3-ep7-test', SPEC, self.dir / 'na.db3', self.dir / 'base.db3', self.dir / 'out')
        self.path = Path(self.result['path'])

    def test_one_row_per_key_in_the_era(self):
        # no grimden weapon, no unknown category; the "_equal" quest of a later era leaves with its difficulty and goal
        self.assertEqual(self.result['rows'], {'QuestInfo': 1, 'QuestDifficultyInfo': 1, 'QuestGoalInfo': 1, 'MonsterInfo': 3,
                                               'ItemClassInfo': 3, 'EquipItemInfo': 1})
        with closing(sqlite3.connect(self.path)) as db:
            self.assertEqual(db.execute('SELECT Feature FROM QuestInfo').fetchall(), [('S3EP7&&!S4EP4',)])
            self.assertEqual(db.execute("SELECT HP1 FROM MonsterInfo WHERE Class='npc_dullahan'").fetchall(), [(8000,)])

    def test_converted_rows_take_the_target_form(self):
        db = base_db()
        rows = si.imported_rows(db, [self.path], SPEC)
        self.assertEqual(rows['QuestInfo'], [('quest_s3_ep7_dullahan', 37, 'True', 'S3EP7')])  # `set` applied
        self.assertEqual(rows['QuestDifficultyInfo'], [('quest_s3_ep7_dullahan', 1, 95, None)])  # no NA feature: none
        self.assertEqual(rows['QuestGoalInfo'], [(700, 'quest_s3_ep7_dullahan', 'kill npc_dullahan general', 2400000)])
        # the 1.69 Lugh is half the NA's: HP scaled by 0.5, ATK by 0.5, DEF by 0.5; the Lugh row itself stays out
        monsters = {r[1]: r for r in rows['MonsterInfo']}
        self.assertEqual(set(monsters), {'npc_dullahan', 'npc_ghost'})
        self.assertEqual(monsters['npc_dullahan'][4:7], (4000, 200, 50))

    def test_items_take_the_counterpart_requirement_or_the_class_words(self):
        rows = si.imported_rows(base_db(), [self.path], SPEC)
        items = {r[0]: r for r in rows['ItemClassInfo']}
        self.assertEqual(items['greatsword_dullahan'][2:5], (64, 'skill_hurk_greatsword_mastery', 11))
        self.assertEqual(items['upper_dullahan_cloth'][2], sum(1 << i for i in (1, 2, 5, 7, 8, 10, 11)))
        self.assertEqual(items['combine_apart2_lv95_5_1'][2], 4095)
        self.assertEqual(rows['EquipItemInfo'], [('greatsword_dullahan', 'GREATSWORD', 10011, 14800)])
        self.assertEqual(si.class_mask('dualsword'), 33)
        self.assertEqual(si.class_mask('grimden'), 0)

    def test_an_identifier_of_another_169_monster_is_refused(self):
        db = base_db()
        db.execute("UPDATE MonsterInfo SET Identifier=989 WHERE Class='npc_lughlamhfada'")
        with self.assertRaises(si.StageImportError):
            si.imported_rows(db, [self.path], SPEC)

    def test_existing_quests_stay_as_the_169_has_them(self):
        with closing(sqlite3.connect(self.dir / 'ep5.db3')) as db:
            db.executescript("""CREATE TABLE _meta (key TEXT, value TEXT); INSERT INTO _meta VALUES ('slug','s3-ep7-test'),('feature','S3EP5');
                CREATE TABLE QuestInfo (ID TEXT, QuestSet INT, AutoReveal INT, Feature TEXT);
                INSERT INTO QuestInfo VALUES ('quest_s3_ep5_eochaid', 34, 1, 'S3EP5');""")
        rows = si.imported_rows(base_db(), [self.dir / 'ep5.db3'], SPEC)
        self.assertEqual(rows['QuestInfo'], [])


class WrittenTest(unittest.TestCase):
    def test_a_status_effect_of_the_na_comes_from_a_169_one(self):
        db = base_db()
        db.executescript('''CREATE TABLE StatusEffectGroupInfo (Type TEXT, Level INT, Duration INT, Effect1 TEXT);
                            INSERT INTO StatusEffectGroupInfo VALUES ('revive', 1, 5, 'invincible'), ('other', 1, 9, NULL);''')
        spec = {'status_effects': [{'Type': 'fall', 'template': 'revive', 'set': {'Duration': 3}}]}
        rows = si.written_rows(db, spec)['StatusEffectGroupInfo']
        self.assertEqual(rows, [('fall', 1, 3, 'invincible')])
        db.executemany('INSERT INTO StatusEffectGroupInfo VALUES (?,?,?,?)', rows)
        self.assertNotIn('StatusEffectGroupInfo', si.written_rows(db, spec))  # already there
        with self.assertRaisesRegex(si.StageImportError, 'no template'):
            si.written_rows(db, {'status_effects': [{'Type': 'fall', 'template': 'none', 'set': {}}]})

    def test_the_status_effects_of_a_content_come_from_the_na(self):
        with closing(sqlite3.connect(':memory:')) as na, closing(base_db()) as db:
            na.executescript('''CREATE TABLE QuestInfo (ID TEXT); CREATE TABLE QuestDifficultyInfo (QuestID TEXT, Difficulty INT);
                CREATE TABLE QuestGoalInfo (ID INT, QuestID TEXT, Target TEXT); CREATE TABLE MonsterInfo (Identifier INT, Class TEXT, Variation TEXT, Difficulty INT);
                CREATE TABLE StatusEffectGroupInfo (Type TEXT, Level INT, Duration INT, Effect1 TEXT, CasterSeparation INT);
                INSERT INTO StatusEffectGroupInfo VALUES ('burn', 2, 5, 'poison', 0), ('burn', 1, 5, 'poison', 0), ('other', 1, 9, NULL, 0);''')
            content = {'slug': 's3-ep7-test', 'quests': '(?!)', 'feature': 'S3EP7', 'status_effects': ['burn']}
            cols, rows = si.select(na, db, content, [])['StatusEffectGroupInfo']
            self.assertEqual([r[:2] for r in rows], [('burn', 1), ('burn', 2)])
            with self.assertRaisesRegex(si.StageImportError, 'no status effect'):
                si.select(na, db, {**content, 'status_effects': ['burn', 'none']}, [])
            db.executescript('''CREATE TABLE StatusEffectGroupInfo (Type TEXT, Level INT, Duration INT, Effect1 TEXT);
                                INSERT INTO StatusEffectGroupInfo VALUES ('burn', 1, 7, 'fire');''')
            na.execute('CREATE TABLE _meta (key TEXT, value TEXT)')
            self.assertEqual(si.converted(db, na, 'StatusEffectGroupInfo', 'S3EP7', set())[1],
                             [('burn', 2, 5, 'poison'), ('other', 1, 9, None)])  # the 1.69's own row stays

    def test_the_scrolls_the_169_lacks_come_with_their_effects(self):
        with closing(sqlite3.connect(':memory:')) as na, closing(sqlite3.connect(':memory:')) as db:
            na.executescript("""CREATE TABLE EnchantInfo (ID INT, EnchantClass TEXT, EnchantGroup TEXT, ItemConstraint TEXT, ItemConstraintDesc TEXT,
                    MinLevel INT, MinSuccessRatio INT, MaxSuccessRatio INT, DestructionRatio INT, MiniGameSize INT, Duration INT, IgnoreMaxArmor TEXT);
                CREATE TABLE EnchantGroupInfo (EnchantGroup TEXT, IsPrefix TEXT, EnchantType TEXT, EnchantLevel INT, MinArgValue INT, MaxArgValue INT);
                CREATE TABLE EnchantStatInfo (EnchantGroup TEXT, [Order] INT, Condition TEXT, Stat TEXT);
                CREATE TABLE StatusEffectGroupInfo (Type TEXT, Level INT, Effect1 TEXT, Effect1_Arg1 TEXT);
                INSERT INTO EnchantGroupInfo VALUES ('chaos', 'True', 'TEMP', 10, 0, 0), ('dash', 'True', 'TEMP', 11, 0, 0), ('coat', 'False', 'TEMP', 7, 0, 0),
                    ('time', 'True', 'TEMP', 9, 0, 0);
                INSERT INTO EnchantInfo VALUES (1, 'time', 'time', 'WEAPON', 'c', NULL, 1, 2, 0, 100, 0, 'False'), (2, 'time_100', 'time', 'WEAPON', 'c', NULL, 1, 2, 0, 100, 0, 'False'),
                    (3, 'winds_coat_100', 'coat', 'WEAPON', 'c', NULL, 1, 2, 0, 100, 0, 'False'), (7, 'chaos', 'chaos', 'RHOD, WEAPON', 'c', 110, 25, 40, 40, 100, 0, 'False'),
                    (8, 'chaos_maxbind_100', 'chaos', 'WEAPON', 'c', 110, 100, 100, 0, 100, 0, 'False'), (9, 'dash', 'dash', 'RHOD', 'c', 110, 25, 40, 40, 100, 0, 'False'),
                    (10, 'chaos_tuto', 'chaos', 'WEAPON', 'c', 110, 25, 40, 40, 100, 0, 'False');
                INSERT INTO EnchantStatInfo VALUES ('chaos', 1, NULL, 'ATK+10'), ('chaos', 2, NULL, '@enchant_hp+1'), ('dash', 1, NULL, 'ATK+1'),
                    ('coat', 1, NULL, '@enchant_balance+1'), ('time', 1, NULL, 'DEX+1');
                INSERT INTO StatusEffectGroupInfo VALUES ('enchant_buff_hp', 1, 'health_adder', '1'), ('enchant_hp', 1, 'take_damage_invoker', 'enchant_buff_hp'),
                    ('enchant_balance', 1, 'x', '0'), ('other', 1, 'x', '0');""")
            db.executescript("""CREATE TABLE EnchantInfo (ID INT, EnchantClass TEXT, IsPrefix TEXT, EnchantLevel INT, ItemConstraint TEXT, Feature TEXT);
                CREATE TABLE EnchantStatInfo (EnchantClass TEXT, [Order] INT, Condition TEXT, ConditionDesc TEXT, Stat TEXT, StatDesc TEXT);
                CREATE TABLE ItemClassInfo (ItemClass TEXT, Category TEXT); CREATE TABLE StatusEffectGroupInfo (Type TEXT, Level INT, Effect1 TEXT);
                INSERT INTO EnchantInfo VALUES (5, 'time', 'True', 9, 'WEAPON', NULL), (6, 'time_100', 'True', 9, 'WEAPON', NULL), (7, 'winds_coat_100', 'False', 7, 'WEAPON', NULL);
                INSERT INTO EnchantStatInfo VALUES ('time', 1, 'level>=(3)', 'd', 'STR+1', 's');
                INSERT INTO StatusEffectGroupInfo VALUES ('enchant_balance', 1, 'x');""")
            info, stats, effects = si.enchant_rows(na, db, {'skip': '_tuto$'})
            self.assertEqual([r[1:5] for r in info[1]], [('chaos', 'True', 'TEMP', 10)])  # not the Rhod's, the bound one, the tutorial's
            self.assertEqual([(r[0], r[1], r[2], r[4]) for r in stats[1]],
                             [('time_100', 1, 'level>=(3)', 'STR+1'), ('winds_coat_100', 1, None, '@enchant_balance+1'),
                              ('chaos', 1, None, 'ATK+10'), ('chaos', 2, None, '@enchant_hp+1')])
            self.assertEqual([r[0] for r in effects[1]], ['enchant_buff_hp', 'enchant_hp'])  # and the one it gives
            na.executescript('DROP TABLE EnchantInfo; CREATE TABLE _meta (key TEXT, value TEXT)')
            for name, (cols, rows) in (('EnchantInfo', info), ('EnchantStat', stats)):
                na.execute(f'CREATE TABLE {name} ({",".join(f"[{c}]" for c in cols)})')
                na.executemany(f'INSERT INTO {name} VALUES ({",".join("?" * len(cols))})', rows)
            self.assertEqual(si.converted(db, na, 'EnchantInfo', 'S3EP5', set())[1], [(8, 'chaos', 'True', 10, 'RHOD, WEAPON', None)])
            na.execute("DELETE FROM StatusEffectGroupInfo WHERE Type='enchant_hp'")
            na.executescript('DROP TABLE EnchantInfo; CREATE TABLE EnchantInfo (ID INT, EnchantClass TEXT, EnchantGroup TEXT, ItemConstraint TEXT, ItemConstraintDesc TEXT, MinSuccessRatio INT, MaxSuccessRatio INT, DestructionRatio INT, MiniGameSize INT, Duration INT, IgnoreMaxArmor TEXT);'
                             "INSERT INTO EnchantInfo VALUES (7, 'chaos', 'chaos', 'WEAPON', 'c', 25, 40, 40, 100, 0, 'False')")
            with self.assertRaisesRegex(si.StageImportError, 'no status effect enchant_hp'):
                si.enchant_rows(na, db, {})

    def test_sectors_entities_features_and_drops(self):
        db = base_db()
        rows = si.written_rows(db, SPEC)
        self.assertEqual(rows['FeatureMatrix'], [('S3EP7', '3.09.00', '3.09.00', None), ('S3EP7_FREE', None, None, None)])
        self.assertEqual(rows['Sectors'], [('quest_s3_ep7_dullahan', 1, 17100, '3_23', None, 100, 0, 0, 0, 0)])
        first = si.ENTITY_BASE + 17100 * 1000
        self.assertEqual(rows['Entity'], [(first, 17100), (first + 1, 17100)])
        self.assertIn((first + 1, 'TemplateName', 'npc_dullahan general'), rows['EntityAttribute'])
        drops = [(r[2], r[3], r[4]) for r in rows['MonsterDropItemInfo']]
        # the regina item that has no dullahan counterpart (etc_regina_head_acc) stays out; extras per difficulty
        self.assertEqual(drops, [(99, 'combine_wpart1_lv95_dullahan_5_1', 340), (1, 'combine_wpart1_lv95_dullahan_5_1', 300),
                                 (99, 'sealed_power_dullahan', 800), (1, 'sealed_power_dullahan', 800)])
        self.assertTrue(all(r[0] == 976 for r in rows['MonsterDropItemInfo']))

    def test_rooms_become_triggers_spawners_and_counters(self):
        room = {'trigger': 'trig_room_lock_1', 'outputs': ['command_lock_1,command,force_start_touch trig_lock_1,0,-1'],
                'spawns': ['spawn_point_1_1_1 npc_morbus normal_ice 4/2'], 'clear': 'lock_1',
                'boss': {'spawn': 'spawn_point_boss npc_kobold saw 1', 'drop_item': 3, 'outputs': ['bgm_boss,StopSound,1,0,1']}}
        sector = {**SPEC['sectors'][0], 'entities': [], 'prop_items': [6, 18], 'rooms': [room, {'trigger': 'trig_door2'}],
                  'clear': {'lock_1': ['command_lock_break_1,command,force_start_touch trig_lock_break_1,0,-1']}}
        trigger, maker, boss, door, counter = si.sector_entities(sector)
        self.assertEqual(trigger, [['classname', 'trigger_once'], ['targetname', 'trig_room_lock_1'], ['StartDisabled', '0'],
                                   ['OnStartTouch', 'npc_maker_1_1,Enable,0,0,-1'], ['OnStartTouch', 'npc_boss_1,Enable,0,0,-1'],
                                   ['OnStartTouch', 'command_lock_1,command,force_start_touch trig_lock_1,0,-1']])
        values = dict(maker)
        self.assertEqual((values['TemplateName'], values['DestinationGroup'], values['MaxNPCCount'], values['MaxLiveChildren']),
                         ('npc_morbus normal_ice', 'spawn_point_1_1_1', '4', '2'))
        self.assertEqual(maker[-1], ['OnAllSpawnedDead', 'counter_lock_1,Add,1,0,1'])
        self.assertEqual(boss[-3:], [['DropItem', '3'], ['OnAllSpawnedDead', 'bgm_boss,StopSound,1,0,1'],
                                     ['OnAllSpawnedDead', 'counter_lock_1,Add,1,0,1']])
        self.assertEqual(door, [['classname', 'trigger_once'], ['targetname', 'trig_door2'], ['StartDisabled', '0']])
        self.assertEqual((dict(counter)['max'], counter[-1][0]), ('2', 'OnHitMax'))
        rows = si.written_rows(base_db(), {**SPEC, 'sectors': [sector]})
        self.assertEqual((len(rows['Entity']), rows['Sectors'][0][6:8]), (5, (6, 18)))

    def test_a_sector_takes_the_map_and_the_entities_of_another(self):
        story = {'quest': 'quest_story', 'sequence': 2, 'sector': 60701, 'same_as': 17100, '_doc': 'story'}
        first, copy = si.shared_sectors([SPEC['sectors'][0], story])
        self.assertEqual(copy, {**first, **{k: v for k, v in story.items() if k != 'same_as'}})
        rows = si.written_rows(base_db(), {**SPEC, 'sectors': [first, copy]})
        self.assertEqual(rows['Sectors'][1][:4], ('quest_story', 2, 60701, first['bsp']))
        by_sector = lambda s: [r[1:] for r in rows['EntityAttribute'] if (r[0] - si.ENTITY_BASE) // 1000 == s]
        self.assertEqual(by_sector(60701), by_sector(17100))

    def test_a_sector_takes_the_entities_of_a_169_one(self):
        story = {'quest': 'quest_story', 'sequence': 1, 'sector': 60702, 'bsp': '3_15', 'same_as': 14100}
        self.assertEqual(si.shared_sectors([story]), [story])  # not of the file: left for written_rows
        rows = si.written_rows(base_db(), {**SPEC, 'sectors': [story]})
        first = si.ENTITY_BASE + 60702 * 1000
        self.assertEqual((rows['Entity'], rows['EntityAttribute']), ([(first, 60702)], [(first, 'classname', 'trigger_once')]))
        with self.assertRaises(si.StageImportError):
            si.written_rows(base_db(), {**SPEC, 'sectors': [{**story, 'same_as': 14999}]})

    def test_a_copy_may_have_other_monsters_and_a_swap_that_finds_none_is_an_error(self):
        first = {'quest': 'q', 'sequence': 1, 'sector': 1, 'bsp': '3_16', 'rooms': [
            {'trigger': 't', 'spawns': ['a npc_morbus normal 1', 'b npc_gnoll infected_elite 1', 'c npc_morbus normal_ice 1']}]}
        copy = {'quest': 'r', 'sequence': 1, 'sector': 2, 'same_as': 1,
                'swap': [[r'npc_morbus normal\b(?!_)', 'npc_morbus agile'], ['npc_gnoll infected_elite', 'npc_morbus normal']]}
        self.assertEqual(si.shared_sectors([first, copy])[1]['rooms'][0]['spawns'],
                         ['a npc_morbus agile 1', 'b npc_morbus normal 1', 'c npc_morbus normal_ice 1'])
        with self.assertRaises(si.StageImportError):
            si.shared_sectors([first, {**copy, 'swap': [['npc_toad', 'npc_morbus agile']]}])

    def test_monsters_of_a_group_sleep_until_it_wakes(self):
        of = lambda text: dict(si._maker('m', text, []))
        alone, together = of('p npc_creta ice 1'), of('p npc_creta ice 2/1 @1')
        self.assertEqual((alone['GroupNumber'], alone['WakeUpDistance']), ('0', '1000'))
        self.assertEqual((together['MaxNPCCount'], together['MaxLiveChildren'], together['GroupNumber'], together['WakeUpDistance']), ('2', '1', '1', '-1'))

    def test_rooms_refuse_unreadable_spawns_and_unknown_groups(self):
        for bad in ({'rooms': [{'trigger': 't', 'spawns': ['spawn_point_1 npc_morbus 2']}]},
                    {'rooms': [{'trigger': 't', 'spawns': ['spawn_point_1 npc_morbus normal 1/2']}]},
                    {'rooms': [{'trigger': 't', 'spawns': ['spawn_point_1 npc_morbus normal 1'], 'clear': 'x'}]},
                    {'rooms': [{'trigger': 't'}], 'clear': {'x': ['door,Open,,0,-1']}}):
            with self.assertRaises(si.StageImportError):
                si.sector_entities(bad)

    def test_drops_shared_by_monsters_and_kept_items(self):
        rows = si.written_rows(base_db(), {**SPEC, 'drops': [
            {'monsters': [981, 982], 'template': 781, 'replace': [['lv90_regina', 'lv95_dullahan']], 'keep': '^etc_'}]})
        found = [(r[0], r[2], r[3]) for r in rows['MonsterDropItemInfo']]
        self.assertEqual(found[:3], [(981, 99, 'combine_wpart1_lv95_dullahan_5_1'), (981, 99, 'etc_regina_head_acc'),
                                     (981, 1, 'combine_wpart1_lv95_dullahan_5_1')])
        self.assertEqual([r[1:] for r in found[3:]], [r[1:] for r in found[:3]])

    def test_refusals(self):
        db = base_db()
        with self.assertRaises(si.StageImportError):
            si.written_rows(db, {**SPEC, 'sectors': [{**SPEC['sectors'][0], 'sector': 14100}]})
        with self.assertRaises(si.StageImportError):
            si.written_rows(db, {**SPEC, 'drops': [{'monster': 781, 'template': 781}]})
        with self.assertRaises(si.StageImportError):
            si.written_rows(db, {**SPEC, 'drops': [{'monster': 976, 'template': 781, 'extra': [['missing_item', 1]]}]})
        path = Path(tempfile.mkdtemp()) / 'spec.json'
        path.write_text('{"sectors": [{"quest": "q", "sector": 1, "bsp": "3_23", "entities": [["classname"]]}]}')
        with self.assertRaises(si.StageImportError):
            si.load_spec(path)


class OverlayTest(unittest.TestCase):
    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        na_db(self.dir / 'na.db3').close()
        base = base_db(str(self.dir / 'base.db3'))
        base.commit()
        base.close()
        self.path = Path(si.build('s3-ep7-test', SPEC, self.dir / 'na.db3', self.dir / 'base.db3', self.dir / 'out')['path'])

    def test_server_views_add_rows_after_the_original_ones(self):
        db = sqlite3.connect(f'file:{self.dir / "base.db3"}?mode=ro', uri=True)
        # an earlier layer's view (class_imports) stays visible under this one
        db.execute("CREATE TEMP VIEW FeatureMatrix AS SELECT * FROM main.FeatureMatrix UNION ALL SELECT 'Delia','3.09.00','3.09.00',NULL")
        report = si.install_server(db, [self.path], SPEC)
        self.assertEqual(report['Sectors'], 1)
        features = dict(db.execute('SELECT Feature, [EN-EU-X-GM] FROM FeatureMatrix'))
        self.assertEqual((features['MaxLevel'], features['S3EP7'], features['Delia']), ('95', '3.09.00', '3.09.00'))
        self.assertEqual(db.execute('SELECT Level, Feature FROM LevelUpExpInfo').fetchall(),
                         [(89, 'S3EP1'), (90, 'S3EP1'), (91, 'S3EP1'), (95, 'Disable')])
        self.assertEqual([r[0] for r in db.execute('SELECT ID FROM QuestInfo')], ['quest_old', 'quest_s3_ep5_eochaid', 'quest_s3_ep7_dullahan'])
        self.assertEqual(db.execute('SELECT count(*) FROM Entity').fetchone()[0], 3)
        self.assertEqual(db.execute('SELECT count(*) FROM main.Entity').fetchone()[0], 1)  # the file is untouched

    def test_client_copy_is_idempotent(self):
        original = base_db()
        client = base_db()
        client.execute('DROP TABLE Sectors')
        first = si.apply_client(client, original, [self.path], SPEC)
        snapshot = client.execute('SELECT * FROM QuestInfo').fetchall() + client.execute('SELECT * FROM FeatureMatrix').fetchall()
        second = si.apply_client(client, original, [self.path], SPEC)
        # the added FeatureMatrix row is already there the second time (class_imports restores that table)
        # (and the items: class_imports restores the item tables in the laboratory; here they stay, once)
        kept = ('FeatureMatrix', 'ItemClassInfo', 'EquipItemInfo')
        self.assertEqual({k: v for k, v in first.items() if k not in kept}, {k: v for k, v in second.items() if k not in kept})
        self.assertEqual(second['ItemClassInfo'], 0)
        self.assertEqual(snapshot, client.execute('SELECT * FROM QuestInfo').fetchall() + client.execute('SELECT * FROM FeatureMatrix').fetchall())
        self.assertNotIn('Sectors', first)  # the client has no Sectors table
        self.assertEqual(client.execute("SELECT [EN-EU] FROM FeatureMatrix WHERE Feature='MaxLevel'").fetchone(), ('95',))



class ModeTest(unittest.TestCase):
    """A mode with a difficulty of its own over monsters the laboratory has (Ein Lacher, N95-12)."""
    CONTENT = {'slug': 'mode', 'quests': '^quest_s3_ep7_dullahan_equal$', 'feature': 'S3EP7', 'era': ['S4EP4'], 'monster_difficulty': 999,
               'raw_tables': {'EqualInfo': {'QuestID': 'quests'}, 'EqualGroup': {'GroupID': 'in EqualInfo.GroupID'},
                              'EqualWeapon': {'CharacterClass': 'classes'}, 'FeatureMatrix': {'Feature': '^Equal'}}}
    SPEC = {'contents': [CONTENT], 'feature_rows': [
        {'Feature': 'EqualQuest', 'template': 'S3EP5'}, {'Feature': 'PlayCountLimit', 'template': 'S3EP5', 'value': '10'}]}

    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        with closing(na_db(self.dir / 'na.db3')) as na:
            na.executescript("""
                INSERT INTO MonsterInfo VALUES (976, 'npc_dullahan', 'general', 999, 423000, 9000, 4000, 1, 2, 3, 4, 1, 'S4EP4'),
                    (976, 'npc_dullahan', 'general', 999, 1, 1, 1, 1, 2, 3, 4, 1, 'S9');
                CREATE TABLE EqualInfo (EqualQuestID INT, QuestID TEXT, GroupID INT);
                INSERT INTO EqualInfo VALUES (113, 'quest_s3_ep7_dullahan_equal', 2), (200, 'quest_s4_ep1_equal', 3);
                CREATE TABLE EqualGroup (GroupID INT); INSERT INTO EqualGroup VALUES (2), (3);
                CREATE TABLE EqualWeapon (CharacterClass TEXT, ATK INT); INSERT INTO EqualWeapon VALUES ('Fiona', 5), ('Nobody', 6);
                CREATE TABLE FeatureMatrix (Feature TEXT, [EN-US] TEXT); INSERT INTO FeatureMatrix VALUES ('EqualQuest', '1'), ('S3EP1', '1');
            """)
            na.commit()
        with closing(base_db(str(self.dir / 'base.db3'))) as base:
            # another content's Dullahan, in the ordinary difficulty; the 1.69's own row of the mode's
            base.execute("INSERT INTO MonsterInfo VALUES (976, 'npc_dullahan', 'general', -1, 8000, 200, 50, 7, 7, 7, 7)")
            base.execute("INSERT INTO MonsterInfo VALUES (976, 'npc_dullahan', 'general', 999, 1000, 200, 50, 7, 7, 7, 7)")
            base.commit()
        self.path = Path(self.build()['path'])

    def build(self, **changes):
        return si.build('mode', {**self.SPEC, 'contents': [{**self.CONTENT, **changes}]}, self.dir / 'na.db3', self.dir / 'base.db3', self.dir / 'out')

    def refused(self, spec):
        file = self.dir / 'spec.json'
        file.write_text(json.dumps(spec), encoding='utf-8')
        with self.assertRaises(si.StageImportError):
            si.load_spec(file)

    def test_only_the_rows_of_the_mode_come(self):
        with closing(sqlite3.connect(self.path)) as db:
            self.assertEqual(db.execute('SELECT ID FROM QuestInfo').fetchall(), [('quest_s3_ep7_dullahan_equal',)])
            self.assertEqual(db.execute('SELECT Difficulty, HP1 FROM MonsterInfo').fetchall(), [(999, 423000)])  # the era's row
            # the tables of the mode, as the NA has them: only the quest's, the group it names, the classes we have
            self.assertEqual(db.execute('SELECT * FROM EqualInfo').fetchall(), [(113, 'quest_s3_ep7_dullahan_equal', 2)])
            self.assertEqual(db.execute('SELECT * FROM EqualGroup').fetchall(), [(2,)])
            self.assertEqual(db.execute('SELECT * FROM EqualWeapon').fetchall(), [('Fiona', 5)])
            self.assertEqual(db.execute('SELECT Feature FROM FeatureMatrix').fetchall(), [('EqualQuest',)])

    def test_a_difficulty_or_a_table_that_is_not_there_is_an_error(self):
        for changes in ({'monster_difficulty': 77}, {'raw_tables': {'Nothing': {}}}, {'raw_tables': {'QuestInfo': {}}},
                        {'raw_tables': {'EqualInfo': {'QuestID': '^nothing$'}}}):
            with self.assertRaises(si.StageImportError):
                self.build(**changes)

    def test_the_mode_row_replaces_the_one_there_and_only_that_one(self):
        # never scaled; the 1.69's number of the monster
        wanted = [(976, 'npc_dullahan', 'general', -1, 8000), (976, 'npc_dullahan', 'general', 999, 423000)]
        query = "SELECT Identifier, Class, Variation, Difficulty, HP1 FROM MonsterInfo WHERE Class='npc_dullahan' ORDER BY Difficulty"
        db = sqlite3.connect(f'file:{self.dir / "base.db3"}?mode=ro', uri=True)
        self.assertEqual(si.install_server(db, [self.path], self.SPEC)['MonsterInfo'], 1)
        self.assertEqual(db.execute(query).fetchall(), wanted)
        with closing(sqlite3.connect(self.dir / 'base.db3')) as original:
            client = sqlite3.connect(':memory:')
            original.backup(client)
            for _ in range(2):  # and a second run leaves the same
                si.apply_client(client, original, [self.path], self.SPEC)
                self.assertEqual(client.execute(query).fetchall(), wanted)

    def test_a_feature_may_carry_a_number_where_its_template_is_on(self):
        rows = si.written_rows(base_db(), self.SPEC)['FeatureMatrix']
        self.assertEqual(rows, [('EqualQuest', '3.09.00', '3.09.00', None), ('PlayCountLimit', '10', '10', None)])
        self.refused({'feature_rows': [{'Feature': 'A', 'template': 'S3EP5', 'value': 10}]})

    def test_a_copy_of_a_sector_may_have_entities_of_its_own(self):
        start = [['classname', 'point_servercommand'], ['targetname', 'start']]
        copy = {'quest': 'q_equal', 'sequence': 1, 'sector': 95001, 'same_as': 17100, 'add_entities': [start]}
        first, second = si.shared_sectors([SPEC['sectors'][0], copy])
        old = {**copy, 'sector': 95002, 'bsp': '3_15', 'same_as': 14100}
        rows = si.written_rows(base_db(), {**SPEC, 'sectors': [first, second, old]})
        names = lambda s: [r[2] for r in rows['EntityAttribute'] if (r[0] - si.ENTITY_BASE) // 1000 == s and r[1] == 'classname']
        self.assertEqual(names(17100), ['trigger_once', 'npc_template_maker'])
        self.assertEqual(names(95001), ['trigger_once', 'npc_template_maker', 'point_servercommand'])
        self.assertEqual(names(95002), ['trigger_once', 'point_servercommand'])  # after a sector of the 1.69 too

    def test_boxes_of_one_item_and_the_settings_of_a_kind_of_battle(self):
        db = base_db()
        db.executescript("""
            CREATE TABLE RandomItemV2 (ItemClass TEXT, RandomItemID TEXT, Num INT); INSERT INTO RandomItemV2 VALUES ('box_old', 'box_old', 1);
            CREATE TABLE RandomItemV2Recipe (RandomItemID TEXT, ItemClass TEXT, Weight INT); INSERT INTO RandomItemV2Recipe VALUES ('box_old', 'emblem', 100);
            CREATE TABLE QuestSettingsConditionInfo (RowID INT, ConditionID INT, Condition TEXT, Value TEXT);
            INSERT INTO QuestSettingsConditionInfo VALUES (7, 1024, 'QuestID', 'x');
            CREATE TABLE QuestSettingsInfo (RowID INT, ConditionID INT, [Key] TEXT, Value TEXT); INSERT INTO QuestSettingsInfo VALUES (9, 1024, 'k', 'v');
        """)
        spec = {'boxes': [{'template': 'box_old', 'items': {'box_new': 'emblem_new'}}],
                'quest_settings': [{'when': {'Difficulty': '999'}, 'settings': {'SetSubWeaponLimit': 'spear;0'}}]}
        rows = si.written_rows(db, spec)
        self.assertEqual((rows['RandomItemV2'], rows['RandomItemV2Recipe']), ([('box_new', 'box_new', 1)], [('box_new', 'emblem_new', 100)]))
        self.assertEqual(rows['QuestSettingsConditionInfo'], [(8, 1025, 'Difficulty', '999')])
        self.assertEqual(rows['QuestSettingsInfo'], [(10, 1025, 'SetSubWeaponLimit', 'spear;0')])
        with self.assertRaises(si.StageImportError):
            si.written_rows(db, {'boxes': [{'template': 'box_unknown', 'items': {'box_new': 'emblem_new'}}]})
        for bad in ({'boxes': [{'template': 'box_old'}]}, {'quest_settings': [{'when': {}, 'settings': {'a': 'b'}}]}):
            self.refused(bad)


def craft_base():
    db = sqlite3.connect(':memory:')
    db.executescript("""
        CREATE TABLE FeatureMatrix (Feature TEXT, [EN-EU] TEXT, [EN-EU-X-GM] TEXT);
        INSERT INTO FeatureMatrix VALUES ('CurrentVer','3.09.00','3.09.00'), ('S3EP4_X1','3.04.01','3.04.01');
        CREATE TABLE ItemClassInfo (ItemClass TEXT, Category TEXT, TradeCategory TEXT, ClassRestriction INT, RequiredSkill TEXT,
                                    RequiredSkillRank INT, Feature TEXT);
        INSERT INTO ItemClassInfo VALUES ('gold', 'RAREITEM', 'GOODS', 4095, NULL, 0, NULL),
            ('combine_wpart2_lv90', 'COMBINE_PART', 'MATERIAL', 4095, NULL, 0, NULL),
            ('combine_wpart1_lv90_lughlamhfada_5_1', 'COMBINE_PART', 'MATERIAL', 4095, NULL, 0, NULL),
            ('greatsword_lughlamhfada', 'WEAPON', 'WEAPON', 64, 'skill_hurk_greatsword_mastery', 11, NULL),
            ('ring_old', 'RING', 'ACCESSORY', 4095, NULL, 0, NULL);
        CREATE TABLE EquipItemInfo (ItemClass TEXT, CostumeType INT, DEF INT, EnhanceType TEXT, Weight REAL);
        INSERT INTO EquipItemInfo VALUES ('greatsword_lughlamhfada', 10010, 0, NULL, 85.5);
        CREATE TABLE CombineCraftInfo (ItemClass TEXT, CombinationPrice INT, PartsGroup1 TEXT, PartsGroupIcon1 TEXT,
                                       PartsGroup2 TEXT, PartsGroupIcon2 TEXT, AppearQuestID TEXT, Feature TEXT);
        INSERT INTO CombineCraftInfo VALUES ('greatsword_lughlamhfada', 350000, 'wpart1_lv90_lughlamhfada', 'combine_wpart1_lv90_lughlamhfada',
                                             'wpart2_lv90', 'combine_wpart2_lv90', 'quest_s3_ep4_lughlamhfada', 'S3EP4_X1');
        CREATE TABLE CombineCraftPartsInfo (ID INT, PartsGroup TEXT, ItemClass TEXT, ATK INT, EnchantMaxLevel INT, ExtractPrice INT,
                                            Feature TEXT);
        INSERT INTO CombineCraftPartsInfo VALUES (205, 'wpart1_lv90_lughlamhfada', 'combine_wpart1_lv90_lughlamhfada_5_1', 6584, 9, 2000, NULL),
            (40, 'wpart2_lv90', 'combine_wpart2_lv90_5_1', 10, 3, 100, NULL);
        CREATE TABLE VariableStatInfo (ItemClass TEXT, VariableStat TEXT, Feature TEXT);
        INSERT INTO VariableStatInfo VALUES ('combine_wpart1_lv90_lughlamhfada_5_1', 'ATK(496):ATK_Speed(1)', NULL);
        CREATE TABLE RecipeInfo (RecipeID TEXT, AppearQuestID TEXT, DisappearQuestID TEXT);
        CREATE TABLE RecipeMaterialInfo (RecipeID TEXT, ItemClass TEXT, Num INT, Type INT, Feature TEXT);
        INSERT INTO RecipeMaterialInfo VALUES ('recipe_ring_old', 'ring_old', 1, 0, NULL), ('recipe_ring_old', 'gold', 10, 1, NULL),
            ('recipe_greatsword_lughlamhfada', 'greatsword_lughlamhfada', 1, 0, 'S3EP4_X1');
        CREATE TABLE ManufactureRecipeInfo (ManufactureID TEXT, RecipeID TEXT, ExperienceRequired INT, Feature TEXT);
        CREATE TABLE ManufactureMaterialInfo (RecipeID TEXT, ItemClass TEXT, Num INT, Type INT);
        CREATE TABLE CraftShopInfo (ShopID TEXT, [Order] INT, RecipeID TEXT, AppearQuestID TEXT, AppearQuestDifficulty INT, Feature TEXT);
        INSERT INTO CraftShopInfo VALUES ('BRYN_Craft', 84, 'recipe_ring_old', '', 0, NULL),
            ('_Craft', 166, 'recipe_greatsword_lughlamhfada', '', 0, 'S3EP4_X1');
        CREATE TABLE SetItemInfo (ItemClass TEXT, BaseItemClass TEXT, SetID TEXT);
        INSERT INTO SetItemInfo VALUES ('staff_dullahan', 'weapon_dullahan', 'dullahan_set');
        CREATE TABLE SetInfo (SetID TEXT);
        INSERT INTO SetInfo VALUES ('dullahan_set');
        CREATE TABLE SetEffectInfo (SetID TEXT, SetCount INT, EffectTarget TEXT, Amount INT);
        INSERT INTO SetEffectInfo VALUES ('dullahan_set', 2, 'STR', 60);
    """)
    return db


def craft_na(path):
    db = sqlite3.connect(path)
    db.executescript("""
        CREATE TABLE QuestInfo (ID TEXT, Feature TEXT);
        CREATE TABLE QuestDifficultyInfo (QuestID TEXT, Difficulty INT, Feature TEXT);
        CREATE TABLE QuestGoalInfo (ID INT, QuestID TEXT, Target TEXT);
        CREATE TABLE MonsterInfo (Identifier INT, Class TEXT, Variation TEXT, Difficulty INT, Feature TEXT);
        CREATE TABLE ItemClassInfo (ItemClass TEXT, Category TEXT, TradeCategory TEXT, ClassRestriction TEXT, RequiredSkill TEXT,
                                    RequiredSkillRank INT, Feature TEXT);
        INSERT INTO ItemClassInfo VALUES ('greatsword_dullahan', 'WEAPON', 'WEAPON', 'hurk', NULL, 0, 'S3EP7_X1'),
            ('combine_wpart1_lv95_dullahan_5_1', 'COMBINE_PART', 'MATERIAL', 'all', NULL, 0, NULL),
            ('s3ep7_ring_rare', 'RING', 'ACCESSORY', 'all', NULL, 0, NULL),
            ('etc_dullahan_ect_01', 'BURNITEM', 'ETC', 'all', NULL, 0, NULL),
            ('staff_dullahan', 'WEAPON', 'WEAPON', 'evy', NULL, 0, NULL);
        CREATE TABLE EquipItemInfo (ItemClass TEXT, CostumeType INT, DEF INT, EnhanceType TEXT, Weight REAL);
        INSERT INTO EquipItemInfo VALUES ('greatsword_dullahan', 10011, 5, 'WEAPON_LVL5_15', 0.0), ('staff_dullahan', 10012, 7, 'WEAPON_LVL5_15', 0.0);
        CREATE TABLE CombineCraftInfo (ItemClass TEXT, CombinationPrice INT, PartsGroup1 TEXT, PartsBaseItemClass1 TEXT,
                                       PartsGroup2 TEXT, PartsBaseItemClass2 TEXT, AppearQuestID TEXT, Feature TEXT);
        INSERT INTO CombineCraftInfo VALUES ('greatsword_dullahan', 350000, 'wpart1_lv95_dullahan', 'combine_wpart1_lv95_dullahan',
                                             'wpart2_lv90', 'combine_wpart2_lv90', 'quest_s3_ep7_dullahan', 'S3EP7_X1'),
            ('staff_dullahan', 350000, 'wpart1_lv95_dullahan', 'combine_wpart1_lv95_dullahan', 'wpart9_unknown', 'x', NULL, 'S3EP7_X1');
        CREATE TABLE CombineCraftPartsInfo (ID INT, PartsGroup TEXT, ItemClass TEXT, ATK INT, UseRestriction INT, Feature TEXT);
        INSERT INTO CombineCraftPartsInfo VALUES (40, 'wpart1_lv95_dullahan', 'combine_wpart1_lv95_dullahan_5_1', 7000, 0, NULL),
            (41, 'wpart2_lv90', 'combine_wpart2_lv90_5_1', 10, 0, NULL);
        CREATE TABLE RecipeInfo (RecipeID TEXT, AppearQuestID TEXT, DisappearQuestID TEXT);
        CREATE TABLE RecipeMaterialInfo (RecipeID TEXT, ItemClass TEXT, Num INT, Type INT, Feature TEXT, InheritMaterialBind TEXT);
        INSERT INTO RecipeMaterialInfo VALUES
            ('recipe_greatsword_dullahan', 'greatsword_dullahan', 1, 0, 'S3EP7_X1', 'False'),
            ('recipe_greatsword_dullahan', 'gold', 350000, 1, 'S3EP7_X1', 'False'),
            ('recipe_greatsword_dullahan', 'combine_wpart1_lv95_dullahan_5_1', 1, 1, 'S3EP7_X1', 'False'),
            ('recipe_s3ep7_ring_rare', 's3ep7_ring_rare', 1, 0, 'S3EP7_X1', 'False'),
            ('recipe_s3ep7_ring_rare', 'sealed_power_unknown', 1, 1, 'S3EP7_X1', 'False'),
            ('recipe_staff_dullahan_hurk', 'staff_dullahan', 1, 0, 'S3EP7_X1&&Hurk_Teide', 'False'),
            ('recipe_ring_old', 'ring_old', 1, 0, NULL, 'False');
        CREATE TABLE ManufactureRecipeInfo (ManufactureID TEXT, RecipeID TEXT, CraftingTime REAL, ExperienceRequired INT, Feature TEXT);
        INSERT INTO ManufactureRecipeInfo VALUES ('metal_weapon', 'greatsword_dullahan', 15, 390, 'S3EP7_X1'),
            ('workmanship', 's3ep7_ring_rare', 15, 390, 'S4EP2');
        CREATE TABLE ManufactureMaterialInfo (RecipeID TEXT, ItemClass TEXT, Num INT, Type INT);
        INSERT INTO ManufactureMaterialInfo VALUES ('greatsword_dullahan', 'greatsword_dullahan', 1, 0),
            ('greatsword_dullahan', 'combine_wpart1_lv95_dullahan_5_1', 1, 1), ('s3ep7_ring_rare', 'missing', 1, 1);
        CREATE TABLE CraftShopInfo (ShopID TEXT, [Order] INT, RecipeID TEXT, AppearQuestID TEXT, AppearQuestDifficulty INT,
                                    PublicState INT, Feature TEXT);
        INSERT INTO CraftShopInfo VALUES ('FERGHUS_Craft', 163, 'recipe_greatsword_dullahan', 'quest_s3_ep7_dullahan', 0, 1, 'S3EP7_X1'),
            ('FERGHUS_Craft', 10, 'recipe_greatsword_lughlamhfada', '', 0, 1, 'S3EP4_X1'),
            ('NOBODY_Craft', 1, 'recipe_greatsword_dullahan', '', 0, 1, NULL);
        CREATE TABLE SetItemInfo (ItemClass TEXT, BaseItemClass TEXT, SetID TEXT);
        INSERT INTO SetItemInfo VALUES ('greatsword_dullahan', 'weapon_dullahan', 'dullahan_set'),
            ('staff_dullahan', 'weapon_dullahan', 'dullahan_set'), ('other_item', 'x', 'other_set');
        CREATE TABLE SetInfo (SetID TEXT);
        INSERT INTO SetInfo VALUES ('dullahan_set'), ('other_set');
        CREATE TABLE SetEffectInfo (SetID TEXT, SetCount INT, EffectTarget TEXT, Amount INT);
        INSERT INTO SetEffectInfo VALUES ('dullahan_set', 2, 'STR', 50), ('other_set', 2, 'STR', 1);
    """)
    db.commit()
    return db


CRAFT_SPEC = {
    'era': ['S3EP7', 'S3EP7_X1'],
    'feature_rows': [{'Feature': 'S3EP7_X1', 'template': 'S3EP4_X1'}],
    'contents': [{'slug': 'craft-test', 'quests': '(?!)', 'feature': 'S3EP7_X1', 'crafts': True,
                  'items': '(_dullahan|_lv95|s3ep7_ring)', 'counterpart': [['_dullahan', '_lughlamhfada']],
                  'category_map': {'BURNITEM': {'Category': 'RAREITEM', 'TradeCategory': 'MATERIAL'}},
                  'row_counterpart': {'CombineCraftPartsInfo': [['_lv95_dullahan', '_lv90_lughlamhfada']]},
                  'part_mold': [['_lv95_dullahan', '_lv90_lughlamhfada']],
                  'column_values': {'CraftShopInfo': {'AppearQuestID': ''}}}],
}


class CraftTest(unittest.TestCase):
    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        craft_na(self.dir / 'na.db3').close()
        base = craft_base()
        base.execute(f"VACUUM INTO '{(self.dir / 'base.db3').as_posix()}'")
        self.result = si.build('craft-test', CRAFT_SPEC, self.dir / 'na.db3', self.dir / 'base.db3', self.dir / 'out')
        self.rows = si.imported_rows(craft_base(), [Path(self.result['path'])], CRAFT_SPEC)

    def test_only_crafts_of_imported_items_from_known_materials(self):
        rows = self.result['rows']
        # the staff's Combine Craft names a parts group nobody defines; the ring's recipe a material nobody has;
        # the Hurk_Teide recipe is of another era; the ring's manufacture recipe needs a missing material
        self.assertEqual((rows['CombineCraftInfo'], rows['RecipeMaterialInfo'], rows['ManufactureRecipeInfo'],
                          rows['ManufactureMaterialInfo'], rows['CraftShopInfo']), (1, 3, 1, 2, 1))

    def test_two_contents_that_bring_the_same_row_give_it_once(self):
        path = Path(self.result['path'])
        rows = si.imported_rows(craft_base(), [path, path], CRAFT_SPEC)
        self.assertEqual(rows['EquipItemInfo'], self.rows['EquipItemInfo'])
        self.assertEqual(rows['RecipeMaterialInfo'], self.rows['RecipeMaterialInfo'])

    def test_a_recipe_may_ask_for_an_item_another_content_brings(self):
        only = {**CRAFT_SPEC['contents'][0], 'items': '^greatsword_dullahan$'}
        for uses, rows in ((None, 0), ('^combine_wpart1_lv95_dullahan_5_1$', 3)):
            spec = {**CRAFT_SPEC, 'contents': [{**only, 'uses': uses} if uses else only]}
            result = si.build('craft-test', spec, self.dir / 'na.db3', self.dir / 'base.db3', self.dir / f'uses{rows}')
            self.assertEqual((result['rows']['RecipeMaterialInfo'], result['rows']['ItemClassInfo']), (rows, 1))

    def test_a_combine_craft_item_leaves_its_stats_to_the_parts_and_takes_the_counterpart_weight(self):
        rows = {r[0]: r for r in self.rows['EquipItemInfo']}
        # the greatsword has a Combine Craft row: no stats nor refining type of its own, the Lugh greatsword's weight
        self.assertEqual(rows['greatsword_dullahan'], ('greatsword_dullahan', 10011, 0, None, 85.5))
        # the staff's Combine Craft row was refused (a parts group nobody defines): it keeps the NA values
        self.assertEqual(rows['staff_dullahan'], ('staff_dullahan', 10012, 7, 'WEAPON_LVL5_15', 0.0))

    def test_an_imported_part_gets_the_bonus_of_its_mold_in_proportion(self):
        # the mold part has ATK 6584 and rolls up to +496; the imported one has ATK 7000; it has no ATK_Speed
        self.assertEqual(self.rows['VariableStatInfo'], [('combine_wpart1_lv95_dullahan_5_1', 'ATK(527)', None)])
        self.assertEqual(si.scaled_variable_stat('DEF(139):Res_Critical(1):STR(-5|10%)', {'DEF': 793, 'Res_Critical': 3, 'STR': 10},
                                                 {'DEF': 997, 'Res_Critical': 4, 'STR': 20}), 'DEF(175):Res_Critical(1):STR(-10|10%)')

    def test_a_169_part_without_a_bonus_takes_its_mold(self):
        base = craft_base()
        base.execute("DELETE FROM VariableStatInfo")
        base.execute("INSERT INTO VariableStatInfo VALUES ('combine_wpart2_lv90_5_1', 'ATK(2)', NULL)")
        spec = {'part_molds': [{'parts': '^combine_wpart1_lv90_lughlamhfada_', 'mold': [['wpart1_lv90_lughlamhfada', 'wpart2_lv90']]}]}
        # the Lugh part has ATK 6584, the mold ATK 10 and rolls up to +2
        self.assertEqual(si.written_rows(base, spec)['VariableStatInfo'],
                         [('combine_wpart1_lv90_lughlamhfada_5_1', 'ATK(1317)', None)])

    def test_na_trade_categories_take_the_169_form(self):
        known = {('PLATEARMOR', 'PLATEARMOR_TUNIC'), ('CLOTH', 'CLOTH_HELM'), ('AVATAR', 'AVATAR_HELM'), ('WEAPON', 'STAFF')}
        self.assertEqual(si.trade_pair('TUNIC', 'TUNIC', 'PLATEARMOR', known), ('PLATEARMOR', 'PLATEARMOR_TUNIC'))
        self.assertEqual(si.trade_pair('HELM', 'HELM', 'CLOTH', known), ('CLOTH', 'CLOTH_HELM'))
        self.assertEqual(si.trade_pair('AVATAR_HELM', 'DRESSUP', 'AVATAR_HELM', known), ('AVATAR', 'AVATAR_HELM'))
        self.assertEqual(si.trade_pair('WEAPON', 'WEAPON', 'STAFF', known), ('WEAPON', 'STAFF'))
        self.assertEqual(si.trade_pair('X', 'NEW', 'THING', known), ('NEW', 'THING'))  # unknown stays as the NA has it
        self.assertEqual(si.counterpart_name('upper_dullahan_male', [['_dullahan_male', '_regina_male']]), 'upper_regina_male')
        self.assertIsNone(si.counterpart_name('ring_x', [['_dullahan', '_lughlamhfada']]))

    def test_set_rows_come_with_the_items_and_the_target_keeps_its_own(self):
        rows = self.result['rows']
        self.assertEqual((rows['SetItemInfo'], rows['SetInfo'], rows['SetEffectInfo']), (2, 1, 1))
        # the staff is already in the set, and the set and its effect exist with the target's own amount
        self.assertEqual(self.rows['SetItemInfo'], [('greatsword_dullahan', 'weapon_dullahan', 'dullahan_set')])
        self.assertEqual((self.rows['SetInfo'], self.rows['SetEffectInfo']), ([], []))

    def test_converted_crafts_take_the_169_form(self):
        combine = self.rows['CombineCraftInfo']
        self.assertEqual(combine, [('greatsword_dullahan', 350000, 'wpart1_lv95_dullahan', 'combine_wpart1_lv95_dullahan',
                                    'wpart2_lv90', 'combine_wpart2_lv90', 'quest_s3_ep7_dullahan', 'S3EP7_X1')])
        # numbered after the 1.69's last part; the column the NA lacks from the Lugh part; the 1.69's own part stays
        self.assertEqual(self.rows['CombineCraftPartsInfo'],
                         [(206, 'wpart1_lv95_dullahan', 'combine_wpart1_lv95_dullahan_5_1', 7000, 9, 2000, None)])
        # FERGHUS_Craft is the 1.69 _Craft (they share a recipe); after its last order, the quest cleared by the content
        self.assertEqual(self.rows['CraftShopInfo'], [('_Craft', 167, 'recipe_greatsword_dullahan', '', 0, 'S3EP7_X1')])
        self.assertEqual(self.rows['RecipeMaterialInfo'][0], ('recipe_greatsword_dullahan', 'greatsword_dullahan', 1, 0, 'S3EP7_X1'))
        items = {r[0]: r for r in self.rows['ItemClassInfo']}
        self.assertEqual(items['etc_dullahan_ect_01'][1:3], ('RAREITEM', 'MATERIAL'))
        self.assertEqual(items['greatsword_dullahan'][3:6], (64, 'skill_hurk_greatsword_mastery', 11))

    def test_a_second_content_continues_the_numbers(self):
        other = self.dir / 'other.db3'
        shutil.copy(self.result['path'], other)
        with closing(sqlite3.connect(other)) as db, db:
            db.execute("UPDATE CombineCraftPartsInfo SET ItemClass=ItemClass || '_b'")
            db.execute("UPDATE CraftShopInfo SET RecipeID=RecipeID || '_b'")
        twice = si.imported_rows(craft_base(), [Path(self.result['path']), other], CRAFT_SPEC)
        self.assertEqual([r[0] for r in twice['CombineCraftPartsInfo']], [206, 207])
        self.assertEqual([r[1] for r in twice['CraftShopInfo']], [167, 168])


class ShopTest(unittest.TestCase):
    def test_shop_rows_follow_the_marker_and_are_checked(self):
        rows = [{'ShopID': 'FERGHUS_Shop', 'Order': 125, 'ItemClass': 'longsword_dullahan'}]
        self.assertEqual(si.shop_rows({'shops': rows}), rows)
        with self.assertRaises(si.StageImportError):
            si.shop_rows({'shops': [{'ShopID': 'FERGHUS_Shop', 'Order': '1', 'ItemClass': 'x'}]})
        marker = Path(tempfile.mkdtemp()) / 'enabled'
        self.assertFalse(si.active(marker))
        marker.write_text('')
        self.assertTrue(si.active(marker))

if __name__ == '__main__':
    unittest.main()
