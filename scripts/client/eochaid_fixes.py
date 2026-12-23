"""Eochaid raid on the substitute class (N95, operator reports 2026-12-21 and 2026-12-22): four 1.69 files
rewritten inside their own packs by the stage layer (apply_lab_content_additions.STAGE_FIXES).

The 1.69 ships the Eochaid's files (scripts/npc_variations.txt block `npc_eochaid`, the model's
_eochaid_attack_motion.txt) but not his class: N95-2 spawns him on CNPC_NormalMonster
(patch_npc_entities.py), which runs the modes and actions of the variation and ignores the events it does
not know. Measured on the 1.69 and NA files:

- Infection. `mode_attack` leaves below 80 % HP for `mode_change_lv1`, whose only action is
  `eochaid_pm_change_lv1` (the infection animation). The 1.69 block leaves that mode only below 30 % HP; the
  native class leaves it at once through the animation event `AE_EOCHAID_FORCE_AI_MODE mode_pm_lv1` (frame
  0 of eochaid_pm_change_lv1), unknown to the 1.69 DLLs. On the substitute class he played the animation
  over and over from 80 % to 30 % without attacking. The NA's own variation leaves `mode_change_lv1` by
  `"do_action" "eochaid_pm_change_lv1 1"`, and the 1.69's next mode (`mode_change_lv2`) already leaves by
  `"do_action" "eochaid_pm_change_lv2"` (which worked in the operator's run at 30 %): the fix gives
  `mode_change_lv1` the same exit. `mode_pm_lv1` also lost, in the NA, its `enter_conditions` (the climb
  actions only the native class does); the fix removes them too.
- Chain hooks. The map 3_19 has the supply boxes (`trigger_givesubweapon` trigger_givehook1/2, item
  `hookshot_eochaid_normal`, three per touch, started disabled; trigger_givehook3 is the climb's). The 1.69
  model script enables 1/2 only in `eochaid_pm_change_lv2` (30 %), while the infection's own message
  (HEROES_MESSAGE_EOCHAID_CHANGE_LV1: "The Infected Creature can be pulled out using the Chain Hook.")
  comes with `eochaid_pm_change_lv1`. The fix enables both boxes there too (the same two event lines).
- The hook itself. A bound hook hands the hit to the boss (server.dll, CWeaponHookshot 0x4086d450: vtable slot
  0x6b4); only CNPC_Glasgavelen, CNPC_Lavasat and CNPC_Zecallion fill it, CNPC_NormalMonster's is empty, so no
  hook could ever pull the parasite out. The 1.69 has the same mechanic without a class: the handcuffs of
  npc_ancient_glasgavelen (map 3_11) are weak points of `action_filter "javelin_piercing_catacomb"`, broken by
  spears from a supply box in the generic NPC code. The fix copies it: the two boxes give that spear, the
  parasite's weak point takes it, the break plays `eochaid_pm_weak_broken_end` and `mode_attack_lv1` (the NA's
  next mode, forced there by AE_EOCHAID_FORCE_AI_MODE) starts from that sequence. `weak_point_1` repeats the
  first for the infections after the first one, without its drop. The weak points only break outside the "no
  down" mode, which the infection sequences left on (the NA hook passes through by AE_HOOKSHOT_IGNORE_SUPERARMOR).
  The boxes go off when he gets up (a rule of ours: spears in stock would knock him down over and over) and come
  back with the next infection.
What the native class adds and is not here (N95-8): the climb and the hanging (TASK_EOCHAID_CLIMB_*), the
parasite coming off as a prop (AE_WEAKPOINT_EVENT), the riders, the sky ballistas
(AE_EOCHAID_*_ENV_BALISTA_*), the infected skin (AE_CL_TEXTURE_TRANSITION).
"""
from __future__ import annotations

import re

import bsp_entities
import kv_merge

VARIATIONS = 'scripts/npc_variations.txt'
MOTION = 'models/monster/eochaid/_eochaid_attack_motion.txt'
CHANGE_LV1 = 'eochaid_pm_change_lv1'
HOOK_TRIGGERS = ('trigger_givehook1', 'trigger_givehook2')
COMMON_MOTION = 'models/monster/eochaid/_eochaid_common_motion.txt'
MAP = 'maps/3_19/3_19.bsp'
MAP_HARD = 'maps/3_19_ex/3_19_ex.bsp'  # the NA's, staged (stage_na_content.py)
HOOK = 'hookshot_eochaid_normal'
SPEAR = 'javelin_piercing_catacomb'
BROKEN = 'eochaid_pm_weak_broken_end'
INFECTION_SEQUENCES = (CHANGE_LV1, 'eochaid_pm_change_lv2', 'eochaid_set_pm_mode')
NO_DOWN_ON, NO_DOWN_OFF = b'AE_NPC_ENABLE_SUPER_ARMOR_NO_DOWN_MODE', b'AE_NPC_DISABLE_SUPER_ARMOR_NO_DOWN_MODE'
HOOK_COMMENT = b'// lab N95: the supply boxes with the infection (HEROES_MESSAGE_EOCHAID_CHANGE_LV1)'


class FixError(ValueError):
    pass


def _blocks(node: kv_merge.Node, key: str) -> list[kv_merge.Node]:
    return [c for c in node.children if c.block and c.key.lower() == key.lower()]


def _one(node: kv_merge.Node, key: str) -> kv_merge.Node:
    found = _blocks(node, key)
    if len(found) != 1:
        raise FixError(f'Expected one "{key}" block, found {len(found)}.')
    return found[0]


def _newline(data: bytes, at: int) -> bytes:
    end = data.find(b'\n', at)
    return b'\r\n' if end > 0 and data[end - 1:end] == b'\r' else b'\n'


def _line_span(data: bytes, start: int, end: int) -> tuple[int, int]:
    """From the start of the line holding `start` to past the line break after `end`."""
    first = data.rfind(b'\n', 0, start) + 1
    last = data.find(b'\n', end)
    return first, len(data) if last < 0 else last + 1


def apply_edits(data: bytes, edits: list[tuple[int, int, bytes]]) -> bytes:
    """The file with each (start, end, text) replaced; the offsets are the original file's."""
    out = bytearray(data)
    for start, end, text in sorted(edits, reverse=True):
        out[start:end] = text
    return bytes(out)


def insert_lines(data: bytes, at: int, text: str) -> tuple[int, int, bytes]:
    """The edit that puts `text` before the line holding `at`, with that line's indentation and line break."""
    first = data.rfind(b'\n', 0, at) + 1
    indent, nl = re.match(rb'[ \t]*', data[first:]).group(0), _newline(data, at)
    return first, first, b''.join(indent + line.encode('latin-1') + nl for line in text.split('\n'))


def end_without_no_down(data: bytes, sequence: kv_merge.Node, frame: str) -> list[tuple[int, int, bytes]]:
    """The edits that make an animation leave the "no down" mode at `frame` ($endframe...): its own event there
    turned from enable to disable, or a new event block. Nothing when it already leaves it."""
    events = [(c.key, e) for c in sequence.children if c.block for e in c.children
              if e.key.lower() == 'event' and (e.value or '').encode('latin-1') in (NO_DOWN_ON, NO_DOWN_OFF)]
    at_end = [e for key, e in events if key == frame]
    if at_end:
        return [(e.start, e.end, data[e.start:e.end].replace(NO_DOWN_ON, NO_DOWN_OFF)) for e in at_end
                if (e.value or '').encode('latin-1') == NO_DOWN_ON]
    nl = _newline(data, sequence.start)
    at = data.rfind(b'\n', 0, sequence.close) + 1
    return [(at, at, nl.join((b'\t"' + frame.encode() + b'"', b'\t{', b'\t\t"event"\t"' + NO_DOWN_OFF + b'"',
                              b'\t\t"is_finally"\t"1"', b'\t}', b'')))]


def trigger_events(data: bytes, sequence: kv_merge.Node, frame: str, event: str,
                   names: tuple[str, ...]) -> list[tuple[int, int, bytes]]:
    """The edits that add `event` (AE_ENABLE_TRIGGER, AE_DISABLE_TRIGGER) for each map trigger at `frame`, also
    when the animation is cut short; the ones the sequence already has are left out."""
    have = {(e.value or '').split()[-1] for c in sequence.children if c.block for e in c.children
            if (e.value or '').startswith(event)}
    nl, at = _newline(data, sequence.start), data.rfind(b'\n', 0, sequence.close) + 1
    text = b''.join(nl.join((f'\t"{frame}"'.encode(), b'\t{', f'\t\t"event"\t"{event}\t{name}"'.encode(),
                             b'\t\t"is_finally"\t"1"', b'\t}', b'')) for name in names if name not in have)
    return [(at, at, text)] if text else []


def _scalar(node: kv_merge.Node, key: str) -> kv_merge.Node:
    found = [c for c in node.children if not c.block and c.key.lower() == key]
    if len(found) != 1:
        raise FixError(f'Expected one "{key}" in "{node.key}", found {len(found)}.')
    return found[0]


def _weak_point_edits(data: bytes, general: kv_merge.Node) -> list[tuple[int, int, bytes]]:
    """The spear instead of the hook on the parasite's weak point, and the weak point of the later infections."""
    first = _one(general, 'weak_point_0')
    values = {key: _scalar(first, key) for key in ('action_filter', 'flinch_sequence', 'num_flinches_to_break', 'drop_item')}
    again = _blocks(general, 'weak_point_1')
    if (values['action_filter'].value, values['flinch_sequence'].value) == (SPEAR, BROKEN) and again:
        return []
    if [values[k].value or '' for k in values] != ['hookshot', '', '1', '1'] or again:
        raise FixError('Unexpected weak points of npc_eochaid general.')
    changes = {'action_filter': SPEAR, 'flinch_sequence': BROKEN}
    edits = [(values[k].start, values[k].end, f'"{k}"\t"{v}"'.encode()) for k, v in changes.items()]
    start, end = _line_span(data, first.start, first.end)
    changes.update(num_flinches_to_break='9999', drop_item='0')
    copy = apply_edits(data[start:end], [(values[k].start - start, values[k].end - start, f'"{k}"\t"{v}"'.encode())
                                         for k, v in changes.items()])
    copy = copy.replace(b'"weak_point_0"', b'"weak_point_1"', 1)
    order = insert_lines(data, values['drop_item'].start, '"pre_break_conditions"\t"0"')[2]
    at = copy.rfind(b'\n', 0, copy.index(b'"drop_item"')) + 1
    edits.append((end, end, copy[:at] + order + copy[at:]))
    return edits


def supply_map(data: bytes) -> bytes | None:
    """3_19 (and the hard 3_19_ex) with the two supply boxes giving SPEAR. None when they already do."""
    return bsp_entities.with_sub_weapon(data, HOOK, SPEAR, HOOK_TRIGGERS)


def variations(data: bytes) -> bytes | None:
    """npc_eochaid's main `general` variation: mode_change_lv1 exits after its action, mode_pm_lv1 without
    the climb's enter conditions, the parasite's weak points broken by the spear and followed by
    mode_attack_lv1. None when already so."""
    root = kv_merge.parse(data)
    top = _blocks(root, 'npc_variations')
    eochaid = _one(top[0] if top else root, 'npc_eochaid')
    general = [g for g in _blocks(eochaid, 'general') if _blocks(g, 'mode_change_lv1')]
    if len(general) != 1:
        raise FixError('npc_eochaid has no single general variation with mode_change_lv1.')
    change = _one(_one(general[0], 'mode_change_lv1'), 'exit_conditions')
    pm = _one(general[0], 'mode_pm_lv1')
    edits: list[tuple[int, int, bytes]] = []
    conditions = [c for c in change.children if not c.block]
    exits = [(c.key.lower(), (c.value or '').split()) for c in conditions]
    if exits != [('do_action', [CHANGE_LV1])]:
        if exits != [('value', ['hp_percentage', 'less', '30'])]:
            raise FixError(f'Unexpected mode_change_lv1 exit conditions: {exits}.')
        edits.append((conditions[0].start, conditions[0].end, f'"do_action"\t"{CHANGE_LV1}"'.encode()))
    for enter in _blocks(pm, 'enter_conditions'):
        actions = sorted((c.key.lower(), c.value) for c in enter.children)
        if actions != [('do_action', 'eochaid_pm_climb_end'), ('do_action', 'eochaid_pm_climb_end_01')]:
            raise FixError(f'Unexpected mode_pm_lv1 enter conditions: {actions}.')
        edits.append((*_line_span(data, enter.start, enter.end), b''))
    edits += _weak_point_edits(data, general[0])
    freed = _one(general[0], 'mode_attack_lv1')
    if not _blocks(freed, 'enter_conditions'):
        edits.append(insert_lines(data, _one(freed, 'exit_conditions').start,
                                  f'"enter_conditions"\n{{\n\t"do_action"\t"{BROKEN}"\n}}'))
    return apply_edits(data, edits) if edits else None


def motion(data: bytes) -> bytes | None:
    """eochaid_pm_change_lv1 enables the two supply boxes, as eochaid_pm_change_lv2 does, and the infection
    sequences end outside the "no down" mode. None when already so."""
    root = kv_merge.parse(data)
    sequence = _one(root, CHANGE_LV1)
    lv2 = _one(root, 'eochaid_pm_change_lv2')
    enabled = {(c.value or '').split()[-1] for c in lv2.children
               if not c.block and (c.value or '').startswith('AE_ENABLE_TRIGGER')}
    if not set(HOOK_TRIGGERS) <= enabled:
        raise FixError('eochaid_pm_change_lv2 no longer enables the supply boxes.')
    have = {(c.value or '').split()[-1] for c in sequence.children
            if not c.block and (c.value or '').startswith('AE_ENABLE_TRIGGER')}
    missing = [t for t in HOOK_TRIGGERS if t not in have]
    edits = [e for name in INFECTION_SEQUENCES for e in end_without_no_down(data, _one(root, name), '$endframe-1')]
    if missing:
        nl = _newline(data, sequence.start)
        at = data.rfind(b'\n', 0, sequence.close) + 1
        edits.append((at, at, b'\t' + HOOK_COMMENT + nl
                      + b''.join(b'\t"1"\t"AE_ENABLE_TRIGGER\t' + t.encode() + b'"' + nl for t in missing)))
    return apply_edits(data, edits) if edits else None


def common_motion(data: bytes) -> bytes | None:
    """The end of the fall after the parasite comes off turns the supply boxes off. None when already so."""
    edits = trigger_events(data, _one(kv_merge.parse(data), BROKEN), '$endframe-1', 'AE_DISABLE_TRIGGER', HOOK_TRIGGERS)
    return apply_edits(data, edits) if edits else None
