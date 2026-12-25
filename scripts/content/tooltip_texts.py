"""The texts of an item's tooltip that say what a scroll (enchant) and a set give, from what the server gives.

The 1.69 text files lack them for part of the content: 120 of the 267 sets have no bonus line (Regina's among them),
11 sets and 47 scrolls have no English name, and 25 scrolls no line of their effect; 89 bonus lines of sets name other
numbers than SetEffectInfo. The NA text files dropped the set lines (its client computes them).

  - set_tokens: name and bonus of every set, the bonus always from SetEffectInfo;
  - scroll_tokens: name, effect and condition of the scrolls whose 1.69 line is missing or untranslated: a plain stat
    from EnchantStatInfo in the 1.69's own wording, a status effect ('@enchant_balance+1') in the words of another
    1.69 scroll with the same effect or of the NA.
The panel's catalog (export_panel_catalog.py) and the client copy (stage_na_content.py, content `na-scrolls`) use both.
"""
from __future__ import annotations
import collections
import re
import sqlite3

TOKEN = re.compile(r'^[ \t]*"([^"\r\n]+)"[ \t]+"((?:[^"\\\r\n]|\\.)*)"', re.M)
KOREAN = re.compile('[\\u1100-\\u11ff\\u3130-\\u318f\\uac00-\\ud7a3]')
STAT = re.compile(r'(\w+)([+-])(\d+|\{0\})')
SCROLL_NAME = 'GAMEUI_HEROES_ATTRIBUTE_{slot}_{scroll}'
SCROLL_STAT = 'GAMEUI_HEROES_ENCHANTSTAT_{scroll}_{order}'
SCROLL_CONDITION = 'GAMEUI_HEROES_ENCHANTCONDITION_{scroll}_{order}'
SET_NAME = 'HEROES_ITEM_SETITEM_NAME_{set}'
SET_BONUS = 'HEROES_SET_ITEM_DESC_{set}_{pieces}'
# The words of the 1.69 scroll lines ('Critical Rate +3%', 'PVP +40 ATT')
WORDS = {'ATK': 'ATT {}', 'MATK': 'M. ATT {}', 'DEF': 'DEF {}', 'STR': 'STR {}', 'DEX': 'AGI {}', 'INT': 'INT {}',
         'WILL': 'WIL {}', 'HP': 'HP {}', 'STAMINA': 'Stamina {}', 'Balance': 'Balance {}', 'ATK_Speed': 'Attack Speed {}',
         'Critical': 'Critical Rate {}%', 'Res_Critical': 'Critical Resistance {}%', 'ATK_Absolute': 'Additional Damage {}',
         'PVP_ATK': 'PVP {} ATT', 'PVP_MATK': 'PVP {} M. ATT', 'PVP_DEF': 'PVP {} DEF'}
SET_WORDS = {**WORDS, 'Critical': 'Critical {}', 'Res_Critical': 'Critical Resistance {}'}
# Names both text files have in Korean only, in our translation
OWN_NAMES = {
    'speedy_mooncakes': 'Swift', 'petal_mooncakes': 'Petal', 'fervor_mooncakes': 'Fervor', 'bestcouple': 'Best Couple',
    'random_test': 'Test', 'inner_test': 'Gentle', 'berserker': 'Furious', 'nexon_100': 'Time-Linking',
    'hp50day30': 'Generous', 'hp50day7': 'Generous', 'hp500day7': 'Fairly Generous', 'hp500day30': 'Fairly Generous',
    'hp500day60': 'Fairly Generous', 'hp1000day90': 'Very Generous', 'atk50day7': 'Heartless', 'atk500day7': 'Fairly Heartless',
    'atk500day30': 'Fairly Heartless', 'def50day7': 'Benevolent', 'def500day7': 'Fairly Benevolent',
    'def500day30': 'Fairly Benevolent', 'speed1day7': 'Hasty', 'speed2day7': 'Fairly Hasty', 'speed2day30': 'Fairly Hasty'}
OWN_EFFECTS = {
    '@enchant_berserker+1': 'Chance: ATT +3000 and M. ATT +3000 for 60 sec', '@enchant_bestcouple+1': 'A best couple, overflowing with love',
    '@enchant_town_move_speed+1': 'Increases your movement speed in town'}
OWN_CONDITIONS = {'skillrank>=(skill_critical_hit,9)': 'Requires Critical Hit Rank 7 or above.', 'level>=(70)': 'Requires Level 70 or above.'}
OWN_SETS = {
    'frosthard_expire_set': 'Frost Peak Hard Armor Set (12 hours)', 'lorica_expire_set': 'Lorica Plate Set (12 hours)',
    'midnight_expire_set': 'Midnight Wedding Set (12 hours)', 'royallight_term_5_set': 'Royal Cadet Light Armor Set (Limited Time)',
    's2_nighthawk_day30': 'Nighthawk Set (30 Days)', 's2_royalguard_hard_day30': 'Royal Guard Hard Set (30 Days)',
    'southern_giant_expire_set': 'Exquisite Wild Southern Winter Set (12 hours)', 'whiteshark_set_30days': 'White Shark Set (30 Days)',
    'halloween_jajp_2014_acc_set': 'Halloween Accessory Set'}


class TextError(ValueError):
    pass


def lines(text: str) -> dict[str, str]:
    """key in upper case -> value of a localization file."""
    out: dict[str, str] = {}
    for key, value in TOKEN.findall(text):
        out.setdefault(key.upper(), value)
    return out


def english(texts: dict[str, str], key: str) -> str | None:
    value = texts.get(key.upper())
    return value if value and value.strip() and not KOREAN.search(value) else None


def stat_line(stat: str, words: dict[str, str] = WORDS) -> str | None:
    """'ATK+30' -> 'ATT +30'; None for a status effect."""
    found = STAT.fullmatch(stat)
    if not found or found.group(1) not in words:
        return None
    return words[found.group(1)].format(found.group(2) + found.group(3))


def set_tokens(db: sqlite3.Connection, texts: dict[str, str], na: dict[str, str] | None = None) -> dict[str, str]:
    """Name (where `texts` has none in English) and bonus of every set. A count without effects has no line: it is ''
    where `texts` says something, for the reader to drop."""
    bonus: dict[tuple[str, int], list[str]] = collections.defaultdict(list)
    names = {}
    for name, count, target, amount in db.execute('SELECT SetID, SetCount, EffectTarget, Amount FROM SetEffectInfo'):
        amount = int(amount)
        line = stat_line(f'{target}{"+" if amount >= 0 else "-"}{abs(amount)}', SET_WORDS)
        if line is None:
            raise TextError(f'Set {name}: no words for {target}')
        if line not in bonus[(name.upper(), int(count))]:  # the table repeats rows of some sets
            bonus[(name.upper(), int(count))].append(line)
        names[name.upper()] = name
    for (name,) in db.execute('SELECT DISTINCT SetID FROM SetItemInfo'):
        names.setdefault(name.upper(), name)
    out = {}
    for upper, name in sorted(names.items()):
        key = SET_NAME.format(set=upper)
        if english(texts, key) is None:
            out[key] = english(na or {}, key) or OWN_SETS.get(name.lower()) or derived_set_name(name)
        for pieces in range(2, 9):
            key = SET_BONUS.format(set=upper, pieces=pieces)
            if (upper, pieces) in bonus:
                out[key] = ''.join(line + '\\n' for line in bonus[(upper, pieces)])
            elif texts.get(key):
                out[key] = ''
    return out


def derived_set_name(name: str) -> str:
    return ' '.join(w.capitalize() for w in name.split('_') if w and w.lower() != 'set') + ' Set'


def _twin(name: str) -> str:
    """The scroll a sure one (`..._100`) copies."""
    return re.sub(r'(_maxbind)?_100$', '', name)


def na_effects(na_db: sqlite3.Connection, na: dict[str, str]) -> dict[str, str]:
    """status effect of a scroll ('@enchant_hp+1') -> the NA's words for it, which it keeps by EnchantGroup."""
    out: dict[str, str] = {}
    for group, order, stat in na_db.execute("SELECT EnchantGroup, [Order], Stat FROM EnchantStatInfo WHERE Stat LIKE '@%' ORDER BY rowid"):
        if line := english(na, SCROLL_STAT.format(scroll=group, order=order)):
            out.setdefault(stat, line.strip())
    return out


def scroll_tokens(db: sqlite3.Connection, texts: dict[str, str], na: dict[str, str],
                  effects: dict[str, str] | None = None) -> dict[str, str]:
    """The missing lines of every scroll of EnchantInfo; a line nobody can write is an error. `effects`: na_effects."""
    scrolls = {name: str(prefix).lower() in ('true', '1') for name, prefix in db.execute('SELECT EnchantClass, IsPrefix FROM EnchantInfo')}
    rows = [r for r in db.execute('SELECT EnchantClass, [Order], Condition, Stat FROM EnchantStatInfo ORDER BY EnchantClass, [Order]')
            if r[0] in scrolls]
    # what each status effect is called: the NA's words, then those of another scroll
    effects = dict(effects or {})
    for source in (na, texts):
        for name, order, _, stat in rows:
            line = english(source, SCROLL_STAT.format(scroll=name, order=order))
            if stat.startswith('@') and line:
                effects.setdefault(stat, line)
    out, lost = {}, []

    def give(key: str, value: str | None) -> None:
        if value is None:
            lost.append(key)
        else:
            out[key.upper()] = value

    for name, prefix in scrolls.items():
        slot = 'PREFIX' if prefix else 'SUFFIX'
        key = SCROLL_NAME.format(slot=slot, scroll=name)
        if english(texts, key) is None:
            twin = _twin(name)
            wind = re.sub(r'^winds_', '', twin)

            def base(scroll: str) -> str | None:
                own = SCROLL_NAME.format(slot=slot, scroll=scroll)
                return english(texts, own) or english(na, own) or OWN_NAMES.get(scroll)
            named = base(wind)
            give(key, base(name) or (f'Wind {named}' if named and wind != twin else base(twin)))
    for name, order, condition, stat in rows:
        key = SCROLL_STAT.format(scroll=name, order=order)
        if english(texts, key) is None:
            give(key, stat_line(stat) or english(na, key) or effects.get(stat) or OWN_EFFECTS.get(stat))
        key = SCROLL_CONDITION.format(scroll=name, order=order)
        if condition is None:
            if key.upper() not in texts:
                out[key.upper()] = ''  # the client writes the key of a line it lacks
        elif english(texts, key) is None:
            give(key, english(na, key) or OWN_CONDITIONS.get(condition))
    if lost:
        raise TextError(f'{len(lost)} scroll line(s) nobody wrote: {sorted(lost)[:8]}')
    return out


def idle_conditions(db: sqlite3.Connection, texts: dict[str, str]) -> dict[str, str]:
    """'' for the condition lines of effects the server gives without a condition (two scrolls)."""
    keys = [SCROLL_CONDITION.format(scroll=n, order=o).upper()
            for n, o in db.execute('SELECT EnchantClass, [Order] FROM EnchantStatInfo WHERE Condition IS NULL')]
    return {k: '' for k in keys if texts.get(k)}
