"""Read a stage map (BSP) the way a sector needs it, and check a written sector against it.

The NA client has the maps but not the server's sectors (docs/future/na-content/04-guia-de-migracao-de-nivel.md, 3.5):
which trigger wakes which points, and which lock opens when. `digest` lists the map's triggers, spawn points, locks and
doors in the order a player meets them: distance over the map's own navigation points (`info_node`), two of them being
joined when they are near and no world brush stands between them (props are not looked at). `check` walks a sector of
stage_additions.json over the same graph: every name it uses must exist in the map, and no monster an exit waits for
may stand behind a barrier that is still closed.

  stage_map.py digest <map.bsp> [...]
  stage_map.py check --maps <folder> [--maps <folder>] [quest regex]   (the first folder that has the map wins)
"""
from __future__ import annotations

import heapq
import math
import re
import struct
import sys
from pathlib import Path

import bsp_entities

PLANES, NODES, LEAFS, MODELS = 1, 5, 10, 14
SOLID = 1
LINK, CLIMB = 420.0, 170.0  # farthest two navigation points are joined, along and up
DROP, FALL = 900.0, 260.0  # a way down only: how deep, and how far ahead
REACH = 300.0  # from a ladder's end to its navigation point
EYE = 40.0
PIT = 1000.0  # a teleport trigger this wide lies under the way, it is not a door
COSMETIC = re.compile(r'(?i)debris|crow|infec|bubble|leaf|tile\d|physbox|occluder|areapotal|lamp|light|arrow|_efx|efx_|sound|smoke|fog|sun|sprite|upstair|water|minimap|dust|shake|cube|fade|wood_|rope_')
SPAWN = ('info_npc_spawn_destination', 'info_npc_spawn_jump_destination')


def pairs(block: str) -> list[tuple[str, str]]:
    return re.findall(r'"([^"]*)"\s+"([^"]*)"', block)


def vector(text: str | None) -> tuple[float, float, float]:
    values = [float(v) for v in (text or '0 0 0').split()[:3]]
    return tuple(values + [0.0] * (3 - len(values)))


class StageMap:
    def __init__(self, data: bytes):
        self.data = data
        self.entities = [pairs(b) for b in bsp_entities.blocks(bsp_entities.entity_text(data))]
        self.rows = [dict(e) for e in self.entities]
        self.planes = [struct.unpack_from('<4f', data, o) for o in self._offsets(PLANES, 20)]
        self.nodes = [struct.unpack_from('<3i', data, o) for o in self._offsets(NODES, 48)]
        self.leafs = [struct.unpack_from('<i', data, o)[0] for o in self._offsets(LEAFS, 56)]  # 48 and 56 bytes: the game's own sizes
        self.models = [struct.unpack_from('<6f', data, o) for o in self._offsets(MODELS, 48)]
        self.points = [vector(r.get('origin')) for r in self.rows if r.get('classname') == 'info_node']
        self._links: list[list[tuple[int, float]]] | None = None

    def _lump(self, index: int) -> tuple[int, int, int]:
        return struct.unpack_from('<iii', self.data, 8 + 16 * index)

    def _offsets(self, index: int, size: int) -> range:
        offset, length, _ = self._lump(index)
        return range(offset, offset + length - size + 1, size)

    def solid_between(self, a: tuple, b: tuple) -> bool:
        """Whether a world brush stands on the segment (the BSP tree of model 0)."""
        stack = [(0, a, b)]
        while stack:
            node, p, q = stack.pop()
            if node < 0:
                if self.leafs[-1 - node] & SOLID and math.dist(p, q) > 1.0:
                    return True
                continue
            plane, front, back = self.nodes[node]
            x, y, z, d = self.planes[plane]
            u, v = x * p[0] + y * p[1] + z * p[2] - d, x * q[0] + y * q[1] + z * q[2] - d
            if u >= 0 and v >= 0:
                stack.append((front, p, q))
            elif u < 0 and v < 0:
                stack.append((back, p, q))
            else:
                t = u / (u - v)
                m = tuple(p[i] + t * (q[i] - p[i]) for i in range(3))
                stack += [(front, p, m), (back, m, q)] if u >= 0 else [(back, p, m), (front, m, q)]
        return False

    def links(self) -> list[list[tuple[int, float]]]:
        if self._links is None:
            self._links = [[] for _ in self.points]
            for i, a in enumerate(self.points):
                for j in range(i + 1, len(self.points)):
                    b = self.points[j]
                    if abs(a[0] - b[0]) < LINK and abs(a[1] - b[1]) < LINK and abs(a[2] - b[2]) < CLIMB:
                        length = math.dist(a, b)
                        if length < LINK and not self.solid_between((a[0], a[1], a[2] + EYE), (b[0], b[1], b[2] + EYE)):
                            self._links[i].append((j, length))
                            self._links[j].append((i, length))
            for i, a in enumerate(self.points):  # drops, one way
                for j, b in enumerate(self.points):
                    if CLIMB <= a[2] - b[2] < DROP and math.hypot(a[0] - b[0], a[1] - b[1]) < FALL:
                        edge = (b[0], b[1], a[2] + EYE)
                        if not (self.solid_between((a[0], a[1], a[2] + EYE), edge) or self.solid_between(edge, (b[0], b[1], b[2] + EYE))):
                            self._links[i].append((j, math.dist(a, b)))
            for row in self.rows:
                if row.get('classname') == 'info_ladder':
                    foot, top = ([float(row[f'{end}.{axis}']) for axis in 'xyz'] for end in ('mins', 'maxs'))
                    middle = [(foot[k] + top[k]) / 2 for k in range(2)]
                    ends = [self.near((*middle, z), 1)[0] for z in (foot[2], top[2])]
                    if all(d < REACH for _, d in ends):
                        (i, _), (j, _) = ends
                        self._links[i].append((j, top[2] - foot[2]))
                        self._links[j].append((i, top[2] - foot[2]))
            exits = {r['targetname']: vector(r.get('origin')) for r in self.rows if r.get('classname', '').startswith('point_teleport') and r.get('targetname')}
            for entity, row in zip(self.entities, self.rows):  # a trigger that teleports who touches it
                for key, value in entity:
                    name, _, action = value.partition(',')
                    if not (key in ('OnStartTouch', 'OnChangeLevel') and action.lower().startswith('teleport') and name in exits):
                        continue
                    j = self.near(exits[name], 1)[0][0]
                    low, high = self.box(row) or (self.centre(row),) * 2
                    if row.get('classname') == 'trigger_teleport' or min(high[0] - low[0], high[1] - low[1]) > PIT:  # who falls in comes out there
                        above = [(i, math.dist(p, exits[name])) for i, p in enumerate(self.points) if p[2] > high[2]
                                 and all(low[k] - FALL < p[k] < high[k] + FALL for k in range(2))]
                        self._links_from(above, j)
                    elif not re.search('assist|equal|player_', name):
                        self._links_from(self.near(self.centre(row), 1), j)
        return self._links

    def _links_from(self, sources: list[tuple[int, float]], target: int) -> None:
        for i, length in sources:
            self._links[i].append((target, length))

    def near(self, point: tuple, count: int = 3) -> list[tuple[int, float]]:
        ranked = sorted((math.dist(point, p) + 3 * abs(point[2] - p[2]), i) for i, p in enumerate(self.points))
        return [(i, math.dist(point, self.points[i])) for _, i in ranked[:count]]

    def distances(self, starts: list[tuple], walls: list[tuple] = ()) -> list[float]:
        """Distance from the nearest start to each navigation point; `walls` are closed boxes (mins, maxs)."""
        best = [math.inf] * len(self.points)
        heap = [(d, i) for s in starts for i, d in self.near(s)]
        links = self.links()
        while heap:
            d, i = heapq.heappop(heap)
            if d >= best[i]:
                continue
            best[i] = d
            for j, length in links[i]:
                if d + length < best[j] and not any(crosses(self.points[i], self.points[j], w) for w in walls):
                    heapq.heappush(heap, (d + length, j))
        return best

    def reach(self, best: list[float], point: tuple) -> float:
        return min((best[i] + d for i, d in self.near(point)), default=math.inf)

    def starts(self) -> list[tuple]:
        found = [r for r in self.rows if r.get('classname', '').startswith('info_player')]
        first = [r for r in found if r.get('classname') == 'info_player_dark_knight'] or found
        return [vector(r.get('origin')) for r in first]

    def box(self, row: dict) -> tuple | None:
        """World box of a brush entity (its model's bounds at its origin)."""
        model = row.get('model', '')
        if not re.fullmatch(r'\*\d+', model) or int(model[1:]) >= len(self.models):
            return None
        bounds, origin = self.models[int(model[1:])], vector(row.get('origin'))
        return tuple(bounds[i] + origin[i] for i in range(3)), tuple(bounds[3 + i] + origin[i] for i in range(3))

    def centre(self, row: dict) -> tuple:
        box = self.box(row)
        return tuple((box[0][i] + box[1][i]) / 2 for i in range(3)) if box else vector(row.get('origin'))

    def named(self, name: str) -> list[dict]:
        return [r for r in self.rows if r.get('targetname', '').lower() == name.lower()]


def crosses(a: tuple, b: tuple, box: tuple) -> bool:
    """Whether the segment a-b, a little above the floor, meets the box."""
    low, high = 0.0, 1.0
    for i in range(3):
        p, q = a[i] + (EYE if i == 2 else 0), b[i] + (EYE if i == 2 else 0)
        mins, maxs = box[0][i] - 8, box[1][i] + 8
        if abs(q - p) < 1e-6:
            if not mins <= p <= maxs:
                return False
            continue
        t, u = sorted(((mins - p) / (q - p), (maxs - p) / (q - p)))
        low, high = max(low, t), min(high, u)
        if low > high:
            return False
    return True


def digest(stage: StageMap) -> str:
    best = stage.distances(stage.starts())
    out = []

    def far(point: tuple) -> int:
        d = stage.reach(best, point)
        return -1 if d == math.inf else int(d)

    jumps = {r['targetname'] for r in stage.rows if r.get('classname') == SPAWN[1] and r.get('targetname')}
    spawns: dict[str, list[tuple]] = {}
    for row in stage.rows:
        if row.get('classname') == SPAWN[0]:
            spawns.setdefault(row.get('targetname', '?'), []).append(vector(row.get('origin')))
    for name, places in spawns.items():
        out.append((far(places[0]), f'  point {name}{"^" if name in jumps else ""} x{len(places)}'))
    for entity, row in zip(stage.entities, stage.rows):
        kind, name = row.get('classname', ''), row.get('targetname', '')
        fires = [f'{k[2:]}>{v}' for k, v in entity if k.startswith('On') and v.count(',') and not COSMETIC.search(v)]
        off = ' OFF' if row.get('StartDisabled', row.get('startdisabled')) == '1' else ''
        fires = [f.replace(',,0,-1', '').replace('StartTouch>', '') for f in fires]
        if kind.startswith('trigger_') and kind not in ('trigger_hurt', 'trigger_transition', 'trigger_push', 'trigger_soundscape') \
                and not COSMETIC.search(name) and not re.match(r'trig_lock_(break_)?\w+$', name):
            extra = f' item={row.get("SubWeapon") or row.get("subweapon") or ""}' if kind == 'trigger_givesubweapon' else ''
            out.append((far(stage.centre(row)), f'TRIG {name or kind}{off}{extra} {" ; ".join(fires)[:260]}'))
        elif (kind == 'func_brush' and re.search('lock|door|gate|wall|block', name)) or kind.startswith('func_door') \
                or (kind == 'func_breakable' and name) or (kind == 'prop_dynamic' and re.search('door|gate', name)):
            shown = [r for r in stage.named(name.replace('lock_brush', 'lock')) if r is not row] if name.startswith('lock_brush') else []
            place = min((vector(r.get('origin')) for r in shown), key=lambda v: math.hypot(v[0] - stage.centre(row)[0], v[1] - stage.centre(row)[1]),
                        default=stage.centre(row))
            out.append((far(place), f'#### {kind} {name}{off} {" ; ".join(fires)[:160]}'))
        elif re.search('boss|actor|cutscene|cut_|csf|npc_', name + kind) and kind not in SPAWN and not COSMETIC.search(name)\
                and 'physbox' not in kind and kind not in ('env_effect_executor', 'ambient_generic'):
            out.append((far(vector(row.get('origin'))), f'*    {kind} {name}{off} {row.get("TemplateName", "")}{row.get("variation", "")} {" ; ".join(fires)[:200]}'))
    out.sort(key=lambda x: (x[0] < 0, x[0]))
    locks = sorted({r['targetname'] for r in stage.rows if re.match(r'trig_lock_(break_)?\w+$', r.get('targetname', ''))})
    commands = sorted({r['targetname'] for r in stage.rows if r.get('classname') == 'point_servercommand' and r.get('targetname')})
    level = any(r.get('classname') == 'trigger_changelevel' for r in stage.rows)
    return '\n'.join([f'changelevel={level} nodes={len(stage.points)} locks: {" ".join(locks)} | commands: {" ".join(commands)}']
                     + [f'{d:6} {text}' for d, text in out])


def barrier(stage: StageMap, output: str) -> list[tuple]:
    """Boxes of what an output of a sector opens: the lock of `trig_lock_break_X`, or the doors of the trigger it enables."""
    target, action = (output.split(',') + [''])[:2]
    touched = re.search(r'force_start_touch (\w+)', output)
    if not touched and action.lower() != 'enable':
        return []
    boxes = []
    for entity, row in zip(stage.entities, stage.rows):
        if row.get('targetname') != (touched.group(1) if touched else target):
            continue
        for key, value in entity:
            name, _, rest = value.partition(',')
            if key.startswith('On') and re.match('(?i)disable|open|break|setdamagefilter', rest) and not COSMETIC.search(name):
                boxes += [box for r in stage.rows if re.fullmatch(name.replace('*', '.*'), r.get('targetname', '')) and (box := stage.box(r))]
    return boxes


def check(stage: StageMap, sector: dict) -> list[str]:
    """What is wrong with a written sector on this map (nothing when it can be played through)."""
    names = {n for r in stage.rows if (n := r.get('targetname'))} | {'!activator'}
    jumps = {r.get('targetname') for r in stage.rows if r.get('classname') == SPAWN[1]}
    makers = {dict(e).get('targetname') for e in sector.get('entities', [])}
    found, places = [], {}
    for row in stage.rows:
        if row.get('targetname'):
            places.setdefault(row['targetname'], []).append(stage.centre(row))

    def outputs(texts: list[str]) -> None:
        for text in texts:
            for name in [text.split(',')[0], *re.findall(r'force_start_touch (\w+)', text)]:
                if name not in names | makers:
                    found.append(f'{name} is not in the map ({text})')

    groups: dict[str, list[tuple[str, str]]] = {}
    inside: dict[str, list[tuple]] = {}  # where the player who closes a group's lock stands
    for room in sector.get('rooms', []):
        spawns = room.get('spawns', []) + ([room['boss']['spawn']] if 'boss' in room else [])
        for name in [room['trigger'], *(s.split()[0] for s in spawns)]:
            if name not in names:
                found.append(f'{name} is not in the map')
        outputs(room.get('outputs', []) + room.get('boss', {}).get('outputs', []))
        if room.get('clear'):
            if any('force_start_touch' in text for text in room.get('outputs', [])):
                inside.setdefault(room['clear'], []).extend(places.get(room['trigger'], [])[:1])
            groups.setdefault(room['clear'], []).extend([('trigger', room['trigger'])] + [('point', s.split()[0]) for s in spawns])
    for entity in sector.get('entities', []):
        for name in [v for k, v in entity if k == 'DestinationGroup' or (k == 'targetname' and dict(entity)['classname'].startswith('trigger'))]:
            if name not in names:
                found.append(f'{name} is not in the map')
        outputs([v for k, v in entity if k.startswith('On') and ',' in v])  # not OncePerPlayer
    open_way = stage.distances(stage.starts())
    for group, texts in sector.get('clear', {}).items():
        outputs(texts)
        boxes = [b for text in texts for b in barrier(stage, text)]
        shut = stage.distances(stage.starts() + inside.get(group, []), boxes) if boxes else open_way
        for kind, name in groups.get(group, []):
            if kind == 'point' and name in jumps:
                found.append(f'{group} waits for {name}, where the monster comes down from a ledge')
            if any(stage.reach(open_way, p) < math.inf == stage.reach(shut, p) for p in places.get(name, [])):
                found.append(f'{group} waits for {name}, which is behind what it opens')
    return found


def main() -> int:
    mode, args = sys.argv[1], sys.argv[2:]
    if mode == 'digest':
        for name in args:
            print(f'\n=== {Path(name).stem}')
            print(digest(StageMap(Path(name).read_bytes())))
        return 0
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'content'))
    import stage_imports
    import story_lines
    folders = [Path(args[i + 1]) for i, a in enumerate(args) if a == '--maps']
    rest = [a for i, a in enumerate(args) if a != '--maps' and (i == 0 or args[i - 1] != '--maps')]
    stages: dict[str, StageMap] = {}
    bad = 0
    for sector in stage_imports.load_spec()['sectors']:
        if 'same_as' in sector or (rest and not re.search(rest[0], sector['quest'])):
            continue
        name = sector['bsp']
        if name not in stages:
            path = next((p for f in folders for p in (f / name / f'{name}.bsp', f / f'{name}.bsp') if p.is_file()), None)
            if path is None:
                raise SystemExit(f'No {name}.bsp in the --maps folders')
            stages[name] = StageMap(path.read_bytes())
        problems = check(stages[name], sector)
        there = {r.get('targetname') for r in stages[name].rows}
        problems += [f'{t} is not in the map (its talk)' for t in story_lines.scene_triggers(sector.get('sector')) if t not in there]
        bad += bool(problems)
        print(f'{sector["quest"]} {sector.get("sequence", 1)} {name}: {"ok" if not problems else ""}')
        for problem in dict.fromkeys(problems):
            print('   ', problem)
    return 1 if bad else 0


if __name__ == '__main__':
    raise SystemExit(main())
