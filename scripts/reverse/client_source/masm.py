"""Turns one decoded instruction into a MASM line, plus the key that tells whether ml/ml64 encodes it back.

ml picks one encoding when x86 allows several. An instruction *shape* (text and bytes with the numeric fields
masked) is assembled once by shapes.py; shapes that do not come back identical are written as DB with the
instruction in the comment, so the rebuilt DLL never depends on luck.
"""
import re

import capstone
from capstone import x86

HEX = re.compile(r"(?<![\w$])(-?)0x([0-9a-f]+)|(?<![\w$(])(\d+)(?![\w)])")
SCALE = re.compile(r"\*(?=\d)")
STRING_OPS = {"movsb", "movsd", "movsw", "movsq", "stosb", "stosd", "stosw", "stosq", "lodsb", "lodsd", "lodsw", "lodsq",
              "scasb", "scasd", "scasw", "scasq", "cmpsb", "cmpsd", "cmpsw", "cmpsq"}
X87 = re.compile(r"f(?:add|mul|subr?|divr?)p?")
SHORT = {"loop", "loope", "loopne", "jecxz", "jcxz", "jrcxz"}
SIZES = re.compile(r"\b(byte|word|dword|qword|tbyte|xword|xmmword|ymmword|fword) ptr\b")


def number(value):
    if -10 < value < 10:
        return str(value)
    text = f"{abs(value):x}h"
    return ("-" if value < 0 else "") + ("0" + text if text[0] > "9" else text)


def decoder(x64):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64 if x64 else capstone.CS_MODE_32)
    md.detail = True
    return md


def branch_target(insn):
    """Target address of a direct relative branch or call, else None."""
    ops = insn.operands
    if len(ops) == 1 and ops[0].type == x86.X86_OP_IMM and (insn.mnemonic[0] == "j" or insn.mnemonic == "call" or insn.mnemonic in SHORT):
        return ops[0].imm & 0xFFFFFFFFFFFFFFFF
    return None


def rip_target(insn):
    for op in insn.operands:
        if op.type == x86.X86_OP_MEM and op.mem.base == x86.X86_REG_RIP:
            return insn.address + insn.size + op.mem.disp
    return None


def line(insn, symbols):
    """MASM text of a non-branch instruction. symbols: {address value: symbol text} for its relocated fields."""
    name, ops = insn.mnemonic, insn.op_str
    bare = name.rsplit(" ", 1)[-1]
    if bare in STRING_OPS and "xmm" not in ops:
        return name
    if name == "movabs":
        name = "mov"
    if X87.fullmatch(name) and re.fullmatch(r"st\(\d\)", ops):  # Capstone leaves st(0) implicit, MASM wants both.
        ops = f"{ops}, st(0)" if name.endswith("p") else f"st(0), {ops}"
    ops = SIZES.sub(lambda m: {"xword": "TBYTE", "tbyte": "TBYTE"}.get(m[1], m[1].upper()) + " PTR", ops)
    if name in ("comisd", "ucomisd"):
        ops = ops.replace("XMMWORD", "QWORD")
    if "rip" in ops:
        target = rip_target(insn)
        if target is not None:
            ops = re.sub(r"\[rip(?: [+-] (?:0x[0-9a-f]+|\d+))?\]", lambda _: f"[{symbols[target]}]", ops)

    if name in ("test", "imul") and insn.operands[-1].type != x86.X86_OP_MEM:
        parts = ops.split(", ")
        if name == "test" and len(parts) == 2 and all(op.type == x86.X86_OP_REG for op in insn.operands):
            ops = f"{parts[1]}, {parts[0]}"  # Commutative; ml puts the first operand in ModRM.reg, MSVC the second.
        elif len(parts) == 3 and insn.operands[2].size == 4 and insn.operands[2].imm & 0x80000000:
            value = (insn.operands[2].imm & 0xFFFFFFFF) - 2**32
            ops = f"{parts[0]}, {parts[1]}, -0x{-value:x}"  # ml rejects an unsigned immediate here.

    def replace(m):
        value = int(m[2], 16) if m[2] else int(m[3])
        symbol = symbols.get(value) if not m[1] else None
        if value >> 63 and insn.mnemonic != "movabs":
            value -= 2**64  # Sign-extended imm8/imm32: as unsigned, ml64 would need a 64-bit immediate.
        if symbol is None:
            return number(-value if m[1] else value)
        before = ops[:m.start()]
        return symbol if before.count("[") > before.count("]") else "OFFSET " + symbol

    ops = HEX.sub(replace, ops)
    return f"{name} {ops}".strip()


def shape(insn, text):
    """Key shared by every instruction that differs only in the values of its displacement and immediate."""
    raw = bytearray(insn.bytes)
    enc = insn.encoding
    # The size of a field and whether a byte could hold it decide the encoding, so both stay in the key.
    small = []
    # Capstone derives disp_size from the 66h prefix and gets SSE operands wrong: measure up to the next field.
    disp_end = enc.imm_offset if enc.imm_offset > enc.disp_offset else insn.size
    for at, size in ((enc.disp_offset, disp_end - enc.disp_offset), (enc.imm_offset, insn.size - enc.imm_offset)):
        if at and size > 0:
            value = int.from_bytes(raw[at:at + size], "little", signed=True)
            small.append("0" if value == 0 else "1" if value == 1 else "b" if -128 <= value < 128 else "u" if 0 < value < 256
                         else "w" if 0 < value < 65536
                         else "n" if -32768 <= value < 0 else "d" if -2**31 <= value < 2**31 else "q")
            raw[at:at + size] = bytes(size)
        else:
            small.append("-")
    generic = re.sub(r"(?<![\w$])[0-9][0-9a-f]*h\b|(?<=[ \[+-])\d+(?!\w)", "#", re.sub(r"\b[A-Za-z]\w*_[0-9a-f]{8,9}\b(?:\+\w+)?", "@", text))
    return f"{generic}|{raw.hex()}|{''.join(small)}"
