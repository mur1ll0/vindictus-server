import re
import unittest
from pathlib import Path

import key_list
import stage_na_class as stage

ROOT = Path(__file__).resolve().parents[2]
ORIGINAL = ROOT / '.cache/play-client/hfs_extracted' / key_list.PATH  # the extraction, not the packs of the copy
NA = stage.NA_ROOT / key_list.PATH
PRESET = ROOT / '.cache/play-client/hfs_extracted/cfg/config_preset_mouse_ex.cfg'

LIST = ('// "key"\t"value"\t"FeatureName"\r\n'
        '"blank"\t\t"#Heroes_Combat_Title"\t\t""\r\n'
        '"+attack"\t\t"#Heroes_Attack"\t\t""\r\n'
        '"+switch"\t\t"#Heroes_ShieldParry"\t\t"ConVar key_option_switch 10"\r\n'
        '//"+switch"\t\t"#Old"\t\t""\r\n'
        '"+switch"\t\t"#Heroes_Switch"\t\t"ConVar key_option_switch 40"\r\n'
        '"+function"\t\t"#Heroes_SkillCycle"\t\t"ConVar key_option_switch 40"\r\n'
        '\r\n'
        '"cc_chatdialog_toggle"\t\t"#Heroes_ChatDialog_Toggle"\t\t""\r\n'
        '"cc_shared_ui"\t\t"#Heroes_Dlg_Shared"\t\t"SharedInventory"\r\n'
        '"cc_start_menu_ui"\t\t"#GameUI_Heroes_StartMenuPanel_V2_Menu"\t\t"AdvancedUI"\r\n'
        '"blank"\t\t"#Heroes_Developer_Title"\t\t""\r\n'
        '"noclip"\t\t"#Heroes_Noclip"\t\t""\r\n').encode()


def kept(rows: list[tuple[str, str, str]], switch: int, features: tuple[str, ...] = ()) -> set[str]:
    """Commands the options keep, as GameUI.dll decides: the rows before the developer ones whose condition holds."""
    out = set()
    for command, label, condition in rows:
        if label == key_list.DEVELOPER:
            break
        number = re.fullmatch(r'ConVar key_option_switch (-?\d+)', condition)
        if number and int(number[1]) != switch or not number and condition and condition not in features:
            continue
        out.add(command)
    return out


class KeyListTest(unittest.TestCase):
    def test_rows_go_in_whole_beside_their_kind(self):
        rows = key_list.rows(key_list.with_class_rows(LIST))
        commands = [row[0] for row in rows]
        self.assertEqual(rows[4], key_list.CLASS_ROW)  # after the last +switch
        self.assertEqual(rows[commands.index('cc_chatdialog_toggle') + 1], ('messagemode', '#Heroes_Chat', ''))
        self.assertEqual(rows[commands.index('cc_shared_ui') + 1][0], 'cc_cashshop_ui')
        self.assertIn(('cc_start_menu_ui', '#GameUI_Heroes_StartMenuPanel_V2_Menu', ''), rows)
        self.assertEqual(len(rows), len(key_list.rows(LIST)) + 3)
        self.assertEqual([r for r in rows if r[0] == '+function'], [r for r in key_list.rows(LIST) if r[0] == '+function'])
        self.assertEqual(kept(rows, 110) & {'+switch', 'messagemode', 'cc_cashshop_ui', 'cc_start_menu_ui'},
                         {'+switch', 'messagemode', 'cc_cashshop_ui', 'cc_start_menu_ui'})
        self.assertNotIn('+switch', kept(rows, -1))
        self.assertNotIn('+switch', kept(key_list.rows(LIST), 110))

    def test_everything_else_stays_and_a_second_time_changes_nothing(self):
        out = key_list.with_class_rows(LIST)
        self.assertIsNone(key_list.with_class_rows(out))
        old, new = LIST.split(b'\r\n'), out.split(b'\r\n')
        self.assertEqual([line for line in old if line not in new], [line for line in old if b'AdvancedUI' in line])

    def test_refuses_a_list_it_does_not_know(self):
        for bad in (LIST + b'"+switch"\t\t"#Heroes_Miri_SpeedMove"\r\n',  # what kv_merge.py made
                    LIST.replace(b'cc_start_menu_ui', b'other'), LIST.replace(b'cc_shared_ui', b'other')):
            with self.assertRaises(key_list.KeyListError):
                key_list.with_class_rows(bad)

    def test_the_merge_of_pairs_leaves_the_list_alone(self):
        self.assertNotIn(key_list.PATH, stage.SHARED_SCRIPTS)

    @unittest.skipUnless(ORIGINAL.is_file() and PRESET.is_file(), 'needs the extracted 1.69')
    def test_the_original_list_keeps_the_keys_of_the_preset(self):
        rows = key_list.rows(key_list.with_class_rows(ORIGINAL.read_bytes()))
        preset = set(re.findall(r'^bind "[^"]+"\s+"([^"]+)"', PRESET.read_text('latin-1'), re.M)) - {'cancelselect'}  # Esc: the engine's
        on = ('SharedInventory', 'Pet', 'S2EP1', 'ExtremeMode || ExtremeMode_Offline', 'ConVar show_info_key_evy 0')
        # q is of the Kay's and the Lynn's lists only, as before
        self.assertEqual(preset - kept(rows, 110, on), {'+function'})
        self.assertEqual(preset - kept(rows, 40, on), set())

    @unittest.skipUnless(NA.is_file(), 'needs the NA files')
    def test_the_row_is_the_one_of_the_na(self):
        found = [re.findall(r'"([^"]*)"', line) for line in NA.read_text('utf-8', 'replace').splitlines() if 'key_option_switch 110"' in line]
        command, label, condition = key_list.CLASS_ROW
        self.assertEqual(found, [[command, label, '', condition]])


if __name__ == '__main__':
    unittest.main()
