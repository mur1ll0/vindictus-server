"""Add a class to the 1.69 character list portrait (scaleform/SelectCharacterDialog_V2.gfx).

The movie keeps one portrait per class in a sprite whose frames are labelled with the class name (Lethita
.. Delia); the client sends the class name (patch_class_routing CLASS_STRINGS, "{Name}") and a name with no
frame stays on the first one, Lethita's: the Miri's list portrait was a man's face (C4 MI4-4). The name
does not come from the client as such: the movie's root code maps the class number to the label through
`var characterImageLabel = new Array("Lethita", .., "Delia")` (11 entries), so the class also needs its
entry there (with_array_entry; C4 MI20: the frame alone changed nothing). Each frame
places a shape filled with a 101x54 sub-image (GFx DefineSubImage, tag 1008) of an external DDS atlas
(GFx DefineExternalImage2, tag 1009). with_class_frame copies the donor class's frame, shape and sub-image
with new ids onto a new atlas holding the class's portrait (class_portrait_dds, from the NA's
scaleform/player_portrait/c_info_<class>.tga, a 95x95 bust).
"""
from __future__ import annotations

import io
import struct
import zlib

SUB_IMAGE, EXTERNAL_IMAGE, SPRITE, FRAME_LABEL, SHOW_FRAME, PLACE_OBJECT2, END = 1008, 1009, 39, 43, 1, 26, 0
SHAPES = (2, 22, 32, 83)
# tags whose body starts with the character id they define
DEFINES = {2, 6, 10, 11, 13, 14, 20, 21, 22, 32, 33, 34, 35, 36, 37, 39, 46, 48, 60, 75, 83, 84, 87, 88,
           1001, 1008, 1009}
PORTRAIT_SIZE = (101, 54)
ATLAS_SIZE = (128, 64)
BUST_SCALE = 1.35  # bust side / portrait height


class GfxError(ValueError):
    pass


def class_portrait_dds(portrait: bytes) -> bytes:
    """The class's list portrait (the top of the bust, PORTRAIT_SIZE) at the top left of a DXT5 atlas."""
    from PIL import Image
    bust = Image.open(io.BytesIO(portrait)).convert('RGBA')
    width, height = PORTRAIT_SIZE
    # head to shoulders, centred, as the 1.69 portraits frame their busts
    side = round(height * BUST_SCALE)
    scaled = bust.resize((side, round(bust.height * side / bust.width)), Image.LANCZOS)
    atlas = Image.new('RGBA', ATLAS_SIZE, (0, 0, 0, 0))
    atlas.paste(scaled.crop((0, 0, side, height)), ((width - side) // 2, 0))
    out = io.BytesIO()
    atlas.save(out, 'DDS', pixel_format='DXT5')
    return out.getvalue()


def _tags(data: bytes, at: int, end: int):
    while at < end:
        code_len = struct.unpack_from('<H', data, at)[0]
        code, length, head = code_len >> 6, code_len & 0x3F, 2
        if length == 0x3F:
            length, head = struct.unpack_from('<I', data, at + 2)[0], 6
        yield code, at, at + head, length
        at += head + length
        if code == END:
            return


def _tag(code: int, body: bytes, long: bool = True) -> bytes:
    if not long and len(body) < 0x3F:
        return struct.pack('<H', code << 6 | len(body)) + body
    return struct.pack('<HI', code << 6 | 0x3F, len(body)) + body


DO_ACTION = 12


def _open(movie: bytes) -> tuple[bytes, bool, int]:
    """The uncompressed movie, whether it was compressed, and the offset of its first tag."""
    if movie[:3] not in (b'GFX', b'CFX'):
        raise GfxError('Not a GFx movie.')
    compressed = movie[:3] == b'CFX'
    data = movie[:8] + zlib.decompress(movie[8:]) if compressed else movie
    return data, compressed, 8 + (5 + 4 * (data[8] >> 3) + 7) // 8 + 4


def _close(data: bytearray, compressed: bool) -> bytes:
    struct.pack_into('<I', data, 4, len(data))
    return bytes(data[:8]) + zlib.compress(bytes(data[8:])) if compressed else bytes(data)


def with_array_entry(movie: bytes, array: str, index: int, value: str) -> bytes | None:
    """The movie with `array[index] = value` appended to the root action block that names the array (before
    its End action, so no earlier offset moves); None when it is already there."""
    data, compressed, first = _open(movie)
    code = (b'\x96' + struct.pack('<H', len(array) + 2) + b'\x00' + array.encode('latin-1') + b'\x00' + b'\x1c'
            + b'\x96' + struct.pack('<H', len(value) + 7) + b'\x07' + struct.pack('<i', index) + b'\x00'
            + value.encode('latin-1') + b'\x00' + b'\x4f')
    for tag, start, body, length in _tags(data, first, len(data)):
        if tag != DO_ACTION or array.encode('latin-1') + b'\0' not in data[body:body + length]:
            continue
        if code in data[body:body + length]:
            return None
        if data[body + length - 1] != 0:
            raise GfxError('The action block does not end with End.')
        block = data[body:body + length - 1] + code + b'\x00'
        return _close(bytearray(data[:start] + _tag(DO_ACTION, block) + data[body + length:]), compressed)
    raise GfxError(f'No root action block names {array}.')


def with_class_frame(movie: bytes, label: str, image_file: str, donor: str = 'Delia') -> bytes | None:
    """The movie with a `label` frame showing `image_file` (an ATLAS_SIZE DDS, portrait at its top left),
    built from the `donor` frame; None when the movie already has the label."""
    compressed = movie[:3] == b'CFX'
    if movie[:3] not in (b'GFX', b'CFX'):
        raise GfxError('Not a GFx movie.')
    data = movie[:8] + zlib.decompress(movie[8:]) if compressed else movie
    nbits = data[8] >> 3
    first = 8 + (5 + 4 * nbits + 7) // 8 + 4
    top = list(_tags(data, first, len(data)))
    ids = [struct.unpack_from('<H', data, body)[0] for code, _, body, length in top if code in DEFINES and length >= 2]
    sprite = None
    for code, start, body, length in top:
        if code != SPRITE:
            continue
        inner = list(_tags(data, body + 4, body + length))
        labels = [data[b:data.index(b'\0', b)].decode('latin-1') for c, _, b, _ in inner if c == FRAME_LABEL]
        if label in labels:
            return None
        if donor in labels:
            sprite = (start, body, length, inner)
            break
    if sprite is None:
        raise GfxError(f'No sprite has a {donor} frame.')
    start, body, length, inner = sprite
    # the donor's frame block: its label up to the next label or the end
    at = next(k for k, (c, _, b, _) in enumerate(inner) if c == FRAME_LABEL and data[b:data.index(b'\0', b)] == donor.encode())
    block = []
    for c, s, b, l in inner[at:]:
        if c == END or (c == FRAME_LABEL and block):
            break
        block.append((c, s, b, l))
    places = [(s, b) for c, s, b, l in block if c == PLACE_OBJECT2 and data[b] & 2]
    if len(places) != 1:
        raise GfxError(f'The {donor} frame places {len(places)} characters.')
    shape_id = struct.unpack_from('<H', data, places[0][1] + 3)[0]
    shape = next(((c, b, l) for c, _, b, l in top if c in SHAPES and struct.unpack_from('<H', data, b)[0] == shape_id), None)
    subs = {struct.unpack_from('<H', data, b)[0]: (b, l) for c, _, b, l in top if c == SUB_IMAGE}
    atlases = {struct.unpack_from('<H', data, b)[0]: (b, l) for c, _, b, l in top if c == EXTERNAL_IMAGE}
    if shape is None:
        raise GfxError(f'No shape {shape_id}.')
    code, shape_body, shape_length = shape
    shape_bytes = bytearray(data[shape_body:shape_body + shape_length])
    fills = [k for k in range(2, len(shape_bytes) - 2)
             if shape_bytes[k] in (0x40, 0x41, 0x42, 0x43) and struct.unpack_from('<H', shape_bytes, k + 1)[0] in subs]
    if len(fills) != 1:
        raise GfxError(f'Shape {shape_id} has {len(fills)} bitmap fills of a sub-image.')
    sub_body, _ = subs[struct.unpack_from('<H', shape_bytes, fills[0] + 1)[0]]
    atlas_body, atlas_length = atlas = atlases[struct.unpack_from('<H', data, sub_body + 2)[0]]
    new_atlas, new_sub, new_shape = max(ids) + 1, max(ids) + 2, max(ids) + 3
    # DefineExternalImage2: id, format, flags (the donor atlas's), size, export name (none), file name
    head = bytearray(data[atlas_body:atlas_body + 6])
    struct.pack_into('<H', head, 0, new_atlas)
    name = image_file.encode('latin-1')
    atlas_tag = _tag(EXTERNAL_IMAGE, bytes(head) + struct.pack('<HH', *ATLAS_SIZE) + b'\0' + bytes((len(name),)) + name, False)
    sub_tag = _tag(SUB_IMAGE, struct.pack('<6H', new_sub, new_atlas, 0, 0, *PORTRAIT_SIZE), False)
    struct.pack_into('<H', shape_bytes, 0, new_shape)
    struct.pack_into('<H', shape_bytes, fills[0] + 1, new_sub)
    shape_tag = _tag(code, bytes(shape_bytes), shape_length >= 0x3F)
    # the frame: the donor's tags with the label and the placed character changed
    frame = b''
    frames = 0
    for c, s, b, l in block:
        tag = bytearray(data[s:b + l])
        if c == FRAME_LABEL:
            frame += _tag(FRAME_LABEL, label.encode('latin-1') + b'\0', False)
            continue
        if c == PLACE_OBJECT2 and data[b] & 2:
            struct.pack_into('<H', tag, (b - s) + 3, new_shape)
        frames += c == SHOW_FRAME
        frame += bytes(tag)
    end_at = next(s for c, s, b, l in inner if c == END)
    sprite_body = bytearray(data[body:end_at]) + frame + data[end_at:body + length]
    struct.pack_into('<H', sprite_body, 2, struct.unpack_from('<H', sprite_body, 2)[0] + frames)
    out = bytearray(data[:start] + atlas_tag + sub_tag + shape_tag + _tag(SPRITE, bytes(sprite_body))
                    + data[body + length:])
    struct.pack_into('<I', out, 4, len(out))
    if compressed:
        return bytes(out[:8]) + zlib.compress(bytes(out[8:]))
    return bytes(out)


# The class grid of the character creation (scaleform/NewCharacterDialog_V2.gfx, NewCharacterDialogS3). The
# 1.69 movie lists its eleven classes in fixed AS2: `characterTypeArray` (index -> class name), one button
# sprite per class placed in MC_SelectCharacter as MC_Button_<Class> (a 3-column grid, 72 x 138 apart),
# showing a 70x136 sub-image of the NewCharacterDialog_V2_I3.dds atlas, and one panel MC_Video.MC_<Class>
# (all the same sprite) whose texts and videos the code fills; the frame loops wire the buttons and fill the
# panels, and switches over the eleven names give each its comment, rollover title and weapon. The NA movie
# has the same buttons for its 28 classes (MC_Button_Miri), filled the same way from its own atlas.
ICON_ATLAS_SIZE = (128, 256)
PLACE_HAS_CHARACTER, PLACE_HAS_MATRIX, PLACE_HAS_COLOR, PLACE_HAS_RATIO, PLACE_HAS_NAME = 2, 4, 8, 16, 32


def _matrix_end(data: bytes, at: int) -> int:
    """The byte after the SWF MATRIX record at `at`."""
    bit = at * 8

    def read(n: int) -> int:
        nonlocal bit
        value = 0
        for _ in range(n):
            value = value << 1 | data[bit >> 3] >> (7 - (bit & 7)) & 1
            bit += 1
        return value
    for _ in range(2):  # scale, rotate/skew
        if read(1):
            read(2 * read(5))
    read(2 * read(5))
    return (bit + 7) // 8


def _translate(x: float, y: float) -> bytes:
    """A MATRIX record that only translates (in pixels)."""
    tx, ty = round(x * 20), round(y * 20)
    n = max(v.bit_length() + 1 for v in (tx, ty, 1))
    bits = '00' + format(n, '05b') + ''.join(format(v & (1 << n) - 1, f'0{n}b') for v in (tx, ty))
    bits += '0' * (-len(bits) % 8)
    return bytes(int(bits[k:k + 8], 2) for k in range(0, len(bits), 8))


def _place(data: bytes, body: int) -> dict:
    """The fields of a PlaceObject2 body: flags, depth, character, matrix bytes, name."""
    flags, depth = data[body], struct.unpack_from('<H', data, body + 1)[0]
    at = body + 3
    out = {'flags': flags, 'depth': depth, 'character': None, 'matrix': b'', 'name': None}
    if flags & PLACE_HAS_CHARACTER:
        out['character'] = struct.unpack_from('<H', data, at)[0]
        at += 2
    if flags & PLACE_HAS_MATRIX:
        end = _matrix_end(data, at)
        out['matrix'], at = data[at:end], end
    if flags & PLACE_HAS_NAME and not flags & (PLACE_HAS_COLOR | PLACE_HAS_RATIO):
        out['name'] = data[at:data.index(b'\0', at)].decode('latin-1')
    return out


def _place_tag(depth: int, character: int, matrix: bytes, name: str) -> bytes:
    flags = PLACE_HAS_CHARACTER | PLACE_HAS_MATRIX | PLACE_HAS_NAME
    return _tag(PLACE_OBJECT2, bytes((flags,)) + struct.pack('<HH', depth, character) + matrix
                + name.encode('latin-1') + b'\0', False)


def _named_place(data: bytes, top: list, name: str) -> tuple[int, dict]:
    """(index in `top` of the sprite, fields) of the PlaceObject2 named `name`."""
    for k, (code, _, body, length) in enumerate(top):
        if code != SPRITE:
            continue
        for c, _, b, _ in _tags(data, body + 4, body + length):
            if c == PLACE_OBJECT2 and data[b] & PLACE_HAS_NAME:
                place = _place(data, b)
                if place['name'] == name:
                    return k, place
    raise GfxError(f'No sprite places {name}.')


def _defines(data: bytes, top: list) -> dict[int, tuple[int, int, int]]:
    """Character id -> (tag code, body offset, body length) of every top-level define."""
    return {struct.unpack_from('<H', data, b)[0]: (c, b, l) for c, _, b, l in top if c in DEFINES and l >= 2}


def _icon_shape(data: bytes, top: list, sprite_id: int) -> tuple[int, int]:
    """(shape id, sub-image id) of the first shape a button sprite places that is filled with a sub-image."""
    defines = _defines(data, top)
    _, body, length = defines[sprite_id]
    for c, _, b, _ in _tags(data, body + 4, body + length):
        if c != PLACE_OBJECT2 or not data[b] & PLACE_HAS_CHARACTER:
            continue
        shape = _place(data, b)['character']
        code, sb, sl = defines.get(shape, (None, 0, 0))
        if code not in SHAPES:
            continue
        fills = [struct.unpack_from('<H', data, k + 1)[0] for k in range(sb + 2, sb + sl - 2)
                 if data[k] in (0x40, 0x41, 0x42, 0x43)
                 and defines.get(struct.unpack_from('<H', data, k + 1)[0], (None,))[0] == SUB_IMAGE]
        if len(fills) == 1:
            return shape, fills[0]
    raise GfxError(f'Sprite {sprite_id} places no shape filled with a sub-image.')


def button_icon(movie: bytes, button: str) -> tuple[str, tuple[int, int, int, int]]:
    """(atlas file, (x1, y1, x2, y2)) of the icon a grid button (MC_Button_<Class>) shows."""
    data, _, first = _open(movie)
    top = list(_tags(data, first, len(data)))
    _, place = _named_place(data, top, button)
    _, sub = _icon_shape(data, top, place['character'])
    defines = _defines(data, top)
    _, atlas, *rect = struct.unpack_from('<6H', data, defines[sub][1])
    code, body, _ = defines.get(atlas, (None, 0, 0))
    if code != EXTERNAL_IMAGE:
        raise GfxError(f'No atlas {atlas}.')
    # id, format, flags, width, height, export name (one length byte), file name (one length byte)
    at = body + 11 + data[body + 10]
    return data[at + 1:at + 1 + data[at]].decode('latin-1'), tuple(rect)


def class_icon_dds(atlas: bytes, rect: tuple[int, int, int, int]) -> bytes:
    """The grid icon `rect` of an atlas at the top left of a DXT5 ICON_ATLAS_SIZE atlas."""
    from PIL import Image
    icon = Image.open(io.BytesIO(atlas)).convert('RGBA').crop(rect)
    out = Image.new('RGBA', ICON_ATLAS_SIZE, (0, 0, 0, 0))
    out.paste(icon, (0, 0))
    raw = io.BytesIO()
    out.save(raw, 'DDS', pixel_format='DXT5')
    return raw.getvalue()


def with_class_button(movie: bytes, label: str, image_file: str, size: tuple[int, int], cell: tuple[float, float],
                      donor: str = 'Delia') -> bytes | None:
    """The grid movie with MC_Button_<label> at `cell` of the button grid (a copy of the donor's button sprite
    showing the `size` icon at the top left of `image_file`) and the panel MC_Video.MC_<label> (the donor's
    panel sprite, one depth above it); None when the button is already there."""
    data, compressed, first = _open(movie)
    top = list(_tags(data, first, len(data)))
    try:
        _named_place(data, top, f'MC_Button_{label}')
        return None
    except GfxError:
        pass
    grid, button = _named_place(data, top, f'MC_Button_{donor}')
    panels, panel = _named_place(data, top, f'MC_{donor}')
    shape_id, sub_id = _icon_shape(data, top, button['character'])
    defines = _defines(data, top)
    new_atlas, new_sub, new_shape, new_button = (max(defines) + k for k in range(1, 5))
    _, atlas_body, _ = defines[struct.unpack_from('<H', data, defines[sub_id][1] + 2)[0]]
    head = bytearray(data[atlas_body:atlas_body + 6])
    struct.pack_into('<H', head, 0, new_atlas)
    name = image_file.encode('latin-1')
    added = _tag(EXTERNAL_IMAGE, bytes(head) + struct.pack('<HH', *ICON_ATLAS_SIZE) + b'\0' + bytes((len(name),)) + name,
                 False)
    added += _tag(SUB_IMAGE, struct.pack('<6H', new_sub, new_atlas, 0, 0, *size), False)
    code, shape_body, shape_length = defines[shape_id]
    shape = bytearray(data[shape_body:shape_body + shape_length])
    struct.pack_into('<H', shape, 0, new_shape)
    fills = [k for k in range(2, len(shape) - 2) if shape[k] in (0x40, 0x41, 0x42, 0x43)
             and struct.unpack_from('<H', shape, k + 1)[0] == sub_id]
    struct.pack_into('<H', shape, fills[0] + 1, new_sub)
    added += _tag(code, bytes(shape), shape_length >= 0x3F)
    _, sprite_body, sprite_length = defines[button['character']]
    sprite = bytearray(struct.pack('<H', new_button) + data[sprite_body + 2:sprite_body + 4])
    for c, s, b, l in _tags(data, sprite_body + 4, sprite_body + sprite_length):
        tag = bytearray(data[s:b + l])
        if c == PLACE_OBJECT2 and data[b] & PLACE_HAS_CHARACTER and _place(data, b)['character'] == shape_id:
            struct.pack_into('<H', tag, (b - s) + 3, new_shape)
        sprite += tag
    added += _tag(SPRITE, bytes(sprite))

    def placed(index: int, name: str, character: int, matrix: bytes, depth: int) -> bytes:
        """The sprite top[index] with a new place before its first ShowFrame."""
        _, _, body, length = top[index]
        inner = list(_tags(data, body + 4, body + length))
        if depth in {struct.unpack_from('<H', data, b + 1)[0] for c, _, b, _ in inner if c == PLACE_OBJECT2}:
            raise GfxError(f'Depth {depth} of sprite {struct.unpack_from("<H", data, body)[0]} is taken.')
        show = next(s for c, s, _, _ in inner if c == SHOW_FRAME)
        return _tag(SPRITE, data[body:show] + _place_tag(depth, character, matrix, name) + data[show:body + length])
    _, _, grid_body, grid_length = top[grid]
    buttons = [_place(data, b) for c, _, b, _ in _tags(data, grid_body + 4, grid_body + grid_length) if c == PLACE_OBJECT2]
    step = sorted({p['depth'] for p in buttons})
    depth = step[-1] + (step[-1] - step[-2] if len(step) > 1 else 1)
    out = bytearray(data[:first])
    for k, (c, s, b, l) in enumerate(top):
        if k == grid:
            out += added + placed(k, f'MC_Button_{label}', new_button, _translate(*cell), depth)
        elif k == panels:
            out += placed(k, f'MC_{label}', panel['character'], panel['matrix'], panel['depth'] + 1)
        else:
            out += data[s:b + l]
    return _close(out, compressed)


def with_root_actions(movie: bytes, anchor: str, code: bytes) -> bytes | None:
    """The movie with `code` appended to the root action block that names `anchor` (before its End action,
    so no earlier offset moves); None when the block already ends with it."""
    data, compressed, first = _open(movie)
    for tag, start, body, length in _tags(data, first, len(data)):
        if tag != DO_ACTION or anchor.encode('latin-1') + b'\0' not in data[body:body + length]:
            continue
        if data[body + length - 1] != 0:
            raise GfxError('The action block does not end with End.')
        if data[body:body + length - 1].endswith(code):
            return None
        block = data[body:body + length - 1] + code + b'\x00'
        return _close(bytearray(data[:start] + _tag(DO_ACTION, block) + data[body + length:]), compressed)
    raise GfxError(f'No root action block names {anchor}.')



# The story list's groups by place (scaleform/StoryLineList.gfx, `StoryGroup_Stage`): one pair (value of
# StoryLineInfo.Stage, text key) per place, built last first in the movie's root code. The NA's list has
# Berbhe between Crescent Moon Island and Malina; without it her stories fall in the list's error group.
STORY_STAGE_KEY = 'GameUI_Heroes_StoryLineList_Stage_'


def with_story_stage(movie: bytes, stage: str, before: str) -> bytes | None:
    """The movie with the place `stage` in the story list, pushed right before `before`; None when it is there."""
    data, compressed, first = _open(movie)
    own = STORY_STAGE_KEY.encode() + stage.encode('latin-1') + b'\0'
    for tag, start, body, length in _tags(data, first, len(data)):
        code = data[body:body + length]
        if tag != DO_ACTION or STORY_STAGE_KEY.encode() + before.encode('latin-1') + b'\0' not in code:
            continue
        if own in code:
            return None
        if code[:1] != b'\x88':
            raise GfxError('The action block does not start with its constant pool.')
        pool = code[5:3 + struct.unpack_from('<H', code, 1)[0]].split(b'\0')

        def pushed(name: str) -> bytes:
            index = pool.index(name.encode('latin-1'))
            return bytes((8, index)) if index < 256 else b'\x09' + struct.pack('<H', index)

        two, init_array, new_array = b'\x07' + struct.pack('<i', 2), b'\x42', b'\x42\x3c'
        operands = pushed(STORY_STAGE_KEY + before) + pushed(before) + two
        anchor = As2.PUSH.to_bytes(1, 'little') + struct.pack('<H', len(operands)) + operands + init_array
        if code.count(anchor) != 1:
            raise GfxError(f'The story list has no place {before}.')
        at = code.index(anchor)
        end = code.index(new_array, at)  # the list's own InitArray, after its count
        count = end - 4
        number = struct.unpack_from('<i', code, count)[0]
        if code[count - 4:count] != b'\x96\x05\x00\x07' or not 0 < number < 256:
            raise GfxError('The count of the story list is not where it was.')
        entry = As2().push(STORY_STAGE_KEY + stage, stage, 2).op(0x42).assemble()
        # Root code: no function body or jump spans the insertion (checked: every length and branch before or after it).
        block = code[:at] + entry + code[at:count] + struct.pack('<i', number + 1) + code[end:]
        return _close(bytearray(data[:start] + _tag(DO_ACTION, block) + data[body + length:]), compressed)
    raise GfxError(f'No root action block names the place {before}.')


BOARD_COUNT, BOARD_AREA, BOARD_FRAME = 's3MaxDistrict', 'MC_Area', 'questSet_'
BOARD_ICONS = ('MC_Icon', 'MC_Glow')  # the parts of a region's clip that show its own picture
PLACE_OBJECT3 = 70
ATLAS_IDS = 9  # the high half of the id of an atlas (tag 1009): 1008 names an atlas by the low half, which others reuse


def _place_fields(data: bytes, code: int, body: int, length: int) -> dict:
    """The fields of a PlaceObject2 or PlaceObject3 (which has a second flag byte after the first)."""
    if code == PLACE_OBJECT2:
        return _place(data, body)
    if data[body + 1] & 8:
        raise GfxError('A PlaceObject3 with a class name is not read.')
    return _place(data[body:body + 1] + data[body + 2:body + length], 0)


def _placing(data: bytes, code: int, start: int, body: int, length: int, character: int) -> bytes:
    """The place tag with another character."""
    out = bytearray(data[start:body + length])
    struct.pack_into('<H', out, body - start + 3 + (code == PLACE_OBJECT3), character)
    return bytes(out)


def _bitmap_fills(shape: bytes, code: int) -> list[int]:
    """The offsets of the bitmap ids in the fill styles of a DefineShape 1 to 3 body (0xFFFF, no bitmap, left out)."""
    at = 2 + (5 + 4 * (shape[2] >> 3) + 7) // 8
    count, at, out = shape[at], at + 1, []
    if code not in (2, 22, 32) or count == 0xFF:
        raise GfxError('The shape is of a kind that is not read.')
    for _ in range(count):
        kind = shape[at]
        if kind == 0:
            at += 5 if code == 32 else 4
        elif 0x40 <= kind <= 0x43:
            if struct.unpack_from('<H', shape, at + 1)[0] != 0xFFFF:
                out.append(at + 1)
            at = _matrix_end(shape, at + 3)
        else:
            raise GfxError(f'Fill style {kind:#x} is not read.')
    return out


def _atlas_file(data: bytes, body: int) -> bytes:
    at = body + 11 + data[body + 10]
    return data[at + 1:at + 1 + data[at]]


class _Art:
    """Characters of another film brought into a movie under new ids: a sprite or shape with all it places and shows. An
    atlas the movie already names is used, not named again."""

    def __init__(self, data: bytes, top: list, film: bytes) -> None:
        self.data, _, first = _open(film)
        self.top = list(_tags(self.data, first, len(self.data)))
        self.defines = _defines(self.data, self.top)
        self.next = max(_defines(data, top)) + 1
        self.new: dict[int, int] = {}
        self.atlases = {_atlas_file(data, b).lower(): struct.unpack_from('<H', data, b)[0] for c, _, b, _ in top
                        if c == EXTERNAL_IMAGE and struct.unpack_from('<H', data, b + 2)[0] == ATLAS_IDS}

    def new_id(self) -> int:
        self.next += 1
        return self.next - 1

    def _atlas(self, atlas: int) -> tuple[bytes, int]:
        body, length = next(((b, l) for c, _, b, l in self.top if c == EXTERNAL_IMAGE
                             and struct.unpack_from('<HH', self.data, b) == (atlas, ATLAS_IDS)), (0, 0))
        if not length:
            raise GfxError(f'The other film has no atlas {atlas}.')
        file = _atlas_file(self.data, body).lower()
        if file in self.atlases:
            return b'', self.atlases[file]
        self.atlases[file] = self.new_id()
        return _tag(EXTERNAL_IMAGE, struct.pack('<H', self.atlases[file]) + self.data[body + 2:body + length], False), self.atlases[file]

    def bring(self, character: int) -> tuple[bytes, int]:
        """(the tags that define it here, its id here); no tags when it was brought before."""
        if character in self.new:
            return b'', self.new[character]
        code, body, length = self.defines.get(character, (None, 0, 0))
        block, before = bytearray(self.data[body:body + length]), b''
        if code == SUB_IMAGE:
            before, atlas = self._atlas(struct.unpack_from('<H', block, 2)[0])
            struct.pack_into('<H', block, 2, atlas)
        elif code in SHAPES:
            for at in _bitmap_fills(bytes(block), code):
                tags, new = self.bring(struct.unpack_from('<H', block, at)[0])
                before += tags
                struct.pack_into('<H', block, at, new)
        elif code == SPRITE:
            block = bytearray(self.data[body:body + 4])
            for c, s, b, l in _tags(self.data, body + 4, body + length):
                if c in (PLACE_OBJECT2, PLACE_OBJECT3) and self.data[b] & PLACE_HAS_CHARACTER:
                    tags, new = self.bring(_place_fields(self.data, c, b, l)['character'])
                    before += tags
                    block += _placing(self.data, c, s, b, l, new)
                else:
                    block += self.data[s:b + l]
        else:
            raise GfxError(f'Character {character} of the other film (tag {code}) is not brought.')
        self.new[character] = self.new_id()
        struct.pack_into('<H', block, 0, self.new[character])
        return before + _tag(code, bytes(block), length >= 0x3F), self.new[character]

    def boss_place(self, region: int) -> tuple[bytes, bytes]:
        """(the tags of the region's boss picture, the place tag of its frame)."""
        label = f'{BOARD_FRAME}{region}'.encode() + b'\0'
        for code, _, body, length in self.top:
            if code != SPRITE:
                continue
            here = False
            for c, s, b, l in _tags(self.data, body + 4, body + length):
                if c == FRAME_LABEL:
                    here = self.data[b:b + l] == label
                elif here and c == PLACE_OBJECT2 and self.data[b] & PLACE_HAS_CHARACTER:
                    tags, new = self.bring(_place(self.data, b)['character'])
                    return tags, _placing(self.data, c, s, b, l, new)
        raise GfxError(f'The other film has no boss image of the region {region}.')

    def clip_with_icon(self, data: bytes, clip: tuple[int, int, int], region: int) -> tuple[bytes, int]:
        """(the tags, the id) of a copy of the movie's region clip with the icon and the glow of the region here."""
        _, place = _named_place(self.data, self.top, f'{BOARD_AREA}{region}')
        _, body, length = self.defines[place['character']]
        before, icons = b'', {}
        for c, s, b, l in _tags(self.data, body + 4, body + length):
            if c not in (PLACE_OBJECT2, PLACE_OBJECT3):
                continue
            fields = _place_fields(self.data, c, b, l)
            if fields['name'] in BOARD_ICONS:
                tags, new = self.bring(fields['character'])
                before += tags
                icons[fields['name']] = (fields['depth'], _placing(self.data, c, s, b, l, new))
        _, body, length = clip
        new, changed = self.new_id(), 0
        sprite = bytearray(struct.pack('<H', new) + data[body + 2:body + 4])
        for c, s, b, l in _tags(data, body + 4, body + length):
            fields = _place_fields(data, c, b, l) if c in (PLACE_OBJECT2, PLACE_OBJECT3) else {'name': None}
            depth, tag = icons.get(fields['name'], (None, data[s:b + l]))
            changed += depth is not None and depth == fields['depth']
            sprite += tag
        if changed != len(BOARD_ICONS):
            raise GfxError(f'The clip of the region {region} has {changed} pictures at the same depths.')
        return before + _tag(SPRITE, bytes(sprite)), new


def with_board_region(movie: bytes, region: int, like: int, at: tuple[float, float], art: bytes | None = None) -> bytes | None:
    """The quest board (QuestDistrictSelection.gfx) with one more Season 3 region, right after the last one; None when
    it has the region. The NA film stops at 36: the new area is the clip of the region `like` placed again at `at`
    (pixels); the name and level come from the text keys of the region's number, as for the others (root loop over
    s3StartDistrict .. + s3MaxDistrict). `art` is the NA's later board (SailingMapDialog.gfx), which has the boss image,
    the icon and the glow of the region; without it the region shows those of `like`."""
    data, compressed, first = _open(movie)
    if f'{BOARD_AREA}{region}'.encode() + b'\0' in data:
        return None
    top = list(_tags(data, first, len(data)))
    area_sprite, place = _named_place(data, top, f'{BOARD_AREA}{like}')
    label = f'{BOARD_FRAME}{like}'.encode() + b'\0'
    out, counted, framed = bytearray(data[:first]), 0, 0
    clip, boss = place['character'], b''
    brought = _Art(data, top, art) if art else None
    for k, (code, start, body, length) in enumerate(top):
        block = data[body:body + length]
        if code == DO_ACTION and block[:1] == b'\x88':
            pool = block[5:3 + struct.unpack_from('<H', block, 1)[0]].split(b'\0')
            if BOARD_COUNT.encode() in pool:
                index = pool.index(BOARD_COUNT.encode())
                name = bytes((8, index)) if index < 256 else b'\x09' + struct.pack('<H', index)
                head = b'\x96' + struct.pack('<H', len(name) + 5) + name + b'\x07'
                where = block.find(head)
                if where < 0 or block.count(head) != 1 or block[where + len(head) + 4:][:1] != b'\x3c':
                    raise GfxError(f'{BOARD_COUNT} is not declared once.')
                number = struct.unpack_from('<i', block, where + len(head))[0]
                block = block[:where + len(head)] + struct.pack('<i', number + 1) + block[where + len(head) + 4:]
                counted += 1
                out += _tag(code, block)
                continue
        inner = list(_tags(data, body + 4, body + length)) if code == SPRITE else []
        labels = [i for i, (c, _, b, l) in enumerate(inner) if c == FRAME_LABEL and data[b:b + l] == label]
        if k != area_sprite and not labels:
            out += data[start:body + length]
            continue
        if brought:  # each picture is defined right before the sprite that shows it
            if labels:
                tags, boss = brought.boss_place(region)
            else:
                tags, clip = brought.clip_with_icon(data, _defines(data, top)[place['character']], region)
            out += tags
        frames = struct.unpack_from('<H', data, body + 2)[0]
        shows = [i for i, tag in enumerate(inner) if tag[0] == SHOW_FRAME]
        # the area joins the first frame; the boss image gets a frame of its own (with no `art`, what `like`'s shows)
        goes_at = inner[shows[0]][1] if k == area_sprite else None
        after = next(i for i in shows if i > labels[0]) if labels else None
        sprite = bytearray(data[body:body + 4])
        for i, (c, s, b, l) in enumerate(inner):
            if s == goes_at:
                depths = {_place(data, x[2])['depth'] for x in inner if x[0] == PLACE_OBJECT2}
                sprite += _place_tag(max(depths) + 18, clip, _translate(*at), f'{BOARD_AREA}{region}')
            sprite += data[s:b + l]
            if i == after:
                sprite += _tag(FRAME_LABEL, f'{BOARD_FRAME}{region}'.encode() + b'\0', False) + boss + _tag(SHOW_FRAME, b'', False)
                frames, framed = frames + 1, framed + 1
        struct.pack_into('<H', sprite, 2, frames)
        out += _tag(SPRITE, bytes(sprite))
    if (counted, framed) != (1, 1):
        raise GfxError(f'The board film is another: {counted} region counts, {framed} boss images.')
    return _close(out, compressed)


class Reg(int):
    """A register operand of Push."""


class As2:
    """A small AVM1 assembler: pushes, the stack actions the grid code needs, a forward conditional jump and
    anonymous DefineFunction2 (no super, arguments or this; parameters in registers 1..n)."""
    GET_VARIABLE, SET_VARIABLE, GET_MEMBER, SET_MEMBER, CALL_FUNCTION = 0x1C, 0x1D, 0x4E, 0x4F, 0x3D
    POP, NOT, STRICT_EQUALS, IF, PUSH, DEFINE_FUNCTION2 = 0x17, 0x12, 0x66, 0x9D, 0x96, 0x8E
    RETURN, STORE_REGISTER = 0x3E, 0x87
    MULTIPLY, ADD2, CALL_METHOD, GET_URL = 0x0C, 0x47, 0x52, 0x83
    SUPPRESS = 0x2A  # SuppressSuper | SuppressArguments | SuppressThis (the 1.69 movie's own functions)
    PRELOAD_THIS = 0x29  # SuppressSuper | SuppressArguments | PreloadThis

    def __init__(self) -> None:
        self.code = bytearray()
        self.labels: dict[str, int] = {}
        self.jumps: list[tuple[int, str]] = []

    def op(self, code: int) -> 'As2':
        self.code.append(code)
        return self

    def push(self, *values) -> 'As2':
        body = b''
        for v in values:
            if isinstance(v, Reg):
                body += bytes((4, v))
            elif isinstance(v, bool):
                body += bytes((5, v))
            elif isinstance(v, int):
                body += b'\x07' + struct.pack('<i', v)
            elif isinstance(v, str):
                body += b'\x00' + v.encode('utf-8') + b'\0'
            elif v is None:  # undefined
                body += b'\x03'
            else:
                raise GfxError(f'Cannot push {v!r}.')
        self.code += bytes((self.PUSH,)) + struct.pack('<H', len(body)) + body
        return self

    def store(self, register: int) -> 'As2':
        """Copy the top of the stack into a register (the value stays on the stack)."""
        self.code += bytes((self.STORE_REGISTER,)) + b'\x01\x00' + bytes((register,))
        return self

    def path(self, *names: str) -> 'As2':
        """Push the value of names[0].names[1]...."""
        self.push(names[0]).op(self.GET_VARIABLE)
        for name in names[1:]:
            self.push(name).op(self.GET_MEMBER)
        return self

    def call(self, function: str, *args) -> 'As2':
        """function(*args) with pushed arguments, its result dropped."""
        return self.push(*reversed(args), len(args), function).op(self.CALL_FUNCTION).op(self.POP)

    def fscommand(self, command: str, argument: str) -> 'As2':
        body = f'FSCommand:{command}\0{argument}\0'.encode('latin-1')
        self.code += bytes((self.GET_URL,)) + struct.pack('<H', len(body)) + body
        return self

    def if_not(self, label: str) -> 'As2':
        """Jump forward to `label` when the top of the stack is false."""
        self.op(self.NOT).code += bytes((self.IF,)) + b'\x02\x00\x00\x00'
        self.jumps.append((len(self.code), label))
        return self

    def label(self, name: str) -> 'As2':
        self.labels[name] = len(self.code)
        return self

    def function(self, params: tuple[str, ...], body: 'As2', registers: int = 0, this: bool = False) -> 'As2':
        """Push an anonymous function whose parameters are registers 1..n (`registers` more after them); with
        `this`, register 1 is the object it is called on and the parameters come after it."""
        code, own = body.assemble(), int(this)
        head = b'\0' + struct.pack('<HBH', len(params), len(params) + 1 + own + registers, self.PRELOAD_THIS if this else self.SUPPRESS)
        head += b''.join(bytes((k,)) + p.encode('latin-1') + b'\0' for k, p in enumerate(params, 1 + own))
        head += struct.pack('<H', len(code))
        self.code += bytes((self.DEFINE_FUNCTION2,)) + struct.pack('<H', len(head)) + head + code
        return self

    def assemble(self) -> bytes:
        out = bytearray(self.code)
        for end, label in self.jumps:
            struct.pack_into('<h', out, end - 2, self.labels[label] - end)
        return bytes(out)


def grid_class_actions(label: str, index: int, donor: str, weapon: str, skill_movies: tuple[str, ...]) -> bytes:
    """AS2 that adds class `label` (BaseCharacter `index`) to the 1.69 grid once its frame code ran: the array
    entry; the texts the movie asks the client for (LocalizedText); the wiring of the first frame loop (OnChoose,
    the class number, the donor's rollover handlers, which read the button they run on); what the second loop
    does to a panel (hidden, addCharacterInfo), then the comment, which addCharacterInfo's switch leaves empty
    for a name it does not know, and the skill preview videos; and the rollover and summary functions wrapped so
    that the class gets its name and weapon, which their switches leave as the last class shown."""
    name_key = f'GameUI_Heroes_NewCharacterDialog_Type_{label}'
    comment_key = f'GameUI_Heroes_NewCharacterDialog_Type_Comment_{label}'
    weapon_key = f'Heroes_Item_Equip_Class_Name_{weapon}'
    a = As2()
    a.path('characterTypeArray').push(index, label).op(As2.SET_MEMBER)
    for key in (name_key, comment_key, weapon_key):
        a.call('LocalizedText', key, '')
    a.push('_hc_panel').path('baseMC', 'MC_SelectCharacter', f'MC_Button_{label}').op(As2.SET_VARIABLE)
    a.path('OnChoose').path('_hc_panel').push(2, 'applyButtonEventEx').op(As2.CALL_FUNCTION).op(As2.POP)
    a.path('_hc_panel').push('charactorType', index).op(As2.SET_MEMBER)
    for event in ('onRollOut', 'onRollOver'):
        a.path('_hc_panel').push(event).path('baseMC', 'MC_SelectCharacter', f'MC_Button_{donor}', event)
        a.op(As2.SET_MEMBER)
    a.push('_hc_video').path('baseMC', 'MC_Video', f'MC_{label}').op(As2.SET_VARIABLE)
    a.path('_hc_video').push('_visible', False).op(As2.SET_MEMBER)
    a.call('addCharacterInfo', label)
    a.path('_hc_video', 'Text_Comment').push('htmlText', comment_key).op(As2.GET_VARIABLE).op(As2.SET_MEMBER)
    # the intro video's path is kept in a text field over the video; onLoad hides it class by class, by name
    # (C4 MG1: "video/createcharacter/_eneu_" showed over the Miri's video)
    a.path('_hc_video', 'Text_CharacterPreviewUsm').push('_visible', False).op(As2.SET_MEMBER)
    for n, path in enumerate(skill_movies, 1):
        a.path('_hc_video', f'Text_SkillPreviewUsm{n}').push('text', path).op(As2.SET_MEMBER)
    for function, holder, title, kind in (('showRolloverPanel', 'MC_TopName', 'Title_Text', 'Summary_Text'),
                                          ('showCharacterSummary', 'MC_CharacterTitle', 'Text_Character', 'Text_Class')):
        original = f'_hc_{function}'
        a.push(original).path(function).op(As2.SET_VARIABLE)
        body = As2()
        body.push(Reg(3), Reg(2), Reg(1), 3, original).op(As2.CALL_FUNCTION).op(As2.POP)
        body.path('characterTypeArray').push(Reg(3)).op(As2.GET_MEMBER).push(label).op(As2.STRICT_EQUALS).if_not('end')
        body.path('baseMC', holder, title).push('text', name_key).op(As2.GET_VARIABLE).op(As2.SET_MEMBER)
        body.path('baseMC', holder, kind).push('text', weapon_key).op(As2.GET_VARIABLE).op(As2.SET_MEMBER)
        body.label('end')
        a.push(function).function(('posX', 'posY', 'charType'), body).op(As2.SET_VARIABLE)
    return a.assemble()


# The customization (scaleform/CreateCharacterDialog.gfx) sets the Height and Bust sliders of a class in four
# switches over the class number 0-10 (GetBodyShapeDefaultValue_Height/_Bust, BodyShapeCommon_loadBodyShapeDefault
# and loadDefaultValues, which also keeps the class in g_selectedCharacter); any other class gets the 97-103
# height of the classes of natural height 100 and no bust. The server scales the figure by height * 100 / the
# class's natural height (slot 414: Delia and Miri 92) and the client keeps the scale within the class's
# constants (Miri 0.865-0.945), so the Miri's height stayed at the top whatever the slider said (C4 MG1). The
# wrappers call the originals with the donor class in place of the class (the donor's ranges and defaults) and
# put the class back in g_selectedCharacter.
CLASS_SLIDER_FUNCTIONS = (('GetBodyShapeDefaultValue_Height', ('character',)),
                          ('GetBodyShapeDefaultValue_Bust', ('character',)),
                          ('BodyShapeCommon_loadBodyShapeDefault', ('character', 'height', 'bust')),
                          ('loadDefaultValues', ('character', 'isBodyShapeMode')))
SELECTED_CLASS = 'g_selectedCharacter'


def class_alias_actions(index: int, donor: int, functions=CLASS_SLIDER_FUNCTIONS) -> bytes:
    """AS2 wrapping each function(class, ...) so that class `index` runs as `donor`, its result returned and
    g_selectedCharacter left at `index`."""
    a = As2()
    for function, params in functions:
        original, saved = f'_hc_{function}', len(params) + 1
        body = As2()
        body.push(Reg(1)).store(saved).op(As2.POP)
        body.push(Reg(1), index).op(As2.STRICT_EQUALS).if_not('call')
        body.push(donor).store(1).op(As2.POP)
        body.label('call')
        body.push(*(Reg(k) for k in range(len(params), 0, -1)), len(params), original).op(As2.CALL_FUNCTION)
        body.push(Reg(saved), index).op(As2.STRICT_EQUALS).if_not('end')
        body.push(SELECTED_CLASS, index).op(As2.SET_VARIABLE)
        body.label('end')
        body.op(As2.RETURN)
        a.push(original).path(function).op(As2.SET_VARIABLE)
        a.push(function).function(params, body, registers=1).op(As2.SET_VARIABLE)
    return a.assemble()


# The wheel of stories of an NPC (scaleform/NPCTalkDialog.gfx) shows eight; the others are only dots on the ring. The
# 1.69 and the NA both go through them with four small arrows inside the ring (OnPrev/OnPrevPage towards the last
# story, OnNext/OnNextPage back) and with nothing else. The mouse wheel and a click on a dot are ours, over the same
# functions of the film.
STORY_WHEEL_ANCHOR = 'storyPanelMC'
GREATER, SUBTRACT, INCREMENT, INIT_OBJECT = 0x67, 0x0B, 0x50, 0x43


def story_wheel_actions() -> bytes:
    """AS2: a listener that turns the open wheel one story per notch (down = towards the last), and each story's dot
    bringing its story into the wheel, by the shortest way."""
    a = As2()
    turn = As2()
    turn.path('storyPanelMC', '_visible').if_not('end')  # the conversation is on the screen
    turn.path('storyPanelMC', 'Button_Close', '_visible').if_not('end')  # and its wheel is open
    turn.path('count').path('size').op(GREATER).if_not('end')
    turn.push(0, Reg(1)).op(GREATER).if_not('up')
    turn.call('OnPrev')
    turn.label('up')
    turn.push(Reg(1), 0).op(GREATER).if_not('end')
    turn.call('OnNext')
    turn.label('end')
    a.push('_hc_wheel', 0).op(INIT_OBJECT).op(As2.SET_VARIABLE)
    a.path('_hc_wheel').push('onMouseWheel').function(('delta',), turn).op(As2.SET_MEMBER)
    a.path('_hc_wheel').push(1).path('Mouse').push('addListener').op(As2.CALL_METHOD).op(As2.POP)

    go = As2()  # r1 the story
    go.path('count').path('size').op(GREATER).if_not('end')
    go.path('dest_offset').push(Reg(1)).op(GREATER).if_not('after')
    go.push(Reg(1), 1, 'SetDestinationOffset').op(As2.CALL_FUNCTION).op(As2.POP)
    go.label('after')
    go.push(Reg(1)).op(INCREMENT).path('size').op(SUBTRACT).store(1).path('dest_offset').op(GREATER).if_not('arrows')
    go.push(Reg(1), 1, 'SetDestinationOffset').op(As2.CALL_FUNCTION).op(As2.POP)
    go.label('arrows')
    go.call('ArrangeButton')
    go.label('end')
    a.push('_hc_GoStory').function(('story',), go).op(As2.SET_VARIABLE)
    click = As2()
    click.push(Reg(1), '_hc_story').op(As2.GET_MEMBER).push(1, '_hc_GoStory').op(As2.CALL_FUNCTION).op(As2.POP)

    add = As2()  # the film's AddStory, then the dot of the story it put last
    add.push(*(Reg(k) for k in range(5, 0, -1)), 5, '_hc_AddStory').op(As2.CALL_FUNCTION).op(As2.POP)
    add.path('storyLines').path('storyLines', 'length').push(1).op(SUBTRACT).store(6)
    add.op(As2.GET_MEMBER).push('dot').op(As2.GET_MEMBER).store(7).op(As2.POP)
    add.push(Reg(7), '_hc_story', Reg(6)).op(As2.SET_MEMBER)
    add.push(Reg(7), 'onRelease').function((), click, this=True).op(As2.SET_MEMBER)
    a.push('_hc_AddStory').path('AddStory').op(As2.SET_VARIABLE)
    a.push('AddStory').function(('name', 'desc', 'result', 'category', 'active'), add, registers=2).op(As2.SET_VARIABLE)
    return a.assemble()


def with_story_wheel(movie: bytes) -> bytes | None:
    return with_root_actions(movie, STORY_WHEEL_ANCHOR, story_wheel_actions())


# The chat (scaleform/ChatPanel_V2.gfx). `cc_chatdialog_toggle` (numpad +) hides and shows it in the 1.69 as in the NA;
# Enter only leaves the text. Here Enter with no text also hides it. Enter brings it back: with nothing focused the film
# asks the client for the input (OnEnterAtNullFocus), whose showInputArea(true) shows the panel. The chat of its own
# window (isInGameClient false) stays.
CHAT_ANCHOR = 'keyListenerFunction'


def chat_hide_actions() -> bytes:
    """AS2 wrapping sendChatMessage, which the film calls for Enter in the text and for nothing else."""
    body = As2()  # the text is read before the film's function, which clears it
    body.path('inputText', 'text', 'length').store(1).op(As2.POP)
    body.call('_hc_sendChatMessage')
    body.path('_global', 'isInGameClient').if_not('end')
    body.push(Reg(1), 0).op(As2.STRICT_EQUALS).if_not('end')
    body.path('panel').push('_visible', False).op(As2.SET_MEMBER)
    body.label('end')
    a = As2()
    a.push('_hc_sendChatMessage').path('sendChatMessage').op(As2.SET_VARIABLE)
    a.push('sendChatMessage').function((), body, registers=1).op(As2.SET_VARIABLE)
    return a.assemble()


def with_chat_hide(movie: bytes) -> bytes | None:
    return with_root_actions(movie, CHAT_ANCHOR, chat_hide_actions())


# The departure menu of the NA (SailingMenuDialog, opened by `cc_sailingmenu_ui`: client-native/src/sailing_menu.cpp)
# has a button of its own in the NA's start menu and in its bottom bar, beside the one of the quest list, which stays.
# In the start menu it heads the second column; the others of the column go one row down. The 1.69's background has
# eight rows, not the NA's nine, so the last of the column (the guild house) goes to the first free cell of the third.
# In the bar it comes after the friends' (the NA has the quick quest between them, which the 1.69 lacks). The button is
# the 1.69's Button_Quest, which is built as the NA's, with the NA's pictures (sailing_button_dds). The NA also marks
# the button when a battle has a bonus reward; that system is not in the 1.69 and the mark never shows there.
SAILING_BUTTON, SAILING_COMMAND = 'Button_SailingMenu', 'cc_sailingmenu_ui'
SAILING_TEXT = 'GameUI_Heroes_StartMenuPanel_V2_SailingMenu'
SAILING_IMAGE = 'SailingMenu_Button.dds'
SAILING_ATLAS_SIZE, SAILING_CELL = (128, 128), 46
SAILING_CELLS = {'menu': (0, 0), 'menu_off': (48, 0), 'bar': (0, 48), 'bar_over': (48, 48)}
# cell -> what it shows: (atlas of the NA's film, its rectangle there, where the NA's button has it). The bar's lit
# picture is one pixel lower: the 1.69's button lifts it when the mouse comes and puts it back while pressed.
SAILING_PICTURES = {'menu': (('menu', (979, 320, 1023, 362), (1, 4)),), 'menu_off': (('menu', (979, 276, 1023, 318), (1, 4)),),
                    'bar': (('bar', (747, 326, 778, 363), (8, 5)), ('bar', (966, 150, 1010, 192), (1, 3))),
                    'bar_over': (('bar', (747, 326, 778, 363), (8, 6)), ('bar', (0, 198, 44, 240), (1, 2)))}
MENU_CELL, MENU_COLUMN, MENU_ROWS = (148, 47), (334, 37), 8  # as InitButtonLine of the NA's film
BAR_NEIGHBOUR, BAR_FONT = 'Button_Community', '$NormalFont'
EXPORT_ASSETS, IMPORT_ASSETS2, EDIT_TEXT = 56, 71, 37


def sailing_button_dds(menu_atlas: bytes, bar_atlas: bytes) -> bytes:
    """The pictures of the departure button, from the atlases of the NA's StartMenuPanel_V2 and BottomPanel_V2 films
    (`_I1.dds`), as the SAILING_CELLS of a DXT5 atlas."""
    from PIL import Image
    atlases = {'menu': Image.open(io.BytesIO(menu_atlas)).convert('RGBA'), 'bar': Image.open(io.BytesIO(bar_atlas)).convert('RGBA')}
    out = Image.new('RGBA', SAILING_ATLAS_SIZE, (0, 0, 0, 0))
    for cell, pictures in SAILING_PICTURES.items():
        image = Image.new('RGBA', (SAILING_CELL, SAILING_CELL), (0, 0, 0, 0))
        for atlas, rect, at in pictures:
            image.alpha_composite(atlases[atlas].crop(rect), at)
        out.paste(image, SAILING_CELLS[cell])
    raw = io.BytesIO()
    out.save(raw, 'DDS', pixel_format='DXT5')
    return raw.getvalue()


class _Bits:
    """The bit fields of a SWF record."""

    def __init__(self) -> None:
        self.bits = ''

    def u(self, value: int, count: int) -> '_Bits':
        self.bits += format(value & (1 << count) - 1, f'0{count}b')
        return self

    def group(self, head: int, *values: int) -> '_Bits':
        """`head` bits with the width of the signed values, then the values."""
        width = max(max(v.bit_length() for v in values) + 1, 2)
        self.u(width, head)
        for v in values:
            self.u(v, width)
        return self

    def done(self) -> bytes:
        bits = self.bits + '0' * (-len(self.bits) % 8)
        return bytes(int(bits[k:k + 8], 2) for k in range(0, len(bits), 8))


def _picture_shape(shape: int, picture: int, side: int) -> bytes:
    """A DefineShape: a square of `side` pixels at the origin filled with the sub-image `picture` at its size."""
    edge = side * 20
    fill = _Bits().u(1, 1).group(5, 20 << 16, 20 << 16).u(0, 1).group(5, 0, 0).done()
    path = _Bits().u(0b000101, 6).group(5, edge, edge).u(1, 1)  # move to the corner, fill 1
    for vertical, delta in ((0, -edge), (1, -edge), (0, edge), (1, edge)):
        width = delta.bit_length() + 1
        path.u(0b11, 2).u(width - 2, 4).u(0, 1).u(vertical, 1).u(delta, width)
    path.u(0, 6)
    return _tag(2, struct.pack('<H', shape) + _Bits().group(5, 0, edge, 0, edge).done() + b'\x01\x43' + struct.pack('<H', picture)
                + fill + b'\x00\x10' + path.done(), False)


def _depth(data: bytes, code: int, body: int) -> int | None:
    """The depth a tag places a character at."""
    return struct.unpack_from('<H', data, body + {PLACE_OBJECT2: 1, PLACE_OBJECT3: 2}[code])[0] \
        if code in (PLACE_OBJECT2, PLACE_OBJECT3) else None


def _exports(data: bytes, top: list) -> dict[str, int]:
    out = {}
    for code, _, body, _ in top:
        if code == EXPORT_ASSETS:
            at = body + 2
            for _ in range(struct.unpack_from('<H', data, body)[0]):
                end = data.index(b'\0', at + 2)
                out[data[at + 2:end].decode('latin-1')] = struct.unpack_from('<H', data, at)[0]
                at = end + 1
    return out


def _export(names: dict[str, int]) -> bytes:
    return _tag(EXPORT_ASSETS, struct.pack('<H', len(names)) + b''.join(
        struct.pack('<H', i) + n.encode('latin-1') + b'\0' for n, i in names.items()), False)


def _label_shapes(data: bytes, top: list, sprite: int) -> dict[str, int]:
    """Frame label -> the first shape the sprite places from it on (up to the next label)."""
    defines = _defines(data, top)
    _, body, length = defines[sprite]
    out, label = {}, ''
    for c, _, b, l in _tags(data, body + 4, body + length):
        if c == FRAME_LABEL:
            label = data[b:b + l].split(b'\0')[0].decode('latin-1')
        elif c == PLACE_OBJECT2 and data[b] & PLACE_HAS_CHARACTER:
            character = struct.unpack_from('<H', data, b + 3)[0]
            if defines[character][0] in SHAPES:
                out.setdefault(label, character)
    return out


def _sprite_like(data: bytes, top: list, sprite: int, new: int, swap: dict[int, int]) -> bytes:
    """A copy of a sprite as `new`, placing swap[character] for each character of `swap`."""
    _, body, length = _defines(data, top)[sprite]
    out, seen = bytearray(struct.pack('<H', new) + data[body + 2:body + 4]), set()
    for c, s, b, l in _tags(data, body + 4, body + length):
        tag = bytearray(data[s:b + l])
        if c == PLACE_OBJECT2 and data[b] & PLACE_HAS_CHARACTER:
            character = struct.unpack_from('<H', data, b + 3)[0]
            if character in swap:
                struct.pack_into('<H', tag, b - s + 3, swap[character])
                seen.add(character)
        out += tag
    if seen != set(swap):
        raise GfxError(f'Sprite {sprite} is not built as expected.')
    return _tag(SPRITE, bytes(out))


def _sailing_pictures(first: int, image_file: str, cells: tuple[str, ...]) -> tuple[bytes, dict[str, int]]:
    """The tags of the button's pictures, ids from `first` on, and the shape of each cell."""
    name = image_file.encode('latin-1')
    out = _tag(EXTERNAL_IMAGE, struct.pack('<HHHHH', first, 0, 14, *SAILING_ATLAS_SIZE) + b'\0' + bytes((len(name),)) + name, False)
    shapes = {}
    for k, cell in enumerate(cells):
        x, y = SAILING_CELLS[cell]
        picture, shapes[cell] = first + 1 + 2 * k, first + 2 + 2 * k
        out += _tag(SUB_IMAGE, struct.pack('<6H', picture, first, x, y, x + SAILING_CELL, y + SAILING_CELL), False)
        out += _picture_shape(shapes[cell], picture, SAILING_CELL)
    return out, shapes


def _sailing_command() -> 'As2':
    """ToggleSailingMenu as in the NA's films, among the functions of the buttons."""
    a = As2().call('LocalizedText', SAILING_TEXT, '')
    body = As2().push(Reg(1), 1, 'OnRelease').op(As2.CALL_FUNCTION).if_not('end').fscommand('ConCommand', SAILING_COMMAND).label('end')
    a.push('ToggleSailingMenu').function((), body, this=True).op(As2.SET_VARIABLE)
    return a.path('ButtonFuncTable').push(SAILING_BUTTON).path('ToggleSailingMenu').op(As2.SET_MEMBER)


def _sailing_events(a: 'As2', *button: str) -> 'As2':
    for event, function in (('_onPressFunc', 'OnPress'), ('onRRelease', 'OnRRelease')):
        a.path(*button).push(event).path(function).op(As2.SET_MEMBER)
    return a


def with_sailing_menu_button(movie: bytes, image_file: str = SAILING_IMAGE) -> bytes | None:
    """The 1.69 start menu (StartMenuPanel_V2.gfx) with the departure button; None when it has it."""
    data, compressed, first = _open(movie)
    if SAILING_COMMAND.encode() + b'\0' in data:
        return None
    top = list(_tags(data, first, len(data)))
    menu, donor = _named_place(data, top, 'Button_Quest')
    exports, defines = _exports(data, top), _defines(data, top)
    base = max(defines) + 1
    pictures, shapes = _sailing_pictures(base, image_file, ('menu', 'menu_off'))
    icon, button = base + 5, base + 6
    old_icon = exports['Quest']  # also the picture that follows the mouse to the bar, by the button's name
    added = pictures + _sprite_like(data, top, old_icon, icon, {_label_shapes(data, top, old_icon)['']: shapes['menu']})
    added += _sprite_like(data, top, donor['character'], button, {
        old_icon: icon, _label_shapes(data, top, donor['character'])['Disable']: shapes['menu_off']})
    added += _export({'SailingMenu': icon})
    _, _, body, length = top[menu]
    inner = list(_tags(data, body + 4, body + length))
    places = {p['name']: p for p in (_place(data, b) for c, _, b, _ in inner if c == PLACE_OBJECT2) if p['name']}
    (x, y), (wide, high) = MENU_COLUMN, MENU_CELL
    cells = {name: _matrix_offset(p['matrix']) for name, p in places.items()
             if name.startswith('Button_') and p['matrix'][0] < 0x40}  # those of the grid are only moved

    def at(column: int, row: int) -> list[str]:  # some of the 1.69 are two pixels to the left
        return [n for n, (px, py) in cells.items() if abs(px - (x + column * wide)) <= 2 and py == y + row * high]
    column = [at(0, row) for row in range(MENU_ROWS)]
    free = next((row for row in range(MENU_ROWS) if not at(1, row)), None)
    if any(len(names) != 1 for names in column) or free is None:
        raise GfxError('The buttons of the start menu are not where they were.')
    moved = {names[0]: _translate(cells[names[0]][0], y + (row + 1) * high) for row, names in enumerate(column[:-1])}
    moved[column[-1][0]] = _translate(x + wide, y + free * high)
    taken = {_depth(data, c, b) for c, _, b, _ in inner}
    depth = next(d for d in range(places['Button_Delete']['depth'] - 1, 0, -1) if d not in taken)
    sprite, placed = bytearray(data[body:body + 4]), False
    for c, s, b, l in inner:
        if c == SHOW_FRAME and not placed:
            sprite += _place_tag(depth, button, _translate(x, y), SAILING_BUTTON)
            placed = True
        name = _place(data, b)['name'] if c == PLACE_OBJECT2 else None
        if name in moved:
            sprite += _place_tag(places[name]['depth'], places[name]['character'], moved[name], name)
        else:
            sprite += data[s:b + l]
    out = bytearray(data[:first])
    for k, (c, s, b, l) in enumerate(top):
        out += added + _tag(SPRITE, bytes(sprite)) if k == menu else data[s:b + l]
    # The film wires its buttons in Init, from a list with their captions in a second one: this one after them.
    path = ('MC_AllMenu', SAILING_BUTTON)
    code = _sailing_command().push('_sm_Init').path('Init').op(As2.SET_VARIABLE)
    wire = _sailing_events(As2().call('_sm_Init'), *path)
    wire.path(SAILING_TEXT).push(None).path('ToggleSailingMenu').path(*path).push(4, 'applyButtonEventEx2')
    wire.op(As2.CALL_FUNCTION).op(As2.POP).path(*path).push(1, 'SetHotKey').op(As2.CALL_FUNCTION).op(As2.POP)
    wire.path(*path, 'MC_Icon_Selected').push('_visible', SAILING_BUTTON, 1).path('BottomPanel').push('IsDisplay')
    wire.op(As2.CALL_METHOD).op(As2.SET_MEMBER)
    wire.path(*path).push(1).path('DefaultButton').push('push').op(As2.CALL_METHOD).op(As2.POP)
    code.push('Init').function((), wire).op(As2.SET_VARIABLE)
    return with_root_actions(_close(out, compressed), 'DefaultButton', code.assemble())


def _matrix_offset(matrix: bytes) -> tuple[float, float]:
    """Where a MATRIX without scale or rotation moves to, in pixels."""
    bits = ''.join(format(b, '08b') for b in matrix)
    width = int(bits[2:7], 2)
    x, y = (int(bits[7 + k * width:7 + (k + 1) * width] or '0', 2) for k in (0, 1))
    return tuple((v - (1 << width) if width and v >> (width - 1) else v) / 20 for v in (x, y))


def with_sailing_bar_button(movie: bytes, image_file: str = SAILING_IMAGE) -> bytes | None:
    """The 1.69 bottom bar (BottomPanel_V2.gfx) with the departure button and, as in the NA's bar, its name over it
    while the mouse is there; None when it has it."""
    data, compressed, first = _open(movie)
    if SAILING_COMMAND.encode() + b'\0' in data:
        return None
    top = list(_tags(data, first, len(data)))
    defines, donor = _defines(data, top), _exports(data, top)['Button_Quest']
    base = max(defines) + 1
    pictures, shapes = _sailing_pictures(base, image_file, ('bar', 'bar_over'))
    button, text, tip = base + 5, base + 6, base + 7
    old = _label_shapes(data, top, donor)
    added = pictures + _sprite_like(data, top, donor, button, {old['Normal']: shapes['bar'], old['Over']: shapes['bar_over']})
    added += _export({SAILING_BUTTON: button})
    # the NA's text of the name: 11 points, white, with a shadow around it
    html = f'<p align="left"><font face="{BAR_FONT}" size="11" color="#ffffff" letterSpacing="0.000000" kerning="1"></font></p>'
    added += _tag(EDIT_TEXT, struct.pack('<H', text) + _Bits().group(5, -40, 2163, -40, 326).done() + b'\x8d\x33'
                  + struct.pack('<HH', _font(data, top, BAR_FONT), 220) + b'\xff' * 4 + b'\0' + struct.pack('<HHHh', 0, 0, 0, 40)
                  + b'\0' + html.encode() + b'\0', False)
    shadow = struct.pack('<BB4Biiii', 1, 0, 0, 0, 0, 255, 3 << 16, 3 << 16, 0xC90F, 0) + b'\x00\x02\x23'
    added += _tag(SPRITE, struct.pack('<HH', tip, 1) + _tag(PLACE_OBJECT3, bytes((
        PLACE_HAS_CHARACTER | PLACE_HAS_MATRIX | PLACE_HAS_NAME, 1)) + struct.pack('<HH', 1, text) + _translate(2, 2) + b't_Str\0' + shadow, False)
        + _tag(SHOW_FRAME, b'', False) + _tag(END, b'', False))
    root = [k for k, (c, _, _, _) in enumerate(top) if c in (PLACE_OBJECT2, PLACE_OBJECT3)]
    places = {p['name']: p for p in (_place(data, top[k][2]) for k in root if top[k][0] == PLACE_OBJECT2)}
    taken = {_depth(data, top[k][0], top[k][2]) for k in root}
    depth = next(d for d in range(places['MC_Guid_Over']['depth'] - 1, 0, -1) if d not in taken)
    added += _place_tag(depth, button, _translate(0, 0), SAILING_BUTTON)
    added += _place_tag(max(taken) + 1, tip, _translate(0, 0), 'MC_TitleTooltip')
    out = bytearray(data[:first])
    for k, (c, s, b, l) in enumerate(top):
        out += (added if k == root[0] else b'') + data[s:b + l]
    # Init has run: the row of icons is in BaseVerticalSlot[0], in the order of its list, each at its place
    a = _sailing_command()
    code = data[top[_bar_code(data, top)][2]:]
    names = _bar_order(code)
    index, me = names.index(BAR_NEIGHBOUR) + 1, (SAILING_BUTTON,)
    a.push('_sm_row').path('BaseVerticalSlot').push(0).op(As2.GET_MEMBER).op(As2.SET_VARIABLE)
    a.path(*me).push(0, index, 3).path('_sm_row').push('splice').op(As2.CALL_METHOD).op(As2.POP)
    for k in range(index, len(names) + 1):
        a.path('_sm_row').push(k).op(As2.GET_MEMBER).push('_x').path('IconWidth').push(k).op(As2.MULTIPLY).op(As2.SET_MEMBER)
    a.path('DisplayIcon').push(SAILING_BUTTON).path(*me).op(As2.SET_MEMBER)
    _sailing_events(a, *me).path('ToggleSailingMenu').path(*me).push(2, 'applyButtonEventEx').op(As2.CALL_FUNCTION).op(As2.POP)
    a.path(*me).push(1, 'SetHotKey').op(As2.CALL_FUNCTION).op(As2.POP)
    title = ('MC_TitleTooltip',)
    a.path(*title).push('_visible', False).op(As2.SET_MEMBER)
    over = As2().push(0).path('BaseUI').push('getNextHighestDepth').op(As2.CALL_METHOD).push(1).path(*title).push('swapDepths')
    over.op(As2.CALL_METHOD).op(As2.POP)
    for axis, step in (('_x', 8), ('_y', -8)):
        over.path(*title).push(axis, Reg(1), axis).op(As2.GET_MEMBER).push(step).op(As2.ADD2).op(As2.SET_MEMBER)
    over.path(*title).push('_visible', True).op(As2.SET_MEMBER)
    over.path(*title, 't_Str').push('text').path(SAILING_TEXT).op(As2.SET_MEMBER)
    leave = As2().path(*title).push('_visible', False).op(As2.SET_MEMBER)
    wire = As2().push(Reg(1), '_onRollOverFunc').function((), over, this=True).op(As2.SET_MEMBER)
    wire.push(Reg(1), '_onRollOutFunc').function((), leave).op(As2.SET_MEMBER)
    a.push('_sm_Title').function(('mc',), wire).op(As2.SET_VARIABLE)
    a.path(*me).push(1, '_sm_Title').op(As2.CALL_FUNCTION).op(As2.POP)
    # an icon taken off the bar and brought back from the start menu is a new clip
    a.push('_sm_AddButton').path('AddButton').op(As2.SET_VARIABLE)
    add = As2().push(Reg(1), 1, '_sm_AddButton').op(As2.CALL_FUNCTION).op(As2.POP)
    add.push(Reg(1), SAILING_BUTTON).op(As2.STRICT_EQUALS).if_not('end').path('DragIcon').push(1, '_sm_Title')
    add.op(As2.CALL_FUNCTION).op(As2.POP).label('end')
    a.push('AddButton').function(('elementName',), add).op(As2.SET_VARIABLE)
    return with_root_actions(_close(out, compressed), 'DisplayIcon', a.assemble())


def _font(data: bytes, top: list, name: str) -> int:
    """The id of a font the film imports."""
    for code, _, body, length in top:
        if code == IMPORT_ASSETS2:
            at = data.index(b'\0', body) + 3
            for _ in range(struct.unpack_from('<H', data, at)[0]):
                end = data.index(b'\0', at + 4)
                if data[at + 4:end] == name.encode():
                    return struct.unpack_from('<H', data, at + 2)[0]
                at = end - 1
    raise GfxError(f'The film does not import {name}.')


def _bar_code(data: bytes, top: list) -> int:
    """The root action block of the bar, the one that names DisplayIcon."""
    found = [k for k, (c, _, b, l) in enumerate(top) if c == DO_ACTION and b'DisplayIcon\0' in data[b:b + l]]
    if len(found) != 1:
        raise GfxError('The bottom bar has not one action block.')
    return found[0]


def _bar_order(code: bytes) -> list[str]:
    """The icons of the bar in their order: the array Init builds, its last pushed first."""
    pool = code[5:3 + struct.unpack_from('<H', code, 1)[0]].split(b'\0')
    if code[:1] != b'\x88':
        raise GfxError('The action block does not start with its constant pool.')

    def pushed(name: bytes) -> bytes:
        index = pool.index(name)
        operand = bytes((8, index)) if index < 256 else b'\x09' + struct.pack('<H', index)
        return b'\x96' + struct.pack('<H', len(operand)) + operand + b'\x1c'
    buttons = {pushed(name): name.decode() for name in pool if name.startswith(b'Button_')}
    at, names = code.find(pushed(b'Button_RandomBox') + pushed(b'Button_Event')), []
    while at >= 0:
        size = next((n for n in (6, 7) if code[at:at + n] in buttons), 0)
        if not size:
            break
        names.append(buttons[code[at:at + size]])
        at += size
    if len(names) < 2 or names[-1] != 'Button_All' or BAR_NEIGHBOUR not in names:
        raise GfxError('The list of icons of the bottom bar is not where it was.')
    return names[::-1]
