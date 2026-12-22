import json, pathlib, tempfile, unittest

from export_item_names import read_package, staged_entries


class ItemNamesExportTests(unittest.TestCase):
    def test_names_keep_translated_text_by_upper_case_key(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / 'heroes_text_english_eu.txt'
            lines = [
                '"lang"', '{', '"Tokens"', '{',
                '"HEROES_ITEM_NAME_LONGSWORD_REDMETAL" "Red Metal Longsword"',
                '"HEROES_ITEM_DESC_LONGSWORD_REDMETAL" "Line one\\nLine two"',
                '"HEROES_ITEM_NAME_GOLD" "Gold"',
                '"HEROES_ITEM_NAME_KOREAN_ONLY" "한글"',
                '"HEROES_SKILL_NAME_SKILL_FIONA_GUARD" "Guard"',
                '"HEROES_STATUS_NAME_HOTSPRING_POWDER_ROSE" "Rose Bath"',
                '"HEROES_QUEST_TITLE_X" "Not exported"',
                '}', '}',
            ]
            path.write_bytes(b'\xff\xfe' + '\r\n'.join(lines).encode('utf-16-le'))
            package = read_package(path)
        self.assertEqual(package['items']['LONGSWORD_REDMETAL'], ['Red Metal Longsword', 'Line one\nLine two'])
        self.assertEqual(package['items']['GOLD'], ['Gold', None])
        self.assertNotIn('KOREAN_ONLY', package['items'])
        self.assertEqual(package['skills'], {'SKILL_FIONA_GUARD': 'Guard'})
        self.assertEqual(package['status_effects'], {'HOTSPRING_POWDER_ROSE': 'Rose Bath'})

    def test_staged_na_names_fill_missing_and_untranslated_lines(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = pathlib.Path(tmp) / 'heroes_text_english_eu.txt'
            lines = ['"lang"', '{', '"Tokens"', '{', '"HEROES_ITEM_NAME_GOLD" "Gold"',
                     '"HEROES_ITEM_NAME_KOREAN_ONLY" "한글"', '}', '}']
            path.write_bytes(b'\xff\xfe' + '\r\n'.join(lines).encode('utf-16-le'))
            content = pathlib.Path(tmp) / 'content/s3-ep7'
            lab = pathlib.Path(tmp) / 'content/lab-town'
            for folder, text in ((content, {'heroes_item_name_head_dullahan_male': 'Dullahan Helm', 'HEROES_ITEM_NAME_ARC_DULLAHAN': 'Dullahan Arc',
                                            'HEROES_ITEM_NAME_KOREAN_ONLY': 'Now English',
                                            'HEROES_ITEM_NAME_GOLD': 'Other', 'HEROES_QUEST_GOAL_1': 'x'}),
                                 (lab, {'HEROES_ITEM_NAME_LAB_ONLY': 'Lab'})):
                folder.mkdir(parents=True)
                (folder / 'content-text.json').write_text(json.dumps(text), encoding='utf-8')
            staged = staged_entries(pathlib.Path(tmp) / 'content', items={'HEAD_DULLAHAN_MALE', 'KOREAN_ONLY', 'GOLD'})
            self.assertNotIn('HEROES_ITEM_NAME_ARC_DULLAHAN', staged)  # an NA item nobody imported
            package = read_package(path, staged=staged)
        self.assertEqual(package['items'], {'GOLD': ['Gold', None], 'HEAD_DULLAHAN_MALE': ['Dullahan Helm', None],
                                            'KOREAN_ONLY': ['Now English', None]})


if __name__ == '__main__':
    unittest.main()
