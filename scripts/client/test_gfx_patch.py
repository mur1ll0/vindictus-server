import io
import struct
import unittest
from pathlib import Path

import avm1
import gfx_patch as g


def tag(code, body):
    return struct.pack('<HI', code << 6 | 0x3F, len(body)) + body


def movie():
    """A GFx movie with one atlas (id 1), a sub-image (2), a shape (3) filled with it, and a class sprite (4)
    whose 'Delia' frame places the shape and shows two frames."""
    atlas = tag(1009, struct.pack('<HHHHH', 1, 9, 14, 1024, 512) + b'\0' + bytes((7,)) + b'atl.dds')
    sub = tag(1008, struct.pack('<6H', 2, 1, 382, 145, 483, 199))
    shape = tag(2, struct.pack('<H', 3) + bytes(8) + b'\x01\x43' + struct.pack('<H', 2) + bytes(6))
    frame = (tag(43, b'Delia\0') + tag(26, bytes((0x06,)) + struct.pack('<HH', 1, 3)) + tag(1, b'') + tag(1, b''))
    lethita = tag(43, b'Lethita\0') + tag(26, bytes((0x06,)) + struct.pack('<HH', 1, 3)) + tag(1, b'')
    sprite = tag(39, struct.pack('<HH', 4, 3) + lethita + frame + tag(0, b''))
    body = bytes((0x08, 0x00)) + struct.pack('<HH', 0, 1) + atlas + sub + shape + sprite + tag(0, b'')
    return b'GFX\x09' + struct.pack('<I', 8 + len(body)) + body


class StoryStageTest(unittest.TestCase):
    def movie(self, place='Morvan'):
        pool = b'\0'.join((g.STORY_STAGE_KEY + place).encode() if i == 0 else place.encode() for i in range(2)) + b'\0'
        code = b'\x88' + struct.pack('<HH', len(pool) + 2, 2) + pool
        code += b'\x96\x09\x00\x08\x00\x08\x01\x07\x02\x00\x00\x00\x42'  # push key, place, 2; InitArray
        code += b'\x96\x05\x00\x07\x01\x00\x00\x00\x42\x3c\x00'  # push 1; InitArray; DefineLocal; End
        body = bytes((0x08, 0x00)) + struct.pack('<HH', 0, 1) + tag(12, code) + tag(0, b'')
        return b'GFX\x09' + struct.pack('<I', 8 + len(body)) + body

    def test_a_place_goes_before_another_and_is_counted(self):
        out = g.with_story_stage(self.movie(), 'Berbe', 'Morvan')
        self.assertEqual(struct.unpack_from('<I', out, 4)[0], len(out))
        entry = b'\x00' + (g.STORY_STAGE_KEY + 'Berbe').encode() + b'\0\x00Berbe\0\x07\x02\0\0\0\x42'
        self.assertIn(entry + b'\x96\x09\x00\x08\x00\x08\x01', out)
        self.assertIn(b'\x96\x05\x00\x07\x02\x00\x00\x00\x42\x3c', out)
        self.assertIsNone(g.with_story_stage(out, 'Berbe', 'Morvan'))
        with self.assertRaises(g.GfxError):
            g.with_story_stage(self.movie('Colhen'), 'Berbe', 'Morvan')


class BoardRegionTest(unittest.TestCase):
    def movie(self, count='s3MaxDistrict'):
        pool = count.encode() + b'\0'
        code = b'\x88' + struct.pack('<HH', len(pool) + 2, 1) + pool + b'\x96\x07\x00\x08\x00\x07\x07\0\0\0\x3c\x00'
        boss = tag(39, struct.pack('<HH', 60, 2) + tag(43, b'questSet_35\0') + tag(1, b'') + tag(43, b'questSet_36\0')
                   + tag(1, b'') + tag(0, b''))
        areas = tag(39, struct.pack('<HH', 176, 1) + place(94, 164, 562, 229.2, 'MC_Area35')
                    + place(112, 175, 625, 134.2, 'MC_Area36') + tag(1, b'') + tag(0, b''))
        body = bytes((0x08, 0x00)) + struct.pack('<HH', 0, 1) + boss + areas + tag(12, code) + tag(0, b'')
        return b'GFX\x09' + struct.pack('<I', 8 + len(body)) + body

    def test_a_region_is_the_neighbour_placed_again_counted_and_with_a_boss_image(self):
        out = g.with_board_region(self.movie(), 37, 36, (725, 250))
        self.assertEqual(struct.unpack_from('<I', out, 4)[0], len(out))
        data, _, first = g._open(out)
        top = list(g._tags(data, first, len(data)))
        _, area = g._named_place(data, top, 'MC_Area37')
        self.assertEqual((area['character'], area['depth'], area['matrix']), (175, 130, g._translate(725, 250)))
        self.assertIn(b'\x96\x07\x00\x08\x00\x07\x08\0\0\0\x3c', data)
        boss = next((b, l) for c, _, b, l in top if c == 39 and data[b:b + 2] == b'\x3c\0')
        self.assertEqual(struct.unpack_from('<H', data, boss[0] + 2)[0], 3)
        inner = [(c, data[b:b + l]) for c, _, b, l in g._tags(data, boss[0] + 4, sum(boss))]
        self.assertEqual(inner[2:], [(43, b'questSet_36\0'), (1, b''), (43, b'questSet_37\0'), (1, b''), (0, b'')])
        self.assertIsNone(g.with_board_region(out, 37, 36, (725, 250)))
        with self.assertRaises(g.GfxError):
            g.with_board_region(self.movie('other'), 37, 36, (725, 250))

    def test_the_next_region_goes_after_the_added_one(self):
        out = g.with_board_region(g.with_board_region(self.movie(), 37, 36, (725, 250)), 38, 37, (625, 365))
        data, _, first = g._open(out)
        top = list(g._tags(data, first, len(data)))
        _, area = g._named_place(data, top, 'MC_Area38')
        self.assertEqual((area['character'], area['matrix']), (175, g._translate(625, 365)))
        self.assertIn(b'\x96\x07\x00\x08\x00\x07\x09\0\0\0\x3c', data)
        boss = next((b, l) for c, _, b, l in top if c == 39 and data[b:b + 2] == b'\x3c\0')
        labels = [data[b:b + l] for c, _, b, l in g._tags(data, boss[0] + 4, sum(boss)) if c == 43]
        self.assertEqual(labels[-3:], [b'questSet_36\0', b'questSet_37\0', b'questSet_38\0'])


class GfxPatchTest(unittest.TestCase):
    def test_a_class_frame_copies_the_donor_onto_a_new_atlas(self):
        src = movie()
        out = g.with_class_frame(src, 'Miri', 'portrait.dds')
        self.assertEqual(struct.unpack_from('<I', out, 4)[0], len(out))
        top = list(g._tags(out, 8 + 2 + 4, len(out)))
        atlases = [out[b:b + l] for c, _, b, l in top if c == 1009]
        self.assertEqual(len(atlases), 2)
        self.assertEqual(struct.unpack_from('<HHHHH', atlases[1]), (5, 9, 14, *g.ATLAS_SIZE))
        self.assertTrue(atlases[1].endswith(bytes((12,)) + b'portrait.dds'))
        subs = [struct.unpack_from('<6H', out, b) for c, _, b, l in top if c == 1008]
        self.assertEqual(subs[1], (6, 5, 0, 0, *g.PORTRAIT_SIZE))
        shapes = [out[b:b + l] for c, _, b, l in top if c == 2]
        self.assertEqual(struct.unpack_from('<H', shapes[1])[0], 7)
        self.assertEqual(struct.unpack_from('<H', shapes[1], 12)[0], 6)
        sprite = next((b, l) for c, _, b, l in top if c == 39)
        self.assertEqual(struct.unpack_from('<HH', out, sprite[0]), (4, 5))  # two more frames
        inner = list(g._tags(out, sprite[0] + 4, sprite[0] + sprite[1]))
        labels = [out[b:out.index(b'\0', b)] for c, _, b, l in inner if c == 43]
        self.assertEqual(labels, [b'Lethita', b'Delia', b'Miri'])
        placed = [struct.unpack_from('<H', out, b + 3)[0] for c, _, b, l in inner if c == 26]
        self.assertEqual(placed, [3, 3, 7])
        self.assertEqual(inner[-1][0], 0)
        self.assertIsNone(g.with_class_frame(out, 'Miri', 'portrait.dds'))  # already there
        with self.assertRaises(g.GfxError):
            g.with_class_frame(src, 'Miri', 'portrait.dds', donor='Kay')

    def test_an_array_entry_is_appended_to_the_root_actions(self):
        # push "labels" twice; pop; end
        body = bytes((0x08, 0x00)) + struct.pack('<HH', 0, 1) + tag(12, b'\x96\x09\x00\x00labels\x00\x00\x17\x00') + tag(0, b'')
        src = b'GFX\x09' + struct.pack('<I', 8 + len(body)) + body
        out = g.with_array_entry(src, 'labels', 11, 'Miri')
        self.assertEqual(struct.unpack_from('<I', out, 4)[0], len(out))
        top = list(g._tags(out, 8 + 2 + 4, len(out)))
        block = next(out[b:b + l] for c, _, b, l in top if c == 12)
        self.assertTrue(block.startswith(b'\x96\x09\x00\x00labels\x00\x00\x17'))
        self.assertTrue(block.endswith(b'\x96\x08\x00\x00labels\x00\x1c\x96\x0b\x00\x07\x0b\x00\x00\x00\x00Miri\x00\x4f\x00'))
        self.assertIsNone(g.with_array_entry(out, 'labels', 11, 'Miri'))
        with self.assertRaises(g.GfxError):
            g.with_array_entry(src, 'other', 11, 'Miri')

    def test_the_portrait_is_a_dxt5_atlas(self):
        from PIL import Image
        bust = Image.new('RGBA', (95, 95), (200, 100, 50, 255))
        raw = io.BytesIO()
        bust.save(raw, 'PNG')
        dds = g.class_portrait_dds(raw.getvalue())
        self.assertEqual(dds[84:88], b'DXT5')
        atlas = Image.open(io.BytesIO(dds)).convert('RGBA')
        self.assertEqual(atlas.size, g.ATLAS_SIZE)
        self.assertEqual(atlas.getpixel((g.PORTRAIT_SIZE[0] // 2, 10))[3], 255)  # the bust, centred
        self.assertEqual(atlas.getpixel((g.ATLAS_SIZE[0] - 1, g.ATLAS_SIZE[1] - 1))[3], 0)


def place(depth, character, x, y, name):
    return tag(26, bytes((0x26,)) + struct.pack('<HH', depth, character) + g._translate(x, y) + name.encode() + b'\0')


def grid_movie():
    """The grid's shape: an atlas (1) with a 70x136 icon (2) filling a shape (3), a button sprite (4) placing
    it and a hit box (5), the grid sprite (6) with the Hagie and Delia buttons, the panel sprite (7) with
    MC_Delia and a skill button above it, and the root actions naming characterTypeArray."""
    atlas = tag(1009, struct.pack('<HHHHH', 1, 9, 14, 1024, 1024) + b'\0' + bytes((7,)) + b'i3a.dds')
    sub = tag(1008, struct.pack('<6H', 2, 1, 72, 382, 142, 518))
    shape = tag(2, struct.pack('<H', 3) + bytes(8) + b'\x01\x41' + struct.pack('<H', 2) + bytes(6))
    hit = tag(39, struct.pack('<HH', 5, 1) + tag(1, b'') + tag(0, b''))
    button = tag(39, struct.pack('<HH', 4, 2) + tag(43, b'Normal\0') + tag(26, bytes((0x06,)) + struct.pack('<HH', 1, 3) + b'\0')
                 + tag(26, bytes((0x06,)) + struct.pack('<HH', 4, 5) + b'\0') + tag(1, b'') + tag(1, b'') + tag(0, b''))
    grid = tag(39, struct.pack('<HH', 6, 1) + place(1, 4, 72, 140, 'MC_Button_Delia') + place(6, 4, 0, 140, 'MC_Button_Hagie')
               + tag(1, b'') + tag(0, b''))
    panels = tag(39, struct.pack('<HH', 7, 1) + place(153, 5, 0, -262, 'MC_Delia') + place(168, 5, 0, 135, 'Button_Skill_PreView1')
                 + tag(1, b'') + tag(0, b''))
    root = tag(12, b'\x96\x14\x00\x00characterTypeArray\x00\x17\x00')
    body = bytes((0x08, 0x00)) + struct.pack('<HH', 0, 1) + atlas + sub + shape + hit + button + panels + grid + root + tag(0, b'')
    return b'GFX\x09' + struct.pack('<I', 8 + len(body)) + body


class GridTest(unittest.TestCase):
    def test_the_translate_matrix_is_the_movies_own_encoding(self):
        self.assertEqual(g._translate(72, 140).hex(), '1a5a057800')  # MC_Button_Delia in the 1.69 movie
        record = g._translate(-31, -296.9)
        self.assertEqual(g._matrix_end(record, 0), len(record))

    def test_a_button_shows_its_atlas_rect(self):
        self.assertEqual(g.button_icon(grid_movie(), 'MC_Button_Delia'), ('i3a.dds', (72, 382, 142, 518)))
        with self.assertRaises(g.GfxError):
            g.button_icon(grid_movie(), 'MC_Button_Miri')

    def test_a_class_button_copies_the_donor_onto_its_own_icon(self):
        out = g.with_class_button(grid_movie(), 'Miri', 'NewCharacterDialog_V2_IMiri.dds', (70, 136), (144, 140))
        self.assertEqual(struct.unpack_from('<I', out, 4)[0], len(out))
        data, _, first = g._open(out)
        top = list(g._tags(data, first, len(data)))
        defines = g._defines(data, top)
        k, button = g._named_place(data, top, 'MC_Button_Miri')
        self.assertEqual((button['depth'], button['matrix']), (11, g._translate(144, 140)))  # next depth step
        self.assertEqual(g.button_icon(out, 'MC_Button_Miri'), ('NewCharacterDialog_V2_IMiri.dds', (0, 0, 70, 136)))
        self.assertEqual(struct.unpack_from('<HHHHH', data, defines[8][1]), (8, 9, 14, *g.ICON_ATLAS_SIZE))
        # the copy keeps the donor's frames and hit box, with only the icon shape changed
        inner = [g._place(data, b)['character'] for c, _, b, _ in g._tags(data, defines[11][1] + 4, sum(defines[11][1:]))
                 if c == 26]
        self.assertEqual(inner, [10, 5])
        self.assertLess(top.index(next(t for t in top if t[0] == 39 and struct.unpack_from('<H', data, t[2])[0] == 11)), k)
        _, panel = g._named_place(data, top, 'MC_Miri')
        self.assertEqual((panel['depth'], panel['character'], panel['matrix']), (154, 5, g._translate(0, -262)))
        self.assertIsNone(g.with_class_button(out, 'Miri', 'x.dds', (70, 136), (144, 140)))
        with self.assertRaises(g.GfxError):
            g.with_class_button(grid_movie(), 'Miri', 'x.dds', (70, 136), (144, 140), donor='Kay')

    def test_the_grid_actions_run_after_the_frame_code(self):
        code = g.grid_class_actions('Miri', 11, 'Delia', 'DRAKER', ('video/skill/skill_miri_sp5.usm',))
        out = g.with_root_actions(grid_movie(), 'characterTypeArray', code)
        data, _, first = g._open(out)
        block = next(data[b:b + l] for c, _, b, l in g._tags(data, first, len(data)) if c == 12)
        self.assertTrue(block.startswith(b'\x96\x14\x00\x00characterTypeArray\x00\x17'))
        self.assertTrue(block.endswith(code + b'\x00'))
        self.assertIsNone(g.with_root_actions(out, 'characterTypeArray', code))
        # characterTypeArray[11] = 'Miri' first, then the texts the movie asks the client for
        self.assertTrue(code.startswith(g.As2().path('characterTypeArray').push(11, 'Miri').op(g.As2.SET_MEMBER).assemble()))
        for text in (b'GameUI_Heroes_NewCharacterDialog_Type_Comment_Miri', b'Heroes_Item_Equip_Class_Name_DRAKER',
                     b'MC_Button_Miri', b'MC_Button_Delia', b'onRollOver', b'addCharacterInfo', b'Text_SkillPreviewUsm1',
                     b'Text_CharacterPreviewUsm',
                     b'video/skill/skill_miri_sp5.usm', b'_hc_showRolloverPanel', b'_hc_showCharacterSummary'):
            self.assertIn(text + b'\0', code)
        with self.assertRaises(g.GfxError):
            g.with_root_actions(grid_movie(), 'otherArray', code)

    def test_wrapped_functions_skip_to_their_end_for_other_classes(self):
        body = g.As2().push(g.Reg(3), True).op(g.As2.STRICT_EQUALS).if_not('end').push(1).op(g.As2.POP).label('end')
        code = body.assemble()
        self.assertEqual(code[-1], g.As2.POP)
        self.assertEqual(struct.unpack_from('<h', code, code.index(bytes((g.As2.IF,))) + 3)[0], 9)  # over push 1; pop
        function = g.As2().function(('posX', 'posY', 'charType'), body).assemble()
        self.assertEqual(function[0], g.As2.DEFINE_FUNCTION2)
        head = struct.unpack_from('<H', function, 1)[0]
        self.assertEqual(function[3:9], b'\0' + struct.pack('<HBBB', 3, 4, 0x2A, 0))
        self.assertEqual(struct.unpack_from('<H', function, 3 + head - 2)[0], len(code))
        self.assertEqual(function[3 + head:], code)

    def test_the_class_runs_the_slider_functions_as_the_donor(self):
        code = g.class_alias_actions(11, 10)
        for function, params in g.CLASS_SLIDER_FUNCTIONS:
            self.assertIn(f'_hc_{function}'.encode() + b'\0', code)
        # one wrapper: save the class (r2), swap 11 for 10, call, put g_selectedCharacter back, return the result
        one = g.class_alias_actions(11, 10, g.CLASS_SLIDER_FUNCTIONS[:1])
        head = one.index(bytes((g.As2.DEFINE_FUNCTION2,)))
        self.assertEqual(one[head + 3:head + 9], b'\0' + struct.pack('<HBBB', 1, 3, 0x2A, 0))
        body = one[head + 3 + struct.unpack_from('<H', one, head + 1)[0]:]
        self.assertTrue(body.startswith(g.As2().push(g.Reg(1)).store(2).op(g.As2.POP).assemble()))
        self.assertIn(g.As2().push(10).store(1).op(g.As2.POP).assemble(), body)
        self.assertIn(g.As2().push('g_selectedCharacter', 11).op(g.As2.SET_VARIABLE).assemble(), body)
        self.assertIn(bytes((g.As2.RETURN,)), body)


CLIENT = Path(__file__).resolve().parents[2] / '.cache/play-client'
MENU_FILM, BAR_FILM = CLIENT / 'hfs_extracted/scaleform/StartMenuPanel_V2.gfx', CLIENT / 'scaleform/BottomPanel_V2.gfx'


def original(film: Path) -> bytes:
    """The 1.69 film of the laboratory copy, only read (the bar's first content is kept beside it)."""
    kept = film.with_name(film.name + '.pre-ein-lacher.bak')
    return (kept if kept.is_file() else film).read_bytes()


@unittest.skipUnless(MENU_FILM.is_file() and BAR_FILM.is_file(), 'needs the 1.69 films of the laboratory client')
class SailingButtonTest(unittest.TestCase):
    """The departure button (N95-12) in the real 1.69 films: what the changed film does when its code runs."""

    def bar(self, movie):
        return avm1.Movie(movie, {'StartMenuPanel': None})

    def menu(self, movie, bar):
        asked = []
        ui = avm1.Obj({'findElement': lambda this, name: avm1.Obj({'movieclip': bar.root}), 'BringToTopElement': lambda this, name: None,
                       'feature_isEnable': lambda this, name: True, 'toggleElement': lambda this, name: asked.append(name)})
        menu = avm1.Movie(movie)
        menu.player['BaseUI'], menu.asked = ui, asked
        menu.root['onLoad'](menu.root)
        menu.root['onShow'](menu.root)
        return menu

    @staticmethod
    def click(film, button):
        film.sent.clear()
        button['onPress'](button)
        button['onRelease'](button)
        return [s for s in film.sent if s[0] not in ('FSCommand:Debug', 'FSCommand:Sound')]

    @staticmethod
    def picture(film, shape):
        """(file, rectangle) a square of the button's shows, and its side."""
        code, body, length = film.defines[shape]
        data = film.data[body:body + length]
        width = data[2] >> 3
        bits = int.from_bytes(data[2:2 + (5 + 4 * width + 7) // 8], 'big') >> (-(5 + 4 * width) % 8)
        x1, x2, y1, y2 = (bits >> k * width & (1 << width) - 1 for k in (3, 2, 1, 0))
        at = 2 + (5 + 4 * width + 7) // 8
        fill, picture = data[at:at + 2], struct.unpack_from('<H', data, at + 2)[0]
        assert (code, x1, y1, x2, y2, fill) == (2, 0, 0, 920, 920, b'\x01\x43'), (code, x1, y1, x2, y2, fill)
        _, atlas, *rect = struct.unpack_from('<6H', film.data, film.defines[picture][1])
        body = film.defines[atlas][1]
        at = body + 11 + film.data[body + 10]
        return film.data[at + 1:at + 1 + film.data[at]].decode(), tuple(rect)

    def cell(self, name):
        x, y = g.SAILING_CELLS[name]
        return g.SAILING_IMAGE, (x, y, x + 46, y + 46)

    def test_the_menu_has_it_where_the_na_has_and_keeps_every_other_button(self):
        source = original(MENU_FILM)
        out = g.with_sailing_menu_button(source)
        self.assertEqual(struct.unpack_from('<I', out, 4)[0], len(out))
        self.assertIsNone(g.with_sailing_menu_button(out))
        bar = self.bar(g.with_sailing_bar_button(original(BAR_FILM)))
        before, after = self.menu(source, self.bar(original(BAR_FILM))), self.menu(out, bar)
        old = {b['_name']: b for b in avm1.items(before.root['DefaultButton'])}
        new = {b['_name']: b for b in avm1.items(after.root['DefaultButton'])}
        self.assertEqual(list(new), [*old, 'Button_SailingMenu'])
        me = new['Button_SailingMenu']
        self.assertIs(me, after.root['MC_AllMenu']['Button_SailingMenu'])
        self.assertEqual((me['_x'], me['_y'], me['caption'], me['t_key']['text']), (334, 37, g.SAILING_TEXT, ''))
        # the second column goes one down in its order, its last to the third's first free cell; nothing overlaps
        self.assertEqual([name for name, b in sorted(new.items(), key=lambda i: i[1]['_y']) if b['_x'] in (332, 334)],
                         ['Button_SailingMenu'] + ['Button_' + n for n in ('Pvp', 'Guild', 'Bless', 'RandomBox', 'Robe', 'Facebook', 'AfricaTv')])
        self.assertEqual((new['Button_GuildAgit']['_x'], new['Button_GuildAgit']['_y']), (482, 272))
        self.assertEqual(len({(round(b['_x'] / 148), b['_y']) for b in new.values()}), 22)
        self.assertLessEqual(max(b['_y'] for b in new.values()), max(b['_y'] for b in old.values()))
        still = [n for n in old if (new[n]['_x'], new[n]['_y']) == (old[n]['_x'], old[n]['_y'])]
        self.assertEqual(len(still), 13)
        self.assertEqual(self.click(after, me)[-1], ('FSCommand:ConCommand', 'cc_sailingmenu_ui'))
        for name in old:  # each does what it did, the quest list's among them
            self.assertEqual(self.click(after, new[name]), self.click(before, old[name]), name)
        self.assertEqual(after.asked, before.asked)
        self.assertIn('QuestList', after.asked)
        # it is in the bar: marked as such, as the others the bar shows
        self.assertTrue(me['MC_Icon_Selected']['_visible'])
        self.assertFalse(new['Button_Quest']['MC_Icon_Selected']['_visible'])
        after.root['SetButtonState'](after.root, 'Button_SailingMenu', False)
        self.assertEqual((me['state'], me['enabled']), ('Disable', False))
        # its pictures, and the icon that follows the mouse (attached by the second part of the button's name)
        self.assertEqual(self.picture(after, g._label_shapes(after.data, after.top, after.exports['SailingMenu'])['']), self.cell('menu'))
        self.assertEqual(self.picture(after, g._label_shapes(after.data, after.top, me['character'])['Disable']), self.cell('menu_off'))
        self.assertEqual(me['Icon_Quest']['character'], after.exports['SailingMenu'])
        self.assertEqual(new['Button_Quest']['Icon_Quest']['character'], after.exports['Quest'])

    def test_the_bar_has_it_after_the_friends_with_its_name_over_it(self):
        source = original(BAR_FILM)
        out = g.with_sailing_bar_button(source)
        self.assertEqual(struct.unpack_from('<I', out, 4)[0], len(out))
        self.assertIsNone(g.with_sailing_bar_button(out))
        before, after = self.bar(source), self.bar(out)
        old, new = (avm1.items(avm1.items(film.root['BaseVerticalSlot'])[0]) for film in (before, after))
        names = [b['_name'] for b in new]
        self.assertEqual(names[9:12], ['Button_Community', 'Button_SailingMenu', 'Button_MailBox'])
        self.assertEqual([n for n in names if n != 'Button_SailingMenu'], [b['_name'] for b in old])
        self.assertEqual([(b['_x'], b['_y']) for b in new], [(46 * k, 0) for k in range(14)])
        for was in old:
            self.assertEqual(self.click(after, after.root[was['_name']]), self.click(before, was), was['_name'])
        me, tip = after.root['Button_SailingMenu'], after.root['MC_TitleTooltip']
        self.assertEqual(self.click(after, me), [('FSCommand:ConCommand', 'cc_sailingmenu_ui')])
        shapes = g._label_shapes(after.data, after.top, me['character'])
        self.assertEqual([self.picture(after, shapes[k]) for k in ('Normal', 'Over', 'Selected')],
                         [self.cell('bar'), self.cell('bar_over'), self.cell('bar')])

        def over(button):
            self.assertFalse(tip['_visible'])
            button['onRollOver'](button)
            self.assertEqual((tip['_visible'], tip['t_Str']['text']), (True, g.SAILING_TEXT))
            self.assertEqual((tip['_x'], tip['_y']), (button['_x'] + 8, button['_y'] - 8))
            button['onRollOut'](button)
            self.assertFalse(tip['_visible'])
        over(me)
        # taken off the bar and brought back from the start menu: a new clip, with the same name over it
        root = after.root
        root['StartMenuPanel'] = avm1.Obj({'_name': 'menu', 'UpdateButton': lambda this, name, on: None})
        root['RemoveButton'](root, me)
        self.assertFalse(root['IsDisplay'](root, 'Button_SailingMenu'))
        root['BaseUI'] = root
        root['AddButton'](root, 'Button_SailingMenu')
        self.assertTrue(root['IsDisplay'](root, 'Button_SailingMenu'))
        self.assertIsNot(root['DragIcon'], me)
        over(root['DragIcon'])

    def test_a_film_that_is_not_the_169s_is_refused(self):
        source = original(MENU_FILM)
        with self.assertRaises(g.GfxError):  # without the button it copies
            g.with_sailing_menu_button(source.replace(b'Button_Quest\0', b'Button_Quast\0'))
        with self.assertRaises(g.GfxError):  # another order in the bar's list
            g.with_sailing_bar_button(original(BAR_FILM).replace(b'Button_Community\0', b'Button_Cammunity\0'))


class SailingPictureTest(unittest.TestCase):
    def test_the_pictures_go_to_their_cells(self):
        from PIL import Image
        colours = {'menu': (200, 0, 0, 255), 'bar': (0, 0, 200, 255)}
        atlases = {}
        for name, size in (('menu', (1024, 1024)), ('bar', (1024, 512))):
            raw = io.BytesIO()
            Image.new('RGBA', size, colours[name]).save(raw, 'PNG')
            atlases[name] = raw.getvalue()
        out = Image.open(io.BytesIO(g.sailing_button_dds(atlases['menu'], atlases['bar']))).convert('RGBA')
        self.assertEqual(out.size, g.SAILING_ATLAS_SIZE)
        for cell, (x, y) in g.SAILING_CELLS.items():
            r, _, b, a = out.getpixel((x + 20, y + 20))
            self.assertEqual((r > 150, b > 150, a), (cell.startswith('menu'), cell.startswith('bar'), 255), cell)
            self.assertEqual(out.getpixel((x + 20, y))[3], 0)


if __name__ == '__main__':
    unittest.main()
