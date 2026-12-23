import unittest

import npc_forms as nf
import npc_script_additions as nsa


def found(tree, name):
    return [e for e in nsa.walk(tree) if e[0] == name]


class FormTest(unittest.TestCase):
    def test_the_lines_said_by_another_npc_and_several_in_a_row(self):
        self.assertEqual(nf.choices('1 3-4 6+7@AHIR'), [[(1, None)], [(3, None)], [(4, None)], [(6, None), (7, 'AHIR')]])
        tree = nf.script('CEARA', 'AHIR', 'morvan.guild')
        chat = next(t for t in found(tree, 'Talk') if nsa.attr(t, 'command') == 'smalltalk')
        said = [e[2] for e in nsa.walk(chat) if e[0] in ('talk', 'change_npc')]
        at = said.index('HEROES_STORYLINE_CEARA_DEFAULT_AHIR_XML_TALK_AHIR_7_ESYLLT')
        self.assertEqual((said[at - 1], said[at + 1]), ('ESYLLT', 'AHIR'))

    def test_who_has_no_small_talk_has_two_buttons(self):
        for npc, commands in (('TUREN', ['select_story', 'endtalk']), ('AHIR', ['select_story', 'smalltalk', 'endtalk'])):
            self.assertEqual([nsa.attr(b, 'command') for b in found(nf.script('CEARA', npc, 'x'), 'Button')], commands)

    def test_every_npc_builds_and_only_those_with_a_place_are_exported(self):
        for form, npcs in nf.LINES.items():
            for npc in npcs:
                self.assertTrue(found(nf.script(form, npc, 'x'), 'talk'))
        own = {'feature': '', 'path': 'a', 'tree': nf.script('CEARA', 'BRYN', 'colhen.magic')}
        self.assertEqual([(d['form'], d['path']) for d in nf.defaults([own])], [('CEARA', 'Form\\CEARA_Bryn')])


if __name__ == '__main__':
    unittest.main()
