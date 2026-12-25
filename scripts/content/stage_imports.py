"""Stage content imported from the NA client and written for the laboratory (docs/future/na-content, N95-1).

Two sources, one overlay:
  - `build` reads the NA heroes.db3 (read-only) and writes the rows of one content (stage_additions.json
    `contents[]`: a quest regex and monster classes) to .cache/private-content/stage-imports/<slug>.db3,
    never versioned (game data): QuestInfo, QuestDifficultyInfo, QuestGoalInfo and MonsterInfo with the
    NA columns. The NA repeats rows per Feature (`S4EP1&&!S4EP4`, `!S4EP1&&!S4EP4`); a row is kept when
    its expression holds in the content's era (`era` plus every feature the 1.69 enables, every other
    token false), the first such row per key.
  - stage_additions.json (versioned) holds what the NA client lacks and the laboratory writes by hand:
    FeatureMatrix rows and value changes (MaxLevel), LevelUpExpInfo rows switched on, Sectors,
    SectorGroupInfo, Entity/EntityAttribute (spawners and triggers named after the BSP's entity lump) and
    MonsterDropItemInfo rows copied from a 1.69 template monster with item names replaced (`replace`) or as
    they are (`keep`, a regex of item names).

A sector lists its entities as [name, value] pairs (`entities`) and/or as `rooms`, the shape of the 1.69 Season 3
free battles (sectors 11001-11004): each room is a BSP trigger that enables its spawners.
  trigger   the BSP trigger; `start_disabled` "1" keeps it off (default "0", as the 1.69 writes it)
  outputs   OnStartTouch values besides the spawners' Enable
  spawns    "<spawn destination> <class> <variation> <count>[/<alive at once>][ @<group>]", one npc_template_maker each; a
            group sleeps until the map's `creta_group_wake <group>` or a blow wakes it
  boss      {"spawn": the same, "drop_item": DropItem, "outputs": OnAllSpawnedDead values}
  clear     the sector's `clear` group whose counter gets one Add per spawner of the room, boss included
and `clear` maps each group to the outputs of its math_counter (doors and locks that open).

`same_as` gives a sector the map and the entities of another one: a story quest goes through the maps of its free
battle (1.69: 60111 is 11001's map), and its raid is the raid's sector (60151 is 11100's). The other sector is one of
this file, or one the 1.69 has. `swap` puts other monsters in the copy, [[regular expression, monster], ...]; `add_entities`
is what the copy has besides (the Ein Lacher battles: the trigger that takes the player to the boss, N95-12).

A mode with a difficulty of its own (Ein Lacher, 999) has contents options: `era` (tokens of the NA expressions that
hold for this content only), `monster_difficulty` (only the MonsterInfo rows of that difficulty of the goals' monsters,
in place of the ones the 1.69 or another content has, never scaled) and `raw_tables` (tables of the mode as the NA has
them, which no 1.69 table takes: the server's exporter reads them from the import file). `boxes` are the random boxes
that hold one item each, `quest_settings` the restrictions of a kind of battle.

Conversion (docs/future/na-content/00-metodo-e-bloqueios.md, section 7): target columns only (the NA
value where the NA has the column, else the column's most common value); text/int booleans in the
target's form; a Feature naming a token the 1.69 FeatureMatrix lacks becomes the content's feature
(an added FeatureMatrix row); keys the 1.69 already has are left as the 1.69 has them; MonsterInfo stat
columns may be scaled by the ratio of a monster both sides have (`scale_from`).

`install_server` (content_additions.connect) puts the rows in front of the server content as TEMP views
over materialized copies (original order, then the added rows), never touching the database file;
`apply_client` (scripts/client/apply_lab_content_additions.py) writes the same rows into a client
heroes.db3 copy, for the tables the client has.
"""
from __future__ import annotations
import argparse
import collections
import json
import re
import sqlite3
import sys
from contextlib import closing
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
NA_DATABASE = ROOT / '.cache/na-db/heroes-plain.db3'
IMPORTS = ROOT / '.cache/private-content/stage-imports'
SPEC = Path(__file__).resolve().parent / 'stage_additions.json'
# The layer is off unless this marker exists (19/12/2026: the game refused the exported profiles with it on,
# cause not isolated; docs/history/session-log.md N95). Off, the exports are the ones before N95.
ENABLED = IMPORTS / 'enabled'


def active(marker: Path | None = None) -> bool:
    return (ENABLED if marker is None else marker).is_file()
SLUG = re.compile(r'^[a-z0-9][a-z0-9-]{2,63}$')
IDENT = re.compile(r'^[A-Za-z0-9_]{1,64}$')
FEATURE_TOKEN = re.compile(r'[A-Za-z0-9_.]+')
# Imported tables and their keys (the first row per key wins, in the NA order).
KEYS = {
    'QuestInfo': ('ID',),
    'QuestDifficultyInfo': ('QuestID', 'Difficulty'),
    'QuestGoalInfo': ('ID',),
    'MonsterInfo': ('Identifier', 'Class', 'Variation', 'Difficulty'),
    'ItemClassInfo': ('ItemClass',),
    'EquipItemInfo': ('ItemClass',),
    'TitleInfo': ('ID',),  # the titles a storyline gives or a battle earns (content `titles`)
    'TitleGoalInfo': ('ID',),
    'TitleStatInfo': ('TitleID', 'Stat'),
    'StatusEffectGroupInfo': ('Type', 'Level'),  # what the blows of its monsters give (content `status_effects`)
    'FoodInfo': ('ItemClass',),  # the status effect an item gives to who uses it (the transformation of S3EX01)
    'PatternInfo': ('ItemClass',),  # the number of an emblem
    'EnchantInfo': ('EnchantClass',),  # the scrolls the 1.69 lacks (content `enchants`)
    'EnchantStatInfo': ('EnchantClass', 'Order'),
}
ITEM_TABLES = ('ItemClassInfo', 'EquipItemInfo')
# Craft rows of a content's items (N95-6b): Combine Craft (the item and its parts), the craft-shop recipes
# (RecipeMaterialInfo: Type 0 is the product, Type 1 the materials; CraftShopInfo lists them at an NPC) and the
# manufacture recipes (ManufactureRecipeInfo/ManufactureMaterialInfo, keyed by the product's name).
CRAFT_KEYS = {
    'CombineCraftInfo': ('ItemClass',),
    'CombineCraftPartsInfo': ('ItemClass',),
    'RecipeInfo': ('RecipeID',),
    'RecipeMaterialInfo': ('RecipeID', 'ItemClass'),
    'ManufactureRecipeInfo': ('RecipeID',),
    'ManufactureMaterialInfo': ('RecipeID', 'ItemClass'),
    'CraftShopInfo': ('ShopID', 'RecipeID'),
}
KEYS.update(CRAFT_KEYS)
# Equipment sets of a content's items (22/12/2026: the Dullahan armour and weapons imported without their
# SetItemInfo rows gave no set bonus): the items' rows, and the set and its effects where the target lacks them.
SET_KEYS = {
    'SetItemInfo': ('ItemClass', 'SetID'),
    'SetInfo': ('SetID',),
    'SetEffectInfo': ('SetID', 'SetCount', 'EffectTarget'),
}
KEYS.update(SET_KEYS)
# The bonus a Combine Craft part rolls (VariableStatInfo "DEF(139):Res_Critical(1)"). The NA dropped the system (no
# table, parts stack to 9999); the 1.69 refuses a part without it (Refusal::NoVariableStat) and its parts do not
# stack. Written for the imported parts from the 1.69 part named by the content's `part_mold` (variable_stat_rows).
KEYS['VariableStatInfo'] = ('ItemClass',)
# Tables whose rows a laboratory layer may already have (class imports): presence is read through the views.
LAYERED_TABLES = ITEM_TABLES + tuple(CRAFT_KEYS) + tuple(SET_KEYS) + ('VariableStatInfo', 'TitleInfo', 'TitleGoalInfo', 'TitleStatInfo')
# 1.69 column -> NA column, where the two name the same value differently.
RENAMED = {'CombineCraftInfo': {f'PartsGroupIcon{i}': f'PartsBaseItemClass{i}' for i in range(1, 6)}}
# Columns numbered by the target at conversion (the NA numbers collide with the 1.69's).
NUMBERED = {'CombineCraftPartsInfo': 'ID', 'TitleStatInfo': 'ID', 'EnchantInfo': 'ID'}
# NA ClassRestriction words -> laboratory class bits (the 10 classes of the 1.69, Delia 10, Miri 11).
LAB_CLASSES = ('lethita', 'fiona', 'evy', 'kalok', 'kay', 'vella', 'hurk', 'lynn', 'arisha', 'hagie', 'delia', 'miri')
CLASS_WORDS = {name: 1 << i for i, name in enumerate(LAB_CLASSES)}
CLASS_WORDS.update({'all': (1 << len(LAB_CLASSES)) - 1, 'dualsword': 1 << 0 | 1 << 5,
                    'female': sum(1 << i for i in (1, 2, 5, 7, 8, 10, 11)), 'man': sum(1 << i for i in (0, 3, 4, 6, 9)),
                    'male': sum(1 << i for i in (0, 3, 4, 6, 9))})
REQUIREMENT_COLUMNS = ('ClassRestriction', 'RequiredSkill', 'RequiredSkillRank')
# EquipItemInfo columns a Combine Craft item leaves to its parts in the 1.69 (upper_regina_male: every stat 0, no
# EnhanceType/QualityType; the first part gives the refining type). The NA rows carry the fixed stats of its later
# versions, which would add to the parts' (operator report of 2026-12-22).
COMBINE_STATS = ('ATK', 'ATK_Speed', 'Critical', 'Balance', 'MATK', 'DEF', 'Res_Critical', 'PVP_ATK', 'PVP_MATK', 'PVP_DEF',
                 'STR', 'DEX', 'INT', 'WILL', 'LUCK', 'HP', 'STAMINA', 'TOWN_SPEED')
COMBINE_TYPES = ('EnhanceType', 'QualityType')


def class_mask(expression: str | None) -> int:
    """The laboratory mask of an NA ClassRestriction word list (`fiona`, `female`, `all`, `dualsword`); 0 when no
    word names a laboratory class (an item of a class the laboratory lacks)."""
    mask = 0
    for word in re.split(r'[,|&+ ]+', str(expression or '').lower()):
        mask |= CLASS_WORDS.get(word.strip(), 0)
    return mask
QUEST_TABLES = {'QuestInfo': 'ID', 'QuestDifficultyInfo': 'QuestID', 'QuestGoalInfo': 'QuestID'}
STAT_COLUMNS = ('HP1', 'HP2', 'HP3', 'HP4', 'HP5', 'ATK', 'DEF')
LAB_REGIONS = ('EN-EU', 'EN-EU-X-GM')
# Written tables (stage_additions.json); the client lacks most of them.
WRITTEN = ('Sectors', 'SectorGroupInfo', 'Entity', 'EntityAttribute', 'MonsterDropItemInfo', 'FeatureMatrix',
           'LevelUpExpInfo', 'StatusEffectGroupInfo', 'RandomItemV2', 'RandomItemV2Recipe', 'QuestSettingsConditionInfo',
           'QuestSettingsInfo')
TABLES = tuple(dict.fromkeys(tuple(KEYS) + WRITTEN))
# Entity IDs of written sectors: ENTITY_BASE + SectorID * 1000 + position (the 1.69 tops at 25,598,990).
ENTITY_BASE = 900_000_000
MAX_ENTITIES = 999
# "<spawn destination> <class> <variation> <count>[/<alive at once>]" of a sector's rooms
SPAWN = re.compile(r'^([A-Za-z0-9_]{1,64}) (npc_[a-z0-9_]+ [a-z0-9_]+) ([1-9]\d?)(?:/([1-9]\d?))?(?: @([1-9]\d?))?$')
MODE_KEY = ('Class', 'Variation', 'Difficulty')
TARGET = re.compile(r'^(?:kill|weakpoint_break)\s+(npc_\w+)\s+(\w+)')


class StageImportError(ValueError):
    pass


def columns(db: sqlite3.Connection, table: str, schema: str = 'main') -> list[str]:
    return [r[1] for r in db.execute(f'PRAGMA {schema}.table_info([{table}])')]


def _version(text: str) -> tuple:
    return tuple(int(p) if p.isdigit() else 0 for p in text.split('.'))


def enabled_features(db: sqlite3.Connection, region: str = 'EN-EU-X-GM') -> set[str]:
    """Features the FeatureMatrix turns on in a region: a version up to CurrentVer, or another non-empty value
    that is not a version (limits such as MaxLevel are left out by the caller's tokens)."""
    if region not in columns(db, 'FeatureMatrix'):
        return set()
    rows = dict(db.execute(f'SELECT Feature, [{region}] FROM FeatureMatrix'))
    current = _version(str(rows.get('CurrentVer') or '0'))
    out = set()
    for feature, value in rows.items():
        if feature and value not in (None, ''):
            text = str(value).strip()
            if re.fullmatch(r'\d+\.\d+\.\d+', text):
                if _version(text) <= current:
                    out.add(feature.lower())
            elif text.lower() not in ('0', 'false', 'disable'):
                out.add(feature.lower())
    return out


def holds(expression: str | None, era: set[str]) -> bool:
    """A FeatureMatrix expression (`A&&!B`, `A||B`, parentheses) with the era's tokens true."""
    if not expression:
        return True
    text = FEATURE_TOKEN.sub(lambda m: 'True' if m.group(0).lower() in era else 'False', expression)
    text = text.replace('&&', ' and ').replace('||', ' or ').replace('!', ' not ')
    if not re.fullmatch(r'[\sA-Za-z()]*', text) or set(re.findall(r'[A-Za-z]+', text)) - {'True', 'False', 'and', 'or', 'not'}:
        raise StageImportError(f'Unreadable feature expression {expression!r}')
    return bool(eval(text, {'__builtins__': {}}, {}))  # noqa: S307 (only True/False/and/or/not survive)


def shop_rows(spec: dict | None = None) -> list[dict]:
    """ShopInfo rows of the layer (the shape of lab_content_additions.json), when it is on."""
    if spec is None:
        if not active():
            return []
        spec = load_spec()
    rows = spec.get('shops', [])
    for row in rows:
        if not (IDENT.match(str(row.get('ShopID'))) and IDENT.match(str(row.get('ItemClass'))) and type(row.get('Order')) is int):
            raise StageImportError('A shop row needs ShopID, Order and ItemClass')
    return rows


def drop_monsters(drop: dict) -> list:
    """The monsters of a drop entry: `monster`, or `monsters` when several share it."""
    return drop['monsters'] if isinstance(drop.get('monsters'), list) else [drop.get('monster')]


def _maker(name: str, text: str, extra: list[list[str]]) -> list[list[str]]:
    found = SPAWN.match(text) if isinstance(text, str) else None
    if not found:
        raise StageImportError(f'Unreadable spawn {text!r}')
    group, template, count, alive, sleepers = found.groups()
    if not 0 < int(alive or count) <= int(count):
        raise StageImportError(f'Bad count in spawn {text!r}')
    return [['classname', 'npc_template_maker'], ['targetname', name], ['StartDisabled', '1'], ['TemplateName', template],
            ['DestinationGroup', group], ['MaxNPCCount', count], ['MaxLiveChildren', alive or count],
            ['SpawnFrequency', '0.8'], ['SpawnElite', '0'], ['GroupNumber', sleepers or '0'], ['RespawnTime', '300'],
            ['WakeUpDistance', '-1' if sleepers else '1000'], ['WakeUpHeight', '-1'], *extra]


def sector_entities(sector: dict) -> list[list[list[str]]]:
    """The entities of a sector: the ones written out, then the ones its `rooms` stand for (module docstring)."""
    out = list(sector.get('entities', []))
    counted: dict[str, int] = {}
    groups = sector.get('clear', {})
    for i, room in enumerate(sector.get('rooms', []), 1):
        group = room.get('clear')
        if group is not None and group not in groups:
            raise StageImportError(f'Sector {sector.get("sector")} has no clear group {group}')
        add = [['OnAllSpawnedDead', f'counter_{group},Add,1,0,1']] if group else []
        makers = [_maker(f'npc_maker_{i}_{n}', text, add) for n, text in enumerate(room.get('spawns', []), 1)]
        boss = room.get('boss')
        if boss:
            makers.append(_maker(f'npc_boss_{i}', boss['spawn'], [['DropItem', str(boss.get('drop_item', 1))]]
                                 + [['OnAllSpawnedDead', o] for o in boss.get('outputs', [])] + add))
        if group:
            counted[group] = counted.get(group, 0) + len(makers)
        out.append([['classname', 'trigger_once'], ['targetname', room['trigger']],
                    ['StartDisabled', room.get('start_disabled', '0')]]
                   + [['OnStartTouch', f'{maker[1][1]},Enable,0,0,-1'] for maker in makers]
                   + [['OnStartTouch', o] for o in room.get('outputs', [])])
        out += makers
    for group, outputs in groups.items():
        if not counted.get(group):
            raise StageImportError(f'Sector {sector.get("sector")}: nothing counts for the clear group {group}')
        out.append([['classname', 'math_counter'], ['targetname', f'counter_{group}'], ['startvalue', '0'], ['min', '0'],
                    ['max', str(counted[group])], ['InitAtSave', '0']] + [['OnHitMax', o] for o in outputs])
    return out + list(sector.get('add_entities', []))


def swapped(value, pairs: list[list[str]]):
    """`value` (text, list or block) with every monster of the pairs [regular expression, monster] replaced, in one pass."""
    if isinstance(value, str):
        return re.sub('|'.join(f'({old})' for old, _ in pairs), lambda m: pairs[m.lastindex - 1][1], value)
    if isinstance(value, list):
        return [swapped(v, pairs) for v in value]
    return {k: swapped(v, pairs) for k, v in value.items()} if isinstance(value, dict) else value


def with_swap(sector: dict, content):
    """`content` with the sector's `swap`; a monster nobody finds is an error of the file."""
    pairs = sector.get('swap')
    if not pairs:
        return content
    text = json.dumps(content)
    if missing := [old for old, _ in pairs if '(' in old.replace('(?', '') or not re.search(old, text)]:
        raise StageImportError(f'Sector {sector["sector"]}: nothing to swap for {missing}')
    return swapped(content, pairs)


def shared_sectors(sectors: list[dict]) -> list[dict]:
    """The sectors with `same_as` filled in from the other sector of the file; one of the 1.69 stays for `written_rows`."""
    known = {s.get('sector'): s for s in sectors if 'same_as' not in s}
    own = ('quest', 'sequence', 'sector', '_doc')
    return [{**with_swap(s, {k: v for k, v in known[s['same_as']].items() if k not in own}), **{k: v for k, v in s.items() if k not in ('same_as', 'swap')}}
            if s.get('same_as') in known else s for s in sectors]


def load_spec(path: Path = SPEC) -> dict:
    spec = json.loads(path.read_text(encoding='utf-8')) if path.is_file() else {}
    if spec.get('sectors'):
        spec['sectors'] = shared_sectors(spec['sectors'])
    for content in spec.get('contents', []):
        if not SLUG.match(str(content.get('slug'))) or not IDENT.match(str(content.get('feature'))):
            raise StageImportError('A content needs a slug and a feature name')
        re.compile(str(content.get('quests', '')))
    for row in spec.get('feature_rows', []):
        if not (IDENT.match(str(row.get('Feature'))) and IDENT.match(str(row.get('template'))) and isinstance(row.get('value', ''), str)):
            raise StageImportError('A FeatureMatrix row needs Feature and template')
    for boxes in spec.get('boxes', []):
        if not (IDENT.match(str(boxes.get('template'))) and boxes.get('items')
                and all(IDENT.match(str(v)) for pair in boxes['items'].items() for v in pair)):
            raise StageImportError('Boxes need a template and what each one holds')
    for entry in spec.get('quest_settings', []):
        if not (isinstance(entry.get('when'), dict) and entry['when'] and isinstance(entry.get('settings'), dict) and entry['settings']):
            raise StageImportError('A quest setting needs when and settings')
    for row in spec.get('status_effects', []):
        if not (IDENT.match(str(row.get('Type'))) and IDENT.match(str(row.get('template'))) and isinstance(row.get('set'), dict)
                and 'Type' not in row['set']):
            raise StageImportError('A status effect needs Type, template and set')
    for sector in spec.get('sectors', []):
        if not (IDENT.match(str(sector.get('quest'))) and type(sector.get('sector')) is int and 0 < sector['sector'] < 1_000_000
                and re.fullmatch(r'[a-z0-9_]{1,32}', str(sector.get('bsp')))
                and len(entities := sector_entities(sector)) <= MAX_ENTITIES):
            raise StageImportError('A sector needs quest, sector id, bsp and at most 999 entities')
        for entity in entities:
            if not isinstance(entity, list) or not all(isinstance(p, list) and len(p) == 2 and all(isinstance(v, str) for v in p)
                                                       for p in entity):
                raise StageImportError('An entity is a list of [name, value] pairs')
    for drop in spec.get('drops', []):
        monsters = drop_monsters(drop)
        if not monsters or not all(type(m) is int for m in monsters) or type(drop.get('template')) is not int:
            raise StageImportError('A drop needs monster and template ids')
        re.compile(drop.get('keep', ''))
    for entry in spec.get('part_molds', []):
        mold = entry.get('mold')
        if not (isinstance(mold, list) and mold and all(isinstance(m, list) and len(m) == 2 and all(isinstance(v, str) for v in m)
                                                        for m in mold)):
            raise StageImportError('A part mold needs name replacements')
        re.compile(str(entry.get('parts')))
    return spec


# ---------------------------------------------------------------- build (NA rows of one content)

def _first_per_key(cols: list[str], rows: list[tuple], key: tuple[str, ...], era: set[str]) -> list[tuple]:
    at = [cols.index(k) for k in key]
    feature = cols.index('Feature') if 'Feature' in cols else None
    out, seen = [], set()
    for row in rows:
        k = tuple(row[i] for i in at)
        if k in seen or (feature is not None and not holds(row[feature], era)):
            continue
        seen.add(k)
        out.append(row)
    return out


def select(na: sqlite3.Connection, base: sqlite3.Connection, content: dict, era_tokens: list[str]) -> dict:
    """NA rows of one content, by table: (columns, rows)."""
    era = enabled_features(base) | {t.lower() for t in [*era_tokens, *content.get('era', [])]}
    pattern = re.compile(content['quests'])
    quests = [r[0] for r in na.execute('SELECT ID FROM QuestInfo') if pattern.search(r[0] or '')]
    out = {}
    for table, column in QUEST_TABLES.items():
        cursor = na.execute(f'SELECT * FROM [{table}] WHERE [{column}] IN ({",".join("?" * len(quests))})', quests)
        cols = [c[0] for c in cursor.description]
        out[table] = (cols, _first_per_key(cols, cursor.fetchall(), KEYS[table], era))
        if table == 'QuestInfo':
            # Difficulties and goals only of the quests kept in the era: a goal of a quest left out
            # (quest_s3_ep7_*_equal, EqualQuest) is refused by the server's QuestContents.Load.
            quests = sorted({r[cols.index('ID')] for r in out[table][1]})
    # A quest the era leaves out (the NA "_equal" variants) takes its difficulties and goals with it:
    # the server refuses a goal without its quest (QuestContents::load, ChangeBasicBattleGoal).
    kept = {r[out['QuestInfo'][0].index('ID')] for r in out['QuestInfo'][1]}
    for table in ('QuestDifficultyInfo', 'QuestGoalInfo'):
        cols, rows = out[table]
        out[table] = (cols, [r for r in rows if r[cols.index(QUEST_TABLES[table])] in kept])
    monsters ={tuple(m) if m[1] else (m[0], None) for m in content.get('monsters', [])}
    if content.get('scale_from'):
        monsters.add(tuple(content['scale_from']))  # the reference row stays out at conversion (the 1.69 has it)
    cols, goals = out['QuestGoalInfo']
    for row in goals:
        found = TARGET.match(str(row[cols.index('Target')] or ''))
        if found:
            monsters.add((found.group(1), found.group(2)))
    cursor = na.execute('SELECT * FROM MonsterInfo')
    cols = [c[0] for c in cursor.description]
    wanted = [r for r in cursor.fetchall() if (r[cols.index('Class')], r[cols.index('Variation')]) in monsters
              or (r[cols.index('Class')], None) in monsters]
    if (only := content.get('monster_difficulty')) is not None:
        out['MonsterInfo'] = (cols, difficulty_rows(content['slug'], cols, wanted, only, monsters, era))
    else:
        out['MonsterInfo'] = (cols, _first_per_key(cols, wanted, KEYS['MonsterInfo'], era))
    out.update(raw_tables(na, content, kept))
    if content.get('titles'):
        cursor = na.execute(f'SELECT * FROM TitleInfo WHERE ID IN ({",".join("?" * len(content["titles"]))})', content['titles'])
        cols = [c[0] for c in cursor.description]
        out['TitleInfo'] = (cols, cursor.fetchall())
        if len(out['TitleInfo'][1]) != len(content['titles']):
            raise StageImportError(f'{content["slug"]}: the NA lacks some of its titles')
        for table in ('TitleGoalInfo', 'TitleStatInfo'):  # what earns the title and what it gives; a story's has neither
            cursor = na.execute(f'SELECT * FROM {table} WHERE TitleID IN ({",".join("?" * len(content["titles"]))}) ORDER BY ID', content['titles'])
            out[table] = ([c[0] for c in cursor.description], cursor.fetchall())
    if content.get('status_effects'):
        names = content['status_effects']
        cursor = na.execute(f'SELECT * FROM StatusEffectGroupInfo WHERE Type IN ({",".join("?" * len(names))}) ORDER BY Type, Level', names)
        cols = [c[0] for c in cursor.description]
        out['StatusEffectGroupInfo'] = (cols, cursor.fetchall())
        if lost := set(names) - {r[cols.index('Type')] for r in out['StatusEffectGroupInfo'][1]}:
            raise StageImportError(f'{content["slug"]}: the NA has no status effect {sorted(lost)}')
    if content.get('enchants'):
        out['EnchantInfo'], out['EnchantStatInfo'], effects = enchant_rows(na, base, content['enchants'])
        if effects:
            out['StatusEffectGroupInfo'] = effects
    if content.get('items'):
        # Items of the content the laboratory classes can use, in a category the 1.69 knows (or one the content
        # maps to a 1.69 category, `category_map`).
        items = re.compile(content['items'])
        categories = {r[0] for r in base.execute('SELECT DISTINCT Category FROM ItemClassInfo')} | set(content.get('category_map', {}))
        cursor = na.execute('SELECT * FROM ItemClassInfo')
        cols = [c[0] for c in cursor.description]
        rows = [r for r in cursor.fetchall() if items.search(r[cols.index('ItemClass')] or '')
                and r[cols.index('Category')] in categories and class_mask(r[cols.index('ClassRestriction')])]
        out['ItemClassInfo'] = (cols, _first_per_key(cols, rows, KEYS['ItemClassInfo'], era))
        chosen = {r[cols.index('ItemClass')] for r in out['ItemClassInfo'][1]}
        cursor = na.execute('SELECT * FROM EquipItemInfo')
        cols = [c[0] for c in cursor.description]
        out['EquipItemInfo'] = (cols, _first_per_key(cols, [r for r in cursor.fetchall() if r[cols.index('ItemClass')] in chosen],
                                                     KEYS['EquipItemInfo'], era))
        out.update(set_rows(na, chosen, era))
        for table in ('FoodInfo', 'PatternInfo'):
            cols, rows = _na_rows(na, table, 'ItemClass', chosen)
            if rows:
                out[table] = (cols, rows)
        if content.get('crafts'):
            # `uses`: items another content of the file brings, that this one's recipes ask for
            uses = re.compile(content.get('uses', '(?!)'))
            out.update(craft_rows(na, base, chosen, era, {r[0] for r in na.execute('SELECT ItemClass FROM ItemClassInfo') if uses.search(r[0] or '')}))
    return out


ENCHANT_COLUMNS = ['ID', 'EnchantClass', 'IsPrefix', 'EnchantType', 'EnchantLevel', 'MinArgValue', 'MaxArgValue', 'ItemConstraint',
                   'ItemConstraintDesc', 'MinSuccessRatio', 'MaxSuccessRatio', 'DestructionRatio', 'MiniGameSize', 'Duration',
                   'IgnoreMaxArmor', 'Feature']
ENCHANT_STAT_COLUMNS = ['EnchantClass', 'Order', 'Condition', 'ConditionDesc', 'Stat', 'StatDesc']


def enchant_rows(na: sqlite3.Connection, base: sqlite3.Connection, options: dict) -> tuple:
    """(EnchantInfo, EnchantStatInfo, StatusEffectGroupInfo or None), each (columns, rows) in the 1.69 layout: the NA
    scrolls the 1.69 lacks and can put on something (`skip`: regular expression of the ones left out). The NA keeps
    prefix, level and effects by EnchantGroup, which a scroll, its sure version (`_100`) and the one that binds the item
    for good (`_maxbind`) share; the last is the same scroll here and stays out. The NA's MinLevel has no 1.69 column.

    A 1.69 scroll without any effect (the 21 `winds_*_100`, `protection_100`, `undead_100`) gets the ones of the 1.69
    scroll it copies or, without one, the NA's. The status effects the 1.69 lacks come along, with those they give."""
    def split(text):
        return {t.strip() for t in str(text or '').split(',')}
    groups = {r[0]: r[1:] for r in na.execute(
        'SELECT EnchantGroup, IsPrefix, EnchantType, EnchantLevel, MinArgValue, MaxArgValue FROM EnchantGroupInfo')}
    stats = collections.defaultdict(list)
    for group, order, condition, stat in na.execute('SELECT EnchantGroup, [Order], Condition, Stat FROM EnchantStatInfo ORDER BY EnchantGroup, [Order]'):
        stats[group].append((order, condition, stat))
    have = {r[0] for r in base.execute('SELECT EnchantClass FROM EnchantInfo')}
    own_stats = collections.defaultdict(list)
    for name, *row in base.execute('SELECT EnchantClass, [Order], Condition, Stat FROM EnchantStatInfo ORDER BY EnchantClass, [Order]'):
        own_stats[name].append(tuple(row))
    fits = set().union(*(split(r[0]) for r in base.execute('SELECT ItemConstraint FROM EnchantInfo')),
                       {r[0] for r in base.execute('SELECT DISTINCT Category FROM ItemClassInfo')})
    skip = re.compile(options.get('skip', '(?!)'))
    scrolls = na.execute('SELECT EnchantClass, EnchantGroup, ItemConstraint, ItemConstraintDesc, MinSuccessRatio, MaxSuccessRatio, '
                         'DestructionRatio, MiniGameSize, Duration, IgnoreMaxArmor FROM EnchantInfo ORDER BY ID').fetchall()
    plain = {r[1] for r in scrolls if '_maxbind' not in r[0]}
    info, effects = [], []
    for name, group, constraint, desc, low, high, destroys, game, duration, armor in scrolls:
        if group not in groups:
            raise StageImportError(f'{name}: the NA has no group {group}')
        if name in have:
            if not own_stats.get(name):
                effects += [(name, *row) for row in own_stats.get(re.sub(r'_100$', '', name)) or stats[group]]
            continue
        if skip.search(name) or not split(constraint) & fits or '_maxbind' in name and group in plain:
            continue
        if not stats[group]:
            raise StageImportError(f'{name}: a scroll without effects')
        prefix, kind, level, least, most = groups[group]
        info.append((len(info) + 1, name, prefix, kind, level, least, most, constraint, desc, low, high, destroys, game, duration, armor, None))
        effects += [(name, *row) for row in stats[group]]
    rows = [(name, order, condition, f'GameUI_Heroes_EnchantCondition_{name}_{order}', stat, f'GameUI_Heroes_EnchantStat_{name}_{order}')
            for name, order, condition, stat in effects]
    known = {tuple(r) for r in base.execute('SELECT Type, Level FROM StatusEffectGroupInfo')} if columns(base, 'StatusEffectGroupInfo') else set()
    types = {r[0] for r in known}
    wanted = [m.group(1) for r in rows if (m := re.match(r'@(\w+)\+', r[4]))]
    found: dict[str, list[tuple]] = {}
    cols = columns(na, 'StatusEffectGroupInfo')
    arguments = [i for i, c in enumerate(cols) if re.fullmatch(r'(Server)?Effect\d_Arg1', c)]
    every = {r[0] for r in na.execute('SELECT DISTINCT Type FROM StatusEffectGroupInfo')} if cols else set()
    while wanted:
        kind = wanted.pop()
        if kind in types or kind in found:
            continue
        if kind not in every:
            raise StageImportError(f'The NA has no status effect {kind}')
        found[kind] = na.execute('SELECT * FROM StatusEffectGroupInfo WHERE Type=? ORDER BY Level', (kind,)).fetchall()
        wanted += [r[i] for r in found[kind] for i in arguments if r[i] in every]
    return ((ENCHANT_COLUMNS, info), (ENCHANT_STAT_COLUMNS, rows),
            (cols, [r for kind in sorted(found) for r in found[kind]]) if found else None)


def difficulty_rows(slug: str, cols: list[str], rows: list[tuple], difficulty: int, monsters: set[tuple], era: set[str]) -> list[tuple]:
    """One MonsterInfo row per monster in one difficulty: the one whose expression holds, or the only ones the NA has
    (the raids' 999 rows carry S4EP4, the feature of the raids' second version, and there is no other)."""
    at, feature = [cols.index(c) for c in ('Class', 'Variation')], cols.index('Feature')
    found: dict[tuple, tuple] = {}
    mine = [r for r in rows if r[cols.index('Difficulty')] == difficulty]
    for row in [r for r in mine if holds(r[feature], era)] + mine:
        found.setdefault(tuple(row[i] for i in at), row)
    if lost := monsters - set(found):
        raise StageImportError(f'{slug}: no difficulty {difficulty} for {sorted(lost)}')
    return [found[k] for k in sorted(found)]


def raw_tables(na: sqlite3.Connection, content: dict, quests: set[str]) -> dict:
    """Tables of a mode as the NA has them (content `raw_tables`: table -> {column: how its rows are chosen}): `quests`
    (a quest of the content), `classes` (a class of the laboratory), `in <table>.<column>` (a value of a table listed
    before) or a regular expression of the value."""
    out = {}
    for table, wanted in content.get('raw_tables', {}).items():
        if table in TABLES and table != 'FeatureMatrix' or not columns(na, table):
            raise StageImportError(f'{content["slug"]}: {table} is not a table of its own')
        cursor = na.execute(f'SELECT * FROM [{table}] ORDER BY rowid')
        cols = [c[0] for c in cursor.description]
        rows = cursor.fetchall()
        for column, how in wanted.items():
            at = cols.index(column)
            if how.startswith('in '):
                source, _, name = how[3:].partition('.')
                keep = {r[out[source][0].index(name)] for r in out[source][1]}.__contains__
            else:
                keep = quests.__contains__ if how == 'quests' else class_mask if how == 'classes' else re.compile(how).search
            rows = [r for r in rows if keep(r[at] or '')]
        if not rows:
            raise StageImportError(f'{content["slug"]}: nothing of {table}')
        out[table] = (cols, rows)
    return out


def set_rows(na: sqlite3.Connection, chosen: set[str], era: set[str]) -> dict:
    """SetItemInfo rows of the chosen items with the SetInfo and SetEffectInfo rows of their sets."""
    out = {}
    cols, rows = _na_rows(na, 'SetItemInfo', 'ItemClass', chosen)
    if not rows:
        return out
    out['SetItemInfo'] = (cols, _first_per_key(cols, rows, KEYS['SetItemInfo'], era))
    sets = {r[cols.index('SetID')] for r in out['SetItemInfo'][1]}
    for table in ('SetInfo', 'SetEffectInfo'):
        cols, rows = _na_rows(na, table, 'SetID', sets)
        if cols:
            out[table] = (cols, _first_per_key(cols, rows, KEYS[table], era))
    return out


def _na_rows(na: sqlite3.Connection, table: str, column: str, keys: set) -> tuple[list[str], list[tuple]]:
    if not columns(na, table):
        return [], []
    cursor = na.execute(f'SELECT * FROM [{table}]')
    cols = [c[0] for c in cursor.description]
    at = cols.index(column)
    return cols, [r for r in cursor.fetchall() if r[at] in keys]


def craft_rows(na: sqlite3.Connection, base: sqlite3.Connection, chosen: set[str], era: set[str], others: set[str] = frozenset()) -> dict:
    """Combine Craft, craft-shop and manufacture rows that make one of the chosen items (or define one of its
    parts) from items the 1.69, the content or `others` has. A craft shop the 1.69 lacks (BRYN_Craft keeps its name, the
    NA FERGHUS_Craft is the 1.69 _Craft) maps to the 1.69 shop listing most of the same recipes."""
    have = {r[0] for r in base.execute('SELECT ItemClass FROM ItemClassInfo')} | chosen | set(others)
    out = {}
    for table in ('CombineCraftInfo', 'CombineCraftPartsInfo'):
        cols, rows = _na_rows(na, table, 'ItemClass', chosen)
        if cols:
            out[table] = (cols, _first_per_key(cols, rows, KEYS[table], era))
    # a Combine Craft item whose parts the content lacks would show slots nobody can fill
    if 'CombineCraftInfo' in out:
        cols, rows = out['CombineCraftInfo']
        parts = {r[0] for r in na.execute('SELECT PartsGroup FROM CombineCraftPartsInfo')} if columns(na, 'CombineCraftPartsInfo') else set()
        groups = [c for c in cols if re.fullmatch(r'PartsGroup\d', c)]
        out['CombineCraftInfo'] = (cols, [r for r in rows if all(r[cols.index(g)] in parts or r[cols.index(g)] is None for g in groups)])
    feature_ok = lambda expression: holds(expression, era)  # noqa: E731
    products, materials = {}, collections.defaultdict(list)
    for recipe, item, kind, feature in na.execute('SELECT RecipeID, ItemClass, Type, Feature FROM RecipeMaterialInfo'):
        if not feature_ok(feature):
            continue
        if kind == 0:
            products[recipe] = item
        else:
            materials[recipe].append(item)
    recipes = {r for r, product in products.items() if product in chosen and all(m in have for m in materials[r])}
    for table in ('RecipeMaterialInfo', 'RecipeInfo'):
        cols, rows = _na_rows(na, table, 'RecipeID', recipes)
        if cols:
            out[table] = (cols, _first_per_key(cols, rows, KEYS[table], era))
    made = collections.defaultdict(list)
    for recipe, item, kind in na.execute('SELECT RecipeID, ItemClass, Type FROM ManufactureMaterialInfo'):
        made[recipe].append(item)
    manufactured = {r for r, items in made.items() if r in chosen and all(i in have for i in items)}
    for table in ('ManufactureRecipeInfo', 'ManufactureMaterialInfo'):
        cols, rows = _na_rows(na, table, 'RecipeID', manufactured)
        out[table] = (cols, _first_per_key(cols, rows, KEYS[table], era))
    base_shop = {}
    for shop, recipe in base.execute('SELECT ShopID, RecipeID FROM CraftShopInfo'):
        base_shop.setdefault(recipe, shop)
    votes = collections.Counter((shop, base_shop[recipe]) for shop, recipe in na.execute('SELECT ShopID, RecipeID FROM CraftShopInfo')
                                if recipe in base_shop)
    shop_map = {}
    for (na_shop, shop), _ in votes.most_common():
        shop_map.setdefault(na_shop, shop)
    cols, rows = _na_rows(na, 'CraftShopInfo', 'RecipeID', recipes)
    shop_at = cols.index('ShopID')
    rows = [tuple(shop_map[r[shop_at]] if i == shop_at else v for i, v in enumerate(r)) for r in rows if r[shop_at] in shop_map]
    out['CraftShopInfo'] = (cols, _first_per_key(cols, rows, KEYS['CraftShopInfo'], era))
    return out


def build(slug: str, spec: dict, na_path: Path, base_path: Path, out_dir: Path) -> dict:
    content = next((c for c in spec.get('contents', []) if c['slug'] == slug), None)
    if content is None:
        raise StageImportError(f'No content {slug} in the spec')
    with closing(sqlite3.connect(f'file:{na_path}?mode=ro', uri=True)) as na, \
            closing(sqlite3.connect(f'file:{base_path}?mode=ro', uri=True)) as base:
        rows = select(na, base, content, spec.get('era', []))
    out_dir.mkdir(parents=True, exist_ok=True)
    target = out_dir / f'{slug}.db3'
    partial = target.with_suffix('.partial')
    partial.unlink(missing_ok=True)
    with closing(sqlite3.connect(partial)) as db:
        db.execute('CREATE TABLE _meta (key TEXT PRIMARY KEY, value TEXT)')
        db.executemany('INSERT INTO _meta VALUES (?, ?)', [('slug', slug), ('feature', content['feature'])])
        for table, (cols, data) in rows.items():
            db.execute(f'CREATE TABLE [{table}] ({",".join(f"[{c}]" for c in cols)})')
            db.executemany(f'INSERT INTO [{table}] VALUES ({",".join("?" * len(cols))})', data)
        db.commit()
    partial.replace(target)
    return {'built': True, 'slug': slug, 'path': str(target), 'rows': {t: len(r) for t, (_, r) in rows.items()}}


def load_imports(directory: Path = IMPORTS) -> list[Path]:
    return sorted(directory.glob('*.db3')) if directory.is_dir() else []


# ---------------------------------------------------------------- conversion to a 1.69 database

def _defaults(db: sqlite3.Connection, table: str, schema: str, cols: list[str]) -> dict:
    out = {}
    for c in cols:
        row = db.execute(f'SELECT [{c}], count(*) n FROM {schema}.[{table}] GROUP BY [{c}] ORDER BY n DESC LIMIT 1').fetchone()
        out[c] = row[0] if row else None
    return out


def _bool_forms(db: sqlite3.Connection, table: str, schema: str, cols: list[str]) -> tuple[set, set]:
    text, ints = set(), set()
    for c in cols:
        seen = {r[0] for r in db.execute(f'SELECT DISTINCT [{c}] FROM {schema}.[{table}] LIMIT 4')} - {None}
        if seen and seen <= {'True', 'False'}:
            text.add(c)
        elif seen and seen <= {0, 1}:
            ints.add(c)
    return text, ints


def stat_scale(db: sqlite3.Connection, na_rows: list[dict], reference: list, schema: str = 'main') -> dict[str, float]:
    """Per stat column, the 1.69 value over the imported value of a monster both sides have (class, variation)."""
    if not reference:
        return {}
    cls, variation = reference
    mine = db.execute(f'SELECT {",".join(f"[{c}]" for c in STAT_COLUMNS)} FROM {schema}.[MonsterInfo] '
                      'WHERE Class=? AND Variation=? AND Difficulty=-1', (cls, variation)).fetchone()
    theirs = next((r for r in na_rows if r.get('Class') == cls and r.get('Variation') == variation and r.get('Difficulty') == -1), None)
    if not mine or not theirs:
        raise StageImportError(f'scale_from {cls} {variation} is not on both sides')
    return {c: mine[i] / theirs[c] for i, c in enumerate(STAT_COLUMNS) if theirs.get(c)}


def counterpart_name(item: str, replace: list) -> str | None:
    """The 1.69 item an imported one is modelled on (`greatsword_dullahan` -> `greatsword_lughlamhfada`)."""
    name = item
    for old, new in replace or []:
        name = name.replace(old, new)
    return None if name == item else name


def counterpart_requirements(db: sqlite3.Connection, item: str, replace: list) -> tuple | None:
    """ClassRestriction, RequiredSkill and RequiredSkillRank of the item the 1.69 (or a laboratory layer) has under
    the replaced name."""
    name = counterpart_name(item, replace)
    if name is None:
        return None
    return db.execute(f'SELECT {",".join(f"[{c}]" for c in REQUIREMENT_COLUMNS)} FROM ItemClassInfo WHERE ItemClass=?',
                      (name,)).fetchone()


def scaled_variable_stat(spec: str, mold: dict, part: dict) -> str:
    """A mold part's VariableStat with each amount in proportion to the part's own stat (Regina chest part: DEF 793,
    "DEF(139)"; a part with DEF 997 gets "DEF(175)"). Percentages stay; a stat the part lacks is left out."""
    out = []
    for entry in filter(None, spec.split(':')):
        name, _, rest = entry.partition('(')
        base, own = mold.get(name) or 0, part.get(name) or 0
        if not own:
            continue
        tokens = []
        for token in filter(None, rest.rstrip(')').split('|')):
            if '%' in token or not base:
                tokens.append(token)
                continue
            amount = int(token)
            scaled = round(amount * own / base) or (1 if amount > 0 else -1)
            tokens.append(str(scaled))
        out.append(f'{name}({"|".join(tokens)})')
    return ':'.join(out)


def variable_stat_rows(db: sqlite3.Connection, cols: list[str], parts: list[tuple], mold: list) -> list[tuple]:
    """VariableStatInfo rows of imported parts that have none, from the mold part of each (`part_mold` name
    replacements: combine_apart1_upper_lv95_dullahan_5_1 -> combine_apart1_upper_lv90_regina_5_1)."""
    target = columns(db, 'VariableStatInfo')
    if not target or not mold:
        return []
    part_cols = columns(db, 'CombineCraftPartsInfo')
    rows = []
    for values in (dict(zip(cols, row)) for row in parts):
        item = values['ItemClass']
        name = counterpart_name(item, mold)
        if name is None or db.execute('SELECT 1 FROM [VariableStatInfo] WHERE ItemClass=?', (item,)).fetchone():
            continue
        spec = db.execute('SELECT VariableStat FROM [VariableStatInfo] WHERE ItemClass=?', (name,)).fetchone()
        base = db.execute('SELECT * FROM [CombineCraftPartsInfo] WHERE ItemClass=?', (name,)).fetchone()
        if not spec or not spec[0] or base is None:
            continue
        scaled = scaled_variable_stat(spec[0], dict(zip(part_cols, base)), values)
        if scaled:
            row = {'ItemClass': item, 'VariableStat': scaled}
            rows.append(tuple(row.get(c) for c in target))
    return rows


def trade_pair(category: str | None, main: str | None, sub: str | None, known: set[tuple]) -> tuple:
    """An item's marketplace category in the 1.69 form. The NA files armour by slot (TUNIC / PLATEARMOR) and outfits
    under DRESSUP; the 1.69 by kind (PLATEARMOR / PLATEARMOR_TUNIC) and under AVATAR. A pair the 1.69 has stays;
    without it the panel's categories and the marketplace do not list the item (operator report of 2026-12-22)."""
    if not known or (main, sub) in known:
        return main, sub
    for candidate in ((sub, f'{sub}_{main}'), ('AVATAR', category)):
        if candidate in known:
            return candidate
    return main, sub


def converted(db: sqlite3.Connection, imported: sqlite3.Connection, table: str, feature: str, known: set[str],
              scale: list | None = None, schema: str = 'main', changes: dict | None = None,
              counterpart: list | None = None, content: dict | None = None,
              counters: dict | None = None) -> tuple[list[str], list[tuple]]:
    """The imported rows of one table in the target's columns, without the keys the target already has.

    content options: `category_map` (NA item category -> 1.69 ItemClassInfo columns), `row_counterpart` (name
    replacements naming the 1.69 row whose values fill the columns the NA lacks, by table) and `column_values`
    (table -> column -> value for every imported row). `counters` carries the numbers and shop orders given to
    the rows of earlier contents (one call per content and table)."""
    content = content or {}
    counters = {} if counters is None else counters
    target = columns(db, table, schema)
    if not target or not imported.execute('SELECT 1 FROM sqlite_master WHERE name=?', (table,)).fetchone():
        return target, []
    cursor = imported.execute(f'SELECT * FROM [{table}]')
    renamed = RENAMED.get(table, {})
    source = [next((t for t, s in renamed.items() if s == c[0]), c[0]) for c in cursor.description]
    na_rows = [dict(zip(source, r)) for r in cursor.fetchall()]
    defaults = _defaults(db, table, schema, [c for c in target if c not in source])
    text_bools, int_bools = _bool_forms(db, table, schema, [c for c in target if c in source])
    key = [k for k in KEYS[table] if k in target]
    # Items and crafts: a laboratory layer's view (an imported class already has draker_dullahan) counts as present.
    source_ref = f'[{table}]' if table in LAYERED_TABLES else f'{schema}.[{table}]'
    present = {tuple(r) for r in db.execute(f'SELECT {",".join(f"[{k}]" for k in key)} FROM {source_ref}')}
    number = NUMBERED.get(table)
    next_number = max(db.execute(f'SELECT max([{number}]) FROM {source_ref}').fetchone()[0] or 0,
                      counters.get((table, number), 0)) if number else 0
    shop_orders = (dict(db.execute(f'SELECT ShopID, max([Order]) FROM {source_ref} GROUP BY ShopID'))
                   if table == 'CraftShopInfo' else {})
    for (kind, shop), last in counters.items():
        if kind == 'CraftShopInfo.Order':
            shop_orders[shop] = max(shop_orders.get(shop) or 0, last)
    missing = [c for c in target if c not in source]
    fill_from = content.get('row_counterpart', {}).get(table)
    category = content.get('category_map', {}) if table == 'ItemClassInfo' else {}
    forced = content.get('column_values', {}).get(table, {})
    if table in QUEST_TABLES:
        quest_column = QUEST_TABLES[table]
        have_quests = {r[0] for r in db.execute(f'SELECT ID FROM {schema}.[QuestInfo]')}
    if table == 'MonsterInfo':
        # A monster the 1.69 has (class and variation) keeps its 1.69 rows; an NA Identifier the 1.69 gives
        # another monster is refused (drops and spawners name monsters by it).
        have_monsters = {tuple(r) for r in db.execute(f'SELECT Class, Variation FROM {schema}.[MonsterInfo]')}
        owners = {r[0]: (r[1], r[2]) for r in db.execute(f'SELECT Identifier, Class, Variation FROM {schema}.[MonsterInfo]')}
        numbers = {owner: number for number, owner in reversed(owners.items())}
    ratios = stat_scale(db, na_rows, scale, schema) if table == 'MonsterInfo' and scale else {}
    combined = ({r[0] for r in imported.execute('SELECT ItemClass FROM CombineCraftInfo')}
                if table == 'EquipItemInfo' and imported.execute("SELECT 1 FROM sqlite_master WHERE name='CombineCraftInfo'").fetchone()
                else set())
    part_items = ({r[0] for r in imported.execute('SELECT ItemClass FROM CombineCraftPartsInfo')}
                  if table == 'ItemClassInfo' and content.get('part_mold')
                  and imported.execute("SELECT 1 FROM sqlite_master WHERE name='CombineCraftPartsInfo'").fetchone() else set())
    trade_pairs = ({tuple(r) for r in db.execute(f'SELECT DISTINCT TradeCategory, TradeCategorySub FROM {schema}.[ItemClassInfo]')}
                   if table == 'ItemClassInfo' and {'TradeCategory', 'TradeCategorySub'} <= set(target) else set())
    rows = []
    for values in na_rows:
        if table in QUEST_TABLES and values.get(quest_column) in have_quests:
            continue
        own_difficulty = table == 'MonsterInfo' and content.get('monster_difficulty') is not None
        if table == 'MonsterInfo' and (values.get('Class'), values.get('Variation')) in have_monsters and not own_difficulty:
            continue
        out = {c: values[c] if c in values else defaults[c] for c in target}
        if own_difficulty and (number_169 := numbers.get((out['Class'], out['Variation']))) is not None:
            # the monster of the 1.69 in the difficulty of the mode: its number, and its own values where the NA has no column
            out['Identifier'] = number_169
            row = db.execute(f'SELECT * FROM {schema}.[MonsterInfo] WHERE Class=? AND Variation=? ORDER BY Difficulty=? DESC, rowid',
                             (out['Class'], out['Variation'], out['Difficulty'])).fetchone()
            out.update({c: v for c, v in zip(target, row) if c in missing})
        elif tuple(out[k] for k in key) in present:
            continue
        if table == 'MonsterInfo' and out['Identifier'] in owners and owners[out['Identifier']] != (out['Class'], out['Variation']):
            raise StageImportError(f'MonsterInfo {out["Identifier"]} is {owners[out["Identifier"]]} in the 1.69')
        if isinstance(out.get('Feature'), str) and {t.lower() for t in FEATURE_TOKEN.findall(out['Feature'])} - known:
            out['Feature'] = feature
        for c in text_bools:
            if out[c] in (0, 1):
                out[c] = 'True' if out[c] else 'False'
        for c in int_bools:
            if out[c] in ('True', 'False'):
                out[c] = int(out[c] == 'True')
        for c, ratio in ratios.items():
            if c in out and isinstance(out[c], (int, float)):
                out[c] = int(round(out[c] * ratio))
        if table == 'ItemClassInfo':
            # The NA dropped the mastery requirement and writes the class as words: the 1.69 counterpart's
            # requirement and mask when it has one, else the words' mask.
            found = counterpart_requirements(db, out['ItemClass'], counterpart)
            if found:
                out.update(dict(zip(REQUIREMENT_COLUMNS, found)))
            elif isinstance(out.get('ClassRestriction'), str) or out.get('ClassRestriction') is None:
                out['ClassRestriction'] = class_mask(values.get('ClassRestriction'))
            for c, v in category.get(values.get('Category'), {}).items():
                out[c] = v
            if out['ItemClass'] in part_items and 'MaxStack' in out:
                # a part carries its rolled bonus: it does not stack (the mold part's MaxStack, 1 in the 1.69)
                name = counterpart_name(out['ItemClass'], content['part_mold'])
                row = db.execute('SELECT MaxStack FROM [ItemClassInfo] WHERE ItemClass=?', (name,)).fetchone() if name else None
                if row:
                    out['MaxStack'] = row[0]
            if trade_pairs:
                out['TradeCategory'], out['TradeCategorySub'] = trade_pair(
                    out.get('Category'), out.get('TradeCategory'), out.get('TradeCategorySub'), trade_pairs)
        if table == 'TitleInfo':
            out['ClassRestriction'] = class_mask(values.get('ClassRestriction'))
        if table == 'EquipItemInfo' and out.get('ItemClass') in combined:
            out.update({c: 0 for c in COMBINE_STATS if c in out})
            out.update({c: None for c in COMBINE_TYPES if c in out})
        if table == 'EquipItemInfo' and 'Weight' in out and not out['Weight']:
            # The NA dropped the weight of every item (0.0): the weight of the 1.69 counterpart, when it has one.
            name = counterpart_name(str(out['ItemClass']), counterpart)
            row = db.execute('SELECT Weight FROM [EquipItemInfo] WHERE ItemClass=?', (name,)).fetchone() if name else None
            if row and row[0]:
                out['Weight'] = row[0]
        if fill_from and missing:
            # columns the NA lacks (CombineCraftPartsInfo EnchantMaxLevel, ExtractPrice...) from the 1.69 row of the
            # counterpart (combine_wpart1_lv95_dullahan_5_1 -> combine_wpart1_lv90_lughlamhfada_5_1)
            name = str(out[key[0]])
            for old, new in fill_from:
                name = name.replace(old, new)
            row = db.execute(f'SELECT {",".join(f"[{c}]" for c in missing)} FROM {source_ref} WHERE [{key[0]}]=?',
                             (name,)).fetchone()
            if row is not None and name != out[key[0]]:
                out.update(dict(zip(missing, row)))
        if number:
            next_number += 1
            out[number] = counters[(table, number)] = next_number
        if table == 'CraftShopInfo':
            shop_orders[out['ShopID']] = (shop_orders.get(out['ShopID']) or 0) + 1
            out['Order'] = counters[('CraftShopInfo.Order', out['ShopID'])] = shop_orders[out['ShopID']]
        for c, v in forced.items():
            if c not in out:
                raise StageImportError(f'{table} has no column {c}')
            out[c] = v
        # Laboratory values of one imported row (content `set`: table -> first key value -> columns).
        for c, v in (changes or {}).get(str(out[key[0]]), {}).items():
            if c not in out:
                raise StageImportError(f'{table} has no column {c}')
            out[c] = v
        rows.append(tuple(out[c] for c in target))
    return target, rows


# ---------------------------------------------------------------- written rows

def written_rows(db: sqlite3.Connection, spec: dict, schema: str = 'main', added_items: set[str] = frozenset()) -> dict[str, list[tuple]]:
    """Added rows of the written tables, in the target's columns."""
    out: dict[str, list[tuple]] = collections.defaultdict(list)
    have = {t for t in WRITTEN if columns(db, t, schema)}
    if 'FeatureMatrix' in have:
        cols = columns(db, 'FeatureMatrix', schema)
        present = {r[0] for r in db.execute(f'SELECT Feature FROM {schema}.[FeatureMatrix]')}
        for row in spec.get('feature_rows', []):
            if row['Feature'] in present:
                continue
            template = db.execute(f'SELECT * FROM {schema}.[FeatureMatrix] WHERE Feature=?', (row['template'],)).fetchone()
            if template is None:
                raise StageImportError(f'FeatureMatrix has no template {row["template"]}')
            # `enabled: false`: the row exists (the token is known, its rows stay hidden) with no region value.
            on = row.get('enabled', True)
            # `value`: a number the feature carries (a limit) in the regions the template has.
            out['FeatureMatrix'].append(tuple(row['Feature'] if c == 'Feature' else (row.get('value', v) if on and v is not None else None)
                                              for c, v in zip(cols, template)))
            present.add(row['Feature'])
    if 'StatusEffectGroupInfo' in have:
        cols = columns(db, 'StatusEffectGroupInfo', schema)
        for row in spec.get('status_effects', []):
            rows = db.execute(f'SELECT * FROM {schema}.[StatusEffectGroupInfo] WHERE Type=?', (row['template'],)).fetchall()
            if not rows or not set(row['set']) <= set(cols):
                raise StageImportError(f"StatusEffectGroupInfo has no template {row['template']} or no column of {row['Type']}")
            if db.execute(f'SELECT 1 FROM {schema}.[StatusEffectGroupInfo] WHERE Type=?', (row['Type'],)).fetchone():
                continue
            changes = {'Type': row['Type'], **row['set']}
            out['StatusEffectGroupInfo'] += [tuple(changes.get(c, v) for c, v in zip(cols, values)) for values in rows]
    for boxes in spec.get('boxes', []):
        for table, key, given in (('RandomItemV2', 'ItemClass', 'RandomItemID'), ('RandomItemV2Recipe', 'RandomItemID', 'ItemClass')):
            if table not in have:
                continue
            cols = columns(db, table, schema)
            rows = db.execute(f'SELECT * FROM {schema}.[{table}] WHERE [{key}]=?', (boxes['template'],)).fetchall()
            if len(rows) != 1:
                raise StageImportError(f'{table}: {boxes["template"]} is not a box of one item')
            for box, item in boxes['items'].items():
                values = {key: box, given: box if table == 'RandomItemV2' else item}
                out[table].append(tuple(values.get(c, v) for c, v in zip(cols, rows[0])))
    if {'QuestSettingsConditionInfo', 'QuestSettingsInfo'} <= have:
        condition = db.execute(f'SELECT max(ConditionID) FROM {schema}.[QuestSettingsConditionInfo]').fetchone()[0] or 0
        for entry in spec.get('quest_settings', []):
            condition += 1
            for table, name, pairs in (('QuestSettingsConditionInfo', 'Condition', entry['when']), ('QuestSettingsInfo', 'Key', entry['settings'])):
                row = (db.execute(f'SELECT max(RowID) FROM {schema}.[{table}]').fetchone()[0] or 0) + len(out[table])
                for i, (key, value) in enumerate(pairs.items(), 1):
                    values = {'RowID': row + i, 'ConditionID': condition, name: key, 'Value': value}
                    out[table].append(tuple(values.get(c) for c in columns(db, table, schema)))
    for sector in spec.get('sectors', []):
        if 'Sectors' in have:
            cols = columns(db, 'Sectors', schema)
            values = {'QuestID': sector['quest'], 'Sequence': sector.get('sequence', 1), 'SectorID': sector['sector'],
                      'BSPName': sector['bsp'], 'SubSector': None, 'Weight': sector.get('weight', 100),
                      'MinPropItemNum': sector.get('prop_items', [0, 0])[0],
                      'MaxPropItemNum': sector.get('prop_items', [0, 0])[1], 'GoldDropTotal': sector.get('gold_total', 0),
                      'GoldDropPerProp': sector.get('gold_per_prop', 0)}
            if db.execute(f'SELECT 1 FROM {schema}.[Sectors] WHERE SectorID=?', (sector['sector'],)).fetchone():
                raise StageImportError(f'Sector {sector["sector"]} already exists')
            out['Sectors'].append(tuple(values.get(c) for c in cols))
        if 'SectorGroupInfo' in have:
            cols = columns(db, 'SectorGroupInfo', schema)
            for group in sector.get('groups', []):
                values = {'QuestID': sector['quest'], 'Feature': None, **group}
                out['SectorGroupInfo'].append(tuple(values.get(c) for c in cols))
        if 'Entity' in have:
            entities = sector_entities(sector)
            if 'same_as' in sector:
                entities = [[list(a) for a in db.execute(f'SELECT Name, Value FROM {schema}.[EntityAttribute] WHERE EntityID=? '
                                                         'ORDER BY rowid', (row[0],))]
                            for row in db.execute(f'SELECT ID FROM {schema}.[Entity] WHERE SectorID=? ORDER BY ID',
                                                  (sector['same_as'],))]
                if not entities:
                    raise StageImportError(f'Sector {sector["sector"]}: there is no sector {sector["same_as"]}')
                entities = with_swap(sector, entities) + list(sector.get('add_entities', []))
            for i, entity in enumerate(entities):
                identifier = ENTITY_BASE + sector['sector'] * 1000 + i
                out['Entity'].append((identifier, sector['sector']))
                out['EntityAttribute'] += [(identifier, name, value) for name, value in entity]
    if 'MonsterDropItemInfo' in have:
        cols = columns(db, 'MonsterDropItemInfo', schema)
        items = {r[0] for r in db.execute('SELECT ItemClass FROM ItemClassInfo')} | set(added_items)  # with this layer's items
        for drop in ({**d, 'monster': m} for d in spec.get('drops', []) for m in drop_monsters(d)):
            if db.execute(f'SELECT 1 FROM {schema}.[MonsterDropItemInfo] WHERE MonsterID=?', (drop['monster'],)).fetchone():
                raise StageImportError(f'Monster {drop["monster"]} already has drops')
            template = db.execute(f'SELECT * FROM {schema}.[MonsterDropItemInfo] WHERE MonsterID=? ORDER BY rowid',
                                  (drop['template'],)).fetchall()
            if not template:
                raise StageImportError(f'Template monster {drop["template"]} has no drops')
            for row in template:
                values = dict(zip(cols, row))
                item = str(values['ItemClassEX'])
                for old, new in drop.get('replace', []):
                    item = item.replace(old, new)
                own = item == values['ItemClassEX']
                if (own and not (drop.get('keep') and re.search(drop['keep'], item))) or item.split('[')[0] not in items:
                    continue  # the template's own item (`keep` names the shared ones), or a grade the content lacks
                values.update({'MonsterID': drop['monster'], 'QuestID': drop.get('quest', values['QuestID']), 'ItemClassEX': item})
                out['MonsterDropItemInfo'].append(tuple(values[c] for c in cols))
            # Items the template has no counterpart for, in each of the template's difficulties.
            first = dict(zip(cols, template[0]))
            for difficulty in dict.fromkeys(dict(zip(cols, r))['Difficulty'] for r in template):
                for item, weight in drop.get('extra', []):
                    if item.split('[')[0] not in items:
                        raise StageImportError(f'Drop item {item} is not in ItemClassInfo')
                    values = {**first, 'MonsterID': drop['monster'], 'QuestID': drop.get('quest', first['QuestID']),
                              'Difficulty': difficulty, 'ItemClassEX': item, 'Weight': weight, 'Feature': None}
                    out['MonsterDropItemInfo'].append(tuple(values[c] for c in cols))
    # 1.69 parts without a bonus (`part_molds`: the Lugh's, whose VariableStatInfo rows the 1.69 lacks, so neither
    # the game nor the panel accepts them): from the mold part, as for the imported parts.
    cols = columns(db, 'CombineCraftPartsInfo', schema)
    for entry in spec.get('part_molds', []) if cols else []:
        pattern = re.compile(entry['parts'])
        parts = [r for r in db.execute(f'SELECT * FROM {schema}.[CombineCraftPartsInfo]')
                 if pattern.search(r[cols.index('ItemClass')] or '')]
        out['VariableStatInfo'] += variable_stat_rows(db, cols, parts, entry['mold'])
    return out


def overrides(spec: dict) -> dict:
    return {'feature_values': spec.get('feature_values', {}), 'level_exp': spec.get('level_exp')}


def _apply_overrides(db: sqlite3.Connection, spec: dict, table_ref: dict[str, str]) -> None:
    """FeatureMatrix value changes (every column holding `from` gets `to`) and LevelUpExpInfo rows switched on."""
    if 'FeatureMatrix' in table_ref:
        cols = [c for c in columns(db, 'FeatureMatrix', 'main') if c != 'Feature']
        for feature, change in spec.get('feature_values', {}).items():
            for c in cols:
                db.execute(f'UPDATE {table_ref["FeatureMatrix"]} SET [{c}]=? WHERE Feature=? AND [{c}]=?',
                           (change['to'], feature, change['from']))
    level = spec.get('level_exp')
    if level and 'LevelUpExpInfo' in table_ref:
        db.executemany(f'UPDATE {table_ref["LevelUpExpInfo"]} SET Feature=? WHERE Level=? AND Feature=?',
                       [(level['feature'], n, level.get('from', 'Disable')) for n in level['levels']])


# ---------------------------------------------------------------- server overlay and client copy

def imported_rows(db: sqlite3.Connection, paths: list[Path], spec: dict, schema: str = 'main') -> dict[str, list[tuple]]:
    known = ({r[0].lower() for r in db.execute(f'SELECT Feature FROM {schema}.[FeatureMatrix]') if r[0]}
             if columns(db, 'FeatureMatrix', schema) else set())
    known |= {r['Feature'].lower() for r in spec.get('feature_rows', [])}
    out: dict[str, list[tuple]] = collections.defaultdict(list)
    modes: list[tuple] = []  # MonsterInfo rows of a mode's own difficulty, in place of anyone else's
    counters: dict = {}
    given: dict[str, set[tuple]] = collections.defaultdict(set)
    for path in paths:
        with closing(sqlite3.connect(f'file:{path}?mode=ro', uri=True)) as imported:
            meta = dict(imported.execute('SELECT key, value FROM _meta'))
            content = next((c for c in spec.get('contents', []) if c['slug'] == meta['slug']), {})
            for table in KEYS:
                cols, rows = converted(db, imported, table, meta['feature'], known, content.get('scale_from'), schema,
                                       content.get('set', {}).get(table), content.get('counterpart'), content, counters)
                # two contents may bring the same row (npc_creta ice_boss, of EP7 and of Hidden Path): the first one stays
                if table == 'MonsterInfo' and content.get('monster_difficulty') is not None:
                    modes += rows
                    continue
                key = [cols.index(k) for k in KEYS[table] if k in cols]
                rows = [r for r in rows if tuple(r[k] for k in key) not in given[table]]
                given[table] |= {tuple(r[k] for k in key) for r in rows}
                out[table] += rows
                if table == 'CombineCraftPartsInfo' and schema == 'main':
                    out['VariableStatInfo'] += variable_stat_rows(db, cols, rows, content.get('part_mold'))
    if modes:
        cols = columns(db, 'MonsterInfo', schema)
        who, number = [cols.index(c) for c in MODE_KEY], cols.index('Identifier')
        numbers = {tuple(r[i] for i in who[:2]): r[number] for r in out['MonsterInfo']}
        own = {tuple(r[i] for i in who) for r in modes}
        for row in modes:  # spawners and drops name the monster by its number
            if numbers.get(monster := tuple(row[i] for i in who[:2]), row[number]) != row[number]:
                raise StageImportError(f'MonsterInfo: two numbers for {monster}')
        out['MonsterInfo'] = [r for r in out['MonsterInfo'] if tuple(r[i] for i in who) not in own] + modes
    return out


def replaced_monsters(db: sqlite3.Connection, rows: list[tuple], source: str) -> list[tuple]:
    """(Class, Variation, Difficulty) of the added rows that the table already has: the rows of a mode's difficulty."""
    if not rows:
        return []
    cols = columns(db, 'MonsterInfo')
    who = [cols.index(c) for c in MODE_KEY]
    have = {tuple(r) for r in db.execute(f'SELECT {",".join(MODE_KEY)} FROM {source}')}
    return sorted({tuple(r[i] for i in who) for r in rows} & have)


def install_server(db: sqlite3.Connection, paths: list[Path] | None = None, spec: dict | None = None) -> dict:
    """TEMP views in front of the server content (after content_additions and class_imports): each touched
    table is copied as the current view shows it, changed and extended, and the view reads the copy."""
    spec = load_spec() if spec is None else spec
    paths = load_imports() if paths is None else paths
    added = imported_rows(db, paths, spec)
    for table, rows in written_rows(db, spec, added_items={r[0] for r in added.get('ItemClassInfo', [])}).items():
        added[table] += rows
    touched = {t for t, r in added.items() if r}
    if spec.get('feature_values'):
        touched.add('FeatureMatrix')
    if spec.get('level_exp'):
        touched.add('LevelUpExpInfo')
    views = {r[0] for r in db.execute("SELECT name FROM temp.sqlite_master WHERE type='view'")}
    changed = {t for t, on in (('FeatureMatrix', spec.get('feature_values')), ('LevelUpExpInfo', spec.get('level_exp'))) if on}
    replaced = replaced_monsters(db, added.get('MonsterInfo', []), '[MonsterInfo]')
    if replaced:
        changed.add('MonsterInfo')
    refs, appended = {}, []
    for table in sorted(touched):
        if not columns(db, table):
            continue
        cols = columns(db, table)
        if table not in views and table not in changed:
            # Rows only added: the original table, then a TEMP table of the added rows (no copy of Entity's rows).
            db.execute(f'CREATE TEMP TABLE [_stage_{table}] AS SELECT * FROM main.[{table}] WHERE 0')
            db.executemany(f'INSERT INTO temp.[_stage_{table}] VALUES ({",".join("?" * len(cols))})', added.get(table, []))
            db.execute(f'CREATE TEMP VIEW [{table}] AS SELECT * FROM main.[{table}] UNION ALL SELECT * FROM temp.[_stage_{table}]')
            appended.append(table)
            continue
        db.execute(f'CREATE TEMP TABLE [_stage_{table}] AS SELECT * FROM [{table}]')
        if table in views:
            db.execute(f'DROP VIEW temp.[{table}]')
        refs[table] = f'temp.[_stage_{table}]'
    _apply_overrides(db, spec, refs)
    if replaced:
        db.executemany(f'DELETE FROM {refs["MonsterInfo"]} WHERE Class=? AND Variation=? AND Difficulty=?', replaced)
    for table, ref in refs.items():
        cols = columns(db, table)
        db.executemany(f'INSERT INTO {ref} VALUES ({",".join("?" * len(cols))})', added.get(table, []))
        db.execute(f'CREATE TEMP VIEW [{table}] AS SELECT * FROM {ref}')
    db.commit()
    return {t: len(added.get(t, [])) for t in sorted(set(refs) | set(appended))}


def apply_client(db: sqlite3.Connection, original: sqlite3.Connection | None, paths: list[Path] | None = None,
                 spec: dict | None = None) -> dict:
    """The client copy's heroes.db3: each table this layer touches comes back to its rows in `original` (the
    copy before laboratory changes), then gets the changes and the added rows. Run after class_imports, whose
    tables (FeatureMatrix) it leaves to that restore: the changes here are idempotent."""
    spec = load_spec() if spec is None else spec
    paths = load_imports() if paths is None else paths
    report = {}
    if original is not None:
        import class_imports  # noqa: PLC0415 (it restores and refills its own tables, FeatureMatrix among them)
        for table in (t for t in TABLES if t not in class_imports.TABLES and t not in class_imports.SHARED_TABLES):
            if columns(db, table) and columns(original, table):
                cols = columns(db, table)
                db.execute(f'DELETE FROM main.[{table}]')
                db.executemany(f'INSERT INTO main.[{table}]({",".join(f"[{c}]" for c in cols)}) VALUES({",".join("?" * len(cols))})',
                               original.execute(f'SELECT {",".join(f"[{c}]" for c in cols)} FROM main.[{table}]'))
    added = imported_rows(db, paths, spec)
    for table, rows in written_rows(db, spec, added_items={r[0] for r in added.get('ItemClassInfo', [])}).items():
        added[table] += rows
    _apply_overrides(db, spec, {t: f'main.[{t}]' for t in ('FeatureMatrix', 'LevelUpExpInfo') if columns(db, t)})
    if columns(db, 'MonsterInfo'):
        db.executemany('DELETE FROM main.[MonsterInfo] WHERE Class=? AND Variation=? AND Difficulty=?',
                       replaced_monsters(db, added.get('MonsterInfo', []), 'main.[MonsterInfo]'))
    for table, rows in added.items():
        cols = columns(db, table)
        if cols and rows:
            db.executemany(f'INSERT INTO main.[{table}]({",".join(f"[{c}]" for c in cols)}) VALUES({",".join("?" * len(cols))})', rows)
        report[table] = len(rows) if cols else 0
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--content', required=True, help='slug in stage_additions.json')
    parser.add_argument('--na-database', type=Path, default=NA_DATABASE)
    parser.add_argument('--out', type=Path, default=IMPORTS)
    args = parser.parse_args()
    import content_additions  # noqa: PLC0415
    try:
        print(json.dumps(build(args.content, load_spec(), args.na_database, content_additions.SERVER_DATABASE, args.out)))
    except (StageImportError, sqlite3.Error, OSError) as error:
        print(json.dumps({'built': False, 'error': str(error)}))
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
