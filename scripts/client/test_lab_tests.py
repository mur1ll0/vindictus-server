import json
import tempfile
import unittest
from pathlib import Path

import apply_lab_content_additions as a
import kv_merge
import lab_tests

SECTION = (b'// towns\r\n"colhen"\r\n{\r\n\t"map"\r\n\t{\r\n\t\t"t01.bsp"\t"MapSelectDefault"\r\n\t}\r\n}\r\n'
           b'"morvan"\r\n{\r\n\t"map_id:1"\r\n\t{\r\n\t\t"x"\t"1"\r\n\t}\r\n\t"map"\r\n\t{\r\n'
           b'\t\t"t03.bsp"\t\t\t"MapSelectDefault"\r\n\t\t"t03_spring.bsp"\t"MapSelectSpring"\r\n\t}\r\n'
           b'\t"sections"\r\n\t{\r\n\t\t"square"\r\n\t\t{\r\n\t\t\t"teleports"\r\n\t\t\t{\r\n'
           b'\t\t\t\t"landmark_beauty_out"\t"any"\r\n\t\t\t}\r\n\t\t}\r\n\t\t"wharf"\r\n\t\t{\r\n\t\t\t"teleports"\r\n\t\t\t{\r\n'
           b'\t\t\t\t"landmark_return_ship_common"\t"any" // default\r\n\t\t\t\t"landmark_from_colhen"\t"colhen.wharf"\r\n'
           b'\t\t\t}\r\n\t\t}\r\n\t}\r\n}\r\n')


def block(data: bytes, *path: str) -> dict:
    node = kv_merge.parse(data)
    for key in path:
        node = next(c for c in node.children if c.key == key)
    return {c.key: c.value for c in node.children}


class TownMapSwapTest(unittest.TestCase):
    def test_the_town_block_names_the_test_map_and_a_landmark_it_has(self):
        out = lab_tests.town_map_swap(SECTION)
        self.assertEqual(kv_merge.parse(out).children[1].children[1].children[0].key, 't04.bsp')
        maps = [(c.key, c.value) for c in kv_merge.parse(out).children[1].children[1].children]
        self.assertEqual(maps, [('t04.bsp', 'MapSelectDefault'), ('t04.bsp', 'MapSelectSpring')])
        teleports = [(c.key, c.value) for c in kv_merge.parse(out).children[1].children[2].children[1].children[0].children]
        self.assertEqual(teleports, [('landmark_return_ship_common2', 'any'), ('landmark_return_ship_common2', 'colhen.wharf')])
        # the other town, the other section and the comment stay as they are
        self.assertEqual(block(out, 'colhen', 'map'), {'t01.bsp': 'MapSelectDefault'})
        self.assertEqual(block(out, 'morvan', 'sections', 'square', 'teleports'), {'landmark_beauty_out': 'any'})
        self.assertIn(b'// default', out)
        self.assertEqual(out.count(b'\r\n'), SECTION.count(b'\r\n'))

    def test_a_file_without_the_block_is_refused(self):
        with self.assertRaises(lab_tests.LabTestError):
            lab_tests.town_map_swap(SECTION.replace(b'"morvan"', b'"other"'))
        with self.assertRaises(lab_tests.LabTestError):
            lab_tests.town_map_swap(SECTION.replace(b'"wharf"', b'"dock"'))


class OptInTest(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.client = Path(self.temp.name) / 'client'
        self.client.mkdir()
        self.assets = Path(self.temp.name) / 'assets'
        for slug in ('s3-ep7-donegal-dullahan', lab_tests.TOWN_MAP_TEST):
            (self.assets / 'content' / slug).mkdir(parents=True)
            (self.assets / 'content' / slug / a.CONTENT_MANIFEST).write_text(json.dumps({'files': []}), encoding='utf-8')

    def test_a_copy_lists_its_tests_and_forgets_them(self):
        self.assertEqual(lab_tests.enabled(self.client), frozenset())
        lab_tests.set_enabled(self.client, {lab_tests.TOWN_MAP_TEST})
        self.assertEqual(lab_tests.enabled(self.client), {lab_tests.TOWN_MAP_TEST})
        self.assertEqual(sorted(lab_tests.fixes(lab_tests.enabled(self.client))), [lab_tests.SECTION_DATA])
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
        self.assertEqual(names(frozenset({lab_tests.TOWN_MAP_TEST})), [lab_tests.TOWN_MAP_TEST, 's3-ep7-donegal-dullahan'])
        self.assertEqual(a.content_asset_files(self.assets), [])
        self.assertEqual(a.content_merges(self.assets), [])


if __name__ == '__main__':
    unittest.main()
