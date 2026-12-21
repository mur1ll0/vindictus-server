"""Eochaid raid on the substitute class (N95, operator report 2026-12-21): two 1.69 files rewritten inside
their own packs by the stage layer (apply_lab_content_additions.STAGE_FIXES).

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
What the native class adds and is not here (N95-8): the climb and the hanging (TASK_EOCHAID_CLIMB_*), the
weak point break reaction (SCHED_EOCHAID_WEAKPOINT_BREAK), the riders, the sky ballistas
(AE_EOCHAID_*_ENV_BALISTA_*), the infected skin (AE_CL_TEXTURE_TRANSITION).
"""
from __future__ import annotations

import kv_merge

VARIATIONS = 'scripts/npc_variations.txt'
MOTION = 'models/monster/eochaid/_eochaid_attack_motion.txt'
CHANGE_LV1 = 'eochaid_pm_change_lv1'
HOOK_TRIGGERS = ('trigger_givehook1', 'trigger_givehook2')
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


def variations(data: bytes) -> bytes | None:
    """npc_eochaid's main `general` variation: mode_change_lv1 exits after its action, mode_pm_lv1 without
    the climb's enter conditions. None when already so."""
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
    if not edits:
        return None
    out = bytearray(data)
    for start, end, text in sorted(edits, reverse=True):
        out[start:end] = text
    return bytes(out)


def motion(data: bytes) -> bytes | None:
    """eochaid_pm_change_lv1 enables the two chain hook supply boxes, as eochaid_pm_change_lv2 does. None
    when it already does."""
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
    if not missing:
        return None
    nl = _newline(data, sequence.start)
    at = data.rfind(b'\n', 0, sequence.close) + 1
    lines = b'\t' + HOOK_COMMENT + nl + b''.join(b'\t"1"\t"AE_ENABLE_TRIGGER\t' + t.encode() + b'"' + nl for t in missing)
    return data[:at] + lines + data[at:]
