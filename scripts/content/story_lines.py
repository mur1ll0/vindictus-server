"""Season 3 storylines of the NA (S3E03-S3E09) for the laboratory server and client (BB-4, BB-5, BB-6;
docs/future/na-content/02-berbhe-cidade-e-historia.md, section 4).

What the NA client has: StoryLineInfo and StoryGoalInfo (phases, whom to talk to, which battle to clear), the
English lines under keys that carry the script's structure
(`HEROES_STORYLINE_<line>_XML_PHASE_<phase>_TALK_<npc>_<n>[_<speaker>|_BTN]`, `..._PHASE_<phase>_<n>...` for the scene
after a battle, `..._GOAL_<n>`), StoryLineSkipGroupInfo (which storylines, quests and phase changes each line
starts, in the server's order) and a transcript of the main lines (resource/story_replay). What it lacks is the
server's XML. `build` writes that XML's tree (export_npc_scripts.tree) from the keys, with the staging below.

The staging (SCENES) is ours, read from the transcripts:
  - a revised line got a new number at the end and the old one stayed in the text file unused, so the order of the
    numbers is not always the order of the scene: `seq` gives it where it differs;
  - `n@NPC` names the speaker the key does not; `S<n>` is a line of the scene after a battle, shown in town on a
    black background as the 1.69 does for whoever missed it (`S3E02_M03_Erin`, phase A1);
  - `+item` gives an item, `-item` takes every copy the character has (never blocks the story);
  - an NPC the 1.69 has no script for speaks through one that stands in the same building (ALIAS).

A phase that waits for a battle nobody can play yet (no Sectors: the EP4, EP5 and EP6 battles of
docs/future/na-content/03-meta-ate-o-nivel-95.md) is stepped over: the phase stays in the script, after the others, and
no phase leads to it. Building again after the battle gets its sectors puts it back in its place. The panel's "reach
a level" still sees the battle the line waits for and leaves the character there (progression_plan::story_plan).
An item condition whose item only drops in such a battle is left out the same way.

EP3 is in the 1.69, but its server scripts were unfinished: S3E03_M01_Intro goes to a phase B the file does not have, so
the main story ended there for everybody, and the next three are in Korean. Their scripts are made here too, with the
story sectors of the 1.69 (`stage`), and keep the 1.69's own StoryLineInfo rows (KEPT).

EP8 has scenes in story sectors again (its goals say "if you missed the conversation after the battle"): `stage`, with
the sectors of stage_additions.json (Sequence -1). Where the NA wrote another, shorter talk for whoever missed the scene
(Caithleann's own lines), `missed` is that talk; elsewhere the town repeats the scene on the black background.

EP9 has every scene of its battles in a story sector, and two storylines that wait for the same battle twice (the
story sector is the storyline's, so each has its own). The first three lines of the next arc (SuicideSquad_lv2, which
the NA counts apart) come with it: only they give quest_s3_ep9_story03. The fourth waits for the raid of Balor.

The rift of Berbhe (SuicideSquad_M01 to M03) stands between the end of EP6 and the interlude, as in the NA's
StoryLineSkipGroupInfo (group 81). M04_Pulldown, which the third opens beside the main story, waits for the raid of
Neamhain (quest_suicide_neamhain, the Redeemers mode) and is out; so is what the last talk of M03 says about it.

Ein Lacher (N95-12) has four of its own, outside the main story: ADD_EqualQuest opens by itself at level 90, and the
medal ceremonies EqualQuest_gold, _silver and _bronze by the scrolls the Seal Shop sells. What the NA client does not
say is what they give: the story, the title that carries its name (420927, on both sides, which nothing else gives),
and each ceremony its medal, the emblem box no shop has.

Berbhe's storylines (EP6 to EP9) come only with the town (npc_script_additions.active).
"""
from __future__ import annotations
import argparse
import collections
import json
import re
import sqlite3
import sys
from collections.abc import Callable
from contextlib import closing
from pathlib import Path

import npc_forms
import npc_script_additions as additions
import stage_imports

ROOT = Path(__file__).resolve().parents[2]
NA_TEXT = Path('F:/Games/vindictus/hfsExtracted/resource/localized_text/english/heroes_text_english.txt')
BUILT = ROOT / '.cache/private-content/story/na-story.json'
FORMAT = 1
KEY = 'HEROES_STORYLINE_{line}_XML_PHASE_{phase}_'
TOKEN_LINE = re.compile(r'^[ \t]*"([^"\r\n]+)"[ \t]+"((?:[^"\\\r\n]|\\.)*)"', re.M)
PHASE_KEY = re.compile(r'(?:TALK_(?P<npc>.+?)_|(?P<note>TELEPATHY)_)?(?P<n>\d+)(?:_(?P<tail>[A-Z].*))?$')
NODE = additions.node
BLACK = 'black.jpg'
NOTE = '_TELEPATHY'  # the notes on the screen of a scene after a battle
# Features the 1.69 lacks, or that open only at the client's CurrentVer (stage_additions.json, _doc_features).
FEATURES = {'S3EP5': 'S3EP5_X1', 'S3EP6': 'S3EP6_X1', 'SuicideSquad_lv2': 'S3EP9'}

# The laboratory's NPC for one the 1.69 has no default script for: same building, always there.
ALIAS = {'CICHOL': 'SEREUHA_TEMPLE'}

# Lines in the order of the story. `ends`: what the last talk starts, after StoryLineSkipGroupInfo; the last main line
# of EP6 leads to EP7, since the interlude between them (S3EX01) has no battles here.
# also (another NPC who opens the same talk), stage ((story sector, NPC there)), clear (the battle, where the NA's StoryGoalInfo has a talk instead).
# at (building of the talk, for an NPC with several: BLANK's own is `dev`), starts (hidden lines the talk opens),
# moved ((NPC, seq of its own lines, seq of the phase's): where the NPC went later).
# Phase fields: opens ((phase, number): a line of another phase said first, for a talk whose own first line is a button:
# no talk of the 1.69 opens with one), talk (NPC), seq, main (speaker of a line whose key names none), sector (the same for `S` lines),
# extra ({NPC: seq}: other NPCs with a line in that phase), item ((class, count, line said without it)), with (the other
# items the same talk asks for, one of each), titled ((title, line said without it)).
SCENES: dict[str, dict] = {
    'S3E03_M01_Intro': {'ends': ['S3E03_M02_Summon'], 'phases': {'B': {'seq': '1-25 27 28'}}},
    'S3E03_M02_Summon': {'ends': ['S3E03_M03_Bryn'], 'phases': {
        'A': {'seq': '1-5 13 7-12'},
        'C': {'seq': 'S1-S18 S20', 'sector': 'BLAWIN', 'stage': (60319, 'BLAWIN')}}},
    'S3E03_M03_Bryn': {'ends': ['S3E03_M04_Collapse'], 'phases': {
        'A': {'seq': '15-18 13 19'}, 'B': {'clear': 'quest_s3_ep2_woodenelf_free_battle'},
        'C': {'seq': 'S1-S6', 'sector': 'THEMAN', 'stage': (60339, 'THEMAN')}}},
    'S3E03_M04_Collapse': {'ends': ['S3E04_M01_Intro'], 'phases': {
        'A': {'seq': '13 -storyitem_s3e03_lightshade 14 3-11', 'item': ('storyitem_s3e03_lightshade', 5, '12')},
        'C': {'seq': 'S1-S4 S29@BRYN S30@BRYN S6-S18 S31 S19-S28', 'sector': 'BRYN', 'stage': (60329, 'MEER_HUMAN')},
        'E': {'seq': '1-8 14 10-13'}}},
    'S3E04_M01_Intro': {'ends': ['S3E04_M02_Book'], 'phases': {
        'A': {'seq': '1-9 14 11-13', 'extra': {'SEREUHA': '1'}},
        'B': {'seq': '1 9 4-7 10 8 11 12 13@MEER_HUMAN 14 15'},
        'D': {'seq': '2 S7-S12', 'black': True, 'extra': {'GERENS1': '1'}}}},
    'S3E04_M02_Book': {'ends': ['S3E04_M03_Fallen'], 'phases': {
        'A': {'seq': '1-15 18 19@BRYN', 'extra': {'GERENS1': '1'}},
        'B': {'seq': '1'},
        'D': {'seq': 'S1-S11', 'sector': 'CEARA'}}},
    # the Pontiff's Court at night: nobody to talk to in the NA; here through the bishop of the cathedral
    'S3E04_M03_Fallen': {'ends': ['S3E04_M04_Mercenary'], 'phases': {
        'A': {'talk': 'GILLESPIE', 'from': 'BLANK', 'black': True, 'seq': '1 2@BRYN 3 4 5@BRYN 6-10'}}},
    'S3E04_M04_Mercenary': {'ends': ['S3E04_M05_Past'], 'phases': {
        'A': {'seq': '1-4 18 6-13 14@BLAWIN 15-17'},
        'B': {'seq': '1-4 5@MEER_HUMAN 6 7 16 10 11@MEER_HUMAN 12 13 14@MEER_HUMAN 15'}}},
    'S3E04_M05_Past': {'ends': ['S3E04_M06_Shine'], 'phases': {
        'B': {'seq': '13-20 6-9 21 11 12'},
        'D': {'seq': 'S8-S11 S1-S7', 'sector': 'LUGH'}}},
    'S3E04_M06_Shine': {'ends': ['S3E04_M07_End'], 'phases': {'D': {'seq': '1-17 27 19-26'}}},
    'S3E04_M07_End': {'ends': ['S3E04_M08_End2'], 'phases': {
        # an old side mission (E6S_01_wooden) hides Nel from her building until it is played: Brakis, there
        # with her, opens the same scene
        'A': {'also': 'BARAX'}, 'C': {'seq': '1-9 10@NIEVE'}, 'D': {'seq': '1-13 14@NIEVE 15-17'}}},
    'S3E04_M08_End2': {'ends': ['S3E05_M01_Intro'], 'phases': {
        'D': {'seq': 'S1-S19 S20@MILLED_ROBE S21-S25', 'sector': 'LUGH'}}},
    'S3E05_M01_Intro': {'ends': ['S3E05_M02_Cheat'], 'phases': {'A': {'extra': {'BRYN': '1'}}}},
    'S3E05_M02_Cheat': {'ends': ['S3E05_M03_Sereuha'], 'phases': {
        'A': {'seq': '1-10 11 14 +storyitem_s3e05_document 13'}}},
    'S3E05_M03_Sereuha': {'ends': ['S3E05_M04_Forsaken'], 'phases': {
        'A': {'seq': '1-4 -storyitem_s3e05_document +storyitem_s3e05_document_sereuha 5'},
        'B': {'seq': '-storyitem_s3e05_document_sereuha 1'}}},
    'S3E05_M04_Forsaken': {'ends': ['S3E05_S01_Bryn', 'S3E05_M05_Statue'], 'phases': {
        'B': {'seq': 'S1-S15', 'sector': 'LAURYS'}}},
    'S3E05_M05_Statue': {'ends': ['S3E05_M06_Dislike'], 'phases': {
        'B': {'seq': 'S1@KNIGHT S2-S8 S13-S15 S10-S12', 'sector': 'GILLESPIE'}}},
    'S3E05_M06_Dislike': {'ends': ['S3E05_M07_Meet'], 'phases': {
        'A': {'seq': '1 2@BLAWIN 3-7'},
        'B': {'seq': '8 2 3 4@MARREC 5 9@MARREC 10@MARREC 7'}}},
    'S3E05_M07_Meet': {'ends': ['S3E06_M01_Intro'], 'phases': {
        'B': {'seq': 'S1@KNIGHT S2-S18', 'sector': 'SEREUHA'},
        'D': {'seq': 'S1-S14 S15@QUESTION S16-S20 S21@RESHAU S22-S27', 'sector': 'SEREUHA'}}},
    'S3E05_S01_Bryn': {'ends': [], 'phases': {
        'A': {'starts': ['S3E05_S01_Bryn_Support']},
        'B': {'seq': '-storyitem_s3e05_e01_sample 1', 'item': ('storyitem_s3e05_e01_sample', 1, '2'), 'closes': ['S3E05_S01_Bryn_Support']},
        'C': {'seq': '1 -questitem_s3e05_e01_erg 2-13', 'item': ('questitem_s3e05_e01_erg', 1, '14')}}},
    # the shining ground of the first map of the second battle (npc_script_additions.EYE): the dagger takes the sample
    'S3E05_S01_Bryn_Support': {'ends': [], 'hidden': True, 'phases': {
        'A': {'talk': 'BLANK', 'at': additions.EYE_LOCATION, 'seq': '1 +storyitem_s3e05_e01_sample'},
        'B': {'talk': 'BLANK', 'at': additions.EYE_LOCATION, 'seq': '1', 'stays': True}}},
    # The interlude between EP6 and EP7, lived as Ceara (`form`, npc_forms.py). The NA's scroll that runs through the story
    # (`story_auto_progress_skip_interlude`, sold and per account) does not exist here: skipping goes to EP7 at once.
    'S3EX01_M00_Interlude': {'ends': ['S3EX01_M01_Voice'], 'phases': {
        'A': {'seq': '1 ( 2 3@BLANK +polymorph_ceara_s3ex01 t1 | 4 5@BLANK ( 11 12@BLANK ( 2 >S3E07_M01_Intro | 4 10@BLANK ~ ) '
                     '| 15 16@BLANK ( 2 17@BLANK +polymorph_ceara_s3ex01 t1 | 4 10@BLANK ~ ) ) )'}}},
    'S3EX01_M01_Voice': {'ends': ['S3EX01_M02_Friction'], 'phases': {
        'A': {'seq': '1 2 3@BLANK 4@VOICE 5-22 t1'}, 'C': {'seq': 'S1-S4 S5@VOICE', 'sector': 'MARREC'}}},
    'S3EX01_M02_Friction': {'ends': ['S3EX01_M03_Blockade'], 'phases': {
        'A': {'seq': '1-28'}, 'B': {'seq': '1-20'},
        # the key names Neamhain, whose own block is a hero to hire: the voice of the rift has another
        'C': {'seq': '1-16 17@NEAMHAIN_BOSS 18-28'},
        'E': {'seq': 'S1@BLANK S2-S19', 'sector': 'BLAWIN'}}},
    'S3EX01_M03_Blockade': {'ends': ['S3EX01_M04_Breakthrough'], 'phases': {
        'C': {'seq': '1-6'}, 'D': {'seq': '1-8'}, 'G': {'seq': 'S1-S13', 'sector': 'MARREC'}}},
    'S3EX01_M04_Breakthrough': {'ends': ['S3EX01_M05_Persuade'], 'phases': {'G': {'seq': 'S1-S17', 'sector': 'BRYN'}}},
    'S3EX01_M05_Persuade': {'ends': ['S3EX01_M06_Choice'], 'phases': {
        'B': {'seq': '1-14 15@BLANK 16-51'},
        # one title or the other (421045, 421046): what the notes say
        'C': {'seq': '1-3 t1 t2 ( 4 5 ( 8 7@BLANK 9@BLANK ( 10 11 12 13 14-19 *421045 | 6 ~ ) | 6 ~ ) '
                     '| 20 21@BLANK ( 22 23@BLANK ( 24 25-28 13 14-19 *421046 | 6 ~ ) | 6 ~ ) )'},
        'E': {'seq': 'S1@SOLDIER_EX S2-S6', 'sector': 'SOLDIER_EX'}}},
    'S3EX01_M06_Choice': {'ends': ['S3EX01_M07_Chosen'], 'phases': {
        'B': {'seq': 'S1@SOLDIER_EX S2-S45', 'sector': 'SOLDIER_EX'},
        'D': {'seq': 'S1-S8 ( S9 S10-S23 S24@CEARA_EX S25-S48 S49@TWOMACHA S50 | S51 S52@CEARA_EX S11-S23 S24@CEARA_EX S25-S48 S49@TWOMACHA S50 )',
              'sector': 'MEER_HUMAN'}}},
    'S3EX01_M07_Chosen': {'ends': ['S3EX01_M08_Intersection'], 'phases': {
        'B': {'seq': 'S1@VOICE S2@VOICE S3-S11', 'sector': 'VOICE'}}},
    'S3EX01_M08_Intersection': {'ends': ['S3E07_M01_Intro'], 'phases': {
        'C': {'seq': 'S1-S11', 'sector': 'CEARA'}}},
    # EP6, Berbhe
    'S3E06_M01_Intro': {'ends': ['S3E06_M02_Test'], 'phases': {
        'A': {'main': 'BLANK', 'seq': '6 7 8 2 3 4 9 10 11',
              'extra': {'BERBHE_BLACKSMITH': '1@BLANK 2', 'BERBHE_INN': '1@BLANK 2', 'BERBHE_TEMPLE': '1@BLANK 2'}},
        'B': {'main': 'BLANK', 'moves': [('S3E06_Goodbye_Berbhe', 'B')]},
        'B4': {'seq': '1-5 6@SEREUHA 7 8@SEREUHA 9-18', 'moves': [('S3E06_Goodbye_Berbhe', 'C')]}}},
    'S3E06_M02_Test': {'ends': ['S3E06_M03_Vanish'], 'phases': {
        'A': {'seq': '1-18 19@SEREUHA 20-25 26@JORNIN'},
        'C': {'seq': '1 -questitem_s3e06_rustyshade 4 5 6 +storyitem_s3e06_remu_temp', 'item': ('questitem_s3e06_rustyshade', 1, '3')},
        'D': {'seq': '-storyitem_s3e06_remu_temp 1-25', 'moves': [('S3E06_Goodbye_Berbhe', 'D')]}}},
    'S3E06_M03_Vanish': {'ends': ['S3E06_M04_Truth'], 'phases': {
        'A': {'seq': '1 38 39 3-37'}, 'E': {'seq': 'S1 S2', 'sector': 'HARKISH'}}},
    'S3E06_M04_Truth': {'ends': ['S3E06_M05_Doubt'], 'phases': {
        'B': {'seq': 'S1-S9', 'sector': 'GERTRUD'},
        'C': {'closes': ['S3E06_Goodbye_Gertrud']},
        'D': {'extra': {'GERTRUD': '1@BLANK'}, 'moves': [('S3E06_Goodbye_Berbhe', 'C')]}}},
    'S3E06_M05_Doubt': {'ends': ['S3E06_M06_Leak'], 'phases': {
        'A': {'seq': '1-17 18@MACHINA 19', 'extra': {'GERTRUD': '1@BLANK'}},
        'B': {'seq': '1 -questitem_s3e06_gert_potion 2-7', 'item': ('questitem_s3e06_gert_potion', 1, '8')},
        'C': {'seq': '1-13 14@MACHINA 15 16@MACHINA'},
        'D': {'seq': '1-6 7@RESHAU 8-17'}}},
    'S3E06_M06_Leak': {'ends': ['S3E06_M07_Silence'], 'phases': {
        'A': {'extra': {'GERTRUD': '1@BLANK'}}, 'B': {'extra': {'GERTRUD': '1@BLANK'}},
        'C': {'extra': {'GERTRUD': '1@BLANK'}},
        'E': {'seq': '2 +storyitem_s3e06_luggage', 'extra': {'GERTRUD': '1'}}}},
    'S3E06_M07_Silence': {'ends': ['S3E06_S01_W_Expectation', 'S3E06_S02_Caithlean_Request', 'S3E06_M08_Spread'], 'phases': {
        'A': {'seq': '1 -storyitem_s3e06_luggage 2-6', 'extra': {'GERTRUD': '1'}},
        'C': {'seq': '1-8 9@GERTRUD 10-12 13@GERTRUD 14 15@GERTRUD 16'}}},
    'S3E06_M08_Spread': {'ends': ['S3E06_S03_Reshau_Belief', 'S3E06_M09_Trust'], 'phases': {}},
    'S3E06_M09_Trust': {'ends': ['S3E06_M10_Will'], 'phases': {'B': {'seq': 'S1-S9 S11-S13', 'sector': 'SIXEYE'}}},
    'S3E06_M10_Will': {'ends': ['S3E06_M11_End'], 'phases': {
        'C': {'seq': 'S1-S7 +storyitem_s3e06_perfectshade S8', 'sector': 'GERTRUD'},
        'D': {'seq': '-storyitem_s3e06_perfectshade 1-3 +storyitem_s3e06_lemu_perfect',
              'moves': [('S3E06_Goodbye_Berbhe', 'D')]}}},
    'S3E06_M11_End': {'ends': ['S3E06_S04_Romu_Request', 'S3E06_S06_Fury_Gone', 'S3E06_S08_Habitant', 'SuicideSquad_M01_Invisible'],
                      'phases': {'A': {'seq': '1-3 -storyitem_s3e06_lemu_perfect 4-13'}}},
    'S3E06_S01_W_Expectation': {'ends': [], 'phases': {
        'A': {'moved': ('RESHAU_STORE', None, '1-11')},
        'C': {'seq': '1-19'}, 'D': {'seq': '1 -questitem_s3e06_manes 2-11', 'item': ('questitem_s3e06_manes', 1, '12')}}},
    'S3E06_S02_Caithlean_Request': {'ends': [], 'phases': {
        'D': {'seq': 'S1@BLANK S2 S3', 'sector': 'CAITHLEANN'}, 'F': {'seq': 'S1-S4', 'sector': 'CAITHLEANN'},
        'H': {'seq': 'S1 S2', 'sector': 'CAITHLEANN'},
        'I': {'seq': '1 2 -storyitem_s3e06_cook_3 3-16', 'item': ('storyitem_s3e06_cook_3', 1, '17')}}},
    'S3E06_S03_Reshau_Belief': {'ends': [], 'phases': {
        'A': {'seq': '1 2 3@RESHAU 4@RESHAU 5 6@RESHAU 7-11 12@RESHAU 13-31 32@RESHAU 33'},
        'B': {'seq': '1 -questitem_s3e06_cichol_1 -questitem_s3e06_cichol_2 -questitem_s3e06_cichol_3 2',
              'extra': {'MACHINA': '1', 'REMU': '1'}, 'item': ('questitem_s3e06_cichol_1', 1, '3'),
              'with': ('questitem_s3e06_cichol_2', 'questitem_s3e06_cichol_3')},
        'C': {'seq': '1-3 4@BLANK 5', 'moved': ('RESHAU_STORE', '1-7', '4@BLANK 5')}}},
    'S3E06_S04_Romu_Request': {'ends': ['S3E06_S05_Remu_Doll'], 'phases': {
        'A': {'seq': '1 2 13 4-7 14 9-12'}, 'B': {'seq': '1 -questitem_s3e06_lightshade 2-8', 'item': ('questitem_s3e06_lightshade', 1, '9')}}},
    'S3E06_S05_Remu_Doll': {'ends': [], 'phases': {
        'A': {'main': 'REMU', 'extra': {'CAITHLEANN': '1', 'JORNIN': '1 2', 'MACHINA': '1', 'RESHAU': '1 2', 'ROMU': '1 2'}},
        'C': {'seq': 'S1@BLANK S2-S5', 'sector': 'REMU'}}},
    'S3E06_S06_Fury_Gone': {'ends': [], 'phases': {
        'A': {'moved': ('RESHAU_STORE', '1', '3-9')},
        'B': {'talk': 'RESHAU', 'seq': '1-3', 'moved': ('RESHAU_STORE', None, '1-3'), 'visit': ('CAITHLEANN', 'GERTRUD', 'JORNIN', 'MACHINA', 'ROMU'), 'before': '4-6'}}},
    'S3E06_S08_Habitant': {'ends': [], 'phases': {'B': {'seq': '1-11 13'}, 'D': {'seq': '2-10'}}},
    # the rift in the square of Berbhe; its battle ends in the room of the boss, where the rift is looked into
    'SuicideSquad_M01_Invisible': {'ends': ['SuicideSquad_M02_Pollution'], 'phases': {
        'E': {'opens': ('A', 1), 'seq': '( 1 3 | 2 3 )'}}},
    'SuicideSquad_M02_Pollution': {'ends': ['SuicideSquad_M03_Friction'], 'phases': {
        'C': {'moved': ('RESHAU_STORE', None, '1')}}},
    'SuicideSquad_M03_Friction': {'ends': ['S3EX01_M00_Interlude'], 'phases': {
        'F': {'talk': 'CAITHLEANN', 'seq': 'S1@VOICE S2 S3 S4@NEAMHAIN_BOSS S5 S6@NEAMHAIN_BOSS', 'stage': (16099, 'VOICE'),
              'missed': '1@NEAMHAIN_BOSS'},
        # 1, 2 and 4 to 6 are about M04_Pulldown
        'G': {'seq': '3'}}},
    # EP7, Berbhe and Donegal
    'S3E07_M01_Intro': {'ends': ['S3E07_M02_Inside'], 'phases': {
        # Ceara sleeps at the inn (her own NPC is in Colhen)
        'A': {'talk': 'CAITHLEANN', 'from': 'CEARA'},
        'D': {'seq': '4 2 3'}, 'E': {'seq': '1-17', 'moves': [('S3E06_Goodbye_Berbhe', 'E')]}}},
    'S3E07_M02_Inside': {'ends': ['S3E07_M03_GoOut'], 'phases': {
        'A': {'seq': '1-8'},
        'D': {'seq': 'S1-S16', 'sector': 'RUDEREK', 'moves': [('S3E07_Goodbye_Berbhe_Knights', 'C')]}}},
    'S3E07_M03_GoOut': {'ends': ['S3E07_M04_Reunion'], 'phases': {
        'A': {'seq': '1-9 23 11-22'}, 'C': {'moves': [('S3E07_Goodbye_Berbhe_Knights', 'D'),
                                                      ('S3E06_Goodbye_Berbhe', 'F')]}}},
    'S3E07_M04_Reunion': {'ends': ['S3E07_S02_Crystal_Eternal', 'S3E07_M05_Ice'], 'phases': {
        'B': {'seq': '25 1 2 26 4 27 28@BRYN_BERBE 29 30@BRYN_BERBE 7-24'},
        'B1': {'seq': '22 1 23 24 2 25@BRYN_BERBE 3 4 6@BRYN_BERBE 7@BRYN_BERBE 8-21'},
        'C': {'seq': '1-3 5 4 6-11 12@ENOK 13 14 +storyitem_s3e07_tester'},
        'E': {'seq': '-storyitem_s3e07_tester 1-3'}}},
    'S3E07_M05_Ice': {'ends': ['S3E07_S04_Two_Legions', 'S3E07_M06_Unrest'], 'phases': {'A': {'seq': '1 15-18 6-14'}}},
    'S3E07_M06_Unrest': {'ends': ['S3E07_S01_Guardian_Winter', 'S3E07_M07_Conflict'], 'phases': {
        'B': {'seq': '1-6 7@MARREC 8 9'},
        'C': {'seq': '1-11 12 13@CEARA_BERBE 28 29 16 30 18 31 20 21 33-35 26 36-38',
              'moves': [('S3E07_Goodbye_Berbhe_Knights', 'E')]},
        'D': {'seq': '1-8 9@ROMU 10-13 14@ROMU 15 16@ROMU'},
        'F': {'seq': 'S1-S3 S11 S5 S12 S13 S18 S19 S15 S16 S10 S17', 'sector': 'REMU'}}},
    'S3E07_M07_Conflict': {'ends': ['S3E07_S05_Gunfiring', 'S3E07_S03_Footstep', 'S3E07_M08_Burst'], 'phases': {
        'A': {'seq': '1-9 29-32 33@MARREC 34 35@MARREC 11-13 36 37 15-19 38 21-25 28'},
        'B': {'seq': '1 2@GILLESPIE 3-27'},
        'D': {'seq': 'S1 +storyitem_s3e07_core S2-S20 S22', 'sector': 'BLANK'},
        'E': {'seq': '1 -storyitem_s3e07_core 2-6 12 8-10 13'},
        'F': {'seq': '18-20 21@BRYN_BERBE 22 2-17'}}},
    'S3E07_M08_Burst': {'ends': ['S3E07_M09_End'], 'phases': {
        'A1': {'seq': '1 2@GILLESPIE 3 4@GILLESPIE 5@GILLESPIE'},
        'C': {'seq': 'S1-S10 S13 S12', 'sector': 'RONAUN'}}},
    'S3E07_M09_End': {'ends': ['S3E08_M01_Omen'], 'phases': {
        'B': {'seq': '1 2@GILLESPIE 3@GILLESPIE'}, 'B1': {'seq': '1-12 13@RUDEREK_BERBE 14 15'},
        'C': {'seq': '1-9 17 11-16'}}},
    'S3E07_S01_Guardian_Winter': {'ends': [], 'phases': {'B': {'seq': 'S1-S10', 'sector': 'DEATHFREEZE'}}},
    'S3E07_S02_Crystal_Eternal': {'ends': [], 'phases': {
        'B': {'seq': '1-5 -questitem_s3e07_s02_piece 6 +storyitem_s3e07_s02_whole 7-10',
              'item': ('questitem_s3e07_s02_piece', 20, '11')},
        'D': {'seq': 'S1-S9 -storyitem_s3e07_s02_whole', 'sector': 'BLANK'}}},
    'S3E07_S03_Footstep': {'ends': [], 'phases': {'F': {'seq': 'S1@BLANK S2-S9 S10@BLANK S11 S12', 'sector': 'CEARA'}}},
    'S3E07_S04_Two_Legions': {'ends': [], 'phases': {
        'A': {'seq': '1-3 4@SOLDIER_EX'},
        'B': {'seq': '1 2 -questitem_s3e07_s04_whole 3@SOLDIER_EX 4-9', 'item': ('questitem_s3e07_s04_whole', 1, None)}}},
    'S3E07_S05_Gunfiring': {'ends': [], 'phases': {}},
    # EP8, the episode (S3EP8) and its extra (S3EP8_EX): the NA counts them apart, the story goes straight on
    'S3E08_M01_Omen': {'ends': ['S3E08_M02_Heresy'], 'phases': {
        'C': {'seq': '-storyitem_dullahan_01 1-9', 'item': ('storyitem_dullahan_01', 1, '10')}}},
    'S3E08_M02_Heresy': {'ends': ['S3E08_M03_Wind'], 'phases': {
        'A': {'seq': '1-21 22@BLANK 23-28'},
        'E': {'seq': 'S1@BLANK S2-S4', 'sector': 'S3EP8_CLAIRE', 'stage': (17069, 'S3EP8_CLAIRE')}}},
    'S3E08_M03_Wind': {'ends': ['S3E08_M04_Investigation'], 'phases': {'B': {'seq': '1-5 6@S3EP8_CLAIRE 7-24'}}},
    'S3E08_M04_Investigation': {'ends': ['S3E08_M05_Execute'], 'phases': {
        'C': {'seq': 'S1@BLANK S2-S5 S6@BLANK', 'sector': 'BRYN', 'stage': (17059, 'BRYN')}}},
    'S3E08_M05_Execute': {'ends': ['S3E08_M06_Magus'], 'phases': {}},
    'S3E08_M06_Magus': {'ends': ['S3E08_M07_Dogma'], 'phases': {
        # the cameras of 3_23_ending: the place, the remnant (17109 shows it), the sky. When each comes is ours
        'C': {'seq': '!trigger_select_camera1 S1@BLANK S2 S3 !trigger_select_camera2 S4-S12 !trigger_select_camera3 S13-S20',
              'sector': 'BRYN_BERBE', 'stage': (17109, 'BRYN_BERBE'), 'missed': '1-5'}}},
    'S3E08_M07_Dogma': {'ends': ['S3E08_M08_Heretics'], 'phases': {
        # the cameras of 3_24_ending on the Morrighan and the sword in her hands, Fragarach, while she blesses it. The
        # order is the map's names; when each comes is ours, from the lines
        'B': {'seq': 'S1@BLANK S2 !trigger_camera_morrigan1 S3-S11 !trigger_camera_morrigan2 !trigger_S3EP8_sword_on S12-S16 '
                     '!trigger_S3EP8_sword_off S17 !trigger_camera_off_morrigan S18', 'sector': 'S3EP8_MORRIGHAN', 'stage': (18109, 'S3EP8_MORRIGHAN'), 'missed': '1'}}},
    'S3E08_M08_Heretics': {'ends': ['S3E08_EX_M01_Eyewitness'], 'phases': {
        # 21 is the later version of 7, and 23 of 20
        'B': {'seq': '1-6 21 8-18 19@MARREC 22 23@BLANK'}}},
    'S3E08_EX_M01_Eyewitness': {'ends': ['S3E08_EX_M02_Evidence'], 'phases': {
        'A': {'seq': '1-14 15@MARREC 16-20'},
        'D': {'seq': 'S1@BLANK S2-S6', 'sector': 'MARREC', 'stage': (16039, 'MARREC')}}},
    'S3E08_EX_M02_Evidence': {'ends': ['S3E08_EX_M03_Roundabout'], 'phases': {}},
    'S3E08_EX_M03_Roundabout': {'ends': ['S3E08_EX_M04_BehindStage'], 'phases': {
        'F': {'seq': 'S1@BLANK S2-S7', 'sector': 'BRYN', 'stage': (18019, 'BRYN')}}},
    'S3E08_EX_M04_BehindStage': {'ends': ['S3E08_EX_S01_Arcana', 'S3E09_M01_Intro'], 'phases': {
        'B': {'seq': 'S1@BLANK S2-S17 S18@S3EP8_EX_CEARA_MACHA S19-S38 S39@BLANK S40@BLANK +storyitem_s3e08_ex_arcana_01 S41 S42',
              'sector': 'BRYN', 'stage': (18209, 'BRYN')}}},
    'S3E08_EX_S01_Arcana': {'ends': [], 'phases': {
        'A': {'seq': '1 2 -storyitem_s3e08_ex_arcana_01 3-5'},
        'B': {'seq': '1 -questitem_s3e08_ex_arcana_01 2-8', 'item': ('questitem_s3e08_ex_arcana_01', 5, '9')}}},
    # EP9, Aidan. It goes on from the extra episode: its first talks speak of the way back from Jardin (EX_M03, M04) and
    # of Ceara seen there. The spots and the triggers (Cichol's statue, his and Morrighan's shadows, the feather) are the
    # maps'; which battle each map belongs to and when each trigger is touched are ours, from the lines.
    'S3E09_M01_Intro': {'ends': ['S3E09_M01_Favor'], 'phases': {
        'A': {'extra': {'CEARA': '1'}},
        'E': {'seq': 'S1@BLANK S2-S26', 'sector': 'MACHINA', 'stage': (60919, 'MACHINA'), 'missed': '1 2'}}},
    'S3E09_M01_Favor': {'ends': ['S3E09_M02_Captive'], 'phases': {
        'A': {'seq': '1 2@S3EP8_SOLDIER_CHUCH 3-14 15@BLANK 16-21 22@MACHINA 23-29 30@BRYN_BERBE 31-35 36@BRYN_BERBE 37'},
        'C': {'seq': 'S1@BLANK S2-S12', 'sector': 'BRYN_BERBE', 'stage': (60929, 'BRYN_BERBE')},
        'D': {'seq': '1-9 10@RONAUN_BERBE'}}},
    'S3E09_M02_Captive': {'ends': ['S3E09_M03_Mist'], 'phases': {
        'B': {'seq': 'S1@BLANK S2-S7', 'sector': 'RONAUN_BERBE', 'stage': (19019, 'RONAUN_BERBE'), 'missed': '1'}}},
    'S3E09_M03_Mist': {'ends': ['S3E09_M04_Struggle'], 'phases': {
        'B': {'seq': '!trigger_cichol_statue_normal S1@BLANK S2-S8 !trigger_cichol_real_on S9-S17 !trigger_cichol_real_off S18-S25',
              'sector': 'CICHOL', 'stage': (19029, 'RONAUN_BERBE'), 'missed': '1'}}},
    'S3E09_M04_Struggle': {'ends': ['S3E09_M05_Cause'], 'phases': {
        'B': {'seq': 'S1@BLANK S2-S26', 'sector': 'RONAUN_BERBE', 'stage': (19039, 'RONAUN_BERBE')}}},
    'S3E09_M05_Cause': {'ends': ['S3E09_M06_Shelter'], 'phases': {
        'B': {'seq': 'S1-S9 !trigger_cichol_on !trigger_morrighan_on S10-S30 !trigger_morrighan_off S31 !trigger_cichol_off S32-S37',
              'sector': 'BLANK', 'stage': (19049, 'BRYN_BERBE'), 'missed': '1 2@BLANK 3@S3EP9_ILLUSION_CICHOL 4'}}},
    'S3E09_M06_Shelter': {'ends': ['S3E09_M07_Guide'], 'phases': {
        'B': {'seq': 'S1@BLANK S2-S44', 'sector': 'SPINOS', 'stage': (19059, 'RONAUN_BERBE')}}},
    # back at the entrance, where the others stayed: the map of the first battle
    'S3E09_M07_Guide': {'ends': ['S3E09_M08_Collide'], 'phases': {
        'B': {'seq': 'S1@BLANK S2-S25', 'sector': 'SEREUHA', 'stage': (19069, 'MACHINA'), 'missed': '1'}}},
    'S3E09_M08_Collide': {'ends': ['S3E09_M09_Oblivion'], 'phases': {
        # 21 is the later version of 4 and 5
        'B': {'seq': '!trigger_cichol_statue_broken S1-S3 S21 S6 S7 !trigger_cichol_on !trigger_morrighan_on S8-S15 '
                     '!trigger_morrighan_off !trigger_cichol_off S16-S20',
              'sector': 'BLANK', 'stage': (19028, 'BRYN_BERBE'), 'missed': '1-3'}}},
    'S3E09_M09_Oblivion': {'ends': ['S3E09_M10_End'], 'phases': {
        'B': {'seq': 'S1-S5 !trigger_cichol_on !trigger_morrighan_on S6-S16 !trigger_morrighan_off !trigger_cichol_off S17-S22 S23@BRYN_BERBE S24 S25',
              'sector': 'BLANK', 'stage': (19079, 'BRYN_BERBE'), 'missed': '1-3'}}},
    'S3E09_M10_End': {'ends': ['S3E09_M11_Epilogue'], 'phases': {
        'B': {'seq': 'S1@BLANK S2 S3 !trigger_cichol_real_on S4-S22 !trig_show_feather S23-S28 !trigger_cichol_real_off !trig_show_feather_pc S29-S36',
              'sector': 'CICHOL', 'stage': (19109, 'BRYN_BERBE'), 'missed': '1'}}},
    # the moon that turns red is the NA's picture (npc_background/s3ep9_moon1, moon2)
    'S3E09_M11_Epilogue': {'ends': ['SuicideSquad_lv2_M01_Intro'], 'phases': {
        'B': {'seq': 'S1@BLANK S2-S23 S24@BRYN_BERBE S25-S34 %s3ep9_moon1 S35@S3EP8_CLAIRE %s3ep9_moon2 S36 % S37@BLANK',
              'sector': 'SEREUHA', 'stage': (19068, 'SEREUHA')}}},
    'SuicideSquad_lv2_M01_Intro': {'ends': ['SuicideSquad_lv2_M02_Jamaisvu'], 'phases': {}},
    'SuicideSquad_lv2_M02_Jamaisvu': {'ends': ['SuicideSquad_lv2_M03_SecondMoon'], 'phases': {
        'B': {'seq': '1-15 16@VOICE 17 18@VOICE 19 20@VOICE 21 22@VOICE 23-31 32@SS_LV2_BALOR 33 34@SS_LV2_BALOR 35-52'}}},
    'SuicideSquad_lv2_M03_SecondMoon': {'ends': [], 'phases': {
        'C': {'seq': 'S1@BLANK S2-S12 t1', 'sector': 'BRYN_BERBE', 'stage': (60939, 'BRYN_BERBE'), 'missed': '1 2 t1'}}},
    # 23 is the later version of 20 and 21, from when the entrance needed a pass
    'ADD_EqualQuest': {'ends': [], 'phases': {
        'A': {'seq': '1-17 18@AIDAN 19 23@AIDAN 22'},
        'B': {'seq': '1-3 5-9 13 11 12'},  # 13, the later version of 10
        'C': {'seq': '1-8 *420927', 'item': ('equalquest_stamp', 1, '9 11')}}},
    # A: the lines that name Ein Lacher, or the last ones; B: what each medal is for, and the medal
    'EqualQuest_gold': {'ends': [], 'phases': {
        'A': {'seq': '1 3 6 8 t4'}, 'B': {'seq': '3 +randomitem_pattern_equalquest_gold 5', 'titled': (420872, '4 t1')}}},
    'EqualQuest_silver': {'ends': [], 'phases': {
        'A': {'seq': '1 5 6 4 8 9 t4'}, 'B': {'seq': '4 +randomitem_pattern_equalquest_silver 3', 'titled': (420873, '5 t1')}}},
    'EqualQuest_bronze': {'ends': [], 'phases': {
        'A': {'seq': '1 5-9 t4'}, 'B': {'seq': '4 +randomitem_pattern_equalquest_bronze 3', 'titled': (420874, '5 t1')}}},
}

KEPT = ('S3E03_M01_Intro', 'S3E03_M02_Summon', 'S3E03_M03_Bryn', 'S3E03_M04_Collapse')
HANGUL = re.compile('[\u1100-\u11ff\u3130-\u318f\uac00-\ud7a3]')

# Hidden lines that keep an NPC out of Berbhe until the story brings it (the NA's own names and phases; as the 1.69's
# S3E00_GoodByeMeer): opened at login, moved by the scenes above. Line -> (feature, phase -> absent NPCs).
KNIGHTS = ('RUDEREK_BERBE', 'RONAUN_BERBE', 'CEARA_BERBE', 'MEER_BERBE', 'BRYN_BERBE', 'ENOK')
# Berbhe is empty until the story gets there: the buildings answer (`BERBHE_*`, "(No one seems to be here.)"), then the
# inn, then everybody. In EP7 Lechaud leaves the temple for the store (the goals of three EP6 side stories say so), and
# the temple is empty until Enok takes it. D is a phase of the NA whose difference from C the client does not show.
RESIDENTS = ('JORNIN', 'MACHINA', 'CAITHLEANN', 'ROMU', 'REMU', 'RESHAU')
HOUSES = ('BERBHE_BLACKSMITH', 'BERBHE_INN', 'BERBHE_STORE', 'BERBHE_TEMPLE')
PRESENCE = {
    'S3E06_Goodbye_Berbhe': ('S3EP6_X1', {
        'A': (*RESIDENTS, 'RESHAU_STORE'), 'B': (*(r for r in RESIDENTS if r != 'CAITHLEANN'), 'RESHAU_STORE', 'BERBHE_INN'),
        'C': (*HOUSES, 'RESHAU_STORE'), 'D': (*HOUSES, 'RESHAU_STORE'),
        'E': ('RESHAU', *(h for h in HOUSES if h != 'BERBHE_TEMPLE')), 'F': ('RESHAU', *HOUSES)}),
    'S3E06_Goodbye_Gertrud': ('S3EP6_X1', {'A': ('GERTRUD',)}),
    'S3E07_Goodbye_Berbhe_Knights': ('S3EP7', {'A': KNIGHTS, 'C': ('CEARA_BERBE', 'MEER_BERBE', 'BRYN_BERBE', 'ENOK'),
                                               'D': ('CEARA_BERBE',), 'E': ()}),
}

# Drops of the items a playable phase asks for (StoryLineDropItemInfo; the NA's rows were server data). Where the item
# falls is in the goal's text; amounts as the 1.69's `storyitem_s3e03_lightshade` row (several) or one in one try.
DROPS = (
    ('S3E05_S01_Bryn', 'C', 'quest_mountain', '^npc_gremlin2 .*', 'questitem_s3e05_e01_erg', 1, 30, 50),
    ('S3E06_M02_Test', 'C', 'quest_s3_ep6_captain_free_battle', '^npc_.*', 'questitem_s3e06_rustyshade', 1, 30, 50),
    ('S3E06_M05_Doubt', 'B', 'quest_s3_ep6_cook_free_battle', '^npc_kobold cook$', 'questitem_s3e06_gert_potion', 1, 100, 1),
    ('S3E06_S01_W_Expectation', 'D', None, '^npc_priest manes_named$', 'questitem_s3e06_manes', 1, 100, 1),
    ('S3E06_S01_W_Expectation', 'D', 'quest_s3_ep6_captain_free_battle', '^npc_goblin captain$', 'questitem_s3e06_manes', 1, 100, 1),
    # the cask the cook had: in the battle the story sends to, or again when it was missed
    ('S3E06_S02_Caithlean_Request', 'G', 'quest_s3_ep6_cook_free_battle', '^npc_kobold cook$', 'storyitem_s3e06_cook_3', 1, 100, 1),
    ('S3E06_S02_Caithlean_Request', 'I', 'quest_s3_ep6_cook_free_battle', '^npc_kobold cook$', 'storyitem_s3e06_cook_3', 1, 100, 1),
    ('S3E06_S03_Reshau_Belief', 'B', 'quest_s3_ep6_captain_free_battle', '^npc_goblin captain$', 'questitem_s3e06_cichol_1', 1, 100, 1),
    ('S3E06_S03_Reshau_Belief', 'B', 'quest_s3_ep6_special_forces_free_battle', '^npc_goblin special_forces$', 'questitem_s3e06_cichol_2', 1, 100, 1),
    ('S3E06_S03_Reshau_Belief', 'B', 'quest_s3_ep6_sixeye_free_battle', '^npc_ogre sixeye$', 'questitem_s3e06_cichol_3', 1, 100, 1),
    ('S3E06_S04_Romu_Request', 'B', 'quest_s3_ep6_captain_free_battle', '^npc_.*', 'questitem_s3e06_lightshade', 1, 30, 50),
    ('S3E07_S02_Crystal_Eternal', 'B', None, '^npc_deathfreeze .*', 'questitem_s3e07_s02_piece', 20, 100, 50),
    ('S3E07_S04_Two_Legions', 'B', None, '^npc_deathfreeze (dubanak|arcbard)$', 'questitem_s3e07_s04_whole', 1, 100, 1),
    # the seal the Dullahan carried: in the battle the story sends to, or again when it was missed
    ('S3E08_M01_Omen', 'B', 'quest_s3_ep7_dullahan', '^npc_dullahan .*', 'storyitem_dullahan_01', 1, 100, 1),
    ('S3E08_M01_Omen', 'C', 'quest_s3_ep7_dullahan', '^npc_dullahan .*', 'storyitem_dullahan_01', 1, 100, 1),
    ('S3E08_EX_S01_Arcana', 'B', 'quest_s3_ep8_extra_arcana', '^npc_arcana .*', 'questitem_s3e08_ex_arcana_01', 5, 100, 50),
)


class StoryError(ValueError):
    pass


def text_tokens(path: Path) -> dict[str, str]:
    raw = path.read_bytes()
    text = raw.decode('utf-16') if raw[:2] in (b'\xff\xfe', b'\xfe\xff') else raw.decode('utf-8', 'replace')
    out: dict[str, str] = {}
    for key, value in TOKEN_LINE.findall(text):
        out.setdefault(key.upper(), value)
    return out


def phase_lines(tokens: dict[str, str], line: str, phase: str) -> dict[str | None, dict[int, tuple[str, str]]]:
    """NPC (None: the scene after the battle) -> number -> (key, tail: the speaker, BTN or empty)."""
    prefix = KEY.format(line=line.upper(), phase=phase)
    out: dict = collections.defaultdict(dict)
    for key in tokens:
        if not key.startswith(prefix) or key.startswith(prefix + 'GOAL_'):
            continue
        found = PHASE_KEY.fullmatch(key[len(prefix):])
        if not found:
            raise StoryError(f'Unreadable story key {key}')
        npc, number, tail = found['npc'] or (found['note'] and NOTE), int(found['n']), found['tail'] or ''
        # GERENS1_10: the lazy name stops at GERENS when a digit follows; no NPC name ends in a separator
        out[npc][number] = (key, tail)
    return dict(out)


def goal_key(tokens: dict[str, str], line: str, phase: str) -> str:
    """The phase's goal: the last revision in English, else the client's own phase text."""
    if (line, phase) in GOAL_AS:
        return GOAL_AS[line, phase]
    prefix = KEY.format(line=line.upper(), phase=phase) + 'GOAL_'
    numbers = sorted(int(k[len(prefix):]) for k in tokens if k.startswith(prefix) and k[len(prefix):].isdigit()
                     and not HANGUL.search(tokens[k]))
    if numbers:
        return f'{prefix}{numbers[-1]}'
    return f'GAMEUI_HEROES_STORY_{line.upper()}_{phase}_PHASETEXT'


# goals whose NA text sends the player to a storyline this laboratory does not have (M04_Pulldown): the NA's own shorter one
GOAL_AS = {('SuicideSquad_M03_Friction', 'G'): 'GAMEUI_HEROES_STORY_SUICIDESQUAD_M03_FRICTION_G_ACTION0'}
# phases the NA has no goal text for (a hidden line: nobody reads it): the line's first goal
NO_GOAL = {'S3E05_S01_Bryn_Support': ('B',)}


STEP = re.compile(r'!(?P<touch>\w+)|%(?P<back>\w*)|(?P<give>\+[\w]+)|(?P<title>\*\d+)|t(?P<tele>\d+)|(?P<take>-[a-z]\w+)|(?P<s>S?)(?P<a>\d+)(?:-S?(?P<b>\d+))?(?:@(?P<who>\w+))?')


def steps(seq: str) -> list[tuple]:
    """`1-3 S4@NPC +item -item *title t1` -> ('line', sector, number, speaker) | ('give', item) | ('take', item) |
    ('title', id) | ('telepathy', number: a note on the screen, from the NPC's own `_TELEPATHY` lines).
    `!trigger`: touches a trigger of the map a staged talk is in (its cameras, its props) -> ('touch', name); the talk
    told in town leaves it out.
    `%name`: the NA's picture npc_background/name.jpg behind the talk, `%` alone takes it away -> ('back', name or '').
    `( 4 5 | 6 7 )`: a choice, each branch opened by its first line (a button) -> ('choice', [steps, ...]). It ends the
    talk: what follows for both is written in both. A branch ends as the phase does, `~` leaves without moving the
    story, `>LINE` completes the storyline and starts that one."""
    words = seq.split()

    def read(at: int, inside: bool) -> tuple[list[tuple], int]:
        out: list[tuple] = []
        while at < len(words) and words[at] not in ('|', ')'):
            word = words[at]
            at += 1
            if word == '(':
                branches = []
                while True:
                    branch, at = read(at, True)
                    branches.append(branch)
                    if at >= len(words):
                        raise StoryError(f'Open choice in {seq!r}')
                    at += 1
                    if words[at - 1] == ')':
                        break
                if len(branches) < 2 or not all(branch and branch[0][0] == 'line' for branch in branches):
                    raise StoryError(f'Choice without branches in {seq!r}')
                out.append(('choice', branches))
                if at < len(words) and words[at] not in ('|', ')'):
                    raise StoryError(f'Steps after a choice in {seq!r}')
            elif word == '~':
                out.append(('leave',))
            elif word[0] == '>':
                out.append(('jump', word[1:]))
            else:
                out += one(word)
        if at < len(words) and not inside:
            raise StoryError(f'Choice closed without opening in {seq!r}')
        return out, at

    def one(word: str) -> list[tuple]:
        found = STEP.fullmatch(word)
        if not found:
            raise StoryError(f'Unreadable step {word!r}')
        if found['touch']:
            return [('touch', found['touch'])]
        if found['back'] is not None:
            return [('back', found['back'])]
        if found['give']:
            return [('give', found['give'][1:])]
        if found['take']:
            return [('take', found['take'][1:])]
        if found['title']:
            return [('title', found['title'][1:])]
        if found['tele']:
            return [('telepathy', int(found['tele']))]
        first, last = int(found['a']), int(found['b'] or found['a'])
        if last < first:
            raise StoryError(f'Backward range {word!r}')
        return [('line', bool(found['s']), n, found['who']) for n in range(first, last + 1)]

    return read(0, False)[0]


def flat(items: list[tuple]) -> list[tuple]:
    """The steps of every branch."""
    return [one for i in items for one in ([j for branch in i[1] for j in flat(branch)] if i[0] == 'choice' else [i])]


class Script:
    """The command ids of one storyline (the server refuses an id twice in a line)."""

    def __init__(self) -> None:
        self.count = 0

    def command(self, name: str, arg1: str | None = None, arg2: str | None = None) -> list:
        self.count += 1
        attrs = {'id': f'{name}_{self.count}'}
        if arg1 is not None:
            attrs['arg1'] = arg1
        if arg2 is not None:
            attrs['arg2'] = arg2
        return NODE(name, attrs)

    def conversation(self, npc: str, items: list[tuple], ending: Callable[[str | None], list], reveal: bool = False, black: bool = False) -> list:
        """The Do of a talk opened by `npc`: the lines with the speaker changes, a line's button opening the rest of
        the talk inside itself (as every Season 3 script of the 1.69), then `ending`, asked for once per end of the
        talk (a command id is never repeated in a line): with None, or with the storyline a branch jumps to.
        items: ('say', speaker, key), ('button', key), ('give', item), ('take', item), ('title', id),
        ('telepathy', key), ('touch', trigger), ('back', picture or ''), ('choice', [items, ...]), ('leave',), ('jump', line)."""
        def part(items: list[tuple], current: str, reveal: bool, black: bool) -> list:
            root = top = NODE('Do')
            if black:
                top[3].append(NODE('set_bg', text=BLACK))
            for item in items:
                kind = item[0]
                if kind == 'say':
                    if item[1] != current:
                        current = item[1]
                        top[3].append(NODE('change_npc', text=current))
                    top[3].append(NODE('talk', text=item[2]))
                    if reveal:
                        top[3].append(self.command('reveal_storyline'))
                        reveal = False
                elif kind == 'button':
                    inner = NODE('Do')
                    top[3].append(NODE('ButtonSet', children=[NODE('Button', {'caption': item[1]}, children=[inner])]))
                    top = inner
                elif kind == 'choice':
                    top[3].append(NODE('ButtonSet', children=[
                        NODE('Button', {'caption': branch[0][1]}, children=[part(branch[1:], current, reveal, False)]) for branch in item[1]]))
                    return root
                elif kind == 'give':
                    top[3].append(self.command('give_item', item[1], '1'))
                elif kind == 'title':
                    top[3].append(self.command('acquire_title', item[1]))
                elif kind == 'telepathy':
                    top[3].append(NODE('telepathy', text=item[1]))
                elif kind == 'touch':  # as the scenes of the 1.69 (S3E00_M03_Oblivion, trigger_see_cichol)
                    top[3].append(NODE('exe_console', text=f'force_start_touch {item[1]}'))
                elif kind == 'back':
                    top[3].append(NODE('set_bg', text=f'{item[1]}.jpg') if item[1] else NODE('set_bg', text=BLACK) if black else NODE('clear_bg'))
                elif kind in ('leave', 'jump'):
                    top[3] += ending(item[1]) if kind == 'jump' else [NODE('button_set', text='endtalk')]
                    return root
                else:
                    # every copy, and nothing when there is none (an `If` ends the chain it is in)
                    top[3].append(self.command('take_item_silent', item[1]))
            if black:
                top[3].append(NODE('clear_bg'))
            top[3] += ending(None)
            return root
        return part(items, npc, reveal, black)


def resolve(lines: dict, seq: str | None, npc: str, main: str, sector: str | None) -> list[tuple]:
    """The steps of a talk with their keys: numbers of the NPC's lines, `S` numbers of the scene after the battle."""
    own, scene = lines.get(npc, {}), lines.get(None, {})
    wanted = steps(seq) if seq else [('line', not own, n, None) for n in sorted(own or scene)]
    return keyed(wanted, own, scene, lines.get(f'{npc}{NOTE}') or lines.get(NOTE, {}), npc, main, sector)


def keyed(wanted: list[tuple], own: dict, scene: dict, notes: dict, npc: str, main: str, sector: str | None) -> list[tuple]:
    out = []
    for step in wanted:
        if step[0] == 'choice':
            branches = [keyed(branch, own, scene, notes, npc, main, sector) for branch in step[1]]
            if any(branch[0][0] != 'button' for branch in branches):
                raise StoryError(f'A choice of {npc} opens with a line that is no button')
            out.append(('choice', branches))
            continue
        if step[0] == 'telepathy':
            if step[1] not in notes:
                raise StoryError(f'No note {step[1]} for {npc}')
            out.append(('telepathy', notes[step[1]][0]))
            continue
        if step[0] != 'line':
            out.append(step)
            continue
        _, is_scene, number, who = step
        source = scene if is_scene else own
        if number not in source:
            raise StoryError(f'No line {"S" if is_scene else ""}{number} for {npc}')
        key, tail = source[number]
        if tail == 'BTN':
            out.append(('button', key))
        else:
            out.append(('say', who or tail or (sector if is_scene and sector else main), key))
    return out


def unplayable_items(rows: list[dict], playable: set[str], tokens: dict[str, str]) -> set[tuple[str, str]]:
    """(line, phase) whose item condition names battles nobody can play (from the goal's text)."""
    out = set()
    for row in rows:
        if row['Type'] == 'Condition' and row['Command'] == 'has_item':
            line, phase = row['StoryLine'], row['Phase']
            quests = set(re.findall(r'\{(quest_\w+):quest', tokens.get(goal_key(tokens, line, phase), '')))
            if quests and not quests & playable:
                out.add((line, phase))
    return out


def line_tree(line: str, goals: list[dict], tokens: dict[str, str], playable: set[str], present: set[str]) -> tuple[list, list[dict], list[str]]:
    """(StoryLine tree, the client's StoryGoalInfo rows, battles stepped over) of one storyline."""
    scene = SCENES[line]
    staged = scene['phases']
    order = list(dict.fromkeys(g['Phase'] for g in goals))
    by_phase = {p: [g for g in goals if g['Phase'] == p] for p in order}
    unknown = set(staged) - set(order)
    if unknown or not order:
        raise StoryError(f'{line}: no phases {sorted(unknown)} in StoryGoalInfo')
    clears = {p: staged.get(p, {}).get('clear') or next((g['Arg'] for g in by_phase[p] if g['Command'] == 'QuestClear'), None)
              for p in order}
    skipped = [p for p in order if clears[p] and clears[p] not in playable]
    kept = [p for p in order if p not in skipped]
    if not kept:
        raise StoryError(f'{line}: every phase waits for a battle')
    ungated = unplayable_items(goals, playable, tokens)
    script = Script()
    following = {p: next((q for q in order[i + 1:] if q in kept), None) for i, p in enumerate(order)}
    phases: dict[str, list] = {}
    client: list[dict] = []

    def ending(phase: str, leave: str = 'endtalk', jump: str | None = None) -> list:
        spec = staged.get(phase, {})
        out = []
        if jump:
            return [script.command('start_storyline', jump), script.command('complete_storyline'), NODE('button_set', text=leave)]
        if spec.get('stays'):
            return [NODE('button_set', text=leave)]
        nxt = following[phase]
        if nxt and clears[nxt]:
            out.append(script.command('give_quest', clears[nxt]))
        out += [script.command('change_phase', other, target) for other, target in spec.get('moves', ()) if other in present]
        out += [script.command('complete_storyline', other) for other in spec.get('closes', ()) if other in present]
        out += [script.command('start_storyline', other) for other in spec.get('starts', ()) if other in present]
        if nxt:
            out.append(NODE('goto_phase', text=nxt))
        else:
            for other in scene['ends']:
                if other in present:
                    out.append(script.command('start_storyline', other))
                    first = QUEST_AT_START.get(other)
                    if first in playable:
                        out.append(script.command('give_quest', first))
            out.append(script.command('complete_storyline'))
        return out + [NODE('button_set', text=leave)]

    for position, phase in enumerate(order):
        spec = staged.get(phase, {})
        element = NODE('Phase', {'id': phase}, children=[NODE('Goal', text=goal_key(tokens, line, phase if phase not in NO_GOAL.get(line, ()) else kept[0]))])
        phases[phase] = element
        if clears[phase]:
            after = following[phase]
            sector = staged.get(after, {}).get('stage')
            element[3].append(NODE('OnEvent', children=[NODE('QuestCleared', text=clears[phase])]
                                   + ([NODE('story_sector', text=str(sector[0]))] if sector else [])
                                   + [NODE('goto_phase', text=after or kept[-1])]))
            if phase in kept:
                client += clear_goals(by_phase[phase], clears[phase])
            continue
        # `RESHAU  RESHAU_STORE` names the NPC and where the NA moves him in a story it has and this one lacks
        target = next((g['Arg'].split()[0] for g in by_phase[phase] if g['Command'] == 'talk_to'), None)
        source = spec.get('from') or target or spec.get('talk')
        npc = spec.get('talk') or ALIAS.get(source, source)
        if not npc:
            raise StoryError(f'{line} {phase}: nobody to talk to')
        lines = phase_lines(tokens, line, phase)
        main = spec.get('main') or source
        items = resolve(lines, spec.get('seq'), source, main, spec.get('sector'))
        if 'opens' in spec:
            before, number = spec['opens']
            items.insert(0, ('say', main, phase_lines(tokens, line, before)[source][number][0]))
        if not any(i[0] == 'say' for i in flat(items)):
            raise StoryError(f'{line} {phase}: no lines for {source}')
        scenes = any(s[0] == 'line' and s[1] for s in flat(steps(spec['seq']))) if spec.get('seq') else source not in lines
        reveal = not scene.get('hidden') and (phase == kept[0] or any(g['Command'] == 'Reveal' for g in by_phase[phase]))
        black = spec.get('black', scenes)
        gate = spec.get('item') if (line, phase) not in ungated else None
        if spec.get('item') and not any(g['Command'] == 'has_item' for g in by_phase[phase]):
            # the 1.69's own row, dropped by the NA (S3E03_M04_Collapse, phase A)
            if line not in KEPT:
                raise StoryError(f'{line} {phase}: no item condition in StoryGoalInfo')
            first = by_phase[phase][0]
            by_phase[phase].insert(1, {**first, 'Group': 0, 'Type': 'Condition', 'Command': 'has_item', 'Arg': f'{gate[0]} {gate[1]}',
                                       'Desc': f'GameUI_Heroes_Story_{line}_{phase}_Condition0'})
        if any(g['Command'] == 'has_item' for g in by_phase[phase]) and 'item' not in spec and (line, phase) not in ungated:
            raise StoryError(f'{line} {phase}: an item condition without staging')
        titled = spec.get('titled')
        if [g['Arg'] for g in by_phase[phase] if g['Command'] == 'has_title'] != ([str(titled[0])] if titled else []):
            raise StoryError(f'{line} {phase}: a title condition that is not the staging\'s')
        if 'stage' in spec:
            there = spec['stage'][1]
            element[3].append(NODE('StorySectorTalk', {'id': there}, children=[
                script.conversation(there, items, lambda jump: ending(phase, 'return', jump), reveal)]))
            items = [i for i in items if i[0] != 'touch']
        elif any(i[0] == 'touch' for i in flat(items)):
            raise StoryError(f'{line} {phase}: a trigger of the map in a talk of the town')
        speakers = [(npc, items)]
        if 'missed' in spec:  # the NA's own talk for whoever left the battle before the scene
            speakers, black = [(npc, resolve(lines, spec['missed'], source, main, None))], False
        if 'moved' in spec:
            there, own, rest = spec['moved']
            speakers.append((there, (resolve(lines, own, there, main, None) if own else []) + resolve(lines, rest, source, main, None)))
        for who, said_there in speakers:
            body = script.conversation(who, said_there, lambda jump: ending(phase, jump=jump), reveal, black)
            if 'visit' in spec:
                body = NODE('Do', children=[visited(spec['visit'], body, script.conversation(
                    who, resolve(lines, spec['before'], source, main, None), leave_talk))])
            elif titled:
                refusal = script.conversation(who, resolve(lines, titled[1], source, main, None), leave_talk)
                body = NODE('Do', children=[NODE('If', children=[
                    NODE('Condition', children=[NODE('has_title', text=str(titled[0]))]),
                    NODE('Then', children=body[3]), NODE('Else', children=refusal[3])])])
            elif gate:
                item, count, without = gate
                asked = [NODE('has_item', text=f'{i},{n}') for i, n in ((item, count), *((other, 1) for other in spec.get('with', ())))]
                said = resolve(lines, without, source, main, None) if without else resolve(lines, spec['seq'], source, main, None)[:1]
                refusal = script.conversation(who, said, leave_talk)
                body = NODE('Do', children=[NODE('If', children=[
                    NODE('Condition', children=[asked[0] if len(asked) == 1 else NODE('AND', children=asked)]),
                    NODE('Then', children=body[3]), NODE('Else', children=refusal[3])])])
            element[3].append(NODE('Talk', {'id': who, **({'location': spec['at']} if 'at' in spec else {})}, children=[body]))
        if 'also' in spec:
            element[3].append(NODE('Talk', {'id': spec['also']}, children=[
                script.conversation(spec['also'], items, lambda jump: ending(phase, jump=jump), reveal, black)]))
        for other, seq in spec.get('extra', {}).items():
            speaker = ALIAS.get(other, other)
            element[3].append(NODE('Talk', {'id': speaker}, children=[script.conversation(
                speaker, resolve(lines, seq, other, other, None), leave_talk)]))
        for other in spec.get('visit', ()):
            element[3].append(NODE('Talk', {'id': other}, children=[NODE('Do', children=[visit_once(
                script, other, script.conversation(other, resolve(lines, None, other, other, None),
                                                   lambda _: [script.command('set_token', other.lower(), '1'),
                                                              NODE('button_set', text='endtalk')]),
                KEY.format(line=line.upper(), phase=phase) + 'TALK_CAITHLEANN_TELEPATHY_1')])]))
        client += client_goals(by_phase[phase], npc, (str(titled[0]),) if titled else gate and (gate[0], *spec.get('with', ())))
    tree = NODE('StoryLine', children=[phases[p] for p in kept] + [phases[p] for p in skipped])
    return tree, client, [clears[p] for p in skipped]


def leave_talk(_: str | None) -> list:
    return [NODE('button_set', text='endtalk')]


def visited(names: tuple, then: list, otherwise: list) -> list:
    tokens = [NODE('token_is', text=f'{n.lower()},1') for n in names]
    return NODE('If', children=[NODE('Condition', children=[NODE('AND', children=tokens)]),
                                NODE('Then', children=then[3]), NODE('Else', children=otherwise[3])])


def visit_once(script: Script, npc: str, body: list, again: str) -> list:
    return NODE('If', children=[NODE('Condition', children=[NODE('token_is', text=f'{npc.lower()},1')]),
                                NODE('Then', children=[NODE('talk', text=again), NODE('button_set', text='endtalk')]),
                                NODE('Else', children=body[3])])


def clear_goals(rows: list[dict], quest: str) -> list[dict]:
    return [{**r, 'Command': 'QuestClear', 'Arg': quest} if r['Type'] == 'Action' else r for r in rows]


def client_goals(rows: list[dict], npc: str, gate: tuple | None) -> list[dict]:
    """StoryGoalInfo of a talk phase as the script has it: one talk, with the NPC the laboratory uses."""
    out, talked, results = [], False, set()
    for row in rows:
        if row['Type'] == 'Condition' and (gate is None or row['Arg'].split()[0] not in gate):
            continue
        if row['Type'] == 'Action':
            if talked:
                continue
            talked, row = True, {**row, 'Arg': npc, 'Character': ''}
        if row['Type'] == 'Result':
            if row['Command'] in results:
                continue
            results.add(row['Command'])
        out.append(row)
    return out


# The battle a line waits for in its first phase: given by the talk that starts the line.
QUEST_AT_START = {
    'S3E05_M04_Forsaken': 'quest_s3_ep5_01', 'S3E05_M05_Statue': 'quest_s3_ep5_02', 'S3E05_M07_Meet': 'quest_s3_ep5_03',
    'S3E06_M04_Truth': 'quest_s3_ep6_special_forces_free_battle', 'S3E06_M08_Spread': 'quest_s3_ep6_rock_free_battle',
    'S3E06_M09_Trust': 'quest_s3_ep6_sixeye_free_battle', 'S3E07_M09_End': 'quest_s3_ep7_dullahan',
    'S3E07_S01_Guardian_Winter': 'quest_s3_ep7_ice_spell_free_battle',
    'S3E08_M07_Dogma': 'quest_s3_ep8_aessidhe', 'S3E08_EX_M04_BehindStage': 'quest_s3_ep8_extra_arcana',
    'S3E09_M02_Captive': 'quest_s3_ep9_strong_free_battle', 'S3E09_M03_Mist': 'quest_s3_ep9_magic_free_battle',
    'S3E09_M04_Struggle': 'quest_s3_ep9_icebound_free_battle', 'S3E09_M05_Cause': 'quest_s3_ep9_breeder_free_battle',
    'S3E09_M06_Shelter': 'quest_s3_ep9_guardian_free_battle', 'S3E09_M07_Guide': 'quest_s3_ep9_glodarmor_free_battle',
    'S3E09_M08_Collide': 'quest_s3_ep9_magic_free_battle', 'S3E09_M09_Oblivion': 'quest_s3_ep9_greed_free_battle',
    'S3E09_M10_End': 'quest_s3_ep9_rupacitus', 'S3E09_M11_Epilogue': 'quest_s3_ep9_glodarmor_free_battle',
    'S3EX01_M06_Choice': 'quest_s3_ex06_through', 'S3EX01_M07_Chosen': 'quest_s3_ex08_temple',
}


# An episode published after characters had finished the one before: its first line and the one it goes on from. The end
# of that one no longer runs for them, so the login opens it (login_openings). One row per episode.
CONTINUES = {'S3E08_M01_Omen': 'S3E07_M09_End', 'S3E09_M01_Intro': 'S3E08_EX_M04_BehindStage',
             'SuicideSquad_M01_Invisible': 'S3E06_M11_End'}


def presence_tree(phases: dict[str, tuple]) -> list:
    return NODE('StoryLine', children=[
        NODE('Phase', {'id': p}, children=[NODE('DeleteNpc', {'id': n, 'location': LOCATIONS[n]}) for n in absent])
        for p, absent in phases.items()])


LOCATIONS = {name: spec['location'] for name, spec in additions.BERBHE_NPCS.items()}
INFO = ('StoryLineID', 'StoryLineName', 'XmlPath', 'Npc', 'Category', 'Stage', 'RewardGold', 'RewardExp', 'RewardAp', 'RewardTitle',
        'RewardItem', 'RewardItemCount', 'RewardSkill', 'RewardSkillRank', 'AutoProcess', 'AutoReveal', 'Season', 'Episode')


def info_row(na: dict, titles: set[int], feature: str | None = None) -> dict:
    """StoryLineInfo in the 1.69 columns. A reward title the 1.69 lacks is left out."""
    row = {c: na[c] for c in INFO}
    row['AutoGiveLevel'] = int(na['AutoGiveLevelCondition'])
    row['ClassRestriction'] = stage_imports.class_mask('all')
    row['RewardTitle'] = na['RewardTitle'] if na['RewardTitle'] in titles else 0
    row['Feature'] = feature or FEATURES.get(na['Feature'], na['Feature'])
    return row


def is_town_line(line: str) -> bool:
    return line.startswith(('S3E06', 'S3EX01', 'S3E07', 'S3E08', 'S3E09', 'SuicideSquad'))


def generate(na: sqlite3.Connection, tokens: dict[str, str], playable: set[str], titles: set[int], town: bool = True) -> dict:
    na.row_factory = sqlite3.Row
    names = [n for n in SCENES if town or not is_town_line(n)]
    hidden = list(PRESENCE) if town else []
    present = set(names) | set(hidden)
    infos = {r['StoryLineID']: dict(r) for r in na.execute('SELECT * FROM StoryLineInfo') if r['StoryLineID'] in present}
    missing = present - set(infos)
    if missing:
        raise StoryError(f'The NA has no StoryLineInfo for {sorted(missing)}')
    lines, goals, stepped = [], [], {}
    for name in names:
        rows = [dict(r) for r in na.execute('SELECT * FROM StoryGoalInfo WHERE StoryLine=? AND Phase<>? ORDER BY rowid', (name, 'skip_phase'))]
        rows = [{**r, 'Desc': GOAL_AS[name, r['Phase']]} if r['Type'] == 'PhaseText' and (name, r['Phase']) in GOAL_AS else r for r in rows]
        tree, client, skipped = line_tree(name, rows, tokens, playable, present)
        lines.append({'info': info_row(infos[name], titles), 'tree': tree, 'kept': name in KEPT, 'form': infos[name].get('RPStatus') or None,
                      'after': CONTINUES.get(name)})
        goals += client
        if skipped:
            stepped[name] = skipped
    for name in hidden:
        feature, phases = PRESENCE[name]
        lines.append({'info': info_row(infos[name], titles, feature), 'tree': presence_tree(phases), 'kept': False})
    used = {k for entry in lines for k in keys(entry['tree'])}
    used |= {k for form in {entry.get('form') for entry in lines} - {None} for k in npc_forms.text_keys(form)}
    absent = sorted(k for k in used if k not in tokens)
    if absent:
        raise StoryError(f'{len(absent)} story keys have no NA text: {absent[:5]}')
    drops = [d for d in DROPS if d[0] in present]
    # every line of these storylines in one translation: the EU file of the 1.69 has an older one for part of the keys
    named = used | {g['Desc'] for g in goals if g['Desc']} | {e['info']['StoryLineName'] for e in lines if not e['kept']}
    texts = {k.upper(): tokens[k.upper()] for k in named if tokens.get(k.upper()) and not HANGUL.search(tokens[k.upper()])}
    return {'format_version': FORMAT, 'town': town, 'lines': lines, 'goals': goals, 'drops': drops, 'stepped_over': stepped,
            'texts': texts, 'speakers': sorted(speakers(lines))}


def keys(tree: list) -> set[str]:
    out = set()
    for element in additions.walk(tree):
        if element[0] in ('talk', 'Goal') and element[2]:
            out.add(element[2])
        caption = additions.attr(element, 'caption')
        if caption:
            out.add(caption)
    return out


def speakers(lines: list[dict]) -> set[str]:
    out = set()
    for entry in lines:
        for element in additions.walk(entry['tree']):
            if element[0] == 'change_npc':
                out.add(element[2])
            elif element[0] == 'Talk':
                out.add(additions.attr(element, 'id'))
    return out


# ---------------------------------------------------------------- layers

def active(path: Path | None = None) -> bool:
    return stage_imports.active() and (BUILT if path is None else path).is_file()


def load(path: Path | None = None) -> dict:
    data = json.loads((BUILT if path is None else path).read_text(encoding='utf-8'))
    if data.get('format_version') != FORMAT:
        raise StoryError('The built storylines have another format: build them again')
    if data['town'] and not additions.active():
        raise StoryError('The built storylines need Berbhe (marker berbhe-town): build them again without it')
    return data


def trees(path: Path | None = None) -> dict[str, list]:
    return {entry['info']['StoryLineID']: entry['tree'] for entry in load(path)['lines']} if active(path) else {}


def forms(path: Path | None = None) -> dict[str, str]:
    """Storyline -> the form it is played in (npc_forms.py)."""
    return {entry['info']['StoryLineID']: entry['form'] for entry in load(path)['lines'] if entry.get('form')} if active(path) else {}


def continuations(path: Path | None = None) -> dict[str, str]:
    """Storyline -> the completed one the login opens it after (CONTINUES)."""
    return {entry['info']['StoryLineID']: entry['after'] for entry in load(path)['lines'] if entry.get('after')} if active(path) else {}


def scene_triggers(sector: int) -> list[str]:
    """The triggers of its map that the talks of a story sector touch (stage_map.py checks they are there)."""
    return [step[1] for scene in SCENES.values() for spec in scene['phases'].values() if spec.get('stage', (None,))[0] == sector
            for step in flat(steps(spec['seq'])) if step[0] == 'touch']


def texts(path: Path | None = None) -> dict[str, str]:
    """NA English of every line the storylines show, for the client's localization files."""
    return load(path)['texts'] if active(path) else {}


def _bools(db: sqlite3.Connection, table: str, row: dict) -> dict:
    """AutoProcess and AutoReveal in the target's form ('True'/'False' or 1/0)."""
    sample = db.execute(f'SELECT AutoReveal FROM [{table}] WHERE AutoReveal IS NOT NULL LIMIT 1').fetchone()
    words = sample is None or isinstance(sample[0], str)
    out = dict(row)
    for column in ('AutoProcess', 'AutoReveal'):
        on = str(row[column]) in ('True', '1')
        out[column] = ('True' if on else 'False') if words else int(on)
    return out


def _insert(db: sqlite3.Connection, ref: str, columns: list[str], rows: list[dict]) -> None:
    db.executemany(f'INSERT INTO {ref} ({",".join(f"[{c}]" for c in columns)}) VALUES ({",".join("?" * len(columns))})',
                   [tuple(r.get(c) for c in columns) for r in rows])


def drop_rows(data: dict, first: int) -> list[dict]:
    names = ('StoryLineID', 'Phase', 'QuestID', 'ObjectRegex', 'ItemClass', 'Amount', 'Probability', 'MaxTry')
    return [{'ID': first + i, 'ObjectType': 'evilcore', 'Feature': None, **dict(zip(names, d))} for i, d in enumerate(data['drops'])]


def install_server(db: sqlite3.Connection, data: dict | None = None) -> dict:
    """TEMP views over the server content: the storylines (replacing the 1.69's row of the same ID) and their drops."""
    data = load() if data is None else data
    report = {}
    lines = [e['info'] for e in data['lines'] if not e['kept']]
    names = {i['StoryLineID'] for i in lines}
    views = {r[0] for r in db.execute("SELECT name FROM temp.sqlite_master WHERE type='view'")}
    for table, key in (('StoryLineInfo', 'StoryLineID'), ('StoryLineDropItemInfo', None)):
        columns = stage_imports.columns(db, table)
        if not columns:
            continue
        ref = f'temp.[_story_{table}]'
        db.execute(f'CREATE TEMP TABLE [_story_{table}] AS SELECT * FROM [{table}]')
        if table in views:
            db.execute(f'DROP VIEW temp.[{table}]')
        if key:
            db.executemany(f'DELETE FROM {ref} WHERE [{key}]=?', [(n,) for n in sorted(names)])
            rows = [_bools(db, table, i) for i in lines]
        else:
            rows = drop_rows(data, 1 + (db.execute(f'SELECT max(ID) FROM {ref}').fetchone()[0] or 0))
        _insert(db, ref, columns, rows)
        db.execute(f'CREATE TEMP VIEW [{table}] AS SELECT * FROM {ref}')
        report[table] = len(rows)
    db.commit()
    return report


def apply_client(db: sqlite3.Connection, data: dict | None = None) -> dict:
    """The same rows in a client copy's heroes.db3, with the goals the client reads (StoryGoalInfo). Idempotent."""
    data = load() if data is None else data
    report = {}
    for table, key, rows in (('StoryLineInfo', 'StoryLineID', None), ('StoryGoalInfo', 'StoryLine', data['goals'])):
        columns = stage_imports.columns(db, table)
        if not columns:
            continue
        names = [e['info']['StoryLineID'] for e in data['lines'] if rows is not None or not e['kept']]
        if rows is None:
            rows = [_bools(db, table, e['info']) for e in data['lines'] if not e['kept']]
        db.executemany(f'DELETE FROM main.[{table}] WHERE [{key}]=?', [(n,) for n in names])
        _insert(db, f'main.[{table}]', columns, rows)
        report[table] = len(rows)
    return report


def build(out: Path = BUILT, na_database: Path = stage_imports.NA_DATABASE, text: Path = NA_TEXT) -> dict:
    import content_additions  # noqa: PLC0415
    with closing(content_additions.connect(content_additions.SERVER_DATABASE, with_story=False)) as server:
        playable = {r[0] for r in server.execute('SELECT DISTINCT q.ID FROM QuestInfo q JOIN Sectors s ON s.QuestID=q.ID')}
        titles = {r[0] for r in server.execute('SELECT ID FROM TitleInfo')}
        items = {r[0] for r in server.execute('SELECT ItemClass FROM ItemClassInfo')}
    with closing(sqlite3.connect(f'file:{na_database}?mode=ro', uri=True)) as na:
        data = generate(na, text_tokens(text), playable, titles, additions.active())
    given = {additions.attr(e, 'arg1') for entry in data['lines'] for e in additions.walk(entry['tree'])
             if e[0] in ('give_item', 'take_item_silent')} | {d[4] for d in data['drops']}
    given |= {e['info']['RewardItem'].split('[')[0] for e in data['lines'] if e['info']['RewardItem'] and not e['kept']}
    if given - items:
        raise StoryError(f'Story items the content lacks: {sorted(given - items)}')
    out.parent.mkdir(parents=True, exist_ok=True)
    partial = out.with_suffix('.partial')
    partial.write_bytes(json.dumps(data, ensure_ascii=False, separators=(',', ':')).encode('utf-8'))
    partial.replace(out)
    return {'built': True, 'path': str(out), 'town': data['town'], 'lines': len(data['lines']), 'goals': len(data['goals']),
            'keys': len({k for e in data['lines'] for k in keys(e['tree'])}), 'stepped_over': data['stepped_over'],
            'speakers': data['speakers']}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--out', type=Path, default=BUILT)
    args = parser.parse_args()
    try:
        print(json.dumps(build(args.out)))
    except (StoryError, stage_imports.StageImportError, sqlite3.Error, OSError) as error:
        print(json.dumps({'built': False, 'error': str(error)}))
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main())
