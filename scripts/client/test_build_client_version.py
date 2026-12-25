"""build_client_version.py rules (the builds themselves run against the original; see the session log)."""
import json
import shutil
import tempfile
import unittest
from pathlib import Path

import build_client_version as recipe
import class_layers
from prepare_lab_client import PreparationError


class RulesTest(unittest.TestCase):
    def test_exclusions_of_the_launcher_plan(self):
        for path in ('hfs_extracted/scripts/a.txt', 'lab-backup/x.hfs', 'passport/a.py', 'BlackCipher/BlackCipher.log',
                     'downloads/x', 'DownloadLists/y', 'bin/client.dll.b284ba719047556b.bak',
                     'bin/engine.dll.51ea90e70b93ad04.pre-iocpsign.bak', 'fmod.log', 'npp_api_stdout.log',
                     'nmcogame.dll.nexon', 'NMService.exe', '_eu_AdBalloonExt.exe', 'VindictusLauncher.exe',
                     'bcdedit.exe', 'start.bat', 'start-lab.bat', 'maps/graphs/t01.ain', 'demoheader.tmp',
                     'hfs-keystream.bin', 'l0-test.ps1', 'cfg/config_pendingkey_concmd.cfg', 'bin/class-routing.json',
                     'sql/heroes.db3.pre-lab-additions', 'sql/heroes.db3.lab-items.json', 'nmcogame.ini',
                     'vindictus-launcher.json', 'vindictus-launcher.exe', 'bin/config_material.txt',
                     'scaleform/CreateCharacterDialog.gfx.ac5543b072761a3f.pre-classes.bak',
                     'sql/heroes.db3.0123.before-endpoint.bak', 'bin/client.partial'):
            self.assertTrue(recipe.excluded(path), path)
        for path in ('BlackCipher/BlackCipher.aes', 'BlackCipher/config.bc', 'NGClient.aes',
                     'Vindictus.exe', 'Mss32.dll', 'nmcogame.dll', 'bin/client.dll', 'sql/heroes.db3',
                     'hfs/E608DF10F284E19AB75FD7D0D8AE9CCF87831041.hfs', 'maps/t01.bsp', 'cfg/config_env.cfg',
                     'scaleform/CreateCharacterDialog.gfx', 'hfs/RENOMEADo_9FB527B373DCBD159552ADD1710487A724237AF9.hfs'):
            self.assertFalse(recipe.excluded(path), path)

    def test_player_files_are_preserved(self):
        for path in ('SAVE/hidedate.hdf', 'cfg/config.cfg', 'cfg/config_env.cfg', 'cfg/config_ex.cfg',
                     'cfg/language.cfg', 'cfg/config_miri_ex.cfg'):
            self.assertTrue(recipe.matches(path, recipe.PRESERVE_GLOBS), path)
        self.assertFalse(recipe.matches('cfg/autoexec.cfg', recipe.PRESERVE_GLOBS))

    def test_versions_and_their_dll_checks(self):
        self.assertEqual(class_layers.VERSIONS, {1: (), 2: ('delia',), 3: ('delia', 'miri'), 4: ('delia', 'miri')})
        self.assertEqual(class_layers.STAGE_VERSIONS, {4})
        self.assertEqual(set(recipe.DLL_RESULTS), set(class_layers.VERSIONS))
        self.assertTrue(all(set(v) == {'client.dll', 'server.dll', 'engine.dll', 'stdshader_dx9.dll', 'datacache.dll'} for v in recipe.DLL_RESULTS.values()))
        self.assertTrue(all(len(h) == 16 for v in recipe.DLL_RESULTS.values() for h in v.values()))
        # The stage layer adds a step to each chain of v3 (engine.dll since the hunk size, 22/12/2026).
        changed = {dll for dll, sha in recipe.DLL_RESULTS[4].items() if sha != recipe.DLL_RESULTS[3][dll]}
        self.assertEqual(changed, {'client.dll', 'server.dll', 'engine.dll'})
        # The NA shaders and the models of version 45 come with the Miri.
        for dll in 'stdshader_dx9.dll', 'datacache.dll':
            shas = [recipe.DLL_RESULTS[v][dll] for v in (1, 2, 3, 4)]
            self.assertEqual([sha == shas[0] for sha in shas], [True, True, False, False])

    def test_a_tree_is_raised_only_to_a_later_layer_of_the_same_classes(self):
        with tempfile.TemporaryDirectory() as tmp:
            tree = Path(tmp)
            with self.assertRaisesRegex(PreparationError, 'keep-state'):
                recipe.raise_layer(tree, 4)
            (tree / 'lab-backup').mkdir()
            marker = tree / 'lab-backup' / recipe.STATE_NAME
            marker.write_text(json.dumps({'version': 3, 'keep_test_items': False, 'commit': 'c'}), encoding='utf-8')
            for bad in (2, 3, 9):
                with self.assertRaisesRegex(PreparationError, 'later one'):
                    recipe.raise_layer(tree, bad)
            self.assertEqual(recipe.raise_layer(tree, 4)['previous'], 3)
            self.assertEqual(json.loads(marker.read_text(encoding='utf-8')),
                             {'version': 4, 'keep_test_items': False, 'commit': 'c'})
            marker.write_text(json.dumps({'version': 2}), encoding='utf-8')
            with self.assertRaisesRegex(PreparationError, 'other classes'):
                recipe.raise_layer(tree, 4)

    def test_a_refresh_gives_a_stage_layer_its_dll_steps(self):
        # Over the real v3 DLLs (the lab copy's backups of before the two N95 patches): a tree synced back to
        # a published v3 gets the v4 DLLs again, and a second refresh leaves them alone.
        lab = recipe.ROOT / '.cache/play-client/bin'
        import patch_native
        v3 = recipe.DLL_RESULTS[3]
        sources = {**patch_native.class_backups(lab.parent),
                   **{f'{name}.dll': recipe.ROOT / f'.cache/{name}-source/v169/{name}.dll' for name in ('stdshader_dx9', 'datacache')}}
        if not all(p.is_file() for p in sources.values()):
            self.skipTest('no laboratory copy with the v3 DLL backups')
        if not all(any(patch_native.PACKED.glob(f'{dll}.[0-9a-f]*.json.gz')) for dll in patch_native.DLLS):
            self.skipTest('no linked C++ of every DLL (patch_native.py --pack)')
        with tempfile.TemporaryDirectory(dir=recipe.ROOT / '.cache') as tmp:
            tree = Path(tmp)
            (tree / 'bin').mkdir()
            for name, source in sources.items():
                shutil.copyfile(source, tree / 'bin' / name)
            self.assertEqual({dll: steps[-1]['result_sha256'][:16] for dll, steps in recipe.refresh_dlls(tree, 3).items()}, v3)
            # Of our C++, v3 has the two sources of the dyeable parts: these functions change and nothing else of its chain does.
            from patch_class_table import Image
            for dll, functions in {'client.dll': {0x384e4490, 0x38323fe0}, 'engine.dll': {0x42296810, 0x4229c110}}.items():
                chain, ours = sources[dll].read_bytes(), (tree / 'bin' / dll).read_bytes()
                sections = [s for s in Image(chain).sections() if s[0].rstrip(b'\0') == b'.text']
                (_, _, rva, size, raw), = sections
                changed = [raw + i for i in range(size) if chain[raw + i] != ours[raw + i]] if chain[raw:raw + size] != ours[raw:raw + size] else []
                base = Image(chain).base
                starts = {next((f for f in functions if f <= base + rva + at - raw < f + 5), base + rva + at - raw) for at in changed}
                self.assertEqual(starts, functions, dll)
            self.assertEqual((tree / 'bin/server.dll').read_bytes(), sources['server.dll'].read_bytes())
            again = recipe.refresh_dlls(tree, 3)
            self.assertEqual([again[dll][0]['already_patched'] for dll in ('client.dll', 'engine.dll')], [True, True])
            first = recipe.refresh_dlls(tree, 4)
            self.assertEqual({dll: steps[-1]['result_sha256'][:16] for dll, steps in first.items()}, recipe.DLL_RESULTS[4])
            self.assertEqual([first[dll][0]['already_patched'] for dll in ('client.dll', 'server.dll', 'engine.dll')],
                             [False, False, False])
            again = recipe.refresh_dlls(tree, 4)
            self.assertEqual([again[dll][0]['already_patched'] for dll in ('client.dll', 'server.dll', 'engine.dll')], [True, True, True])
            self.assertEqual([s['script'] for s in again['engine.dll'][:-1]], ['patch_engine_hunk_size.py', 'patch_native.py'])
            # A tree of before the trail slots, whose board list had no region 35.
            import patch_quest_districts as districts
            (tree / 'bin/client.dll').write_bytes(districts.plan(sources['client.dll'].read_bytes(), districts.OLDER[0])[0])
            self.assertTrue(recipe.dll_sha(tree, 'client.dll').startswith(recipe.STAGE_INPUTS[0]['client.dll']))
            raised = recipe.refresh_dlls(tree, 4)
            self.assertEqual([s.get('already_patched') for s in raised['client.dll'][:-1]], [False] * 5)
            self.assertTrue(raised['client.dll'][-1]['result_sha256'].startswith(recipe.DLL_RESULTS[4]['client.dll']))
            # A tree of before npc_worm: the command goes under the entities, which are put again over it.
            import patch_npc_entities as npc
            shorter = {name: npc.SUBSTITUTE for name in npc.ENTITIES if name not in ('npc_worm', 'npc_mimic')}
            (tree / 'bin/server.dll').write_bytes(npc.plan(sources['server.dll'].read_bytes(), shorter)[0])
            shutil.copyfile(sources['server.dll'], tree / 'bin' / sources['server.dll'].name)  # that step's own backup
            self.assertTrue(recipe.dll_sha(tree, 'server.dll').startswith(recipe.STAGE_INPUTS[1]['server.dll']))
            raised = recipe.refresh_dlls(tree, 4)
            self.assertEqual([(s['script'], s.get('already_patched')) for s in raised['server.dll'][:-1]],
                             [('patch_na_map_commands.py', False), ('patch_npc_entities.py', False), ('patch_native.py', False)])
            self.assertTrue(raised['server.dll'][-1]['result_sha256'].startswith(recipe.DLL_RESULTS[4]['server.dll']))
            # A DLL from an older class routing (a tree synced back to a version published before the
            # patch changed) is rebuilt from the seed's backups of before the routing.
            routing = {'client.dll': lab / 'client.dll.0a0b866dcc0a1852.pre-routing.bak',
                       'server.dll': lab / 'server.dll.c85a56d5b845810f.pre-routing.bak'}
            stale = lab / 'server.dll.3873faf62cfffd16.pre-mi46.bak'  # the v4 of before MI46
            if not all(p.is_file() for p in (*routing.values(), stale)):
                self.skipTest('no laboratory copy with the routing backups')
            shutil.copyfile(stale, tree / 'bin/server.dll')
            with self.assertRaisesRegex(PreparationError, 'seed the tree again'):
                recipe.refresh_dlls(tree, 4)
            for name, source in routing.items():
                shutil.copyfile(source, tree / 'bin' / source.name)
            rebuilt = recipe.refresh_dlls(tree, 4)
            self.assertEqual({dll: steps[-1]['result_sha256'][:16] for dll, steps in rebuilt.items()}, recipe.DLL_RESULTS[4])
            self.assertEqual([s['script'] for s in rebuilt['client.dll'][:-1]],
                             ['patch_class_routing.py', 'patch_client_launcher_login.py', 'patch_quest_districts.py',
                              'patch_town_routing.py', 'patch_trail_slots.py', 'patch_na_map_commands.py', 'patch_native.py'])
            self.assertEqual([s['script'] for s in rebuilt['server.dll'][:-1]], ['patch_class_routing.py', 'patch_na_map_commands.py', 'patch_npc_entities.py', 'patch_native.py'])
            # A tree of before Berbhe was distributed (25/12/2026), with the map commands where the town goes: rebuilt, not refused.
            import patch_na_map_commands as commands
            import patch_town_routing as towns
            import patch_trail_slots as trails
            without_town = commands.plan(trails.plan(districts.plan(sources['client.dll'].read_bytes())[0])[0], 'client.dll')[0]
            self.assertNotIn(towns.SECTION, [s[0] for s in Image(without_town).sections()])
            (tree / 'bin/client.dll').write_bytes(without_town)
            self.assertEqual({dll: steps[-1]['result_sha256'][:16] for dll, steps in recipe.refresh_dlls(tree, 4).items()}, recipe.DLL_RESULTS[4])
            self.assertIn(towns.SECTION, [s[0] for s in Image((tree / 'bin/client.dll').read_bytes()).sections()])
            # The tree back at the class layer: the stage DLLs are not its input, so they are rebuilt too.
            back = recipe.refresh_dlls(tree, 3)
            self.assertEqual({dll: steps[-1]['result_sha256'][:16] for dll, steps in back.items()}, v3)
            self.assertEqual([s['script'] for s in back['engine.dll'][:-1]], ['patch_engine_hunk_size.py (undone)', 'patch_native.py'])
            # And at a version published before v3 had our C++, on a tree raised after that.
            for name, source in patch_native.class_backups(lab.parent).items():
                shutil.copyfile(source, tree / 'bin' / name)
            self.assertEqual({dll: steps[-1]['result_sha256'][:16] for dll, steps in recipe.refresh_dlls(tree, 4).items()}, recipe.DLL_RESULTS[4])

    def test_the_laboratory_copy_has_the_dlls_of_the_stage_layer(self):
        """Berbhe was the last patch the copy had and the distributed versions did not: one pack of our C++ serves both."""
        import patch_native
        lab = recipe.ROOT / '.cache/play-client'
        if not all(p.is_file() for p in patch_native.class_backups(lab).values()):
            self.skipTest('no laboratory copy with the v3 DLL backups')
        for dll, chain in patch_native.chain_dlls(lab).items():
            self.assertEqual(patch_native.digest(patch_native.without(dll, (lab / 'bin' / dll).read_bytes())), patch_native.digest(chain), dll)

    def test_only_a_new_folder_is_built(self):
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / 'file').write_bytes(b'x')
            with self.assertRaises(PreparationError):
                recipe.build(1, Path(tmp))
        with self.assertRaises(PreparationError):
            recipe.build(1, recipe.ROOT / '.cache/play-client')
        with self.assertRaises(PreparationError):
            recipe.build(1, recipe.ORIGINAL / 'out')

    def test_refresh_needs_a_tree_built_with_keep_state(self):
        # The server's client tree (client builder): only a tree with lab-backup/client-build.json.
        with tempfile.TemporaryDirectory() as tmp:
            (Path(tmp) / 'sql').mkdir()
            with self.assertRaisesRegex(PreparationError, 'keep-state'):
                recipe.refresh(Path(tmp))
        with self.assertRaises(PreparationError):
            recipe.refresh(recipe.ORIGINAL)

    def test_the_marker_of_the_server_tree_is_never_distributed(self):
        self.assertTrue(recipe.excluded('lab-backup/' + recipe.STATE_NAME))


class LinkTest(unittest.TestCase):
    def test_identical_files_become_read_only_links(self):
        import json
        import os
        import stat
        with tempfile.TemporaryDirectory(dir=recipe.ROOT / '.cache') as tmp:
            old, new = Path(tmp) / 'v1', Path(tmp) / 'v2'
            for folder, data in ((old, b'same'), (new, b'same')):
                (folder / 'bin').mkdir(parents=True)
                (folder / 'bin/a.dll').write_bytes(data)
                (folder / 'b.txt').write_bytes(folder.name.encode())
            files = {'bin/a.dll': {'sha256': recipe.sha256_file(new / 'bin/a.dll'), 'size': 4},
                     'b.txt': {'sha256': recipe.sha256_file(new / 'b.txt'), 'size': 2}}
            other = {'bin/a.dll': files['bin/a.dll'], 'b.txt': {'sha256': recipe.sha256_file(old / 'b.txt'), 'size': 2}}
            (Path(tmp) / 'v1.report.json').write_text(json.dumps({'files': other}), encoding='utf-8')
            self.assertEqual(recipe.link_identical(new, files, old)['files'], 1)
            self.assertTrue(os.path.samefile(old / 'bin/a.dll', new / 'bin/a.dll'))
            self.assertFalse(os.path.samefile(old / 'b.txt', new / 'b.txt'))
            with self.assertRaises(PermissionError):
                (new / 'bin/a.dll').write_bytes(b'x')
            self.assertEqual((old / 'bin/a.dll').read_bytes(), b'same')
            os.chmod(old / 'bin/a.dll', stat.S_IWRITE | stat.S_IREAD)


class DatabaseContentTest(unittest.TestCase):
    """The refresh keeps the tree's heroes.db3 when the content step wrote the same content in other bytes
    (another SQLite version, another page layout), so the client builder's draft gets no spurious file."""

    def make(self, path: Path, rows, page_size=1024, churn=False, index=False):
        import sqlite3
        from contextlib import closing
        with closing(sqlite3.connect(path)) as db:
            db.execute(f'PRAGMA page_size={page_size}')
            db.execute('CREATE TABLE ShopInfo(ShopID TEXT, Price INT, Icon BLOB)')
            if churn:  # other pages and a freelist for the same final rows
                db.executemany('INSERT INTO ShopInfo VALUES(?,?,?)', [('x' * 300, i, None) for i in range(200)])
                db.execute('DELETE FROM ShopInfo')
            db.executemany('INSERT INTO ShopInfo(rowid, ShopID, Price, Icon) VALUES(?,?,?,?)', rows)
            if index:
                db.execute('CREATE INDEX ShopInfo_Price ON ShopInfo(Price)')
            db.commit()
        return path

    ROWS = [(1, 'FERGHUS_Shop', 4000, b'\x01'), (2, 'AODH_Shop', 10, 7)]

    def test_the_digest_sees_rows_and_schema_but_not_the_layout(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            base = recipe.database_digest(self.make(tmp / 'a.db3', self.ROWS))
            other = self.make(tmp / 'b.db3', self.ROWS, page_size=4096, churn=True)
            self.assertNotEqual((tmp / 'a.db3').read_bytes(), other.read_bytes())
            self.assertEqual(recipe.database_digest(other), base)
            changed = {
                'value': [(1, 'FERGHUS_Shop', 4001, b'\x01'), self.ROWS[1]],
                'type': [self.ROWS[0], (2, 'AODH_Shop', 10, '7')],  # the untyped column keeps the text
                'blob as text': [(1, 'FERGHUS_Shop', 4000, '\x01'), self.ROWS[1]],
                'rowid order': [(1, *self.ROWS[1][1:]), (2, *self.ROWS[0][1:])],
            }
            for name, rows in changed.items():
                with self.subTest(name):
                    self.assertNotEqual(recipe.database_digest(self.make(tmp / f'{name}.db3', rows)), base)
            self.assertNotEqual(recipe.database_digest(self.make(tmp / 'index.db3', self.ROWS, index=True)), base)

    def test_the_tree_keeps_its_bytes_for_the_same_content(self):
        with tempfile.TemporaryDirectory() as tmp:
            tmp = Path(tmp)
            tree = self.make(tmp / 'tree.db3', self.ROWS)
            published = tree.read_bytes()
            built = self.make(tmp / 'built.db3', self.ROWS, page_size=4096, churn=True)
            self.assertFalse(recipe.install_database(built, tree))
            self.assertEqual(tree.read_bytes(), published)
            changed = self.make(tmp / 'changed.db3', self.ROWS[:1])
            self.assertTrue(recipe.install_database(changed, tree))
            self.assertEqual(tree.read_bytes(), changed.read_bytes())
            self.assertEqual(sorted(p.name for p in tmp.iterdir()), ['built.db3', 'changed.db3', 'tree.db3'])
            missing = tmp / 'new.db3'
            self.assertTrue(recipe.install_database(built, missing))
            self.assertEqual(missing.read_bytes(), built.read_bytes())


class CompareTest(unittest.TestCase):
    def test_only_test_item_rows_are_explained(self):
        import sqlite3
        from contextlib import closing
        import compare_client_version as compare
        with tempfile.TemporaryDirectory() as tmp:
            paths = []
            for name, rows in (('built', [('lann_sword',)]), ('lab', [('lann_sword',), ('fiona_inner_lab',)])):
                path = Path(tmp) / f'{name}.db3'
                with closing(sqlite3.connect(path)) as db:
                    db.execute('CREATE TABLE ItemClassInfo(ItemClass TEXT)')
                    db.executemany('INSERT INTO ItemClassInfo VALUES(?)', rows)
                    db.commit()
                paths.append(path)
            diff = compare.database_diff(*paths)
            self.assertEqual((diff['unexplained'], diff['rows']['ItemClassInfo']['only_reference']), (0, 1))
            with closing(sqlite3.connect(paths[1])) as db:
                db.execute("INSERT INTO ItemClassInfo VALUES('other_item')")
                db.commit()
            self.assertEqual(compare.database_diff(*paths)['unexplained'], 1)


if __name__ == '__main__':
    unittest.main()
