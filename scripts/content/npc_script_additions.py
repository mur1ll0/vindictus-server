"""Laboratory changes to default NPC scripts, written here and applied over the tree read from the 1.69
server's XML (export_npc_scripts.tree: [name, [[attr, value], ...], text, [children], tail]). The original XML
stays as it is; nothing of it is copied into the repository.

BB-2 (docs/future/na-content/02-berbhe-cidade-e-historia.md): the Colhen ferryman offers Malina or Berbhe, as
the NA one does. "Board Boat" asks for the destination; Malina continues into the 1.69 branch (`geton_ferry`);
Berbhe has the same two ways of leaving (the free boat after the wait, or 2000 gold to go now) and ends in the
client command `cc_enter_berbe_from_colhen` (scripts/client/patch_town_routing.py). The lines are the NA's,
under keys of our own (scripts/client/stage_na_content.py, `lab-berbhe-town`), because the NA renumbered the
ferryman's keys.

The way back is Berbhe's own travel NPC, TELEPORT_BERBE in the building `berbe.totown` (the map's trigger
`trig_totown` opens it; the NA's scripts/npc_talk_menu.txt places the NPC there). The 1.69 has no script for it:
the one here is written from the NA's lines (`HEROES_STORYLINE_DEFAULT_TELEPORT_BERBE_XML_*`, keys as in the NA)
after the ferryman's shape, and ends in `cc_enter_colhen_from_morvan`, the return trip of the shared town state.

BB-3, first cut: the other NPCs the NA places in Berbhe's buildings (scripts/npc_talk_menu.txt, `default_location
berbe.*`) get a default script written from their NA lines (`HEROES_STORYLINE_DEFAULT_<NPC>_XML_*`) after the
shape of the 1.69's Malina NPCs: greeting, second greeting, chitchat, the two item failures, Story and End.
Which line is which is not in the client: it is read from the lines (BERBHE_NPCS). The shops are a choice of
ours, since the NA's shop scripts were server data: the forge sells and repairs as Malina's (TUREN_SHOP), the
general store sells as Rocheste's (ARTHYEN_SHOP) and the inn's Traveler's Shop is Malina's adventure shop
(EMMA_ADV_SHOP). The NA shows Ruderek, Ceara, Meer, Brynn and Ronaun in Berbhe by story progress; here they
are there from the start, until the Berbhe story exists (BB-4). The Redeemers NPC (BERBHE_SQUAD, N95-11) only tells
its storylines: the NA's other two buttons, the departure and the shop of the Redeemers, open a mode the 1.69 has not.

N95-12: the two seal sellers, STAMPSHOP in Colhen and MINISHOP in Rocheste, have the shop of Ein Lacher, as in the NA:
its caption and its line (`..._11_BTN`, `..._23_BTN`) are in the 1.69's text file already, with nothing that uses them.
"""
from __future__ import annotations
import copy
from pathlib import Path

# The Berbhe town trail is on in the laboratory while this marker exists (next to the N95 stage marker).
MARKER = Path(__file__).resolve().parents[2] / '.cache/private-content/stage-imports/berbhe-town'


def active(marker: Path | None = None) -> bool:
    return (MARKER if marker is None else marker).is_file()

KEY = 'HEROES_STORYLINE_DEFAULT_FERRY_COLHEN_XML_'
NPC, LOCATION = 'FERRY_COLHEN', 't01_ferry'
MORVAN_COMMAND, BERBE_COMMAND = 'cc_enter_morvan_from_colhen', 'cc_enter_berbe_from_colhen'


class AdditionError(ValueError):
    pass


def node(name: str, attrs: dict | None = None, text: str = '', children: list | None = None) -> list:
    return [name, [[k, v] for k, v in (attrs or {}).items()], text, children or [], '']


def attr(element: list, name: str) -> str | None:
    return next((v for k, v in element[1] if k == name), None)


def set_attr(element: list, name: str, value: str) -> None:
    for pair in element[1]:
        if pair[0] == name:
            pair[1] = value
            return
    element[1].append([name, value])


def walk(element: list):
    yield element
    for child in element[3]:
        yield from walk(child)


def talk(root: list, command: str) -> list:
    found = [c for c in root[3] if c[0] == 'Talk' and attr(c, 'id') == NPC and attr(c, 'command') == command]
    if len(found) != 1:
        raise AdditionError(f'The ferryman has {len(found)} talks {command}.')
    return found[0]


def is_ferry(root: list) -> bool:
    return any(c[0] == 'Talk' and attr(c, 'id') == NPC and attr(c, 'location') == LOCATION for c in root[3])


def berbe_branch(source: list, command: str, first_talk: str | None) -> list:
    """A copy of a Malina departure talk (ferry_wait, ferry_move) for Berbhe: the other client command, the
    countdown line of the Berbhe boat and ids of its own."""
    out = copy.deepcopy(source)
    set_attr(out, 'command', command)
    seen = 0
    for element in walk(out):
        for pair in element[1]:
            if pair[0] == 'id' and element[0] != 'Talk':
                pair[1] += '_berbe'
            if pair[0] == 'telepathy':
                pair[1] = KEY + 'BERBE_3'
        if element[0] == 'exe_console':
            if element[2] != MORVAN_COMMAND:
                raise AdditionError(f'Unexpected console command in the ferryman script: {element[2]}')
            element[2] = BERBE_COMMAND
            seen += 1
    if seen != 1:
        raise AdditionError(f'The ferryman talk {attr(source, "command")} has {seen} travel commands.')
    if first_talk:
        first = next((e for e in walk(out) if e[0] == 'talk'), None)
        if first is None:
            raise AdditionError('The ferryman talk has no line.')
        first[2] = first_talk
    return out


def ferry_colhen(root: list) -> list:
    """The ferryman's script with the destination step and the Berbhe branch."""
    out = copy.deepcopy(root)
    if any(e[0] == 'exe_console' and e[2] == BERBE_COMMAND for e in walk(out)):
        raise AdditionError('The ferryman script already goes to Berbhe.')
    boards = [b for s in out[3] if s[0] == 'ButtonSet' and attr(s, 'id') == 'ferry_colhen_default'
              for b in s[3] if b[0] == 'Button' and attr(b, 'command') == 'geton_ferry']
    if len(boards) != 1:
        raise AdditionError(f'The ferryman has {len(boards)} boarding buttons.')
    set_attr(boards[0], 'command', 'ferry_destination')
    talks = {'id': NPC, 'location': LOCATION}
    out[3] += [
        node('Talk', {**talks, 'command': 'ferry_destination'}, children=[node('Do', children=[
            node('talk', text=KEY + 'BERBE_1'), node('button_set', text='ferry_colhen_destination')])]),
        node('Talk', {**talks, 'command': 'geton_ferry_berbe'}, children=[node('Do', children=[
            node('talk', text=KEY + 'BERBE_2'), node('button_set', text='ferry_berbe_select')])]),
        berbe_branch(talk(out, 'ferry_wait'), 'ferry_wait_berbe', None),
        berbe_branch(talk(out, 'ferry_move'), 'ferry_move_berbe', KEY + 'BERBE_4'),
        node('ButtonSet', {'id': 'ferry_colhen_destination'}, children=[
            node('Button', {'caption': KEY + 'BERBE_MALINA_BTN', 'command': 'geton_ferry'}),
            node('Button', {'caption': KEY + 'BERBE_BERBHE_BTN', 'command': 'geton_ferry_berbe'}),
            node('Button', {'caption': KEY + 'BERBE_CANCEL_BTN', 'command': 'endtalk'})]),
        node('ButtonSet', {'id': 'ferry_berbe_select'}, children=[
            node('Button', {'caption': KEY + '5_BTN', 'command': 'ferry_wait_berbe'}),
            node('Button', {'caption': KEY + '6_BTN', 'command': 'ferry_move_berbe'}),
            node('Button', {'caption': KEY + '4_BTN', 'command': 'endtalk'})]),
    ]
    return out


TELEPORT_KEY = 'HEROES_STORYLINE_DEFAULT_TELEPORT_BERBE_XML_'
TELEPORT_NPC, TELEPORT_LOCATION = 'TELEPORT_BERBE', 'berbe.totown'
TELEPORT_PATH = 'Default\\Default_Teleport_Berbe'
COLHEN_COMMAND = 'cc_enter_colhen_from_morvan'


def teleport_berbe() -> list:
    """The default script of Berbhe's travel NPC: to Colhen by the free trip after the wait or for 2000 gold now."""
    key = lambda name: TELEPORT_KEY + name
    line = lambda number: node('talk', text=key(f'TALK_{TELEPORT_NPC}_{number}'))
    talk = lambda command, do: node('Talk', {'id': TELEPORT_NPC, 'location': TELEPORT_LOCATION, 'command': command},
                                    children=[node('Do', children=do)])
    default = node('button_set', text='teleport_berbe_default')

    def departure(number: int, frequency: str, first: list) -> list:
        return node('ButtonSet', {'id': f'teleport_berbe_wait0{number}'}, children=[
            node('Button', {'caption': key(f'TALK_{TELEPORT_NPC}_9_BTN')}, children=[node('Do', children=[
                line(10), node('button_set', text='endtalk')])]),
            node('Timer', {'telepathy': key(f'TALK_{TELEPORT_NPC}_11'), 'frequency': frequency}, children=[node('Do', children=first + [
                node('exe_console', text=COLHEN_COMMAND), node('button_set', text='endtalk')])])])

    return node('DefaultPhase', children=[
        talk('greeting', [line(1), default]),
        talk('regreeting', [line(3), default]),
        talk('take_item_fail', [line(2), node('button_set', text='endtalk')]),
        talk('smalltalk', [node('DoRandom', children=[line(5), line(6), line(7)]), default]),
        talk('goto_colhen', [line(4), node('button_set', text='teleport_berbe_select')]),
        talk('teleport_wait', [line(8), departure(1, '300', [])]),
        talk('teleport_move', [line(12), departure(2, '3', [
            node('take_item', {'id': 'teleport_berbe_gold01', 'arg1': 'gold', 'arg2': '2000'})])]),
        node('ButtonSet', {'id': 'teleport_berbe_default'}, children=[
            node('Button', {'caption': key('1_BTN'), 'command': 'goto_colhen'}),
            node('Button', {'caption': key('2_BTN'), 'command': 'endtalk'})]),
        node('ButtonSet', {'id': 'teleport_berbe_select'}, children=[
            node('Button', {'caption': key('3_BTN'), 'command': 'teleport_wait'}),
            node('Button', {'caption': key('4_BTN'), 'command': 'teleport_move'}),
            node('Button', {'caption': key('5_BTN'), 'command': 'endtalk'})]),
    ])


# NPC -> building, lines by role (numbers of TALK_<NPC>_<n>) and buttons in the NA's order: (caption key,
# action). Actions: story, chat, end, ('shop', shop id, lines said on opening) and repair.
BERBHE_NPCS = {
    'JORNIN': {'location': 'berbe.bs', 'greeting': (1, 16), 'regreeting': (14, 17), 'take_fail': (5,), 'give_fail': (4,),
               'chat': (6, 7, 8, 9, 10, 11, 12, 13, 15, 18, 19),
               'buttons': (('4_BTN', ('shop', 'TUREN_SHOP', (21,))), ('5_BTN', 'repair'), ('6_BTN', 'story'),
                           ('7_BTN', 'chat'), ('TALK_JORNIN_26_BTN', 'end')),
               'repair': {'fail': 3, 'ask': 'TALK_JORNIN_ASK_REPAIR_1', 'all': 'TALK_JORNIN_22_BTN', 'done': 23,
                          'restore': 'TALK_JORNIN_24_BTN', 'restore_ask': 25, 'restore_do': '1_BTN',
                          'restore_talk': '2', 'restore_done': '3', 'end': 'TALK_JORNIN_26_BTN'}},
    'MACHINA': {'location': 'berbe.bs', 'greeting': (1, 2), 'regreeting': (3,), 'take_fail': (5,), 'give_fail': (4,),
                'chat': (6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16),
                'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'CAITHLEANN': {'location': 'berbe.inn', 'greeting': (1, 3, 4), 'regreeting': (2, 18), 'take_fail': (8,), 'give_fail': (5,),
                   'chat': (9, 10, 11, 12, 13, 14, 15, 16, 17, 19, 20, 22, 23),
                   'buttons': (('1_BTN', 'story'), ('2_BTN', ('shop', 'EMMA_ADV_SHOP', (6, 7))), ('3_BTN', 'chat'),
                               ('4_BTN', 'end'))},
    'ROMU': {'location': 'berbe.store', 'greeting': (1, 2), 'regreeting': (1,), 'take_fail': (5,), 'give_fail': (3,),
             'chat': (6, 7, 8, 9, 10, 11, 12, 13, 14),
             'buttons': (('1_BTN', 'story'), ('2_BTN', ('shop', 'ARTHYEN_SHOP', (4,))), ('3_BTN', 'chat'), ('4_BTN', 'end'))},
    'REMU': {'location': 'berbe.store', 'greeting': (1, 3), 'regreeting': (2,), 'take_fail': (5,), 'give_fail': (4,),
             'chat': (6, 7, 8, 9, 10, 11, 12, 13),
             'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'BERBE_BELL': {'location': 'berbe.bell', 'greeting': (1, 2), 'regreeting': (3,), 'take_fail': (5,), 'give_fail': (4,),
                   'chat': (6,), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'RUDEREK_BERBE': {'location': 'berbe.inn', 'greeting': (1, 2), 'regreeting': (8, 9), 'take_fail': (11,), 'give_fail': (13,),
                      'chat': (6, 7, 15, 16, 17, 18, 19),
                      'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'CEARA_BERBE': {'location': 'berbe.store', 'greeting': (1, 2), 'regreeting': (5,), 'take_fail': (3,), 'give_fail': (4,),
                    'chat': (6, 7), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'MEER_BERBE': {'location': 'berbe.bs', 'greeting': (1, 2), 'regreeting': (2,), 'take_fail': (4,), 'give_fail': (5,),
                   'chat': (3,), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'BRYN_BERBE': {'location': 'berbe.bs', 'greeting': (1,), 'regreeting': (2,), 'take_fail': (3,), 'give_fail': (4,),
                   'chat': (5, 6, 7), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    # the story's (BB-5): Lechaud's temple, Gertrude at the store, the Pontiff's Court magician in the temple
    'RESHAU': {'location': 'berbe.temple', 'greeting': (3, 4), 'regreeting': (3,), 'take_fail': (6,), 'give_fail': (5,),
               'chat': (7, 8, 9, 10, 11, 12, 16, 17), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'GERTRUD': {'location': 'berbe.store', 'greeting': (1, 2), 'regreeting': (3,), 'take_fail': (5,), 'give_fail': (4,),
                'chat': (7, 8, 10, 13, 14), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'ENOK': {'location': 'berbe.temple', 'greeting': (1, 2), 'regreeting': (11,), 'take_fail': (4,), 'give_fail': (5,),
             'chat': (6, 7, 8, 9), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'RONAUN_BERBE': {'location': 'berbe.inn', 'greeting': (1, 2), 'regreeting': (2,), 'take_fail': (3,), 'give_fail': (4,),
                     'chat': (6,), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    # The empty town (story_lines.PRESENCE): each building answers for itself until its people show up, and the forge,
    # the inn and the store still sell. Lechaud at the store, after he leaves the temple (EP7).
    'BERBHE_BLACKSMITH': {'location': 'berbe.bs', 'greeting': (1,), 'regreeting': (2,), 'take_fail': (2,), 'give_fail': (2,),
                          'chat': (3, 4),
                          'buttons': (('1_BTN', ('shop', 'TUREN_SHOP', (6,))), ('2_BTN', 'repair'), ('3_BTN', 'story'),
                                      ('4_BTN', 'chat'), ('TALK_BERBHE_BLACKSMITH_10_BTN', 'end')),
                          'repair': {'fail': 5, 'ask': 'TALK_BERBHE_BLACKSMITH_ASK_REPAIR_1', 'all': 'TALK_BERBHE_BLACKSMITH_8_BTN',
                                     'done': 9, 'end': 'TALK_BERBHE_BLACKSMITH_10_BTN'}},
    'BERBHE_INN': {'location': 'berbe.inn', 'greeting': (1,), 'regreeting': (2,), 'take_fail': (2,), 'give_fail': (2,),
                   'chat': (3, 4, 5, 6),
                   'buttons': (('1_BTN', 'story'), ('2_BTN', ('shop', 'EMMA_ADV_SHOP', (7,))), ('3_BTN', 'chat'),
                               ('4_BTN', 'end'))},
    'BERBHE_STORE': {'location': 'berbe.store', 'greeting': (1,), 'regreeting': (2,), 'take_fail': (2,), 'give_fail': (2,),
                     'chat': (3,), 'buttons': (('1_BTN', 'story'), ('2_BTN', ('shop', 'ARTHYEN_SHOP', (4,))), ('3_BTN', 'chat'),
                                               ('4_BTN', 'end'))},
    'BERBHE_TEMPLE': {'location': 'berbe.temple', 'greeting': (1,), 'regreeting': (2,), 'take_fail': (2,), 'give_fail': (2,),
                      'chat': (3, 4, 5), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    'RESHAU_STORE': {'location': 'berbe.store', 'greeting': (1, 2), 'regreeting': (2,), 'take_fail': (4,), 'give_fail': (3,),
                     'chat': (5, 6, 7, 8), 'buttons': (('1_BTN', 'story'), ('2_BTN', 'chat'), ('3_BTN', 'end'))},
    # The figure at the rift of the square. The NA's buttons are the Redeemers' departure and shop, and the end; the
    # story's is ours (stage_na_content.py, `text_as`), and the lines about the items of that mode are left out.
    'BERBHE_SQUAD': {'location': 'berbe.squad', 'greeting': (5,), 'regreeting': (2, 3), 'take_fail': (5,), 'give_fail': (11,),
                     'chat': (5,), 'buttons': (('STORY_BTN', 'story'), ('3_BTN', 'end'))},
}

# The strange eye of Lochlann Plains (EP5): the map 3_16 opens the building `colhen.3_16_sample` where the ground shines
# (its own trigger, on in the story's second battle: stage_additions.json, sector 60521), as the 1.69's crypts do
# (`morvan.13a_captain`). The sample itself comes from S3E05_S01_Bryn_Support (story_lines.py).
EYE_NPC, EYE_LOCATION, EYE_PATH, EYE_SET = 'BLANK', 'colhen.3_16_sample', 'Default\\Default_Blank', 'blank_eye_default'
EYE = {'location': EYE_LOCATION, 'greeting': (4,), 'regreeting': (5,), 'take_fail': (2,), 'give_fail': (3,), 'chat': (1,),
       'buttons': (('1_BTN', 'story'), ('2_BTN', 'end'))}


def berbhe_path(npc: str) -> str:
    return 'Default\\Default_' + npc.title()


def berbhe_npc(npc: str, spec: dict | None = None) -> list:
    """The default script of one of Berbhe's NPCs (BERBHE_NPCS), in the shape of the 1.69's Malina NPCs."""
    spec = BERBHE_NPCS[npc] if spec is None else spec
    low = npc.lower()
    key = lambda name: f'HEROES_STORYLINE_DEFAULT_{npc}_XML_{name}'
    line = lambda number: node('talk', text=key(f'TALK_{npc}_{number}'))
    lines = lambda numbers: node('DoRandom', children=[line(n) for n in numbers])
    default = lambda: node('button_set', text=f'{low}_default')
    end = lambda: node('button_set', text='endtalk')
    talk = lambda command, do: node('Talk', {'id': npc, 'location': spec['location'], 'command': command},
                                    children=[node('Do', children=do)])
    talks = [talk('greeting', [lines(spec['greeting']), default()]),
             talk('regreeting', [lines(spec['regreeting']), default()]),
             talk('take_item_fail', [lines(spec['take_fail']), end()]),
             talk('give_item_fail', [lines(spec['give_fail']), end()]),
             talk('smalltalk', [lines(spec['chat']), default()])]
    sets, buttons = [], []
    for caption, action in spec['buttons']:
        if action == 'story':
            buttons.append(node('Button', {'caption': key(caption), 'command': 'select_story'}))
        elif action == 'chat':
            buttons.append(node('Button', {'caption': key(caption), 'command': 'smalltalk'}))
        elif action == 'end':
            buttons.append(node('Button', {'caption': key(caption), 'command': 'endtalk'}))
        elif action == 'repair':
            repair = spec['repair']
            restore = [node('Button', {'caption': key(repair['restore'])}, children=[
                node('Condition', children=[node('feature', text='MaxDurabilityRepair')]),
                node('Do', children=[line(repair['restore_ask']), node('button_set', text=f'{low}_durepair')])])
            ] if 'restore' in repair else []
            talks.append(talk('do_repair_fail', [lines((repair['fail'],)), end()]))
            buttons.append(node('Button', {'caption': key(caption)}, children=[node('Do', children=[
                node('open', text='inventory'),
                node('ask_repair', {'id': f'ASK_REPAIR_{low}', 'arg1': key(repair['ask'])}),
                node('set_repair_mode'),
                node('ButtonSet', children=[
                    node('Button', {'caption': key(repair['all'])}, children=[node('Do', children=[
                        node('do_repair', {'id': f'DO_REPAIR_{low}'}), line(repair['done']), default()])]),
                    *restore,
                    node('Button', {'caption': key(repair['end']), 'command': 'endtalk'})])])]))
            if restore:
                sets.append(node('ButtonSet', {'id': f'{low}_durepair'}, children=[
                    node('Button', {'caption': key(repair['restore_do'])}, children=[
                        node('Do', children=[node('talk', text=key(repair['restore_talk'])),
                                             node('exe_console', text='max_durability_repair')]),
                        node('DoRandom', children=[node('talk', text=key(repair['restore_done']))]),
                        default()]),
                    node('Button', {'caption': key(repair['end']), 'command': 'endtalk'})]))
        else:
            _, shop, said = action
            command = f'trade_{low}'
            talks.append(talk(command, [lines(said), node('open_shop', text=shop), default()]))
            buttons.append(node('Button', {'caption': key(caption), 'command': command}))
    return node('DefaultPhase', children=talks + [node('ButtonSet', {'id': f'{low}_default'}, children=buttons)] + sets)


def script_keys(tree: list) -> set[str]:
    """Text keys a script names (lines, captions, the repair question, timers)."""
    out = set()
    for element in walk(tree):
        if element[0] == 'talk' and element[2]:
            out.add(element[2])
        for name, value in element[1]:
            if name in ('caption', 'telepathy', 'arg1') and value.startswith('HEROES_'):
                out.add(value)
    return out


def eye() -> list:
    """The eye's talks and button set. The 1.69's BLANK script has one group of talks per place (`dev`,
    `morvan.13d_comes`) and its own `blank_default`, which leaves a crypt of Malina: this place gets another set."""
    def renamed(element: list) -> list:
        name, attributes, text, children, *rest = element
        own = lambda value: EYE_SET if value == 'blank_default' else value  # noqa: E731
        return [name, [[k, own(v)] for k, v in attributes], own(text), [renamed(c) for c in children], *rest]
    return renamed(berbhe_npc(EYE_NPC, EYE))[3]


# The seal sellers of the Ein Lacher shop: NPC -> (button set, button it comes after, caption, what the NPC says).
EQUAL_SHOP, EQUAL_COMMAND = 'MINISHOP_EQUALQUEST_Shop', 'trade_equalquest'
EQUAL_SELLERS = {
    'STAMPSHOP': ('stampshop_default', 'trade_stampshop', 'HEROES_STORYLINE_DEFAULT_STAMPSHOP_XML_11_BTN',
                  'HEROES_STORYLINE_DEFAULT_STAMPSHOP_XML_TALK_STAMPSHOP_32'),
    'MINISHOP': ('minishop_default', 'trade_minishop', 'HEROES_STORYLINE_DEFAULT_MINISHOP_XML_23_BTN',
                 'HEROES_STORYLINE_DEFAULT_MINISHOP_XML_TALK_MINISHOP_26'),
}


def equal_seller(root: list, npc: str) -> list:
    """The seller's default script with the Ein Lacher shop: a button after its own shop and the talk that opens it."""
    set_id, after, caption, line = EQUAL_SELLERS[npc]
    root = copy.deepcopy(root)
    talks = [c for c in root[3] if c[0] == 'Talk' and attr(c, 'id') == npc]
    sets = [c for c in root[3] if c[0] == 'ButtonSet' and attr(c, 'id') == set_id]
    at = [i for s in sets for i, b in enumerate(s[3]) if attr(b, 'command') == after]
    if not talks or len(sets) != 1 or len(at) != 1 or any(attr(c, 'command') == EQUAL_COMMAND for c in talks):
        raise AdditionError(f'The script of {npc} is not the one of the 1.69.')
    sets[0][3].insert(at[0] + 1, node('Button', {'caption': caption, 'command': EQUAL_COMMAND},
                                      children=[node('Condition', children=[node('feature', text='EqualQuest')])]))
    root[3].insert(root[3].index(talks[-1]) + 1, node('Talk', {'id': npc, 'location': attr(talks[-1], 'location'), 'command': EQUAL_COMMAND}, children=[
        node('Do', children=[node('talk', text=line), node('open_shop', text=EQUAL_SHOP), node('button_set', text='endtalk')])]))
    return root


def apply(defaults: list[dict]) -> list[str]:
    """Changes the default scripts in place (the ferryman, the seal sellers) and adds Berbhe's NPCs; returns their paths.
    A content without the ferryman (a test package) is left as it is."""
    found = [entry for entry in defaults if is_ferry(entry['tree'])]
    if len(found) > 1:
        raise AdditionError(f'{len(found)} default scripts are the Colhen ferryman.')
    if not found:
        return []
    found[0]['tree'] = ferry_colhen(found[0]['tree'])
    present = {attr(c, 'id') for entry in defaults for c in entry['tree'][3] if c[0] == 'Talk'}
    sets = {attr(c, 'id') for entry in defaults for c in entry['tree'][3] if c[0] == 'ButtonSet'}
    added = [(TELEPORT_NPC, TELEPORT_PATH, teleport_berbe())] + [(npc, berbhe_path(npc), berbhe_npc(npc)) for npc in BERBHE_NPCS]
    for npc, path, tree in added:
        if npc in present:
            raise AdditionError(f'The content already has a script for {npc}.')
        clash = sets & {attr(c, 'id') for c in tree[3] if c[0] == 'ButtonSet'}
        if clash:
            raise AdditionError(f'The content already has the button sets {sorted(clash)}.')
        defaults.append({'feature': '', 'path': path, 'tree': tree})
    changed = [found[0]['path']] + [path for _, path, _ in added]
    blank = [entry for entry in defaults if entry['path'] == EYE_PATH]
    if blank:
        if EYE_LOCATION in {attr(c, 'location') for c in blank[0]['tree'][3]}:
            raise AdditionError(f'The content already has a script at {EYE_LOCATION}.')
        blank[0]['tree'] = [*blank[0]['tree'][:3], blank[0]['tree'][3] + eye(), *blank[0]['tree'][4:]]
        changed.append(EYE_PATH)
    for entry in defaults:
        for npc in EQUAL_SELLERS:
            if any(c[0] == 'Talk' and attr(c, 'id') == npc for c in entry['tree'][3]):
                entry['tree'] = equal_seller(entry['tree'], npc)
                changed.append(entry['path'])
    return changed
