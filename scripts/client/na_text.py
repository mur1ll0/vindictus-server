"""Untranslated lines of the 1.69 English text files, and the NA English that replaces them.

The 2016 EU client kept the Korean value of the content it had not opened yet (Berbhe's names, Olympic event,
Asian packages...), which the game shows as boxes. Two users:
  - apply_lab_content_additions.py: an NA content or class token fills the lines the 1.69 lacks and replaces
    the untranslated ones (split); a 1.69 line with a real translation stays;
  - stage_na_content.py, content `na-text-repair`: every untranslated line the NA has in English (repairs).
Keys are compared without case, as the client looks them up.
"""
from __future__ import annotations
import re
from collections import Counter

# Hangul syllables, Jamo and compatibility Jamo
HANGUL = re.compile('[\\u1100-\\u11ff\\u3130-\\u318f\\uac00-\\ud7a3]')
TOKEN_LINE = re.compile(r'^[ \t]*"([^"\r\n]+)"[ \t]+"((?:[^"\\\r\n]|\\.)*)"', re.M)
# What the game fills in: printf conversions (a space after the % is prose, `10% Discount`), %1 and {0:item}
PLACEHOLDER = re.compile(r'%%|%(?:\d+\$)?[-+#0]*\d*(?:\.\d+)?(?:I64|ll|[hl])?[a-zA-Z]\d*|%\d+|\{[^{}\r\n]*\}')
# the Korean particle that agrees with the name before it: {STRANGECAT:npc:<particle>}
PARTICLE = re.compile(r':[^:A-Za-z0-9{}]*\}$')


# What a marker asks for, `{0:item}`: the 1.69 client.dll knows npc, item, quest, skill, title, name, monster, guild, story
# and color (its text files and its strings, 2026-12-24). The NA's has five more; two are a 1.69 one with a finish the 1.69
# lacks (the colour of the item's rarity, the name with the relationship), the others have no counterpart.
KNOWN_MARKERS = ('npc', 'item', 'quest', 'skill', 'title', 'name', 'monster', 'guild', 'story', 'color')
NEW_MARKERS = {'rarityitem': 'item', 'name_relationship': 'name'}
LOST_MARKERS = ('time', 'craftskill', 'craftgrade')
MARKER = re.compile(r'(\{[^{}:]*:)([A-Za-z_]+)(?=[:}])')


def as_169(value: str) -> str:
    """The line with the markers the 1.69 client fills in, in lower case as its strings have them (a line of the NA
    writes `{:Name:}`): it would show the others as they are written."""
    def marker(m: re.Match) -> str:
        kind = NEW_MARKERS.get(m.group(2).lower(), m.group(2).lower())
        return m.group(1) + (kind if kind in KNOWN_MARKERS else m.group(2))
    return MARKER.sub(marker, value)


def lost_markers(tokens: dict[str, str]) -> list[str]:
    """Keys of the lines with a marker the 1.69 has nothing for."""
    return sorted(k for k, v in tokens.items() if any(kind.lower() in LOST_MARKERS for _, kind in MARKER.findall(v)))


def untranslated(value: str) -> bool:
    return HANGUL.search(value) is not None


def placeholders(value: str) -> Counter:
    return Counter(PARTICLE.sub('}', p) for p in PLACEHOLDER.findall(value))


def lines(text: str) -> dict[str, str]:
    """key in lower case -> value of a localization file."""
    out: dict[str, str] = {}
    for key, value in TOKEN_LINE.findall(text):
        out.setdefault(key.lower(), value)
    return out


def split(present: dict[str, str], tokens: dict[str, str]) -> tuple[dict[str, str], dict[str, str]]:
    """(tokens the file has no line for, tokens that replace an untranslated line); `present` is lines(text)."""
    missing = {k: v for k, v in tokens.items() if k.lower() not in present}
    replaced = {k: v for k, v in tokens.items()
                if untranslated(present.get(k.lower(), '')) and v.strip() and not untranslated(v)}
    return missing, replaced


def overlay(*layers: dict[str, str]) -> dict[str, str]:
    """The layers as one set of tokens, the later over the earlier, one spelling per key."""
    out: dict[str, tuple[str, str]] = {}
    for layer in layers:
        for key, value in layer.items():
            out[key.lower()] = (key, value)
    return dict(out.values())


def repairs(na_text: str, originals: list[str]) -> tuple[dict[str, str], dict[str, str]]:
    """(tokens, skipped key -> reason): the NA English of each line that is untranslated in one of the original
    1.69 files. A line whose placeholders the NA changed is skipped: the 1.69 fills in the ones it knows."""
    na: dict[str, tuple[str, str]] = {}
    for key, value in TOKEN_LINE.findall(na_text):
        na.setdefault(key.lower(), (key, value))
    tokens: dict[str, str] = {}
    skipped: dict[str, str] = {}
    for original in originals:
        for key, value in lines(original).items():
            if not untranslated(value) or key in skipped:
                continue
            na_key, english = na.get(key, (key, None))
            if english is None:
                skipped[key] = 'no NA line'
            elif untranslated(english):
                skipped[key] = 'untranslated in the NA'
            elif not english.strip():
                skipped[key] = 'blank in the NA'
            elif placeholders(value) != placeholders(english):
                skipped[key] = 'other placeholders'
            else:
                tokens[na_key] = english
    return {k: v for k, v in tokens.items() if k.lower() not in skipped}, skipped
