import json
import tempfile
import unittest
from pathlib import Path

import apply_lab_content_additions as a
import lab_tests


class OptInTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.client = Path(self.temp.name) / 'client'
        self.client.mkdir()
        self.assets = Path(self.temp.name) / 'assets'
        for slug in ('s3-ep7-donegal-dullahan', lab_tests.TOWN_TEST):
            (self.assets / 'content' / slug).mkdir(parents=True)
            (self.assets / 'content' / slug / a.CONTENT_MANIFEST).write_text(json.dumps({'files': []}), encoding='utf-8')

    def test_a_copy_lists_its_tests_and_forgets_them(self):
        self.assertEqual(lab_tests.enabled(self.client), frozenset())
        lab_tests.set_enabled(self.client, {lab_tests.TOWN_TEST})
        self.assertEqual(lab_tests.enabled(self.client), {lab_tests.TOWN_TEST})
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
        self.assertEqual(names(frozenset({lab_tests.TOWN_TEST})), [lab_tests.TOWN_TEST, 's3-ep7-donegal-dullahan'])
        self.assertEqual(a.content_asset_files(self.assets), [])
        self.assertEqual(a.content_merges(self.assets), [])


if __name__ == '__main__':
    unittest.main()
