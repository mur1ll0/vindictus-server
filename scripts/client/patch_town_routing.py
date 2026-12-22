"""Add a town travel command to a COPY of client.dll: `cc_enter_berbe_from_colhen` (BB-2).

A town of the 1.69 is data (its block of scripts/section_data2.txt) plus a way in. The way to Malina:
the console command `cc_enter_morvan_from_colhen` (callback 0x3852f010) posts the event
`EnterMorvanFromColhen`; the transition state then calls "set the current town" (0x382c1740) with the
name "morvan" (0x3852ef80: `push 1; push "morvan"; call 0x382c1740; mov eax, 0x11; ret`) and hands over to
the common town state, which loads the map the town's data block names. Nothing else on that path knows
which town it is. The NA client has the same shape with `EnterBerbeFromColhen`.

The patch reuses the Malina transition for another town name:
  - a `.htwn` section holds the town name, the command name, a ConCommand object, a pointer variable
    (the town asked for, null = Malina) and four stubs;
  - the new command's callback stores its town name in the variable and jumps to the Malina callback;
  - the Malina command's callback field (already relocated) points at a stub that clears the variable first,
    so a pending name never leaks into a trip to Malina;
  - the call of the transition state goes through a stub that, when the variable is set, replaces the name
    argument on the stack, clears the variable and continues into 0x382c1740;
  - the static initializer that registers `cc_enter_morvan_from_colhen` calls `atexit` through a stub that
    first constructs the new ConCommand (the same constructor and arguments, 0x3891fb40);
  - the town gets a region code: 0x388a2bc0 fills two maps, name -> code (0x38fbe420) and code -> name
    (0x38fbe43c), with colhen 0, field1 1, rochest 2, morvan 3. Its last insert goes through a stub that adds
    the new town to both (berbe 4, the next free code), so the region the client reports and the town it
    enters at login have a name.
  - the ship board picks its region lists by the current town's code (0x3826e0b0: town code, season, count
    out): it knows 0 (Colhen), 2 (Rocheste) and 3 (Malina), and any other code falls into a tail that returns
    Colhen's Season 2 list for every season, so in Berbhe the board had no region to click (operator report,
    21/12/2026). The function's entry goes through a stub that gives the new town Colhen's lists.
The return trip is the Malina one (`cc_enter_colhen_from_morvan`): the town state is the same.

Every absolute address written is added to the relocation directory, which moves into the new section
(as patch_class_routing.py does). Runs at the end of the client.dll chain (after patch_quest_districts.py).
Dry-run by default; the input is kept next to the DLL.
"""
from __future__ import annotations
import argparse
import json
import os
import struct
import sys
from pathlib import Path

from patch_class_table import Image, align, digest  # noqa: E402
from prepare_lab_client import PreparationError, reject_original  # noqa: E402

SECTION = b'.htwn\0\0\0'
SET_TOWN = 0x382C1740         # set the current town (name, flag)
TOWN_CALL = 0x3852EF87        # its call in the Malina transition state
MORVAN_CALLBACK = 0x3852F010  # cc_enter_morvan_from_colhen: posts EnterMorvanFromColhen
CALLBACK_FIELD = 0x38AA602A   # `push 0x3852f010` of the command's registration (relocated dword)
CONSTRUCTOR = 0x3891FB40      # ConCommand(name, callback, help, flags, completion), this in ecx
ATEXIT_CALL = 0x38AA6042      # `call atexit` that ends the registration
ATEXIT = 0x38A28576
HELP = 0x38AE996A             # the empty help string of the Malina command
MORVAN = 0x38B45998           # "morvan"
OBJECT_SIZE = 0x24            # a ConCommand (0x38e5e3a0 to 0x38e5e3c4)
REGION_CALL = 0x388A2CA0      # the last insert of the region maps (code -> name of morvan)
INSERT_NAME = 0x388A2A40      # name -> code map insert (pair pointer), this in ecx, callee pops
INSERT_CODE = 0x388A2AB0      # code -> name map insert
NAME_MAP = 0x38FBE420
CODE_MAP = 0x38FBE43C
BOARD_LISTS = 0x3826E0B0      # the ship board's region lists: (town code, season, count out)
BOARD_ENTRY = bytes.fromhex('8b44240485c07542')  # mov eax, [esp+4]; test eax, eax; jne BOARD_OTHER
BOARD_COLHEN = 0x3826E0B8     # the Colhen branch, right after the entry
BOARD_OTHER = 0x3826E0FA      # the other towns
# town name, its travel command from Colhen and its region code
TOWNS = (('berbe', 'cc_enter_berbe_from_colhen', 4),)


class Layout:
    """The section body being built: bytes and the offsets of its absolute pointers (relocations)."""

    def __init__(self, va: int):
        self.va, self.body, self.pointers = va, bytearray(), []

    def here(self) -> int:
        return self.va + len(self.body)

    def raw(self, data: bytes) -> int:
        at = self.here()
        self.body += data
        return at

    def pointer(self, value: int) -> None:
        self.pointers.append(len(self.body))
        self.body += struct.pack('<I', value)

    def to(self, opcode: bytes, target: int) -> None:
        self.body += opcode + struct.pack('<i', target - (self.here() + len(opcode) + 4))

    def pad(self, unit: int = 16) -> None:
        self.body += b'\xcc' * (align(len(self.body), unit) - len(self.body))


def rel(opcode: bytes, at: int, target: int) -> bytes:
    return opcode + struct.pack('<i', target - (at + len(opcode) + 4))


def build(base_va: int, towns: tuple[tuple[str, str, int], ...] = TOWNS) -> tuple[Layout, list, dict]:
    """The section at `base_va` and the edits (va, old bytes, new bytes) that route through it."""
    layout = Layout(base_va)
    names = [(layout.raw(town.encode('ascii') + b'\0'), layout.raw(command.encode('ascii') + b'\0'))
             for town, command, _ in towns]
    layout.pad(4)
    variable = layout.raw(bytes(4))
    objects = [layout.raw(bytes(OBJECT_SIZE)) for _ in towns]
    layout.pad()
    # the transition state's call: the asked town instead of "morvan", once
    town_stub = layout.raw(b'\xa1')            # mov eax, [variable]
    layout.pointer(variable)
    layout.raw(b'\x85\xc0\x74\x0e')            # test eax, eax; jz +14
    layout.raw(b'\x89\x44\x24\x04')            # mov [esp+4], eax
    layout.raw(b'\xc7\x05')                    # mov dword [variable], 0
    layout.pointer(variable)
    layout.raw(bytes(4))
    layout.to(b'\xe9', SET_TOWN)
    layout.pad()
    morvan_stub = layout.raw(b'\xc7\x05')      # mov dword [variable], 0
    layout.pointer(variable)
    layout.raw(bytes(4))
    layout.to(b'\xe9', MORVAN_CALLBACK)
    layout.pad()
    callbacks = []
    for town_va, _ in names:
        callbacks.append(layout.raw(b'\xc7\x05'))  # mov dword [variable], town name
        layout.pointer(variable)
        layout.pointer(town_va)
        layout.to(b'\xe9', MORVAN_CALLBACK)
        layout.pad()
    init_stub = layout.here()
    for (_, command_va), callback, obj in zip(names, callbacks, objects):
        layout.raw(b'\x6a\x00\x6a\x00\x68')    # push 0; push 0; push help
        layout.pointer(HELP)
        layout.raw(b'\x68')                    # push callback
        layout.pointer(callback)
        layout.raw(b'\x68')                    # push name
        layout.pointer(command_va)
        layout.raw(b'\xb9')                    # mov ecx, object
        layout.pointer(obj)
        layout.to(b'\xe8', CONSTRUCTOR)
    layout.to(b'\xe9', ATEXIT)                 # the registration's own atexit, same stack
    layout.pad()
    # the region maps: the original insert, then each new town in both maps, reusing the caller's pair buffer
    region_stub = layout.raw(b'\xff\x74\x24\x04')  # push dword [esp+4]
    layout.to(b'\xe8', INSERT_CODE)                # ecx is still the code -> name map
    for (town_va, _), (_, _, code) in zip(names, towns):
        layout.raw(b'\x8b\x44\x24\x04\xc7\x00')   # mov eax, [esp+4]; mov dword [eax], name
        layout.pointer(town_va)
        layout.raw(b'\xc7\x40\x04' + struct.pack('<I', code) + b'\x50\xb9')  # mov dword [eax+4], code; push eax; mov ecx,
        layout.pointer(NAME_MAP)
        layout.to(b'\xe8', INSERT_NAME)
        layout.raw(b'\x8b\x44\x24\x04\xc7\x00' + struct.pack('<I', code) + b'\xc7\x40\x04')  # pair = (code, name)
        layout.pointer(town_va)
        layout.raw(b'\x50\xb9')                    # push eax; mov ecx,
        layout.pointer(CODE_MAP)
        layout.to(b'\xe8', INSERT_CODE)
    layout.raw(b'\xc2\x04\x00')                    # ret 4
    layout.pad()
    # the ship board's lists: a new town's code reads as Colhen's (0), then the function's own first test
    board_stub = layout.raw(b'\x8b\x44\x24\x04')    # mov eax, [esp+4]
    for _, _, code in towns:
        if not 0 < code < 0x80:
            raise PreparationError(f'The region code {code} does not fit the board stub.')
        layout.raw(b'\x83\xf8' + bytes([code]) + b'\x75\x06\x33\xc0\x89\x44\x24\x04')  # cmp eax, code; jne +6; xor eax, eax; mov [esp+4], eax
    layout.raw(b'\x85\xc0')                        # test eax, eax
    layout.to(b'\x0f\x85', BOARD_OTHER)
    layout.to(b'\xe9', BOARD_COLHEN)
    layout.pad()
    edits = [(TOWN_CALL, rel(b'\xe8', TOWN_CALL, SET_TOWN), rel(b'\xe8', TOWN_CALL, town_stub)),
             (CALLBACK_FIELD, struct.pack('<I', MORVAN_CALLBACK), struct.pack('<I', morvan_stub)),
             (ATEXIT_CALL, rel(b'\xe8', ATEXIT_CALL, ATEXIT), rel(b'\xe8', ATEXIT_CALL, init_stub)),
             (REGION_CALL, rel(b'\xe8', REGION_CALL, INSERT_CODE), rel(b'\xe8', REGION_CALL, region_stub)),
             (BOARD_LISTS, BOARD_ENTRY, rel(b'\xe9', BOARD_LISTS, board_stub) + b'\x90' * 3)]
    report = {'variable': hex(variable), 'town_stub': hex(town_stub), 'morvan_stub': hex(morvan_stub),
              'init_stub': hex(init_stub), 'region_stub': hex(region_stub), 'board_stub': hex(board_stub),
              'commands': {command: hex(cb) for (_, command, _), cb in zip(towns, callbacks)},
              'regions': {town: code for town, _, code in towns}}
    return layout, edits, report


def plan(data: bytes, towns: tuple[tuple[str, str, int], ...] = TOWNS) -> tuple[bytes, dict, bool]:
    image = Image(data)
    section = next((s for s in image.sections() if s[0] == SECTION), None)
    if section is not None:
        _, edits, report = build(image.base + section[2], towns)
        for va, _, new in edits:
            o = image.offset(va)
            if bytes(image.data[o:o + len(new)]) != new:
                raise PreparationError('The .htwn section exists but a routed site differs; restore the backup.')
        return data, {'already': True, **report}, True
    if image.table + 40 * (image.count + 1) > min(s[4] for s in image.sections()):
        raise PreparationError('No room for another section header.')
    last = max(image.sections(), key=lambda s: s[2])
    rva = align(last[2] + max(last[1], last[3]), image.section_align)
    layout, edits, report = build(image.base + rva, towns)
    for va, old, _ in edits:
        o = image.offset(va)
        if bytes(image.data[o:o + len(old)]) != old:
            raise PreparationError(f'Unexpected bytes at {va:#x}; nothing is patched.')
    for va, text in ((MORVAN, b'morvan\0'), (HELP, b'\0')):
        o = image.offset(va)
        if bytes(image.data[o:o + len(text)]) != text:
            raise PreparationError(f'Unexpected string at {va:#x}; nothing is patched.')
    # Relocation directory: the current one, then a block per 4 KiB page of the new pointers.
    reloc_rva, reloc_size = image.directory(5)
    start = image.offset(image.base + reloc_rva)
    old_relocs = bytes(image.data[start:start + reloc_size])
    reloc_at = len(layout.body)
    pages: dict[int, list[int]] = {}
    for p in layout.pointers:
        pages.setdefault((rva + p) & ~0xFFF, []).append((rva + p) & 0xFFF)
    blocks = b''
    for page, offsets in sorted(pages.items()):
        entries = [0x3000 | o for o in sorted(offsets)] + ([0] if len(offsets) % 2 else [])
        blocks += struct.pack('<II', page, 8 + 2 * len(entries)) + b''.join(struct.pack('<H', e) for e in entries)
    body = bytes(layout.body) + old_relocs + blocks
    raw = align(len(image.data), image.file_align)
    image.data += b'\0' * (raw - len(image.data)) + body + b'\0' * (align(len(body), image.file_align) - len(body))
    struct.pack_into('<8sIIIIIIHHI', image.data, image.table + 40 * image.count, SECTION, len(body), rva,
                     align(len(body), image.file_align), raw, 0, 0, 0, 0, 0xE0000020)  # code, read, execute, write
    image.count += 1
    struct.pack_into('<H', image.data, image.pe + 6, image.count)
    struct.pack_into('<I', image.data, image.opt + 56, align(rva + len(body), image.section_align))
    struct.pack_into('<I', image.data, image.opt + 64, 0)
    image.set_directory(5, rva + reloc_at, len(old_relocs) + len(blocks))
    for va, _, new in edits:
        o = image.offset(va)
        image.data[o:o + len(new)] = new
    return bytes(image.data), {'section': hex(image.base + rva), 'pointers': len(layout.pointers), **report}, False


def patch(client_copy: Path, apply: bool = False) -> dict:
    dll = reject_original(client_copy / 'bin' / 'client.dll')
    data = dll.read_bytes()
    patched, report, already = plan(data)
    backup = dll.with_name(f'client.dll.{digest(data)[:16]}.pre-towns.bak')
    result = {'mode': 'apply' if apply else 'dry-run', 'dll': str(dll), 'before_sha256': digest(data),
              'after_sha256': digest(patched), 'already_patched': already, 'backup': str(backup), **report}
    if apply and not already:
        if not backup.exists():
            backup.write_bytes(data)
        partial = dll.with_suffix('.partial')
        partial.write_bytes(patched)
        os.replace(partial, dll)
    return result


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--client-copy', type=Path, required=True)
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    try:
        print(json.dumps(patch(args.client_copy, args.apply), indent=1))
    except PreparationError as error:
        print(json.dumps({'patched': False, 'error': str(error)}))
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
