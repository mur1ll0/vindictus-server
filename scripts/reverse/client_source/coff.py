"""COFF object reader: sections with their relocations and symbols (what link.py needs from ml, ml64 and cl)."""
import struct
from typing import NamedTuple


class Reloc(NamedTuple):
    at: int
    symbol: int
    kind: int


class Symbol(NamedTuple):
    name: str
    value: int
    section: int  # 1-based; 0 external, -1 absolute
    storage: int


class CoffSection(NamedTuple):
    name: str
    data: bytes
    size: int
    flags: int
    relocs: list


def read(data):
    """(machine, sections, symbols) with symbols indexed as the relocations index them (None in aux slots)."""
    machine, count, _, symtab, nsyms, optional, _ = struct.unpack_from("<HHIIIHH", data, 0)
    strings = symtab + 18 * nsyms

    def text(raw):
        if raw[:4] == b"\0\0\0\0":
            at = strings + struct.unpack_from("<I", raw, 4)[0]
            return data[at:data.index(b"\0", at)].decode("latin-1")
        return raw.rstrip(b"\0").decode("latin-1")

    sections = []
    for i in range(count):
        at = 20 + optional + 40 * i
        name = data[at:at + 8].rstrip(b"\0").decode("latin-1")
        if name.startswith("/"):
            start = strings + int(name[1:])
            name = data[start:data.index(b"\0", start)].decode("latin-1")
        size, raw, rel, _, nrel, _, flags = struct.unpack_from("<IIIIHHI", data, at + 16)
        if flags & 0x01000000 and nrel == 0xFFFF:  # IMAGE_SCN_LNK_NRELOC_OVFL
            nrel = struct.unpack_from("<I", data, rel)[0]
            first = 1
        else:
            first = 0
        relocs = [Reloc(*struct.unpack_from("<IIH", data, rel + 10 * k)) for k in range(first, nrel)]
        body = b"" if flags & 0x80 or not raw else data[raw:raw + size]
        sections.append(CoffSection(name, body, size, flags, relocs))
    symbols, i = [None] * nsyms, 0
    while i < nsyms:
        at = symtab + 18 * i
        value, section, _, storage, aux = struct.unpack_from("<IhHBB", data, at + 8)
        symbols[i] = Symbol(text(data[at:at + 8]), value, section, storage)
        i += 1 + aux
    return machine, sections, symbols
