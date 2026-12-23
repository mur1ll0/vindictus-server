"""Minimal PE reader for the client and server DLLs (x86 1.69 and x64 NA): sections, relocations, mapped image."""
import struct
from bisect import bisect_right
from pathlib import Path
from typing import NamedTuple


class Section(NamedTuple):
    name: str
    rva: int
    vsize: int
    raw: int
    rawsize: int
    flags: int
    header: int  # file offset of the section header

    @property
    def end(self):
        return self.rva + max(self.vsize, self.rawsize)

    @property
    def code(self):
        return bool(self.flags & 0x20000000)


class Image:
    def __init__(self, data):
        self.data = bytes(data)
        d = self.data
        self.pe = struct.unpack_from("<I", d, 60)[0]
        if d[:2] != b"MZ" or d[self.pe:self.pe + 4] != b"PE\0\0":
            raise ValueError("not a PE file")
        self.machine, count = struct.unpack_from("<HH", d, self.pe + 4)
        self.opt = self.pe + 24
        self.x64 = struct.unpack_from("<H", d, self.opt)[0] == 0x20B
        self.ptr = 8 if self.x64 else 4
        self.base = struct.unpack_from("<Q", d, self.opt + 24)[0] if self.x64 else struct.unpack_from("<I", d, self.opt + 28)[0]
        self.section_align, self.file_align = struct.unpack_from("<II", d, self.opt + 32)
        self.headers_size = struct.unpack_from("<I", d, self.opt + 60)[0]
        self.dirs_at = self.opt + (112 if self.x64 else 96)
        self.dirs = [struct.unpack_from("<II", d, self.dirs_at + 8 * i) for i in range(16)]
        self.table = self.opt + struct.unpack_from("<H", d, self.pe + 20)[0]
        self.sections = []
        for i in range(count):
            at = self.table + 40 * i
            vsize, rva, rawsize, raw = struct.unpack_from("<IIII", d, at + 8)
            self.sections.append(Section(d[at:at + 8].rstrip(b"\0").decode("ascii"), rva, vsize, raw, rawsize,
                                         struct.unpack_from("<I", d, at + 36)[0], at))
        self._starts = [s.rva for s in self.sections]

    @classmethod
    def load(cls, path):
        return cls(Path(path).read_bytes())

    def section_at(self, rva):
        i = bisect_right(self._starts, rva) - 1
        return self.sections[i] if i >= 0 and rva < self.sections[i].end else None

    def section(self, name):
        return next(s for s in self.sections if s.name == name)

    def offset(self, rva):
        """File offset of an RVA, or None in headers, gaps and uninitialised data."""
        s = self.section_at(rva)
        return s.raw + rva - s.rva if s and rva - s.rva < s.rawsize else None

    def read(self, rva, size):
        """Bytes at an RVA; the uninitialised tail of a section reads as zeros."""
        s = self.section_at(rva)
        if s is None:
            return b""
        at = rva - s.rva
        got = self.data[s.raw + at:s.raw + min(at + size, s.rawsize)] if at < s.rawsize else b""
        return got + bytes(min(size, s.end - rva) - len(got))

    def pointer(self, rva):
        return int.from_bytes(self.read(rva, self.ptr), "little")

    def cstring(self, rva, limit=4096):
        raw = self.read(rva, limit)
        end = raw.find(b"\0")
        return raw[:end] if end >= 0 else None

    def relocations(self):
        """RVAs of every pointer the loader rebases (HIGHLOW in x86, DIR64 in x64)."""
        rva, size = self.dirs[5]
        want, out, at = (10 if self.x64 else 3), [], self.offset(rva) if size else 0
        end = at + size
        while at + 8 <= end:
            page, length = struct.unpack_from("<II", self.data, at)
            if length < 8:
                break
            for (entry,) in struct.iter_unpack("<H", self.data[at + 8:at + length]):
                if entry >> 12 == want:
                    out.append(page + (entry & 0xFFF))
                elif entry >> 12:
                    raise ValueError(f"unexpected relocation type {entry >> 12} at {page:#x}")
            at += length
        return out


def reloc_blocks(sites, kind):
    """Encodes relocation sites the way link.exe does: one block per page, padded to 4 bytes."""
    out, sites, i = bytearray(), sorted(sites), 0
    while i < len(sites):
        page, entries = sites[i] & ~0xFFF, []
        while i < len(sites) and sites[i] & ~0xFFF == page:
            entries.append(kind << 12 | sites[i] & 0xFFF)
            i += 1
        if len(entries) & 1:
            entries.append(0)
        out += struct.pack(f"<II{len(entries)}H", page, 8 + 2 * len(entries), *entries)
    return bytes(out)
