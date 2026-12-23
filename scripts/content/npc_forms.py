"""What the NPCs say to somebody transformed (NA, `S3EX01`: the interlude between EP6 and EP7 is played as Ceara).

`StoryLineInfo.RPStatus` of the NA names the form a storyline is played in; while the form is on, only those storylines
can be talked about, and every NPC answers with another default script (`HEROES_STORYLINE_CEARA_DEFAULT_<NPC>_XML_*`,
texts only: the scripts were server data). They are written here in the shape of the 1.69's own (npc_script_additions):
greeting, again, item missing, chest full, chitchat. The NPCs of travel, shops and crafting keep their normal script,
which the NA's texts repeat with the same services.
"""
from __future__ import annotations

import npc_script_additions as additions

KEY = 'HEROES_STORYLINE_{form}_DEFAULT_{npc}_XML_'
# form -> the status effect that puts it on (StatusEffectGroupInfo, stage_additions.json)
FORMS = {'CEARA': 'npc_roleplay_ceara01'}
# `1 4-6 7@AHIR` one line or another (`@`: another NPC says it, as in the key); `6+7`: one after the other.
# greeting | again | the item is missing | the chest is full | chitchat (empty: no such button)
LINES = {'CEARA': {
    'AHIR': '1 2 | 1 2 | 3 | 9 | 4 5 6+7@ESYLLT+8 10', 'AIDAN': '1 2 | 3 4 | 5 | 6 | 7-10', 'AILIE': '1 2 | 3 | 5 | 6 | 7 8',
    'ANNEST': '1 2 | 5 | 3 | 4 | 6-9', 'ARTHYEN': '1 | 2 | 4 | 3 |', 'BARAX': '1 2 | 3 4 | 2 | 5 | 6-8',
    'BEAUTYCAT': '1 2 | 3 | 4 | 5 |', 'BEAUTYCAT_MORVAN': '1 2 | 3 6 | 5 | 4 |', 'BEAUTYCAT_ROCHEST': '1 2 | 3 5 7 | 6 | 4 |',
    'BEGGAR': '1 2 | 2 | 3 | 4 |', 'BITHEK': '1 2 | 5 | 3 | 4 |', 'BLAWIN': '1 2 | 3 4 | 6 | 5 | 7 8',
    'BRYN': '1 2 | 5 6 | 3 | 4 | 7 8', 'CARYL': '1 2 | 3 | 5 | 4 |', 'CLODAGH': '1 2 | 3 4 | 5 | 6 | 7-10',
    'DIANANN': '1-3 | 4 | 5 | 6 | 7 8+9@BLANK 10 11', 'DOLORES': '1 2 | 5 | 4 | 3 |', 'EMMA': '1 | 1 | 2 | 3 |',
    'ERNMASS': '1-3 | 8 | 5 | 4 | 6 7 9-11', 'ESYLLT': '1 2 13 | 12 | 3 | 11 | 4 5 6+7@AHIR+8+9@AHIR+10', 'FAILINIS': '1 2 | 5 6 | 3 | 4 |',
    'FENELLA': '1 2 | 5 | 4 | 3 |', 'FERGHUS': '1 2 | 6 7 | 5 | 4 | 8 9', 'GERENS1': '1 2 | 5 | 4 | 3 | 6-8',
    'GILLESPIE': '1 2 | 3 4 | 6 | 5 |', 'JARLATH': '1 2 | 3-5 | 6 | 7 |', 'JOE': '1 2 5 | 6 | 3 | 4 |',
    'KIRSTIE': '1 2 | 3 4 | 8 | 7 | 5 6', 'KIRUNGA': '1 2 | 3 4 | 6 | 5 |', 'LAURA': '1 2 | 5 | 3 | 4 | 6-8',
    'LAURYS': '1-4 | 5-7 | 10 | 9 | 8 11-16', 'MACHINA': '1@BLANK | 1@BLANK | 3 | 2 | 4-15',
    'MARREC': '1 2 | 5 6 | 4 | 3 | 7-9', 'MEER_HUMAN': '1 2 7 | 6 | | | 3-5', 'MEVE': '1 2 8 | 5 6 | 3 | 4 | 7',
    'MOIRA': '1 2 | 5 6 | 3 | 4 |', 'MORVANINN': '1 2 | 3 4 | 6 | 5 | 7', 'MORVAN_SOLDIER': '1 2 | 7 8 | 3 | 4 | 5 6',
    'MUSICIAN': '1 2 | 2 | 3 | 4 |', 'NIEVE': '1 2 | 3 | 5 | 4 | 6 7', 'RAZIIKUM_S3': '1 2 | 7 | 3 | 6 | 4 5',
    'REMU': '1@BLANK 2@BLANK | 2@BLANK | 4 | 3 | 5-12', 'RESHAU': '1@BLANK | 1@BLANK | 3 | 2 | 4-15', 'RONAUN': '1 2 | 3 4 | 6 | 5 | 7-14',
    'RUDEREK_ROCHEST': '1 | 3 9 | 4 | 6 |', 'SHALOTTE': '1 2 | 6 8 | 3 | 7 |', 'SOLDIER_PORT': '2 | 5 6 | 3 | 4 | 7-10',
    'SOLDIER_ROCHEST': '1 2 | 4 5 | 3 | 6 | 7-11', 'TRISTAN': '1 2 | 7 | 3 | 6 | 4 5 8', 'TUREN': '1 2 | 6 | 3 | 5 |',
}}


class FormError(ValueError):
    pass


def choices(part: str) -> list[list[tuple[int, str | None]]]:
    """`1 3-4 5+6@AHIR` -> the talks one of which is said, each a list of (number, who says it when not the NPC)."""
    out: list[list[tuple[int, str | None]]] = []
    for word in part.split():
        if '+' not in word and '-' in word:
            first, last = word.split('-')
            out += [[(n, None)] for n in range(int(first), int(last) + 1)]
            continue
        said = [one.partition('@') for one in word.split('+')]
        out.append([(int(number), who or None) for number, _, who in said])
    return out


def script(form: str, npc: str, location: str) -> list:
    """The default script of an NPC for that form."""
    node = additions.node
    parts = [choices(part) for part in LINES[form][npc].split('|')]
    if len(parts) != 5 or not parts[0] or not parts[1]:
        raise FormError(f'{form} {npc}: {LINES[form][npc]!r}')
    greeting, again, lack, full, chat = parts
    key = KEY.format(form=form, npc=npc)
    own = f'{form.lower()}_{npc.lower()}_default'

    def said(options: list) -> list:
        talks = []
        for option in options:
            line: list = []
            speaker = npc
            for number, who in option:
                if (who or npc) != speaker:
                    speaker = who or npc
                    line.append(node('change_npc', text=speaker))
                line.append(node('talk', text=f'{key}TALK_{npc}_{number}' + (f'_{who}' if who else '')))
            if speaker != npc:
                line.append(node('change_npc', text=npc))
            talks.append(line[0] if len(line) == 1 else node('Do', children=line))
        return node('DoRandom', children=talks)

    def talk(command: str, options: list, then: str) -> list:
        return node('Talk', {'id': npc, 'location': location, 'command': command},
                    children=[node('Do', children=[said(options), node('button_set', text=then)])])

    buttons = [('select_story', '1_BTN')] + ([('smalltalk', '2_BTN')] if chat else []) + [('endtalk', '3_BTN' if chat else '2_BTN')]
    talks = [talk('greeting', greeting, own), talk('regreeting', again, own)]
    talks += [talk(command, options, then) for command, options, then in (
        ('take_item_fail', lack, 'endtalk'), ('give_item_fail', full, 'endtalk'), ('smalltalk', chat, own)) if options]
    return node('DefaultPhase', children=talks + [node('ButtonSet', {'id': own}, children=[
        node('Button', {'caption': key + caption, 'command': command}) for command, caption in buttons])])


def text_keys(form: str) -> set[str]:
    return {k for npc in LINES[form] for k in additions.script_keys(script(form, npc, 'dev'))}


def defaults(present: list[dict]) -> list[dict]:
    """The scripts of every form, where the content's own script of each NPC is (an NPC it lacks is left out)."""
    places: dict[str, str] = {}
    for entry in present:
        for talk in entry['tree'][3]:
            if talk[0] == 'Talk':
                places.setdefault(additions.attr(talk, 'id') or '', additions.attr(talk, 'location') or '')
    return [{'feature': '', 'path': f'Form\\{form}_{npc.title()}', 'form': form, 'tree': script(form, npc, places[npc])}
            for form, npcs in LINES.items() for npc in npcs if places.get(npc)]
