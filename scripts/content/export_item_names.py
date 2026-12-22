"""English names for the admin panel (B4.3): items (name and description), skills and status
effects, from the client's english_eu localization (heroes_text_english_eu.txt), keyed like the
client looks them up: HEROES_ITEM_NAME_/HEROES_ITEM_DESC_<CLASS>, HEROES_SKILL_NAME_<SKILL> and
HEROES_STATUS_NAME_<TYPE>, with the key in upper case. Text the EU localization never translated
(Korean/CJK) is left out, as in export_cash_shop.py. Read-only; no game state."""
import argparse, json, pathlib, re
from export_cash_shop import LOCALIZED, UNTRANSLATED
from export_item_catalog import digest
import class_imports
import collabs
import content_additions
import stage_imports

ROOT = pathlib.Path(__file__).resolve().parents[2]
KEY = re.compile(r'^[A-Z0-9_]{1,96}$')
ENTRY = re.compile(r'^\s*"(HEROES_(?:ITEM_NAME|ITEM_DESC|SKILL_NAME|STATUS_NAME)_[^"]+)"\s+"(.*)"\s*$', re.M)
STAGED = ROOT / '.cache/private-assets/content'
PREFIXES = {'items': 'HEROES_ITEM_NAME_', 'skills': 'HEROES_SKILL_NAME_', 'status_effects': 'HEROES_STATUS_NAME_'}


def usable(text, limit):
    return text is not None and len(text) <= limit and not UNTRANSLATED.search(text)


def localized_entries(path):
    data = path.read_bytes()
    if len(data) > 64 * 1024 * 1024 or data[:2] != b'\xff\xfe':
        raise ValueError('Localized text must be bounded UTF-16LE')
    return dict(ENTRY.findall(data.decode('utf-16')))


def known_items():
    """Item classes of the server content with its laboratory layers, in upper case."""
    db = content_additions.connect(content_additions.SERVER_DATABASE)
    try:
        return {row[0].upper() for row in db.execute('SELECT ItemClass FROM ItemClassInfo') if row[0]}
    finally:
        db.close()


def staged_entries(assets=STAGED, items=None):
    """NA English of the staged stage contents (content-text.json of scripts/client/stage_na_content.py), keys in
    upper case; laboratory tests (lab-<name>) are left out, as the server's client tree leaves them. With `items`
    (upper case), an item's name and description come only when the server has the item: the keywords of a content
    also match NA items nobody imported, and the panel lists every named item."""
    item_keys = ('HEROES_ITEM_NAME_', 'HEROES_ITEM_DESC_')
    out = {}
    for file in sorted(assets.glob('*/content-text.json')):
        if file.parent.name.startswith('lab-'):
            continue
        data = json.loads(file.read_text(encoding='utf-8'))
        if not isinstance(data, dict):
            raise ValueError(f'Bad content text in {file.parent.name}')
        for key, value in data.items():
            if not (isinstance(key, str) and isinstance(value, str) and ENTRY.match(f'"{key.upper()}" "x"')):
                continue
            upper = key.upper()
            prefix = next((p for p in item_keys if upper.startswith(p)), None)
            if items is not None and prefix and upper[len(prefix):] not in items:
                continue
            out.setdefault(upper, value)
    return out


def read_package(localized_path=LOCALIZED, additions=None, overrides=None, staged=None):
    # The laboratory and panel items' text (item_additions.json, the item editor's overlay) is what
    # the client copy gets too; it goes with the client's own localization only.
    if additions is None:
        additions = content_additions.load() if localized_path == LOCALIZED else []
    if overrides is None:
        overrides = content_additions.load_overrides() if localized_path == LOCALIZED else {}
    # Imported NA classes (class_imports.py): their names where the 1.69 localization has none.
    imported = (class_imports.class_text(imports=class_imports.load_imports(content_additions.CLASS_IMPORTS))
                if localized_path == LOCALIZED else {})
    entries = {**imported, **localized_entries(localized_path)}
    # Stage contents imported from the NA (stage_imports.py): their names where the 1.69 localization has no
    # line or an untranslated one, as the client copy gets them (scripts/client/na_text.py).
    if staged is None:
        staged = staged_entries(items=known_items()) if localized_path == LOCALIZED and stage_imports.active() else {}
    entries.update({k: v for k, v in staged.items() if k not in entries or UNTRANSLATED.search(entries[k])})
    if localized_path == LOCALIZED:
        # Collab texts (collabs.py) where the EU text has no English line.
        entries.update(collabs.missing_in(entries))
    entries.update(content_additions.text_entries(additions, overrides))
    package = dict(format_version=1, source='heroes_text_english_eu', localized_sha256=digest(localized_path))
    for kind, prefix in PREFIXES.items():
        names = {}
        for key, name in entries.items():
            if not key.startswith(prefix):
                continue
            short = key[len(prefix):]
            if not KEY.match(short) or not usable(name, 256):
                continue
            if kind == 'items':
                desc = entries.get('HEROES_ITEM_DESC_' + short)
                desc = desc.replace('\\n', '\n') if desc is not None else None
                # "0" is the localization's own "no description" (the tooltip showed a lone 0)
                names[short] = [name, desc if usable(desc, 4096) and desc.strip() != '0' else None]
            else:
                names[short] = name
        package[kind] = dict(sorted(names.items()))
    if digest(localized_path) != package['localized_sha256']:
        raise ValueError('Localized text changed during export')
    return package


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--output', required=True)
    args = parser.parse_args()
    output = pathlib.Path(args.output).resolve()
    if output.parent != (ROOT / '.cache/private-content').resolve():
        raise ValueError('Private output outside ACL cache')
    package = read_package()
    output.write_text(json.dumps(package, ensure_ascii=True, separators=(',', ':')), encoding='utf-8', newline='\n')
    print('English names exported: %d items, %d skills, %d status effects'
          % (len(package['items']), len(package['skills']), len(package['status_effects'])))


if __name__ == '__main__':
    main()
