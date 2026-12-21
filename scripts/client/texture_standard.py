"""The texture standard of imported assets: block-compressed (DXT1/DXT5) and no side above MAX_SIDE.

    py -3.13 scripts/client/texture_standard.py --tree .cache/private-assets/classes/miri [--apply]

The 1.69 client is a 32-bit process (4 GB of address space with the LAA executable) and its own textures
are DXT1/DXT5 of at most 1024 pixels a side. The NA client is 64-bit and ships many textures uncompressed:
the Miri's import brought 277 BGRA8888 files (3.1 GB), 211 of them of 2048 pixels a side, 21 to 42 MB each
once loaded; with them the game went from 1.0-1.2 GB to 2.0 GB of private memory at the character list and
to 3.3 GB after a few minutes of town windows, and a map load failed with "Global memory allocation
failure" (docs/history/session-log.md, 21/12/2026). A DXT5 copy takes a quarter of that and a DXT1 an eighth.

`standardize` rewrites one VTF: an uncompressed colour texture (RGBA8888, ABGR8888, RGB888, BGR888,
ARGB8888, BGRA8888, BGRX8888; one frame, one face, VTF 7.0-7.2) becomes DXT5 when its top level has any
alpha below 255 and DXT1 otherwise. Every mipmap level of the file is compressed as it is (the NA's own
levels, not a new chain) by the encoder below (numpy; endpoints on each block's principal axis, so normal
maps keep their detail), the low-resolution thumbnail and the header stay, and of the flags only the
tool hint NOCOMPRESS (0x40) leaves. Levels above `max_side` are dropped (a texture without mipmaps is
scaled). Anything else (already compressed within the limit, cube maps, animated textures, other formats)
is returned as it is, so the function is idempotent. stage_na_class.py and stage_na_content.py call it for
every .vtf they stage; the command line applies it to a tree staged before the standard and updates the
`sha256`/`bytes` of its manifest (class-assets.json or content-assets.json), which the client packs key on.
"""
from __future__ import annotations
import argparse
import hashlib
import json
import struct
import sys
from pathlib import Path

MAX_SIDE = 2048
DXT1, DXT3, DXT5 = 13, 14, 15
# VTF image format -> (bytes per pixel, Pillow mode, raw mode, has alpha)
UNCOMPRESSED = {
    0: (4, 'RGBA', 'RGBA', True), 1: (4, 'RGBA', 'ABGR', True), 2: (3, 'RGB', 'RGB', False),
    3: (3, 'RGB', 'BGR', False), 11: (4, 'RGBA', 'ARGB', True), 12: (4, 'RGBA', 'BGRA', True),
    16: (4, 'RGB', 'BGRX', False),
}
BLOCK = {DXT1: 8, DXT3: 16, DXT5: 16}
FLAG_NOCOMPRESS, FLAG_ENVMAP = 0x40, 0x4000
MANIFESTS = ('class-assets.json', 'content-assets.json')


class TextureError(ValueError):
    pass


def _dxt_size(width: int, height: int, fmt: int) -> int:
    return max(1, (width + 3) // 4) * max(1, (height + 3) // 4) * BLOCK[fmt]


def describe(data: bytes) -> dict | None:
    """Header fields of a VTF this module can rewrite (7.0-7.2: no resource table), or None."""
    if len(data) < 64 or data[:4] != b'VTF\0':
        return None
    major, minor, header = struct.unpack_from('<III', data, 4)
    if major != 7 or minor > 2 or header not in (64, 80) or len(data) < header:
        return None
    width, height, flags, frames = struct.unpack_from('<HHIH', data, 16)
    fmt, mips, low_fmt, low_w, low_h = struct.unpack_from('<iBiBB', data, 52)
    depth = struct.unpack_from('<H', data, 63)[0] if minor >= 2 else 1
    low = _dxt_size(low_w, low_h, low_fmt) if low_fmt in BLOCK and low_w and low_h else 0
    if low_fmt not in BLOCK and low_fmt != -1 and low_w and low_h:
        return None
    return {'header': header, 'width': width, 'height': height, 'flags': flags, 'frames': frames, 'format': fmt,
            'mips': mips, 'depth': depth, 'low': low}


def _levels(info: dict) -> list[tuple[int, int]]:
    """(width, height) of each stored level, smallest first."""
    return [(max(1, info['width'] >> n), max(1, info['height'] >> n)) for n in reversed(range(info['mips']))]


def _numpy():
    try:
        import numpy
    except ImportError as error:  # only the staging tools need it (py -3.13 -m pip install --user numpy)
        raise TextureError('texture_standard needs numpy to compress textures.') from error
    return numpy


def _colour_blocks(np, pixels):
    """DXT colour blocks of `pixels` (blocks, 16, 3) float32: endpoints on each block's principal axis
    (range fit), one least-squares refinement, the better of the two kept. Returns (blocks, 8) uint8."""
    count = pixels.shape[0]
    mean = pixels.mean(axis=1, keepdims=True)
    centred = pixels - mean
    cov = np.einsum('nij,nik->njk', centred, centred)
    # Power iteration from the row of the channel that varies most: never orthogonal to the principal axis
    # (a fixed start such as (1, 1, 1) is, for a block whose red rises as its green falls).
    axis = cov[np.arange(count), np.einsum('njj->nj', cov).argmax(axis=1)]
    for _ in range(8):
        axis = np.einsum('njk,nk->nj', cov, axis)
        axis /= np.maximum(np.linalg.norm(axis, axis=1, keepdims=True), 1e-12)
    along = np.einsum('nij,nj->ni', centred, axis)
    high = mean[:, 0] + axis * along.max(axis=1, keepdims=True)
    low = mean[:, 0] + axis * along.min(axis=1, keepdims=True)

    def quantize(colour):
        colour = np.clip(colour, 0, 255)
        r = np.rint(colour[:, 0] * (31 / 255)).astype(np.uint16)
        g = np.rint(colour[:, 1] * (63 / 255)).astype(np.uint16)
        b = np.rint(colour[:, 2] * (31 / 255)).astype(np.uint16)
        return (r << 11) | (g << 5) | b

    def expand(packed):
        r, g, b = (packed >> 11) & 31, (packed >> 5) & 63, packed & 31
        return np.stack(((r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)), axis=1).astype(np.float32)

    def fit(first, second):
        """Endpoints as 565 words (first > second: the four-colour mode), each pixel's step 0..3 from
        `second` to `first`, and the block's squared error."""
        c0, c1 = quantize(first), quantize(second)
        c0, c1 = np.maximum(c0, c1), np.minimum(c0, c1)
        e0, e1 = expand(c0), expand(c1)
        span = e0 - e1
        length = np.maximum((span * span).sum(axis=1, keepdims=True), 1e-12)
        steps = np.clip(np.rint(np.einsum('nij,nj->ni', pixels - e1[:, None], span) / length * 3), 0, 3)
        steps[c0 == c1] = 3  # equal endpoints select the three-colour mode: only its first colour is safe
        shown = e1[:, None] + span[:, None] * (steps[:, :, None] / 3)
        return c0, c1, steps, ((shown - pixels) ** 2).sum(axis=(1, 2))

    c0, c1, steps, error = fit(high, low)
    weight = steps / 3
    aa, bb, ab = (weight * weight).sum(axis=1), ((1 - weight) ** 2).sum(axis=1), (weight * (1 - weight)).sum(axis=1)
    ax = np.einsum('ni,nij->nj', weight, pixels)
    bx = np.einsum('ni,nij->nj', 1 - weight, pixels)
    det = aa * bb - ab * ab
    solvable = np.abs(det) > 1e-6
    safe = np.where(solvable, det, 1)[:, None]
    refined = fit((ax * bb[:, None] - bx * ab[:, None]) / safe, (bx * aa[:, None] - ax * ab[:, None]) / safe)
    better = solvable & (refined[3] < error)
    c0, c1 = np.where(better, refined[0], c0), np.where(better, refined[1], c1)
    steps = np.where(better[:, None], refined[2], steps).astype(np.uint32)
    # step from c1 towards c0 -> DXT index: 3 -> 0 (c0), 0 -> 1 (c1), 2 -> 2, 1 -> 3
    index = np.array([1, 3, 2, 0], np.uint32)[steps]
    bits = (index << (2 * np.arange(16, dtype=np.uint32))).sum(axis=1, dtype=np.uint32)
    out = np.empty((count, 8), np.uint8)
    out[:, 0:2] = c0.astype('<u2').view(np.uint8).reshape(count, 2)
    out[:, 2:4] = c1.astype('<u2').view(np.uint8).reshape(count, 2)
    out[:, 4:8] = bits.astype('<u4').view(np.uint8).reshape(count, 4)
    return out


def _alpha_blocks(np, alpha):
    """DXT5 alpha blocks of `alpha` (blocks, 16) float32 in the eight-level mode. Returns (blocks, 8) uint8."""
    count = alpha.shape[0]
    a0, a1 = alpha.max(axis=1), alpha.min(axis=1)
    span = np.maximum(a0 - a1, 1e-12)[:, None]
    steps = np.clip(np.rint((alpha - a1[:, None]) / span * 7), 0, 7).astype(np.uint64)
    steps[a0 == a1] = 7  # equal endpoints select the six-level mode: index 0 is still a0
    # step from a1 towards a0 -> index: 7 -> 0 (a0), 0 -> 1 (a1), 6..1 -> 2..7
    index = np.array([1, 7, 6, 5, 4, 3, 2, 0], np.uint64)[steps]
    bits = (index << (3 * np.arange(16, dtype=np.uint64))).sum(axis=1, dtype=np.uint64)
    out = np.empty((count, 8), np.uint8)
    out[:, 0] = a0.astype(np.uint8)
    out[:, 1] = a1.astype(np.uint8)
    out[:, 2:8] = bits.astype('<u8').view(np.uint8).reshape(count, 8)[:, :6]
    return out


def _compress(image, fmt: int) -> bytes:
    """One level as DXT1 or DXT5 blocks; a side below 4 is padded by repeating its pixels."""
    from PIL import Image
    np = _numpy()
    padded = (max(4, image.width), max(4, image.height))
    if padded != image.size:
        image = image.resize(padded, Image.NEAREST)
    width, height = image.size
    data = np.asarray(image.convert('RGBA'), np.uint8)
    blocks = data.reshape(height // 4, 4, width // 4, 4, 4).transpose(0, 2, 1, 3, 4).reshape(-1, 16, 4)
    parts = []
    for start in range(0, blocks.shape[0], 1 << 15):  # bounded working memory
        chunk = blocks[start:start + (1 << 15)].astype(np.float32)
        colour = _colour_blocks(np, chunk[:, :, :3])
        parts.append(np.concatenate((_alpha_blocks(np, chunk[:, :, 3]), colour), axis=1) if fmt == DXT5 else colour)
    return np.concatenate(parts).tobytes()


def standardize(data: bytes, max_side: int = MAX_SIDE) -> bytes:
    """The VTF in the standard (module docstring); the same object when it already is or is not handled."""
    info = describe(data)
    if info is None or info['frames'] != 1 or info['depth'] != 1 or info['flags'] & FLAG_ENVMAP or not info['mips']:
        return data
    width, height, fmt = info['width'], info['height'], info['format']
    if width & (width - 1) or height & (height - 1) or not width or not height:
        return data
    levels = _levels(info)
    start = info['header'] + info['low']
    over = sum(1 for w, h in levels if max(w, h) > max_side)
    if fmt in BLOCK:
        sizes = [_dxt_size(w, h, fmt) for w, h in levels]
        if start + sum(sizes) != len(data):
            raise TextureError('The VTF size does not match its header.')
        if not over or over >= len(levels):
            return data  # within the limit, or a single level that would need decoding
        keep = len(levels) - over
        return _header(data, info, levels[keep - 1], keep, fmt) + data[info['header']:start + sum(sizes[:keep])]
    if fmt not in UNCOMPRESSED:
        return data
    from PIL import Image
    pixel, mode, raw, has_alpha = UNCOMPRESSED[fmt]
    sizes = [w * h * pixel for w, h in levels]
    if start + sum(sizes) != len(data):
        raise TextureError('The VTF size does not match its header.')
    images, offset = [], start
    for (w, h), size in zip(levels, sizes):
        images.append(Image.frombytes(mode, (w, h), data[offset:offset + size], 'raw', raw))
        offset += size
    if over >= len(images):  # no level within the limit: scale the top one
        top = images[-1]
        scale = max(top.size) // max_side
        images = [top.resize((max(1, top.width // scale), max(1, top.height // scale)), Image.BOX)]
    elif over:
        images = images[:len(images) - over]
    target = DXT5 if has_alpha and images[-1].getchannel('A').getextrema()[0] < 255 else DXT1
    body = b''.join(_compress(image, target) for image in images)
    return _header(data, info, images[-1].size, len(images), target) + data[info['header']:start] + body


def _header(data: bytes, info: dict, size: tuple[int, int], mips: int, fmt: int) -> bytes:
    header = bytearray(data[:info['header']])
    struct.pack_into('<HHI', header, 16, size[0], size[1], info['flags'] & ~FLAG_NOCOMPRESS)
    struct.pack_into('<iB', header, 52, fmt, mips)
    return bytes(header)


def standardize_tree(root: Path, apply: bool = False, max_side: int = MAX_SIDE) -> dict:
    """Every .vtf listed by the staged folder's manifest; with `apply`, the files and the manifest are rewritten."""
    manifest = next((root / name for name in MANIFESTS if (root / name).is_file()), None)
    if manifest is None:
        raise TextureError(f'{root} has no staged asset manifest ({", ".join(MANIFESTS)}).')
    document = json.loads(manifest.read_text(encoding='utf-8'))
    changed, before, after, textures, left = [], 0, 0, 0, []
    for key, folder in (('files', ''), ('replace', 'replace/')):  # a content's replacements live under replace/
        for record in document.get(key, []):
            path = str(record.get('path', ''))
            if not path.lower().endswith('.vtf'):
                continue
            file = (root / (folder + path)).resolve()
            if not file.is_relative_to(root.resolve()) or not file.is_file():
                raise TextureError(f'Missing staged texture {path}.')
            textures += 1
            data = file.read_bytes()
            try:
                standard = standardize(data, max_side)
            except TextureError as error:
                raise TextureError(f'{path}: {error}') from error
            if standard is data:
                info = describe(data)
                if info is None or info['format'] not in BLOCK:
                    left.append(path)  # not handled (cube map, animated, other format): still uncompressed
                continue
            changed.append(path)
            before += len(data)
            after += len(standard)
            if apply:
                file.write_bytes(standard)
                record.update({'sha256': hashlib.sha256(standard).hexdigest(), 'bytes': len(standard)})
                if key == 'files':
                    record['converted'] = True
    if apply and changed:
        manifest.write_bytes(json.dumps(document, indent=1).encode('utf-8'))
    return {'mode': 'apply' if apply else 'dry-run', 'tree': str(root), 'manifest': manifest.name, 'textures': textures,
            'changed': len(changed), 'bytes_before': before, 'bytes_after': after, 'max_side': max_side,
            'not_compressed': sorted(left)}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--tree', type=Path, required=True, action='append',
                        help='staged class or content folder (.cache/private-assets/classes/<name>, .../content/<slug>)')
    parser.add_argument('--max-side', type=int, default=MAX_SIDE, choices=(512, 1024, 2048, 4096))
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    try:
        print(json.dumps([standardize_tree(tree, args.apply, args.max_side) for tree in args.tree]))
    except (TextureError, OSError) as error:
        print(json.dumps({'error': str(error)}))
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
