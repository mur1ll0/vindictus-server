"""Add the laboratory content rows (scripts/content/lab_content_additions.json) and the published
admin panel edits (.cache/private-content/content-edits.json, B4.4) to a COPY of the client's
sql/heroes.db3, so the client shows the NPC shops the server sells (for example the Ferghus row
of Enhancement Elixir, or a panel price change). ShopInfo is rebuilt from the backup of the
original table each time, so a removed or changed row is undone when its edit is. Dry-run by
default; idempotent; the original clients are refused and a consistent backup is kept before
the first change."""
from __future__ import annotations
import argparse
import hashlib
import json
import re
import sqlite3
import struct
import sys
from contextlib import closing
from pathlib import Path

import class_layers
from prepare_lab_client import PreparationError, reject_original

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'content'))
import class_costumes  # noqa: E402
import class_imports  # noqa: E402
import collabs  # noqa: E402
import content_additions  # noqa: E402
import content_edits  # noqa: E402
import stage_imports  # noqa: E402
import story_lines  # noqa: E402
import hfs  # noqa: E402
import kv_merge  # noqa: E402
import na_text  # noqa: E402
import bsp_entities  # noqa: E402
import gfx_patch  # noqa: E402
import key_list  # noqa: E402
import mdl_anim  # noqa: E402
import lab_tests  # noqa: E402

ADDITIONS = Path(__file__).resolve().parents[1] / 'content/lab_content_additions.json'
SHOP_COLUMNS = ('ShopID', 'Order', 'ItemClass', 'Count', 'PriceItemClass', 'PriceCount', 'AppearQuestID',
                'CharacterBind', 'ID', 'RestrictionResetTime', 'RestrictionPeriodDay', 'RestrictionCount', 'Feature')
SELECT = 'SELECT ' + ','.join('[%s]' % c for c in SHOP_COLUMNS) + ' FROM ShopInfo ORDER BY rowid'


def rows_of(db: sqlite3.Connection) -> list[dict]:
    return [dict(zip(SHOP_COLUMNS, r)) for r in db.execute(SELECT)]


def missing_rows(db: sqlite3.Connection, rows: list[dict]) -> list[dict]:
    out = []
    for r in rows:
        found = db.execute('SELECT ItemClass FROM ShopInfo WHERE ShopID=? AND [Order]=?', (r['ShopID'], r['Order'])).fetchall()
        if found and found[0][0] != r['ItemClass']:
            raise PreparationError('A client ShopInfo row already uses this ShopID and Order.')
        if not found:
            out.append(r)
    return out


def target_rows(original: list[dict], additions: list[dict], edits: dict, prices: list[dict] = ()) -> list[dict]:
    keys = {(r['ShopID'], r['Order']): r for r in original}
    for r in additions:
        found = keys.get((r['ShopID'], r['Order']))
        if found is not None and found['ItemClass'] != r['ItemClass']:
            raise PreparationError('A client ShopInfo row already uses this ShopID and Order.')
    # Laboratory price changes of original rows (ShopInfoPrice), as export_npc_scripts.with_lab_prices.
    rows = list(original)
    for change in prices:
        if not any(r['ShopID'] == change['ShopID'] for r in rows):
            continue  # a copy without the shop (test databases)
        found = [i for i, r in enumerate(rows) if r['ShopID'] == change['ShopID'] and r['Order'] == change['Order']]
        if len(found) != 1:
            raise PreparationError('A ShopInfoPrice change names no client ShopInfo row.')
        rows[found[0]] = {**rows[found[0]], 'PriceItemClass': change['PriceItemClass'], 'PriceCount': change['PriceCount']}
    rows += [r for r in additions if (r['ShopID'], r['Order']) not in keys]
    rows = content_edits.apply_shop_rows(rows, edits)
    # The client stores CharacterBind as the text 'True'/'False'.
    return [{**r, 'CharacterBind': ('True' if r['CharacterBind'] else 'False') if isinstance(r['CharacterBind'], bool)
             else r['CharacterBind']} for r in rows]


CATEGORY_COLUMNS = ('MainCategoryName', 'Name', 'Feature')


def category_rows(db: sqlite3.Connection) -> list[tuple]:
    if not {r[1] for r in db.execute('PRAGMA table_info(SubCategoryInfo)')} >= set(CATEGORY_COLUMNS):
        return []
    return list(db.execute('SELECT MainCategoryName, Name, Feature FROM SubCategoryInfo ORDER BY rowid'))


def target_categories(original: list[tuple], additions: list[dict]) -> list[tuple]:
    """SubCategoryInfo (marketplace tabs) with the laboratory rows: a row of the same main
    category and name takes the addition's Feature, a new one goes after the last row of its
    main category (or at the end)."""
    rows = list(original)
    for r in additions:
        row = tuple(r[c] for c in CATEGORY_COLUMNS)
        at = next((i for i, o in enumerate(rows) if o[:2] == row[:2]), None)
        if at is not None:
            rows[at] = row
            continue
        same = [i for i, o in enumerate(rows) if o[0] == row[0]]
        rows.insert(same[-1] + 1 if same else len(rows), row)
    return rows


TEXT_FOLDERS = ('resource/localized_text/english', 'resource/localized_text/english_eu')
SCRIPTS_FOLDER = 'scripts'
INDEX = 'hfs/E608DF10F284E19AB75FD7D0D8AE9CCF87831041.hfs'
ASSETS = Path(__file__).resolve().parents[2] / '.cache/private-assets'


def with_tokens(text: bytes, entries: dict[str, str]) -> bytes:
    """The localization file (UTF-16 LE with BOM) with the entries first in its Tokens block; an
    existing line of the same key (a base item the panel renamed) is dropped."""
    decoded = text.decode('utf-16')
    if entries:
        # one lookup per line: the general text repair (na-text-repair) hands thousands of keys
        keys = {key.lower() for key in entries}
        existing = re.compile(r'^[ \t]*"([^"\r\n]+)"[ \t]+"[^\r\n]*"\r?\n', re.M)
        decoded = existing.sub(lambda m: '' if m.group(1).lower() in keys else m.group(), decoded)
    tokens = decoded.index('"Tokens"')
    opening = decoded.index('{\r\n', tokens) + 3
    lines = ''.join('\t\t"%s"\t"%s"\r\n' % (key, value) for key, value in sorted(entries.items()))
    return (decoded[:opening] + lines + decoded[opening:]).encode('utf-16')


def english_text(data: bytes, class_names: list[str], tokens: dict[str, str], collab_texts: dict[str, str],
                 entries: dict[str, str]) -> bytes:
    """An ORIGINAL 1.69 text file with the copy's texts (always from the original, so no run changes the next):
    class and content tokens where the 1.69 has no line or an untranslated one (na_text.py), collab texts the
    same way, and the item editor's entries over any line."""
    text = data.decode('utf-16')
    added, repaired = na_text.split(na_text.lines(text), {**class_imports.donor_xe_tokens(text, class_names), **tokens})
    collab = collabs.missing_in(dict(class_imports.TOKEN_LINE.findall(text)), collab_texts)
    # whatever the source (a class, a collab, the storylines): no marker only the NA client fills in
    return with_tokens(data, {k: na_text.as_169(v) for k, v in na_text.overlay(repaired, collab, added, entries).items()})


def kv_blocks(text: bytes) -> dict[tuple[str, ...], tuple[int, int, set[str]]]:
    """Every KeyValues block of a client script by its key path (lower case): the offsets of its
    braces and the keys of its child blocks. Quoted or bare tokens, `//` comments."""
    blocks, stack, pending, at = {}, [], None, 0
    while at < len(text):
        c = text[at:at + 1]
        if c in b' \t\r\n':
            at += 1
        elif text.startswith(b'//', at):
            end = text.find(b'\n', at)
            at = len(text) if end < 0 else end
        elif c == b'{':
            path = tuple(p for p, _, _ in stack) + ((pending or '').lower(),)
            if stack:
                stack[-1][2].add((pending or '').lower())
            stack.append(((pending or '').lower(), at, set()))
            pending = None
            at += 1
        elif c == b'}':
            if stack:
                name, opening, children = stack.pop()
                blocks.setdefault(tuple(p for p, _, _ in stack) + (name,), (opening, at, children))
            pending = None
            at += 1
        else:
            if c == b'"':
                end = text.find(b'"', at + 1)
                end = len(text) if end < 0 else end
                token, at = text[at + 1:end], end + 1
            else:
                end = at
                while end < len(text) and text[end:end + 1] not in b' \t\r\n{}"':
                    end += 1
                token, at = text[at:end], end
            # A key followed by a value resets; a key followed by '{' names the block; a
            # condition such as [$WIN32] changes nothing.
            if not token.startswith(b'['):
                pending = None if pending is not None else token.decode('latin-1')
    return blocks


# Entry blocks the client reads models from (docs/future/item-editor.md, section 3.3).
SCRIPT_ENTRIES = {'weapon': (('weapondata', 'subtypeinfooverride'), ('viewmodel', 'playermodel')),
                  'shields': (('fiona',), ('normal', 'broken'))}


def script_of(section: str) -> str:
    """The scripts pack file of a costume entry."""
    if section.startswith('weapon_'):
        return section + '.txt.comp'
    if section == 'shields':
        return 'shields.txt.comp'
    return 'player_costume.txt.comp'


def with_script_entries(text: bytes, costumes: list[dict], kind: str) -> bytes:
    """A weapon script or shields.txt with an entry per costume (key: CostumeType) in its model block."""
    path, fields = SCRIPT_ENTRIES[kind]
    for costume in costumes:
        block = kv_blocks(text).get(path)
        if block is None:
            raise PreparationError(f'The {costume["section"]} script has no {"/".join(path)} block.')
        opening, closing, children = block
        if costume['key'] in children:
            raise PreparationError(f'The {costume["section"]} script already has entry {costume["key"]}.')
        lines = ''.join('\t\t\t"%s"\t"%s"\r\n' % (f, costume['normal']) for f in fields)
        if costume.get('trails'):
            # the class weapon's own trails (class_costumes.weapon_costumes)
            lines += '\t\t\t' + costume['trails'].strip() + '\r\n'
        entry = ('\r\n\t\t"%s"\r\n\t\t{\r\n%s\t\t}\r\n\t' % (costume['key'], lines)).encode('ascii')
        text = text[:closing] + entry + text[closing:]
    return text


def with_costumes(text: bytes, costumes: list[dict]) -> bytes:
    """player_costume.txt with the entries appended to their sections (each: section, key, category, normal)."""
    for costume in costumes:
        found = re.search(rb'(?:^|\n)"%s"\r?\n\{' % re.escape(costume['section'].encode()), text)
        if found is None:
            raise PreparationError(f'player_costume.txt has no {costume["section"]} section.')
        start = found.start()
        end = re.compile(rb'\n"[^"\r\n]+"\r?\n\{').search(text, start + 1)
        end = end.start() if end else len(text)
        closing = text.rindex(b'}', start, end)
        if re.search(rb'\n\t"%s"\r?\n\t\{' % costume['key'].encode(), text[start:end]):
            raise PreparationError(f'player_costume.txt already has {costume["section"]} {costume["key"]}.')
        block = ('\r\n\t"%s"\r\n\t{\r\n\t\t"category"\t"%s"\r\n\t\t"label"\t"%s"\r\n\t\t"normal"\t"%s"\r\n\t}\r\n'
                 % (costume['key'], costume['category'], costume['key'], costume['normal'])).encode('ascii')
        text = text[:closing] + block + text[closing:]
    return text


def asset_packs(items: list[dict], index_packs: set[str], assets: Path,
                extra: list[tuple[str, Path, str]] = ()) -> dict[str, list]:
    """New packs for the items' asset files and the `extra` ones (game path, file, item class), by pack
    name: a folder the index already knows gets its next part, a new folder part 0. Files go in as .comp,
    as the game stores models and materials."""
    folders: dict[str, list] = {}
    seen: dict[str, str] = {}
    for game_path, path, owner in extra:
        seen[game_path] = owner
        folders.setdefault(game_path.rsplit('/', 1)[0], []).append(
            hfs.Entry(path.name.lower() + '.comp', hfs.comp_wrap(path.read_bytes()), hfs.DEFAULT_ATTR))
    for item in items:
        if not item.get('assets'):
            continue
        root = (assets / item['assets']).resolve()
        if not root.is_relative_to(assets.resolve()) or not root.is_dir():
            raise PreparationError(f'Missing asset folder {item["assets"]}.')
        # Game files only: a kit (scripts/client/model_kit.py) also has kit.json at its root.
        for path in sorted(p for p in root.rglob('*') if p.is_file() and p.parent != root):
            game_path = path.relative_to(root).as_posix().lower()
            if seen.setdefault(game_path, item['ItemClass']) != item['ItemClass']:
                raise PreparationError(f'{game_path} is in the assets of {seen[game_path]} and {item["ItemClass"]}.')
            folder = path.parent.relative_to(root).as_posix().lower()
            folders.setdefault(folder, []).append(hfs.Entry(path.name.lower() + '.comp', hfs.comp_wrap(path.read_bytes()), hfs.DEFAULT_ATTR))
    packs = {}
    for folder, entries in folders.items():
        part = 0
        while hfs.pack_name(folder, part) in index_packs:
            part += 1
        packs[hfs.pack_name(folder, part)] = entries
    return packs


def replacement_files(overrides: dict | None, assets: Path = ASSETS) -> list[tuple[str, Path, str]]:
    """(game path, kit file, item class) of the kits that replace base items' models (the item editor's
    override `model`, docs/future/item-editor.md 3.4): the model's files take the place of the client's,
    and the new materials the Blender add-on writes are added."""
    out: list[tuple[str, Path, str]] = []
    seen: dict[str, str] = {}
    for name, override in sorted((overrides or {}).items()):
        model = override.get('model')
        if not model:
            continue
        root = (assets / model['assets']).resolve()
        if not root.is_relative_to(assets.resolve()) or not root.is_dir():
            raise PreparationError(f'Missing asset folder {model["assets"]}.')
        paths = []
        for path in sorted(p for p in root.rglob('*') if p.is_file() and p.parent != root):
            game_path = path.relative_to(root).as_posix().lower()
            if not GAME_PATH.match(game_path) or not game_path.startswith(('models/', 'materials/')):
                raise PreparationError(f'Bad file {game_path} in the kit of {name}.')
            if seen.setdefault(game_path, name) != name:
                raise PreparationError(f'{game_path} is in the model kits of {seen[game_path]} and {name}.')
            paths.append(game_path)
            out.append((game_path, path, name))
        if model['model'] not in paths:
            raise PreparationError(f'The kit of {name} has no {model["model"]}.')
    return out


def packs_holding(plain: bytes, path: str, client_copy: Path) -> list[Path]:
    """The 1.69 packs holding a game path, from the original index (none for a new file)."""
    names = hfs.index_packs(plain)
    folder, file_name = path.rsplit('/', 1)
    parts = {hfs.pack_name(folder, part) for part in range(64)}
    key = hfs.name_key(file_name)
    found = sorted({names[struct.unpack_from('<H', e, 6)[0]] for e in hfs.index_entries(plain) if e[:6] == key} & parts)
    return [client_copy / 'hfs' / (name + '.hfs') for name in found]


def split_replacements(plain: bytes, replacements: list[tuple[str, Path, str]], class_files: list[tuple[str, Path, str]],
                       client_copy: Path) -> tuple[list, dict[Path, dict[str, object]], list]:
    """Where each replacement goes: a staged class file is swapped in the class files (returned with the
    swaps), a 1.69 file is rewritten inside its own pack (pack -> file name -> fix, as ORIGINAL_FIXES), and
    a file the client lacks goes into a new pack (the third list)."""
    staged = {path: i for i, (path, _, _) in enumerate(class_files)}
    swapped = list(class_files)
    fixes: dict[Path, dict[str, object]] = {}
    new = []
    for game_path, file, owner in replacements:
        if game_path in staged:
            swapped[staged[game_path]] = (game_path, file, hashlib.sha256(file.read_bytes()).hexdigest())
            continue
        packs = packs_holding(plain, game_path, client_copy)
        if len(packs) > 1:
            raise PreparationError(f'{game_path} is not in exactly one pack of the client.')
        if packs:
            fixes.setdefault(packs[0], {})[game_path.rsplit('/', 1)[1]] = lambda data, read, f=file: f.read_bytes()
        else:
            new.append((game_path, file, owner))
    return swapped, fixes, new


CLASS_MANIFEST = 'class-assets.json'
CLASS_PREFIXES = ('models/', 'materials/', 'effects/', 'expressions/', 'csf/', 'scaleform/', 'sound/', 'scripts/', 'shaders/fxc/')
# Plain bytes per new pack part: few parts per folder (the 1.69 has at most 14) and packs the size of
# the largest 1.69 ones (docs/future/miri-class-port.md 2.5).
CLASS_PART_LIMIT = 192 * 2**20
CLASS_PACKS = 'class-packs.json'
GAME_PATH = re.compile(r'^[a-z0-9_./ -]{1,240}$')


def manifest_files(manifests: list[Path], prefixes: tuple[str, ...], what: str) -> list[tuple[str, Path, str]]:
    """(game path, staged file, SHA-256) of the files listed by staged asset manifests."""
    files: dict[str, tuple[Path, str]] = {}
    for manifest in manifests:
        root = manifest.parent.resolve()
        for record in json.loads(manifest.read_text(encoding='utf-8')).get('files', []):
            path = str(record.get('path', ''))
            if (not GAME_PATH.match(path) or not path.startswith(prefixes) or '..' in path.split('/')
                    or not re.fullmatch(r'[0-9a-f]{64}', str(record.get('sha256', '')))):
                raise PreparationError(f'Bad {what} asset entry in {manifest}.')
            file = (root / path).resolve()
            if not file.is_relative_to(root) or not file.is_file():
                raise PreparationError(f'Missing staged {what} asset {path}.')
            # the same file staged by two contents (the Dullahan bow's material is the Abomination's) goes once
            if files.setdefault(path, (file, record['sha256']))[1] != record['sha256']:
                raise PreparationError(f'{path} is staged twice.')
    return sorted((path, file, sha) for path, (file, sha) in files.items())


def class_manifests(assets: Path = ASSETS, classes: tuple[str, ...] | None = None) -> list[Path]:
    """class-assets.json of each staged class (classes/<name>/), only the layer's when `classes` is given."""
    return [m for m in sorted((assets / 'classes').glob('*/' + CLASS_MANIFEST))
            if classes is None or m.parent.name in classes]


def layer_imports(classes: tuple[str, ...] | None = None) -> list[Path]:
    """Imported NA classes (class_imports), only the layer's when `classes` is given."""
    return [p for p in class_imports.load_imports(content_additions.CLASS_IMPORTS)
            if classes is None or class_imports.read_meta(p)['name'] in classes]


def class_asset_files(assets: Path = ASSETS, classes: tuple[str, ...] | None = None) -> list[tuple[str, Path, str]]:
    """(game path, staged file, SHA-256) of every NA class staged by scripts/client/stage_na_class.py."""
    return manifest_files(class_manifests(assets, classes), CLASS_PREFIXES, 'class')


CONTENT_MANIFEST = 'content-assets.json'
# NA stage content (stage_na_content.py): the class folders plus maps/ (one new pack per BSP folder, as the 1.69).
CONTENT_PREFIXES = CLASS_PREFIXES + ('maps/',)
# a word or a model folder (`models/armor/eochaid/`, N95-6b): text searched in the NA script, never a path opened
# or, between quotes, the exact name of a block (kv_merge.py)
CONTENT_NEEDLE = re.compile(r'(?=.{3,64}$)[a-z0-9][a-z0-9_]*(?:/[a-z0-9_]+)*/?|"[a-z0-9_][a-z0-9_. -]{0,76}[a-z0-9_]"|=[a-z0-9_]{3,64}')


def content_manifests(assets: Path = ASSETS, tests: frozenset[str] = frozenset()) -> list[Path]:
    """content-assets.json of each staged content; a laboratory test (`lab-<name>`, lab_tests.py) only when the
    client copy asked for it."""
    return [m for m in sorted((assets / 'content').glob('*/' + CONTENT_MANIFEST))
            if not lab_tests.is_test(m.parent.name) or m.parent.name in tests]


def content_asset_files(assets: Path = ASSETS, tests: frozenset[str] = frozenset()) -> list[tuple[str, Path, str]]:
    """(game path, staged file, SHA-256) of every NA stage content staged by scripts/client/stage_na_content.py."""
    return manifest_files(content_manifests(assets, tests), CONTENT_PREFIXES, 'content')


# the board movie of a content, the cutscene camera with its scenes' animations (stage_na_content.py), and the
# player motion models and scripts with the rope hook's insertions (stage_linkrope.py); a boss whose class came from the
# NA (server-native/src) moves by the NA's animations and events
CONTENT_REPLACE_PREFIXES = ('models/monster/eochaid/', 'scaleform/', 'models/editor/cutscene_cam.mdl', 'models/player/_anim/',
                            'models/npc/s3_actor/pc_actor_motion_', 'scripts/actionstate/player_action_state_')


def content_replacements(assets: Path = ASSETS, tests: frozenset[str] = frozenset()) -> list[tuple[str, Path, str]]:
    """(game path, NA file, content) of the 1.69 files a staged content replaces (`replace` of content-assets.json,
    the NA board movie of N95-4): rewritten in their own pack, as the item editor's model kits."""
    out = []
    for manifest in content_manifests(assets, tests):
        root = manifest.parent.resolve()
        for record in json.loads(manifest.read_text(encoding='utf-8')).get('replace', []):
            path = str(record.get('path', ''))
            file = (root / 'replace' / path).resolve()
            if (not GAME_PATH.match(path) or not path.startswith(CONTENT_REPLACE_PREFIXES) or '..' in path.split('/')
                    or not file.is_relative_to(root) or not file.is_file()
                    or hashlib.sha256(file.read_bytes()).hexdigest() != record.get('sha256')):
                raise PreparationError(f'Bad content replacement entry in {manifest}.')
            out.append((path, file, f'content:{manifest.parent.name}'))
    return out


def content_merges(assets: Path = ASSETS, tests: frozenset[str] = frozenset()) -> list[tuple[str, Path, tuple[str, ...]]]:
    """(game path, NA copy, needles) of each shared 1.69 script a staged content adds blocks to."""
    merges = []
    for manifest in content_manifests(assets, tests):
        root = manifest.parent.resolve()
        for record in json.loads(manifest.read_text(encoding='utf-8')).get('merge', []):
            path = str(record.get('path', ''))
            needles = tuple(str(n) for n in record.get('needles', []))
            file = (root / 'merge' / path).resolve()
            if (not GAME_PATH.match(path) or '..' in path.split('/') or not needles
                    or not all(CONTENT_NEEDLE.fullmatch(n) for n in needles)
                    or not file.is_relative_to(root) or not file.is_file()):
                raise PreparationError(f'Bad content merge entry in {manifest}.')
            merges.append((path, file, needles))
    return merges


def content_text(assets: Path = ASSETS, tests: frozenset[str] = frozenset()) -> dict[str, str]:
    """NA English tokens of the staged stage contents (content-text.json of stage_na_content.py)."""
    tokens: dict[str, str] = {}
    for manifest in content_manifests(assets, tests):
        file = manifest.parent / 'content-text.json'
        if file.is_file():
            data = json.loads(file.read_text(encoding='utf-8'))
            if not isinstance(data, dict) or not all(isinstance(k, str) and isinstance(v, str) and len(v) < 4096
                                                     and '\n' not in v for k, v in data.items()):
                raise PreparationError(f'Bad content text in {file}.')
            for key, value in data.items():
                tokens.setdefault(key, value)
    return tokens


COLLAB_MANIFEST = 'collab-assets.json'
COLLAB_PREFIXES = ('materials/', 'scaleform/item_icon/')


def collab_asset_files(assets: Path = ASSETS) -> list[tuple[str, Path, str]]:
    """(game path, file, SHA-256) of the lab's collab assets the client lacks, e.g. the Fairy Tail outfit
    textures and item icons of scripts/client/fairytail_textures.py (collabs/<name>/collab-assets.json): files
    of a new folder go into new packs like the classes' files (without the classes' 1.69 fixes), files of a
    1.69 folder into its last pack."""
    return manifest_files(sorted((assets / 'collabs').glob('*/' + COLLAB_MANIFEST)), COLLAB_PREFIXES, 'collab')


def class_weapon_costumes(assets: Path = ASSETS, imports: Path = content_additions.CLASS_IMPORTS,
                          classes: tuple[str, ...] | None = None) -> list[dict]:
    """Model entries of each staged imported class's weapon script, renumbered into the lab entity's
    script (class_costumes.LAB_WEAPON_ENTITY), the same numbers class_imports gives its items."""
    out = []
    for path in class_imports.load_imports(imports):
        if classes is not None and class_imports.read_meta(path)['name'] not in classes:
            continue
        info = class_imports.read_meta(path)
        script = assets / 'classes' / info['name'] / 'scripts' / f'weapon_{info["weapon"]}.txt'
        if (assets / 'classes' / info['name'] / CLASS_MANIFEST).is_file() and script.is_file():
            out += class_costumes.weapon_costumes(script.read_bytes(), info['weapon'])
    return out


def class_merges(assets: Path = ASSETS, classes: tuple[str, ...] | None = None) -> list[tuple[str, Path, tuple[str, ...]]]:
    """(game path, NA copy, class names) of each shared 1.69 script a staged class adds lines to."""
    merges = []
    for manifest in class_manifests(assets, classes):
        root = manifest.parent.resolve()
        data = json.loads(manifest.read_text(encoding='utf-8'))
        for record in data.get('merge', []):
            path = str(record.get('path', ''))
            needles = tuple(str(n) for n in record.get('needles', []))
            file = (root / 'merge' / path).resolve()
            if (not GAME_PATH.match(path) or '..' in path.split('/') or not needles
                    # class names, costume models and hair model prefixes (stage_na_class.imported_costumes)
                    or not all(re.fullmatch(r'[a-z]{2,16}|[a-z0-9_./-]{4,160}(\.mdl|_)', n) for n in needles)
                    or not file.is_relative_to(root) or not file.is_file()):
                raise PreparationError(f'Bad class merge entry in {manifest}.')
            merges.append((path, file, needles))
    return merges


def original_pack(plain: bytes, path: str, client_copy: Path) -> Path:
    """The 1.69 pack holding a game path, from the original index."""
    found = packs_holding(plain, path, client_copy)
    if len(found) != 1:
        raise PreparationError(f'{path} is not in exactly one pack of the client.')
    return found[0]


def by_lower_name(merges: dict) -> dict:
    """The merges of a pack by lower-case file name: the 1.69 spells `pc_delia_motion_ex_seqGroup.txt`."""
    return {name.lower(): found for name, found in merges.items()}


def merge_packs(plain: bytes, merges: list, client_copy: Path) -> dict[Path, dict[str, list]]:
    """The 1.69 pack holding each merged script, from the original index: pack path -> file -> merges."""
    packs: dict[Path, dict[str, list]] = {}
    for path, file, needles in merges:
        pack = original_pack(plain, path, client_copy)
        packs.setdefault(pack, {}).setdefault(path.rsplit('/', 1)[1], []).append((file, needles))
    return packs


# 1.69 files rewritten inside their own pack (rebuilt from the backup) for an imported class's look: the
# Delia's town jump carried the weapon into her hand, as the Miri's did (mdl_anim.town_jump_on_back,
# C4 MI9), in a combat-pose jump: the Fiona's free-hands jump replaces it (C4 MI11). A fix takes the file
# and a reader of other original files; returning None leaves the file as it is.
# The 1.69 shows a scaleform movie only when scaleform/UIElements.xml declares it (BaseUI.setVisibleElement
# by name, client 0x385fbf60): the Miri's Flamebreath dragon (MiriSkillDialog.gfx, shown by
# patch_class_routing FLAMEBREATH) never appeared (C4 MI13). CLASS_UI_ELEMENTS are the NA's declarations
# (scaleform/UIElements.xml: <ElementList>, after ShipHPGauge as in the NA's depth order, and
# <MoveableDialogs>, its drag area), and the element joins <PreloadList> as ShipHPGauge does, which the
# 1.69 also shows by name (C4 MI15: declared but still not shown).
CLASS_UI_ELEMENTS = (
    ('MiriSkillDialog', 'filename="MiriSkillDialog.gfx" align="Center" x="300" y="0" width="126" height="210"',
     'ShipHPGauge', 'background="MC_DragonEnergy.BG"'),
)
# The gauge of the Abomination's cocoon, which our C++ shows (client-native/src/habitant.cpp), above the life of the boss
# as in the NA; it does not move.
STAGE_UI_ELEMENTS = (
    ('CocoonGauge', 'filename="BossCocoonGauge.gfx" align="Top" x="-1" y="105" width="-1" height="-1"', 'BossHPGauge', None),
    # EP9: how many bubbles are left before Rupacitus lets go (HK15, client-native): the NA's own row
    ('BossBubbleGauge', 'filename="BossBubbleGauge.gfx" align="Top" x="-310" y="140" width="-1" height="-1"', 'BossHPGauge', None),
    # Ein Lacher (N95-12, client-native): the list of its battles and the departure menu, in the NA's place and size. The
    # list stands beside the 1.69's ship panel as the 1.69's own unfinished one (EqualQuestList) does; in the NA it is
    # beside a panel the 1.69 lacks (SailingMapDialog_Single). The medals stand at its right and move with it, declared as
    # the 1.69's QuestList and the detail beside it are.
    ('EqualQuestDialog_List', 'filename="EqualQuestDialog_List.gfx" align="Center" x="0" y="0" width="360" height="538"',
     'EqualQuestList', 'background="MC_EqaulQuestList.bg" friend="EqualQuestDialog_Achievement" align="CreateShipDialog.Right"'),
    ('EqualQuestDialog_Achievement',
     'filename="EqualQuestDialog_Achievement.gfx" align="Center" x="0" y="0" width="542" height="538"',
     'EqualQuestList', 'background="MC_Achievement.bg" friend="EqualQuestDialog_List" align="EqualQuestDialog_List.Right"'),
    ('SailingMenuDialog', 'filename="SailingMenuDialog.gfx" align="Center" x="0" y="0" width="-1" height="-1"',
     'EqualQuestList', 'background="Bg"'),
    # Its rankings, over the list as in the NA: the one of a battle at the right of its detail (the NA's MyQuestDetailDialog_V2)
    # and the total. Nothing shows them before the client.dll that has client-native/src/equal_quest_rank.cpp.
    ('EqualQuestDialog_LevelRank', 'filename="EqualQuestDialog_LevelRank.gfx" align="Center" x="0" y="0" width="334" height="538"',
     'EqualQuestDialog_List', 'background="bg" friend="MyQuestDetailDialog" align="MyQuestDetailDialog.Right"'),
    ('EqualQuestTotalRankDialog', 'filename="EqualQuestTotalRankDialog.gfx" align="Center" x="0" y="0" width="450" height="710"',
     'EqualQuestDialog_LevelRank', 'background="bg"'),
)
UI_ELEMENTS = 'scaleform/uielements.xml'
# Lists that hide an element when the game state changes, as the 1.69 does for ShipHPGauge (preloaded the
# same way): the Miri's dragon stayed on the character select and with the next character, which never
# hides it (C4 MI27). The Miri's think sends the visibility again every FLAMEBREATH_RESEND thinks.
UI_HIDE_LISTS = (b'HideOnChangeTownState', b'DeactivateInGameUI')


def ui_elements_with_classes(data: bytes, elements=CLASS_UI_ELEMENTS) -> bytes | None:
    """UIElements.xml with each class element declared after its neighbour in <ElementList> and in
    <MoveableDialogs>; None when nothing is missing."""
    newline = b'\r\n' if b'\r\n' in data else b'\n'
    out = data
    for name, attributes, after, background in elements:
        if f'name="{name}"'.encode() in out:
            continue
        anchor = out.find(f'name="{after}"'.encode())
        end = out.find(newline, anchor)
        if anchor < 0 or end < 0 or out.find(b'</MoveableDialogs>') < 0:
            raise PreparationError(f'UIElements.xml has no {after} element or no <MoveableDialogs>.')
        line = f'    <Element name="{name}" {attributes} />'.encode() + newline
        out = out[:end + len(newline)] + line + out[end + len(newline):]
        if background:
            close = out.find(b'</MoveableDialogs>')
            start = out.rfind(newline, 0, close) + len(newline)
            out = out[:start] + f'    <Element name="{name}" {background} />'.encode() + newline + out[start:]
        for tag in (b'PreloadList',) + UI_HIDE_LISTS:
            close = out.find(b'</' + tag + b'>')
            if close >= 0:
                start = out.rfind(newline, 0, close) + len(newline)
                out = out[:start] + f'    <Element>{name}</Element>'.encode() + newline + out[start:]
    return None if out == data else out


# The character list portrait of each imported class (gfx_patch.with_class_frame): a frame named after the
# class in scaleform/SelectCharacterDialog_V2.gfx, showing the atlas the staging made
# (stage_na_class.LIST_PORTRAIT_ATLAS), and the class's entry in the movie's characterImageLabel array (class
# number -> frame label; C4 MI20: without it the list still showed Lann).
CLASS_LIST_PORTRAITS = (('Miri', 11, 'SelectCharacterDialog_V2_IMiri.dds'),)
CLASS_IMAGE_LABELS = 'characterImageLabel'
SELECT_DIALOG = 'scaleform/selectcharacterdialog_v2.gfx'


def select_dialog_with_classes(data: bytes, portraits=CLASS_LIST_PORTRAITS) -> bytes | None:
    out = data
    for label, index, image in portraits:
        out = gfx_patch.with_class_frame(out, label, image) or out
        out = gfx_patch.with_array_entry(out, CLASS_IMAGE_LABELS, index, label) or out
    return None if out == data else out


# The class grid of the creation (patch_class_routing CREATION_GRID): its movie gets each imported class's
# button, panel and AS2 (gfx_patch.with_class_button, grid_class_actions; icon atlas and intro video from
# stage_na_class GRID_ICON_ATLAS/GRID_INTRO), and its scene an actor npc_<class> (bsp_entities). Per class:
# label, BaseCharacter, atlas, icon size (the NA movie's sub-image of MC_Button_Miri, (895, 207)-(965, 343)),
# grid cell (the free one after the Delia: columns 0/72/144, rows -274/-136/2/140), weapon type of the
# rollover, and the five skill preview videos of the NA's scripts/new_character_info.txt ("miri", Skill 1-5,
# captioned GameUI_Heroes_CreateCharacter_SkillPreview_Miri_01..05).
GRID_CLASSES = (('Miri', 11, 'NewCharacterDialog_V2_IMiri.dds', (70, 136), (144, 140), 'DRAKER',
                 ('video/skill/skill_miri_dragon_striker.usm', 'video/skill/skill_miri_sp3.usm',
                  'video/skill/skill_miri_sp2.usm', 'video/skill/skill_miri_sp4.usm', 'video/skill/skill_miri_sp5.usm')),)
GRID_DONOR = 'Delia'
GRID_DIALOG = 'scaleform/newcharacterdialog_v2.gfx'
GRID_ARRAY = 'characterTypeArray'
CREATION_SCENE = 'maps/lobby_beautyshop_change/lobby_beautyshop_change.bsp'


def grid_dialog_with_classes(data: bytes, classes=GRID_CLASSES) -> bytes | None:
    out = data
    for label, index, image, size, cell, weapon, skills in classes:
        out = gfx_patch.with_class_button(out, label, image, size, cell, GRID_DONOR) or out
        code = gfx_patch.grid_class_actions(label, index, GRID_DONOR, weapon, skills)
        out = gfx_patch.with_root_actions(out, GRID_ARRAY, code) or out
    return None if out == data else out


def creation_scene_with_classes(data: bytes, classes=GRID_CLASSES) -> bytes | None:
    return bsp_entities.with_creation_actors(data, GRID_DONOR.lower(), tuple(c[0].lower() for c in classes))


# Loose 1.69 files of the copy (read before the packs, docs/future/delia-class-port.md 2.4) a class needs
# changed: the customization movie, where the class takes the donor's Height and Bust sliders
# (gfx_patch.class_alias_actions; C4 MG1). The first change keeps the file as <file>.<sha16>.pre-classes.bak.
CUSTOMIZATION_DIALOG = 'scaleform/CreateCharacterDialog.gfx'
CUSTOMIZATION_ANCHOR = 'BodyShapeCommon_loadBodyShapeDefault'
SLIDER_DONOR = 10  # the Delia: natural height 92 in the server, as the Miri (patch_class_routing server_constants)


def customization_dialog_with_classes(data: bytes, classes=GRID_CLASSES) -> bytes | None:
    out = data
    for label, index, *_ in classes:
        code = gfx_patch.class_alias_actions(index, SLIDER_DONOR)
        out = gfx_patch.with_root_actions(out, CUSTOMIZATION_ANCHOR, code) or out
    return None if out == data else out


LOOSE_FIXES = {CUSTOMIZATION_DIALOG: customization_dialog_with_classes}


def apply_loose_fixes(client_copy: Path, apply_changes: bool, fixes: dict = LOOSE_FIXES) -> list[str]:
    changed = []
    for path, fix in fixes.items():
        target = client_copy / path
        if not target.is_file():
            continue
        data = target.read_bytes()
        out = fix(data)
        if out is None:
            continue
        changed.append(path)
        if apply_changes:
            backup = target.with_name(f'{target.name}.{hashlib.sha256(data).hexdigest()[:16]}.pre-classes.bak')
            if not backup.exists():
                backup.write_bytes(data)
            target.write_bytes(out)
    return changed


# The Delia's fix belongs to her layer (v2, class_layers) and the others to the Miri's (v3). Without a layer
# (`classes` None, the lab copy) every fix runs once an imported class is staged, as before the layers.
DELIA_FIXES = {'models/player/_anim/female/delia/pc_delia_town_motion.mdl':
               lambda data, read: mdl_anim.town_jump_on_back(data, read(mdl_anim.TOWN_JUMP_DONOR))}
MIRI_FIXES = {UI_ELEMENTS: lambda data, read: ui_elements_with_classes(data),
              SELECT_DIALOG: lambda data, read: select_dialog_with_classes(data),
              GRID_DIALOG: lambda data, read: grid_dialog_with_classes(data),
              CREATION_SCENE: lambda data, read: creation_scene_with_classes(data),
              key_list.PATH: lambda data, read: key_list.with_class_rows(data)}
ORIGINAL_FIXES = {**DELIA_FIXES, **MIRI_FIXES}
STORY_LIST = 'scaleform/storylinelist.gfx'
STORY_WHEEL = 'scaleform/npctalkdialog.gfx'
# 1.69 files the NA stage content needs changed (stage layer, class_layers.STAGE_VERSIONS, and the lab copy
# with the stage marker).
STAGE_FIXES = {UI_ELEMENTS: lambda data, read: ui_elements_with_classes(data, STAGE_UI_ELEMENTS),
               # Berbhe among the places of the story list, as in the NA's movie
               STORY_LIST: lambda data, read: gfx_patch.with_story_stage(data, 'Berbe', 'Morvan'),
               # with the new stories an NPC has more than the eight its wheel shows
               STORY_WHEEL: lambda data, read: gfx_patch.with_story_wheel(data)}
# The departure button of Ein Lacher (N95-12): the start menu is in a pack, the bottom bar a loose file. Only with the
# button's picture staged, which comes with the content `ein-lacher` (stage_na_content.py, gfx_patch.sailing_button_dds).
START_MENU, BOTTOM_BAR = 'scaleform/startmenupanel_v2.gfx', 'scaleform/BottomPanel_V2.gfx'
SAILING_PICTURE = 'scaleform/' + gfx_patch.SAILING_IMAGE.lower()


def has_sailing_button(files: list[tuple[str, Path, str]]) -> bool:
    return any(path == SAILING_PICTURE for path, _, _ in files)


def content_fixes(files: list[tuple[str, Path, str]]) -> dict:
    """The 1.69 files changed for a staged content among `files` only."""
    return {START_MENU: lambda data, read: gfx_patch.with_sailing_menu_button(data)} if has_sailing_button(files) else {}


def apply_loose_film(client_copy: Path, path: str, changed, apply_changes: bool) -> bool:
    """A loose film of the copy as changed(original) makes it, from the original kept beside it; the original again when
    that is None. False when the copy has no such film."""
    target = client_copy / path
    if not target.is_file():
        return False
    backup, data = target.with_name(target.name + '.pre-ein-lacher.bak'), target.read_bytes()
    original = backup.read_bytes() if backup.is_file() else data
    wanted = changed(original) or original
    if apply_changes and wanted != data:
        if not backup.is_file():
            backup.write_bytes(data)
        target.write_bytes(wanted)
    return True


def apply_bottom_bar(client_copy: Path, button: bool, apply_changes: bool) -> str:
    """The loose bottom bar with the departure button, or the 1.69's when the content is out."""
    # with_sailing_bar_button answers None for a bar that came with the button
    if not apply_loose_film(client_copy, BOTTOM_BAR, lambda bar: gfx_patch.with_sailing_bar_button(bar) if button else None,
                            apply_changes):
        return 'no file'
    return ('with' if button else 'without') + ' the departure button'


CHAT_FILM = 'scaleform/ChatPanel_V2.gfx'


def apply_chat(client_copy: Path, hides: bool, apply_changes: bool) -> str:
    """The loose chat film whose panel Enter with no text hides (gfx_patch.with_chat_hide), or the 1.69's."""
    if not apply_loose_film(client_copy, CHAT_FILM, lambda film: gfx_patch.with_chat_hide(film) if hides else None, apply_changes):
        return 'no file'
    return 'hides with Enter' if hides else '1.69'


# The list of the titles of Ein Lacher. The 1.69 has an unfinished loose film of that name: its client.dll never names
# it and none of its films opens it, so no code of the 1.69 calls the film or answers it. The NA's takes its place, always loose and
# never in a pack, so that which of the two is read first does not matter.
TITLES_FILM = 'scaleform/AchievementDialog.gfx'
# In the client.dll that opens the film (client-native/src/equal_quest_achievement.cpp).
TITLES_COMMAND = b'AchievementDialog.updateAchieveInfo'


def packed_content(files: list[tuple[str, Path, str]], taken: set[str]) -> list[tuple[str, Path, str]]:
    """The staged content that goes in packs: not what a class also has, nor the film kept loose."""
    return [f for f in files if f[0] not in taken and f[0] != TITLES_FILM.lower()]


def apply_titles_film(client_copy: Path, staged: list[tuple[str, Path, str]], apply_changes: bool) -> str:
    dll = client_copy / 'bin/client.dll'
    opens = dll.is_file() and TITLES_COMMAND in dll.read_bytes()
    film = next((file for path, file, _ in staged if opens and path == TITLES_FILM.lower()), None)
    if not apply_loose_film(client_copy, TITLES_FILM, lambda _: film.read_bytes() if film else None, apply_changes):
        return 'no file'
    return 'NA' if film else '1.69'


def layer_fixes(classes: tuple[str, ...] | None, class_files: list, stage: bool = False) -> dict:
    """ORIGINAL_FIXES of a class layer: the Delia's with her, the Miri's with her staged files; STAGE_FIXES
    with the stage content."""
    if classes is None:
        base = ORIGINAL_FIXES if class_files else {}
    else:
        base = {**(DELIA_FIXES if 'delia' in classes else {}),
                **(MIRI_FIXES if 'miri' in classes and class_files else {})}
    if not stage:
        return base

    def both(first, second):  # Either may answer None: nothing to change.
        def fix(data, read):
            done = first(data, read)
            then = second(data if done is None else done, read)
            return done if then is None else then
        return fix
    return {**base, **{path: both(base[path], fix) if path in base else fix for path, fix in STAGE_FIXES.items()}}


def fixed_packs(plain: bytes, client_copy: Path, fixes: dict = ORIGINAL_FIXES) -> dict[Path, dict[str, object]]:
    """Original pack -> lower-case file name -> fix, for the 1.69 files a staged class needs changed."""
    packs: dict[Path, dict[str, object]] = {}
    for path, fix in fixes.items():
        packs.setdefault(original_pack(plain, path, client_copy), {})[path.rsplit('/', 1)[1].lower()] = fix
    return packs


# Class scripts in a folder the 1.69 already has go into the 1.69's own (last) pack of that folder: the
# client did not read them from a new part of the folder (C4 MI6: no key of the Miri's action-state,
# expression or keyword scripts reached memory, while her new folders and the merged scripts load).
# The Draker's chain material (M7f) joins the 1.69's cable pack the same way, for the same doubt; so do the
# event script and the chain sounds of the rope hook (stage_linkrope.py).
INJECTED_PREFIXES = ('scripts/', 'materials/cable/', 'models/player/_anim/commonmotion_rope.txt',
                     'sound/action/action_chain_move_')


def injected_packs(plain: bytes, files: list[tuple[str, Path, str]], client_copy: Path,
                   prefixes: tuple[str, ...] = INJECTED_PREFIXES) -> dict[Path, list[tuple[str, Path, str]]]:
    """Original pack (the folder's last part in the original index) -> files (game path, file, SHA-256)
    under `prefixes` added to it."""
    names = set(hfs.index_packs(plain))
    out: dict[Path, list[tuple[str, Path, str]]] = {}
    for path, file, sha in files:
        if not path.startswith(prefixes):
            continue
        folder = path.rsplit('/', 1)[0]
        parts = [part for part in range(64) if hfs.pack_name(folder, part) in names]
        if parts:
            pack = client_copy / 'hfs' / (hfs.pack_name(folder, max(parts)) + '.hfs')
            out.setdefault(pack, []).append((path, file, sha))
    return out


def class_pack_plan(files: list[tuple[str, Path, str]], taken: set[str]) -> list[tuple[str, str, list[tuple[str, Path, str]]]]:
    """New packs for the staged class files: per folder, the parts after the ones the index has, each up
    to CLASS_PART_LIMIT plain bytes."""
    folders: dict[str, list] = {}
    for path, file, sha in files:
        folder, name = path.rsplit('/', 1)
        folders.setdefault(folder, []).append((name, file, sha))
    plan = []
    for folder, entries in sorted(folders.items()):
        part = 0
        current, size = [], 0
        for entry in entries:
            length = entry[1].stat().st_size
            if current and size + length > CLASS_PART_LIMIT:
                while hfs.pack_name(folder, part) in taken:
                    part += 1
                plan.append((hfs.pack_name(folder, part), folder, current))
                part += 1
                current, size = [], 0
            current.append(entry)
            size += length
        while hfs.pack_name(folder, part) in taken:
            part += 1
        plan.append((hfs.pack_name(folder, part), folder, current))
    return plan


def class_entry(folder: str, name: str, file: Path) -> tuple[str, object, int]:
    """Sounds are stored plain, the rest as .comp, as the 1.69 packs do."""
    if folder == 'sound' or folder.startswith('sound/'):
        return name, file.read_bytes, hfs.DEFAULT_ATTR
    return name + '.comp', lambda: hfs.comp_wrap(file.read_bytes(), 6), hfs.DEFAULT_ATTR


def class_packs(client_copy: Path, plan: list, ks: bytes, apply_changes: bool) -> tuple[list, int]:
    """(pack name, pack_files list) of each class pack and how many were written. A pack is rebuilt only
    when its file list or a file's SHA-256 changed (class-packs.json in lab-backup)."""
    cache_path = client_copy / 'lab-backup' / CLASS_PACKS
    cache = json.loads(cache_path.read_text(encoding='utf-8')) if cache_path.exists() else {}
    listed, built, fresh = [], 0, {}
    for name, folder, entries in plan:
        key = hashlib.sha256(json.dumps([(n, sha) for n, _, sha in entries]).encode()).hexdigest()
        path = client_copy / 'hfs' / (name + '.hfs')
        known = cache.get(name, {})
        if known.get('key') == key and path.is_file() and path.stat().st_size == known.get('size'):
            files = [tuple(f) for f in known['files']]
        elif apply_changes:
            files = hfs.write_pack(path, [class_entry(folder, n, f) for n, f, _ in entries], ks)
            built += 1
        else:
            built += 1
            continue
        fresh[name] = {'key': key, 'size': path.stat().st_size, 'files': files}
        listed.append((name, files))
    if apply_changes:
        cache_path.parent.mkdir(exist_ok=True)
        cache_path.write_text(json.dumps(fresh), encoding='utf-8')
    return listed, built


def apply_hfs(client_copy: Path, items: list[dict], keystream: Path, apply_changes: bool, assets: Path = ASSETS,
              overrides: dict | None = None, collab_texts: dict | None = None,
              classes: tuple[str, ...] | None = None, numbering: list[dict] | None = None,
              stage: bool = False) -> dict:
    """Rebuilds the English text packs (item text) and the scripts pack (player_costume.txt entries) from their
    backups, adds packs for the items' asset files and points the HFS index at them (docs/future/
    game-launcher.md, L0-e to L0-g). Without items, the original packs and index come back."""
    if not keystream.is_file():
        return {'hfs': 'skipped: no keystream', 'keystream': str(keystream)}
    ks = hfs.load_keystream(keystream)
    backup_dir = client_copy / 'lab-backup'
    added_list = backup_dir / 'added-packs.json'
    retired_list = backup_dir / 'retired-packs.json'
    index = client_copy / INDEX
    texts = [(client_copy / 'hfs' / (hfs.pack_name(f) + '.hfs'), f.rsplit('/', 1)[1]) for f in TEXT_FOLDERS]
    scripts = client_copy / 'hfs' / (hfs.pack_name(SCRIPTS_FOLDER) + '.hfs')
    merges = class_merges(assets, classes)
    # laboratory tests of this copy (lab_tests.py): never the server client tree, which lists none
    tests = lab_tests.enabled(client_copy) if stage else frozenset()
    if stage:
        merges += content_merges(assets, tests)  # NA stage content, as its rows (apply)
    original_index = backup_dir / index.name if (backup_dir / index.name).exists() else index
    merged = merge_packs(hfs.decode_index(original_index.read_bytes()), merges, client_copy) if merges else {}
    class_files = class_asset_files(assets, classes)
    if stage:
        # a file a staged class also has (the Miri's draker_dullahan.mdl) keeps the class's copy
        taken = {f[0] for f in class_files}
        class_files = sorted(class_files + packed_content(content_asset_files(assets, tests), taken))
    # Replacement models of base items (item editor): staged class files are swapped, 1.69 files
    # rewritten inside their pack and new files packed after the classes.
    replacements = replacement_files(overrides, assets)
    if stage:
        replacements += content_replacements(assets, tests)  # the NA board movie (N95-4)
    class_files, replaced, replacement_new = split_replacements(
        hfs.decode_index(original_index.read_bytes()), replacements, class_files, client_copy)
    injected = injected_packs(hfs.decode_index(original_index.read_bytes()), class_files, client_copy)
    injected_paths = {path for pack in injected.values() for path, _, _ in pack}
    fixes = {**layer_fixes(classes, class_files, stage), **content_fixes(class_files), **lab_tests.fixes(tests)}
    fixed = fixed_packs(hfs.decode_index(original_index.read_bytes()), client_copy, fixes) if fixes else {}
    for pack, files in replaced.items():
        for name, fix in files.items():
            if name in fixed.get(pack, {}):
                raise PreparationError(f'{name} has a lab fix and a replacement model.')
            fixed.setdefault(pack, {})[name] = fix
    class_files = [f for f in class_files if f[0] not in injected_paths]
    collab_files = collab_asset_files(assets)
    if {f[0] for f in collab_files} & {f[0] for f in class_files}:
        raise PreparationError('A collab asset is also a class file.')
    # Collab files of a folder the 1.69 has (item icons) join its last pack, as the class scripts (C4 MI6:
    # the client does not read a new part of an existing folder); new folders get new packs.
    collab_injected = injected_packs(hfs.decode_index(original_index.read_bytes()), collab_files, client_copy, ('',))
    for pack, files in collab_injected.items():
        injected.setdefault(pack, []).extend(files)
    collab_in_packs = {path for files in collab_injected.values() for path, _, _ in files}
    collab_new = [f for f in collab_files if f[0] not in collab_in_packs]
    # Every pack with a backup comes back to it unless rebuilt below (a merge that was undone).
    restored = [client_copy / 'hfs' / p.name for p in backup_dir.glob('*.hfs') if p.name != index.name]
    originals = {path: backup_dir / path.name
                 for path in [index, scripts] + [p for p, _ in texts] + sorted(merged) + sorted(injected) + sorted(fixed) + restored}
    previously_added = json.loads(added_list.read_text(encoding='utf-8')) if added_list.exists() else []
    retired = json.loads(retired_list.read_text(encoding='utf-8')) if retired_list.exists() else []
    entries = content_additions.text_entries(items, overrides)
    costumes = [c for item in items for c in item.get('costumes', [])]
    costumes += class_weapon_costumes(assets, classes=classes)
    imports = layer_imports(classes)
    class_tokens = class_imports.class_text(assets / 'classes', imports)
    if stage:
        class_tokens = {**content_text(assets, tests), **class_tokens}  # NA stage content texts
        # the Season 3 storylines in one translation, over the 1.69's older lines of the same keys (story_lines.py)
        entries = {**story_lines.texts(), **entries}
    class_names = [class_imports.read_meta(p)['name'] for p in imports]
    # Collab texts (collabs.py): English where the EU text has no line or a Korean one.
    collab_texts = collab_texts or {}
    if (not items and not entries and not collab_texts and not class_files and not collab_files and not merges and not class_tokens and not replacements
            and not fixes
            and not any(b.exists() for b in originals.values()) and not previously_added
            and not any((client_copy / 'hfs' / name).exists() for name in retired)):
        return {'hfs': 'unchanged: no added items'}
    if apply_changes:
        backup_dir.mkdir(exist_ok=True)
        for path, backup in originals.items():
            if not backup.exists():
                backup.write_bytes(path.read_bytes())
    source = {path: (backup if backup.exists() else path).read_bytes() for path, backup in originals.items()}
    wanted = dict(source)
    rebuilt = []
    if entries or class_tokens or collab_texts:
        for path, language in texts:
            pack = []
            for e in hfs.read_pack(source[path], ks):
                if e.name == f'heroes_text_{language}.txt':
                    e = hfs.Entry(e.name, english_text(e.data, class_names, class_tokens, collab_texts, entries), e.attr)
                pack.append(e)
            wanted[path] = hfs.build_pack(pack, ks)
            rebuilt.append((path.name, wanted[path]))
    by_file: dict[str, list[dict]] = {}
    for costume in costumes:
        by_file.setdefault(script_of(costume['section']), []).append(costume)
    merge_report = {'files': 0, 'blocks': 0, 'lines': 0, 'conflicts': [], 'renumbered': {}}
    # Class merges first (NA lines of the class), then the item editor's entries on top.
    fix_report = []
    original_plain = hfs.decode_index(original_index.read_bytes())

    def read_original(game_path: str) -> bytes:
        """An original 1.69 file, from its pack's backup when the copy has one."""
        pack = original_pack(original_plain, game_path, client_copy)
        raw = (backup_dir / pack.name).read_bytes() if (backup_dir / pack.name).exists() else pack.read_bytes()
        name = game_path.rsplit('/', 1)[1].lower()
        for e in hfs.read_pack(raw, ks):
            if e.name.lower() in (name, name + '.comp'):
                return hfs.comp_unwrap(e.data) if e.name.lower().endswith('.comp') else e.data
        raise PreparationError(f'{pack.name} has no {name}.')

    for path in sorted(set(merged) | set(injected) | set(fixed) | ({scripts} if by_file else set())):
        pending = by_lower_name(merged.get(path, {}))
        fixes = dict(fixed.get(path, {}))
        pack = []
        for e in hfs.read_pack(source[path], ks):
            comp = e.name.endswith('.comp')
            file_name = e.name[:-5] if comp else e.name
            sources = pending.pop(file_name.lower(), [])
            rows = by_file.pop(e.name, None) if path == scripts else None
            fix = fixes.pop(file_name.lower(), None)
            if fix:
                data = fix(hfs.comp_unwrap(e.data) if comp else e.data, read_original)
                if data is not None:
                    e = hfs.Entry(e.name, hfs.comp_wrap(data) if comp else data, e.attr)
                    fix_report.append(file_name)
            if sources or rows:
                plain = hfs.comp_unwrap(e.data) if comp else e.data
                for file, needles in sources:
                    na = file.read_bytes()
                    if file_name == 'player_costume.txt':
                        remap = class_costumes.costume_remap(na, plain, class_costumes.lab_taken(items if numbering is None else numbering), needles)
                        na = class_costumes.rename(na, remap)
                        merge_report['renumbered'] = {f'{s}/{k}': v for (s, k), v in sorted(remap.items())}
                    plain, report = kv_merge.merge(plain, na, needles)
                    merge_report['files'] += 1
                    merge_report['blocks'] += report['blocks']
                    merge_report['lines'] += report['lines']
                    merge_report['conflicts'] += [f'{file_name}:{c}' for c in report['conflicts']]
                if rows and e.name == 'player_costume.txt.comp':
                    plain = with_costumes(plain, rows)
                elif rows:
                    plain = with_script_entries(plain, rows, 'shields' if e.name == 'shields.txt.comp' else 'weapon')
                e = hfs.Entry(e.name, hfs.comp_wrap(plain) if comp else plain, e.attr)
            pack.append(e)
        if pending or fixes:
            raise PreparationError(f'{path.name} has no {sorted(pending or fixes)[0]}.')
        present = {e.name.lower() for e in pack}
        for game_path, file, _ in injected.get(path, []):
            folder, name = game_path.rsplit('/', 1)
            entry_name, data, attr = class_entry(folder, name, file)
            if entry_name.lower() in present:
                raise PreparationError(f'{path.name} already has {entry_name}.')
            pack.append(hfs.Entry(entry_name, data(), attr))
        wanted[path] = hfs.build_pack(pack, ks)
        rebuilt.append((path.name, wanted[path]))
    if by_file:
        raise PreparationError(f'The scripts pack has no {sorted(by_file)[0]}.')
    plain = hfs.decode_index(source[index])
    # NA classes first (gigabytes, written pack by pack), then the item editor's packs after them.
    plan = class_pack_plan(class_files + collab_new, set(hfs.index_packs(plain)))
    listed, class_built = class_packs(client_copy, plan, ks, apply_changes)
    taken = set(hfs.index_packs(plain)) | {name for name, _, _ in plan}
    new_packs = {}
    for name, pack in asset_packs(items, taken, assets, replacement_new).items():
        path = client_copy / 'hfs' / (name + '.hfs')
        new_packs[path] = hfs.build_pack(pack, ks)
        rebuilt.append((path.name, new_packs[path]))
    if rebuilt or listed:
        plain, _ = hfs.sync_listed(plain, [(name, hfs.pack_files(raw, ks)) for name, raw in rebuilt] + listed)
        wanted[index] = hfs.encode_index(plain, source[index][:hfs.INDEX_HEAD])
    wanted.update(new_packs)
    changed = [p for p, data in wanted.items() if not p.exists() or p.read_bytes() != data]
    added = sorted([p.name for p in new_packs] + [name + '.hfs' for name, _, _ in plan])
    # A pack this tool added once and no longer does leaves, also when it came back: the server tree returns
    # to the published version before each refresh, and this folder's lists do not return with it.
    retired = sorted((set(previously_added) | set(retired)) - set(added))
    stale = [path for path in (client_copy / 'hfs' / name for name in retired) if path.exists()]
    if apply_changes:
        for path in changed:
            path.write_bytes(wanted[path])
        for path in stale:
            path.unlink(missing_ok=True)
        added_list.write_text(json.dumps(added), encoding='utf-8')
        retired_list.write_text(json.dumps(retired), encoding='utf-8')
    return {'hfs': 'applied' if items or entries or class_files or collab_files or merges or class_tokens or replacements or fixes else 'restored',
            'text_tokens': len(entries),
            'model_replacements': {'files': len(replacements), 'new': len(replacement_new),
                                   'packs_rewritten': len(replaced)},
            'class_tokens': len(class_tokens),
            'costumes': len(costumes), 'new_packs': sorted(p.name for p in new_packs), 'class_files': len(class_files),
            'collab_files': len(collab_files), 'collab_injected': len(collab_in_packs),
            'class_packs': len(plan), 'class_injected': len(injected_paths), 'class_packs_built': class_built, 'class_merges': merge_report, 'original_fixes': fix_report,
            'hfs_files_changed': len(changed), 'stale_packs': len(stale), 'lab_tests': sorted(tests)}


def apply(client_copy: Path, apply_changes: bool = False, additions: Path = ADDITIONS, edits: dict | None = None,
          items: list[dict] | None = None, keystream: Path | None = None, collab_texts: dict | None = None,
          classes: tuple[str, ...] | None = None, exclude_items: tuple[str, ...] = (),
          sql_dir: Path | None = None, stage: bool | None = None) -> dict:
    """`classes`: the class layer of a client version (class_layers; None = every staged class, the lab copy).
    `stage`: whether the copy takes the NA stage content (stage_imports, the level-95 layer) when the server
    has it on; None = the laboratory copy does, a class layer does not (class_layers.STAGE_VERSIONS do).
    `exclude_items`: added items (item_additions.json or the panel's) left out of the copy, e.g. the item
    editor's test items in the distributed versions; their costume numbers stay taken, so an imported
    class keeps the numbers the server gives it (class_costumes).
    `sql_dir`: where heroes.db3 and its backups are (default: the copy's sql/). The client builder hands a
    local copy: SQLite's journal and syncs over a Docker Desktop bind mount took 71 of the step's 74 minutes."""
    database = reject_original(client_copy / 'sql/heroes.db3')
    if sql_dir is not None:
        database = reject_original(sql_dir / 'heroes.db3')
    if not database.is_file():
        raise PreparationError('The client copy must contain sql/heroes.db3.')
    stage = (classes is None if stage is None else stage) and stage_imports.active()
    rows = json.loads(additions.read_text(encoding='utf-8')).get('ShopInfo', [])
    if stage:
        rows = rows + stage_imports.shop_rows()  # the N95 layer's shop rows
    categories = [r for r in json.loads(additions.read_text(encoding='utf-8')).get('SubCategoryInfo', [])
                  if classes is None or r.get('class') is None or r['class'] in classes]
    ported = None if classes is None else tuple(range(10)) + class_layers.indices(classes)
    edits = content_edits.EMPTY if edits is None else edits
    backup = database.with_name('heroes.db3.pre-lab-additions')
    # What the last run wrote for the item editor (added classes and overridden base classes).
    written = database.with_name('heroes.db3.lab-items.json')
    with closing(sqlite3.connect(database)) as db:
        current = rows_of(db)
        if backup.exists():
            with closing(sqlite3.connect(backup.resolve().as_uri() + '?mode=ro', uri=True)) as original_db:
                original = rows_of(original_db)
        else:
            original = current
        target = target_rows(original, rows, edits, json.loads(additions.read_text(encoding='utf-8')).get('ShopInfoPrice', []))
        if backup.exists():
            with closing(sqlite3.connect(backup.resolve().as_uri() + '?mode=ro', uri=True)) as original_db:
                original_categories = category_rows(original_db)
        else:
            original_categories = category_rows(db)
        current_categories = category_rows(db)
        target_category_rows = target_categories(original_categories, categories) if current_categories else []
        plan = {'mode': 'apply' if apply_changes else 'dry-run', 'database': str(database),
                'shop_rows_missing': len(missing_rows(db, rows)), 'shop_rows': len(rows),
                'edits_version': edits.get('version', 0), 'changed': current != target, 'stage_content': stage,
                'category_rows_changed': current_categories != target_category_rows if current_categories else False}
        numbering = content_additions.load(edits=edits) if items is None else items
        items = [i for i in numbering if i['ItemClass'] not in exclude_items]
        plan['excluded_items'] = sorted({i['ItemClass'] for i in numbering} - {i['ItemClass'] for i in items})
        # Collab outfits wearable by every class (collabs.py), as on the server: chosen from the copy
        # before any lab change (an applied unlock must stay an override, or the next run restores it).
        if backup.exists():
            with closing(sqlite3.connect(backup.resolve().as_uri() + '?mode=ro', uri=True)) as original_db:
                overrides = content_additions.with_collab_unlocks(original_db, content_additions.load_overrides(edits),
                                                                  classes=ported)
        else:
            overrides = content_additions.with_collab_unlocks(db, content_additions.load_overrides(edits), classes=ported)
        previous = json.loads(written.read_text(encoding='utf-8')) if written.exists() else {}
        plan['items'] = len(items)
        plan['item_overrides'] = len(overrides)
        imports = layer_imports(classes)
        plan['class_imports'] = [p.stem for p in imports]
        if apply_changes and (items or overrides or imports) and not backup.exists():
            with closing(sqlite3.connect(backup)) as copy:
                db.backup(copy)
        if apply_changes:
            # B4.5 tuning cells; already-applied values change nothing.
            with db:
                plan['tuning_cells'] = content_edits.apply_client_tuning(db, edits)
            # Item editor: added items replace their earlier copies, removed ones leave, and base
            # items take their overrides over the original cells.
            original = sqlite3.connect(backup.resolve().as_uri() + '?mode=ro', uri=True) if backup.exists() else None
            try:
                with db:
                    # Imported NA classes first (their tables come back to the original rows), then the
                    # item editor's rows on top.
                    if imports or previous.get('imported'):
                        plan['class_rows'] = class_imports.apply_client(db, original, imports,
                                                                        content_additions.class_remap(imports, numbering))
                    # NA stage content (stage_imports: quests, monsters, FeatureMatrix, level cap), after the
                    # classes (FeatureMatrix is theirs to restore): the laboratory copy and the distributed
                    # versions of a stage layer (v4), never the class layers below it.
                    if stage:
                        plan['stage_rows'] = stage_imports.apply_client(db, original)
                        if story_lines.active():
                            plan['story_rows'] = story_lines.apply_client(db)
                    plan['item_rows'] = content_additions.apply_client(db, items, overrides, original, previous)
            finally:
                if original is not None:
                    original.close()
            written.write_text(json.dumps({'added': sorted(i['ItemClass'] for i in items),
                                           'overridden': sorted(overrides),
                                           'imported': [p.stem for p in imports]}), encoding='utf-8')
        if apply_changes and current_categories and current_categories != target_category_rows:
            if not backup.exists():
                with closing(sqlite3.connect(backup)) as copy:
                    db.backup(copy)
            with db:
                db.execute('DELETE FROM SubCategoryInfo')
                db.executemany('INSERT INTO SubCategoryInfo(MainCategoryName, Name, Feature) VALUES(?,?,?)',
                               target_category_rows)
        if apply_changes and current != target:
            if not backup.exists():
                with closing(sqlite3.connect(backup)) as copy:
                    db.backup(copy)
            with db:
                db.execute('DELETE FROM ShopInfo')
                db.executemany('INSERT INTO ShopInfo(' + ','.join('[%s]' % c for c in SHOP_COLUMNS) + ') VALUES(' +
                               ','.join('?' * len(SHOP_COLUMNS)) + ')', [tuple(r[c] for c in SHOP_COLUMNS) for r in target])
            plan['backup'] = str(backup)
    if imports:
        plan['loose_fixes'] = apply_loose_fixes(client_copy, apply_changes)
    keystream = client_copy / 'hfs-keystream.bin' if keystream is None else keystream
    # the button's picture goes in a pack: no bar with it where the packs stay as they are
    staged = content_asset_files(ASSETS, lab_tests.enabled(client_copy)) if stage and keystream.is_file() else []
    plan['bottom_bar'] = apply_bottom_bar(client_copy, has_sailing_button(staged), apply_changes)
    plan['chat'] = apply_chat(client_copy, stage, apply_changes)
    plan['titles_film'] = apply_titles_film(client_copy, staged, apply_changes)
    plan.update(apply_hfs(client_copy, items, keystream, apply_changes, overrides=overrides,
                          collab_texts=collabs.texts() if collab_texts is None else collab_texts,
                          classes=classes, numbering=numbering, stage=stage))
    return plan


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--client-copy', type=Path, required=True)
    parser.add_argument('--apply', action='store_true')
    parser.add_argument('--edits', type=Path, default=content_edits.EDITS,
                        help='published panel edits (content-edits-export); missing = none')
    parser.add_argument('--classes', type=class_layers.parse, default=None,
                        help='class layer of a client version (none|delia|delia,miri); default: every staged class')
    parser.add_argument('--exclude-item', action='append', default=[], metavar='ITEMCLASS',
                        help='added item left out of the copy (repeatable)')
    parser.add_argument('--lab-test', action='append', default=[], metavar='LAB-NAME',
                        help='turn a laboratory test content on in this copy (lab_tests.py; repeatable; with --apply)')
    parser.add_argument('--no-lab-tests', action='store_true', help='turn every laboratory test off (with --apply)')
    args = parser.parse_args()
    try:
        if (args.lab_test or args.no_lab_tests) and not args.apply:
            raise ValueError('--lab-test and --no-lab-tests change the copy: use them with --apply.')
        if args.no_lab_tests:
            lab_tests.set_enabled(args.client_copy, frozenset())
        if args.lab_test:
            lab_tests.set_enabled(args.client_copy, lab_tests.enabled(args.client_copy) | set(args.lab_test))
        print(json.dumps(apply(args.client_copy, args.apply, edits=content_edits.load(args.edits),
                               classes=args.classes, exclude_items=tuple(args.exclude_item))))
    except (PreparationError, ValueError) as error:
        print(json.dumps({'applied': False, 'error': str(error)}))
        return 2
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
