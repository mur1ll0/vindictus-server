import contextlib, pathlib, sqlite3, unittest
import test_export_fiona_inventory as inventory_tests
from export_npc_scripts import read_package, digest, lab_additions

COLUMNS = 'StoryLineID TEXT,StoryLineName TEXT,XmlPath TEXT,Npc TEXT,Category TEXT,Stage TEXT,RewardGold INT,RewardExp INT,RewardAp INT,RewardTitle INT,RewardItem TEXT,RewardItemCount INT,RewardSkill TEXT,RewardSkillRank INT,AutoGiveLevel INT,ClassRestriction INT,AutoProcess bit,AutoReveal bit,Season INT,Episode TEXT,Feature TEXT'

class NpcScriptExportTests(unittest.TestCase):
    def setUp(self):
        self.helper = inventory_tests.FionaInventoryExportTests(); self.helper.setUp(); self.addCleanup(self.helper.doCleanups)
        self.db = self.helper.db; self.config = self.helper.config
        self.xml = pathlib.Path(self.helper.tmp.name) / 'XML'; (self.xml / 'Default').mkdir(parents=True); (self.xml / 'QuestSet01').mkdir()
        (self.xml / 'NpcTalkInfo.xml').write_text('<?xml version="1.0"?>\n<FileList>\n  <Default>Default\\Default_A</Default>\n  <Default Feature="flag">Default\\Default_B</Default>\n</FileList>', encoding='utf-8-sig')
        (self.xml / 'Default' / 'Default_A.xml').write_text('<DefaultPhase>\n  <ButtonSet id="base_buttonset"><Button caption="bye" command="endtalk"/></ButtonSet>\n  <Talk id="FERGHUS" location="t01_bs" command="greeting">\n    <Do>\n      <talk>HELLO\\nTHERE</talk>\n      <change_npc>FERGHUS, gerens</change_npc>\n    </Do>\n  </Talk>\n</DefaultPhase>', encoding='utf-8')
        (self.xml / 'Default' / 'Default_B.xml').write_text('<DefaultPhase><Talk id="ARIEL" command="greeting"><Condition><a/>text</Condition></Talk></DefaultPhase>', encoding='utf-8')
        (self.xml / 'QuestSet01' / 'GuidePlay.xml').write_text('<StoryLine><Phase id="p0"><Goal>  </Goal></Phase></StoryLine>', encoding='utf-8')
        with contextlib.closing(sqlite3.connect(self.db)) as db:
            db.execute(f'CREATE TABLE StoryLineInfo({COLUMNS})')
            db.execute('CREATE TABLE ShopInfo(ShopID TEXT,"Order" INT,ItemClass TEXT,Count INT,PriceItemClass TEXT,PriceCount INT,AppearQuestID TEXT,CharacterBind bit,ID INT,RestrictionResetTime TEXT,RestrictionPeriodDay INT,RestrictionCount INT,Feature TEXT)')
            db.execute('INSERT INTO ShopInfo VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?)', ('A_Shop', 1, 'potion', 2, 'gold', 95, None, 'False', None, None, 0, 0, 'shop_flag'))
            db.executescript('CREATE TABLE RepairEnhanceInfo(EnhanceLevel INT,Point INT,MaxDurabilityRecoveryPoint INT);CREATE TABLE RepairQualityInfo(Quality INT,Point INT,MaxDurabilityRecoveryPoint INT);CREATE TABLE RepairEnchantInfo(EnchantLevel INT,PrefixPoint INT,SuffixPoint INT,PrefixMaxDurabilityRecoveryPoint INT,SuffixMaxDurabilityRecoveryPoint INT);CREATE TABLE RepairEquipClassInfo(EquipClass TEXT,Point INT,MaxDurabilityRecoveryPoint INT);')
            db.execute('INSERT INTO RepairQualityInfo VALUES(2,5,0)')
            db.execute('ALTER TABLE EquipItemInfo ADD COLUMN EquipClass TEXT')
            db.executescript("CREATE TABLE QuestInfo(ID TEXT,AutoGiveLevel INT,QuestSet INT,ServiceCoin INT,MaxMemberCount INT,MaxPlayCount INT,EnableTodayQuest TEXT,Season3TodayGroup TEXT,AutoReveal bit,Feature TEXT,IsSeason2 bit,Level INT,TimeLimit INT,DropItemCountMin INT,DropItemCountMax INT,HuntingQuest bit,InitGameTime INT,SectorMoveGameTime INT,GatheringRockMax INT,RequiredStoryLineID TEXT,RequiredPhase TEXT,DisableUserShip bit,RequiredItem TEXT,MinClearTime INT,FreeQuest bit);"
                             "INSERT INTO QuestInfo VALUES('quest_a',1,1,0,4,NULL,'Enable',NULL,'False','EP3','False',2,30,3,6,'False',NULL,5,1,NULL,NULL,'False',NULL,3,'True');"
                             "CREATE TABLE QuestGoalInfo(ID INT,QuestID TEXT,Relation INT,Weight INT,Target TEXT,GameSetting TEXT,GameSettingArg INT,TargetCount INT,IsPositive INT,IsParty INT,Gold INT,XP INT,MaxAP INT,MinAP INT,StepAP INT,APRegenTime INT,APRegenMax INT,Item TEXT,ItemNum INT,ItemMultiplierFeature TEXT,ItemMultiplier INT);INSERT INTO QuestGoalInfo VALUES(10,'quest_a',0,100,'kill npc_gnoll boss',NULL,NULL,1,1,1,100,0,3,1,1,60,8,'',0,'goal_flag',1);"
                             "CREATE TABLE Sectors(QuestID TEXT,Sequence INT,SectorID INT,BSPName TEXT,SubSector TEXT,Weight INT,GoldDropTotal INT,GoldDropPerProp INT);INSERT INTO Sectors VALUES('quest_a',1,7,'01h',NULL,100,400,10);"
                             "CREATE TABLE SectorGroupInfo(QuestID TEXT,FromGroup INT,FromSector INT,FromTrigger TEXT,ToGroup INT,ToSpawnPoint TEXT,Feature TEXT);INSERT INTO SectorGroupInfo VALUES('quest_a',1,NULL,'exit',2,NULL,'group_flag');"
                             "CREATE TABLE TowerModuleSectorInfo(QuestID TEXT,SectorID INT);"
                             "CREATE TABLE Entity(ID INT,SectorID INT);INSERT INTO Entity VALUES(300,7),(301,8),(302,7);"
                             "CREATE TABLE EntityAttribute(EntityID INT,Name TEXT,Value TEXT);INSERT INTO EntityAttribute VALUES(302,'classname','npc_template_maker'),(300,'classname','trigger_once'),(302,'Feature','entity_flag'),(301,'classname','x');"
                             "CREATE TABLE NamedPropItemInfo(EntityName TEXT,Difficulty INTEGER,Class TEXT,Type TEXT,Probability INTEGER,Feature TEXT);INSERT INTO NamedPropItemInfo VALUES('barrel',1,'server','erg',300,NULL),('barrel',1,'instant','hp 50',100,'np_feature');"
                             "CREATE TABLE NamedPropDropAmountInfo(EntityName TEXT,minDrop INTEGER,maxDrop INTEGER);INSERT INTO NamedPropDropAmountInfo VALUES('barrel',2,3);"
                             "CREATE TABLE AbilityClassInfo(ID INT,AbilityClass TEXT,Event INT,Arg1 TEXT,Arg2 TEXT,Arg3 INT,TargetQuestGroupID TEXT);INSERT INTO AbilityClassInfo VALUES(1,'ability_atk',0,NULL,NULL,0,'S3CH1'),(2,'ability_none',NULL,NULL,NULL,0,NULL),(3000501,'ability_etc_bonus',2,'iron_ore',' 15',420403,'S3CH1');ALTER TABLE QuestInfo ADD COLUMN QuestGroupID TEXT;UPDATE QuestInfo SET QuestGroupID='S3CH1';"
                             "CREATE TABLE QuestSettingsInfo(RowID INT,ConditionID INT,Key TEXT,Value TEXT);INSERT INTO QuestSettingsInfo VALUES(1,NULL,'TutorStamp','Basic');"
                             "CREATE TABLE QuestSettingsConditionInfo(RowID INT,ConditionID INT,Condition TEXT,Value TEXT);"
                             "CREATE TABLE MonsterInfo(Identifier INT,Class TEXT,Variation TEXT,Difficulty INT,Exp INT,HP1 INT,HP_Normal_Percent INT);INSERT INTO MonsterInfo VALUES(7,'npc_gnoll','normal',-1,30,500,100);"
                             "CREATE TABLE MonsterDropItemInfo(MonsterID INT,QuestID TEXT,Difficulty INT,ItemClassEX TEXT,Weight INT,IsAbsolute bit,IsRequiredClass bit,IsUniqueDrop bit,Feature TEXT);INSERT INTO MonsterDropItemInfo VALUES(7,NULL,1,'synthetic[PREFIX:x]',5000,'False','True','False','drop_flag');CREATE TABLE StoryLineDropItemInfo(ID INT,StoryLineID TEXT,Phase TEXT,QuestID TEXT,ObjectType TEXT,ObjectRegex TEXT,ItemClass TEXT,Amount INT,Probability INT,MaxTry INT,Feature TEXT);INSERT INTO StoryLineDropItemInfo VALUES(350,'S1NB_promise_sword','H',NULL,'evilcore','^npc_gnoll veteran100$','broken_promise_sword',1,100,1,'story_flag');"
                             "ALTER TABLE ItemClassInfo ADD COLUMN Rarity INTEGER DEFAULT 3;ALTER TABLE ItemClassInfo ADD COLUMN ClassRestriction INTEGER DEFAULT 2047;ALTER TABLE QuestInfo ADD COLUMN PropDropTableName TEXT;CREATE TABLE PropItemWeightInfo(ID INT,DropTableName TEXT,MaterialGroup TEXT,Type TEXT,Item TEXT,Weight INT,Feature TEXT);INSERT INTO PropItemWeightInfo VALUES(1,'ruin','WOOD','INSTANT','hp 65',700,NULL);CREATE TABLE PropItemExpectationInfo(ID INT,DropTableName TEXT,MaterialGroup TEXT,DropExpectationPerSector REAL);INSERT INTO PropItemExpectationInfo VALUES(1,'ruin','WOOD',9.7);CREATE TABLE MaterialGroupInfo(ID INT,MaterialGroup TEXT,Material TEXT);INSERT INTO MaterialGroupInfo VALUES(1,'WOOD','wood');CREATE TABLE MicroPlayEffectInfo(EffectSource TEXT,EffectOperation TEXT,Condition TEXT,EffectTarget TEXT,EffectTargetAmount INT,Effect1 TEXT,Effect2 TEXT,Effect3 TEXT,Effect4 TEXT,Effect5 TEXT,Feature TEXT);INSERT INTO MicroPlayEffectInfo VALUES('phoenix_feather','PlayerRevived',NULL,'TargetDead',1,'ReviveByClient 50',NULL,NULL,'GetStatusByClient 1 x',NULL,NULL);"
                             "CREATE TABLE QuestConstraintInfo(RowID INT,QuestID TEXT,RequiredQuestID TEXT,RequiredStatus INT);"
                             "CREATE TABLE EventDropItemInfo(Identifier INT,Feature TEXT,Condition TEXT,IsGarbage INT,ItemClass TEXT,MonsterID INT,Probability INT,StartTime datetime2,Period INT);"
                             "INSERT INTO EventDropItemInfo VALUES(1,'event_drop_flag',NULL,0,'event_gem',NULL,100,'2014-03-06 15:00:00.000',1440);"
                             "CREATE TABLE PeriodicEventInfo(Identifier INT,RewardType TEXT,RewardArg TEXT,Amount INT,Possibility INT,AnnounceLocalizedKey TEXT,Feature TEXT);"
                             "INSERT INTO PeriodicEventInfo VALUES(1,'ITEM','event_gem',2,100,'GameUI_Heroes_GetitemEvent_Telepathy','boost_flag');"
                             "CREATE TABLE StoryLinePeriodInfo(ID INT,StoryLineID TEXT,DateFrom datetime2,Period INT,TargetPhaseID TEXT,Feature TEXT);"
                             "INSERT INTO StoryLinePeriodInfo VALUES(3,'Arbeit_get_fish','2010-01-19 00:00:00.000',24,'A','period_flag');"
                             "CREATE TABLE CouponShopVersionInfo(ShopVersion smallint,ShopPeriodText varchar,PriceItemClass varchar,Feature nvarchar);"
                             "INSERT INTO CouponShopVersionInfo VALUES(40,'2015.07.15 ~ 2015.09.09','ticket_allusergoal_2015','coupon_flag');"
                             "CREATE TABLE CouponShopItemInfo(ShopVersion smallint,[Order] smallint,RewardItemClass varchar,Color1 INT,Color2 INT,Color3 INT,RewardItemCount INT,PriceItemCount INT,IsRare bit,IsCharacterBind bit,ResetTime datetime,PeriodDay INT,RestrictCount INT,RestrictType tinyint,Feature nvarchar);"
                             "INSERT INTO CouponShopItemInfo VALUES(40,1,'pattern_regina_platinum',-1,-1,-1,1,40,1,0,'2014-01-01 00:00:00.000',7,1,1,NULL);"
                             "CREATE TABLE AllUserGoalInfo(ID INT,SlotID INT,Feature TEXT,ServerCode TEXT,GoalType INT,Goal TEXT,GoalCount INT,RewardItemClass TEXT,RewardNum INT,StartTime datetime,EndTime datetime,GoalName TEXT,GoalDesc TEXT,GoalInfo TEXT);"
                             "INSERT INTO AllUserGoalInfo VALUES(589,1,'goal_flag',NULL,1,'kill npc_gremlin2 rant',150,'event_box',1,'2014-01-15 07:00:00','2014-01-16 07:00:00','GOAL_571',NULL,NULL),(590,1,'goal_flag','3',1,'kill x',1,'x',1,'2014-01-15 07:00:00','2014-01-16 07:00:00','GOAL_572',NULL,NULL);"
                             "CREATE TABLE QuestDifficultyInfo(QuestID TEXT,Difficulty INT,MinLevel INT,Feature TEXT,GameMode INT,EvilCoreCount INT,GoalExpRatio INT,GoalGoldRatio INT,MaxLevel INT);INSERT INTO QuestDifficultyInfo VALUES('quest_a',1,1,NULL,1,2,100,50,9);"
                             "CREATE TABLE CharacterClassInfo(Identifier INT,Level INT,BaseSTR INT,BaseDEX INT,BaseINT INT,BaseWILL INT,BaseHP INT,BaseSTAMINA INT,Feature TEXT);INSERT INTO CharacterClassInfo VALUES(1,1,27,44,14,23,1020,130,NULL),(0,1,1,1,1,1,1,1,NULL);"
                             "CREATE TABLE CharacterBaseLoadInfo(Character INT,Level INT,BaseCharacterLoadWeight REAL);INSERT INTO CharacterBaseLoadInfo VALUES(1,1,297.81),(11,90,600.53);"
                             "CREATE TABLE TitleInfo(ID INT,AutoGiveLevel INT,ClassRestriction INT,HideUntil INT,Feature TEXT,RequiredLevel INT,AllowShare bit);INSERT INTO TitleInfo VALUES(410017,1,2047,0,NULL,3,'False');"
                             "CREATE TABLE TitleStatInfo(ID INT,TitleID INT,Stat TEXT,Amount INT);INSERT INTO TitleStatInfo VALUES(1,410017,'STR',2),(2,410017,'HP',15);"
                             "CREATE TABLE TitleGoalInfo(ID INT,TitleID INT,Target TEXT,TargetCount INT,IsParty TEXT);INSERT INTO TitleGoalInfo VALUES(1,410017,'kill.+kick',3,'False');"
                             "CREATE TABLE LevelUpExpInfo(Level INT,RequiredExp INT,Feature TEXT);INSERT INTO LevelUpExpInfo VALUES(1,350,NULL),(2,1148,'EP3');"
                             "CREATE TABLE QuestPeriodInfo(RowID INT,QuestID TEXT,DateFrom TEXT,Period INT,MaxPlayCount INT,Feature TEXT);INSERT INTO QuestPeriodInfo VALUES(1,'quest_a','2010-07-21 00:00:00.000',24,5,'enEU');")
            db.execute('INSERT INTO StoryLineInfo VALUES(' + ','.join('?' * 21) + ')', ('GuidePlay', 'n', 'QuestSet01', None, 'MainStream', None, 0, 0, 0, 0, None, '', None, 0, 1, 1023, 'False', 'True', 1, None, None))
            db.commit()
    def test_trees_keep_order_tails_and_source_integer_reads(self):
        before = [digest(p) for p in (self.db, self.config)]
        p = read_package(self.xml, self.db, self.config)
        self.assertEqual([(d['feature'], d['path']) for d in p['defaults']], [('', 'Default\\Default_A'), ('flag', 'Default\\Default_B')])
        talk = p['defaults'][0]['tree'][3][1]
        self.assertEqual((talk[0], talk[1]), ('Talk', [['id', 'FERGHUS'], ['location', 't01_bs'], ['command', 'greeting']]))
        self.assertEqual(talk[3][0][3][0][2], 'HELLO\\nTHERE')
        condition = p['defaults'][1]['tree'][3][0][3][0]
        self.assertEqual((condition[3][0][4], p['storylines'][0]['tree'][3][0][3][0][2]), ('text', ''))
        info = p['storylines'][0]['info']
        self.assertEqual((info['RewardItemCount'], info['AutoReveal'], info['AutoProcess'], p['manifest']['coerced_integers']), (0, True, False, 1))
        shop = p['shops'][0]
        lab_rows = len(lab_additions().get('ShopInfo', []))
        self.assertEqual((shop['ShopID'], shop['Order'], shop['PriceCount'], shop['CharacterBind'], p['manifest']['shops']), ('A_Shop', 1, 95, False, 1 + lab_rows))
        # lab_content_additions.json follows the original rows (Ferghus's elixir first).
        added = p['shops'][-lab_rows]
        self.assertEqual((added['ShopID'], added['Order'], added['ItemClass'], added['PriceItemClass'], added['PriceCount']),
                         ('FERGHUS_Shop', 124, 'enhance_elixir', 'gold', 4000))
        self.assertIn('shop_flag', [f['key'] for f in p['features']])
        self.assertEqual((p['repair']['quality'], len(p['repair']['equip_item_class'])), ([[2, 5]], 0))
        m = p['mission']
        self.assertEqual(m['quests'], [['quest_a', 2, 30, 3, 6, False, None, 5, 1, None, None, 4, False, False, None]])
        self.assertEqual(m['goals'], [['quest_a', 10, 0, 'kill npc_gnoll boss', None, None]])
        self.assertEqual(m['goal_infos'], [[10, 1, 1, 1, 100, 0, 3, 1, 1, 60, 8, '', 0, 'goal_flag', 1, 100]])
        self.assertEqual((m['difficulty_rewards'], m['quest_rewards']), ([['quest_a', 1, 100, 50, 9, None]], [['quest_a', 3, True]]))
        self.assertTrue({'goal_flag', 'ExpRate_Combat', 'MicroPlayFinishTime'} <= {f['key'] for f in p['features']})
        # Only entities of the quest sectors, in Entity order with attribute order.
        self.assertEqual(m['entities'], [[7, [['classname', 'trigger_once']]], [7, [['classname', 'npc_template_maker'], ['Feature', 'entity_flag']]]])
        self.assertEqual((m['named_props'], m['tower_quests'], m['settings']), (['barrel'], [], [[1, None, 'TutorStamp', 'Basic']]))
        # NamedPropDropTable rows in provider order; candidate features join the subset.
        self.assertEqual(m['named_prop_items'], [['barrel', 1, 'server', 'erg', 300, None], ['barrel', 1, 'instant', 'hp 50', 100, 'np_feature']])
        self.assertEqual(m['named_prop_amounts'], [['barrel', 2, 3]])
        # AbilityClassInfo rows with an Event (Arg2 kept as text) and QuestInfo.QuestGroupID.
        self.assertEqual(m['abilities'], [[1, 'ability_atk', 0, None, None, 0, 'S3CH1'], [3000501, 'ability_etc_bonus', 2, 'iron_ore', ' 15', 420403, 'S3CH1']])
        self.assertEqual(m['quest_groups'], [['quest_a', 'S3CH1']])
        self.assertIn('FatigueSystem', {f['key'] for f in p['features']})
        self.assertIn('np_feature', {f['key'] for f in p['features']})
        self.assertEqual(m['monsters'], [[7, 'npc_gnoll', 'normal', -1, 30, 500, 100]])
        self.assertEqual(m['monster_drops'], [[7, None, 1, 'synthetic[PREFIX:x]', 5000, False, True, False, 'drop_flag']])
        # EventDropTable rows with the UTC start as Unix seconds; the event item is a drop class.
        self.assertEqual(m['event_drops'], [['event_drop_flag', None, 'event_gem', None, 100, 1394118000, 1440]])
        self.assertIn('event_drop_flag', {f['key'] for f in p['features']})
        # PeriodicEventInfo and StoryLinePeriodInfo (DateFrom as Unix seconds); BoostEvent joins the subset.
        self.assertEqual({k: v for k, v in p['events'].items() if k != 'goals'}, {'periodic': [['ITEM', 'event_gem', 2, 100, 'GameUI_Heroes_GetitemEvent_Telepathy', 'boost_flag']],
                                       'story_periods': [['Arbeit_get_fish', 1263859200, 24, 'A', 'period_flag']]})
        self.assertTrue({'boost_flag', 'period_flag', 'BoostEvent', 'BoostEventPeriod'} <= {f['key'] for f in p['features']})
        # Coupon shops in provider order; ResetTime as .NET ticks.
        self.assertEqual(p['coupons'], {'versions': [[40, '2015.07.15 ~ 2015.09.09', 'ticket_allusergoal_2015', 'coupon_flag']],
                                        'items': [[40, 1, 'pattern_regina_platinum', 1, 40, True, False, 635241312000000000, 7, 1, None]]})
        self.assertIn('coupon_flag', {f['key'] for f in p['features']})
        # AllUserGoalInfo of this server code only, times as Unix seconds.
        self.assertEqual(p['events']['goals'], [[589, 1, 'goal_flag', 1, 'kill npc_gremlin2 rant', 150, 'event_box', 1, 1389769200, 1389855600, 'GOAL_571']])
        self.assertIn('goal_flag', {f['key'] for f in p['features']})
        self.assertEqual(m['story_drops'], [[350, 'S1NB_promise_sword', 'H', None, 'evilcore', '^npc_gnoll veteran100$', 'broken_promise_sword', 1, 100, 1, 'story_flag']])
        self.assertEqual(m['effects'], [['phoenix_feather', 'PlayerRevived', 'TargetDead', 1, ['ReviveByClient 50', None, None, 'GetStatusByClient 1 x', None]]])
        self.assertEqual((m['sectors'][0][5:], m['prop_expectations'], m['material_groups']), ([400, 10], [['ruin', 'WOOD', 9]], [[1, 'WOOD']]))
        # The dropped class (attributes stripped) carries its rarity and class restriction.
        self.assertEqual([r[:3] for r in m['drop_classes']], [['synthetic', 3, 2047]])
        self.assertIn('drop_flag', [f['key'] for f in p['features']])
        keys = [f['key'] for f in p['features']]
        self.assertTrue({'group_flag', 'entity_flag', 'Gathering', 'GatheringRare'} <= set(keys))
        self.assertEqual(before, [digest(p) for p in (self.db, self.config)])
        g = p['progression']
        self.assertEqual((g['title_stats'], g['title_sharing']), ([[410017, 'STR', 2], [410017, 'HP', 15]], [[410017, 3, False]]))
        self.assertIn('AccountTitleStatRatio', keys)
        self.assertEqual(g['title_goal_targets'], [[1, 'kill.+kick', 3, False]])
        # CharacterBaseLoadInfo of every class and level, Doubles as their bits.
        self.assertEqual(g['base_loads'], [[1, 1, '40729cf5c28f5c29'], [11, 90, '4082c43d70a3d70a']])
        self.assertIn('UpdateTitleCount', keys)
    def test_missing_storyline_xml_is_refused(self):
        (self.xml / 'QuestSet01' / 'GuidePlay.xml').unlink()
        with self.assertRaises(OSError): read_package(self.xml, self.db, self.config)

    def test_lab_classes_get_a_switch_branch_named_after_them(self):
        from export_npc_scripts import with_lab_switch_branches
        def node(name, children=(), attrs=(), text=''):
            return [name, [list(a) for a in attrs], text, list(children), '']
        def give(skill):
            return node('give_skill', attrs=[('id', 'x'), ('arg1', skill)])
        switch = node('Switch', [node('Lethita', [node('talk', text='LONG'), give('skill_lethita_xe_move'), node('talk')]),
                                 node('Lynn', [give('skill_lynn_xe_move'), node('talk', text='BYE')]),
                                 node('Fail')])
        known = lambda i, c: i == 'skill_miri_xe_move' and c == 11
        out = with_lab_switch_branches(node('Do', [switch]), known)[3][0]
        # the shortest branch that gives only its class's own skill, renamed; Delia's skill is unknown
        self.assertEqual([c[0] for c in out[3]], ['Lethita', 'Lynn', 'Miri', 'Fail'])
        self.assertEqual(out[3][2][3][0][1], [['id', 'lab_miri_x'], ['arg1', 'skill_miri_xe_move']])
        self.assertEqual(out[3][2][3][1][2], 'BYE')
        # a branch giving something not named after its class makes no template
        other = node('Switch', [node('Hurk', [give('sword')]), node('Fail')])
        self.assertEqual(with_lab_switch_branches(other, lambda i, c: True), other)

    def test_lab_classes_take_a_donor_branch_where_the_switch_has_no_fail(self):
        from export_npc_scripts import with_lab_switch_branches
        def node(name, children=(), attrs=(), text=''):
            return [name, [list(a) for a in attrs], text, list(children), '']
        def give(command, item, id_):
            return node(command, attrs=[('id', id_), ('arg1', item)])
        talk = lambda key: node('talk', text=key)
        switch = node('Switch', [node('Lethita', [talk('BIG_FELLA')]),
                                 node('Evy', [talk('HOT_STUFF')]),
                                 node('Fiona', [talk('HOT_STUFF'), give('give_quest', 'quest_desert', 'q1'),
                                                give('give_item', 'tiara[QUALITY:(1)]', 'i1')])])
        masks = {'tiara': 1 << 1 | 1 << 11}
        usable = lambda i, c: bool(masks.get(i, 0) >> c & 1)
        out = with_lab_switch_branches(switch, usable)
        # the Miri may wear Fiona's reward: Fiona's branch with ids of her own, nothing renamed;
        # the Delia may not, so she takes the next donor whose branch gives nothing restricted
        self.assertEqual([c[0] for c in out[3]], ['Lethita', 'Evy', 'Fiona', 'Delia', 'Miri'])
        self.assertEqual(out[3][3][3], [talk('HOT_STUFF')])
        miri = out[3][4][3]
        self.assertEqual([c[1] for c in miri[1:]], [[['id', 'lab_miri_q1'], ['arg1', 'quest_desert']],
                                                      [['id', 'lab_miri_i1'], ['arg1', 'tiara[QUALITY:(1)]']]])
        # with a Fail, a talk-only donor branch is not copied (Fail has the generic text), a
        # rewarding one is when the class may use the reward
        with_fail = node('Switch', [node('Fiona', [talk('HOT_STUFF')]), node('Fail', [talk('GENERIC')])])
        self.assertEqual(with_lab_switch_branches(with_fail, usable), with_fail)
        rewarding = node('Switch', [node('Fiona', [give('give_item', 'tiara', 'i1')]), node('Fail')])
        self.assertEqual([c[0] for c in with_lab_switch_branches(rewarding, usable)[3]], ['Fiona', 'Miri', 'Fail'])
        # with a Fail and no Fiona branch the class takes Fail, as Fiona does
        others = node('Switch', [node('Arisha', [give('give_item', 'tiara', 'i1')]), node('Fail')])
        self.assertEqual(with_lab_switch_branches(others, usable), others)

if __name__ == '__main__':
    unittest.main()
