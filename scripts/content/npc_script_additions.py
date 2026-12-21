"""Laboratory changes to default NPC scripts, written here and applied over the tree read from the 1.69
server's XML (export_npc_scripts.tree: [name, [[attr, value], ...], text, [children], tail]). The original XML
stays as it is; nothing of it is copied into the repository.

BB-2 (docs/future/na-content/02-berbhe-cidade-e-historia.md): the Colhen ferryman offers Malina or Berbhe, as
the NA one does. "Board Boat" asks for the destination; Malina continues into the 1.69 branch (`geton_ferry`);
Berbhe has the same two ways of leaving (the free boat after the wait, or 2000 gold to go now) and ends in the
client command `cc_enter_berbe_from_colhen` (scripts/client/patch_town_routing.py). The lines are the NA's,
under keys of our own (scripts/client/stage_na_content.py, `lab-berbhe-town`), because the NA renumbered the
ferryman's keys.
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


def apply(defaults: list[dict]) -> list[str]:
    """Changes the default scripts in place; returns the paths changed."""
    found = [entry for entry in defaults if is_ferry(entry['tree'])]
    if len(found) > 1:
        raise AdditionError(f'{len(found)} default scripts are the Colhen ferryman.')
    for entry in found:  # none in a content without the ferryman (a test package)
        entry['tree'] = ferry_colhen(entry['tree'])
    return [entry['path'] for entry in found]
