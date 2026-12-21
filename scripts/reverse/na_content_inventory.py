"""Inventário, só leitura, do conteúdo do cliente NA que falta no laboratório 1.69.

Para cada conteúdo de CONTENTS (scripts/reverse/na_content_catalog.py) cruza:
  - o heroes.db3 do NA (fases, objetivos, monstros, itens, itens-chave de drop, linhas por tabela);
  - os arquivos extraídos do NA contra os do laboratório (o que falta, tamanho, modelos v45, VMT heroes_pbs);
  - o lump de entidades de cada BSP do NA (mapas que citam o chefe, pontos de spawn e gatilhos);
  - scripts/npc_variations.txt dos dois clientes (variações, modelos);
  - as strings dos server.dll/client.dll de 32 bits (classes nativas e eventos que o 1.69 não tem);
  - os textos em inglês dos dois clientes.
e grava um documento por conteúdo em docs/future/na-content/, mais o índice README.md.

Nada é copiado nem alterado nas fontes. Os índices pesados ficam em .cache/na-content (apagar para refazer).

Uso: python -s -E scripts/reverse/na_content_inventory.py [slug ...]
"""
from __future__ import annotations

import collections
import fnmatch
import os
import pickle
import re
import sqlite3
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from na_content_catalog import CONTENTS, GROUPS  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
NA_ROOT = Path('F:/Games/vindictus/hfsExtracted')
NA_DB = NA_ROOT / 'sqlite' / 'heroes.db3'
NA_BIN32 = Path('F:/Games/vindictus/appdata/en-US/bin')
LAB_ROOT = ROOT / '.cache' / 'play-client' / 'hfs_extracted'
LAB_DB = ROOT / '.cache' / 'play-client' / 'sql' / 'heroes.db3'
LAB_BIN = ROOT / '.cache' / 'play-client' / 'bin'
SERVER_DB = ROOT.parent / 'ServidorVindictus' / 'Server' / 'zh-tw-x-gm' / 'Bin' / 'heroesContents.db3'
CACHE = ROOT / '.cache' / 'na-content'
OUT = ROOT / 'docs' / 'future' / 'na-content'

NATIVE_TOKEN = re.compile(r'^(?:ACT|AE|COND|SCHED|TASK)_[A-Z0-9_]+$')
SERVER_ENTITY_CLASSES = ('npc_template_maker', 'unique_npc_template_maker', 'named_boss_npc_template_maker',
                         'trigger_once', 'trigger_multiple', 'math_counter', 'trigger_sector_move', 'random_box',
                         'treasure_box', 'mining_rock', 'gathering_rock', 'scriptable_monster_event', 'trigger_respawn')
EVENT_MAP = re.compile(r'^(hw_|start_|teaser|.*_teaser|.*_promotion|tutorial|s2_startcut|game_start|3_game_start|lobby_beautyshop)')


def cached(name, build):
    CACHE.mkdir(parents=True, exist_ok=True)
    path = CACHE / f'{name}.pkl'
    if path.exists():
        with open(path, 'rb') as file:
            return pickle.load(file)
    value = build()
    with open(path, 'wb') as file:
        pickle.dump(value, file)
    return value


def read_only(path) -> sqlite3.Connection:
    return sqlite3.connect(f'file:{Path(path).as_posix()}?mode=ro', uri=True)


def walk(root) -> dict[str, int]:
    out = {}
    root = str(root)
    for folder, _, names in os.walk(root):
        rel = os.path.relpath(folder, root).replace('\\', '/').lower()
        for name in names:
            try:
                size = os.path.getsize(os.path.join(folder, name))
            except OSError:
                size = 0
            out[(rel + '/' + name.lower()).removeprefix('./')] = size
    return out


def entity_lump(path) -> str:
    with open(path, 'rb') as file:
        head = file.read(8 + 64 * 16)
        if head[:4] != b'VBSP':
            return ''
        offset, length = struct.unpack_from('<ii', head, 8)
        file.seek(offset)
        return file.read(length).rstrip(b'\0').decode('latin-1')


def build_lumps():
    folder = NA_ROOT / 'maps'
    return {name[:-4].lower(): entity_lump(folder / name) for name in sorted(os.listdir(folder))
            if name.lower().endswith('.bsp')}


def strings(path) -> str:
    with open(path, 'rb') as file:
        data = file.read()
    return '\n'.join(m.group().decode('ascii') for m in re.finditer(rb'[\x20-\x7e]{4,200}', data))


def build_dll():
    return {'lab_server': strings(LAB_BIN / 'server.dll'), 'lab_client': strings(LAB_BIN / 'client.dll'),
            'na_server': strings(NA_BIN32 / 'server.dll'), 'na_client': strings(NA_BIN32 / 'client.dll'),
            'na64_server': strings(ROOT / '.cache' / 'bin_x64' / 'server.dll')}


def text_table(path) -> dict[str, str]:
    with open(path, 'rb') as file:
        text = file.read().decode('utf-16', errors='replace')
    out = {}
    for line in text.splitlines():
        found = re.match(r'\s*"([^"]+)"\s+"(.*)"\s*$', line)
        if found:
            out[found.group(1).upper()] = found.group(2)
    return out


def build_text():
    return {'na': text_table(NA_ROOT / 'resource/localized_text/english/heroes_text_english.txt'),
            'lab': text_table(LAB_ROOT / 'resource/localized_text/english_eu/heroes_text_english_eu.txt')}


def key_values(text: str) -> dict:
    """KeyValues em dicionários aninhados; chave repetida: o último escalar vence, blocos são mesclados."""
    lines = []
    for line in text.splitlines():
        cut = line.find('//')
        while cut >= 0 and line.count('"', 0, cut) % 2:
            cut = line.find('//', cut + 2)
        lines.append(line if cut < 0 else line[:cut])
    tokens = re.findall(r'"((?:[^"\\]|\\.)*)"|([{}])|([^\s"{}]+)', '\n'.join(lines))
    root: dict = {}
    stack = [root]
    key = None
    for quoted, brace, bare in tokens:
        if brace == '{':
            child = stack[-1].get(key) if isinstance(stack[-1].get(key), dict) else {}
            stack[-1][key if key is not None else ''] = child
            stack.append(child)
            key = None
        elif brace == '}':
            if len(stack) > 1:
                stack.pop()
            key = None
        else:
            token = quoted if not bare else bare
            if key is None:
                key = token
            else:
                stack[-1][key] = token
                key = None
    return root


def variations(path) -> dict:
    with open(path, encoding='latin-1') as file:
        tree = key_values(file.read())
    tree = tree.get('npc_variations', tree)
    out = {}
    for cls, block in tree.items():
        if not isinstance(block, dict):
            continue
        out[cls.lower()] = {name.lower(): {k: v for k, v in body.items() if isinstance(v, str) and k in ('model', 'npc_name', 'base')}
                            for name, body in block.items() if isinstance(body, dict)}
    return out


def build_variations():
    return {'na': variations(NA_ROOT / 'scripts/npc_variations.txt'), 'lab': variations(LAB_ROOT / 'scripts/npc_variations.txt')}


class Sources:
    def __init__(self):
        files = cached('files', lambda: {'na': walk(NA_ROOT), 'lab': walk(LAB_ROOT)})
        self.na_files, self.lab_files = files['na'], files['lab']
        self.lumps = cached('lumps', build_lumps)
        self.lab_maps = {k.split('/')[1] for k in self.lab_files if k.startswith('maps/') and k.endswith('.bsp')}
        self.dll = cached('dll', build_dll)
        text = cached('text', build_text)
        self.na_text, self.lab_text = text['na'], text['lab']
        var = cached('variations', build_variations)
        self.na_var, self.lab_var = var['na'], var['lab']
        self.na, self.lab, self.server = read_only(NA_DB), read_only(LAB_DB), read_only(SERVER_DB)
        for db in (self.na, self.lab, self.server):
            db.row_factory = sqlite3.Row
        self.na_tables = self.tables(self.na)
        self.lab_tables = self.tables(self.lab)
        self.server_tables = self.tables(self.server)
        self.lab_equip = {r[0] for r in self.lab.execute('select distinct EquipClass from EquipItemInfo')}
        self.lab_items = {r[0].lower() for r in self.lab.execute('select ItemClass from ItemClassInfo')}
        self.server_quests = {r[0] for r in self.server.execute('select ID from QuestInfo')}
        self.server_sectors = collections.defaultdict(list)
        for row in self.server.execute('select QuestID, Sequence, BSPName from Sectors order by QuestID, Sequence'):
            self.server_sectors[row[0]].append((row[1], row[2]))
        self.lab_native = {m.group(1).replace('_', '').lower() for m in re.finditer(r'\.\?AVCNPC_(\w+?)@@', self.dll['lab_server'])}
        self.na_native = {m.group(1).replace('_', '').lower() for name in ('na_server', 'na64_server')
                          for m in re.finditer(r'(?:CNPC|DT_NPC)_([A-Za-z0-9_]+)', self.dll[name])}
        self.lab_strings = self.dll['lab_server'] + '\n' + self.dll['lab_client']
        self.scan = cached('scan', dict)
        self.scripts = {}
        self.meta = cached('meta', dict)
        self.dirty = False

    @staticmethod
    def tables(db):
        return {r[0]: [c[1] for c in db.execute(f'pragma table_info("{r[0]}")')]
                for r in db.execute("select name from sqlite_master where type='table'")}

    def save(self):
        if self.dirty:
            for name, value in (('scan', self.scan), ('meta', self.meta)):
                with open(CACHE / f'{name}.pkl', 'wb') as file:
                    pickle.dump(value, file)

    def table_rows(self, term: str) -> dict[str, int]:
        """Linhas de cada tabela do NA com o termo em qualquer coluna."""
        if term not in self.scan:
            found = {}
            for table, columns in self.na_tables.items():
                where = ' or '.join(f'cast("{c}" as text) like ?' for c in columns)
                count = self.na.execute(f'select count(*) from "{table}" where {where}', [f'%{term}%'] * len(columns)).fetchone()[0]
                if count:
                    found[table] = count
            self.scan[term] = found
            self.dirty = True
        return self.scan[term]

    def file_meta(self, rel: str):
        """Versão do .mdl ou shader do .vmt de um arquivo do NA."""
        if rel not in self.meta:
            value = None
            try:
                if rel.endswith('.mdl'):
                    with open(NA_ROOT / rel, 'rb') as file:
                        head = file.read(8)
                    value = struct.unpack_from('<i', head, 4)[0] if len(head) == 8 else None
                elif rel.endswith('.vmt'):
                    with open(NA_ROOT / rel, encoding='latin-1') as file:
                        found = re.match(r'(?:\s|//[^\n]*\n)*"?([A-Za-z_0-9]+)"?', file.read(400))
                    value = found.group(1).lower() if found else None
            except OSError:
                value = None
            self.meta[rel] = value
            self.dirty = True
        return self.meta[rel]

    def name(self, *keys) -> str:
        for key in keys:
            value = self.na_text.get(key.upper())
            if value and value not in ('0', 'N/A'):
                return value
        return ''


def table(header, rows) -> str:
    if not rows:
        return '_Nada encontrado._\n'
    out = ['| ' + ' | '.join(header) + ' |', '|' + '---|' * len(header)]
    out += ['| ' + ' | '.join(str(c).replace('|', '\\|') for c in row) + ' |' for row in rows]
    return '\n'.join(out) + '\n'


def mib(size) -> str:
    return f'{size / 2 ** 20:.1f}'


def short(value, limit=60) -> str:
    value = '' if value is None else str(value)
    return value if len(value) <= limit else value[:limit - 1] + '…'


def squash(values, limit=12) -> str:
    values = list(values)
    return ', '.join(f'`{v}`' for v in values[:limit]) + (f' e mais {len(values) - limit}' if len(values) > limit else '')


class Content:
    def __init__(self, src: Sources, spec: dict):
        self.src, self.spec = src, spec
        self.keywords = [k.lower() for k in spec.get('keywords', [])]
        self.item_terms = [k.lower() for k in spec.get('items', self.keywords)]
        self.file_keywords = [k.lower() for k in spec.get('file_keywords', self.keywords)]
        self.quests = self.find_quests()
        self.monsters = self.find_monsters()
        self.maps = self.find_maps()

    # ---- fases
    def find_quests(self):
        pattern = self.spec.get('quests')
        if not pattern:
            return {}
        out = collections.OrderedDict()
        for row in self.src.na.execute('select * from QuestInfo order by Level, ID'):
            if re.search(pattern, row['ID']) and not re.search(self.spec.get('quests_exclude', r'$^'), row['ID']):
                entry = out.setdefault(row['ID'], {'row': row, 'features': []})
                entry['features'].append(row['Feature'] or '—')
        return out

    def main_quests(self):
        return [q for q in self.quests if not q.endswith('_equal')]

    def goals(self):
        if not self.quests:
            return []
        marks = ','.join('?' * len(self.quests))
        seen, out = set(), []
        for row in self.src.na.execute(f'select QuestID, ID, Target, TargetCount, Relation, XP, Gold, Item from QuestGoalInfo where QuestID in ({marks}) order by QuestID, ID', list(self.quests)):
            if (row['QuestID'], row['ID']) not in seen:
                seen.add((row['QuestID'], row['ID']))
                out.append(row)
        return out

    # ---- monstros
    def find_monsters(self):
        targets = collections.OrderedDict()
        for goal in self.goals():
            found = re.match(r'(?:kill|weakpoint_break)\s+(npc_[a-z0-9_]+)(?:\.\*)?\s*([a-z0-9_]+)?', (goal['Target'] or '').lower())
            if found:
                targets.setdefault((found.group(1), found.group(2)), None)
        for cls, variation in self.spec.get('monsters', []):
            targets.setdefault((cls, variation), None)
        out = []
        for cls, variation in targets:
            block = self.src.na_var.get(cls, {})
            body = block.get(variation or '', {})
            model, hops = body.get('model'), 0
            while not model and body.get('base') and hops < 6:
                body, hops = block.get(body['base'].lower(), {}), hops + 1
                model = body.get('model')
            if not model and not variation:
                model = next((b.get('model') for b in block.values() if b.get('model')), None)
            model = model.replace('\\', '/').lower() if model else None
            norm = cls.removeprefix('npc_').replace('_', '')
            out.append({'class': cls, 'variation': variation, 'model': model,
                        'lab_native': norm in self.src.lab_native, 'na_native': norm in self.src.na_native,
                        'lab_class_block': cls in self.src.lab_var,
                        'lab_variation': bool(variation) and variation in self.src.lab_var.get(cls, {}),
                        'na_variations': len(block),
                        'name': self.src.name(f'HEROES_MONSTER_{cls}_{variation}' if variation else f'HEROES_MONSTER_{cls}_GENERAL')})
        return out

    def model_dirs(self):
        return sorted({m['model'].rsplit('/', 1)[0] for m in self.monsters if m['model'] and not (m['lab_native'] and m['lab_variation'])})

    def monster_info(self, cls, variation):
        sql = 'select Identifier, Variation, Difficulty, Level, HP1, ATK, DEF, Feature from MonsterInfo where Class=?'
        args = [cls]
        if variation:
            sql += ' and Variation=?'
            args.append(variation)
        rows = self.src.na.execute(sql + ' order by Level, Difficulty', args).fetchall()
        in_server = self.src.server.execute('select count(*) from MonsterInfo where Class=?' + (' and Variation=?' if variation else ''), args).fetchone()[0]
        return rows, in_server

    def native_tokens(self):
        """Símbolos nativos do server.dll do NA (32 bits) com a palavra-chave que o server.dll 1.69 não tem."""
        out = collections.OrderedDict()
        for keyword in self.spec.get('native', self.keywords):
            upper = keyword.upper()
            found = sorted({line for line in self.src.dll['na_server'].split('\n') if upper in line and NATIVE_TOKEN.match(line)
                            and line not in self.src.dll['lab_server']})
            convars = sorted({line for line in self.src.dll['na_server'].split('\n')
                              if keyword in line and re.fullmatch(r'[a-z0-9_]+', line) and not line.startswith(('npc_', 'quest_'))
                              and line not in self.src.dll['lab_server']})
            client = sorted({line for line in self.src.dll['na_client'].split('\n')
                             if upper in line.upper() and re.fullmatch(r'(?:C_|DT_|CNPC_|C_NPC_)\w+', line) and line not in self.src.dll['lab_client']})
            out[keyword] = (found, convars, client)
        return out

    def script_tokens(self):
        """Eventos AE_ dos roteiros de animação dos modelos novos que nenhum DLL do 1.69 conhece."""
        used = collections.Counter()
        scripts = 0
        for folder in self.model_dirs():
            for rel in self.src.na_files:
                if rel.startswith(folder + '/') and rel.endswith('.txt'):
                    scripts += 1
                    try:
                        with open(NA_ROOT / rel, encoding='latin-1') as file:
                            used.update(re.findall(r'\bAE_[A-Z0-9_]+\b', file.read()))
                    except OSError:
                        pass
        missing = {t: n for t, n in used.items() if t not in self.src.lab_strings}
        return scripts, len(used), missing

    # ---- mapas
    def find_maps(self):
        names = collections.OrderedDict()
        for pattern in self.spec.get('maps', []):
            for name in sorted(self.src.lumps):
                if fnmatch.fnmatch(name, pattern.lower()):
                    names[name] = 'principal'
        for keyword in self.spec.get('map_keywords', self.keywords):
            for name, lump in self.src.lumps.items():
                if name not in names and keyword in lump.lower():
                    names[name] = 'evento/cutscene' if EVENT_MAP.match(name) else f'cita `{keyword}`'
        out = []
        for name, role in names.items():
            lump = self.src.lumps[name]
            blocks = re.findall(r'\{[^{}]*\}', lump)
            classes = collections.Counter()
            spawns, triggers = [], []
            for block in blocks:
                cls = re.search(r'"classname"\s+"([^"]*)"', block)
                cls = cls.group(1) if cls else '?'
                classes[cls] += 1
                target = re.search(r'"targetname"\s+"([^"]*)"', block)
                if target and cls == 'info_npc_spawn_destination':
                    spawns.append(target.group(1))
                if target and cls in ('trigger_once', 'trigger_multiple') and re.search(r'boss|trig', target.group(1), re.I):
                    triggers.append(target.group(1))
            extras = [rel for rel in self.src.na_files if rel.startswith('maps/') and not rel.endswith('.bsp')
                      and re.search(r'(^|/)%s(_minimap)?\.[a-z]+$' % re.escape(name), rel)]
            out.append({'name': name, 'role': role, 'size': self.src.na_files.get(f'maps/{name}.bsp', 0), 'in_lab': name in self.src.lab_maps,
                        'entities': len(blocks), 'server_entities': sum(classes[c] for c in SERVER_ENTITY_CLASSES),
                        'spawns': sorted(set(spawns)), 'triggers': sorted(set(triggers)), 'extras': sorted(extras)})
        return out

    # ---- arquivos
    def files(self):
        chosen = set()
        prefixes = []
        for folder in self.model_dirs():
            leaf = folder.rsplit('/', 1)[1]
            prefixes += [folder + '/', f'materials/models/monster/{leaf}/', f'sound/monster/{leaf}/', f'effects/monster/{leaf}/']
        for rel in self.src.na_files:
            if any(k in rel for k in self.file_keywords) or any(rel.startswith(p) for p in prefixes):
                if not rel.startswith(('maps/', 'sqlite/')):
                    chosen.add(rel)
        for row in self.supported_weapons():
            model = self.weapon_model(row)
            if model:
                stem = model.rsplit('.', 1)[0] + '.'
                chosen.update(rel for rel in self.src.na_files if rel.startswith(stem))
        for row in self.items():
            if row['Icon'] and not row['Category'].startswith('AVATAR'):
                icon = f"scaleform/item_icon/{row['Icon'].lower()}.tga"
                if icon in self.src.na_files:
                    chosen.add(icon)
        for pattern in self.spec.get('paths', []):
            chosen.update(rel for rel in self.src.na_files if fnmatch.fnmatch(rel, pattern))
        groups = collections.defaultdict(lambda: {'files': 0, 'size': 0, 'missing': 0, 'missing_size': 0, 'v45': 0, 'pbs': 0})
        for rel in chosen:
            parts = rel.split('/')
            depth = 4 if parts[0] == 'materials' and len(parts) > 4 else 3
            group = groups['/'.join(parts[:min(depth, len(parts) - 1)]) or parts[0]]
            size = self.src.na_files[rel]
            group['files'] += 1
            group['size'] += size
            if rel not in self.src.lab_files:
                group['missing'] += 1
                group['missing_size'] += size
                meta = self.src.file_meta(rel) if rel.endswith(('.mdl', '.vmt')) else None
                group['v45'] += meta == 45
                group['pbs'] += meta == 'heroes_pbs'
        return groups

    def merge_scripts(self):
        """Scripts compartilhados do NA (texto) que citam o conteúdo: precisam de mescla, não de cópia."""
        out = []
        terms = self.keywords + [m['class'] for m in self.monsters if not m['lab_class_block']]
        if not terms:
            return out
        for rel in sorted(self.src.na_files):
            if not (rel.startswith('scripts/') and rel.endswith('.txt')) or self.src.na_files[rel] > 40 * 2 ** 20:
                continue
            try:
                with open(NA_ROOT / rel, encoding='latin-1') as file:
                    lines = sum(1 for line in file if any(t in line.lower() for t in terms))
            except OSError:
                continue
            if lines:
                out.append((rel, lines, rel in self.src.lab_files))
        return out

    # ---- itens e drops
    def items(self):
        if not self.item_terms:
            return []
        where = ' or '.join('i.ItemClass like ?' for _ in self.item_terms)
        sql = ('select i.ItemClass, i.Category, i.TradeCategorySub, i.RequiredLevel, i.ClassRestriction, i.Rarity, i.Icon, e.EquipClass, e.CostumeType, e.ATK, e.MATK, e.DEF '
               f'from ItemClassInfo i left join EquipItemInfo e on e.ItemClass = i.ItemClass where {where} order by i.Category, i.ItemClass')
        seen, out = set(), []
        for row in self.src.na.execute(sql, [f'%{t}%' for t in self.item_terms]):
            if row['ItemClass'] not in seen:
                seen.add(row['ItemClass'])
                out.append(row)
        return out

    def weapon_model(self, row):
        """Modelo de uma arma: bloco do CostumeType em scripts/weapon_<tipo>.txt (ou shields.txt) do NA."""
        if not row['EquipClass'] or row['CostumeType'] is None:
            return None
        name = 'shields' if 'SHIELD' in row['EquipClass'] else 'weapon_' + row['EquipClass'].lower()
        rel = f'scripts/{name}.txt'
        if rel not in self.src.scripts:
            try:
                with open(NA_ROOT / rel, encoding='latin-1') as file:
                    self.src.scripts[rel] = file.read()
            except OSError:
                self.src.scripts[rel] = ''
        found = re.search(r'"%d"\s*\{[^{}]*?"(?:playermodel|model)"\s+"([^"]+)"' % int(row['CostumeType']), self.src.scripts[rel])
        return found.group(1).replace('\\', '/').lower() if found else None

    def supported_weapons(self):
        return [r for r in self.items() if r['Category'] in ('WEAPON', 'SHIELD', 'LARGESHIELD', 'SPELLBOOK', 'CASTLET')
                and r['EquipClass'] in self.src.lab_equip]

    def key_drops(self):
        if not self.quests or 'MonsterDropKeyItemInfo' not in self.src.na_tables:
            return {}
        out = collections.OrderedDict()
        marks = ','.join('?' * len(self.quests))
        for row in self.src.na.execute(f'select KeyItemQuestID, Difficulty, ItemClassEX from MonsterDropKeyItemInfo where KeyItemQuestID in ({marks}) order by 1, 2', list(self.quests)):
            entry = out.setdefault(row[0], collections.OrderedDict())
            entry.setdefault(row[2], set()).add(row[1])
        return out

    def table_rows(self):
        total = collections.Counter()
        for term in dict.fromkeys(self.spec.get('scan', self.keywords + ([self.spec['qprefix']] if self.spec.get('qprefix') else []))):
            for name, count in self.src.table_rows(term).items():
                total[name] = max(total[name], count)
        return total

    def texts(self):
        terms = [t.upper() for t in self.keywords + ([self.spec['qprefix']] if self.spec.get('qprefix') else [])]
        keys = [k for k in self.src.na_text if any(t in k for t in terms)] if terms else []
        story = self.spec.get('story')
        stories = sorted({k.split('_XML')[0].removeprefix('HEROES_STORYLINE_') for k in self.src.na_text
                          if story and k.startswith(f'HEROES_STORYLINE_{story.upper()}') and '_XML' in k})
        story_keys = sum(1 for k in self.src.na_text if story and (k.startswith(f'HEROES_STORYLINE_{story.upper()}') or k.startswith(f'GAMEUI_HEROES_STORY_{story.upper()}')))
        return len(keys), sum(1 for k in keys if k not in self.src.lab_text), stories, story_keys

    # ---- documento
    def render(self) -> tuple[str, dict]:
        spec, src = self.spec, self.src
        levels = sorted({q['row']['Level'] for name, q in self.quests.items() if not name.endswith('_equal') or not self.main_quests()})
        level = spec.get('level') or (f'{levels[0]}–{levels[-1]}' if len(levels) > 1 else (str(levels[0]) if levels else '—'))
        groups = self.files()
        missing_files = sum(g['missing'] for g in groups.values())
        missing_size = sum(g['missing_size'] for g in groups.values())
        new_maps = [m for m in self.maps if not m['in_lab'] and m['role'] == 'principal']
        maps_size = sum(m['size'] for m in new_maps)
        new_native = sorted({m['class'] for m in self.monsters if m['na_native'] and not m['lab_native']})
        summary = {'slug': spec['slug'], 'title': spec['title'], 'group': spec['group'], 'level': level, 'quests': len(self.main_quests()),
                   'native': new_native, 'files': missing_files, 'size': missing_size + maps_size, 'maps': len(new_maps)}
        out = [f"# {spec['title']}", '',
               f"Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). "
               "As contagens vêm do cliente NA (`F:\\Games\\vindictus\\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 "
               "(`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. "
               "O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).", '']
        out += ['## 1. Resumo', '']
        out += [f"- **Nível:** {level}.",
                f"- **Fases do NA neste conteúdo:** {len(self.main_quests())}" + (f" (mais {len(self.quests) - len(self.main_quests())} variantes `_equal` do Ein Lacher)" if len(self.quests) != len(self.main_quests()) else '') + '.',
                f"- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** {squash(new_native) if new_native else 'nenhuma (só variações de classes que o 1.69 já tem, ou conteúdo sem monstro próprio)'}.",
                f"- **Mapas novos (BSP):** {len(new_maps)} ({mib(maps_size)} MiB).",
                f"- **Arquivos do NA que faltam no laboratório (fora mapas):** {missing_files} ({mib(missing_size)} MiB)."]
        if spec.get('notes'):
            out += ['', spec['notes'].strip()]
        out.append('')

        if self.quests:
            out += ['## 2. Fases (`QuestInfo` do NA)', '']
            rows = []
            for quest_id in self.main_quests():
                row = self.quests[quest_id]['row']
                state = 'já existe' if quest_id in src.server_quests else 'falta'
                rows.append([f'`{quest_id}`', src.name(f'HEROES_QUEST_TITLE_{quest_id}') or '—', src.name(f'HEROES_QUEST_STAGE_NAME_{quest_id}') or '—',
                             row['Level'], row['QuestSet'], 'sim' if str(row['IsRaid']) in ('1', 'True') else 'não',
                             f"{row['MinMemberCount']}–{row['MaxMemberCount']}", short(' / '.join(dict.fromkeys(self.quests[quest_id]['features'])), 70), state])
            out += [table(['Fase', 'Título (NA)', 'Local', 'Nível', 'QuestSet', 'Raid', 'Membros', '`Feature` das linhas', 'No servidor 1.69'], rows)]
            sets = sorted({q['row']['QuestSet'] for q in self.quests.values() if not q['row']['ID'].endswith('_equal')})
            names = [f"{s} = \"{src.name(f'GAMEUI_HEROES_QUEST_SET_{s}') or '?'}\" ({src.name(f'GAMEUI_HEROES_QUEST_SET_LEVEL_{s}') or 'sem faixa'})" for s in sets]
            out += [f"- **Região no quadro do barco (`QuestSet`):** {'; '.join(names)}. O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; "
                    "a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).",
                    "- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e "
                    "escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).", '']
            equal = [q for q in self.quests if q.endswith('_equal')]
            if equal:
                out += [f"- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): {squash(equal, 8)}.", '']
            goals = self.goals()
            if goals:
                rows = [[f"`{g['QuestID']}`", g['ID'], f"`{short(g['Target'], 70)}`", g['TargetCount'], 'principal' if not g['Relation'] else 'bônus', g['XP'], g['Gold'], short(g['Item'], 40) or '—']
                        for g in goals if not g['QuestID'].endswith('_equal')][:40]
                out += ['### Objetivos (`QuestGoalInfo`)', '', table(['Fase', 'ID', 'Alvo', 'Qtde', 'Tipo', 'XP', 'Ouro', 'Item'], rows)]
            marks = ','.join('?' * len(self.quests))
            diffs = src.na.execute(f'select QuestID, count(*), min(Difficulty), max(Difficulty) from QuestDifficultyInfo where QuestID in ({marks}) group by 1', list(self.quests)).fetchall()
            if diffs:
                out += [f"- `QuestDifficultyInfo`: {sum(d[1] for d in diffs)} linhas no NA para {len(diffs)} fases (dificuldades {min(d[2] for d in diffs)}–{max(d[3] for d in diffs)}; "
                        "o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.", '']

        if self.monsters:
            out += ['## 3. Monstros', '']
            rows = []
            for m in self.monsters:
                info, in_server = self.monster_info(m['class'], m['variation'])
                native = 'sim' if m['lab_native'] else ('**não** (só no NA)' if m['na_native'] else 'não identificada')
                variation = 'sim' if m['lab_variation'] else ('classe sim, variação **não**' if m['lab_class_block'] else '**não**')
                model = '—'
                if m['model']:
                    model = f"`{m['model']}` ({'já no 1.69' if m['model'] in src.lab_files else 'falta'})"
                stats = '—'
                if info:
                    first = info[0]
                    stats = f"nv {first['Level']}, HP {first['HP1']}, ATK {first['ATK']}, DEF {first['DEF']} ({len(info)} linhas)"
                rows.append([f"`{m['class']}`", f"`{m['variation'] or '*'}`", m['name'] or '—', native, variation, model, stats, in_server])
            out += [table(['Classe', 'Variação', 'Nome (NA)', 'Classe nativa no `server.dll` 1.69', '`npc_variations.txt` 1.69', 'Modelo', '`MonsterInfo` do NA', 'Linhas no servidor 1.69'], rows)]
            scripts, used, missing = self.script_tokens()
            if scripts:
                own = {t: n for t, n in missing.items() if any(k.upper() in t for k in self.keywords)}
                generic = {t: n for t, n in missing.items() if t not in own}
                out += [f"- **Roteiros de animação** dos modelos novos: {scripts} arquivos `.txt`, {used} eventos `AE_*` distintos; "
                        f"{len(missing)} não existem em nenhum DLL do 1.69:",
                        f"  - próprios do chefe ({len(own)}): {squash(sorted(own), 20) or '—'};",
                        f"  - genéricos do NA ({len(generic)}): {squash(sorted(generic), 20) or '—'}.", '']

        natives = self.native_tokens() if (self.keywords or spec.get('native')) else {}
        if any(tokens or convars or client for tokens, convars, client in natives.values()):
            out += ['## 4. Código nativo que o 1.69 não tem', '',
                    'Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. '
                    'São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).', '']
            rows = []
            for keyword, (tokens, convars, client) in natives.items():
                kinds = collections.Counter(t.split('_')[0] for t in tokens)
                rows.append([f'`{keyword}`', len(tokens), ', '.join(f'{k} {n}' for k, n in sorted(kinds.items())) or '—', len(convars), squash(client, 6) or '—'])
            out += [table(['Palavra', 'Símbolos novos no servidor', 'Por tipo', 'ConVars', 'Classes/tabelas de rede no cliente'], rows)]
            for keyword, (tokens, convars, client) in natives.items():
                if tokens:
                    out += [f"<details><summary>Símbolos de <code>{keyword}</code> ({len(tokens)})</summary>", '', ' '.join(f'`{t}`' for t in tokens[:160]) + (' …' if len(tokens) > 160 else ''), '', '</details>', '']
                if convars:
                    out += [f"- ConVars de `{keyword}`: {squash(convars, 25)}.", '']

        if self.maps:
            out += ['## 5. Mapas', '']
            rows = [[f"`{m['name']}`", m['role'], mib(m['size']), 'já existe' if m['in_lab'] else 'falta', m['entities'], m['server_entities'], len(m['extras'])] for m in self.maps]
            out += [table(['BSP', 'Papel', 'MiB', 'No laboratório', 'Entidades no lump', 'Das classes que o servidor espelha', 'Arquivos irmãos (minimapa, .txt)'], rows)]
            for m in self.maps:
                if m['role'] == 'principal' and (m['spawns'] or m['triggers']):
                    out += [f"- `{m['name']}`: pontos de spawn {squash(m['spawns'], 10) or '—'}; gatilhos {squash(m['triggers'], 10) or '—'}."]
            out += ['', '- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` '
                    'do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).', '']

        if groups:
            out += ['## 6. Arquivos a trazer do NA', '']
            rows = [[f'`{name}`', g['files'], g['missing'], mib(g['missing_size']), g['v45'] or '—', g['pbs'] or '—']
                    for name, g in sorted(groups.items(), key=lambda kv: -kv[1]['missing_size']) if g['missing']]
            shown = rows[:45]
            out += [table(['Pasta', 'Arquivos no NA', 'Faltam no laboratório', 'MiB que faltam', '`.mdl` v45 (converter para v44)', 'VMT `heroes_pbs` (trocar shader)'], shown)]
            if len(rows) > len(shown):
                out += [f"_Mais {len(rows) - len(shown)} pastas menores omitidas ({sum(int(r[2]) for r in rows[45:])} arquivos)._", '']
            out += ['- A lista é por nome (palavras ' + (squash(self.file_keywords) or '—') + ' e pastas dos modelos da seção 3). O fecho de dependências '
                    '(materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.',
                    '- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.', '']
            merges = self.merge_scripts()
            if merges:
                rows = [[f'`{rel}`', lines, 'mesclar no arquivo do 1.69' if exists else 'arquivo novo'] for rel, lines, exists in merges]
                out += ['### Scripts compartilhados (mesclar, não copiar)', '', table(['Script do NA', 'Linhas que citam o conteúdo', 'Ação'], rows[:40]),
                        '- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.', '']

        items = self.items()
        if items:
            out += ['## 7. Itens', '']
            by_category = collections.Counter(r['Category'] for r in items)
            out += [f"- {len(items)} itens em `ItemClassInfo` do NA com {squash(self.item_terms)} no nome: " + ', '.join(f'{k} {n}' for k, n in by_category.most_common()) + '.',
                    f"- Já presentes no laboratório: {sum(1 for r in items if r['ItemClass'].lower() in src.lab_items)}.", '']
            weapons = [r for r in items if r['Category'] in ('WEAPON', 'SHIELD', 'LARGESHIELD', 'SPELLBOOK', 'CASTLET') and r['EquipClass']]
            supported = [r for r in weapons if r['EquipClass'] in src.lab_equip]
            if weapons:
                rows = []
                for r in supported:
                    model = self.weapon_model(r)
                    state = '—' if not model else f"`{model}` ({'já no 1.69' if model in src.lab_files else ('falta' if model in src.na_files else 'não achado no NA')})"
                    rows.append([f"`{r['ItemClass']}`", src.name(f"HEROES_ITEM_NAME_{r['ItemClass']}") or '—', r['EquipClass'], r['ClassRestriction'], r['RequiredLevel'],
                                 r['ATK'], r['MATK'], r['CostumeType'], state, 'sim' if r['ItemClass'].lower() in src.lab_items else 'não'])
                out += ['### Armas das classes que o laboratório suporta', '',
                        table(['Item', 'Nome (NA)', '`EquipClass`', 'Classe (NA)', 'Nível', 'ATK', 'MATK', '`CostumeType`', 'Modelo (`scripts/weapon_<tipo>.txt` do NA)', 'Item já no laboratório'], rows),
                        '- O modelo de cada arma vem do bloco do `CostumeType` no script da arma; esse bloco também precisa ser mesclado no script do 1.69.', '']
                others = [r for r in weapons if r['EquipClass'] not in src.lab_equip]
                if others:
                    out += [f"- Armas de tipos que o 1.69 não tem ({len(others)}), só depois da classe ou da segunda arma: " + squash([f"{r['ItemClass']} ({r['EquipClass']})" for r in others], 30) + '.', '']
            armor = [r for r in items if r['Category'] in ('HELM', 'TUNIC', 'PANTS', 'GLOVES', 'BOOTS')]
            if armor:
                kinds = collections.Counter((r['EquipClass'], r['ClassRestriction']) for r in armor)
                out += ['### Armaduras', '', table(['`EquipClass`', '`ClassRestriction` (NA)', 'Peças'], [[k[0], k[1], n] for k, n in sorted(kinds.items(), key=lambda kv: str(kv[0]))]),
                        '- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.', '']
            rest = [r for r in items if r not in weapons and r not in armor and not r['Category'].startswith('AVATAR')]
            if rest:
                out += ['### Materiais, receitas e outros', '', squash([f"{r['ItemClass']} ({r['Category']})" for r in rest], 60) + '.', '']
            avatars = [r for r in items if r['Category'].startswith('AVATAR')]
            if avatars:
                out += [f"- Roupas de avatar: {len(avatars)} itens (cosmético; fora do primeiro corte).", '']

        drops = self.key_drops()
        if drops:
            out += ['## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)', '',
                    'O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.', '']
            for quest_id, entries in list(drops.items())[:6]:
                out += [f"- `{quest_id}` ({len(entries)} itens): " + squash(list(entries), 45) + '.']
            out.append('')

        rows_by_table = self.table_rows()
        if rows_by_table:
            out += ['## 8. Banco: linhas do NA por tabela', '']
            rows = [[f'`{name}`', count, 'sim' if name in src.lab_tables else '**não**', 'sim' if name in src.server_tables else '**não**']
                    for name, count in rows_by_table.most_common(50)]
            out += [table(['Tabela do NA', 'Linhas com o conteúdo', 'Existe no `heroes.db3` 1.69', 'Existe no conteúdo do servidor 1.69'], rows),
                    '- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, '
                    '`scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.',
                    '- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).', '']

        if self.quests or self.monsters:
            out += ['### O que precisa ser escrito no servidor (não vem no cliente NA)', '']
            rows = []
            for quest_id in self.main_quests():
                sectors = src.server_sectors.get(quest_id)
                rows.append([f'`{quest_id}`', ', '.join(f'{seq}:{bsp}' for seq, bsp in sectors) if sectors else '**nenhuma**'])
            out += [table(['Fase', '`Sectors` no servidor 1.69 (sequência:BSP)'], rows[:30]),
                    '- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", '
                    'gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, '
                    '`trigger_bgm`, `trigger_cam_mode`).',
                    '- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.',
                    '- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).',
                    '- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).',
                    '- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.', '']

        count, missing, stories, story_keys = self.texts()
        if count or stories:
            out += ['## 9. Textos', '',
                    f"- {count} chaves em `heroes_text_english.txt` do NA com o conteúdo; {missing} não existem em `heroes_text_english_eu.txt` do laboratório.",
                    '- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.']
            if stories:
                out += [f"- História `{spec['story']}`: {len(stories)} linhas de história, {story_keys} chaves de texto. IDs: " + squash(stories, 30) + '.',
                        '  O roteiro (fases da história, condições, recompensas) é do servidor e precisa ser reescrito a partir desses textos.']
            out.append('')

        out += ['## 10. Passos da migração', '']
        out += spec.get('steps') or default_steps(self, summary)
        out += ['', '## 11. Riscos e lacunas', '']
        out += spec.get('risks') or default_risks(self, summary)
        out.append('')
        return '\n'.join(out), summary


def default_steps(content: Content, summary: dict) -> list[str]:
    steps = ['1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.']
    if content.maps or summary['files']:
        steps.append('2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/' + content.spec['slug'] + '`): '
                     'copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, '
                     'fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` '
                     '(mapas podem ir soltos em `maps/`).')
    if summary['native']:
        steps.append('3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, '
                     'retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri '
                     '(`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.')
    else:
        steps.append('3. **Código nativo:** nenhuma classe nova; conferir só os eventos `AE_*` da seção 3 que o 1.69 não conhece.')
    steps += ['4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.',
              '5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.',
              '6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).',
              '7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.']
    return steps


def default_risks(content: Content, summary: dict) -> list[str]:
    risks = ['- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.']
    if summary['native']:
        risks.append('- A classe nativa é o maior custo. Sem ela, a entidade `' + summary['native'][0] + '` não existe no `server.dll` 1.69 e o spawner não cria nada.')
    risks += ['- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.',
              '- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.',
              '- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.']
    return risks


def index(summaries: list[dict]) -> str:
    out = ['# Conteúdo do NA que falta no 1.69: documentos de migração futura', '',
           'Pasta criada em 09/11/2026 a pedido do operador. Cada documento cobre um conteúdo do cliente NA (`F:\\Games\\vindictus`) que o cliente e o servidor 1.69 não têm, '
           'com o que copiar, o que converter e o que escrever. Nada aqui foi implementado.', '',
           '- Comece por [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md): fontes, formatos, conversões, ferramentas do projeto e os bloqueios comuns.',
           '- A análise pedida do nível 95 está em [01-nivel-95-dullahan.md](01-nivel-95-dullahan.md).',
           '- O estudo de viabilidade da cidade de Berbhe, da história S3E04–S3E07 e das fases está em [02-berbhe-cidade-e-historia.md](02-berbhe-cidade-e-historia.md).',
           '- Os sistemas do NA que o 1.69 não lê (349 tabelas) estão em [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md).',
           '- Classes novas (o NA tem 28) não entram aqui: seguem [../new-classes.md](../new-classes.md), [../miri-class-port.md](../miri-class-port.md) e a skill `new-class-port`.',
           '- Os demais documentos são gerados por `scripts/reverse/na_content_inventory.py` a partir do catálogo `scripts/reverse/na_content_catalog.py`; para atualizar, rode o script de novo.', '']
    for group, title in GROUPS:
        rows = [[f"[{s['title']}]({s['slug']}.md)", s['level'], s['quests'], squash(s['native'], 4) or '—', s['maps'], s['files'], mib(s['size'])]
                for s in summaries if s['group'] == group]
        if rows:
            out += [f'## {title}', '', table(['Conteúdo', 'Nível', 'Fases', 'Classes nativas que faltam', 'Mapas novos', 'Arquivos que faltam', 'MiB (arquivos + mapas)'], rows)]
    return '\n'.join(out)


def na_only_tables(src: Sources) -> str:
    """Tabelas do heroes.db3 do NA que nem o cliente nem o servidor 1.69 têm, por família de nome."""
    families = collections.defaultdict(list)
    for name in sorted(src.na_tables):
        if name in src.lab_tables or name in src.server_tables:
            continue
        words = re.findall(r'[A-Z][a-z0-9]+|[A-Z]+(?![a-z])', name)
        family = words[0] + (words[1] if words and len(words) > 1 and words[0] in ('Battle', 'Hero', 'Guild', 'Weekly', 'Item', 'Equip', 'Time', 'Quick', 'Play', 'Pet', 'Enhance', 'Enchant', 'Dress', 'Quest', 'Mission', 'Select', 'Random', 'Suicide', 'Mirage', 'Shadow', 'Story', 'Vending', 'Feeding', 'Attendance', 'Brawl', 'Reforge', 'Synthesis', 'Tuning', 'Simulation', 'Expedition', 'Assignment', 'Relationship', 'Equal', 'Giant', 'Mate', 'Growth', 'Help', 'Event', 'Account') else '') if words else name
        families[family].append((name, src.na.execute(f'select count(*) from "{name}"').fetchone()[0]))
    out = ['# Sistemas do NA sem tabela no 1.69', '',
           'Gerado por `scripts/reverse/na_content_inventory.py`. Lista as tabelas do `heroes.db3` do NA que não existem no `heroes.db3` do cliente 1.69 nem no '
           '`heroesContents.db3` do servidor 1.69. Cada família é um sistema que o cliente 1.69 não lê: trazer as linhas não tem efeito sem o código do cliente e a interface (`.gfx`) correspondentes. '
           'Servem para saber o que **deixar de fora** ao converter conteúdo do NA, e como ponto de partida se um desses sistemas for desejado no futuro.', '',
           f'Total: {sum(len(v) for v in families.values())} tabelas em {len(families)} famílias.', '']
    rows = [[family, len(tables), sum(count for _, count in tables), squash([f'{name} ({count})' for name, count in tables], 14)]
            for family, tables in sorted(families.items(), key=lambda kv: -sum(c for _, c in kv[1]))]
    out += [table(['Família', 'Tabelas', 'Linhas', 'Tabelas (linhas)'], rows), '',
            '## Leitura', '',
            '- **Reforja, afinação e raridade** (`Reforge*`, `ItemTuning*`, `ItemRarityUp*`, `EnhanceAccessory*`, `EnchantRune*`): progressão de equipamento posterior ao 1.69. As armas e armaduras novas funcionam sem elas, pelo Enhance/Enchant do B3.',
            '- **Ein Lacher, Redeemers, raids semanais, Mirage Tower, Shadow Raid** (`EqualQuest*`, `SuicideSquad*`, `WeeklyRaid*`, `MirageTower*`, `ShadowRaid*`): modos com regras próprias de entrada e recompensa; cada um tem documento nesta pasta.',
            '- **Passe de batalha, Hero Path/Jump, missões de crescimento, guias** (`BattlePass*`, `HeroPath*`, `HeroJump*`, `GrowthMission*`, `MissionGuide*`, `PlayGuide*`): sistemas de retenção do NA; fora do objetivo de paridade com o 1.69.',
            '- **Relacionamento, expedição, companheiros** (`Relationship*`, `Assignment*`, `Expedition*`, `Mate*`): NPCs companheiros e missões de designação; classe nativa `CNPC_Mate`/`CNPC_Companion` só no NA.',
            '- **Guilda** (`GuildHouse*`, `GuildFarm*`, `GuildSkill*`, `GuildMission*`): casa de guilda (`g01.bsp`) e habilidades; o 1.69 tem só o básico (B5 social).',
            '- **Roupas e tinturas** (`Dress*`, `ChangeAvatar*`, `AvatarDecomposition*`, `InventoryAvatar*`): guarda-roupa e síntese do NA.', '']
    return '\n'.join(out)


def main(argv: list[str]) -> int:
    src = Sources()
    OUT.mkdir(parents=True, exist_ok=True)
    summaries = []
    for spec in CONTENTS:
        content = Content(src, spec)
        text, summary = content.render()
        summaries.append(summary)
        if not argv or spec['slug'] in argv:
            (OUT / f"{spec['slug']}.md").write_bytes(text.encode('utf-8'))
            print(f"{spec['slug']}: {summary['quests']} fases, {len(summary['native'])} classes nativas, {summary['maps']} mapas, {summary['files']} arquivos, {mib(summary['size'])} MiB")
        src.save()
    if not argv:
        (OUT / 'README.md').write_bytes(index(summaries).encode('utf-8'))
        (OUT / 'sistemas-tabelas-do-na.md').write_bytes(na_only_tables(src).encode('utf-8'))
    return 0


if __name__ == '__main__':
    raise SystemExit(main(sys.argv[1:]))
