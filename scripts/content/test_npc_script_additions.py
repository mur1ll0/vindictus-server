import copy
import tempfile
import unittest
from pathlib import Path

import npc_script_additions as nsa

K = nsa.KEY


def n(name, attrs=None, text='', children=None):
    return nsa.node(name, attrs, text, children)


def ferry():
    talk = lambda command, do: n('Talk', {'id': 'FERRY_COLHEN', 'location': 't01_ferry', 'command': command}, children=[n('Do', children=do)])
    leave = lambda number, frequency, extra: n('ButtonSet', {'id': f'ferry_wait0{number}'}, children=[
        n('Button', {'caption': K + 'TALK_FERRY_COLHEN_9_BTN'}, children=[n('Do', children=[n('button_set', text='endtalk')])]),
        n('Timer', {'telepathy': K + 'TALK_FERRY_COLHEN_11', 'frequency': frequency}, children=[n('Do', children=extra + [
            n('rank_basis_carriage_move', {'id': f'rank_basis_ferry_move0{number}'}),
            n('exe_console', text='cc_enter_morvan_from_colhen'), n('button_set', text='endtalk')])])])
    return n('DefaultPhase', children=[
        talk('greeting', [n('talk', text=K + 'TALK_FERRY_COLHEN_1'), n('button_set', text='ferry_colhen_default')]),
        talk('geton_ferry', [n('talk', text=K + 'TALK_FERRY_COLHEN_4'), n('button_set', text='ferry_colhen_select')]),
        talk('ferry_wait', [n('talk', text=K + 'TALK_FERRY_COLHEN_8'), leave(1, '300', [])]),
        talk('ferry_move', [n('talk', text=K + 'TALK_FERRY_COLHEN_12'),
                            leave(2, '3', [n('take_item', {'id': 'ferry_gold01', 'arg1': 'gold', 'arg2': '2000'})])]),
        n('ButtonSet', {'id': 'ferry_colhen_default'}, children=[
            n('Button', {'caption': K + '1_BTN', 'command': 'geton_ferry'}, children=[n('Condition', children=[n('feature', text='S2EP1')])]),
            n('Button', {'caption': K + '4_BTN', 'command': 'endtalk'})]),
        n('ButtonSet', {'id': 'ferry_colhen_select'}, children=[
            n('Button', {'caption': K + '5_BTN', 'command': 'ferry_wait'}), n('Button', {'caption': K + '6_BTN', 'command': 'ferry_move'})])])


def commands(root):
    return {nsa.attr(c, 'command'): c for c in root[3] if c[0] == 'Talk'}


def sets(root):
    return {nsa.attr(c, 'id'): [(nsa.attr(b, 'caption')[len(K):], nsa.attr(b, 'command')) for b in c[3]] for c in root[3] if c[0] == 'ButtonSet'}


class FerryTest(unittest.TestCase):
    def test_boarding_asks_for_the_destination_and_malina_keeps_its_branch(self):
        source = ferry()
        before = copy.deepcopy(source)
        out = nsa.ferry_colhen(source)
        self.assertEqual(source, before)  # the tree read from the XML is not changed in place
        self.assertEqual(sets(out)['ferry_colhen_default'][0], ('1_BTN', 'ferry_destination'))
        self.assertEqual(out[3][4][3][0][3], before[3][4][3][0][3])  # the S2EP1 condition of the button stays
        self.assertEqual(sets(out)['ferry_colhen_destination'], [('BERBE_MALINA_BTN', 'geton_ferry'), ('BERBE_BERBHE_BTN', 'geton_ferry_berbe'),
                                                                 ('BERBE_CANCEL_BTN', 'endtalk')])
        self.assertEqual(sets(out)['ferry_berbe_select'], [('5_BTN', 'ferry_wait_berbe'), ('6_BTN', 'ferry_move_berbe'), ('4_BTN', 'endtalk')])
        for command in ('geton_ferry', 'ferry_wait', 'ferry_move'):
            self.assertEqual(commands(out)[command], commands(before)[command])

    def test_the_berbhe_branch_ends_in_its_own_client_command(self):
        out = nsa.ferry_colhen(ferry())
        for command, frequency, first in (('ferry_wait_berbe', '300', K + 'TALK_FERRY_COLHEN_8'), ('ferry_move_berbe', '3', K + 'BERBE_4')):
            branch = commands(out)[command]
            flat = list(nsa.walk(branch))
            self.assertEqual([e[2] for e in flat if e[0] == 'exe_console'], ['cc_enter_berbe_from_colhen'])
            self.assertEqual(next(e[2] for e in flat if e[0] == 'talk'), first)
            timer = next(e for e in flat if e[0] == 'Timer')
            self.assertEqual((nsa.attr(timer, 'telepathy'), nsa.attr(timer, 'frequency')), (K + 'BERBE_3', frequency))
            self.assertTrue(all(nsa.attr(e, 'id').endswith('_berbe') for e in flat if e[0] != 'Talk' and nsa.attr(e, 'id')))
        self.assertEqual([nsa.attr(e, 'arg2') for e in nsa.walk(commands(out)['ferry_move_berbe']) if e[0] == 'take_item'], ['2000'])
        self.assertEqual([e[2] for e in nsa.walk(commands(out)['ferry_destination']) if e[0] in ('talk', 'button_set')],
                         [K + 'BERBE_1', 'ferry_colhen_destination'])

    def test_unexpected_scripts_are_refused(self):
        with self.assertRaises(nsa.AdditionError):
            nsa.ferry_colhen(nsa.ferry_colhen(ferry()))
        broken = ferry()
        broken[3] = [c for c in broken[3] if nsa.attr(c, 'command') != 'ferry_move']
        with self.assertRaises(nsa.AdditionError):
            nsa.ferry_colhen(broken)

    def test_apply_changes_the_ferryman_only_and_follows_the_marker(self):
        other = n('DefaultPhase', children=[n('Talk', {'id': 'MOIRA', 'location': 'morvan.pub', 'command': 'greeting'})])
        defaults = [{'path': 'Default\\Default_Moira', 'tree': other}, {'path': 'Default\\Default_Ferry_Colhen', 'tree': ferry()}]
        self.assertEqual(nsa.apply(defaults), ['Default\\Default_Ferry_Colhen', nsa.TELEPORT_PATH]
                         + [nsa.berbhe_path(npc) for npc in nsa.BERBHE_NPCS])
        self.assertEqual(len(defaults), 3 + len(nsa.BERBHE_NPCS))
        self.assertIs(defaults[0]['tree'], other)
        self.assertIn('geton_ferry_berbe', commands(defaults[1]['tree']))
        self.assertEqual((defaults[2]['feature'], defaults[2]['path']), ('', 'Default\\Default_Teleport_Berbe'))
        untouched = [{'path': 'x', 'tree': other}]
        self.assertEqual(nsa.apply(untouched), [])
        self.assertEqual(len(untouched), 1)
        with self.assertRaises(nsa.AdditionError):  # the travel NPC is added once
            nsa.apply([{'path': 'f', 'tree': ferry()}, {'path': 't', 'tree': nsa.teleport_berbe()}])
        marker = Path(tempfile.mkdtemp()) / 'berbhe-town'
        self.assertFalse(nsa.active(marker))
        marker.write_bytes(b'')
        self.assertTrue(nsa.active(marker))


def seller(npc, set_id, command):
    return n('DefaultPhase', children=[
        n('Talk', {'id': npc, 'location': 'town.shop', 'command': 'greeting'}),
        n('Talk', {'id': npc, 'location': 'town.shop', 'command': command}),
        n('ButtonSet', {'id': set_id}, children=[n('Button', {'caption': 'A', 'command': command}), n('Button', {'caption': 'B', 'command': 'endtalk'})])])


class EqualSellerTest(unittest.TestCase):
    def test_the_seal_sellers_get_the_shop_of_ein_lacher_after_their_own(self):
        for npc, (set_id, after, caption, line) in nsa.EQUAL_SELLERS.items():
            root = seller(npc, set_id, after)
            out = nsa.equal_seller(root, npc)
            self.assertEqual(list(commands(root)), ['greeting', after])  # the argument stays
            self.assertEqual(list(commands(out)), ['greeting', after, 'trade_equalquest'])
            talk = out[3][2]
            self.assertEqual(dict(talk[1])['location'], 'town.shop')
            self.assertEqual([(c[0], c[2]) for c in talk[3][0][3]],
                             [('talk', line), ('open_shop', 'MINISHOP_EQUALQUEST_Shop'), ('button_set', 'endtalk')])
            buttons = out[3][3][3]
            self.assertEqual([dict(b[1])['command'] for b in buttons], [after, 'trade_equalquest', 'endtalk'])
            self.assertEqual((dict(buttons[1][1])['caption'], buttons[1][3]),
                             (caption, [n('Condition', children=[n('feature', text='EqualQuest')])]))
            for wrong in (out, seller(npc, 'another_set', after), seller(npc, set_id, 'another')):  # added once
                with self.assertRaises(nsa.AdditionError):
                    nsa.equal_seller(wrong, npc)

    def test_apply_reaches_both_sellers(self):
        defaults = [{'path': 'Default\\Default_Ferry_Colhen', 'tree': ferry()}] + [
            {'path': npc, 'tree': seller(npc, *nsa.EQUAL_SELLERS[npc][:2])} for npc in ('STAMPSHOP', 'MINISHOP')]
        changed = nsa.apply(defaults)
        self.assertTrue({'STAMPSHOP', 'MINISHOP'} <= set(changed))
        self.assertTrue(all('trade_equalquest' in commands(d['tree']) for d in defaults[1:3]))


class TeleportTest(unittest.TestCase):
    T = nsa.TELEPORT_KEY

    def test_the_travel_npc_of_berbhe_goes_back_to_colhen(self):
        root = nsa.teleport_berbe()
        talks = [c for c in root[3] if c[0] == 'Talk']
        self.assertEqual({(nsa.attr(t, 'id'), nsa.attr(t, 'location')) for t in talks}, {('TELEPORT_BERBE', 'berbe.totown')})
        self.assertEqual([nsa.attr(t, 'command') for t in talks], ['greeting', 'regreeting', 'take_item_fail', 'smalltalk', 'goto_colhen',
                                                                  'teleport_wait', 'teleport_move'])
        buttons = {nsa.attr(c, 'id'): [(nsa.attr(b, 'caption')[len(self.T):], nsa.attr(b, 'command')) for b in c[3]]
                   for c in root[3] if c[0] == 'ButtonSet'}
        self.assertEqual(buttons, {'teleport_berbe_default': [('1_BTN', 'goto_colhen'), ('2_BTN', 'endtalk')],
                                   'teleport_berbe_select': [('3_BTN', 'teleport_wait'), ('4_BTN', 'teleport_move'), ('5_BTN', 'endtalk')]})
        named = {nsa.attr(t, 'command') for t in talks} | {'endtalk'}
        self.assertTrue(all(command in named for rows in buttons.values() for _, command in rows))
        for command, frequency, gold in (('teleport_wait', '300', []), ('teleport_move', '3', ['2000'])):
            flat = list(nsa.walk(next(t for t in talks if nsa.attr(t, 'command') == command)))
            self.assertEqual([e[2] for e in flat if e[0] == 'exe_console'], ['cc_enter_colhen_from_morvan'])
            timer = next(e for e in flat if e[0] == 'Timer')
            self.assertEqual((nsa.attr(timer, 'telepathy'), nsa.attr(timer, 'frequency')), (self.T + 'TALK_TELEPORT_BERBE_11', frequency))
            self.assertEqual([nsa.attr(e, 'arg2') for e in flat if e[0] == 'take_item'], gold)
            # the gold is taken before the trip, as the ferryman does
            order = [e[0] for e in next(e for e in nsa.walk(timer) if e[0] == 'Do')[3]]
            self.assertEqual(order, (['take_item'] if gold else []) + ['exe_console', 'button_set'])

    def test_every_line_is_a_key_of_the_na(self):
        keys = {e[2] for e in nsa.walk(nsa.teleport_berbe()) if e[0] == 'talk'}
        keys |= {v for e in nsa.walk(nsa.teleport_berbe()) for k, v in e[1] if k in ('caption', 'telepathy')}
        self.assertTrue(all(k.startswith(self.T) for k in keys))
        self.assertEqual(len(keys), 17)


class BerbheNpcTest(unittest.TestCase):
    def test_every_npc_has_the_talks_the_server_asks_for_in_its_building(self):
        ids, sets = set(), set()
        for npc, spec in nsa.BERBHE_NPCS.items():
            root = nsa.berbhe_npc(npc)
            talks = [c for c in root[3] if c[0] == 'Talk']
            self.assertEqual({(nsa.attr(t, 'id'), nsa.attr(t, 'location')) for t in talks}, {(npc, spec['location'])})
            named = {nsa.attr(t, 'command') for t in talks}
            self.assertLessEqual({'greeting', 'regreeting', 'take_item_fail', 'give_item_fail', 'smalltalk'}, named)
            root_sets = [nsa.attr(c, 'id') for c in root[3] if c[0] == 'ButtonSet']
            self.assertIn(f'{npc.lower()}_default', root_sets)
            # every command a button or a line names is a talk of the script, the story list or the end
            for element in nsa.walk(root):
                command = nsa.attr(element, 'command') if element[0] == 'Button' else None
                if command:
                    self.assertIn(command, named | {'select_story', 'endtalk'})
                if element[0] == 'button_set':
                    self.assertIn(element[2], set(root_sets) | {'endtalk'})
            self.assertTrue(all(k.startswith(f'HEROES_STORYLINE_DEFAULT_{npc}_XML_') for k in nsa.script_keys(root)))
            # ids are unique across the scripts (the server refuses a repeated root button set or command id)
            own = set(root_sets) | {nsa.attr(e, 'id') for e in nsa.walk(root) if e[0] in ('ask_repair', 'do_repair')}
            self.assertFalse(ids & own)
            ids |= own
            sets |= set(root_sets)
        self.assertEqual({spec['location'] for spec in nsa.BERBHE_NPCS.values()},
                         {'berbe.bs', 'berbe.inn', 'berbe.store', 'berbe.bell', 'berbe.temple', 'berbe.squad'})

    def test_the_forge_sells_and_repairs_and_the_shops_are_the_chosen_ones(self):
        shops = {npc: [e[2] for e in nsa.walk(nsa.berbhe_npc(npc)) if e[0] == 'open_shop'] for npc in nsa.BERBHE_NPCS}
        self.assertEqual({k: v for k, v in shops.items() if v},
                         {'JORNIN': ['TUREN_SHOP'], 'CAITHLEANN': ['EMMA_ADV_SHOP'], 'ROMU': ['ARTHYEN_SHOP'],
                          # the empty town's forge, inn and store sell the same
                          'BERBHE_BLACKSMITH': ['TUREN_SHOP'], 'BERBHE_INN': ['EMMA_ADV_SHOP'], 'BERBHE_STORE': ['ARTHYEN_SHOP']})
        flat = list(nsa.walk(nsa.berbhe_npc('JORNIN')))
        self.assertEqual([nsa.attr(e, 'id') for e in flat if e[0] in ('ask_repair', 'do_repair')],
                         ['ASK_REPAIR_jornin', 'DO_REPAIR_jornin'])
        self.assertEqual([e[2] for e in flat if e[0] == 'exe_console'], ['max_durability_repair'])
        self.assertIn('do_repair_fail', [nsa.attr(e, 'command') for e in flat if e[0] == 'Talk'])
        empty = list(nsa.walk(nsa.berbhe_npc('BERBHE_BLACKSMITH')))
        self.assertIn('do_repair', [e[0] for e in empty])
        self.assertNotIn('exe_console', [e[0] for e in empty])  # nobody there restores the durability

    def test_the_strange_eye_answers_inside_the_battle(self):
        blank = n('DefaultPhase', children=[n('Talk', {'id': 'BLANK', 'location': 'dev', 'command': 'greeting'}),
                                            n('ButtonSet', {'id': 'blank_default'})])
        defaults = [{'path': nsa.EYE_PATH, 'tree': blank}, {'path': 'f', 'tree': ferry()}]
        self.assertEqual(nsa.apply(defaults)[-1], nsa.EYE_PATH)
        tree = defaults[0]['tree']
        self.assertEqual({nsa.attr(t, 'location') for t in tree[3] if t[0] == 'Talk'}, {'dev', 'colhen.3_16_sample'})
        self.assertEqual([nsa.attr(t, 'id') for t in tree[3] if t[0] == 'ButtonSet'], ['blank_default', 'blank_eye_default'])
        self.assertIn('select_story', [nsa.attr(e, 'command') for e in nsa.walk(tree) if e[0] == 'Button'])
        self.assertEqual({e[2] for e in nsa.walk(tree) if e[0] == 'button_set'}, {'blank_eye_default', 'endtalk'})


if __name__ == '__main__':
    unittest.main()
