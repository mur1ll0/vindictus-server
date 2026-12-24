import sqlite3
import tempfile
import unittest
import unittest.mock
from pathlib import Path

import npc_script_additions as nsa
import story_lines as sl

INFO = """CREATE TABLE StoryLineInfo (ID INT, StoryLineID TEXT, StoryLineName TEXT, XmlPath TEXT, Npc TEXT, Category TEXT, Stage TEXT,
    RewardGold INT, RewardExp INT, RewardAp INT, RewardTitle INT, RewardItem TEXT, RewardItemCount INT, RewardSkill TEXT,
    RewardSkillRank INT, AutoGiveLevelCondition TEXT, ClassRestriction TEXT, AutoProcess TEXT, AutoReveal TEXT, Season INT,
    Episode TEXT, Feature TEXT);
    CREATE TABLE StoryGoalInfo (StoryLine TEXT, Phase TEXT, Character TEXT, [Group] INT, Type TEXT, Command TEXT, Arg TEXT, Desc TEXT);"""


def key(line, rest):
    return f'HEROES_STORYLINE_{line.upper()}_XML_PHASE_{rest}'


def goal(line, phase, kind, command='', arg='', desc=''):
    return {'StoryLine': line, 'Phase': phase, 'Character': '', 'Group': 0, 'Type': kind, 'Command': command, 'Arg': arg, 'Desc': desc}


def found(tree, name):
    return [e for e in nsa.walk(tree) if e[0] == name]


class StepsTest(unittest.TestCase):
    def test_ranges_speakers_scenes_and_items(self):
        self.assertEqual(sl.steps('1-3 S4@LUGH +item_a -item_b'),
                         [('line', False, 1, None), ('line', False, 2, None), ('line', False, 3, None), ('line', True, 4, 'LUGH'),
                          ('give', 'item_a'), ('take', 'item_b')])
        self.assertEqual([s[2] for s in sl.steps('S1-S3')], [1, 2, 3])
        for bad in ('3-1', 'x', '1,2'):
            with self.assertRaises(sl.StoryError):
                sl.steps(bad)


class ChoiceTest(unittest.TestCase):
    def test_choices_notes_titles_and_ways_out(self):
        self.assertEqual(sl.steps('1 ( 2 *42 t1 | 3 ( 4 ~ | 5 >LINE ) )'),
                         [('line', False, 1, None), ('choice', [
                             [('line', False, 2, None), ('title', '42'), ('telepathy', 1)],
                             [('line', False, 3, None), ('choice', [[('line', False, 4, None), ('leave',)],
                                                                    [('line', False, 5, None), ('jump', 'LINE')]])]])])
        for bad in ('( 1 | 2', '1 )', '( 1 )', '( 1 | 2 ) 3', '( +item | 2 )'):
            with self.assertRaises(sl.StoryError, msg=bad):
                sl.steps(bad)

    def test_each_end_of_a_choice_has_its_own_commands(self):
        items = [('say', 'MARREC', 'a'), ('choice', [[('button', 'b'), ('title', '42')], [('button', 'c'), ('say', 'CEARA_EX', 'd')],
                                                      [('button', 'e'), ('leave',)], [('button', 'f'), ('jump', 'OTHER')]])]
        script = sl.Script()
        tree = script.conversation('MARREC', items, lambda jump: [script.command('goto_phase', jump or 'D')])
        self.assertEqual([[nsa.attr(b, 'caption') for b in s[3]] for s in found(tree, 'ButtonSet')], [['b', 'c', 'e', 'f']])
        inner = [[(e[0], e[2]) for e in b[3][0][3]] for b in found(tree, 'Button')]
        self.assertEqual([[k for k, _ in one] for one in inner],
                         [['acquire_title', 'goto_phase'], ['change_npc', 'talk', 'goto_phase'], ['button_set'], ['goto_phase']])
        self.assertEqual(inner[2], [('button_set', 'endtalk')])
        ids = [nsa.attr(e, 'id') for e in nsa.walk(tree) if e[0] in ('goto_phase', 'acquire_title')]
        self.assertEqual(len(ids), len(set(ids)))


class KeyTest(unittest.TestCase):
    def test_an_npc_name_may_end_in_a_digit_and_the_scene_after_a_battle_has_none(self):
        tokens = {key('S3E04_M04', 'A_TALK_GERENS1_10'): 'a', key('S3E04_M04', 'A_TALK_GERENS1_11_BTN'): 'b',
                  key('S3E04_M04', 'A_TALK_GERENS1_6_BLAWIN'): 'c', key('S3E04_M04', 'A_2_MEER_HUMAN'): 'd',
                  key('S3E04_M04', 'A_GOAL_1'): 'e', key('S3E04_M04', 'A1_TALK_BRYN_1'): 'other phase'}
        lines = sl.phase_lines(tokens, 'S3E04_M04', 'A')
        self.assertEqual({n: {i: t for i, (_, t) in v.items()} for n, v in lines.items()},
                         {'GERENS1': {10: '', 11: 'BTN', 6: 'BLAWIN'}, None: {2: 'MEER_HUMAN'}})

    def test_the_goal_is_the_last_revision_in_english_else_the_phase_text(self):
        tokens = {key('L', 'A_GOAL_1'): 'old', key('L', 'A_GOAL_2'): 'new', key('L', 'B_GOAL_1'): '\ub300\ud654'}
        self.assertEqual(sl.goal_key(tokens, 'L', 'A'), key('L', 'A_GOAL_2'))
        self.assertEqual(sl.goal_key(tokens, 'L', 'B'), 'GAMEUI_HEROES_STORY_L_B_PHASETEXT')


class ItemsTest(unittest.TestCase):
    def test_a_talk_that_asks_for_three_items_checks_and_takes_the_three(self):
        line, items = 'S3E06_S03_Reshau_Belief', [f'questitem_s3e06_cichol_{i}' for i in (1, 2, 3)]
        goals = [goal(line, p, k, c, a) for p, k, c, a in (
            ('A', 'Action', 'talk_to', 'MACHINA'), ('B', 'PhaseText', '', ''), *(('B', 'Condition', 'has_item', f'{i} 1') for i in items),
            ('B', 'Action', 'talk_to', 'GERTRUD'), ('C', 'Action', 'talk_to', 'RESHAU'))]
        tokens = {key(line, f'A_TALK_MACHINA_{n}'): 'x' for n in range(1, 34)}
        tokens |= {key(line, f'B_TALK_{n}'): 'x' for n in ('GERTRUD_1', 'GERTRUD_2', 'GERTRUD_3', 'MACHINA_1', 'REMU_1')}
        tokens |= {key(line, f'C_TALK_{who}_{n}'): 'x' for who in ('RESHAU', 'RESHAU_STORE') for n in range(1, 8)} | {key(line, f'{p}_GOAL_1'): 'g' for p in 'ABC'}
        tree, client, _ = sl.line_tree(line, goals, tokens, set(), {line})
        self.assertEqual([e[2] for e in found(tree, 'has_item')], [f'{i},1' for i in items])
        self.assertEqual([r['Arg'] for r in client if r['Command'] == 'has_item'], [f'{i} 1' for i in items])


class LineTest(unittest.TestCase):
    """S3E07_S05_Gunfiring: a talk, a battle and a talk, with no staging of its own."""
    LINE = 'S3E07_S05_Gunfiring'

    def setUp(self):
        self.goals = [goal(self.LINE, 'A', 'PhaseText'), goal(self.LINE, 'A', 'Action', 'talk_to', 'GERTRUD'),
                      goal(self.LINE, 'A', 'Result', 'Reveal'),
                      goal(self.LINE, 'B', 'PhaseText'), goal(self.LINE, 'B', 'Action', 'QuestClear', 'quest_x'),
                      goal(self.LINE, 'B', 'Result', 'Proceed'),
                      goal(self.LINE, 'C', 'PhaseText'), goal(self.LINE, 'C', 'Action', 'talk_to', 'REMU'),
                      goal(self.LINE, 'C', 'Result', 'Complete')]
        k = lambda rest: key(self.LINE, rest)
        self.tokens = {k('A_TALK_GERTRUD_1'): 'a', k('A_TALK_GERTRUD_2_ROMU'): 'b', k('A_TALK_GERTRUD_3_BTN'): 'c',
                       k('A_TALK_GERTRUD_4'): 'd', k('A_GOAL_1'): 'g', k('B_GOAL_1'): 'g', k('C_GOAL_1'): 'g', k('C_TALK_REMU_1'): 'e'}

    def tree(self, playable):
        return sl.line_tree(self.LINE, self.goals, self.tokens, playable, {self.LINE})

    def test_a_playable_battle_is_given_waited_for_and_leads_on(self):
        tree, client, skipped = self.tree({'quest_x'})
        self.assertEqual((skipped, client), ([], self.goals))
        self.assertEqual([nsa.attr(p, 'id') for p in tree[3]], ['A', 'B', 'C'])
        do = found(tree[3][0], 'Do')[0][3]
        self.assertEqual([(e[0], e[2]) for e in do],
                         [('talk', key(self.LINE, 'A_TALK_GERTRUD_1')), ('reveal_storyline', ''), ('change_npc', 'ROMU'),
                          ('talk', key(self.LINE, 'A_TALK_GERTRUD_2_ROMU')), ('ButtonSet', '')])
        # what follows the button is inside it, and Gertrud speaks again
        inner = found(do[-1], 'Do')[0][3]
        self.assertEqual([(e[0], e[2]) for e in inner],
                         [('change_npc', 'GERTRUD'), ('talk', key(self.LINE, 'A_TALK_GERTRUD_4')), ('give_quest', ''),
                          ('goto_phase', 'B'), ('button_set', 'endtalk')])
        event = found(tree[3][1], 'OnEvent')[0]
        self.assertEqual([(e[0], e[2]) for e in event[3]], [('QuestCleared', 'quest_x'), ('goto_phase', 'C')])
        self.assertEqual([e[0] for e in found(tree[3][2], 'Do')[0][3]], ['talk', 'complete_storyline', 'button_set'])

    def test_a_talk_whose_first_line_is_a_button_opens_with_a_line_of_another_phase(self):
        line = 'SuicideSquad_M01_Invisible'
        goals = [g for p in 'AE' for g in (goal(line, p, 'PhaseText'), goal(line, p, 'Action', 'talk_to', 'BERBHE_SQUAD'))]
        k = lambda rest: key(line, rest)
        tokens = {k('A_GOAL_1'): 'g', k('E_GOAL_1'): 'g', k('A_TALK_BERBHE_SQUAD_1'): '...', k('E_TALK_BERBHE_SQUAD_1_BTN'): 'a',
                  k('E_TALK_BERBHE_SQUAD_2_BTN'): 'b', k('E_TALK_BERBHE_SQUAD_3'): 'c'}
        with unittest.mock.patch.dict(sl.SCENES, {line: {**sl.SCENES[line], 'phases': {'E': sl.SCENES[line]['phases']['E']}}}):
            tree, _, _ = sl.line_tree(line, goals, tokens, set(), {line})
        do = found(tree[3][1], 'Do')[0][3]
        self.assertEqual([(e[0], e[2]) for e in do], [('talk', k('A_TALK_BERBHE_SQUAD_1')), ('ButtonSet', '')])
        self.assertEqual([[e[2] for e in found(b, 'talk')] for b in do[1][3]], [[k('E_TALK_BERBHE_SQUAD_3')]] * 2)

    def test_the_main_story_goes_on_without_the_redeemers_battle(self):
        self.assertNotIn('SuicideSquad_M04_Pulldown', sl.SCENES)
        self.assertEqual(sl.goal_key({}, 'SuicideSquad_M03_Friction', 'G'), 'GAMEUI_HEROES_STORY_SUICIDESQUAD_M03_FRICTION_G_ACTION0')
        ends = [sl.SCENES[line]['ends'][-1] for line in ('S3E06_M11_End', 'SuicideSquad_M01_Invisible', 'SuicideSquad_M02_Pollution',
                                                         'SuicideSquad_M03_Friction')]
        self.assertEqual(ends, ['SuicideSquad_M01_Invisible', 'SuicideSquad_M02_Pollution', 'SuicideSquad_M03_Friction', 'S3EX01_M00_Interlude'])

    def test_a_staged_scene_is_played_in_its_sector_and_told_in_town_to_who_missed_it(self):
        self.tokens |= {key(self.LINE, 'C_1'): 's', key(self.LINE, 'C_2_ROMU'): 't'}
        staged = {'seq': 'S1 S2', 'sector': 'BRYN', 'stage': (17109, 'BRYN')}
        for missed, said in ((None, ['C_1', 'C_2_ROMU']), ('1', ['C_TALK_REMU_1'])):
            spec = {**staged, 'missed': missed} if missed else staged
            with unittest.mock.patch.dict(sl.SCENES, {self.LINE: {'ends': [], 'phases': {'C': spec}}}):
                tree, _, _ = self.tree({'quest_x'})
            self.assertEqual([e[2] for e in found(tree[3][1], 'story_sector')], ['17109'])
            there, town = found(tree[3][2], 'StorySectorTalk')[0], found(tree[3][2], 'Talk')[0]
            self.assertEqual(nsa.attr(there, 'id'), 'BRYN')
            self.assertEqual([e[2] for e in found(there, 'talk')], [key(self.LINE, n) for n in ('C_1', 'C_2_ROMU')])
            self.assertEqual([e[2] for e in found(town, 'talk')], [key(self.LINE, n) for n in said])
            # the scene told again has the black background; the NA's own talk is an ordinary one
            self.assertEqual(len(found(town, 'set_bg')), 0 if missed else 1)

    def test_a_staged_scene_touches_the_triggers_of_its_map_and_the_town_does_not(self):
        self.tokens |= {key(self.LINE, 'C_1'): 's', key(self.LINE, 'C_2_ROMU'): 't'}
        spec = {'seq': '!cam_on S1 !cam_off S2', 'sector': 'BRYN', 'stage': (1, 'BRYN')}
        with unittest.mock.patch.dict(sl.SCENES, {self.LINE: {'ends': [], 'phases': {'C': spec}}}):
            tree, _, _ = self.tree({'quest_x'})
            self.assertEqual(sl.scene_triggers(1), ['cam_on', 'cam_off'])
        there, town = found(tree[3][2], 'StorySectorTalk')[0], found(tree[3][2], 'Talk')[0]
        self.assertEqual([(e[0], e[2]) for e in found(there, 'Do')[0][3] if e[0] in ('exe_console', 'talk')],
                         [('exe_console', 'force_start_touch cam_on'), ('talk', key(self.LINE, 'C_1')),
                          ('exe_console', 'force_start_touch cam_off'), ('talk', key(self.LINE, 'C_2_ROMU'))])
        self.assertEqual((found(town, 'exe_console'), len(found(town, 'talk'))), ([], 2))
        with unittest.mock.patch.dict(sl.SCENES, {self.LINE: {'ends': [], 'phases': {'C': {'seq': '!cam_on 1'}}}}), \
                self.assertRaises(sl.StoryError):
            self.tree({'quest_x'})

    def test_a_battle_nobody_can_play_is_stepped_over_but_stays_in_the_script(self):
        tree, client, skipped = self.tree(set())
        self.assertEqual(skipped, ['quest_x'])
        self.assertEqual([nsa.attr(p, 'id') for p in tree[3]], ['A', 'C', 'B'])  # the panel's plan still sees the battle
        self.assertEqual([e[2] for e in found(tree[3][0], 'goto_phase')], ['C'])
        self.assertEqual(found(tree, 'give_quest'), [])
        self.assertEqual({g['Phase'] for g in client}, {'A', 'C'})

    def test_command_ids_are_unique_in_a_line(self):
        ids = [nsa.attr(e, 'id') for e in nsa.walk(self.tree({'quest_x'})[0]) if e[0] in
               ('give_quest', 'complete_storyline', 'reveal_storyline', 'start_storyline')]
        self.assertEqual(len(ids), len(set(ids)))


class TitledTest(unittest.TestCase):
    """A medal ceremony of Ein Lacher (N95-12): the last talk is for who has the title of the medal."""
    LINE = 'EqualQuest_gold'

    def tree(self, title='420872'):
        goals = [goal(self.LINE, 'A', 'PhaseText'), goal(self.LINE, 'A', 'Action', 'talk_to', 'MARREC'), goal(self.LINE, 'A', 'Result', 'Reveal'),
                 goal(self.LINE, 'B', 'PhaseText'), goal(self.LINE, 'B', 'Action', 'talk_to', 'MARREC'),
                 goal(self.LINE, 'B', 'Condition', 'has_title', title), goal(self.LINE, 'B', 'Result', 'Complete')]
        k = lambda rest: key(self.LINE, rest)
        tokens = {k('A_GOAL_1'): 'g', k('B_GOAL_1'): 'g', **{k(f'{p}_TALK_MARREC_{n}'): 'x' for p, m in (('A', 9), ('B', 6)) for n in range(1, m)}}
        tokens |= {k(f'{p}_TELEPATHY_{n}'): 'n' for p in 'AB' for n in range(1, 5)}
        return sl.line_tree(self.LINE, goals, tokens, set(), {self.LINE})

    def test_who_has_the_title_gets_the_medal_and_who_has_not_is_told_so(self):
        tree, client, _ = self.tree()
        branch = found(tree[3][1], 'If')[0]
        self.assertEqual([c[0] for c in branch[3]], ['Condition', 'Then', 'Else'])
        self.assertEqual([(c[0], c[2]) for c in branch[3][0][3]], [('has_title', '420872')])
        given = [(nsa.attr(e, 'arg1') or e[2]) for e in found(branch[3][1], 'give_item')]
        self.assertEqual(given, ['randomitem_pattern_equalquest_gold'])
        self.assertEqual(len(found(branch[3][1], 'complete_storyline')), 1)
        self.assertEqual([found(branch[3][2], name) for name in ('give_item', 'complete_storyline')], [[], []])
        self.assertIn('has_title', {g['Command'] for g in client})  # the client marks the NPC by it

    def test_the_staging_and_the_rows_name_the_same_title(self):
        with self.assertRaises(sl.StoryError):
            self.tree('420873')

    def test_every_ceremony_gives_its_own_medal(self):
        for number, medal in enumerate(('gold', 'silver', 'bronze'), 420872):
            last = sl.SCENES[f'EqualQuest_{medal}']['phases']['B']
            self.assertEqual(last['titled'][0], number)
            self.assertIn(('give', f'randomitem_pattern_equalquest_{medal}'), sl.steps(last['seq']))
        self.assertIn(('title', '420927'), sl.steps(sl.SCENES['ADD_EqualQuest']['phases']['C']['seq']))


class LayerTest(unittest.TestCase):
    ROW = {'StoryLineID': 'S3E04_M01_Intro', 'StoryLineName': 'N', 'XmlPath': 'X', 'Npc': 'MARREC', 'Category': 'MainStream_S3',
           'Stage': 'Colhen', 'RewardGold': 1, 'RewardExp': 2, 'RewardAp': 0, 'RewardTitle': 0, 'RewardItem': None, 'RewardItemCount': 0,
           'RewardSkill': None, 'RewardSkillRank': 0, 'AutoGiveLevel': -1, 'ClassRestriction': 4095, 'AutoProcess': 'True',
           'AutoReveal': 'True', 'Season': 3, 'Episode': 'S3EP4', 'Feature': 'S3EP4'}
    DATA = {'lines': [{'info': ROW, 'tree': [], 'kept': False}, {'info': {**ROW, 'StoryLineID': 'S3E03_M01_Intro'}, 'tree': [], 'kept': True}],
            'goals': [goal('S3E04_M01_Intro', 'A', 'PhaseText'), goal('S3E03_M01_Intro', 'B', 'PhaseText')],
            'drops': [('S3E07_S02', 'B', None, '^npc', 'item', 20, 100, 50)]}

    def database(self):
        db = sqlite3.connect(':memory:')
        db.execute(f'CREATE TABLE StoryLineInfo ({",".join(self.ROW)})')
        for name, feature in (('S3E03_M01_Intro', 'S3EP3'), ('S3E04_M01_Intro', 'Disable'), ('Other', None)):
            row = {**self.ROW, 'StoryLineID': name, 'Feature': feature, 'RewardGold': 57000, 'AutoReveal': 1, 'AutoProcess': 1}
            db.execute(f'INSERT INTO StoryLineInfo VALUES ({",".join("?" * len(row))})', list(row.values()))
        db.executescript("""CREATE TABLE StoryLineDropItemInfo (ID INT, StoryLineID, Phase, QuestID, ObjectType, ObjectRegex, ItemClass, Amount,
                                Probability, MaxTry, Feature);
                            INSERT INTO StoryLineDropItemInfo (ID, StoryLineID) VALUES (398, 'Old');
                            CREATE TABLE StoryGoalInfo (StoryLine, Phase, Character, [Group], Type, Command, Arg, Desc);
                            INSERT INTO StoryGoalInfo (StoryLine, Phase) VALUES ('S3E03_M01_Intro', 'old'), ('Other', 'A');""")
        return db

    def test_the_server_sees_the_rows_and_the_file_keeps_its_own(self):
        db = self.database()
        self.assertEqual(sl.install_server(db, self.DATA), {'StoryLineInfo': 1, 'StoryLineDropItemInfo': 1})
        rows = {r[0]: r[1:] for r in db.execute('SELECT StoryLineID, Feature, RewardGold, AutoReveal FROM StoryLineInfo')}
        self.assertEqual(rows, {'S3E03_M01_Intro': ('S3EP3', 57000, 1), 'Other': (None, 57000, 1), 'S3E04_M01_Intro': ('S3EP4', 1, 1)})
        self.assertEqual(db.execute('SELECT ID, ObjectType, Amount FROM StoryLineDropItemInfo WHERE ID > 398').fetchall(), [(399, 'evilcore', 20)])
        self.assertEqual(db.execute("SELECT Feature FROM main.StoryLineInfo WHERE StoryLineID='S3E04_M01_Intro'").fetchone(), ('Disable',))

    def test_the_client_copy_is_the_same_after_a_second_run(self):
        db = self.database()
        first = sl.apply_client(db, self.DATA)
        state = [db.execute(f'SELECT * FROM {t} ORDER BY 1').fetchall() for t in ('StoryLineInfo', 'StoryGoalInfo')]
        self.assertEqual(sl.apply_client(db, self.DATA), first)
        self.assertEqual(state, [db.execute(f'SELECT * FROM {t} ORDER BY 1').fetchall() for t in ('StoryLineInfo', 'StoryGoalInfo')])
        self.assertEqual(db.execute('SELECT StoryLine, Phase FROM StoryGoalInfo ORDER BY 1').fetchall(),
                         [('Other', 'A'), ('S3E03_M01_Intro', 'B'), ('S3E04_M01_Intro', 'A')])


class StagingTest(unittest.TestCase):
    def test_every_line_that_is_started_exists_and_every_npc_has_a_script(self):
        for line, scene in sl.SCENES.items():
            self.assertLessEqual(set(scene['ends']), set(sl.SCENES), line)
            for phase, spec in scene['phases'].items():
                if spec.get('seq'):
                    sl.steps(spec['seq'])
                hidden = set(sl.PRESENCE) | {line for line, s in sl.SCENES.items() if s.get('hidden')}
                self.assertLessEqual({m[0] for m in spec.get('moves', ())} | set(spec.get('closes', ())) | set(spec.get('starts', ())), hidden)
                for move, to in spec.get('moves', ()):
                    self.assertIn(to, sl.PRESENCE[move][1], line)
        started = {e for scene in sl.SCENES.values() for e in scene['ends']}
        started |= {e for scene in sl.SCENES.values() for spec in scene['phases'].values() for e in spec.get('starts', ())}
        # Intro is started by the 1.69 (S3E02_M07_Braha), Ein Lacher's by the level and by the scrolls of its shop
        self.assertEqual(set(sl.SCENES) - started, {'S3E03_M01_Intro', 'ADD_EqualQuest', 'EqualQuest_gold', 'EqualQuest_silver',
                                                    'EqualQuest_bronze'})

    def test_a_line_opened_at_login_goes_on_from_the_end_of_another_and_needs_no_battle_given(self):
        for line, before in sl.CONTINUES.items():
            self.assertIn(line, sl.SCENES[before]['ends'])
            self.assertNotIn(line, sl.QUEST_AT_START)  # the login gives no quest

    def test_every_story_sector_is_declared_with_the_same_talk(self):
        import stage_imports as si
        declared = {s['sector']: s for s in si.load_spec()['sectors'] if s.get('sequence') == -1}
        used = {}
        for line, scene in sl.SCENES.items():
            for spec in scene['phases'].values():
                if 'stage' in spec and line.startswith(('S3E08', 'S3E09', 'SuicideSquad')):
                    sector, there = spec['stage']
                    used[sector] = f'story_sector_talk {there} {line}'
        self.assertEqual(set(used), set(declared))
        for sector, command in used.items():
            values = [v for entity in declared[sector]['entities'] for _, v in entity]
            self.assertEqual(sum(command + ',' in v for v in values), 1, command)

    def test_the_knights_come_in_the_phases_of_the_na(self):
        feature, phases = sl.PRESENCE['S3E07_Goodbye_Berbhe_Knights']
        tree = sl.presence_tree(phases)
        self.assertEqual([(nsa.attr(p, 'id'), len(p[3])) for p in tree[3]], [('A', 6), ('C', 4), ('D', 1), ('E', 0)])
        self.assertIn(('ENOK', 'berbe.temple'), {(nsa.attr(e, 'id'), nsa.attr(e, 'location')) for e in found(tree, 'DeleteNpc')})

    def test_berbhe_is_empty_until_the_story_gets_there(self):
        _, phases = sl.PRESENCE['S3E06_Goodbye_Berbhe']
        town = set(sl.RESIDENTS) | set(sl.HOUSES) | {'RESHAU_STORE'}
        there = {phase: town - set(gone) for phase, gone in phases.items()}
        self.assertEqual(there['A'], set(sl.HOUSES))
        self.assertEqual(there['B'], {'CAITHLEANN', 'BERBHE_BLACKSMITH', 'BERBHE_STORE', 'BERBHE_TEMPLE'})
        self.assertEqual((there['C'], there['D']), (set(sl.RESIDENTS), set(sl.RESIDENTS)))
        moved = set(sl.RESIDENTS) - {'RESHAU'} | {'RESHAU_STORE'}
        self.assertEqual((there['E'], there['F']), (moved | {'BERBHE_TEMPLE'}, moved))

    def test_the_eye_talks_only_where_it_is(self):
        phases = sl.SCENES['S3E05_S01_Bryn_Support']['phases']
        self.assertEqual({(spec['talk'], spec['at']) for spec in phases.values()}, {('BLANK', 'colhen.3_16_sample')})

    def test_lechaud_answers_where_he_moved_to(self):
        moved = [(line, phase) for line, scene in sl.SCENES.items() for phase, spec in scene['phases'].items() if 'moved' in spec]
        self.assertEqual(moved, [('S3E06_S01_W_Expectation', 'A'), ('S3E06_S03_Reshau_Belief', 'C'), ('S3E06_S06_Fury_Gone', 'A'),
                                 ('S3E06_S06_Fury_Gone', 'B'), ('SuicideSquad_M02_Pollution', 'C')])


if __name__ == '__main__':
    unittest.main()
