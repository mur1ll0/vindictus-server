"""The key list of the options, `scripts/heroes_kb_act.lst`, for an imported class.

GameUI.dll of the 1.69 (0x10032190) reads it as groups of three strings, whatever the line: command, label, condition (a
feature of the FeatureMatrix, or `ConVar <name> <number>`). The NA has a fourth, a label the row replaces, before the condition.
kv_merge.py reads pairs, so it cut the NA's row of the Miri in half and left it after the developer rows, where nothing reads it.

Applying the options (0x10033b30) takes every key off (`unbindall`), gives back those of the rows shown and writes
cfg/config_<class>_ex.cfg: a key whose command has no row is lost for that class (docs/future/miri-class-port.md 3.6).
"""
from __future__ import annotations
import re

PATH = 'scripts/heroes_kb_act.lst'
DEVELOPER = '#Heroes_Developer_Title'  # the 1.69 stops here with `developer 0`
# The Miri's Tab: the NA's row (heroes_kb_act.lst: "+switch" "#Heroes_Miri_SpeedMove" "" "ConVar key_option_switch 110"). The
# number is the one client-native/src/key_options.cpp gives her.
CLASS_ROW = ('+switch', '#Heroes_Miri_SpeedMove', 'ConVar key_option_switch 110')
# Keys of the 1.69's own preset (config_preset_mouse_ex.cfg) without a row in either list, with labels the 1.69 has:
# (row, command of the row it goes after).
KEPT_ROWS = ((('messagemode', '#Heroes_Chat', ''), 'cc_chatdialog_toggle'),
             (('cc_cashshop_ui', '#GameUI_Heroes_CashShopDialog_Title', ''), 'cc_shared_ui'))
# Its row asks for AdvancedUI in both lists, a feature the laboratory's locale (EN-EU-X-GM) has off: its key was lost too.
ALWAYS = 'cc_start_menu_ui'

ROW = re.compile(r'[ \t]*"([^"]*)"[ \t]*"([^"]*)"[ \t]*"([^"]*)"[ \t]*(?://.*)?')


class KeyListError(ValueError):
    pass


def rows(data: bytes) -> list[tuple[str, str, str]]:
    """The rows as the 1.69 reads them: strings three by three, without the comments."""
    text = '\n'.join(line for line in data.decode('latin-1').splitlines() if not line.lstrip().startswith('//'))
    strings = re.findall(r'"([^"]*)"', text)
    if len(strings) % 3:
        raise KeyListError(f'{PATH} is not in rows of three.')
    return [tuple(strings[i:i + 3]) for i in range(0, len(strings), 3)]


def with_class_rows(data: bytes) -> bytes | None:
    """The 1.69's list with the Miri's row and the rows that keep the other keys; None when it has them all."""
    rows(data)
    lines = data.decode('latin-1').split('\r\n')

    def places(command: str) -> list[int]:
        return [i for i, line in enumerate(lines) if (row := ROW.fullmatch(line)) and row[1] == command]

    def add(row: tuple[str, str, str], after: str) -> None:
        if any(ROW.fullmatch(lines[i]).groups() == row for i in places(row[0])):
            return
        found = places(after)
        if not found:
            raise KeyListError(f'{PATH} has no row of {after}.')
        lines.insert(found[-1] + 1, '\t\t'.join(f'"{text}"' for text in row))

    add(CLASS_ROW, '+switch')
    for row, after in KEPT_ROWS:
        add(row, after)
    if not places(ALWAYS):
        raise KeyListError(f'{PATH} has no row of {ALWAYS}.')
    for i in places(ALWAYS):
        start, end = ROW.fullmatch(lines[i]).span(3)
        lines[i] = lines[i][:start] + lines[i][end:]
    out = '\r\n'.join(lines).encode('latin-1')
    return None if out == data else out
