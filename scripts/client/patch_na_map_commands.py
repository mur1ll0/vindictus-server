"""Give a COPY of the 1.69 client commands the NA maps run and it lacks: the jump over a gap and the drawn rooms.

1. `cc_jumpable_set_client` / `cc_jumpable_set`. The NA map 3_20k (the Furymace battle of EP6) has a broken bridge the player leaps over. Its trigger
`trig_jump_start` runs `cc_jumpable_set_client 1` when the player walks in and `0` when they leave. The 1.69 has
the leap itself (command `S3JumpMotion`, condition `As_Cond_Jumpable`, event `AE_PLAYER_JUMP_STATUS_SET`), but only
on a ground prop that says so (`DT_GroundProp.m_isJumpableGround`, Braha's); the command came later.

What the NA does (client.dll and server.dll of .cache/bin_x64, RVAs):
  - client command (0xae5a20): with one argument, sets the local player's flag (+0x8618) to `argument == 1` and
    sends `cc_jumpable_set <0|1>` to the server;
  - server command (0x6cb390): the same flag of the player who sent it (+0xa894);
  - the test that turns `As_Cond_Jumpable` on (client 0x22faf0, server 0x262310): jumpable ground prop OR the flag;
  - `AE_PLAYER_JUMP_STATUS_SET 1`, the take-off, turns the flag off (client 0xad0c83, server 0x6a5653).

What this adds, at the end of each DLL's last section (client.dll has no room for another section header), with the same four pieces over the 1.69 twins of those
functions. The 1.69 player has no room for the flag, so it lives in a table there: one entry per player
(entity handle & 63) that holds the player's own handle while the flag is on. A handle never repeats for another
player object, so a new object starts with the flag off, as the NA constructor does.

2. `combat_status_update_trigger_disable` / `_reset` (server.dll). The maps 3_20e, f and g draw one of three rooms
with `trigger_sector_move`. When a player goes through one, the game turns the other ones off and, once nobody
fights, turns them all on again (1.69 0x402e7cd0): the two rooms that were not drawn would open too. The NA maps run
the command first, and the NA test (server 0xd00ccd) then leaves them as the map set them. Callbacks: NA 0xb34d50 and
0xb34d70, a byte of the combat status object; here a byte beside the table, on until the `_reset`, as in the NA.

The argument of the first is on when it is exactly "1" (the NA reads a number; the maps write
1 and 0).
Every absolute address written is added to the relocation directory. Dry-run by default; the input is kept next to
the DLL. On server.dll it runs before patch_npc_entities.py, whose own backup must keep reproducing the DLL.
"""
from __future__ import annotations
import argparse
import json
import os
import struct
import sys
from pathlib import Path

import patch_npc_entities  # noqa: E402
from patch_class_table import Image, align, digest  # noqa: E402
from patch_town_routing import Layout, rel  # noqa: E402
from prepare_lab_client import PreparationError, reject_original  # noqa: E402

REOPEN = bytes.fromhex('538bd983f8ff')
REOPEN_COMMANDS = (('combat_status_update_trigger_disable', 1), ('combat_status_update_trigger_reset', 0))
OBJECT_SIZE = 0x24  # a ConCommand
PLAYERS = 64
CONDITION = 0x6F    # As_Cond_Jumpable
# The 1.69 twins of the NA functions, and the parts of `cc_modify_motion_mdl` (client) and
# `cc_modify_motion_mdl_by_cutscene` (server), commands of the same shape, that show how each DLL does it.
DLLS = {
    'client.dll': {
        'command': 'cc_jumpable_set_client', 'forward': 'cc_jumpable_set',
        'engine': 0x38CD2F0C, 'argc': 0x7C, 'argv': 0x80, 'server_command': 0x18,
        'player': 0x38063690, 'player_test': None,
        'handle': 0xAC, 'owner': 0xF0,          # player -> its handle; the condition object -> its player
        'help': 0x38AE996A, 'constructor': 0x3891FB40, 'atexit_call': 0x38AB52F2, 'atexit': 0x38A28576,
        'refuse': 0x38891975, 'allow': 0x3889194D, 'clear_condition': 0x387DE5B0,
        'takeoff_call': 0x38703C82, 'set_ground': 0x38111080},
    'server.dll': {
        'command': 'cc_jumpable_set', 'forward': None,
        'engine': 0x40D6EE50, 'argc': 0xD0, 'argv': 0xD4, 'server_command': None,
        'player': 0x40187800, 'player_test': 0x18C,
        'handle': 0x358, 'owner': 0xC8,
        'help': 0x40A46DCA, 'constructor': 0x408BC430, 'atexit_call': 0x40A0AF62, 'atexit': 0x40993986,
        'refuse': 0x40830380, 'allow': 0x40830374, 'clear_condition': 0x407E64D0,
        'takeoff_call': 0x4056124D, 'set_ground': 0x40234710,
        # turning the other trigger_sector_move on again: `push ebx; mov ebx, ecx; cmp eax, -1` and what follows
        'reopen': 0x402E7CD5},
}


def dword(value: int) -> bytes:
    return struct.pack('<I', value)


def build(base_va: int, dll: str) -> tuple[Layout, list, dict]:
    """The code and data at `base_va` and the edits (va, old bytes, new bytes) that route through it."""
    s = DLLS[dll]
    layout = Layout(base_va)
    name = layout.raw(s['command'].encode() + b'\0')
    lines = [layout.raw(f"{s['forward']} {value}\n".encode() + b'\0') for value in (0, 1)] if s['forward'] else []
    layout.pad(4)
    table = layout.raw(bytes(4 * PLAYERS))
    command = layout.raw(bytes(OBJECT_SIZE))
    others = [(layout.raw(bytes(OBJECT_SIZE)), layout.raw(text.encode() + b'\0'), value)
              for text, value in (REOPEN_COMMANDS if 'reopen' in s else ())]
    keep = layout.raw(bytes(1))
    layout.pad()

    def leave_unless(jump: bytes) -> None:  # jcc `out`, filled in once `out` is known
        layout.raw(jump + bytes(4))
        leaving.append(len(layout.body))

    def engine_call(slot: int) -> None:
        layout.raw(b'\x8b\x0d')                          # mov ecx, [engine]
        layout.pointer(s['engine'])
        layout.raw(b'\x8b\x01')                          # mov eax, [ecx]
        if slot == s['argv']:
            layout.raw(b'\x6a\x01')                      # push 1
        layout.raw(b'\xff\x90' + dword(slot))            # call [eax+slot]

    leaving: list[int] = []
    callback = layout.raw(b'\x53\x56')                   # push ebx; push esi
    engine_call(s['argc'])
    layout.raw(b'\x83\xf8\x02')                          # cmp eax, 2
    leave_unless(b'\x0f\x85')
    layout.to(b'\xe8', s['player'])
    layout.raw(b'\x85\xc0')                              # test eax, eax
    leave_unless(b'\x0f\x84')
    if s['player_test'] is not None:
        layout.raw(b'\x8b\xf0\x8b\x10\x8b\xc8\xff\x92' + dword(s['player_test']))  # mov esi, eax; mov edx, [eax]; mov ecx, eax; call [edx+n]
        layout.raw(b'\x84\xc0')                          # test al, al
        leave_unless(b'\x0f\x84')
        layout.raw(b'\x8b\xc6')                          # mov eax, esi
    layout.raw(b'\x8b\x98' + dword(s['handle']))         # mov ebx, [eax+handle]
    layout.raw(b'\x8b\xf3\x83\xe6' + bytes([PLAYERS - 1]) + b'\x8d\x34\xb5')  # mov esi, ebx; and esi, 63; lea esi, [esi*4+table]
    layout.pointer(table)
    engine_call(s['argv'])
    layout.raw(b'\x66\x83\x38\x31\x74\x02\x33\xdb')      # cmp word [eax], "1"; je +2; xor ebx, ebx
    layout.raw(b'\x89\x1e')                              # mov [esi], ebx
    if lines:
        layout.raw(b'\xb8')                              # mov eax, "... 0"
        layout.pointer(lines[0])
        layout.raw(b'\x85\xdb\x74\x05\xb8')              # test ebx, ebx; je +5; mov eax, "... 1"
        layout.pointer(lines[1])
        layout.raw(b'\x8b\x0d')                          # mov ecx, [engine]
        layout.pointer(s['engine'])
        layout.raw(b'\x8b\x11\x6a\x01\x50\xff\x52' + bytes([s['server_command']]))  # mov edx, [ecx]; push 1; push eax; call [edx+n]
    out = len(layout.body)
    layout.raw(b'\x5e\x5b\xc3')                          # pop esi; pop ebx; ret
    for end in leaving:
        layout.body[end - 4:end] = struct.pack('<i', out - end)
    layout.pad()

    # the condition's refusal: allowed all the same while the player's flag is on
    condition = layout.raw(b'\x8b\x86' + dword(s['owner']) + b'\x8b\x88' + dword(s['handle']))  # mov eax, [esi+owner]; mov ecx, [eax+handle]
    layout.raw(b'\x8b\xd1\x83\xe2' + bytes([PLAYERS - 1]) + b'\x39\x0c\x95')  # mov edx, ecx; and edx, 63; cmp [edx*4+table], ecx
    layout.pointer(table)
    layout.raw(b'\x75\x05')                              # jne +5
    layout.to(b'\xe9', s['allow'])
    layout.raw(b'\x6a' + bytes([CONDITION]) + b'\x8b\xcf')  # push 0x6f; mov ecx, edi
    layout.to(b'\xe8', s['clear_condition'])
    layout.to(b'\xe9', s['refuse'] + 9)
    layout.pad()

    # the take-off: flag off, then the call it replaces (SetGroundEntity(null), player in ecx)
    takeoff = layout.raw(b'\x8b\x91' + dword(s['handle']) + b'\x83\xe2' + bytes([PLAYERS - 1]) + b'\xc7\x04\x95')  # mov edx, [ecx+handle]; and edx, 63; mov dword [edx*4+table], 0
    layout.pointer(table)
    layout.raw(bytes(4))
    layout.to(b'\xe9', s['set_ground'])
    layout.pad()

    commands = [(command, name, callback)]
    for item, text, value in others:
        commands.append((item, text, layout.raw(b'\xc6\x05')))  # mov byte [keep], value; ret
        layout.pointer(keep)
        layout.raw(bytes([value]) + b'\xc3')
        layout.pad()
    reopen = None
    if 'reopen' in s:
        reopen = layout.raw(b'\x53\x8b\xd9\x80\x3d')     # push ebx; mov ebx, ecx; cmp byte [keep], 0
        layout.pointer(keep)
        layout.raw(b'\x00\x74\x04\x5b\xc2\x04\x00\x83\xf8\xff')  # je +4; pop ebx; ret 4; cmp eax, -1
        layout.to(b'\xe9', s['reopen'] + len(REOPEN))
        layout.pad()

    register = layout.here()
    for item, text, code in commands:
        layout.raw(b'\x6a\x00\x6a\x00\x68')             # push 0; push 0; push help
        layout.pointer(s['help'])
        layout.raw(b'\x68')                              # push callback
        layout.pointer(code)
        layout.raw(b'\x68')                              # push name
        layout.pointer(text)
        layout.raw(b'\xb9')                              # mov ecx, object
        layout.pointer(item)
        layout.to(b'\xe8', s['constructor'])
    layout.to(b'\xe9', s['atexit'])                      # the registration it stands in, same stack
    layout.pad()
    refusal = b'\x6a' + bytes([CONDITION]) + b'\x8b\xcf' + rel(b'\xe8', s['refuse'] + 4, s['clear_condition'])
    edits = [(s['atexit_call'], rel(b'\xe8', s['atexit_call'], s['atexit']), rel(b'\xe8', s['atexit_call'], register)),
             (s['refuse'], refusal, rel(b'\xe9', s['refuse'], condition) + b'\x90' * 4),
             (s['takeoff_call'], rel(b'\xe8', s['takeoff_call'], s['set_ground']), rel(b'\xe8', s['takeoff_call'], takeoff))]
    report = {'commands': [s['command'], *(text for text, _ in (REOPEN_COMMANDS if reopen else ()))]}
    if reopen:
        edits.append((s['reopen'], REOPEN, rel(b'\xe9', s['reopen'], reopen) + b'\x90'))
        report |= {'keep': hex(keep), 'reopen': hex(reopen), 'reopen_callbacks': [hex(code) for _, _, code in commands[1:]]}
    return layout, edits, {**report, 'callback': hex(callback), 'condition': hex(condition),
                           'takeoff': hex(takeoff), 'register': hex(register), 'table': hex(table)}


def placed(image: Image, dll: str) -> int | None:
    """Where the patch is, read from the take-off call; None when that call is the game's own."""
    at = DLLS[dll]['takeoff_call']
    target = at + 5 + struct.unpack_from('<i', image.data, image.offset(at) + 1)[0]
    if target == DLLS[dll]['set_ground']:
        return None
    return target - int(build(0, dll)[2]['takeoff'], 16)


def plan(data: bytes, dll: str) -> tuple[bytes, dict, bool]:
    image = Image(data)
    base = placed(image, dll)
    if base is not None:
        layout, edits, report = build(base, dll)
        code = [(int(report['callback'], 16), bytes(layout.body)[int(report['callback'], 16) - base:], b'')]
        for va, new in [(va, new) for va, _, new in edits] + [(va, body) for va, body, _ in code]:
            o = image.offset(va)
            if bytes(image.data[o:o + len(new)]) != new:
                raise PreparationError(f'The command is there but {va:#x} differs; restore the backup.')
        return data, {'at': hex(base), **report}, True
    index, last = max(enumerate(image.sections()), key=lambda s: s[1][2])
    _, virtual, start_rva, size, start_raw = last
    if start_raw + size != len(image.data):
        raise PreparationError('The last section is not at the end of the file.')
    rva = align(start_rva + max(virtual, size), 16)
    layout, edits, report = build(image.base + rva, dll)
    for va, old, _ in [*edits, (DLLS[dll]['help'], b'\0', b'')]:
        o = image.offset(va)
        if bytes(image.data[o:o + len(old)]) != old:
            raise PreparationError(f'Unexpected bytes at {va:#x}; nothing is patched.')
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
    image.data += b'\0' * (start_raw + rva - start_rva - len(image.data)) + body
    image.data += b'\0' * (align(len(image.data), image.file_align) - len(image.data))
    header = image.table + 40 * index
    struct.pack_into('<I', image.data, header + 8, rva + len(body) - start_rva)
    struct.pack_into('<I', image.data, header + 16, len(image.data) - start_raw)
    struct.pack_into('<I', image.data, header + 36, struct.unpack_from('<I', image.data, header + 36)[0] & ~0x02000000 | 0xE0000020)
    struct.pack_into('<I', image.data, image.opt + 56, align(rva + len(body), image.section_align))
    struct.pack_into('<I', image.data, image.opt + 64, 0)
    image.set_directory(5, rva + reloc_at, len(old_relocs) + len(blocks))
    for va, _, new in edits:
        o = image.offset(va)
        image.data[o:o + len(new)] = new
    return bytes(image.data), {'at': hex(image.base + rva), 'pointers': len(layout.pointers), **report}, False


def patch(client_copy: Path, dll: str, apply: bool = False) -> dict:
    path = reject_original(client_copy / 'bin' / dll)
    data = path.read_bytes()
    before = digest(data)
    if dll == 'server.dll' and not plan_done(data, dll):
        names = patch_npc_entities.installed(data)
        if names:  # under the NA entities, which the next step puts back
            data = patch_npc_entities.unpatched(path, data, names)
    patched, report, already = plan(data, dll)
    backup = path.with_name(f'{dll}.{digest(data)[:16]}.pre-mapcommands.bak')
    result = {'mode': 'apply' if apply else 'dry-run', 'dll': str(path), 'before_sha256': before,
              'after_sha256': digest(patched), 'already_patched': already, 'backup': str(backup), **report}
    if apply and not already:
        if not backup.exists():
            backup.write_bytes(data)
        partial = path.with_suffix('.partial')
        partial.write_bytes(patched)
        os.replace(partial, path)
    return result


def plan_done(data: bytes, dll: str) -> bool:
    return placed(Image(data), dll) is not None


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--client-copy', type=Path, required=True)
    parser.add_argument('--apply', action='store_true')
    args = parser.parse_args()
    try:
        results = [patch(args.client_copy, dll, args.apply) for dll in DLLS]
        if args.apply:  # server.dll: the NA entities again, over the command
            results.append(patch_npc_entities.patch(args.client_copy, True))
        print(json.dumps(results, indent=1))
    except PreparationError as error:
        print(json.dumps({'patched': False, 'error': str(error)}))
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
