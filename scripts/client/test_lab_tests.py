import json
import tempfile
import unittest
from pathlib import Path

import apply_lab_content_additions as a
import lab_tests
import stage_na_content

TEST = 'lab-a-town'  # Made up: no content is a test today


class OptInTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.client = Path(self.temp.name) / 'client'
        self.client.mkdir()
        self.assets = Path(self.temp.name) / 'assets'
        for slug in ('s3-ep7-donegal-dullahan', TEST):
            (self.assets / 'content' / slug).mkdir(parents=True)
            (self.assets / 'content' / slug / a.CONTENT_MANIFEST).write_text(json.dumps({'files': []}), encoding='utf-8')

    def test_a_copy_lists_its_tests_and_forgets_them(self):
        self.assertEqual(lab_tests.enabled(self.client), frozenset())
        lab_tests.set_enabled(self.client, {TEST})
        self.assertEqual(lab_tests.enabled(self.client), {TEST})
        self.assertEqual(lab_tests.fixes(lab_tests.enabled(self.client)), {})
        lab_tests.set_enabled(self.client, frozenset())
        self.assertFalse((self.client / 'lab-backup' / lab_tests.OPT_IN).exists())
        self.assertEqual(lab_tests.fixes(frozenset()), {})
        with self.assertRaises(lab_tests.LabTestError):
            lab_tests.set_enabled(self.client, {'s3-ep7-donegal-dullahan'})
        (self.client / 'lab-backup' / lab_tests.OPT_IN).write_text('["../x"]', encoding='utf-8')
        with self.assertRaises(lab_tests.LabTestError):
            lab_tests.enabled(self.client)

    def test_a_test_content_is_applied_only_where_it_was_asked_for(self):
        names = lambda tests=frozenset(): [m.parent.name for m in a.content_manifests(self.assets, tests)]
        self.assertEqual(names(), ['s3-ep7-donegal-dullahan'])
        self.assertEqual(names(frozenset({TEST})), [TEST, 's3-ep7-donegal-dullahan'])
        self.assertEqual(a.content_asset_files(self.assets), [])
        self.assertEqual(a.content_merges(self.assets), [])

    def test_berbhe_is_a_content_of_the_game(self):
        """The operator's decision of 25/12/2026: every copy with the stage layer gets the town, and none asks for it."""
        self.assertEqual([slug for slug in stage_na_content.CONTENTS if lab_tests.is_test(slug)], [])
        self.assertEqual(stage_na_content.CONTENTS['s3-berbhe-town']['maps'], ('t04',))

    @unittest.skipUnless((a.ASSETS / 'content/s3-berbhe-town').is_dir(), 'needs the staged NA contents')
    def test_a_distributed_tree_gets_the_town(self):
        """With no laboratory test asked for, as the client tree of the server."""
        paths = {path for path, _, _ in a.content_asset_files()}
        self.assertLessEqual({'maps/t04/t04.bsp', 'maps/townmap/t04.tga', 'maps/minimap/t04_minimap.dds'}, paths)
        merged = {path for path, file, needles in a.content_merges() if 's3-berbhe-town' in file.parts and 'berbe' in needles}
        self.assertIn('scripts/section_data2.txt', merged)
        self.assertIn('HEROES_STORYLINE_DEFAULT_FERRY_COLHEN_XML_BERBE_1', a.content_text())


if __name__ == '__main__':
    unittest.main()
