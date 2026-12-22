"""Weapon trails of NA content within the 12 slots the 1.69 client keeps per weapon (N95-3, 2026-12-22).

A weapon entity of the 1.69 client.dll holds 12 trail handles (+0xdd4), followed by the lowest attack point
(+0xe04) and the points per trail (+0xe08). On creation (0x38828180) it reads the weapon script's `TrailData`:
N trails, each with `attack_points` "0 1 2 3 4 5"; range = highest - lowest + 1, cut to 12 / N when
N x range > 12; then one handle per trail and attack point the model has is written to slot
`range * trail - lowest + point` (0x38827f90) without a bound. Three trails over six points write slot 12, the
lowest attack point itself, and the next slot index is garbage: the client closed with an access violation at
0x38827fd6 when the Dullahan's sword (3 x 6 = 18) was created after his opening scene. The 1.69's own scripts
with more than 12 do not reach that list: the phantom daggers (4 x 6) create their trails in a routine of their own
(0x3882a480, a dynamic vector). The NA client keeps 18 slots with the same unchecked write; what raising the 1.69
to 18 takes is measured in docs/future/client-trail-slots-study.md (2026-12-22).

`limit_trails` drops the last trails of the named weapon models until the trails fit; the animation events that
turn a dropped trail on (`AE_WEAPON_ENABLE_TRAIL_POINT <point> <trail>`) are pointed at a kept one by
`remap_trail_events`. `overflows` lists every weapon of a script over the limit, for the staging report.
"""
from __future__ import annotations
import re

MAX_SLOTS = 12
TRAIL_DATA = re.compile(rb'"TrailData"\s*\{')
TRAIL = re.compile(rb'"(\d+)"\s*\{')
POINTS = re.compile(rb'"attack_points"\s+"([^"]*)"')
MODEL = re.compile(rb'"(?:viewmodel|playermodel)"\s+"([^"]+)"')
EVENT = re.compile(rb'(AE_WEAPON_(?:ENABLE|DISABLE)_TRAIL_POINT[ \t]+\d+[ \t]+)(\d+)')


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
    """Every TrailData block: the weapon model named just before it, its trails (index, start, end offsets of
    the whole `"n" { ... }` entry) and the range of their attack points."""
    out = []
    for found in TRAIL_DATA.finditer(data):
        end = _close(data, found.end())
        models = MODEL.findall(data[max(0, found.start() - 600):found.start()])
        trails, i = [], found.end()
        while True:
            entry = TRAIL.search(data, i, end - 1)
            if not entry:
                break
            stop = _close(data, entry.end())
            trails.append((int(entry.group(1)), entry.start(), stop))
            i = stop
        points = [int(p) for text in POINTS.findall(data[found.end():end]) for p in text.split()]
        out.append({'model': models[-1].decode('latin-1').replace('\\', '/').lower() if models else None,
                    'trails': trails, 'range': max(points) - min(points) + 1 if points else 0})
    return out


def overflows(data: bytes) -> list[dict]:
    return [{'model': b['model'], 'trails': len(b['trails']), 'range': b['range']}
            for b in trail_blocks(data) if len(b['trails']) * b['range'] > MAX_SLOTS]


def limit_trails(data: bytes, models: tuple[str, ...]) -> tuple[bytes, dict[str, list[int]]]:
    """The script with the last trails of the named weapons removed until trails x range fits MAX_SLOTS, and the
    trail indices dropped per model."""
    wanted = {m.replace('\\', '/').lower() for m in models}
    cuts, dropped = [], {}
    for block in trail_blocks(data):
        if block['model'] not in wanted or not block['range']:
            continue
        if block['range'] > MAX_SLOTS:
            raise TrailError(f'{block["model"]}: one trail alone needs {block["range"]} slots.')
        keep = MAX_SLOTS // block['range']
        for index, start, stop in block['trails'][keep:]:
            line = data.rfind(b'\n', 0, start) + 1  # the whole lines of the entry
            after = data.find(b'\n', stop)
            cuts.append((line, len(data) if after < 0 else after + 1))
            dropped.setdefault(block['model'], []).append(index)
    missing = wanted - {b['model'] for b in trail_blocks(data)}
    if missing:
        raise TrailError(f'No TrailData for {sorted(missing)}.')
    for start, stop in sorted(cuts, reverse=True):
        data = data[:start] + data[stop:]
    return data, dropped


def remap_trail_events(data: bytes, trails: dict[int, int]) -> tuple[bytes, int]:
    """Trail events of an animation script with the trail index replaced (dropped trail -> kept trail)."""
    count = 0

    def swap(found: re.Match) -> bytes:
        nonlocal count
        trail = int(found.group(2))
        if trail not in trails:
            return found.group(0)
        count += 1
        return found.group(1) + str(trails[trail]).encode()

    return EVENT.sub(swap, data), count
