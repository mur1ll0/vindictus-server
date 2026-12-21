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
        self.assertEqual(nsa.apply(defaults), ['Default\\Default_Ferry_Colhen'])
        self.assertIs(defaults[0]['tree'], other)
        self.assertIn('geton_ferry_berbe', commands(defaults[1]['tree']))
        self.assertEqual(nsa.apply([{'path': 'x', 'tree': other}]), [])
        marker = Path(tempfile.mkdtemp()) / 'berbhe-town'
        self.assertFalse(nsa.active(marker))
        marker.write_bytes(b'')
        self.assertTrue(nsa.active(marker))


if __name__ == '__main__':
    unittest.main()
