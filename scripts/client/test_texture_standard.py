"""texture_standard.py: imported textures become DXT1/DXT5 within the side limit (synthetic VTF 7.2 files)."""
import hashlib
import json
import math
import struct
import tempfile
import unittest
from pathlib import Path

import texture_standard as t

BGRA, BGR, DXT1, DXT5 = 12, 3, 13, 15


def vtf(fmt: int, width: int, height: int, pixel, mips: bool = True, flags: int = 0x2040, minor: int = 2,
        frames: int = 1, low: bool = True) -> bytes:
    """`pixel(x, y, level)` -> (r, g, b, a); levels smallest first, a 16x16 DXT1 thumbnail of zeros."""
    count = max(width, height).bit_length() if mips else 1
    header = bytearray(80 if minor >= 2 else 64)
    struct.pack_into('<4sIII', header, 0, b'VTF\0', 7, minor, len(header))
    struct.pack_into('<HHIH', header, 16, width, height, flags, frames)
    struct.pack_into('<fiBiBB', header, 48, 1.0, fmt, count, DXT1 if low else -1, 16 if low else 0, 16 if low else 0)
    if minor >= 2:
        struct.pack_into('<H', header, 63, 1)
    body = bytearray(bytes(128) if low else b'')
    for level in reversed(range(count)):
        w, h = max(1, width >> level), max(1, height >> level)
        for y in range(h):
            for x in range(w):
                r, g, b, a = pixel(x, y, level)
                body += bytes((b, g, r, a)) if fmt == BGRA else bytes((b, g, r))
    return bytes(header) + bytes(body)


def decode_dxt1(blocks: bytes, width: int, height: int) -> list[tuple[int, int, int]]:
    def colour(word):
        r, g, b = (word >> 11) & 31, (word >> 5) & 63, word & 31
        return ((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2))
    out = [(0, 0, 0)] * (width * height)
    for n in range(len(blocks) // 8):
        c0, c1, bits = struct.unpack_from('<HHI', blocks, n * 8)
        a, b = colour(c0), colour(c1)
        palette = [a, b, tuple((2 * p + q) / 3 for p, q in zip(a, b)), tuple((p + 2 * q) / 3 for p, q in zip(a, b))]
        if c0 <= c1:
            palette[2:] = [tuple((p + q) / 2 for p, q in zip(a, b)), (0, 0, 0)]
        bx, by = (n % (width // 4)) * 4, (n // (width // 4)) * 4
        for i in range(16):
            out[(by + i // 4) * width + bx + i % 4] = palette[(bits >> (2 * i)) & 3]
    return out


def psnr(blocks: bytes, width: int, height: int, pixel) -> float:
    shown = decode_dxt1(blocks, width, height)
    error = sum((s - p) ** 2 for y in range(height) for x in range(width)
                for s, p in zip(shown[y * width + x], pixel(x, y, 0)[:3])) / (width * height * 3)
    return 99.0 if error == 0 else 10 * math.log10(255 * 255 / error)


class StandardizeTest(unittest.TestCase):
    def test_alpha_decides_between_dxt5_and_dxt1(self):
        translucent = vtf(BGRA, 32, 16, lambda x, y, level: (200, 100, 50, 255 if x < 8 else 40))
        out = t.standardize(translucent)
        info = t.describe(out)
        self.assertEqual((info['format'], info['width'], info['height'], info['mips']), (DXT5, 32, 16, 6))
        self.assertEqual(info['flags'], 0x2000)  # only the NOCOMPRESS hint leaves
        sizes = [max(1, (max(1, 32 >> n) + 3) // 4) * max(1, (max(1, 16 >> n) + 3) // 4) * 16 for n in range(6)]
        self.assertEqual(len(out), 80 + 128 + sum(sizes))
        self.assertEqual(out[80:208], translucent[80:208])  # the thumbnail stays
        self.assertIs(t.standardize(out), out)  # idempotent
        opaque = t.standardize(vtf(BGRA, 32, 16, lambda x, y, level: (200, 100, 50, 255)))
        self.assertEqual(t.describe(opaque)['format'], DXT1)
        self.assertEqual(t.describe(t.standardize(vtf(BGR, 16, 16, lambda x, y, level: (1, 2, 3, 255), flags=0)))['format'], DXT1)

    def test_a_flat_colour_is_kept_and_every_level_is_compressed(self):
        # Each level has its own colour (the file's own mipmaps are kept, not a new chain).
        out = t.standardize(vtf(BGRA, 8, 8, lambda x, y, level: (255, 0, 8 * level, 128)))
        self.assertEqual(t.describe(out)['mips'], 4)
        body = out[80 + 128:]
        for n, level in enumerate((3, 2, 1)):  # 1x1, 2x2 and 4x4: one padded block each
            alpha, colour = body[n * 16:n * 16 + 8], body[n * 16 + 8:n * 16 + 16]
            self.assertEqual((alpha[0], alpha[1], alpha[2:]), (128, 128, bytes(6)))
            c0, c1, bits = struct.unpack('<HHI', colour)
            self.assertEqual((c0, c1, bits), ((31 << 11) | (8 * level >> 3), (31 << 11) | (8 * level >> 3), 0))
        self.assertEqual(len(body), 3 * 16 + 4 * 16)

    def test_gradients_and_two_channel_detail_survive(self):
        ramp = lambda x, y, level: (x * 4, 255 - x * 4, 128, 255)  # noqa: E731
        out = t.standardize(vtf(BGRA, 64, 64, ramp, mips=False, flags=0x2340))
        self.assertEqual((t.describe(out)['format'], t.describe(out)['mips'], t.describe(out)['flags']), (DXT1, 1, 0x2300))
        self.assertGreater(psnr(out[80 + 128:], 64, 64, ramp), 38)
        # A normal map: red and green vary independently inside a block (a per-channel box would lose it).
        wave = lambda x, y, level: (128 + int(60 * math.sin(x / 3)), 128 + int(60 * math.cos(y / 2.5)), 230, 255)  # noqa: E731
        out = t.standardize(vtf(BGRA, 64, 64, wave, mips=False))
        self.assertGreater(psnr(out[80 + 128:], 64, 64, wave), 28)

    def test_levels_above_the_limit_are_dropped(self):
        source = vtf(BGRA, 64, 128, lambda x, y, level: (10 * level, 0, 0, 255))
        out = t.standardize(source, max_side=32)
        info = t.describe(out)
        self.assertEqual((info['width'], info['height'], info['mips']), (16, 32, 6))
        # The top level left is the file's own third level (red 20).
        self.assertEqual(struct.unpack_from('<H', out, len(out) - 8)[0] >> 11, 20 >> 3)
        # Without mipmaps the only level is scaled.
        single = t.standardize(vtf(BGRA, 64, 128, lambda x, y, level: (80, 0, 0, 255), mips=False), max_side=32)
        self.assertEqual([t.describe(single)[k] for k in ('width', 'height', 'mips')], [16, 32, 1])
        # A compressed texture loses its top levels without being encoded again.
        compressed = t.standardize(source)
        capped = t.standardize(compressed, max_side=32)
        self.assertEqual(t.describe(capped)['width'], 16)
        self.assertEqual(capped[80:], compressed[80:80 + len(capped) - 80])
        self.assertIs(t.standardize(out, max_side=32), out)

    def test_what_is_not_handled_stays_as_it_is(self):
        pixel = lambda x, y, level: (1, 2, 3, 4)  # noqa: E731
        for data in (b'not a texture', vtf(BGRA, 8, 8, pixel, flags=0x4000), vtf(BGRA, 8, 8, pixel, frames=2),
                     bytes(4) + vtf(BGRA, 8, 8, pixel)[4:], vtf(6, 8, 8, pixel)):
            self.assertIs(t.standardize(data), data)
        newer = bytearray(vtf(BGRA, 8, 8, pixel))
        struct.pack_into('<I', newer, 8, 4)  # VTF 7.4 has a resource table
        newer = bytes(newer)
        self.assertIsNone(t.describe(newer))
        self.assertIs(t.standardize(newer), newer)
        with self.assertRaisesRegex(t.TextureError, 'size'):
            t.standardize(vtf(BGRA, 8, 8, pixel)[:-4])
        older = t.standardize(vtf(BGRA, 8, 8, pixel, minor=1))  # 64-byte header
        self.assertEqual((len(older), t.describe(older)['format']), (64 + 128 + 7 * 16, DXT5))


class TreeTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name) / 'classes/miri'
        (self.root / 'materials/models').mkdir(parents=True)
        self.raw = vtf(BGRA, 16, 16, lambda x, y, level: (9, 9, 9, 255))
        self.done = t.standardize(vtf(BGRA, 16, 16, lambda x, y, level: (1, 1, 1, 9)))
        (self.root / 'materials/models/a.vtf').write_bytes(self.raw)
        (self.root / 'materials/models/b.vtf').write_bytes(self.done)
        (self.root / 'materials/models/a.vmt').write_bytes(b'"VertexLitGeneric" {}')
        records = [{'path': f'materials/models/{name}', 'sha256': hashlib.sha256(data).hexdigest(), 'bytes': len(data),
                    'converted': False}
                   for name, data in (('a.vtf', self.raw), ('b.vtf', self.done), ('a.vmt', b'"VertexLitGeneric" {}'))]
        (self.root / 'class-assets.json').write_text(json.dumps({'format_version': 1, 'files': records}), encoding='utf-8')

    def test_the_tree_and_its_manifest_follow_the_standard(self):
        plan = t.standardize_tree(self.root)
        self.assertEqual((plan['mode'], plan['textures'], plan['changed'], plan['bytes_before']), ('dry-run', 2, 1, len(self.raw)))
        self.assertEqual((self.root / 'materials/models/a.vtf').read_bytes(), self.raw)
        plan = t.standardize_tree(self.root, apply=True)
        written = (self.root / 'materials/models/a.vtf').read_bytes()
        self.assertEqual((plan['changed'], plan['bytes_after'], t.describe(written)['format']), (1, len(written), DXT1))
        files = {f['path']: f for f in json.loads((self.root / 'class-assets.json').read_text(encoding='utf-8'))['files']}
        self.assertEqual(files['materials/models/a.vtf'], {'path': 'materials/models/a.vtf', 'bytes': len(written),
                                                          'sha256': hashlib.sha256(written).hexdigest(), 'converted': True})
        self.assertFalse(files['materials/models/b.vtf']['converted'])
        again = t.standardize_tree(self.root, apply=True)
        self.assertEqual((again['changed'], again['not_compressed']), (0, []))
        # What the standard does not handle is listed, so an import can be checked.
        cube = vtf(BGRA, 8, 8, lambda x, y, level: (1, 2, 3, 4), flags=0x4000)
        (self.root / 'materials/models/b.vtf').write_bytes(cube)
        self.assertEqual(t.standardize_tree(self.root)['not_compressed'], ['materials/models/b.vtf'])

    def test_a_tree_needs_its_manifest_and_its_files(self):
        with self.assertRaisesRegex(t.TextureError, 'manifest'):
            t.standardize_tree(self.root / 'materials')
        (self.root / 'materials/models/b.vtf').unlink()
        with self.assertRaisesRegex(t.TextureError, 'Missing'):
            t.standardize_tree(self.root)


if __name__ == '__main__':
    unittest.main()
