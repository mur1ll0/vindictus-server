"""Weapon trails of a weapon script against the 18 slots client.dll keeps per weapon (N95-3, 2026-12-22).

A weapon entity keeps one trail handle per trail and attack point of its script's `TrailData`: N trails, each with
`attack_points` "0 1 2 3 4 5"; range = highest - lowest + 1, cut to SLOTS / N when N x range > SLOTS; the slot is
`range * trail - lowest + point`. The 1.69 has 12 slots and writes them without a bound: the Dullahan's sword (3 x 6)
closed the client. patch_trail_slots.py gives it the NA's 18 and refuses a slot outside the list, so a weapon over
the limit loses trails instead of closing the client. No weapon script of the NA goes over 18; `overflows` is the
check of new content. Everything measured: docs/future/client-trail-slots-study.md.
"""
from __future__ import annotations
import re

from patch_trail_slots import SLOTS

TRAIL_DATA = re.compile(rb'"TrailData"\s*\{')
TRAIL = re.compile(rb'"(\d+)"\s*\{')
POINTS = re.compile(rb'"attack_points"\s+"([^"]*)"')
MODEL = re.compile(rb'"(?:viewmodel|playermodel)"\s+"([^"]+)"')
# classes that show their trails from a dynamic list of their own (0x3882a480, 0x38816640)
OWN_LIST = ('weapon_phantomdagger.txt', 'weapon_dualblade.txt', 'weapon_bladebase.txt')


class TrailError(ValueError):
    pass


def _close(data: bytes, start: int) -> int:
    """Offset just after the brace closing the block whose opening brace ends at `start`."""
    depth, i = 1, start
    while depth:
        nxt = min((p for p in (data.find(b'{', i), data.find(b'}', i)) if p >= 0), default=-1)
        if nxt < 0:
            raise TrailError('Unbalanced braces in a weapon script.')
        depth += 1 if data[nxt:nxt + 1] == b'{' else -1
        i = nxt + 1
    return i


def trail_blocks(data: bytes) -> list[dict]:
    """Every TrailData block: the weapon model named just before it and the attack points of each trail (a trail
    without `attack_points` has point 0, as in the client's parser)."""
    out = []
    for found in TRAIL_DATA.finditer(data):
        end = _close(data, found.end())
        models = MODEL.findall(data[max(0, found.start() - 600):found.start()])
        trails, i = [], found.end()
        while entry := TRAIL.search(data, i, end - 1):
            i = _close(data, entry.end())
            points = POINTS.search(data, entry.end(), i)
            trails.append([int(p) for p in points.group(1).split()] if points else [0])
        out.append({'model': models[-1].decode('latin-1').replace('\\', '/').lower() if models else None,
                    'trails': trails})
    return out


def highest_slot(trails: list[list[int]], slots: int = SLOTS) -> int:
    """The highest slot the client computes for a weapon whose model has every attack point; -1 without points."""
    points = [p for trail in trails for p in trail]
    if not points:
        return -1
    lowest = min(points)
    per_trail = max(points) - lowest + 1
    if len(trails) * per_trail > slots:
        per_trail = slots // len(trails)
    return max(per_trail * index - lowest + p for index, trail in enumerate(trails) for p in trail)


def overflows(data: bytes, slots: int = SLOTS) -> list[dict]:
    """The weapons of a script with a slot outside the list: their last trails would not show."""
    return [{'model': b['model'], 'trails': len(b['trails']), 'highest_slot': highest_slot(b['trails'], slots)}
            for b in trail_blocks(data) if highest_slot(b['trails'], slots) >= slots]
