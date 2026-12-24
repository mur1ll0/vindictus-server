import contextlib
import pathlib
import sqlite3
import tempfile
import unittest

import refresh_item_content
from export_equal_quest import read_package

SCHEMA = '''
CREATE TABLE EqualQuestInfo(EqualQuestID INT, [Group] TEXT, QuestID TEXT, Probability INT, Feature TEXT, IsRaid TINYINT);
CREATE TABLE EqualQuestSettingClient(EqualQuestID INT, TitleCheckID TEXT);
CREATE TABLE EqualQuestItemReward(RewardType INT, ItemClass TEXT, ItemCount INT, Feature TEXT);
CREATE TABLE EqualQuestTitleReward(ID INT, TitleID INT, GoalCondition TEXT, MatchType TEXT, MatchValue TEXT,
  AccountBonusMatchValue TEXT, Grade TINYINT, IsScoreCondition BIT);
CREATE TABLE QuestGoalInfo(ID INT, QuestID TEXT, Weight INT, Target TEXT);
CREATE TABLE MonsterInfo(Identifier INT, Class TEXT, Variation TEXT, Difficulty INT, Level INT, HP1 INT, ATK INT, DEF INT);
INSERT INTO EqualQuestInfo VALUES (119,'boss','quest_a_equal',1,NULL,1),(1,'raid','quest_not_imported_equal',1,NULL,1);
INSERT INTO EqualQuestSettingClient VALUES (119,'50;21;21;'),(1,'46');
INSERT INTO EqualQuestItemReward VALUES (0,'equalquest_stamp_limit>equalquest_stamp',1,'Enable'),
  (0,'equalquest_stamp_limit>equalquest_stamp',2,'Event_X'),(3,'equalquest_stamp',3,'Enable');
INSERT INTO EqualQuestTitleReward VALUES (50,420726,'','match','50','25',3,'True'),
  (58,420792,'no_potion','any','10',NULL,2,'False');
INSERT INTO QuestGoalInfo VALUES (2,'quest_a_equal',10,'weakpoint_break npc_a general'),(1,'quest_a_equal',100,'kill npc_a general');
INSERT INTO MonsterInfo VALUES (1,'npc_a','general',2,90,595000,20000,15000),(2,'npc_a','general',999,95,423000,16000,4000);
'''


class EqualQuestExportTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.db = pathlib.Path(self.tmp.name) / 'ein-lacher.db3'
        self.run_sql(SCHEMA)

    def run_sql(self, script):
        with contextlib.closing(sqlite3.connect(self.db)) as db:
            db.executescript(script)

    def test_only_imported_battles_with_their_boss(self):
        package = read_package(self.db)
        self.assertEqual((package['format_version'], package['ticket']), (1, 'ticket_equalquest'))
        self.assertEqual(package['phases'], [dict(
            id=119, quest='quest_a_equal', normal_quest='quest_a', probability=1,
            boss=dict(hp=423000, attack=16000, defence=4000, level=95), title_checks=[21, 50])])

    def test_permanent_stamps_and_titles(self):
        package = read_package(self.db)
        self.assertEqual(package['stamps'], [dict(reward_type=0, item='equalquest_stamp', count=1),
                                             dict(reward_type=3, item='equalquest_stamp', count=3)])
        self.assertEqual(package['titles'], [
            dict(id=50, title=420726, no_potion=False, matched=True, goal=50, account_goal=25, grade=3, score=True),
            dict(id=58, title=420792, no_potion=True, matched=False, goal=10, account_goal=None, grade=2, score=False)])
        self.assertIn({'class': 'Fiona', 'weapon': 2, 'equip_class': 'HAMMER'}, package['weapons'])

    def test_refuses_what_it_cannot_read(self):
        for change in ("DELETE FROM MonsterInfo WHERE Difficulty=999",
                       "UPDATE EqualQuestTitleReward SET MatchType='other'",
                       "UPDATE EqualQuestItemReward SET Feature='Enable'",
                       "DELETE FROM QuestGoalInfo"):
            with self.subTest(change):
                self.db.unlink()
                self.run_sql(SCHEMA + change)
                with self.assertRaises(ValueError):
                    read_package(self.db)

    def test_refresh_exports_it_only_with_the_import(self):
        missing = pathlib.Path(self.tmp.name) / 'missing.db3'
        row = ('export_equal_quest.py', 'equal-quest.json', ())
        self.assertEqual(refresh_item_content.exports(missing), refresh_item_content.EXPORTS)
        self.assertEqual(refresh_item_content.exports(self.db), (*refresh_item_content.EXPORTS, row))


if __name__ == '__main__':
    unittest.main()
