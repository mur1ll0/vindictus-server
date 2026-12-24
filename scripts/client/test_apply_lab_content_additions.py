import json
import sqlite3
import struct
import tempfile
import unittest
import unittest.mock
from contextlib import closing
from pathlib import Path

import apply_lab_content_additions as a
from apply_lab_content_additions import apply
from prepare_lab_client import PreparationError

ROW = {'ShopID': 'FERGHUS_Shop', 'Order': 124, 'ItemClass': 'enhance_elixir', 'Count': 1, 'PriceItemClass': 'gold',
       'PriceCount': 4000, 'AppearQuestID': None, 'CharacterBind': 'False', 'ID': None, 'RestrictionResetTime': None,
       'RestrictionPeriodDay': 0, 'RestrictionCount': 0, 'Feature': None}


class StageContentManifestTest(unittest.TestCase):
    def manifest(self, needles=('dullahan', 'npc_ghost'), path='maps/3_23/3_23.bsp'):
        assets = Path(tempfile.mkdtemp())
        root = assets / 'content' / 's3-ep7-donegal-dullahan'
        (root / 'maps/3_23').mkdir(parents=True)
        (root / 'maps/3_23/3_23.bsp').write_bytes(b'VBSP')
        (root / 'merge/scripts').mkdir(parents=True)
        (root / 'merge/scripts/npc_variations.txt').write_bytes(b'"npc_variations" {}')
        (root / a.CONTENT_MANIFEST).write_text(json.dumps({
            'files': [{'path': path, 'sha256': '0' * 64}],
            'merge': [{'path': 'scripts/npc_variations.txt', 'needles': list(needles)}]}), encoding='utf-8')
        return assets

    def test_maps_and_merges_of_a_staged_content(self):
        assets = self.manifest()
        self.assertEqual([f[0] for f in a.content_asset_files(assets)], ['maps/3_23/3_23.bsp'])
        self.assertEqual([(m[0], m[2]) for m in a.content_merges(assets)], [('scripts/npc_variations.txt', ('dullahan', 'npc_ghost'))])
        self.assertEqual(a.class_asset_files(assets), [])  # content is not a class layer

    def test_merges_are_found_whatever_the_case_of_the_name(self):
        self.assertEqual(a.by_lower_name({'pc_delia_motion_ex_seqGroup.txt': [1]}), {'pc_delia_motion_ex_seqgroup.txt': [1]})

    def test_replacements_of_169_files(self):
        import hashlib
        assets = self.manifest()
        root = assets / 'content' / 's3-ep7-donegal-dullahan'
        (root / 'replace/scaleform').mkdir(parents=True)
        (root / 'replace/scaleform/questdistrictselection.gfx').write_bytes(b'GFX-NA')
        data = json.loads((root / a.CONTENT_MANIFEST).read_text(encoding='utf-8'))
        data['replace'] = [{'path': 'scaleform/questdistrictselection.gfx', 'sha256': hashlib.sha256(b'GFX-NA').hexdigest()}]
        (root / a.CONTENT_MANIFEST).write_text(json.dumps(data), encoding='utf-8')
        self.assertEqual([(r[0], r[2]) for r in a.content_replacements(assets)],
                         [('scaleform/questdistrictselection.gfx', 'content:s3-ep7-donegal-dullahan')])
        data['replace'][0]['sha256'] = '0' * 64  # a changed file is refused
        (root / a.CONTENT_MANIFEST).write_text(json.dumps(data), encoding='utf-8')
        with self.assertRaises(PreparationError):
            a.content_replacements(assets)

    def test_bad_entries_are_refused(self):
        with self.assertRaises(PreparationError):
            a.content_merges(self.manifest(needles=('a',)))
        with self.assertRaises(PreparationError):
            a.content_merges(self.manifest(needles=('models/../bin',)))
        with self.assertRaises(PreparationError):
            a.content_asset_files(self.manifest(path='bin/server.dll'))

    def test_model_folder_needles_and_a_file_two_contents_stage(self):
        # player_costume.txt merges by the armour's model folder (N95-6b)
        assets = self.manifest(needles=('models/armor/eochaid/',))
        self.assertEqual(a.content_merges(assets)[0][2], ('models/armor/eochaid/',))
        self.assertEqual(a.content_merges(self.manifest(needles=('3_16_sample',)))[0][2], ('3_16_sample',))
        # a second content staging the same file: once when equal, refused when it differs
        other = assets / 'content' / 's3-ep6-berbhe-abominacao'
        (other / 'maps/3_23').mkdir(parents=True)
        (other / 'maps/3_23/3_23.bsp').write_bytes(b'VBSP')
        (other / a.CONTENT_MANIFEST).write_text(json.dumps({'files': [{'path': 'maps/3_23/3_23.bsp', 'sha256': '0' * 64}]}),
                                                encoding='utf-8')
        self.assertEqual([f[0] for f in a.content_asset_files(assets)], ['maps/3_23/3_23.bsp'])
        (other / a.CONTENT_MANIFEST).write_text(json.dumps({'files': [{'path': 'maps/3_23/3_23.bsp', 'sha256': '1' * 64}]}),
                                                encoding='utf-8')
        with self.assertRaises(PreparationError):
            a.content_asset_files(assets)


class MarketplaceTabsTest(unittest.TestCase):
    def test_lab_tabs_open_delia_and_add_miri_after_the_weapons(self):
        original = [('WEAPON', 'PHANTOMDAGGER', 'Hagie'), ('WEAPON', 'BASTARDSWORD', 'Delia'), ('ETC', 'ETC_ETC', None)]
        rows = a.target_categories(original, [
            {'MainCategoryName': 'WEAPON', 'Name': 'BASTARDSWORD', 'Feature': None},
            {'MainCategoryName': 'WEAPON', 'Name': 'DRAKER', 'Feature': None},
            {'MainCategoryName': 'NEW', 'Name': 'X', 'Feature': None}])
        self.assertEqual(rows, [('WEAPON', 'PHANTOMDAGGER', 'Hagie'), ('WEAPON', 'BASTARDSWORD', None),
                                ('WEAPON', 'DRAKER', None), ('ETC', 'ETC_ETC', None), ('NEW', 'X', None)])
        self.assertEqual(a.target_categories(rows, [{'MainCategoryName': 'WEAPON', 'Name': 'DRAKER', 'Feature': None}]), rows)


class ShopPriceTest(unittest.TestCase):
    def test_price_changes_reach_the_client_rows(self):
        empty = a.content_edits.EMPTY
        rows = a.target_rows([ROW], [], empty, [{'ShopID': 'FERGHUS_Shop', 'Order': 124, 'PriceItemClass': 'gold', 'PriceCount': 9}])
        self.assertEqual((rows[0]['PriceItemClass'], rows[0]['PriceCount']), ('gold', 9))
        # A shop the copy lacks is skipped; a missing row of a present shop fails.
        self.assertEqual(a.target_rows([ROW], [], empty, [{'ShopID': 'NONE', 'Order': 1, 'PriceItemClass': 'gold', 'PriceCount': 9}]), [ROW])
        with self.assertRaises(PreparationError):
            a.target_rows([ROW], [], empty, [{'ShopID': 'FERGHUS_Shop', 'Order': 1, 'PriceItemClass': 'gold', 'PriceCount': 9}])


class ApplyLabContentAdditionsTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        (self.root / 'sql').mkdir()
        self.db = self.root / 'sql/heroes.db3'
        with closing(sqlite3.connect(self.db)) as db:
            db.execute('CREATE TABLE ShopInfo(ShopID TEXT,[Order] INT,ItemClass TEXT,Count INT,PriceItemClass TEXT,PriceCount INT,'
                       'AppearQuestID TEXT,CharacterBind TEXT,ID INT,RestrictionResetTime TEXT,RestrictionPeriodDay INT,'
                       'RestrictionCount INT,Feature TEXT)')
            db.commit()
        self.additions = self.root / 'additions.json'
        self.additions.write_text(json.dumps({'ShopInfo': [ROW]}), encoding='utf-8')
        # The developer's imported classes never reach these tests.
        from unittest import mock
        import content_additions
        patcher = mock.patch.object(content_additions, 'CLASS_IMPORTS', self.root / 'no-imports')
        patcher.start()
        self.addCleanup(patcher.stop)
        # Nor the laboratory's N95 stage layer (on by its marker in the laboratory).
        stage_off = mock.patch.object(a.stage_imports, 'ENABLED', self.root / 'no-marker')
        stage_off.start()
        self.addCleanup(stage_off.stop)

    def count(self):
        with closing(sqlite3.connect(self.db)) as db:
            return db.execute("SELECT count(*) FROM ShopInfo WHERE ItemClass='enhance_elixir'").fetchone()[0]

    def test_class_scripts_join_the_original_pack_of_an_existing_folder(self):
        import hfs  # noqa: PLC0415
        packs = sorted([hfs.pack_name('scripts/actionstate', 0), hfs.pack_name('scripts/actionstate', 1),
                        hfs.pack_name('models/player/fiona', 0)])
        plain = hfs.assemble_index(hfs.INDEX_MAGIC + bytes(16), packs, [])
        files = [('scripts/actionstate/player_action_state_miri.txt', Path('a'), 's1'),
                 ('scripts/newfolder/x.txt', Path('b'), 's2'),
                 ('models/player/fiona/miri_inner.mdl', Path('c'), 's3')]
        out = a.injected_packs(plain, files, Path('copy'))
        # The folder's last original part; a new folder and non-script files keep their own packs.
        self.assertEqual(out, {Path('copy/hfs') / (hfs.pack_name('scripts/actionstate', 1) + '.hfs'):
                               [('scripts/actionstate/player_action_state_miri.txt', Path('a'), 's1')]})

    def test_ui_elements_declare_the_class_dialogs(self):
        xml = ('<UIElementInfo>\r\n  <ElementList>\r\n    <Element name="ShipHPGauge" filename="ShipHPGauge.gfx" />\r\n'
               '    <Element name="Other" filename="Other.gfx" />\r\n  </ElementList>\r\n  <PreloadList>\r\n'
               '    <Element>ShipHPGauge</Element>\r\n  </PreloadList>\r\n  <MoveableDialogs>\r\n'
               '    <Element name="QuickSlotPanel" background="hitBox" />\r\n  </MoveableDialogs>\r\n</UIElementInfo>\r\n').encode()
        out = a.ui_elements_with_classes(xml)
        lines = out.decode().split('\r\n')
        self.assertTrue(lines[3].startswith('    <Element name="MiriSkillDialog" filename="MiriSkillDialog.gfx"'))
        self.assertEqual(lines[8], '    <Element>MiriSkillDialog</Element>')
        self.assertEqual(lines[9], '  </PreloadList>')
        self.assertEqual(lines[12], '    <Element name="MiriSkillDialog" background="MC_DragonEnergy.BG" />')
        self.assertEqual(lines[13], '  </MoveableDialogs>')
        self.assertIsNone(a.ui_elements_with_classes(out))  # already declared
        # hidden on a game state change, as ShipHPGauge (C4 MI27: the dragon stayed on the select screen)
        hiding = xml.replace(b'  <MoveableDialogs>', b'  <HideOnChangeTownState>\r\n    <Element>ShipHPGauge</Element>\r\n'
                             b'  </HideOnChangeTownState>\r\n  <DeactivateInGameUI>\r\n  </DeactivateInGameUI>\r\n  <MoveableDialogs>')
        out = a.ui_elements_with_classes(hiding).decode()
        self.assertIn('<Element>MiriSkillDialog</Element>\r\n  </HideOnChangeTownState>', out)
        self.assertIn('<Element>MiriSkillDialog</Element>\r\n  </DeactivateInGameUI>', out)
        with self.assertRaises(PreparationError):
            a.ui_elements_with_classes(b'<UIElementInfo></UIElementInfo>')

    def test_the_panels_of_ein_lacher_are_declared_as_in_the_na(self):
        # N95-12: a film shows only if UIElements.xml has it; after the 1.69's unfinished list of the same battles
        names = ('EqualQuestDialog_List', 'EqualQuestDialog_Achievement', 'SailingMenuDialog', 'EqualQuestDialog_LevelRank',
                 'EqualQuestTotalRankDialog')
        panels = tuple(e for e in a.STAGE_UI_ELEMENTS if e[2].startswith('EqualQuest'))
        self.assertEqual(tuple(e[0] for e in panels), names)
        rows = ''.join(f'  <{name}>\r\n    <Element>EqualQuestList</Element>\r\n  </{name}>\r\n'
                       for name in ('PreloadList', 'HideOnChangeTownState', 'DeactivateInGameUI'))
        xml = ('<UIElementInfo>\r\n  <ElementList>\r\n    <Element name="EqualQuestList" filename="EqualQuestList.gfx" />\r\n'
               '  </ElementList>\r\n' + rows + '  <MoveableDialogs>\r\n    <Element name="EqualQuestList" background="BG" />\r\n'
               '  </MoveableDialogs>\r\n</UIElementInfo>\r\n')
        out = a.ui_elements_with_classes(xml.encode(), panels).decode()
        self.assertIn('<Element name="EqualQuestDialog_List" filename="EqualQuestDialog_List.gfx" align="Center" x="0" y="0"'
                      ' width="360" height="538"', out)
        # side by side, moved together (BaseUI.swf reads `friend`), as the 1.69's QuestList and its detail
        self.assertIn('<Element name="EqualQuestDialog_List" background="MC_EqaulQuestList.bg" friend="EqualQuestDialog_Achievement"'
                      ' align="CreateShipDialog.Right" />', out)
        self.assertIn('<Element name="EqualQuestDialog_Achievement" filename="EqualQuestDialog_Achievement.gfx" align="Center"'
                      ' x="0" y="0" width="542" height="538" />', out)
        self.assertIn('<Element name="EqualQuestDialog_Achievement" background="MC_Achievement.bg" friend="EqualQuestDialog_List"'
                      ' align="EqualQuestDialog_List.Right" />', out)
        self.assertIn('<Element name="SailingMenuDialog" background="Bg" />', out)
        self.assertIn('<Element name="EqualQuestDialog_LevelRank" filename="EqualQuestDialog_LevelRank.gfx" align="Center" x="0" y="0"'
                      ' width="334" height="538" />', out)
        self.assertIn('<Element name="EqualQuestDialog_LevelRank" background="bg" friend="MyQuestDetailDialog"'
                      ' align="MyQuestDetailDialog.Right" />', out)
        self.assertIn('<Element name="EqualQuestTotalRankDialog" filename="EqualQuestTotalRankDialog.gfx" align="Center" x="0" y="0"'
                      ' width="450" height="710" />', out)
        self.assertIn('<Element name="EqualQuestTotalRankDialog" background="bg" />', out)
        # the later in <ElementList>, the higher: the rankings stand over the medals and the list
        places = [out.index(f'name="{name}" filename') for name in names[1:2] + names[:1] + names[3:]]
        self.assertEqual(places, sorted(places))
        for name in names:
            self.assertEqual(out.count(f'<Element>{name}</Element>'), 3)  # preload, town change, game state change
        self.assertIsNone(a.ui_elements_with_classes(out.encode(), panels))
        # a copy that has the panels of before gets only the new ones
        before = a.ui_elements_with_classes(xml.encode(), panels[:3])
        added = a.ui_elements_with_classes(before, panels).decode()
        self.assertEqual(sorted(added.splitlines()), sorted(out.splitlines()))

    def test_the_film_of_the_titles_is_the_na_one_only_with_the_content_and_never_in_a_pack(self):
        staged = self.root / 'staged.gfx'
        staged.write_bytes(b'NA film')
        files = [('scaleform/achievementdialog.gfx', staged, '0')]
        self.assertEqual(a.apply_titles_film(self.root, files, True), 'no file')
        film = self.root / a.TITLES_FILM
        film.parent.mkdir(exist_ok=True)
        film.write_bytes(b'1.69 film')
        kept = film.with_name(film.name + '.pre-ein-lacher.bak')
        self.assertEqual(a.apply_titles_film(self.root, files, True), '1.69')  # nothing in the client opens it yet
        dll = self.root / 'bin/client.dll'
        dll.parent.mkdir(exist_ok=True)
        dll.write_bytes(b'old')
        self.assertEqual(a.apply_titles_film(self.root, files, True), '1.69')
        dll.write_bytes(b'..AchievementDialog.updateAchieveInfo..')
        self.assertEqual(a.apply_titles_film(self.root, files, False), 'NA')
        a.apply_titles_film(self.root, [], True)
        self.assertEqual((film.read_bytes(), kept.exists()), (b'1.69 film', False))  # a dry run; the content is out
        for _ in range(2):
            a.apply_titles_film(self.root, files, True)
            self.assertEqual((film.read_bytes(), kept.read_bytes()), (b'NA film', b'1.69 film'))
        self.assertEqual(a.apply_titles_film(self.root, [], True), '1.69')
        self.assertEqual(film.read_bytes(), b'1.69 film')
        others = [('scaleform/achievementdialog_i1.dds', staged, '0'), ('scaleform/x.gfx', staged, '0')]
        self.assertEqual(a.packed_content(files + others, {'scaleform/x.gfx'}), others[:1])

    def test_the_departure_button_comes_and_goes_with_the_content_of_ein_lacher(self):
        # N95-12: without the button's picture, staged with that content, the menu and the bar are the 1.69's
        files = [('scaleform/sailingmenudialog.gfx', Path('a'), '0'), (a.SAILING_PICTURE, Path('b'), '0')]
        self.assertEqual(a.SAILING_PICTURE, 'scaleform/sailingmenu_button.dds')
        self.assertEqual((a.content_fixes(files[:1]), a.content_fixes([])), ({}, {}))
        fix = a.content_fixes(files)
        self.assertEqual(list(fix), [a.START_MENU])
        with unittest.mock.patch.object(a.gfx_patch, 'with_sailing_menu_button', lambda data: data + b'+'):
            self.assertEqual(fix[a.START_MENU](b'menu', None), b'menu+')
        bar = self.root / a.BOTTOM_BAR
        self.assertEqual(a.apply_bottom_bar(self.root, True, True), 'no file')
        bar.parent.mkdir(exist_ok=True)
        bar.write_bytes(b'bar')
        kept = bar.with_name(bar.name + '.pre-ein-lacher.bak')
        with unittest.mock.patch.object(a.gfx_patch, 'with_sailing_bar_button', lambda data: None if b'+' in data else data + b'+'):
            a.apply_bottom_bar(self.root, False, True)
            a.apply_bottom_bar(self.root, True, False)
            self.assertEqual((bar.read_bytes(), kept.exists()), (b'bar', False))  # the content is out; a dry run
            for _ in range(2):
                a.apply_bottom_bar(self.root, True, True)
                self.assertEqual((bar.read_bytes(), kept.read_bytes()), (b'bar+', b'bar'))
            a.apply_bottom_bar(self.root, False, True)
            self.assertEqual(bar.read_bytes(), b'bar')
            kept.unlink()
            bar.write_bytes(b'came with it+')
            a.apply_bottom_bar(self.root, True, True)
            self.assertEqual((bar.read_bytes(), kept.exists()), (b'came with it+', False))

    def test_original_fixes_find_the_pack_of_their_file(self):
        import hfs  # noqa: PLC0415
        folder = 'models/player/_anim/female/delia'
        packs = sorted([hfs.pack_name(folder, 0), hfs.pack_name(folder, 1), hfs.pack_name('models/player/fiona', 0)])
        entry = hfs.name_key('pc_delia_town_motion.mdl') + struct.pack('<H', packs.index(hfs.pack_name(folder, 1))) + bytes(8)
        plain = hfs.assemble_index(hfs.INDEX_MAGIC + bytes(16), packs, [entry])
        fix = a.ORIGINAL_FIXES[folder + '/pc_delia_town_motion.mdl']
        fixes = {folder + '/pc_delia_town_motion.mdl': fix}
        self.assertEqual(a.fixed_packs(plain, Path('copy'), fixes),
                         {Path('copy/hfs') / (hfs.pack_name(folder, 1) + '.hfs'): {'pc_delia_town_motion.mdl': fix}})
        with self.assertRaises(PreparationError):
            a.fixed_packs(hfs.assemble_index(hfs.INDEX_MAGIC + bytes(16), packs, []), Path('copy'), fixes)

    def test_class_layers_keep_only_their_marketplace_tabs_and_excluded_items_stay_out(self):
        with closing(sqlite3.connect(self.db)) as db:
            db.execute('CREATE TABLE SubCategoryInfo(MainCategoryName TEXT, Name TEXT, Feature TEXT)')
            db.executemany('INSERT INTO SubCategoryInfo VALUES(?,?,?)',
                           [('WEAPON', 'BASTARDSWORD', 'Delia'), ('ETC', 'ETC_ETC', None)])
            db.commit()
        self.additions.write_text(json.dumps({'ShopInfo': [ROW], 'SubCategoryInfo': [
            {'MainCategoryName': 'WEAPON', 'Name': 'BASTARDSWORD', 'Feature': None, 'class': 'delia'},
            {'MainCategoryName': 'WEAPON', 'Name': 'DRAKER', 'Feature': None, 'class': 'miri'}]}), encoding='utf-8')

        def tabs():
            with closing(sqlite3.connect(self.db)) as db:
                return list(db.execute('SELECT MainCategoryName, Name, Feature FROM SubCategoryInfo ORDER BY rowid'))

        item = {'ItemClass': 'test_inner', 'template': 'old_inner'}
        plan = apply(self.root, True, self.additions, items=[item], classes=(), exclude_items=('test_inner',))
        self.assertEqual(plan['excluded_items'], ['test_inner'])
        self.assertEqual(plan['items'], 0)
        self.assertEqual(tabs(), [('WEAPON', 'BASTARDSWORD', 'Delia'), ('ETC', 'ETC_ETC', None)])
        apply(self.root, True, self.additions, items=[], classes=('delia',))
        self.assertEqual(tabs(), [('WEAPON', 'BASTARDSWORD', None), ('ETC', 'ETC_ETC', None)])
        apply(self.root, True, self.additions, items=[])
        self.assertEqual(tabs(), [('WEAPON', 'BASTARDSWORD', None), ('WEAPON', 'DRAKER', None), ('ETC', 'ETC_ETC', None)])

    def test_the_stage_content_goes_to_the_lab_copy_and_to_a_stage_layer_only(self):
        # The level-95 layer (stage_imports), on at the server: the lab copy (no class layer) and a stage
        # layer (v4, `stage`) take its shop rows and its tables; the class layers below it do not.
        from unittest import mock
        shop = dict(ROW, Order=125, ItemClass='dullahan_longsword')
        rows = mock.Mock(return_value={'tables': 1})
        with mock.patch.object(a.stage_imports, 'active', return_value=True), \
                mock.patch.object(a.stage_imports, 'shop_rows', return_value=[shop]), \
                mock.patch.object(a.stage_imports, 'apply_client', rows):
            plan = apply(self.root, True, self.additions, items=[], classes=('delia', 'miri'))
            self.assertEqual((plan['stage_content'], plan['shop_rows'], rows.call_count), (False, 1, 0))
            plan = apply(self.root, True, self.additions, items=[], classes=('delia', 'miri'), stage=True)
            self.assertEqual((plan['stage_content'], plan['shop_rows'], plan['stage_rows']), (True, 2, {'tables': 1}))
            plan = apply(self.root, True, self.additions, items=[])
            self.assertEqual((plan['stage_content'], rows.call_count), (True, 2))
            plan = apply(self.root, True, self.additions, items=[], stage=False)
            self.assertEqual((plan['stage_content'], plan['shop_rows']), (False, 1))
        # Off at the server (no marker): a stage layer has nothing to take.
        plan = apply(self.root, True, self.additions, items=[], classes=('delia', 'miri'), stage=True)
        self.assertEqual((plan['stage_content'], plan['shop_rows']), (False, 1))

    def test_dry_run_changes_nothing_and_apply_is_idempotent(self):
        self.assertEqual(apply(self.root, False, self.additions, items=[])['shop_rows_missing'], 1)
        self.assertEqual(self.count(), 0)
        apply(self.root, True, self.additions, items=[])
        apply(self.root, True, self.additions, items=[])
        self.assertEqual(self.count(), 1)
        self.assertTrue((self.root / 'sql/heroes.db3.pre-lab-additions').exists())

    def test_a_local_sql_folder_takes_the_database_work(self):
        # The client builder's refresh: the database and its backups in a local folder, the tree's sql/ untouched.
        local = self.root / 'local'
        local.mkdir()
        local_db = local / 'heroes.db3'
        local_db.write_bytes(self.db.read_bytes())
        before = self.db.read_bytes()
        apply(self.root, True, self.additions, items=[], sql_dir=local)
        self.assertEqual(self.db.read_bytes(), before)
        self.assertEqual(sorted(p.name for p in (self.root / 'sql').iterdir()), ['heroes.db3'])
        self.assertTrue((local / 'heroes.db3.pre-lab-additions').exists())
        with closing(sqlite3.connect(local_db)) as db:
            self.assertEqual(db.execute("SELECT count(*) FROM ShopInfo WHERE ItemClass='enhance_elixir'").fetchone()[0], 1)

    def test_panel_edits_change_and_remove_rows_and_undo_with_the_backup(self):
        with closing(sqlite3.connect(self.db)) as db:
            db.execute("INSERT INTO ShopInfo(ShopID,[Order],ItemClass,Count,PriceItemClass,PriceCount,CharacterBind,"
                       "RestrictionPeriodDay,RestrictionCount) VALUES('FERGHUS_Shop',1,'longsword',1,'gold',100,'False',0,0)")
            db.commit()
        edits = {'format_version': 1, 'version': 2, 'cash_prices': {}, 'cash_default': None, 'shop_rows': [
            {'ShopID': 'FERGHUS_Shop', 'Order': 1, 'Remove': True},
            {'ShopID': 'FERGHUS_Shop', 'Order': 124, 'ItemClass': 'enhance_elixir', 'Count': 2, 'PriceItemClass': 'gold', 'PriceCount': 3000},
        ]}
        self.assertTrue(apply(self.root, True, self.additions, edits, items=[])['changed'])
        with closing(sqlite3.connect(self.db)) as db:
            rows = db.execute('SELECT [Order],Count,PriceCount FROM ShopInfo ORDER BY [Order]').fetchall()
        self.assertEqual(rows, [(124, 2, 3000)])
        self.assertFalse(apply(self.root, True, self.additions, edits, items=[])['changed'])
        # Without the edits the original row and the addition come back from the backup.
        apply(self.root, True, self.additions, items=[])
        with closing(sqlite3.connect(self.db)) as db:
            rows = db.execute('SELECT [Order],PriceCount FROM ShopInfo ORDER BY [Order]').fetchall()
        self.assertEqual(rows, [(1, 100), (124, 4000)])

    def test_hidden_items_leave_the_shops_until_shown_again(self):
        edits = {'format_version': 1, 'version': 3, 'cash_prices': {}, 'cash_default': None, 'shop_rows': [],
                 'hidden_items': ['enhance_elixir']}
        apply(self.root, True, self.additions, edits, items=[])
        self.assertEqual(self.count(), 0)
        apply(self.root, True, self.additions, items=[])
        self.assertEqual(self.count(), 1)

    def test_an_order_used_by_another_item_is_refused(self):
        with closing(sqlite3.connect(self.db)) as db:
            db.execute("INSERT INTO ShopInfo(ShopID,[Order],ItemClass) VALUES('FERGHUS_Shop',124,'other')")
            db.commit()
        with self.assertRaises(PreparationError):
            apply(self.root, True, self.additions, items=[])


if __name__ == '__main__':
    unittest.main()
