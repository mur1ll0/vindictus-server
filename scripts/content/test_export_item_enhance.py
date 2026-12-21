import contextlib, pathlib, sqlite3, struct, tempfile, unittest

import content_overrides as overrides
from export_item_enhance import read_package, digest

SCHEMA = (
    'CREATE TABLE FeatureMatrix(Feature TEXT,"STUDY-A" TEXT);'
    'CREATE TABLE EquipItemInfo(ItemClass TEXT,Feature TEXT,EnhanceType TEXT,Enchantable tinyint,QualityType nvarchar);'
    'CREATE TABLE ItemClassInfo(ItemClass TEXT,Feature TEXT,MaxStack INTEGER,Storage INTEGER,Bind TEXT,TradeOnBind TEXT,MaxAntiBind INT,RequiredLevel INT,ExpireIn INT,Rarity INT,Category TEXT,ExtraData TEXT);'
    'CREATE TABLE EnhanceRuneInfo(ItemClass nvarchar,ReleationNum INT,MinEnhanceLevel INT,MaxEnhanceLevel INT,Feature nvarchar,ConfirmationDesc nvarchar);'
    'CREATE TABLE EnhanceRuneExtraInfo(ReleationNum INT,SuccessRatio float,IsUseItemSuccessRatio bit,IsDestoryOnSuccess bit,IsResetRankOnFail bit,ForceRankDownOnFail INT);'
    'CREATE TABLE RecipeMaterialInfo(RecipeID nvarchar,ItemClass nvarchar,Num INT,Type tinyint,Feature nvarchar);'
    'CREATE TABLE CraftShopInfo(ShopID varchar,[Order] INT,RecipeID varchar,AppearQuestID varchar,AppearQuestDifficulty INT,Feature varchar);'
    'CREATE TABLE AntiBindInfo(Target nvarchar,"From" nvarchar,"To" nvarchar,Count INT,AP INT,Feature nvarchar);'
    'CREATE TABLE EnchantInfo(ID INT,EnchantClass nvarchar,IsPrefix bit,EnchantType nvarchar,EnchantLevel INT,MinArgValue INT,MaxArgValue INT,ItemConstraint nvarchar,ItemConstraintDesc nvarchar,MinSuccessRatio INT,MaxSuccessRatio INT,DestructionRatio INT,MiniGameSize INT,Duration INT,IgnoreMaxArmor bit,Feature nvarchar);'
    'CREATE TABLE EnchantStatInfo(EnchantClass nvarchar,"Order" INT,Condition nvarchar,ConditionDesc nvarchar,Stat nvarchar,StatDesc nvarchar);'
    'CREATE TABLE EnchantDiceInfo(ItemClass nvarchar,MinValue INT,MaxValue INT,SkillRank INT,Feature nvarchar);'
    'CREATE TABLE ItemClassExtraInfo(ItemClass TEXT,Feature TEXT);'
    'CREATE TABLE EnhanceInfo(EnhanceType varchar,EnhanceLevel INT,MaterialClass1 varchar,MaterialNum1 INT,MaterialClass2 varchar,MaterialNum2 INT,Gold INT,SuccessRatio REAL,OnFail varchar,OnFailRecipeRatio REAL,OnFailMaterialNum1 INT,Effect INT,Feature varchar);'
    'CREATE TABLE EnhanceStatInfo(EnhanceType varchar,EnhanceLevel INT,Stat varchar,ValueType varchar,Value REAL,Base varchar);'
    'CREATE TABLE EnhanceServerInfo(EnhanceType nvarchar,EnhanceLevel INT,SuccessRatio REAL,Feature nvarchar);'
    'CREATE TABLE EnhanceBonusServerInfo(ItemClass varchar,Bonus float,EnhanceMin smallint,EnhanceMax smallint);'
    'CREATE TABLE ManufactureInfo(ManufactureID nvarchar,Grade INT,ExperienceMin INT,ExperienceMax INT);'
    'CREATE TABLE ManufactureRecipeInfo(ManufactureID nvarchar,RecipeID nvarchar,ExperienceRequired INT,GradeRequired INT,BaseRewardEXP INT,RecipeItemClass nvarchar,AutoGiveQuest nvarchar,AlwaysListed tinyint,Feature nvarchar);'
    'CREATE TABLE ManufactureMaterialInfo(RecipeID nvarchar,ItemClass nvarchar,Num INT,Type tinyint);'
    'CREATE TABLE ManufactureDependencyInfo(ManufactureID nvarchar,RequiredManufactureID nvarchar,RequiredExperience INT);'
    'CREATE TABLE QualityDiceInfo(ItemType nvarchar,Quality INT,Dice INT);'
    'CREATE TABLE SkillEnhanceInfo(SkillEnhanceGroup INT,SkillEnhanceKey INT,ItemClass nvarchar,MaxSuccessRatio INT,EffectType INT,EffectValue float,EffectValueFailFeature nvarchar,EffectValueFail float,MaxDurability INT,RepairValue INT,SubTitleDesc nvarchar,EffectDesc nvarchar,EffectDescFail nvarchar);'
    'CREATE TABLE SkillEnhanceMaterialInfo(MaterialItemClass nvarchar,Type tinyint,MinIncreaseRatio INT,MaxIncreaseRatio INT);'
    'CREATE TABLE SkillInfo(SkillID nvarchar,SkillEnhanceGroup nvarchar);'
    'CREATE TABLE QualityStatInfo(ItemType varchar,Quality int,Stat varchar,ValueType varchar,Value real,Base varchar);'
    'CREATE TABLE EnhanceInsteadMaterialInfo(ItemClass varchar,UseCount INT,Slot tinyint,EnhanceMin smallint,EnhanceMax smallint);'
    'CREATE TABLE CombineCraftInfo(ItemClass varchar,CombinationPrice INT,PartsGroup1 varchar,PartsGroupIcon1 varchar,'
    'PartsGroup2 varchar,PartsGroupIcon2 varchar,PartsGroup3 varchar,PartsGroupIcon3 varchar,PartsGroup4 varchar,'
    'PartsGroupIcon4 varchar,PartsGroup5 varchar,PartsGroupIcon5 varchar,AppearQuestID varchar,Feature varchar);'
    'CREATE TABLE CombineCraftPartsInfo(ID INT,PartsGroup varchar,ItemClass varchar,ChangingMaterialGroup INT,ATK INT,'
    'ATK_Speed INT,Critical INT,Balance INT,MATK INT,DEF INT,Res_Critical INT,PVP_ATK INT,PVP_MATK INT,PVP_DEF INT,STR INT,'
    'DEX INT,INT INT,WILL INT,LUCK INT,HP INT,STAMINA INT,TOWN_SPEED INT,EnhanceType varchar,QualityType varchar,'
    'EnchantMaxLevel INT,AbilityClassGroup varchar,ExtractPrice INT,ExtractResultItem varchar,Feature varchar);'
    'CREATE TABLE VariableStatInfo(ItemClass varchar,VariableStat varchar,Feature varchar);'
    'CREATE TABLE AbilityClassGroupInfo(ID INT,AbilityClass varchar,Probability decimal);'
    'CREATE TABLE AbilityClassInfo(ID INT,AbilityClass varchar,Event INT,Arg1 varchar,Arg2 varchar,Arg3 INT,'
    'TargetQuestGroupID varchar);'
    'CREATE TABLE ChangingMaterialGroupInfo(ID INT,Material varchar,Count INT);'
    'CREATE TABLE GemstoneInfo(ID INT,Type INT,ItemClass varchar,Grade INT,CombinationPrice INT,ChangingPrice INT,ATK INT,'
    'ATK_Speed INT,Critical INT,Balance INT,MATK INT,DEF INT,Res_Critical INT,PVP_ATK INT,PVP_MATK INT,PVP_DEF INT,STR INT,'
    'DEX INT,INT INT,WILL INT,LUCK INT,HP INT,STAMINA INT,TOWN_SPEED INT,Feature varchar);'
)


def fill(db, ratio):
    db.executescript(SCHEMA)
    db.execute('INSERT INTO EnchantInfo VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)', (6, 'hard', 'True', 'TEMP', 1, 0, 0, 'CLOTH,WEAPON', None, 100 if ratio == 1.0 else 50, 100 if ratio == 1.0 else 80, 0, 100, 0, 'False', None))
    db.execute('INSERT INTO EnchantStatInfo VALUES (?,?,?,?,?,?)', ('hard', 1, 'skillrank>=(skill_str_mastery,3)', None, 'DEF+2', None))
    db.execute('INSERT INTO EnchantDiceInfo VALUES (?,?,?,?,?)', ('enchant_elixir_lvl1', 1, 10, 0, 'enEU'))
    db.executemany('INSERT INTO FeatureMatrix VALUES (?,?)', [('GameCode', '42'), ('CurrentVer', '3.09.00'), ('OverrideSetting', ''), ('StoryTabInInventory', ''), ('enEU', '1'), ('zhCN', '')])
    db.executemany('INSERT INTO EquipItemInfo VALUES (?,?,?,?,?)', [('sword', None, 'SWORD', 1, 'WEAPON_LVL_1'), ('cloak', None, None, 0, None)])
    db.executemany('INSERT INTO ManufactureInfo VALUES (?,?,?,?)', [('metal_weapon', 0, 0, 99), ('metal_weapon', 1, 100, 199)])
    db.execute('INSERT INTO ManufactureRecipeInfo VALUES (?,?,?,?,?,?,?,?,?)', ('metal_weapon', 'recipe_sword', 0 if ratio == 1.0 else 150, 0 if ratio == 1.0 else 1, 3, 'recipe_book', 'quest_x', 0, 'Delia&&S3_CraftRenewal'))
    db.executemany('INSERT INTO ManufactureMaterialInfo VALUES (?,?,?,?)', [('recipe_sword', 'sword', 1, 0), ('recipe_sword', 'stone', 4, 1)])
    db.execute('INSERT INTO ManufactureDependencyInfo VALUES (?,?,?)', ('metal_weapon_dc', 'metal_weapon', 350))
    db.executemany('INSERT INTO QualityDiceInfo VALUES (?,?,?)', [('WEAPON_LVL_1', 1, 50), ('WEAPON_LVL_1', 2, 650)])
    db.execute('INSERT INTO SkillEnhanceInfo VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)', (0, 1, 'stone_lv1', 60, 0, 1.0, 'Disable', -1.0, 100, 30, None, None, None))
    db.execute('INSERT INTO SkillEnhanceMaterialInfo VALUES (?,?,?,?)', ('life_erg_crystal', 0, 1, 3))
    db.executemany('INSERT INTO SkillInfo VALUES (?,?)', [('skill_a', '0;2'), ('skill_b', None)])
    db.execute('INSERT INTO QualityStatInfo VALUES (?,?,?,?,?,?)', ('WEAPON_LVL_1', 1, 'ATK', 'Multiply', -0.01, 'ATK'))
    db.executemany('INSERT INTO EnhanceInfo VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?)', [
        ('SWORD', 1, 'stone', 2, None, 0, 500, ratio, 'NoPenalty', 0.0, 0, 1, 'enEU'),
        ('SWORD', 9, 'stone', 4, 'elixir', 1, 9000, ratio, 'Destroy', 0.5, 21, 3, 'enEU'),
    ])
    db.executemany('INSERT INTO EnhanceStatInfo VALUES (?,?,?,?,?,?)', [('SWORD', 1, 'ATK', 'Add', 50.0, 'ATK'), ('SWORD', 1, 'Weight', 'Multiply', -0.1, 'Weight')])
    db.executemany('INSERT INTO EnhanceServerInfo VALUES (?,?,?,?)', [('1', 1, ratio, '!zhCN'), ('9', 9, ratio, '!zhCN')])
    db.execute('INSERT INTO EnhanceBonusServerInfo VALUES (?,?,?,?)', ('gevne', 3.3, 1, 15))
    db.executemany('INSERT INTO ItemClassInfo VALUES (?,?,?,?,?,?,?,?,?,?,?,?)', [('sword', None, 1, 1, None, None, 3, 1, None, 3, 'WEAPON', None), ('stone', None, 99, 1, None, None, 0, 1, None, 1, 'MATERIAL', None), ('bracelet_gold', None, 1, 1, None, None, 0, 1, None, 1, 'BRACELET', 4), ('gemstone_ruby_rank5', 'enEU', 10, 1, None, None, 0, 1, None, 1, 'GEMSTONE', None)])
    db.execute('INSERT INTO GemstoneInfo VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)', (9, 2, 'gemstone_ruby_rank5', 5, 5000, 5001, 5, 0, 0, 0, 5, 6, 0, 0, 0, 0, 0, 0, 0, 0, 0, 75, 0, 0, None))
    db.executemany('INSERT INTO EnhanceRuneInfo VALUES (?,?,?,?,?,?)', [('rune', 0, 4, 15, 'enEU', None)])
    db.executemany('INSERT INTO EnhanceRuneExtraInfo VALUES (?,?,?,?,?,?)', [(0, '.4', 0, 1, 0, 0)])
    db.executemany('INSERT INTO RecipeMaterialInfo VALUES (?,?,?,?,?)', [('recipe_sword', 'sword', 1, 0, None), ('recipe_sword', 'stone', 4, 1, None)])
    db.execute('INSERT INTO CraftShopInfo VALUES (?,?,?,?,?,?)', ('FERGHUS_Craft', 15, 'recipe_sword', None, 0, None))
    db.executemany('INSERT INTO AntiBindInfo VALUES (?,?,?,?,?,?)', [('Base', None, None, 2, 0, None), ('Enhance', '9', '15', 0, 500, 'enEU')])
    db.execute('INSERT INTO EnhanceInsteadMaterialInfo VALUES (?,?,?,?,?)', ('gevne', 1, 1, 1, 15))
    db.execute('INSERT INTO CombineCraftInfo VALUES (?,?,?,?,?,?,?,?,?,?,?,?,?,?)',
               ('upper_x', 350000, 'apart1', 'icon1', 'apart2', 'icon2', 'apart3', None, None, None, None, None,
                None, 'Disable'))
    db.execute('INSERT INTO CombineCraftPartsInfo VALUES (' + ','.join('?' * 29) + ')',
               (11, 'apart1', 'part_5_1', 3, 0, 0, 0, 0, 0, 793, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
                'PLATE_ARMOR_LVL5_15', 'ARMOR_LVL_8_5', 9, '2', 2000, 'combine_material_sign_lv1', None))
    db.executemany('INSERT INTO ChangingMaterialGroupInfo VALUES (?,?,?)', [(3, 'gold', 320000), (3, 'cloth_lvl5', 15)])
    db.execute('INSERT INTO VariableStatInfo VALUES (?,?,?)', ('part_5_1', 'DEF(139):Res_Critical(1)', None))
    db.execute('INSERT INTO AbilityClassGroupInfo VALUES (?,?,?)', (2, 'ability_def_lv1', 25))
    db.execute('INSERT INTO AbilityClassInfo VALUES (?,?,?,?,?,?,?)',
               (2000101, 'ability_def_lv1', 0, None, None, 0, None))
    db.commit()


class ItemEnhanceExportTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        root = pathlib.Path(self.tmp.name)
        self.db = root / 'heroesContents.db3'
        self.original = root / 'original.db3'
        self.config = root / 'ServiceCore.dll.config'
        self.config.write_text('<configuration><setting name="GameCode"><value>42</value></setting><setting name="heroesContentsDB3"><value>heroesContents.db3</value></setting></configuration>', encoding='utf-8')
        with contextlib.closing(sqlite3.connect(self.db)) as db:
            fill(db, 1.0)
        # The original keeps text ratios ('.33') in its REAL column.
        with contextlib.closing(sqlite3.connect(self.original)) as db:
            fill(db, '.33')
        saved = (overrides.ORIGINAL_DATABASE, overrides.ORIGINAL_SHA256)
        overrides.ORIGINAL_DATABASE = self.original
        overrides.ORIGINAL_SHA256 = overrides._digest(self.original)
        overrides._cache.clear()

        def restore():
            overrides.ORIGINAL_DATABASE, overrides.ORIGINAL_SHA256 = saved
            overrides._cache.clear()
        self.addCleanup(restore)

    def test_original_ratios_become_the_single_the_server_reads(self):
        before = (digest(self.db), digest(self.config))
        p = read_package(self.db, self.config)
        single = lambda v: struct.pack('>f', v).hex()
        self.assertEqual([r['success_ratio'] for r in p['enhance']], [single(0.33)] * 2)
        self.assertEqual([r['success_ratio'] for r in p['server']], [single(0.33)] * 2)
        self.assertEqual(p['enhance'][1]['on_fail_recipe_ratio'], single(0.5))
        self.assertEqual(p['stats'][1]['value'], single(-0.1))
        self.assertEqual([e['enhance_type'] for e in p['equips']], ['SWORD'.encode('utf-16-le').hex(), None])
        self.assertEqual(p['bonus'][0]['bonus'], struct.pack('>d', 3.3).hex())
        self.assertEqual(sorted(f['key'] for f in p['features']), ['BraceletGemstoneTypeProbability', 'BraceletMaxSlotCount', 'BraceletSlotTypeDuplicationCount', 'BraceletSlotTypeDuplicationProbability', 'CombineCraft', 'CraftPriceRatio', 'Delia', 'Disable', 'EnchantSuccessBonus', 'Enchant_DestructibleItems', 'EnhanceSuccessBonus', 'EnhanceSuccessBonus_Limit', 'Enhance_Ferghus_v2', 'Event_enhance_a_shot', 'Event_enhance_change_ratio', 'RestoreItem', 'RestoreItemCount', 'S3_CraftRenewal', 'SkillEnhance', 'SpiritInjection', 'enEU', 'manufacture_event_exp', 'zhCN'])
        self.assertEqual([c['max_anti_bind'] for c in p['classes']], [3, 0, 0, 0])
        self.assertEqual((p['enchant'][0]['min_ratio'], p['enchant'][0]['max_ratio'], p['enchant'][0]['is_prefix']), (50, 80, True))
        self.assertEqual(p['enchant_stats'][0]['order'], 1)
        self.assertEqual(p['enchant_dice'][0]['max'], 10)
        recipe = p['manufacture_recipes'][0]
        self.assertEqual((recipe['experience_required'], recipe['grade_required'], recipe['base_reward_exp']), (150, 1, 3))
        self.assertEqual([m['max'] for m in p['manufacture']], [99, 199])
        self.assertEqual([m['type'] for m in p['manufacture_materials']], [0, 1])
        self.assertEqual(p['manufacture_dependencies'][0]['required_experience'], 350)
        self.assertEqual([d['dice'] for d in p['quality_dice']], [50, 650])
        self.assertEqual(p['quality_stats'][0]['value'], single(-0.01))
        self.assertEqual((p['skill_enhance'][0]['max_success_ratio'], p['skill_enhance'][0]['max_durability']), (60, 100))
        self.assertEqual(p['skill_enhance_materials'][0]['max'], 3)
        self.assertEqual([g['groups'] for g in p['skill_enhance_groups']], ['0;2'.encode('utf-16-le').hex()])
        self.assertEqual(p['equips'][0]['quality_type'], 'WEAPON_LVL_1'.encode('utf-16-le').hex())
        self.assertEqual(p['rune_extra'][0]['success_ratio'], struct.pack('>d', 0.4).hex())
        self.assertEqual((p['rune_extra'][0]['destroy_on_success'], p['rune_extra'][0]['reset_rank_on_fail']), (True, False))
        self.assertEqual([r['type'] for r in p['recipes']], [0, 1])
        self.assertEqual((p['craft_shops'][0]['order'], p['craft_shops'][0]['recipe_utf16']), (15, 'recipe_sword'.encode('utf-16-le').hex()))
        self.assertEqual(p['anti_bind'][1]['from_value'], '9'.encode('utf-16-le').hex())
        self.assertEqual(before, (digest(self.db), digest(self.config)))

    def test_combine_craft_rows_keep_their_features_and_groups(self):
        p = read_package(self.db, self.config)
        self.assertEqual(p['format_version'], 10)
        craft = p['combine_crafts'][0]
        self.assertEqual(craft['feature'], 'Disable')
        self.assertEqual(craft['groups'][2], ['apart3'.encode('utf-16-le').hex(), None])
        part = p['combine_parts'][0]
        self.assertEqual((part['id'], part['enchant_max_level'], part['stats'][8]), (11, 9, 793))
        self.assertEqual(part['ability_group'], '2'.encode('utf-16-le').hex())
        self.assertEqual(p['ability_groups'][0]['id'], '2'.encode('utf-16-le').hex())
        self.assertEqual(p['abilities'][0]['id'], 2000101)
        self.assertEqual(part['rarity'], None)
        self.assertEqual((part['extract_price'], part['extract_result_utf16']),
                         (2000, 'combine_material_sign_lv1'.encode('utf-16-le').hex()))
        self.assertEqual([(g['id'], g['count']) for g in p['changing_material_groups']], [(3, 320000), (3, 15)])
        self.assertIn('Disable', [f['key'] for f in p['features']])

    def test_bracelet_and_gemstone_rows(self):
        p = read_package(self.db, self.config)
        rows = [(bytes.fromhex(r['item_utf16']).decode('utf-16-le'), bytes.fromhex(r['category_utf16']).decode('utf-16-le'),
                 r['extra_data'] and bytes.fromhex(r['extra_data']).decode('utf-16-le'), r['feature']) for r in p['bracelet_classes']]
        self.assertEqual(rows, [('bracelet_gold', 'BRACELET', '4', None), ('gemstone_ruby_rank5', 'GEMSTONE', None, 'enEU')])
        gem = p['gemstones'][0]
        self.assertEqual((gem['id'], gem['type'], gem['grade'], gem['combination_price'], gem['changing_price']), (9, 2, 5, 5000, 5001))
        # PART_STATS order: STR, DEX, INT, LUCK, WILL, HP, STAMINA, ATK, DEF, MATK, ...
        self.assertEqual(gem['stats'][5:10], [75, 0, 5, 6, 5])
        self.assertIn('BraceletGemstoneTypeProbability', [f['key'] for f in p['features']])
        rules = {f['key']: f['value'] for f in p['features'] if f['key'].startswith('BraceletSlotType')}
        self.assertEqual(rules, {'BraceletSlotTypeDuplicationCount': '4', 'BraceletSlotTypeDuplicationProbability': '100'})

    def test_a_null_single_is_refused(self):
        with contextlib.closing(sqlite3.connect(self.db)) as db:
            db.execute('UPDATE EnhanceStatInfo SET Value=NULL')
            db.commit()
        with self.assertRaises(ValueError):
            read_package(self.db, self.config)


if __name__ == '__main__':
    unittest.main()
