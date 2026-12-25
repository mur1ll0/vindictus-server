"""Stage the files of an NA stage content (monsters, maps, items) for the laboratory client (N95-1).

The stage variant of stage_na_class.py: same copy rules (the 1.69 copy wins, NA studio models v45 -> v44 when the name fits,
`heroes_pbs` materials -> Heroes_Armor, closure over the materials, textures, models and effects each
staged file needs), another selection:
  - the models of the content's monsters, read from the NA scripts/npc_variations.txt: every `model` of the
    class block for a class the 1.69 lacks, of the used variations (and their `base`) for one it has; the
    (class, variation) pairs come from the content's quests (stage_imports.select);
  - files under models/, materials/, effects/, sound/, scaleform/ and scripts/ whose folder or file name has
    one of the content's keywords;
  - the content's BSPs, staged at the 1.69 layout maps/<name>/<name>.bsp (one pack per map), with the
    materials and static-prop models their lumps name, and the loading and minimap pictures the client
    looks for by the map's name (map_pictures; --add-map-pictures adds only those to a content already staged);
  - shared 1.69 scripts the content adds blocks to (merge/<path>, kv_merge.py with the content's needles).
Model event scripts (`models/**/_*_motion.txt` and the model's own .txt) lose the frame blocks whose event the
1.69 DLLs do not know (`AE_*` strings of client.dll and server.dll): the substitute class runs the rest.
content-assets.json records each file's source, both SHA-256 and what stayed unresolved.
The content `na-text-repair` has no files: its content-text.json is the NA English of every line the original
1.69 text files keep in Korean (na_text.py), read from the original client's packs, never from a patched copy.

  stage_na_content.py --content s3-ep7-donegal-dullahan [--na-root F:/Games/vindictus/hfsExtracted]
                      [--lab-root .cache/play-client/hfs_extracted] [--out .cache/private-assets/content/<slug>]
"""
from __future__ import annotations
import argparse
import fnmatch
import io
import json
import re
import struct
import sys
import zipfile
from pathlib import Path

import gfx_patch
import kv_merge
import mdl_v45_to_v44
import named_blocks
import na_text
import stage_na_class as sc
import texture_standard
import trail_slots

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'content'))
import stage_imports  # noqa: E402
import hfs  # noqa: E402
from apply_lab_content_additions import TEXT_FOLDERS  # noqa: E402
from build_client_version import KEYSTREAM, ORIGINAL  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
STAGING = ROOT / '.cache/private-assets/content'
MANIFEST = 'content-assets.json'
LAB_BIN = ROOT / '.cache/play-client/bin'
PREFIXES = ('models/', 'materials/', 'effects/', 'sound/', 'scaleform/', 'scripts/')
VARIATIONS = 'scripts/npc_variations.txt'
# Shared 1.69 scripts that get the content's blocks (measured per content in docs/future/na-content/<slug>.md, 6).
SHARED_SCRIPTS = ('scripts/npc_variations.txt', 'scripts/action_table_npc.txt', 'scripts/animating_area_attack.txt',
                  'scripts/wide_area_attack.txt', 'scripts/projectile.txt', 'scripts/game_sounds_heroes_monster.txt',
                  'scripts/game_sounds_heroes_cutscene.txt', 'scripts/game_sounds_heroes_env.txt',
                  'scripts/weapon_meleebase.txt')
# Weapon scripts (scripts/weapon_<name>.txt) of the laboratory weapon types whose CostumeType blocks name a boss weapon's model.
WEAPON_SCRIPTS = ('longsword', 'hammer', 'dualsword', 'dualspear', 'staff', 'scythe', 'pillar', 'blaster', 'bow', 'crossgun',
                  'dualblade', 'greatsword', 'battleglaive', 'longblade', 'phantomdagger', 'bastardsword')
BOARD_FILM = 'scaleform/questdistrictselection.gfx'
LATER_BOARD = 'scaleform/sailingmapdialog.gfx'  # the NA's board of today: the pictures of the regions after 36


def board_with_regions(board: bytes, later: bytes) -> bytes:
    """The NA board film with the regions 37, Jardin (Arcana, EP8), and 38, Aidan (EP9), which only the later board has:
    the boss image, icon and glow of each come from it, the place on the map is ours (N95-9e, N95-10)."""
    return gfx_patch.with_board_region(gfx_patch.with_board_region(board, 37, 36, (725, 250), later), 38, 37, (625, 365), later)


MOVEMENT_STATES = tuple(f'scripts/actionstate/common_state_movement{c}{e}.txt' for c in ('', '_arisha', '_kalok', '_kay')
                        for e in ('', '_ex'))
# The panels of Ein Lacher and the departure menu, each film with its pictures. The list and the menu are shown by our
# C++ (client-native); the achievements and the two rankings wait for theirs. AchievementDialog is the list of titles the
# achievements open: the 1.69 has an old loose film of that name, read before the packs (apply_lab_content_additions.py).
EQUAL_FILMS = tuple(f'scaleform/{name}' for name in (
    'equalquestdialog_list.gfx', 'equalquestdialog_list_i1.dds', 'sailingmenudialog.gfx', 'sailingmenudialog_i16.dds',
    'equalquestdialog_achievement.gfx', 'equalquestdialog_achievement_i1.dds',
    'achievementdialog.gfx', 'achievementdialog_i1.dds', 'achievementdialog_i10e.dds',
    'equalquestdialog_levelrank.gfx', 'equalquestdialog_levelrank_i3.dds', 'equalquesttotalrankdialog.gfx',
    *(f'equalquesttotalrankdialog_i{n}.dds' for n in ('4', '5c', '62', '114', '119'))))
CONTENTS = {
    's3-ep5-ben-chenner-eochaid': {'keywords': ('eochaid', 'morbus'), 'maps': ('3_19_ex',),
                                   'needles': ('eochaid', 'morbus'), 'text': ('s3_ep5', 'eochaid', 'morbus'),
                                   # his class is the NA's (server-native/src/eochaid.cpp): so are his modes and moves
                                   'as_na': {VARIATIONS: ('npc_eochaid',)},
                                   'replace': tuple(f'models/monster/eochaid/{name}' for name in (
                                       '_eochaid_attack_motion.txt', '_eochaid_common_motion.txt',
                                       '_anim/eochaid_attack_motion.mdl', '_anim/eochaid_common_motion.mdl'))},
    # Abomination gear only (N95-6b, 2026-12-21): its weapons and shields (`*_s3_ep6` models) and its plate, cloth
    # armour and outfits (models/armor/eochaid, the NA's name for the S3 chapter 2 armour).
    # N95-8c, HK3 (2026-12-23): the eight battles of the caves and their maps. HK6: the raid (3_21), its scene, the
    # gauge of the cocoon and the key hint our C++ draws (client-native/src/habitant.cpp, minigame_panel.cpp).
    's3-ep6-berbhe-abominacao': {'keywords': (), 'maps': ('3_20?', '3_20?_*', '3_21'),
                                 'files': ('maps/vcd/s3_ch2_ep6_habitant_start.vcd', 'scaleform/bosscocoongauge.gfx',
                                           'scaleform/bosscocoongauge_i7.dds', 'materials/vgui/s3ep5_ui.vmt', 'materials/vgui/s3ep5_ui.vtf'),
                                 'needles': ('s3_ep6', 'habitant', 'kobold3', 'goblin3', 'ogre2', 'morbus_rock', 'morbus_attack_punch_rock',
                                             'morbus_attack_rolling', 'morbus_attack_spin_rock', 'morbus_attack_jumping', 'morbus_attack_2combo_rock'),
                                 'globs': ('models/weapon/_monster/hammer/hammer_kobold3_*',
                                           'models/weapon/*_s3_ep6*', 'materials/models/weapon/*_s3_ep6*',
                                           'models/armor/eochaid/*', 'materials/models/armor/eochaid/*'),
                                 'scripts': tuple(f'scripts/weapon_{w}.txt' for w in WEAPON_SCRIPTS) + ('scripts/shields.txt',
                                                                                                      'scripts/player_costume.txt'),
                                 'script_needles': {'scripts/player_costume.txt': ('models/armor/eochaid/',)},
                                 'text': ('habitant', 'pestis_minigame', 's3ep6_mountain', 's3_ep6', 'quest_set_35', 'quest_set_level_35')},
    's3-ep7-donegal-dullahan': {'keywords': ('dullahan', 'deathfreeze', 's3_chapter2_ep3', 's3_ch2_ep3'),
                                'maps': ('3_22?', '3_22?_*', '3_22h_mboss', '3_23', '3_23_ending'),
                                # icepillar: the pillars Duvanak summons (N95-7)
                                'needles': ('dullahan', 'deathfreeze', 'ghost', 'priest', 'kobold3', 'ogre3', 'creta_ice',
                                            's3_chapter2_ep3', 'icepillar', 'johanus',
                                            'kobold_attack_saw', 'kobold_saw', 'lughlamhfada2_attack_saint'),
                                # the opening scenes of the 3_22h_mboss and the 3_23: their end is what touches
                                # `trig_boss`, so without the scene file the boss only comes when the scene is skipped
                                'files': ('maps/vcd/s3_ch2_ep3_johanus_start.vcd', 'maps/vcd/s3_ch2_ep3_dullahan_start.vcd',
                                          # clients of the free battles (QuestInfo.Client) the 1.69 has no portrait of
                                          'scaleform/client_portrait/quest_client_machina.tga',
                                          'scaleform/client_portrait/quest_client_remu.tga',
                                          'scaleform/client_portrait/quest_client_romu.tga',
                                          # the soul bomb of the plates (item_additions.json, spirit_bomb.cpp): the
                                          # DLL names its effect and the 1.69 its icon, no content does
                                          'scaleform/item_icon/spirit_bomb.tga', 'effects/monster/s3_dullahan/head_bomb.efx',
                                          # the pictures of the regions 37 and 38 in the board film (board_with_regions)
                                          'scaleform/sailingmapdialog_i24.dds', 'scaleform/sailingmapdialog_i56.dds'),
                                # the weapon scripts whose CostumeType blocks name the level-95 weapon models
                                'scripts': tuple(f'scripts/weapon_{w}.txt' for w in WEAPON_SCRIPTS + ('draker',))
                                + ('scripts/shields.txt', 'scripts/player_costume.txt', 'scripts/weapon_bow_npc.txt',
                                   # what each status effect does: the two the 1.69 has no entry of (HK7)
                                   'scripts/status_effect.txt'),
                                # the plate armour (models/armor/devilsine) and the cloth armour and outfits (N95-6b);
                                # the weapons of the priests and army kobolds of the free battles, named only by a
                                # number in npc_variations.txt (weapon_sub_type, N95-7)
                                'globs': ('models/armor/devilsine/*', 'materials/models/armor/devilsine/*',
                                          'models/weapon/_monster/mace/mace_priest_*',
                                          'models/weapon/_monster/staff/staff_priest_encanto*',
                                          'models/weapon/_monster/etc/book_ice_spell*',
                                          'models/weapon/_monster/hammer/hammer_kobold3_footman*',
                                          'models/weapon/_monster/bow/bow_kobold3_bowman*',
                                          # what the valiant carries on the shoulder: named by death_freeze.cpp
                                          'models/weapon/_monster/bow/bow_deathfreeze_valiant*',
                                          'models/weapon/_monster/sword/sword_deathfreeze_valiant*'),
                                'script_needles': {'scripts/status_effect.txt': ('"freeze_player"', '"basic_poison12"'),
                                                   'scripts/player_costume.txt': ('models/armor/devilsine/',
                                                                                 'models/armor/dullahan/')},
                                # the Dullahan's sword has 3 trails over 6 attack points (18 slots): client.dll needs
                                # patch_trail_slots.py, the 1.69 keeps 12 and closed when the weapon was created
                                'text': ('s3_ep7', 'dullahan', 'deathfreeze', 'npc_ghost', 'npc_priest', 'quest_set_36',
                                         'quest_set_level_36', 'lv95', 's3ep7_ring'),
                                # 1.69 files the NA copy replaces: the NA board movie has the Donegal area
                                # (MC_Area36) and calls the client.dll the 1.69 way (N95-4, 2026-12-20)
                                'replace': (BOARD_FILM, 'scaleform/questdistrictselection_i*.dds'),
                                # regions 37 and 38, with the pictures of the NA's later board (its atlases: `files`)
                                'fixes': {BOARD_FILM: (board_with_regions, (LATER_BOARD,))}},
    # EP8 (N95-9, 2026-12-24): Aes Sidhe, his summons (models of the Braha and the kraken under his own names) and the
    # Morrighan of the ending map. `braha_aessidhe` materials and the glasgavelen_2_aessidhe come by the keyword.
    's3-ep8-aes-sidhe': {'keywords': ('aessidhe', 's3_ch2_ep4'), 'maps': ('3_24', '3_24_ending'),
                         'needles': ('aessidhe', 'morrighan_s3ep8', 's3_ch2_ep4'),
                         'globs': ('models/npc/ti/npc_morrighan_story*',),
                         # the scene of the entrance: its end is what touches `trig_boss`
                         'files': ('maps/vcd/s3_ch2_ep4_aessidhe_start.vcd',),
                         'text': ('aessidhe', 's3_ep8', 's3ep8', 'morrighan_s3ep8', 'quest_set_36', 'quest_set_level_36',
                                  'quest_set_37', 'quest_set_level_37')},
    # The extra episode: Arcana's own folders, not the keyword (the NA sells her as outfits, pet and mate too).
    's3-ep8-arcana': {'keywords': ('s3_ch2_ex_arcana',), 'maps': ('3_25', '3_25_ending'),
                      'needles': ('npc_arcana', 'npc_soul_absorb', 'arcana_actor', 'monster/arcana', 's3_ch2_ex_arcana'),
                      'globs': ('models/monster/arcana/*', 'materials/models/monster/arcana/*', 'effects/monster/arcana/*',
                                'sound/monster/arcana/*', 'models/weapon/_monster/pillar/*arcana*',
                                'materials/models/weapon/_monster/pillar/*arcana*',
                                'models/objects/m_extra/prop_shield.*'),  # the wall, npc_soul_absorb
                      'files': ('maps/vcd/s3_ch2_ex_arcana_start.vcd', 'expressions/monster/arcana/arcana_facial.txt',
                                'expressions/monster/arcana/arcana_facial.vfe'),
                      'scripts': ('scripts/status_effect.txt',) + MOVEMENT_STATES,
                      # what infighter_player and confinement_player do in the client (the 1.69 has no entry of them), and
                      # what a player held or thrown by her plays (the 1.69 has the two sequences). Fiona's
                      # `As_Cond_Only_Kick` comes with the content that replaces her action states (stage_linkrope.py)
                      'script_needles': {'scripts/status_effect.txt': ('"arcana_infighter"', '"tie_up"'),
                                         **{path: ('takesnatcharcana', 'takesnatchfallingarcana') for path in MOVEMENT_STATES}},
                      'text': ('npc_arcana', 'message_arcana', 's3_ep8_ex', 's3ep8_ex', 'infighter', 'arcana_def_weakness',
                               'arcana_01', 'arcana_escape', 'arcana_kick', 'arcana_broken', 'arcana_prison',
                               'soul_absorb', 'confinement_player')},
    # EP9, Aidan (N95-10, 2026-12-24). HK15: Rupacitus with his own class, his swimming (npc_flyer.txt) and the gauge of
    # the bubbles; HK16: the bubble that holds a player, the bomb javelins of the map and the goblins' bombs. His outfit
    # head, sold in events, comes with no keyword: the folders are named instead.
    's3-ep9-rupacitus': {'keywords': ('s3_ch3_ep1', 'monster/rupacitus', 's3_rupacitus'), 'maps': ('3_26?', '3_26?_*'),
                         'needles': ('rupacitus', 'goblin4', 'wild_', 'deathfreeze', 'ogre3', 'creta_ice', 'creta_cold', 'ice_stone',
                                     'mimic', 'cragdigger', 'berserker_wave', 'goblin_attack_meat', 's3_ch3_ep1', 'generic_linked_bomb'),
                         'files': ('maps/vcd/s3_ch3_ep1_greed_start.vcd', 'maps/vcd/s3_ch3_ep1_rupacitus_start.vcd',
                                   'scaleform/bossbubblegauge.gfx', 'scaleform/bossbubblegauge_i4.dds'),
                         'globs': ('models/weapon/_subweapon/rupacitus_water_wall*', 'materials/models/weapon/_subweapon/rupacitus*',
                                   'models/weapon/_subweapon/rakiora_poison*', 'models/weapon/_subweapon/bolt_normal*',
                                   'models/weapon/_subweapon/javelin_boom*',
                                   # the moon of the last scene (S3E09_M11), which turns red
                                   'scaleform/npc_background/s3ep9_moon?.jpg'),
                         'scripts': ('scripts/npc_flyer.txt', 'scripts/npc_flyer_action.txt', 'scripts/monster_bone_flinch.txt',
                                     'scripts/status_effect.txt'),
                         'script_needles': {'scripts/npc_flyer.txt': ('"npc_rupacitus"',),
                                            'scripts/monster_bone_flinch.txt': ('"npc_rupacitus"',),
                                            'scripts/npc_flyer_action.txt': ('rupacitus', 'swimming_'),
                                            'scripts/status_effect.txt': ('"bubble_prison"',)},
                         # not the word alone: the events and outfits named after him are in Korean in the NA
                         'text': ('npc_rupacitus_general', 'message_rupacitus', 'gameui_heroes_rupacitus', 'title_rupacitus',
                                  'rupacitus_etc', 's3_ep9', 's3ep9', 'javelin_bomb', 'quest_set_38', 'quest_set_level_38'),
                         # the NA left the name of the bubble's effect in Korean and its description empty: its own
                         # English of the same thing
                         'text_as': {'HEROES_STATUS_NAME_RUPACITUS_BUBBLE_PRISON_1': 'HEROES_TITLE_NAME_TITLE_RUPACITUS_BUBBLE_PRISON',
                                     'HEROES_STATUS_DESC_RUPACITUS_BUBBLE_PRISON_1': 'HEROES_MESSAGE_RUPACITUS_SWIM_BUBBLE'}},
    # Peer into the Rift: the maps, the boss and the monsters are the EP6's; the texts of the quest come by its rows
    's3-ep6-fenda': {'keywords': (), 'maps': (), 'needles': ('morbus_rock',), 'text': ('npc_morbus_rock',)},
    # Ein Lacher (N95-12). The mode's own start (a trigger and a teleport to the boss) is in the NA's maps only, so the
    # six the 1.69 also has come beside it under names of their own: the ordinary battles keep the 1.69's. The panels'
    # films and pictures. The 1.69 has the emblems' pictures already. The banners and the names of the battles come with their rows.
    'ein-lacher': {'keywords': (), 'maps': (), 'needles': ('equalquest',), 'shared': False,
                   'maps_as': {f'{name}_equal': name for name in ('3_04', '3_05', '3_09', '3_12', '3_14', '3_15')},
                   'files': EQUAL_FILMS,
                   # the pictures of the departure button; the 1.69 has atlases of these names, so the NA's do not go
                   'made': {'scaleform/' + gfx_patch.SAILING_IMAGE.lower(): (gfx_patch.sailing_button_dds, (
                       'scaleform/startmenupanel_v2_i1.dds', 'scaleform/bottompanel_v2_i1.dds'))},
                   'text': ('equalquest', 'eqaulquest', 'sailingmenudailog', gfx_patch.SAILING_TEXT.lower(), 'gameui_heroes_achievementdialog',
                            'gameui_heroes_shadow_citadel', 'gameui_heroes_gold_separator_', 'gameui_heroes_test_run_event',
                            'gameui_heroes_weapon_1st_', 'gameui_heroes_weapon_2nd_'),
                   'korean': False,
                   # the seller's line, which the NA's English file also has in Korean: our translation
                   'own_text': {key: 'These are all goods from Ein Lacher.\\n\\n' for key in (
                       'HEROES_STORYLINE_DEFAULT_STAMPSHOP_XML_TALK_STAMPSHOP_32',
                       'HEROES_STORYLINE_DEFAULT_MINISHOP_XML_TALK_MINISHOP_26')}},
}
# Laboratory test contents (lab_tests.py): applied only to a client copy that asked for them, never distributed.
# BB-2: Berbhe as a town of its own. The NA map `t04.bsp`, the town's block of scripts/section_data2.txt (in the
# 1.69 layout, town_maps_as_169) and the ferryman's new lines under keys of our own (the NA renumbered the
# ferryman's keys, so its own names would replace the 1.69 lines the script still uses).
FERRY_KEY = 'HEROES_STORYLINE_DEFAULT_FERRY_COLHEN_XML_'
# Berbhe's NPCs (NA scripts/npc_talk_menu.txt, `default_location berbe.*`) with a default script of ours
# (scripts/content/npc_script_additions.py); Ruderek, Bryn and Ronaun use the names the 1.69 has.
BERBHE_NPCS = ('teleport_berbe', 'jornin', 'machina', 'caithleann', 'romu', 'remu', 'berbe_bell', 'ruderek_berbe',
               'ceara_berbe', 'meer_berbe', 'bryn_berbe', 'ronaun_berbe', 'berbhe_squad')
# portraits (large, list icon, quest client) the NA blocks name and the 1.69 lacks
BERBHE_PORTRAITS = ('jornin', 'machina', 'machina_gray', 'caithleann', 'romu', 'remu', 'bryn_berbe', 'meer_berbe',
                    'ronaun_berbe', 'ruderek_berbe', 'ceara_berbe', 'berbe_bell', 'teleport_berbe', 'ruderek_gray',
                    'ronaun_gray', 'meer_human_gray', 'bryn_gray')
CONTENTS['lab-berbhe-town'] = {
    'keywords': (), 'maps': ('t04',), 'needles': ('berbe',), 'shared': False,
    # the town's block; its building signs, page menus and town map; the NPC blocks of the town
    'scripts': ('scripts/section_data2.txt', 'scripts/building_signboards.txt', 'scripts/page_menu.txt',
                'scripts/npc_talk_menu.txt', 'maps/townmap/town_map.txt', 'scripts/lobby_data.txt'),
    'town_maps': ('scripts/section_data2.txt',),
    # the docks a battle leaves from: Berbhe takes Colhen's, as the ship board there shows Colhen's regions
    # (patch_town_routing.py); the NA's own docks (lobby_multiplayer_berbe) are maps the 1.69 engine does not list
    'lobby_maps': {'scripts/lobby_data.txt': ('berbe', 'colhen')},
    'files': ('maps/townmap/t04.tga',),
    'globs': ('materials/sprites/town_icon/*berbe*',)
             + tuple(f'scaleform/{folder}/{prefix}{name}.{ext}' for name in BERBHE_PORTRAITS
                     for folder, prefix, ext in (('npc_portrait', '', 'dds'), ('npc_small_portrait', '', 'tga'),
                                                 ('client_portrait', 'quest_client_', 'tga'))),
    'text': tuple(f'heroes_storyline_default_{npc}_xml_' for npc in BERBHE_NPCS)
            + tuple(f'heroes_npc_{npc}' for npc in BERBHE_NPCS)
            + ('map_message_title_berbe', 'map_message_title_suicideship', 'map_message_sub_title_berbe', 'map_message_title_battleship_s3',
               'map_message_title_minishop_ship', 'map_message_title_trademinipoppup_ship'),
    'text_as': {'HEROES_STORYLINE_DEFAULT_BERBHE_SQUAD_XML_STORY_BTN': 'HEROES_STORYLINE_DEFAULT_JORNIN_XML_6_BTN',
                FERRY_KEY + 'BERBE_1': FERRY_KEY + 'TALK_FERRY_COLHEN_15',
                FERRY_KEY + 'BERBE_MALINA_BTN': FERRY_KEY + 'TALK_FERRY_COLHEN_16_BTN',
                FERRY_KEY + 'BERBE_BERBHE_BTN': FERRY_KEY + 'TALK_FERRY_COLHEN_18_BTN',
                FERRY_KEY + 'BERBE_CANCEL_BTN': FERRY_KEY + 'TALK_FERRY_COLHEN_15_BTN',
                FERRY_KEY + 'BERBE_2': FERRY_KEY + 'TALK_FERRY_COLHEN_10',
                FERRY_KEY + 'BERBE_3': FERRY_KEY + 'TALK_FERRY_COLHEN_22',
                FERRY_KEY + 'BERBE_4': FERRY_KEY + 'TALK_FERRY_COLHEN_23'}}
# Who speaks in the Season 3 storylines (scripts/content/story_lines.py) and the 1.69 has no name for: the NPC blocks,
# portraits and names, and the icons of the story items (`s3-story` in stage_additions.json). The lines themselves
# come with the built storylines.
STORY_NPCS = ('gertrud', 'enok', 'spinos', 'deathfreeze', 'furymace', 'harkish', 'johanus', 'sixeye', 'soldier_ex',
              'ice_crystal', 'gremlin_kid', 'berbhe_temple', 'berbhe_blacksmith', 'berbhe_inn', 'berbhe_store', 'blawin_berbe',
              'reshau', '3_16_sample',
              's3ep8_', 'claire', 'templeknight', 'ceara_macha',  # EP8: the blocks S3EP8_*, and their portraits below
              's3ep9_', 'ss_lv2_',  # EP9 and the first lines of the next arc
              'neamhain_boss')  # the voice of the rift (SuicideSquad_M03)
STORY_PORTRAITS = STORY_NPCS + ('common_soldier_gray', 'role_gray', *(f'{name}_gray' for name in (
    'ruderek', 'ronaun', 'gillespie', 'enok', 'meer_human', 'bryn', 'spinos', 'claire')),
                                    'balor', 'balor_oneeye')
CONTENTS['s3-story'] = {
    'keywords': (), 'maps': (), 'needles': STORY_NPCS, 'shared': False,
    'scripts': ('scripts/npc_talk_menu.txt', 'scripts/page_menu.txt'),
    'globs': tuple(f'scaleform/{folder}/{prefix}{name}.{ext}' for name in STORY_PORTRAITS
                   for folder, prefix, ext in (('npc_portrait', '', 'dds'), ('npc_small_portrait', '', 'tga'),
                                               ('client_portrait', 'quest_client_', 'tga'))),
    'text': tuple(f'heroes_npc_{npc}' for npc in STORY_NPCS) + tuple(f'heroes_storyline_default_{npc}_xml_' for npc in STORY_NPCS)
            + ('storyitem_s3e0', 'questitem_s3e0', 'storyitem_dullahan_01', 'heroes_npc_macha', 'heroes_npc_kiahn', 'heroes_npc_neamhain', 'heroes_storyline_default_blank_xml_',
               'gameui_heroes_storylinelist_stage_berbe')}
# The interlude between EP6 and EP7, lived as Ceara (BB-9). What the transformation needs (HK12, polymorph.cpp of both
# DLLs): the sheet and the appearances it names, the status effect, the item with its icons, and what the client says.
CONTENTS['s3-interlude'] = {
    'keywords': (), 'maps': (), 'needles': ('npc_ceara',), 'shared': False,
    'files': ('scripts/change_csf_info.txt', 'csf/npc_ceara.csf', 'csf/npc_ceara_battle.csf'),
    'globs': ('models/player/fiona/npc_ceara_*',),
    'scripts': ('scripts/status_effect.txt', 'scripts/player_costume.txt', VARIATIONS, 'scripts/npc_talk_menu.txt'),
    'script_needles': {'scripts/status_effect.txt': ('"npc_polymorph"',), VARIATIONS: ('ceara_ex01',),
                       'scripts/npc_talk_menu.txt': ('"believer"', '"ceara_ex"', '"twomacha"', '"soldieres"', '"voice"'),
                       'scripts/player_costume.txt': ('models/player/fiona/npc_ceara_',)},
    'text': ('gameui_heroes_must_use_polymorph_item_outdoor', 'gameui_heroes_cannot_use_polymorph_item_npctalk',
             'gameui_heroes_inventory_dialog_use_item_statustoggle', 'gameui_heroes_cannot_launch_ship_during_polymorph',
             'heroes_npc_ceara', 'heroes_npc_swordwind', 'heroes_npc_believer', 'heroes_npc_twomacha',
             'heroes_npc_voice', 'heroes_npc_soldieres')}
# The NA's scrolls (enchants): no files of their own but the icons of their status effects; the lines of every scroll and
# set the 1.69 text lacks, written from what the server gives (scripts/content/tooltip_texts.py).
CONTENTS['na-scrolls'] = {
    'keywords': (), 'maps': (), 'needles': (), 'shared': False, 'tooltip_texts': True, 'korean': False,
    # what the artifact scrolls give (server-native/src/artifact_effects.cpp)
    'scripts': ('scripts/status_effect.txt',),
    'script_needles': {'scripts/status_effect.txt': ('"use_artifact_item_invoker"', '"stat_percent_adder"', '"vampiric_sp_aura"',
                                                    '"total_damage_by_health_modify"')},
    'own_text': {'HEROES_STATUS_NAME_ENCHANT_ATK_SPEED_EVENT_1': 'Attack Speed Boost',
                 'HEROES_STATUS_DESC_ENCHANT_ATK_SPEED_EVENT_1': 'Chance to increase your Attack Speed when hit.',
                 'HEROES_STATUS_NAME_ENCHANT_BUFF_ATK_SPEED_EVENT_1': 'Attack Speed Boost',
                 'HEROES_STATUS_DESC_ENCHANT_BUFF_ATK_SPEED_EVENT_1': 'Your Attack Speed is increased.',
                 # '0' and '0 SP' in the NA
                 'HEROES_STATUS_DESC_ENCHANT_BUFF_SP_RECOVERY_1': 'Restores 125 SP immediately.',
                 **{f'HEROES_STATUS_DESC_ENCHANT_{name}_1': 'Takes effect when you use an Artifact.'
                    for name in ('AMPLIFIED', 'CYCLICAL', 'DESTRUCTIVE', 'DEVOURING', 'ESCALATING', 'EXECUTING', 'FADING',
                                 'IMPALING', 'INDOMITABLE', 'PETRIFIED')}}}
# Regular content without files: the 1.69 lines left in Korean, in the NA English (stage_text_repair).
TEXT_REPAIR = 'na-text-repair'
CONTENTS[TEXT_REPAIR] = {'keywords': (), 'maps': (), 'needles': ()}
# seasonal map entries the 1.69 reads in a town's `map` block
TOWN_SEASONS = ('MapSelectDefault', 'MapSelectSpring', 'MapSelectHalloween', 'MapSelectWinter')


def lobby_maps_as_169(base: bytes, town: str, like: str) -> bytes:
    """A merge source for the 1.69 scripts/lobby_data.txt: under each root that has the town `like`, a block
    `town` with the same lobby maps. The NA file has other roots (`season3`...) and maps the 1.69 lacks."""
    root = kv_merge.parse(base)
    out = bytearray()
    for top in root.children:
        source = next((c for c in top.children if c.block and c.key.lower() == like), None) if top.block else None
        if source is None:
            continue
        if any(c.block and c.key.lower() == town for c in top.children):
            raise StageError(f'scripts/lobby_data.txt already has {town} under {top.key}.')
        lines = b''.join(b'\t\t"%s"\t"%s"\r\n' % (c.key.encode('latin-1'), c.value.encode('latin-1'))
                         for c in source.children if not c.block)
        out += b'"%s"\r\n{\r\n\t"%s"\r\n\t{\r\n%s\t}\r\n}\r\n' % (top.key.encode('latin-1'), town.encode('latin-1'), lines)
    if not out:
        raise StageError(f'scripts/lobby_data.txt has no town {like}.')
    return bytes(out)


def town_maps_as_169(data: bytes, staged: set[str]) -> bytes:
    """scripts/section_data2.txt of the NA with every town's `map` block in the 1.69 layout: the NA writes
    `"MapSelectDefault" { "map" "t04.bsp" "partition" ... }`, the 1.69 `"t04.bsp" "MapSelectDefault"`. A season
    whose BSP is not among `staged` (names with .bsp) takes the default one."""
    root = kv_merge.parse(data)
    edits = []
    for town in root.children:
        block = next((c for c in town.children if c.block and c.key.lower() == 'map'), None) if town.block else None
        seasons = {c.key: next((v.value for v in c.children if not v.block and v.key.lower() == 'map'), None)
                   for c in (block.children if block else []) if c.block}
        if not seasons or not seasons.get(TOWN_SEASONS[0]):
            continue
        default = seasons[TOWN_SEASONS[0]]
        newline = b'\r\n' if b'\r\n' in data else b'\n'
        lines = [b'\t\t"%s"\t"%s"' % ((seasons.get(s) if (seasons.get(s) or '').lower() in staged else default).encode('latin-1'),
                                       s.encode('latin-1')) for s in TOWN_SEASONS]
        opening = data.index(b'{', block.start, block.close)
        edits.append((opening + 1, block.close, newline + newline.join(lines) + newline + b'\t'))
    out = bytearray(data)
    for start, end, text in sorted(edits, reverse=True):
        out[start:end] = text
    return bytes(out)


EVENT_BLOCK = re.compile(rb'^[ \t]*"[^"\r\n]*"[ \t]*\r?\n[ \t]*\{[^{}]*?"event"[ \t]+"(AE_[A-Z0-9_]+)[^{}]*?\}[ \t]*(?:\r?\n|$)', re.M)
EVENT_COMMENT = re.compile(rb'^[ \t]*//[^\r\n]*__AEE__[^\r\n]*"(AE_[A-Z0-9_]+)[^\r\n]*(?:\r?\n|$)', re.M)
OUR_EVENTS = (ROOT / 'client-native/include/anim_events.h', *sorted((ROOT / 'server-native/src').glob('*.cpp')))
OUR_EVENT = re.compile(rb'\{"(AE_[A-Z0-9_]+)"')  # both DLLs, and the ones of a monster of ours
AE_NAME = re.compile(rb'(AE_[A-Z0-9_]{2,64})\x00')
LUMP_TEXDATA_STRINGS = 43
LUMP_GAME = 35
LUMP_ENTITIES = 0
LUMP_PAKFILE = 40
STATIC_PROP_NAME = 128
GAME_LUMP_ENTRY = 20


class StageError(ValueError):
    pass


def known_events(bins: list[Path]) -> set[str]:
    """`AE_*` names the 1.69 DLLs carry (the event tables of client.dll and server.dll) and the ones our C++ adds."""
    out = {m.group(1).decode() for source in OUR_EVENTS for m in OUR_EVENT.finditer(source.read_bytes())}
    for path in bins:
        if path.is_file():
            out |= {m.group(1).decode() for m in AE_NAME.finditer(path.read_bytes())}
    return out


def without_unknown_events(data: bytes, known: set[str]) -> tuple[bytes, list[str]]:
    """A model event script without the frame blocks (and their __AEE__ comment lines) of unknown events."""
    removed = []

    def drop(match):
        name = match.group(1).decode()
        if name in known:
            return match.group(0)
        removed.append(name)
        return b''
    data = EVENT_BLOCK.sub(drop, data)
    data = EVENT_COMMENT.sub(lambda m: m.group(0) if m.group(1).decode() in known else b'', data)
    return data, removed


def is_event_script(rel: str) -> bool:
    return rel.startswith('models/') and rel.endswith('.txt')


EVENT_EFFECT = re.compile(rb'effects[\\/][A-Za-z0-9_\\/.\-]+?\.efx', re.IGNORECASE)


def event_effects(data: bytes) -> list[str]:
    """Effect files an animation event script plays (`AE_CL_PLAY_EFFECT effects\\cutscene\\S3_dullahan\\wind_start.efx`):
    the Dullahan's opening scene named 37 effects no keyword of the content found and played none (N95-3)."""
    return sorted({name.decode('latin-1').replace(chr(92), '/').lower() for name in EVENT_EFFECT.findall(data)})


CUTSCENE_CAMERA = 'models/editor/cutscene_cam.mdl'
CUTSCENE_ANIMATIONS = 'models/editor/_anim/'
INCLUDE_COUNT, INCLUDE_INDEX, MDL_LENGTH = 0x150, 0x154, 0x4C


def camera_with_cutscenes(camera: bytes, models: list[str]) -> bytes:
    """The 1.69 cutscene camera model with more animation models in its include list. The camera of every scene
    (npc_camera, models/Editor/cutscene_cam.mdl) takes its sequences from the included
    models/editor/_anim/<scene>.mdl; the 1.69 lists the 104 scenes it shipped, so the camera of an NA scene
    (CS_dullahan_begin of s3_ch2_ep3_dullahan.mdl) stood still (N95-3, 2026-12-22). The table (8 bytes per entry:
    label and name offsets from the entry) is written again at the end of the file with the new names."""
    if camera[:4] != b'IDST' or struct.unpack_from('<i', camera, 4)[0] != 44:
        raise StageError('The cutscene camera is not a version 44 model.')
    names = include_names(camera)
    have = {n.replace(chr(92), '/').lower() for n in names}
    added = [m for m in sorted(set(models)) if m.lower() not in have]
    if not added:
        return camera
    return with_includes(camera, names + added)


def include_names(model: bytes) -> list[str]:
    count, index = struct.unpack_from('<ii', model, INCLUDE_COUNT)
    names = []
    for i in range(count if 0 < index < len(model) else 0):
        at = index + 8 * i
        start = at + struct.unpack_from('<i', model, at + 4)[0]
        names.append(model[start:model.index(b'\0', start)].decode('latin-1'))
    return names


def with_includes(model: bytes, names: list[str]) -> bytes:
    """The model with this include list, in a new table at the end of the file."""
    out = bytearray(model)
    out += b'\0' * (-len(out) % 4)
    table = len(out)
    out += bytes(8 * len(names))
    for i, name in enumerate(names):
        struct.pack_into('<ii', out, table + 8 * i, 0, len(out) - (table + 8 * i))
        out += name.encode('latin-1') + b'\0'
    out += b'\0' * (-len(out) % 4)
    struct.pack_into('<ii', out, INCLUDE_COUNT, len(names), table)
    struct.pack_into('<i', out, MDL_LENGTH, len(out))
    return bytes(out)


OWN_COPY = '_na'  # `morbus_attack_motion_na.mdl`: the NA's version of a file the 1.69 has under the plain name


def sequence_names(model: bytes) -> set[bytes]:
    """Sequences a model holds itself (studiohdr: count at 188, table at 192, 212 bytes each, label at +4)."""
    count, at = struct.unpack_from('<ii', model, 188)
    out = set()
    for i in range(count if 0 < at < len(model) else 0):
        row = at + 212 * i
        name = row + struct.unpack_from('<i', model, row + 4)[0]
        out.add(model[name:model.index(b'\0', name)].lower())
    return out


def newer(rel: str, na: bytes, lab: bytes) -> bool:
    """The NA's animation model or event script has sequences the 1.69's one of the same name lacks."""
    names = sequence_names if rel.endswith('.mdl') else lambda text: set(named_blocks.blocks(text))
    return bool(names(na) - names(lab))


def own_motions(rel: str, data: bytes, own) -> tuple[bytes, dict[str, str]]:
    """A monster's model or event script with the shared animation files the 1.69 has in an older version replaced by
    copies of the NA's under a name of their own (`own(path)` tells which); copy -> NA path. The Rock's blows are in
    the NA's morbus_attack_motion.mdl and the 1.69's has none of them: the boss stood still (HK3)."""
    copies: dict[str, str] = {}

    def renamed(name: str) -> str:
        path = name.replace(chr(92), '/').lower()
        path = path if path.startswith('models/') else 'models/' + path
        if not own(path):
            return name
        stem, dot, extension = name.rpartition('.')
        copies[f"{path.rpartition('.')[0]}{OWN_COPY}.{extension.lower()}"] = path
        return f'{stem}{OWN_COPY}{dot}{extension}'

    if rel.endswith('.mdl'):
        names = include_names(data)
        new = [renamed(n) for n in names]
        return (with_includes(data, new) if copies else data), copies
    if rel.endswith('.txt'):
        data = named_blocks.INCLUDE.sub(lambda m: m.group(0).replace(m.group(1), renamed(m.group(1).decode('latin-1')).encode('latin-1')), data)
    return data, copies


SPRP = int.from_bytes(b'sprp', 'big')
# Static-prop lump of a Vindictus BSP: model names (128 bytes each), leaves (2 bytes each), the prop count, 4 bytes,
# 16 bytes per prop and then one entry per prop: 60 bytes in the 1.69 (versions 5 and 6), 64 in the NA's version 7
# and 72 in its version 8, the extra bytes at the end of each entry. The 1.69 engine reads 60 bytes whatever the
# version (engine.dll 0x421b22b5), so a newer lump is read out of step from the second prop on and the map load
# stops on a null model (BB-1, 2026-12-21). Measured on 3_15 (1.69 v6, NA v7) and 3_19 (1.69 v6, NA v8).
STATIC_PROP_ENTRY = {7: 64, 8: 72}
STATIC_PROP_169 = 60
STATIC_PROP_VERSION = 6


# Names `cc_change_town_state` knows in the 1.69 client.dll (table at 0x38c9d640, read until a null pointer:
# a name that is not there ends in the CRT's invalid-parameter break, the crash on entering Berbhe's inn) and
# the 1.69 name of the same state for the names the NA added. The names keep their length: the entity lump
# is rewritten in place.
TOWN_STATES_169 = ('t01', 't01_dock', 't01_store', 't01_bs', 't01_adv_guild', 't01_inn', 't01_magic', 't01_adv_store',
                   'lobby_multiplayer', 't01_dock_v3', 'square', 'dormitory', 'wharf', 'morvan_inn')
TOWN_STATE_AS_169 = {'t04_inn': 't01_inn'}
TOWN_STATE = re.compile(rb'(cc_change_town_state[ \t]+)([A-Za-z0-9_]+)')


def town_states_as_169(data: bytes) -> bytes:
    """The BSP with the town states of its entity lump under names the 1.69 knows."""
    if data[:4] != b'VBSP':
        return data
    offset, length = struct.unpack_from('<ii', data, 8 + 16 * LUMP_ENTITIES)

    def known(match: re.Match) -> bytes:
        name = match.group(2).decode('latin-1')
        if name.lower() in TOWN_STATES_169:
            return match.group(0)
        other = TOWN_STATE_AS_169.get(name.lower())
        if other is None or len(other) != len(name):
            raise StageError(f'The map sets the town state {name}, which the 1.69 does not know.')
        return match.group(1) + other.encode('latin-1')

    entities = TOWN_STATE.sub(known, data[offset:offset + max(0, length)])
    return data[:offset] + entities + data[offset + len(entities):]


def static_props_as_169(data: bytes) -> bytes:
    """The BSP with its static-prop lump in the 1.69 layout (version 6); the same bytes when it already is."""
    if data[:4] != b'VBSP':
        return data
    offset, length = struct.unpack_from('<ii', data, 8 + 16 * LUMP_GAME)
    if length < 4:
        return data
    for i in range(max(0, min(struct.unpack_from('<i', data, offset)[0], 64))):
        entry_at = offset + 4 + GAME_LUMP_ENTRY * i
        ident, flags, version, at, size = struct.unpack_from('<iiiii', data, entry_at)
        if ident != SPRP or version <= STATIC_PROP_VERSION:
            continue
        if version not in STATIC_PROP_ENTRY or flags or at < 0 or at + size > len(data) or size < 12:
            raise StageError(f'Static-prop lump version {version} (flags {flags}) is not one this stager converts.')
        entry = STATIC_PROP_ENTRY[version]
        try:
            names = struct.unpack_from('<i', data, at)[0]
            leaves_at = at + 4 + STATIC_PROP_NAME * names
            leaves = struct.unpack_from('<i', data, leaves_at)[0]
            count_at = leaves_at + 4 + 2 * leaves
            count = struct.unpack_from('<i', data, count_at)[0]
        except struct.error:
            names = leaves = count = count_at = -1
        props_at = count_at + 4 + 4 + 16 * count
        if names < 0 or leaves < 0 or count < 0 or props_at + entry * count != at + size:
            raise StageError(f'Static-prop lump version {version} does not have {count} entries of {entry} bytes.')
        props = b''.join(data[props_at + entry * k: props_at + entry * k + STATIC_PROP_169] for k in range(count))
        lump = data[at:props_at] + props
        out = bytearray(data)
        out[at:at + size] = lump + bytes(size - len(lump))  # in place: no other offset of the file moves
        struct.pack_into('<iiiii', out, entry_at, ident, flags, STATIC_PROP_VERSION, at, len(lump))
        return bytes(out)
    return data


ENTITY_FILE = re.compile(rb'"(?:model|filename)"[ \t]+"([^"\r\n]{5,200})"', re.I)


def bsp_dependencies(data: bytes) -> list[str]:
    """Materials (TexDataStringData), static-prop models (game lump `sprp`) and the files the entity lump names
    (models of prop_dynamic and the like, sprites, colour-correction tables) of a BSP."""
    if data[:4] != b'VBSP':
        return []
    out = []
    offset, length = struct.unpack_from('<ii', data, 8 + 16 * LUMP_ENTITIES)
    for found in ENTITY_FILE.findall(data[offset:offset + max(0, length)]):
        name = found.decode('latin-1').replace('\\', '/').lower()
        if name.endswith('.mdl') and name.startswith('models/'):
            out.append(name)
        elif name.endswith('.vmt'):  # a sprite: `sprites/fires/fire08.vmt`
            out.append(name if name.startswith('materials/') else 'materials/' + name)
        elif name.endswith('.raw') and name.startswith('materials/'):
            out.append(name)
    offset, length = struct.unpack_from('<ii', data, 8 + 16 * LUMP_TEXDATA_STRINGS)
    for name in data[offset:offset + length].split(b'\0'):
        if name:
            out.append('materials/' + name.decode('latin-1').replace('\\', '/').lower() + '.vmt')
    offset, length = struct.unpack_from('<ii', data, 8 + 16 * LUMP_GAME)
    if length >= 4:
        count = struct.unpack_from('<i', data, offset)[0]
        for i in range(max(0, min(count, 64))):
            # the Vindictus game lump entry is 20 bytes: id, flags, version, offset, length (int32 each);
            # read in both the NA and the 1.69 BSPs (3_23: `prps`, version 7)
            ident, _, _, at, size = struct.unpack_from('<iiiii', data, offset + 4 + GAME_LUMP_ENTRY * i)
            if ident == int.from_bytes(b'sprp', 'big') and size >= 4:
                names = struct.unpack_from('<i', data, at)[0]
                for k in range(max(0, min(names, 4096))):
                    raw = data[at + 4 + STATIC_PROP_NAME * k: at + 4 + STATIC_PROP_NAME * (k + 1)]
                    name = raw.split(b'\0')[0].decode('latin-1').replace('\\', '/').lower()
                    if name:
                        out.append(name)
    return out


def map_under_name(data: bytes, name: str, new: str) -> bytes:
    """The BSP of the map `name` for a file called `new`: the engine looks for the reflections of what moves under the
    name of the file (`maps/<file>/c<x>_<y>_<z>`, `cubemapdefault`), so the pak lump carries them under both. The
    materials of the walls name theirs in full and stay as they are."""
    offset, length = struct.unpack_from('<ii', data, 8 + 16 * LUMP_PAKFILE)
    if any(struct.unpack_from('<i', data, 8 + 16 * i)[0] > offset for i in range(64)) or length < 22:
        raise StageError(f'The pak lump of {name} is not the last one of the file.')
    folder, out = f'materials/maps/{name}/', io.BytesIO()
    with zipfile.ZipFile(io.BytesIO(data[offset:offset + length])) as pak, zipfile.ZipFile(out, 'w', zipfile.ZIP_STORED) as grown:
        for entry in pak.infolist():
            content = pak.read(entry)
            rel = entry.filename.replace('\\', '/')
            names = [entry.filename]
            if rel.lower().startswith(folder) and rel.lower().endswith('.vtf'):
                names.append(f'materials/maps/{new}/{rel[len(folder):]}')
            for inner in names:
                grown.writestr(zipfile.ZipInfo(inner, entry.date_time), content)
    lump = out.getvalue()
    head = bytearray(data[:offset])
    struct.pack_into('<ii', head, 8 + 16 * LUMP_PAKFILE, offset, len(lump))
    return bytes(head) + lump


def bsp_embedded(data: bytes) -> dict[str, bytes]:
    """Files a BSP carries in its pak lump: the materials vbsp patches with the map's cubemaps
    (`maps/<map>/<material>_<x>_<y>_<z>.vmt`, a `patch` that includes the base material) and the cubemaps.
    The map names the patched material; the base it includes is a file the client must have."""
    if data[:4] != b'VBSP':
        return {}
    offset, length = struct.unpack_from('<ii', data, 8 + 16 * LUMP_PAKFILE)
    if length < 22:
        return {}
    try:
        with zipfile.ZipFile(io.BytesIO(data[offset:offset + length])) as pak:
            return {i.filename.replace('\\', '/').lower(): pak.read(i) for i in pak.infolist() if not i.is_dir()}
    except (zipfile.BadZipFile, NotImplementedError, OSError) as error:
        raise StageError(f'The map\'s pak lump cannot be read: {error}') from error


def named_tables(files) -> list[str]:
    """The scripts whose blocks the event scripts name, the content's usual ones first."""
    first = [rel for rel in SHARED_SCRIPTS if rel in files and rel != VARIATIONS and not Path(rel).name.startswith('weapon_')]
    return first + sorted(rel for rel in files if named_blocks.SOUND_TABLES.fullmatch(rel) and 'relationship' not in rel and rel not in first)


def monster_weapon(block: bytes) -> tuple[str, str]:
    """(weapon script, entry number) of a variation of npc_variations.txt."""
    get = lambda key: next((m.group(1).decode('latin-1').lower() for m in re.finditer(rb'(?i)"' + key + rb'"\s+"([^"]*)"', block)), '')  # noqa: E731
    return f"scripts/{get(b'additionalequipment') or 'weapon_meleebase'}.txt", get(b'weapon_sub_type')


def weapon_entry(script: bytes, kind: str) -> list[str]:
    """Models of a numbered entry of a weapon script."""
    stack, out = [kv_merge.parse(script)], set()
    while stack:
        node = stack.pop()
        for c in node.children:
            if c.block and c.key == kind:
                out |= {v.value.replace('\\', '/').lower() for v in c.children if v.key.lower() in ('viewmodel', 'playermodel') and v.value}
            elif c.block:
                stack.append(c)
    return sorted(out)


def variation_models(script: bytes, wanted: dict[str, set | None]) -> set[str]:
    """Model paths of npc_variations.txt (`model`, and what a monster wears or carries under names of its own: `crown`,
    `barrel`): a whole class block (None) or the named variations and their bases."""
    out = set()
    for node in variation_nodes(kv_merge.parse(script), wanted):
        stack = [node]
        while stack:
            for c in stack.pop().children:
                if c.block:
                    stack.append(c)
                elif c.value and (c.key.lower() == 'model' or c.value.lower().endswith('.mdl')):
                    out.add(c.value.replace('\\', '/').lower())
    return out


def variation_blocks(script: bytes, wanted: dict[str, set | None]) -> list[bytes]:
    return [script[n.start:n.end] for n in variation_nodes(kv_merge.parse(script), wanted)]


def variation_nodes(root, wanted: dict[str, set | None]) -> list:
    out = []
    top = next((n for n in root.children if n.key.lower() == 'npc_variations'), root)
    for node in top.children:
        if node.key not in wanted or not node.block:
            continue
        variations = wanted[node.key]
        chosen = set()
        pending = set(variations) if variations is not None else {v.key for v in node.children}
        while pending:
            name = pending.pop()
            chosen.add(name)
            block = next((v for v in node.children if v.key == name and v.block), None)
            base = next((c.value for c in block.children if c.key == 'base' and not c.block), None) if block else None
            if base and base not in chosen:
                pending.add(base)
        out += [v for v in node.children if v.key in chosen and v.block]
    return out


def content_monsters(slug: str, na_db: Path, base_db: Path) -> dict[str, set | None]:
    """(class -> variations) of the content's quests and monsters (stage_additions.json), None = the whole class."""
    import sqlite3  # noqa: PLC0415
    from contextlib import closing  # noqa: PLC0415
    spec = stage_imports.load_spec()
    content = next((c for c in spec.get('contents', []) if c['slug'] == slug), None)
    if content is None or not na_db.is_file() or not base_db.is_file():
        return {}
    if content.get('monster_difficulty') is not None:
        return {}  # a mode over monsters the 1.69 or another content has (Ein Lacher): their files are there already
    with closing(sqlite3.connect(f'file:{na_db}?mode=ro', uri=True)) as na, \
            closing(sqlite3.connect(f'file:{base_db}?mode=ro', uri=True)) as base:
        cols, rows = stage_imports.select(na, base, content, spec.get('era', []))['MonsterInfo']
        have = {r[0] for r in base.execute('SELECT DISTINCT Class FROM MonsterInfo')}
    out: dict[str, set | None] = {}
    for row in rows:
        cls, variation = row[cols.index('Class')], row[cols.index('Variation')]
        if cls not in have:
            out[cls] = None
        elif out.get(cls, set()) is not None:
            out.setdefault(cls, set()).add(variation)
    return out


TEXT_KEY = re.compile(r'(?i)(?:heroes|gameui)_[a-z0-9_]+')


def content_rows(slug: str, na_db: Path, base_db: Path) -> tuple[set[str], set[str]]:
    """What the content's imported rows name besides the keyword searches: (text keys in lower case, NA files).
    Text keys: a quest's title, description and stage name, each goal's description (HEROES_QUEST_GOAL_<id>, which
    no needle of the content finds). Files: the battle's banner and the portrait of who asks for it."""
    import sqlite3  # noqa: PLC0415
    from contextlib import closing  # noqa: PLC0415
    spec = stage_imports.load_spec()
    content = next((c for c in spec.get('contents', []) if c['slug'] == slug), None)
    if content is None or not na_db.is_file() or not base_db.is_file():
        return set(), set()
    with closing(sqlite3.connect(f'file:{na_db}?mode=ro', uri=True)) as na, \
            closing(sqlite3.connect(f'file:{base_db}?mode=ro', uri=True)) as base:
        tables = stage_imports.select(na, base, content, spec.get('era', []))
    cols, rows = tables.get('QuestInfo', ((), ()))
    quests = [(row[cols.index('ID')], row[cols.index('Client')]) for row in rows] if 'Client' in cols else []
    cols, rows = tables.get('StatusEffectGroupInfo', ((), ()))
    return row_keys(rows for _, rows in tables.values()), quest_files(quests) | status_files(dict(zip(cols, r)) for r in rows)


def tooltip_tokens(na_root: Path) -> dict[str, str]:
    """The scroll and set lines the 1.69 text lacks, for the server's content with every stage import."""
    import sqlite3  # noqa: PLC0415
    from contextlib import closing  # noqa: PLC0415
    import content_additions  # noqa: PLC0415
    import tooltip_texts  # noqa: PLC0415
    from export_cash_shop import LOCALIZED  # noqa: PLC0415
    old = tooltip_texts.lines(LOCALIZED.read_bytes().decode('utf-16'))
    na = tooltip_texts.lines((na_root / TEXT_SOURCE).read_bytes().decode('utf-16'))
    with closing(content_additions.connect(content_additions.SERVER_DATABASE)) as db, \
            closing(sqlite3.connect(f'file:{stage_imports.NA_DATABASE}?mode=ro', uri=True)) as na_db:
        sets = tooltip_texts.set_tokens(db, old, na)
        # a set line of the 1.69 stays as it is in the client; the panel's catalog takes the server's numbers
        return ({k: v for k, v in sets.items() if v and tooltip_texts.english(old, k) is None}
                | tooltip_texts.scroll_tokens(db, old, na, tooltip_texts.na_effects(na_db, na)))


def quest_files(quests) -> set[str]:
    """NA files of (quest id, client) pairs: the Battle Info banner of the quest's target and the client's portrait."""
    out = set()
    for quest, client in quests:
        out.add(f'scaleform/target_monster/{quest}_target.tga'.lower())
        if client:
            out.add(f'scaleform/client_portrait/quest_client_{client}.tga'.lower())
    return out


def status_files(rows) -> set[str]:
    """NA files of status effects: what is drawn while each one begins, lasts and ends, and its icon."""
    out = set()
    for row in rows:
        out |= {v.replace(chr(92), '/').lower() for v in row.values() if isinstance(v, str) and v.lower().endswith('.efx')}
        if row.get('IconType'):
            out.add(f"scaleform/status_effect_icon/{row['IconType']}.tga".lower())
    return out


def row_keys(tables) -> set[str]:
    return {value.lower() for rows in tables for row in rows for value in row
            if isinstance(value, str) and TEXT_KEY.fullmatch(value)}


TEXT_SOURCE = 'resource/localized_text/english/heroes_text_english.txt'
TEXT_FILE = 'content-text.json'
LOAD_MINIMAP = re.compile(rb'load_minimap ([A-Za-z0-9_]+)')
MINIMAP_IMAGE = re.compile(rb'"map_image_path"\s+"img://([^"\r\n]+)"')
TOKEN_LINE = re.compile(r'^[ \t]*"([^"\r\n]+)"[ \t]+"((?:[^"\\\r\n]|\\.)*)"', re.M)


def content_text(text: bytes, needles: tuple[str, ...], keys: frozenset[str] | set[str] = frozenset()) -> dict[str, str]:
    """NA English tokens whose key names the content (a needle) or is one of `keys` (lower case), from the UTF-16
    resource file; the client copy adds the missing ones."""
    decoded = text.decode('utf-16') if text[:2] in (b'\xff\xfe', b'\xfe\xff') else text.decode('utf-8', 'replace')
    out = {}
    for key, value in TOKEN_LINE.findall(decoded):
        if key.lower() in keys or any(n in key.lower() for n in needles):
            out.setdefault(key, value)
    return out


def map_pictures(name: str, source: str, data: bytes, na: dict[str, Path]) -> dict[str, str]:
    """Staged path -> NA path of what the client looks for by the name of a map, which nothing in the BSP's lumps of
    materials and models says: the loading screen (client.dll, `img://scaleform/loading/%s.dds` and `%s_%d.dds`) and
    the minimap, a text file and the picture it names. A map of several floors changes the minimap with a command of
    its triggers (`load_minimap 3_20h_b`). `source` is the map's name in the NA; what the NA lacks is left out."""
    variant = re.compile(rf'scaleform/loading/{re.escape(source)}((?:_[1-9][0-9]*)?\.dds)')
    out = {f'scaleform/loading/{name}{m.group(1)}': rel for rel in na if (m := variant.fullmatch(rel))}
    floors = {f.decode('latin-1').lower() for f in LOAD_MINIMAP.findall(data)} - {source}
    for staged, floor in ((name, source), *((f, f) for f in sorted(floors))):
        text = f'maps/minimap/{floor}_minimap.vdf'
        if text in na:
            out[f'maps/minimap/{staged}_minimap.vdf'] = text
            out.update({m: m for i in MINIMAP_IMAGE.findall(na[text].read_bytes()) if (m := i.decode('latin-1').lower()) in na})
    return out


def add_map_pictures(folder: Path, na_root: Path, lab_root: Path) -> list[str]:
    """Adds to a staged content the pictures of its maps (map_pictures) that it and the 1.69 lack: the contents staged
    before the stager knew them. No other file changes; the manifest gets the new lines."""
    path = folder / MANIFEST
    manifest = json.loads(path.read_text(encoding='utf-8'))
    na, lab = sc.game_files(na_root), sc.game_files(lab_root)
    records = {f['path']: f for f in manifest['files']}
    added = []
    for bsp in [f for f in manifest['files'] if f['path'].endswith('.bsp')]:
        pictures = map_pictures(Path(bsp['path']).stem, Path(bsp['source']).stem.lower(), (folder / bsp['path']).read_bytes(), na)
        for rel, source_rel in pictures.items():
            if rel in records or rel in lab:
                continue
            data = na[source_rel].read_bytes()
            (folder / rel).parent.mkdir(parents=True, exist_ok=True)
            (folder / rel).write_bytes(data)
            records[rel] = {'path': rel, 'source': na[source_rel].relative_to(na_root).as_posix(), 'source_sha256': sc.sha256(data),
                            'sha256': sc.sha256(data), 'converted': False, 'bytes': len(data)}
            added.append(rel)
    if added:
        manifest['files'] = [records[k] for k in sorted(records)]
        path.write_text(json.dumps(manifest, indent=1), encoding='utf-8')
    return added


def map_files(na: dict[str, Path], patterns: tuple[str, ...]) -> dict[str, str]:
    """Staged path (maps/<name>/<name>.bsp) -> NA path (maps/<name>.bsp) of the content's BSPs."""
    out = {}
    for rel in na:
        if rel.startswith('maps/') and rel.endswith('.bsp') and rel.count('/') == 1:
            name = rel[len('maps/'):-len('.bsp')]
            if any(fnmatch.fnmatchcase(name, p) for p in patterns):
                out[f'maps/{name}/{name}.bsp'] = rel
    return out


def stage(slug: str, na_root: Path, lab_root: Path, out: Path, monsters: dict | None = None, bins: list[Path] | None = None,
          maps: bool = True, text_keys: set[str] | None = None,
          quest_files: set[str] | None = None, tooltip_text: dict[str, str] | None = None) -> dict:
    if slug not in CONTENTS:
        raise StageError(f'Unknown content {slug}; known: {sorted(CONTENTS)}')
    spec = CONTENTS[slug]
    na = sc.game_files(na_root)
    lab_files = sc.game_files(lab_root)
    lab = set(lab_files)
    known = known_events(bins if bins is not None else [LAB_BIN / 'client.dll', LAB_BIN / 'server.dll'])
    if VARIATIONS in na and monsters:
        models = variation_models(na[VARIATIONS].read_bytes(), monsters)
    else:
        models = set()
    globs = spec.get('globs', ())
    selected = {p for p in na if p.startswith(PREFIXES) and not sc.EXCLUDE.search(p)
                and (sc.selected(p, spec['keywords']) or any(fnmatch.fnmatchcase(p, g) for g in globs))}
    # item icons of the content's imported items (stage_imports.py; the class stager's rule)
    icons = sc.imported_icons(slug, na, stage_imports.IMPORTS / f'{slug}.db3')
    queue = sorted(((selected | icons | {m for m in models if m in na}) - lab)
                   | {m[:-4] + '.txt' for m in models if m[:-4] + '.txt' in na} - lab)
    sources = {p: p for p in queue}
    for rel in spec.get('files', ()):  # files by their NA path, outside the game folders the keywords search
        if rel not in na:
            raise StageError(f'The NA tree has no {rel}.')
        if rel not in lab:
            queue.append(rel)
    queue += sorted(rel for rel in quest_files or () if rel in na and rel not in lab and rel not in queue)
    if maps:
        for staged, source in map_files(na, spec['maps']).items():
            if staged not in lab:
                queue.append(staged)
                sources[staged] = source
        # an NA map beside the 1.69's of the same name (`maps_as`: new name -> NA name)
        for new, name in spec.get('maps_as', {}).items():
            staged, source = f'maps/{new}/{new}.bsp', f'maps/{name}.bsp'
            if source not in na:
                raise StageError(f'The NA tree has no {source}.')
            queue.append(staged)
            sources[staged] = source
    compared: dict[str, bool] = {}

    def is_newer(rel: str) -> bool:
        if rel not in compared:
            compared[rel] = rel in lab and rel in na and newer(rel, na[rel].read_bytes(), lab_files[rel].read_bytes())
        return compared[rel]

    records: dict[str, dict] = {}
    missing: set[str] = set()
    stripped: dict[str, list[str]] = {}
    trail_overflows: dict[str, list[dict]] = {}  # weapons that would lose trails (trail_slots.py); none so far
    tables, have, words, needles = {}, {}, set(), {}
    if spec.get('shared', True):
        tables = {rel: named_blocks.blocks(na[rel].read_bytes()) for rel in named_tables(na) if rel in lab}
        have = {rel: set(named_blocks.blocks(lab_files[rel].read_bytes())) for rel in tables}
        if VARIATIONS in na and monsters:
            for block in variation_blocks(na[VARIATIONS].read_bytes(), monsters):
                words |= named_blocks.block_words(block)
                script, kind = monster_weapon(block)
                if script in na and script in lab:
                    for model in weapon_entry(na[script].read_bytes(), kind):
                        queue += [model] if model in na and model not in lab else []
                        needles.setdefault(script, set()).add(Path(model).stem)
    replacing: dict[str, bytes] = {}
    for rel in sorted(p for p in na if any(fnmatch.fnmatchcase(p, g) for g in spec.get('replace', ()))):
        data = na[rel].read_bytes()
        if rel.endswith('.vtf'):
            data = texture_standard.standardize(data)
        if is_event_script(rel):
            if known:
                data, removed = without_unknown_events(data, known)
                if removed:
                    stripped[rel] = sorted(set(removed))
            words |= named_blocks.event_words(data)
            queue += [n for n in event_effects(data) + named_blocks.includes(data) if n in na and n not in lab]
        replacing[rel] = fixed(spec, rel, data, na)
    named: dict[str, dict[bytes, bytes]] = {}
    while True:
        if not queue:
            # the blows, projectiles, areas and sounds the event scripts and the monsters name, and what those need
            reached = named_blocks.closure(words, tables)
            named = {t: new for t, found in reached.items() if (new := {n: b for n, b in found.items() if n not in have[t]})}
            own = tuple(n.encode('latin-1') for n in spec['needles'])  # lines of these go into the 1.69's blocks too
            queue = sorted({rel for t, found in reached.items() for name, block in found.items()
                            if name not in have[t] or any(n in block.lower() for n in own) for rel in named_blocks.files(block)
                            if rel in na and rel not in lab and rel not in records})
            if not queue:
                break
        rel = queue.pop()
        if rel in records:
            continue
        source_rel = sources.get(rel, rel)
        source = na[source_rel].read_bytes()
        data = mdl_v45_to_v44.for_169(source)
        data = sc.pbs_material(rel, data, lambda p: p in lab or p in na)
        if rel.endswith('.vtf'):
            data = texture_standard.standardize(data)  # the import standard: DXT1/DXT5 within the side limit
        if rel.endswith('.bsp'):
            data = static_props_as_169(data)  # the NA static-prop lump (version 7 or 8) in the 1.69 layout
            data = town_states_as_169(data)
            if (name := Path(source_rel).stem) != Path(rel).stem:
                data = map_under_name(data, name, Path(rel).stem)
        if is_event_script(rel) and known:
            data, removed = without_unknown_events(data, known)
            if removed:
                stripped[rel] = sorted(set(removed))
        data = fixed(spec, rel, data, na)
        if rel.startswith('models/monster/') and rel.endswith(('.mdl', '.txt')):
            data, copies = own_motions(rel, data, is_newer)
            sources.update(copies)
        target = out / rel
        if not target.is_file() or sc.sha256(target.read_bytes()) != sc.sha256(data):
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
        records[rel] = {'path': rel, 'source': na[source_rel].relative_to(na_root).as_posix(), 'source_sha256': sc.sha256(source),
                        'sha256': sc.sha256(data), 'converted': data != source, 'bytes': len(data)}
        exists = lambda p: p in lab or p in na  # noqa: E731
        if rel.endswith('.bsp'):
            embedded = bsp_embedded(data)
            needs = bsp_dependencies(data) + [n for name, inner in sorted(embedded.items())
                                             for n in sc.dependencies(name, inner, lambda p: p in embedded or exists(p))]
            needs = [n for n in needs if n not in embedded]
            pictures = map_pictures(Path(rel).stem, Path(source_rel).stem, data, na)
            sources.update({k: v for k, v in pictures.items() if k not in sources})
            needs += pictures
        else:
            needs = sc.dependencies(rel, data, exists)
            if is_event_script(rel):
                needs += [n for n in event_effects(data) + named_blocks.includes(data) if n not in needs]
                words |= named_blocks.event_words(data)
        for need in needs:
            if need in records or need in lab:
                continue
            if need in na or need in sources:
                queue.append(need)
                sources.setdefault(need, need)
            else:
                missing.add(need)
    # files built from NA files that do not go themselves (`made`: path -> function, its NA files)
    for rel, (make, inputs) in spec.get('made', {}).items():
        if absent := [p for p in inputs if p not in na]:
            raise StageError(f'The NA tree has no {absent}.')
        parts = [na[p].read_bytes() for p in inputs]
        data = make(*parts)
        (out / rel).parent.mkdir(parents=True, exist_ok=True)
        (out / rel).write_bytes(data)
        records[rel] = {'path': rel, 'source': ' + '.join(na[p].relative_to(na_root).as_posix() for p in inputs),
                        'source_sha256': sc.sha256(b''.join(parts)), 'sha256': sc.sha256(data), 'converted': True, 'bytes': len(data)}
    replaces = []
    for rel, data in replacing.items():
        source = na[rel].read_bytes()
        target = out / 'replace' / rel
        target.parent.mkdir(parents=True, exist_ok=True)
        if not target.is_file() or sc.sha256(target.read_bytes()) != sc.sha256(data):
            target.write_bytes(data)
        replaces.append({'path': rel, 'source': na[rel].relative_to(na_root).as_posix(), 'source_sha256': sc.sha256(source),
                         'sha256': sc.sha256(data), 'bytes': len(data), 'in_169': rel in lab})
    # the camera of the content's scenes: the 1.69 camera model with the staged scene animations (this content's
    # and the other staged contents', so one content does not undo another's)
    scenes = sorted({p for p in records if p.startswith(CUTSCENE_ANIMATIONS) and p.endswith('.mdl')}
                    | {p.relative_to(c).as_posix() for c in out.parent.glob('*') if c.is_dir() and not c.name.startswith('lab-')
                       for p in (c / CUTSCENE_ANIMATIONS).glob('*.mdl')})
    if any(p in records for p in scenes) and CUTSCENE_CAMERA in lab_files:
        source = lab_files[CUTSCENE_CAMERA].read_bytes()
        data = camera_with_cutscenes(source, scenes)
        target = out / 'replace' / CUTSCENE_CAMERA
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        replaces.append({'path': CUTSCENE_CAMERA, 'source': f'1.69 {CUTSCENE_CAMERA} + {len(scenes)} scene animation(s)',
                         'source_sha256': sc.sha256(source), 'sha256': sc.sha256(data), 'bytes': len(data), 'in_169': True})
    merges = []
    for rel, found in named.items():
        needles.setdefault(rel, set()).update('"' + name.decode('latin-1') + '"' for name in found)
    shared = (SHARED_SCRIPTS if spec.get('shared', True) else ()) + tuple(spec.get('scripts', ()))
    for rel in shared + tuple(sorted(set(needles) - set(shared))):
        if rel not in na or rel not in lab:
            continue
        source = na[rel].read_bytes()
        target = out / 'merge' / rel
        target.parent.mkdir(parents=True, exist_ok=True)
        if rel in spec.get('town_maps', ()):
            target.write_bytes(town_maps_as_169(source, {Path(p).name.lower() for p in records if p.endswith('.bsp')}))
        elif rel in spec.get('lobby_maps', {}):
            target.write_bytes(lobby_maps_as_169(lab_files[rel].read_bytes(), *spec['lobby_maps'][rel]))
        else:
            target.write_bytes(fixed(spec, rel, source, na))
        if Path(rel).name.startswith('weapon_') and Path(rel).name not in trail_slots.OWN_LIST and (over := trail_slots.overflows(source)):
            trail_overflows[rel] = over
        merges.append({'path': rel, 'source': na[rel].relative_to(na_root).as_posix(), 'source_sha256': sc.sha256(source),
                       'needles': (list(spec.get('script_needles', {}).get(rel, spec['needles'])) if rel in shared else [])
                       + sorted(needles.get(rel, ())) + [f'={name}' for name in spec.get('as_na', {}).get(rel, ())]})
    text_needles = tuple(spec.get('text', ())) + tuple(f'{c}_{v}' for c, vs in (monsters or {}).items() for v in (vs or ()))
    tokens = (content_text(na[TEXT_SOURCE].read_bytes(), text_needles, text_keys or frozenset())
              if TEXT_SOURCE in na and (text_needles or text_keys) else {})
    if spec.get('text_as') and TEXT_SOURCE in na:
        # NA lines under keys of our own: `text_as` maps the new key to the NA key
        every = {k.upper(): v for k, v in TOKEN_LINE.findall(na[TEXT_SOURCE].read_bytes().decode('utf-16'))}
        for key, source_key in spec['text_as'].items():
            if source_key.upper() not in every:
                raise StageError(f'The NA text has no {source_key}.')
            tokens[key] = every[source_key.upper()]
    if not spec.get('korean', True):  # the word finds events of other regions, never translated
        tokens = {key: value for key, value in tokens.items() if not na_text.untranslated(value)}
    tokens.update(tooltip_text or {})
    tokens = {key: na_text.as_169(value) for key, value in tokens.items()}
    tokens.update(spec.get('own_text', {}))  # lines the NA has in Korean only, in our translation
    if lost := na_text.lost_markers(tokens):
        raise StageError(f'The 1.69 client has no counterpart for a marker of {lost[:5]}: write the line (own_text).')
    (out / TEXT_FILE).parent.mkdir(parents=True, exist_ok=True)
    (out / TEXT_FILE).write_text(json.dumps(tokens, indent=0, ensure_ascii=False), encoding='utf-8')
    manifest = {'format_version': 1, 'content': slug, 'text_tokens': len(tokens), 'source_root': str(na_root), 'monsters': {k: sorted(v) if v else None for k, v in (monsters or {}).items()},
                'files': [records[k] for k in sorted(records)], 'replace': replaces, 'merge': merges, 'missing': sorted(missing),
                'stripped_events': stripped, 'trail_overflows': trail_overflows}
    out.mkdir(parents=True, exist_ok=True)
    (out / MANIFEST).write_text(json.dumps(manifest, indent=1), encoding='utf-8')
    return manifest


def fixed(spec: dict, rel: str, data: bytes, na: dict[str, Path]) -> bytes:
    """The staged file with the content's own rewrite (`fixes`), when it has one for this path: a function of the file,
    or (function, the other NA files it takes)."""
    fix = spec.get('fixes', {}).get(rel)
    fix, inputs = fix if isinstance(fix, tuple) else (fix, ())
    if absent := [p for p in inputs if p not in na]:
        raise StageError(f'The NA tree has no {absent}.')
    changed = fix(data, *(na[p].read_bytes() for p in inputs)) if fix else None
    return data if changed is None else changed


def original_texts(original: Path, keystream: Path) -> list[str]:
    """The English text files of the original 1.69 client (read only)."""
    ks = hfs.load_keystream(keystream)
    out = []
    for folder in TEXT_FOLDERS:
        name = f"heroes_text_{folder.rsplit('/', 1)[1]}.txt"
        pack = original / 'hfs' / (hfs.pack_name(folder) + '.hfs')
        found = [e.data for e in hfs.read_pack(pack.read_bytes(), ks) if e.name == name]
        if len(found) != 1:
            raise StageError(f'{pack} has no {name}.')
        out.append(found[0].decode('utf-16'))
    return out


def stage_text_repair(na_root: Path, originals: list[str], out: Path) -> dict:
    """content-text.json and the manifest of `na-text-repair`; the manifest counts what was left out and why."""
    source = (na_root / TEXT_SOURCE).read_bytes()
    tokens, skipped = na_text.repairs(source.decode('utf-16'), originals)
    tokens = {key: na_text.as_169(value) for key, value in tokens.items()}
    reasons: dict[str, int] = {}
    for reason in skipped.values():
        reasons[reason] = reasons.get(reason, 0) + 1
    out.mkdir(parents=True, exist_ok=True)
    (out / TEXT_FILE).write_bytes(json.dumps(tokens, indent=0, ensure_ascii=False).encode('utf-8'))
    manifest = {'format_version': 1, 'content': TEXT_REPAIR, 'text_tokens': len(tokens), 'source_root': str(na_root),
                'text_source_sha256': sc.sha256(source), 'files': [], 'replace': [], 'merge': [], 'missing': [],
                'skipped': dict(sorted(reasons.items())),
                'skipped_placeholders': sorted(k for k, reason in skipped.items() if reason == 'other placeholders')}
    (out / MANIFEST).write_bytes(json.dumps(manifest, indent=1).encode('utf-8'))
    return manifest


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument('--content', required=True, choices=sorted(CONTENTS))
    parser.add_argument('--na-root', type=Path, default=sc.NA_ROOT)
    parser.add_argument('--lab-root', type=Path, default=sc.LAB_ROOT)
    parser.add_argument('--out', type=Path)
    parser.add_argument('--no-maps', action='store_true', help='leave the BSPs out (a test of the monster files alone)')
    parser.add_argument('--add-map-pictures', action='store_true',
                        help='only add to the staged content the loading and minimap pictures of its maps')
    parser.add_argument('--original', type=Path, default=ORIGINAL, help=f'original 1.69 client ({TEXT_REPAIR} only)')
    parser.add_argument('--keystream', type=Path, default=KEYSTREAM, help=f'pack keystream ({TEXT_REPAIR} only)')
    args = parser.parse_args()
    import content_additions  # noqa: PLC0415
    try:
        if args.content == TEXT_REPAIR:
            manifest = stage_text_repair(args.na_root, original_texts(args.original, args.keystream),
                                         args.out or STAGING / TEXT_REPAIR)
            print(json.dumps({'staged': True, 'tokens': manifest['text_tokens'], 'skipped': manifest['skipped'],
                              'skipped_placeholders': len(manifest['skipped_placeholders'])}))
            return 0
        if args.add_map_pictures:
            folder = args.out or STAGING / args.content
            added = add_map_pictures(folder, args.na_root, args.lab_root)
            print(json.dumps({'added': len(added), 'bytes': sum((folder / rel).stat().st_size for rel in added)}))
            return 0
        monsters = content_monsters(args.content, stage_imports.NA_DATABASE, content_additions.SERVER_DATABASE)
        text_keys, files = content_rows(args.content, stage_imports.NA_DATABASE, content_additions.SERVER_DATABASE)
        manifest = stage(args.content, args.na_root, args.lab_root, args.out or STAGING / args.content, monsters,
                         maps=not args.no_maps, text_keys=text_keys, quest_files=files,
                         tooltip_text=tooltip_tokens(args.na_root) if CONTENTS[args.content].get('tooltip_texts') else None)
    except (StageError, OSError, kv_merge.MergeError) as error:
        print(json.dumps({'staged': False, 'error': str(error)}))
        return 2
    print(json.dumps({'staged': True, 'files': len(manifest['files']), 'bytes': sum(f['bytes'] for f in manifest['files']),
                      'converted': sum(1 for f in manifest['files'] if f['converted']), 'missing': len(manifest['missing']),
                      'merge': [m['path'] for m in manifest['merge']],
                      'stripped_events': sorted({e for v in manifest['stripped_events'].values() for e in v})}))
    return 0


if __name__ == '__main__':
    sys.exit(main())
