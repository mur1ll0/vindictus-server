#!/usr/bin/env python3
"""Our C++ (<dll>-native/) on the DLLs of a client copy: client.dll, server.dll and engine.dll, the last step of the three
chains of a stage layer, and stdshader_dx9.dll (the PBS shaders of the NA) and datacache.dll (models of version 45), the only step
of theirs, in every layer with the materials and models that need them (build_client_version.shared_native_steps).

Linking needs the C++ compiler and the generated source of the 1.69 DLL (docs/client-source.md), which the
container that builds the versions does not have. So `--pack` links it on the development machine, over the DLL the
chain gives, and keeps what changes in .cache/private-assets/native/ (a private input of the recipe: the section
carries pieces of the original DLL): <dll>.<sha16 of the input>.json.gz and, for the way back,
<dll>.undo.<sha16 of the result>.json.gz. `patch` writes the first over the same DLL; `undo` gives back the DLL of
before, so the other steps never see the added section.

  patch_native.py --client-copy .cache/play-client --pack      link again, over it and over the distributed DLLs
  patch_native.py --client-copy .cache/play-client [--apply]
"""
from __future__ import annotations
import argparse
import base64
import gzip
import hashlib
import json
import os
import sys
from pathlib import Path

from prepare_lab_client import PreparationError, reject_original  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
PACKED = ROOT / '.cache/private-assets/native'
STAGE_DLLS = ('client.dll', 'server.dll', 'engine.dll')
SHARED_DLLS = ('stdshader_dx9.dll', 'datacache.dll')  # Patched straight over the original.
DLLS = STAGE_DLLS + SHARED_DLLS
GAP = 16  # Equal bytes that do not split a run.


class NativePatchError(ValueError):
    pass


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def runs(before: bytes, after: bytes) -> list[tuple[int, bytes]]:
    """What to write over `before`, cut or extended to the size of `after`."""
    out: list[tuple[int, int]] = []
    same = min(len(before), len(after))
    for page in range(0, same, 4096):
        if before[page:page + 4096] == after[page:page + 4096]:
            continue
        for i in range(page, min(page + 4096, same)):
            if before[i] != after[i]:
                if out and i - out[-1][1] <= GAP:
                    out[-1] = (out[-1][0], i + 1)
                else:
                    out.append((i, i + 1))
    if len(after) > same:
        out.append((same, len(after)))
    return [(a, after[a:b]) for a, b in out]


def _record(dll: str, before: bytes, after: bytes) -> bytes:
    record = {'format_version': 1, 'dll': dll, 'before_sha256': digest(before), 'after_sha256': digest(after), 'size': len(after),
              'runs': [[at, base64.b64encode(data).decode('ascii')] for at, data in runs(before, after)]}
    return gzip.compress(json.dumps(record).encode('ascii'), mtime=0)


def pack(dll: str, before: bytes, after: bytes, packed: Path = PACKED) -> Path:
    """The step and its way back. The way back of an older code stays, for the copies and versions that have it."""
    packed.mkdir(parents=True, exist_ok=True)
    (packed / f'{dll}.undo.{digest(after)[:16]}.json.gz').write_bytes(_record(dll, after, before))
    path = packed / f'{dll}.{digest(before)[:16]}.json.gz'
    path.write_bytes(_record(dll, before, after))
    return path


def written(path: Path, dll: str, before: bytes) -> bytes:
    if not path.is_file():
        raise NativePatchError(f'{path.name} is missing: run patch_native.py --pack on the development machine.')
    record = json.loads(gzip.decompress(path.read_bytes()))
    if record.get('format_version') != 1 or record['dll'] != dll or record['before_sha256'] != digest(before):
        raise NativePatchError(f'{path.name} is not of this {dll}')
    out = bytearray(before[:record['size']].ljust(record['size'], b'\0'))
    for at, text in record['runs']:
        data = base64.b64decode(text, validate=True)
        if not 0 <= at <= len(out) - len(data):
            raise NativePatchError(f'{path.name} writes outside the DLL')
        out[at:at + len(data)] = data
    if digest(bytes(out)) != record['after_sha256']:
        raise NativePatchError(f'{path.name} does not give the DLL it was made from')
    return bytes(out)


def has_native(data: bytes) -> bool:
    pe = int.from_bytes(data[60:64], 'little')
    count, optional = int.from_bytes(data[pe + 6:pe + 8], 'little'), int.from_bytes(data[pe + 20:pe + 22], 'little')
    last = pe + 24 + optional + 40 * (count - 1)
    return data[last:last + 8] == b'.hsrc'.ljust(8, b'\0')


def without(dll: str, data: bytes, packed: Path = PACKED) -> bytes:
    """The DLL of before this step (`data` itself when it has none of our code)."""
    return written(packed / f'{dll}.undo.{digest(data)[:16]}.json.gz', dll, data) if has_native(data) else data


def _write(path: Path, data: bytes) -> None:
    partial = path.with_name(path.name + '.partial')
    partial.write_bytes(data)
    os.replace(partial, path)


def undo(client_copy: Path, packed: Path = PACKED, dlls: tuple[str, ...] = DLLS) -> None:
    for dll in dlls:
        path = client_copy / 'bin' / dll
        data = path.read_bytes()
        before = without(dll, data, packed)
        if before is not data:
            _write(path, before)


def patch(client_copy: Path, dll: str, apply: bool = False, packed: Path = PACKED) -> dict:
    path = reject_original(client_copy / 'bin' / dll)
    data = path.read_bytes()
    before = without(dll, data, packed)
    after = written(packed / f'{dll}.{digest(before)[:16]}.json.gz', dll, before)
    if apply and after != data:
        _write(path, after)
    return {'mode': 'apply' if apply else 'dry-run', 'dll': str(path), 'before_sha256': digest(data), 'after_sha256': digest(after),
            'already_patched': after == data}


def link(dll: str, before: bytes) -> bytes:
    """Our C++ linked over `before`; each module of the generated source needs a process of its own."""
    import subprocess
    import tempfile
    with tempfile.TemporaryDirectory(prefix='native-pack-') as tmp:
        source, out = Path(tmp) / 'in.dll', Path(tmp) / 'out.dll'
        source.write_bytes(before)
        command = [sys.executable, str(ROOT / 'scripts/reverse/client_source/native.py'), '--module', Path(dll).stem,
                   '--in', str(source), '--out', str(out)]
        run = subprocess.run(command, capture_output=True, text=True, timeout=300)
        if run.returncode:
            raise NativePatchError(run.stderr.strip()[-500:])
        return out.read_bytes()


def chain_dlls(lab: Path) -> dict[str, bytes]:
    """The DLLs of the distributed stage layer before this step: its patches over the class layer below, which the
    laboratory copy keeps as backups (its own client.dll has other steps before them)."""
    import shutil
    import tempfile
    import build_client_version as recipe
    below = recipe.DLL_RESULTS[3]
    sources = {'client.dll': f"client.dll.{below['client.dll']}.pre-districts.bak", 'server.dll': f"server.dll.{below['server.dll']}.pre-npc.bak",
               'engine.dll': f"engine.dll.{below['engine.dll']}.pre-hunksize.bak"}
    with tempfile.TemporaryDirectory(prefix='native-chain-', dir=ROOT / '.cache') as tmp:
        (Path(tmp) / 'bin').mkdir()
        for name, source in sources.items():
            shutil.copyfile(lab / 'bin' / source, Path(tmp) / 'bin' / name)
        recipe.stage_dll_patches(Path(tmp))
        return {dll: (Path(tmp) / 'bin' / dll).read_bytes() for dll in STAGE_DLLS}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--client-copy', type=Path, required=True)
    parser.add_argument('--pack', action='store_true')
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    try:
        out = []
        chain = chain_dlls(args.client_copy) if args.pack else {}
        for dll in DLLS:
            if args.pack:
                own = without(dll, (args.client_copy / 'bin' / dll).read_bytes())
                for before in {own, chain.get(dll, own)}:
                    after = link(dll, before)
                    out.append({'packed': pack(dll, before, after).name, 'after_sha256': digest(after)})
            out.append(patch(args.client_copy, dll, args.apply))
        print(json.dumps(out, indent=1))
    except (NativePatchError, PreparationError, OSError) as error:
        print(json.dumps({'patched': False, 'error': str(error)}))
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
