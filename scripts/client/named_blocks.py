"""Blocks of the KeyValues tables of the client scripts by name, and what the monsters' event scripts reach in them.

A monster names its blows, projectiles, areas and sounds in the event scripts of its models and in its actions of
npc_variations.txt. `closure` follows those names through the NA tables (a projectile names its explosion, the
explosion its sound) and tells which blocks the 1.69 lacks and which files they need (HK3).
"""
from __future__ import annotations
import re

TOKEN = re.compile(rb'//[^\n]*|"([^"]*)"|([{}])|([^\s{}"]+)')
WORD = re.compile(rb'[^\s"{}]+')
COMMENT = re.compile(rb'//[^\r\n]*')
EVENT = re.compile(rb'"(AE_\w+)\s+([^"\r\n]*)"')
INCLUDE = re.compile(rb'"\$include\$"\s+"([^"]+)"', re.I)
MODEL = re.compile(rb'models[\\/][A-Za-z0-9_\\/.\-]+?\.mdl', re.I)
WAVE = re.compile(rb'"wave"\s+"[^A-Za-z0-9_"]*([^"]+?\.wav)"', re.I)
EFFECT = re.compile(rb'effects[\\/][A-Za-z0-9_\\/.\-]+?\.efx', re.I)
# names of the parts of a block, not of a block
PARTS = frozenset((b'rndwave', b'sequence'))
SOUND_TABLES = re.compile(r'scripts/game_sounds_(?:heroes_\w+|physics)\.txt')


def path(name: bytes) -> str:
    return name.decode('latin-1').replace('\\', '/').lower()


def blocks(text: bytes) -> dict[bytes, bytes]:
    """Name in lower case -> text of each block of a table: the top blocks, or the ones inside the file's single root."""
    levels: tuple[dict, dict] = {}, {}
    depth, last, opened = 0, (b'', 0), [None, None]
    for token in TOKEN.finditer(text):
        kind = token.lastindex
        if kind is None:
            continue
        if kind != 2:
            last = (token.group(kind).lower(), token.start())
        elif token.group() == b'{':
            if depth < 2:
                opened[depth] = last
            depth += 1
        else:
            depth -= 1
            if 0 <= depth < 2 and opened[depth]:
                name, start = opened[depth]
                levels[depth].setdefault(name, text[start:token.end()])
    return levels[1] if len(levels[0]) == 1 else levels[0]


def includes(script: bytes) -> list[str]:
    """Event scripts an event script takes in (`"$include$" "models/monster/goblin3/_goblin3_attack_motion.txt"`)."""
    return [path(n) for n in INCLUDE.findall(COMMENT.sub(b'', script))]


def event_words(script: bytes) -> set[bytes]:
    return {w.lower() for _, options in EVENT.findall(COMMENT.sub(b'', script)) for w in WORD.findall(options)}


def block_words(block: bytes) -> set[bytes]:
    """Every value of a block, whole and word by word."""
    out = set()
    for quoted in re.findall(rb'"([^"\r\n]*)"', COMMENT.sub(b'', block)):
        out.add(quoted.lower())
        out.update(w.lower() for w in WORD.findall(quoted))
    return out


def files(text: bytes) -> list[str]:
    text = COMMENT.sub(b'', text)
    return sorted({path(n) for pattern in (MODEL, EFFECT) for n in pattern.findall(text)}
                  | {'sound/' + path(n) for n in WAVE.findall(text)})


def closure(words: set[bytes], tables: dict[str, dict[bytes, bytes]]) -> dict[str, dict[bytes, bytes]]:
    """Table -> name -> block, for each name reached from `words`; a blow and its area may share the name."""
    out: dict[str, dict[bytes, bytes]] = {}
    queue, seen = list(words), set(words)
    while queue:
        word = queue.pop()
        if word in PARTS:
            continue
        for table, found in tables.items():
            if word in found:
                out.setdefault(table, {})[word] = found[word]
                new = block_words(found[word]) - seen
                seen |= new
                queue += new
    return out
