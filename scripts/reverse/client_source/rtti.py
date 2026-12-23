"""MSVC run-time type information of a client.dll: classes, their bases and their virtual tables."""
import re
import subprocess
import tempfile
from collections import defaultdict
from pathlib import Path
from typing import NamedTuple

from toolchain import msvc


class Table(NamedTuple):
    rva: int
    offset: int  # Position of this table's subobject inside the class.
    slots: list


class Class(NamedTuple):
    name: str
    bases: list  # Names, nearest first, without the class itself.
    tables: list


def demangle(names):
    """{type descriptor name: C++ name} through undname, one call for all."""
    with tempfile.TemporaryDirectory(prefix="undname-") as tmp:
        source = Path(tmp, "names.txt")
        source.write_text("\n".join(names) + "\n", "latin-1")
        run = subprocess.run([str(msvc() / "x64" / "undname.exe"), str(source)], capture_output=True, text=True, errors="replace")
    out = {}
    for line in run.stdout.splitlines():
        m = re.match(r'(?:is :- )?"?(\.\?A[VU].+?)"? ?(?:is :- |== )"?(.*?)"?$', line.strip())
        if m:
            out[m[1]] = m[2]
    for n in names:
        got = out.get(n)
        if not got or got == n:
            parts = n[4:].split("@@")[0].split("@")
            got = "::".join(reversed(parts))
        out[n] = re.sub(r"\b(class|struct|enum) ", "", got).strip()
    return out


def classes(im):
    data = im.section(".data")
    raw = im.read(data.rva, min(data.vsize, data.rawsize))
    descriptors = {}
    for m in re.finditer(rb"\.\?A[VU][^\0]{1,1000}\0", raw):
        descriptors[data.rva + m.start() - 2 * im.ptr] = m[0][:-1].decode("latin-1")
    pretty = demangle(sorted(set(descriptors.values())))
    sites = im.relocations()
    site_set = set(sites)
    rdata, text = im.section(".rdata"), im.section(".text")
    u32 = lambda rva: int.from_bytes(im.read(rva, 4), "little")

    locators = {}  # rva: (descriptor rva, offset, hierarchy rva)
    if im.x64:
        body = im.read(rdata.rva, rdata.vsize)
        for at in range(0, len(body) - 24, 4):
            if body[at] == 1 and int.from_bytes(body[at + 20:at + 24], "little") == rdata.rva + at:
                td = int.from_bytes(body[at + 12:at + 16], "little")
                if td in descriptors:
                    locators[rdata.rva + at] = (td, int.from_bytes(body[at + 4:at + 8], "little"), int.from_bytes(body[at + 16:at + 20], "little"))
    else:
        for site in sites:
            if rdata.rva <= site < rdata.end and im.pointer(site) - im.base in descriptors and site + 4 in site_set and u32(site - 12) == 0:
                locators[site - 12] = (im.pointer(site) - im.base, u32(site - 8), im.pointer(site + 4) - im.base)

    def base_names(hierarchy):
        address = (lambda rva: u32(rva)) if im.x64 else (lambda rva: u32(rva) - im.base)
        count, array = u32(hierarchy + 8), address(hierarchy + 12)
        names = []
        for i in range(min(count, 200)):
            td = address(address(array + 4 * i))
            if td in descriptors:
                names.append(pretty[descriptors[td]])
        return names[1:]

    # A table ends where the next one's locator pointer sits, or where the pointers to code stop.
    heads = {site: im.pointer(site) - im.base for site in sites if im.pointer(site) - im.base in locators}
    tables, bases = defaultdict(list), {}
    for site, locator in heads.items():
        td, offset, hierarchy = locators[locator]
        name, slots, at = pretty[descriptors[td]], [], site + im.ptr
        while at in site_set and at not in heads and text.rva <= im.pointer(at) - im.base < text.end:
            slots.append(im.pointer(at) - im.base)
            at += im.ptr
        if slots:
            tables[name].append(Table(site + im.ptr, offset, slots))
        bases.setdefault(name, base_names(hierarchy))
    return {n: Class(n, bases[n], sorted(t, key=lambda x: (x.offset, x.rva))) for n, t in tables.items()}
