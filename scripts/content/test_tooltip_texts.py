import sqlite3
import unittest
from contextlib import closing

import tooltip_texts as tt


def server(scrolls=(), stats=(), effects=(), items=()):
    db = sqlite3.connect(':memory:')
    db.executescript('''CREATE TABLE EnchantInfo (EnchantClass TEXT, IsPrefix TEXT);
        CREATE TABLE EnchantStatInfo (EnchantClass TEXT, [Order] INT, Condition TEXT, Stat TEXT);
        CREATE TABLE SetEffectInfo (SetID TEXT, SetCount INT, EffectTarget TEXT, Amount INT);
        CREATE TABLE SetItemInfo (ItemClass TEXT, SetID TEXT);''')
    db.executemany('INSERT INTO EnchantInfo VALUES (?,?)', scrolls)
    db.executemany('INSERT INTO EnchantStatInfo VALUES (?,?,?,?)', stats)
    db.executemany('INSERT INTO SetEffectInfo VALUES (?,?,?,?)', effects)
    db.executemany('INSERT INTO SetItemInfo VALUES (?,?)', items)
    return db


class SetTest(unittest.TestCase):
    def test_every_set_has_the_bonus_of_the_server(self):
        effects = [('regina_set', 3, 'DEF', 165), ('regina_set', 3, 'Critical', -1), ('lorica_expire_set', 2, 'DEX', 5)]
        texts = {'HEROES_ITEM_SETITEM_NAME_REGINA_SET': 'Regina Set', 'HEROES_SET_ITEM_DESC_REGINA_SET_3': 'DEF +1\\n',
                 'HEROES_SET_ITEM_DESC_REGINA_SET_5': 'STR +9\\n', 'HEROES_ITEM_SETITEM_NAME_LORICA_EXPIRE_SET': '로리카'}
        with closing(server(effects=effects, items=[('x', 'new_ring_set')])) as db:
            got = tt.set_tokens(db, texts)
        self.assertEqual(got, {'HEROES_SET_ITEM_DESC_REGINA_SET_3': 'DEF +165\\nCritical -1\\n',
                               'HEROES_SET_ITEM_DESC_REGINA_SET_5': '',  # the server gives nothing for five
                               'HEROES_ITEM_SETITEM_NAME_LORICA_EXPIRE_SET': 'Lorica Plate Set (12 hours)',
                               'HEROES_SET_ITEM_DESC_LORICA_EXPIRE_SET_2': 'AGI +5\\n',
                               'HEROES_ITEM_SETITEM_NAME_NEW_RING_SET': 'New Ring Set'})

    def test_an_unknown_stat_is_refused(self):
        with closing(server(effects=[('a_set', 2, 'NONE', 1)])) as db, self.assertRaisesRegex(tt.TextError, 'NONE'):
            tt.set_tokens(db, {})


class ScrollTest(unittest.TestCase):
    TEXTS = {'GAMEUI_HEROES_ATTRIBUTE_SUFFIX_COAT': 'Dominance', 'GAMEUI_HEROES_ENCHANTSTAT_COAT_1': 'Balance +30 for 60 sec',
             'GAMEUI_HEROES_ENCHANTCONDITION_COAT_1': ' ', 'GAMEUI_HEROES_ATTRIBUTE_SUFFIX_WINDS_COAT_100': '바람 보호막'}

    def tokens(self, scrolls, stats, na=None, effects=None):
        with closing(server(scrolls, stats)) as db:
            return tt.scroll_tokens(db, self.TEXTS, na or {}, effects)

    def test_a_scroll_of_the_169_keeps_its_lines_and_its_copy_takes_them(self):
        coat = ('coat', 1, None, '@enchant_balance+1')
        got = self.tokens([('coat', 'False'), ('coat_100', 'False'), ('winds_coat_100', 'False')],
                          [coat, ('coat_100', 1, None, 'ATK+150'), ('winds_coat_100', 1, None, coat[3])])
        self.assertEqual(got, {'GAMEUI_HEROES_ATTRIBUTE_SUFFIX_COAT_100': 'Dominance', 'GAMEUI_HEROES_ATTRIBUTE_SUFFIX_WINDS_COAT_100': 'Wind Dominance',
                               'GAMEUI_HEROES_ENCHANTSTAT_COAT_100_1': 'ATT +150', 'GAMEUI_HEROES_ENCHANTCONDITION_COAT_100_1': '',
                               'GAMEUI_HEROES_ENCHANTSTAT_WINDS_COAT_100_1': 'Balance +30 for 60 sec',
                               'GAMEUI_HEROES_ENCHANTCONDITION_WINDS_COAT_100_1': ''})

    def test_a_scroll_of_the_na_takes_its_name_and_the_words_of_its_effect(self):
        na = {'GAMEUI_HEROES_ATTRIBUTE_PREFIX_EXECUTING': 'Executing', 'GAMEUI_HEROES_ENCHANTSTAT_EXEC_GROUP_2': 'Damage increases'}
        with closing(sqlite3.connect(':memory:')) as na_db:
            na_db.executescript("""CREATE TABLE EnchantStatInfo (EnchantGroup TEXT, [Order] INT, Stat TEXT);
                INSERT INTO EnchantStatInfo VALUES ('exec_group', 1, 'ATK+700'), ('exec_group', 2, '@enchant_executing+1');""")
            effects = tt.na_effects(na_db, na)
        got = self.tokens([('executing_100', 'True')], [('executing_100', 1, None, 'Res_Critical-3'), ('executing_100', 2, None, '@enchant_executing+1')], na, effects)
        self.assertEqual([got['GAMEUI_HEROES_ATTRIBUTE_PREFIX_EXECUTING_100'], got['GAMEUI_HEROES_ENCHANTSTAT_EXECUTING_100_1'],
                          got['GAMEUI_HEROES_ENCHANTSTAT_EXECUTING_100_2']], ['Executing', 'Critical Resistance -3%', 'Damage increases'])

    def test_a_line_nobody_wrote_is_an_error(self):
        with self.assertRaisesRegex(tt.TextError, '3 scroll line'):
            self.tokens([('unheard', 'True')], [('unheard', 1, 'level>=(12)', '@unheard+1')])

    def test_a_condition_the_server_does_not_ask_is_dropped(self):
        with closing(server([('sharp', 'True')], [('sharp', 1, None, 'ATK+1'), ('sharp', 2, 'level>=(3)', 'ATK+1')])) as db:
            texts = {'GAMEUI_HEROES_ENCHANTCONDITION_SHARP_1': 'Requires a rank', 'GAMEUI_HEROES_ENCHANTCONDITION_SHARP_2': 'Requires Level 3'}
            self.assertEqual(tt.idle_conditions(db, texts), {'GAMEUI_HEROES_ENCHANTCONDITION_SHARP_1': ''})


if __name__ == '__main__':
    unittest.main()
