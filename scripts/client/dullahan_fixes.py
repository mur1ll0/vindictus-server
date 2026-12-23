"""Dullahan raid on the substitute class (N95, operator report 2026-12-22): the soul bomb of the plates.

Read from the NA files (map 3_23, scripts/npc_variations.txt, the model's _dullahan_attack_motion.txt, texts):

- `dullahan_threat_ice` (start of the ice phase, 70 % HP) enables `trig_head_break`; ten seconds later the map
  turns on four plates, `trig_bomb1..4` (`trigger_givesubweapon`, item `spiritbomb`, one each, back ten seconds
  after use). HEROES_ITEM_DESC_SPIRITBOMB: "You can split Dullahan's soul again. Use it by throwing it at
  Dullahan's head." The hits are counted by the native class (CNPC_Dullahan, COND_DULLAHAN_SPIRIT_BATTLE_START),
  which plays `dullahan_ghost_escape` (shield off, mode `mode_attack_low`), brings `npc_ghost general` for 80
  seconds and then plays `dullahan_ghost_fusion` (shield back, mode `mode_attack_ice`).
- The 1.69 has neither the item nor a weapon for it: the client maps sub weapons by class prefix, so the plate
  played its sound and gave nothing. A `sticky_bomb*` item is a bomb it knows, and 27 weak points of its own
  bosses (npc_golem ahglan...) already break by `action_filter "sticky_bomb"` in the generic NPC code.

So the plates give ITEM (item_additions.json, the NA's name and icon) and the split is written with what every
1.69 NPC runs: a second weak point only ITEM reduces, whose break plays `dullahan_ghost_escape`; modes that
follow that sequence; the summon event with the variation's own `summon_zacco` (npc_ghost general, one alive).
The weak points only break outside the "no down" mode, which three ice sequences left on for good.
While he is split the plates are off (a rule of ours: bombs in stock would play the split over and over) and
come back with the fusion; the NA's `mode_attack_set_03` turned them on there instead.
Native and not here: the {0}/{1} hit counter and its message (one bomb splits him), the spirit battle camera,
the shield create/remove effects and the link between the ghost and the sword.
"""
from __future__ import annotations

import bsp_entities
import kv_merge
from eochaid_fixes import (VARIATIONS, FixError, _blocks, _line_span, _newline, _one, apply_edits, end_without_no_down,
                           insert_lines, trigger_events)

MAP = 'maps/3_23/3_23.bsp'
MOTION = 'models/monster/dullahan/_dullahan_attack_motion.txt'
NA_ITEM = 'spiritbomb'
ITEM = 'sticky_bomb_dullahan'
ICON = 'scaleform/item_icon/spirit_bomb.tga'
ESCAPE, FUSION = 'dullahan_ghost_escape', 'dullahan_ghost_fusion'
SPLIT_MODE, FUSION_MODE = 'mode_attack_low', 'mode_ghost_fusion'
# the ghost comes 3.5 s into the split and leaves by its own `ghost_fusion` after 80 s
SPLIT_SECONDS = 85
SUMMON_FRAME = 210
SPLIT_SET = 'mode_attack_set_03'  # first action of the split mode, again every 30 s
PLATES = ('trig_bomb1', 'trig_bomb2', 'trig_bomb3', 'trig_bomb4')
HEAD_BREAK = 'AE_ENABLE_TRIGGER\ttrig_head_break'  # the map's switch of the plates, first in dullahan_threat_ice
ICE_SEQUENCES = ('dullahan_threat_ice', 'dullahan_sword_change', 'mode_attack_set_02')
# The NA asks for the head; the neck's neighbours are a tolerance of ours, the bomb sticks where it lands.
MEMBERS = ('head', 'spine2', 'r_upperarm', 'l_upperarm')
WEAK_POINT = '''"weak_point_1"
{
	"points"
	{
		"Soul"
		{
			"members"
			{
%s
			}
			"gauge"
			{
				"1"	"10"
				"2"	"20"
				"3"	"30"
				"4"	"40"
			}
			"restoration_rate"	"0"
		}
	}
	"num_flinches_to_break"	"9999"
	"flinch_duration"	"0"
	"flinch_sequence"	"%s"
	"action_filter"	"%s"
	"drop_item"	"0"
	"ignore_force_flinch"	"1"
}''' % ('\n'.join(f'\t\t\t\t"{i}"\t"{m}"' for i, m in enumerate(MEMBERS)), ESCAPE, ITEM)
MODE = f'''"{FUSION_MODE}"
{{
	"weight"	"0"
	"exit_conditions"
	{{
		"do_action"	"{FUSION}"
	}}
	"exit_mode"	"mode_attack_ice"
	"ai"
	{{
		"ai_action"	"{FUSION} 1"
		"ai_move"	"run 220 350 1"
	}}
}}'''
ENTER = f'''"enter_conditions"
{{
	"do_action"	"{ESCAPE}"
}}'''


def variations(data: bytes) -> bytes | None:
    """npc_dullahan's main `general` variation: the soul weak point, the split mode entered by its sequence and
    left by time, and the fusion mode. None when already so."""
    root = kv_merge.parse(data)
    top = _blocks(root, 'npc_variations')
    dullahan = _one(top[0] if top else root, 'npc_dullahan')
    general = [g for g in _blocks(dullahan, 'general') if _blocks(g, 'weak_point_0')]
    if len(general) != 1:
        raise FixError('npc_dullahan has no single general variation with weak_point_0.')
    general = general[0]
    done = [bool(_blocks(general, key)) for key in ('weak_point_1', FUSION_MODE)]
    if all(done):
        return None
    if any(done):
        raise FixError('npc_dullahan already has a weak_point_1 or a fusion mode.')
    split = _one(general, SPLIT_MODE)
    leave = _one(split, 'exit_conditions')
    conditions = [(c.key.lower(), c.value) for c in leave.children]
    target = [c for c in split.children if not c.block and c.key.lower() == 'exit_mode']
    if conditions != [('value', 'hp_percentage less 30')] or [c.value for c in target] != ['mode_attack_low_health']:
        raise FixError(f'Unexpected {SPLIT_MODE} exit: {conditions}.')
    if _blocks(split, 'enter_conditions'):
        raise FixError(f'{SPLIT_MODE} already has enter conditions.')
    zacco = [(c.value or '') for c in _one(_one(general, 'summon_zacco'), 'zacco').children if c.key.lower() == 'type']
    if zacco != ['npc_ghost general']:
        raise FixError(f'Unexpected summon_zacco of npc_dullahan: {zacco}.')
    return apply_edits(data, [
        insert_lines(data, leave.start, ENTER),
        (leave.children[0].start, leave.children[0].end, f'"lasted_over"\t"{SPLIT_MODE} {SPLIT_SECONDS}"'.encode()),
        (target[0].start, target[0].end, f'"exit_mode"\t"{FUSION_MODE}"'.encode()),
        insert_lines(data, _one(general, 'mode_attack_last_lv1').start, MODE),
        insert_lines(data, _one(general, 'summon_zacco').start, WEAK_POINT),
    ])


def motion(data: bytes) -> bytes | None:
    """The split summons the ghost and turns the plates off, the fusion does the reverse; the ice sequences end
    outside the "no down" mode. None when already so."""
    root = kv_merge.parse(data)
    edits = [e for name in ICE_SEQUENCES for e in end_without_no_down(data, _one(root, name), '$endframe')]
    for name, frame, event in ((ESCAPE, SUMMON_FRAME, 'AE_NPC_SUMMON_ZACCO\t-1 1 200 0'),
                               (FUSION, 1, 'AE_NPC_KILL_ALL_SUMMONED_ZACCO')):
        sequence = _one(root, name)
        if any(not c.block and (c.value or '').split()[:1] == event.split()[:1] for c in sequence.children):
            continue
        at = _line_span(data, sequence.close, sequence.close)[0]
        edits.append((at, at, f'\t"{frame}"\t"{event}"'.encode() + _newline(data, sequence.start)))
    split = _one(root, SPLIT_SET)
    on = [e for c in split.children if c.block for e in c.children if e.value == HEAD_BREAK]
    edits += [(e.start, e.end, f'"event"\t"AE_DISABLE_TRIGGER\t{PLATES[0]}"'.encode()) for e in on]
    edits += trigger_events(data, split, '1', 'AE_DISABLE_TRIGGER', PLATES[1:] if on else PLATES)
    edits += trigger_events(data, _one(root, FUSION), '1', 'AE_ENABLE_TRIGGER', PLATES)
    return apply_edits(data, edits) if edits else None


def soul_bomb_map(data: bytes) -> bytes | None:
    """3_23 with the plates giving ITEM. None when they already do."""
    return bsp_entities.with_sub_weapon(data, NA_ITEM, ITEM)
