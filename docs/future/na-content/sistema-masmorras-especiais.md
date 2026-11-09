# Masmorras especiais (`quest_special_*`)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 90–125.
- **Fases do NA neste conteúdo:** 31.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_aessidhe`, `npc_agares`, `npc_aidan`, `npc_arcana`, `npc_claire`, `npc_lughlamhfada2`, `npc_marject`, `npc_neberez`, `npc_ragnahim`, `npc_siete`, `npc_vanguard_knight`.
- **Mapas novos (BSP):** 2 (50.1 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 2527 (1080.3 MiB).

Pares de chefes antigos em versão forte. Reaproveitam classes nativas que o 1.69 já tem na maior parte (Ingkells, Kakrish, Larken, Ikrium, Kadan…); as de nível 115+ usam chefes novos (Aes Sidhe, Arcana, Neberez…) e dependem dos documentos deles.

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_special_ingkells_kakrish` | [Special] The Last Garden | Ortel Castle | 90 | 10 | sim | 1–4 | SpecialDungeon_03 | falta |
| `quest_special_larken_ikrium` | [Special] Desert Contract | Fomorian Base | 90 | 8 | sim | 1–4 | SpecialDungeon_04 | falta |
| `quest_special_ridden_muspell` | [Special] Underground Assembly | Albey Ruins | 90 | 12 | sim | 1–4 | SpecialDungeon_05 | falta |
| `quest_special_shining_kadan` | [Special] Shining Keaghan | Heide | 90 | 13 | sim | 1–4 | SpecialDungeon_01 | falta |
| `quest_special_vamplord_ekinar` | [Special] Shrouded Truth | Ainle | 90 | 3 | sim | 1–4 | SpecialDungeon_02 | falta |
| `quest_special_cromcruach` | [Special] God of Death | Unknown Expanse | 100 | 2001 | sim | 1–4 | SpecialDungeon_09 | falta |
| `quest_special_glasgavelen` | [Special] Avatar of Destruction | Unknown Expanse | 100 | 2001 | sim | 1–4 | SpecialDungeon_06 | falta |
| `quest_special_havan` | [Special] Memory of the Past | Unknown Expanse | 100 | 2001 | sim | 1–4 | SpecialDungeon_07 | falta |
| `quest_special_ancient_glasgavelen` | [Special] Temple of the Fallen Moon | Unknown Expanse | 110 | 2001 | sim | 1–4 | SpecialDungeon_11 | falta |
| `quest_special_colru` | [Special] Colru the Golem | Unknown Expanse | 110 | 2001 | sim | 8–8 | SpecialDungeon_08 | falta |
| `quest_special_regina` | [Special] Garden of Tears | Unknown Expanse | 110 | 2001 | sim | 1–4 | SpecialDungeon_10 | falta |
| `quest_special_aessidhe` | [Special] Price of Failure | Unknown Expanse | 115 | 2001 | sim | 1–4 | SpecialDungeon_12&&!WeeklySpecialRaid / SpecialDungeon_12&&WeeklySpec… | falta |
| `quest_special_arcana` | [Special] Iron Fist | Unknown Expanse | 115 | 2001 | sim | 1–4 | SpecialDungeon_14&&!WeeklySpecialRaid / SpecialDungeon_14&&WeeklySpec… | falta |
| `quest_special_yulkes` | [Special] Desolate Malina | Unknown Expanse | 115 | 2001 | sim | 1–4 | SpecialDungeon_13&&!WeeklySpecialRaid / SpecialDungeon_13&&WeeklySpec… | falta |
| `quest_special_aessidhe_120` | [Special] Price of Failure | Unknown Expanse | 120 | 2001 | sim | 1–4 | Disable | falta |
| `quest_special_aidan_120` | [Special] Remembrance | Unknown Expanse | 120 | 2001 | sim | 1–4 | Disable | falta |
| `quest_special_cromcruach_120` | [Special] God of Death | Unknown Expanse | 120 | 2001 | sim | 1–4 | Disable | falta |
| `quest_special_glasgavelen_120` | [Special] Avatar of Destruction | Unknown Expanse | 120 | 2001 | sim | 1–4 | Disable | falta |
| `quest_special_havan_120` | [Special] Memory of the Past | Unknown Expanse | 120 | 2001 | sim | 1–4 | Disable | falta |
| `quest_special_kadan_120` | [Special] Fate and Destiny | Unknown Expanse | 120 | 2001 | sim | 1–4 | Disable | falta |
| `quest_special_lughlamhfada_120` | [Special] Brilliant Lugh | Unknown Expanse | 120 | 2001 | sim | 1–4 | Disable | falta |
| `quest_special_marject_120` | [Special] Dungeon Laboratory | Unknown Expanse | 120 | 2001 | sim | 1–4 | Disable | falta |
| `quest_special_regina_120` | [Special] Garden of Tears | Unknown Expanse | 120 | 2001 | sim | 1–4 | Disable | falta |
| `quest_special_agares_125` | [Special] Grave of Madness | Unknown Expanse | 125 | 2001 | sim | 1–4 | SpecialDungeon_125lv_7th&&!SpecialDungeon_125lv_8th | falta |
| `quest_special_claire_125` | [Special] Surprise Attack | Unknown Expanse | 125 | 2001 | sim | 1–4 | SpecialDungeon_125lv_7th&&!SpecialDungeon_125lv_8th | falta |
| `quest_special_neberez_125` | [Special] Clan of Darkness | Unknown Expanse | 125 | 2001 | sim | 1–4 | SpecialDungeon_125lv_9th | falta |
| `quest_special_ragnahim_125` | [Special] Spearhead of Paradise Lost | Unknown Expanse | 125 | 2001 | sim | 1–4 | SpecialDungeon_125lv_10th | falta |
| `quest_special_siete_125` | [Special] Under the Pale Moon | Unknown Expanse | 125 | 2001 | sim | 1–4 | SpecialDungeon_125lv_9th | falta |
| `quest_special_succubus_125` | [Special] Queen of the Cursed | Unknown Expanse | 125 | 2001 | sim | 1–4 | SpecialDungeon_125lv_8th | falta |
| `quest_special_vamplord_125` | [Special] Refuge of the Dead | Unknown Expanse | 125 | 2001 | sim | 1–4 | SpecialDungeon_125lv_8th | falta |
| `quest_special_vanguard_125` | [Special] Battle of Rocheste | Unknown Expanse | 125 | 2001 | sim | 1–4 | SpecialDungeon_125lv_10th | falta |

- **Região no quadro do barco (`QuestSet`):** 3 = "Ainle" (Lv 22 - 31); 8 = "Fomorian Base" (Lv 57 - 59); 10 = "Ortel Castle" (Lv 50 - 65); 12 = "Albey" (Lv. 60 - 65); 13 = "Heide" (Lv. 60 - 65); 2001 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_special_aessidhe` | 663600 | `kill npc_aessidhe special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_aessidhe` | 663601 | `hit_count .* .* 5` | 1 | bônus | 0 | 19900 | — |
| `quest_special_aessidhe` | 663602 | `^vacuum_success$` | 1 | bônus | 0 | 19900 | — |
| `quest_special_aessidhe_120` | 664900 | `kill npc_aessidhe special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_aessidhe_120` | 664901 | `hit_count .* .* 8` | 1 | bônus | 0 | 19900 | — |
| `quest_special_aessidhe_120` | 664902 | `^vacuum_success$` | 1 | bônus | 0 | 19900 | — |
| `quest_special_agares_125` | 665700 | `kill npc_agares special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_agares_125` | 665701 | `weakpoint_break npc_agares special` | 1 | bônus | 0 | 19900 | — |
| `quest_special_agares_125` | 665702 | `armorbroken` | 5 | bônus | 0 | 19900 | — |
| `quest_special_aidan_120` | 664200 | `kill npc_aidan special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_aidan_120` | 664201 | `weakpoint_break npc_aidan special` | 1 | bônus | 0 | 19900 | — |
| `quest_special_aidan_120` | 664202 | `player_dead` | 1 | bônus | 0 | 19900 | — |
| `quest_special_ancient_glasgavelen` | 663000 | `kill npc_ancient_glasgavelen special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_ancient_glasgavelen` | 663001 | `hit_count .* .* 5` | 1 | bônus | 0 | 28800 | — |
| `quest_special_ancient_glasgavelen` | 663002 | `player_dead` | 1 | bônus | 0 | 11100 | — |
| `quest_special_arcana` | 663800 | `kill npc_arcana special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_arcana` | 663801 | `hit_count .* .* 5` | 1 | bônus | 0 | 19900 | — |
| `quest_special_arcana` | 663802 | `arcana_prison_success` | 1 | bônus | 0 | 19900 | — |
| `quest_special_claire_125` | 665600 | `kill npc_claire special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_claire_125` | 665601 | `weakpoint_break npc_claire special` | 1 | bônus | 0 | 19900 | — |
| `quest_special_claire_125` | 665602 | `player_dead` | 1 | bônus | 0 | 19900 | — |
| `quest_special_colru` | 659000 | `kill npc_golem colru_special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_colru` | 659001 | `weakpoint_break npc_golem colru_special` | 1 | bônus | 0 | 19900 | — |
| `quest_special_colru` | 659002 | `armorbroken` | 5 | bônus | 0 | 19900 | — |
| `quest_special_cromcruach` | 659100 | `kill npc_cromcruach special` | 1 | principal | 1499200 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_cromcruach` | 659101 | `cromcruach_win` | 1 | principal | 0 | 0 | — |
| `quest_special_cromcruach` | 659102 | `weakpoint_break npc_cromcruach special` | 1 | bônus | 0 | 19900 | — |
| `quest_special_cromcruach` | 659103 | `armorbroken` | 5 | bônus | 0 | 19900 | — |
| `quest_special_cromcruach_120` | 665000 | `kill npc_cromcruach special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_cromcruach_120` | 665001 | `cromcruach_win` | 1 | principal | 0 | 0 | — |
| `quest_special_cromcruach_120` | 665002 | `weakpoint_break npc_cromcruach special` | 1 | bônus | 0 | 19900 | — |
| `quest_special_cromcruach_120` | 665003 | `armorbroken` | 5 | bônus | 0 | 19900 | — |
| `quest_special_glasgavelen` | 658200 | `kill npc_glasgavelen special` | 1 | principal | 1499200 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_glasgavelen` | 658201 | `weakpoint_break npc_glasgavelen special` | 1 | bônus | 0 | 19900 | — |
| `quest_special_glasgavelen` | 658202 | `kill npc_glasgavelen special .*(_strong_.*\|_charge_magic.*)` | 1 | bônus | 0 | 19900 | — |
| `quest_special_glasgavelen_120` | 664700 | `kill npc_glasgavelen special` | 1 | principal | 3000000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_glasgavelen_120` | 664701 | `weakpoint_break npc_glasgavelen special` | 1 | bônus | 0 | 19900 | — |
| `quest_special_glasgavelen_120` | 664702 | `kill npc_glasgavelen special .*(_strong_.*\|_charge_magic.*)` | 1 | bônus | 0 | 19900 | — |
| `quest_special_havan` | 658300 | `kill npc_havan special` | 1 | principal | 1499200 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_special_havan` | 658301 | `weakpoint_break npc_havan special` | 1 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 93 linhas no NA para 31 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_aessidhe` | `special` | Aes Sidhe | **não** (só no NA) | **não** | `models/monster/aessidhe/aessidhe.mdl` (falta) | nv 115, HP 27500000, ATK 33050, DEF 38780 (2 linhas) | 0 |
| `npc_agares` | `special` | Agares | **não** (só no NA) | **não** | `models/monster/agares/agares.mdl` (falta) | nv 125, HP 40898000, ATK 41400, DEF 49120 (1 linhas) | 0 |
| `npc_aidan` | `special` | Aodhan | **não** (só no NA) | **não** | `models/monster/aidan/aidan.mdl` (falta) | nv 120, HP 41112500, ATK 35250, DEF 43920 (1 linhas) | 0 |
| `npc_ancient_glasgavelen` | `special` | Lord Glas Ghaibhleann | sim | classe sim, variação **não** | `models/monster/glasgavelen_2/glasgavelen_2.mdl` (já no 1.69) | nv 110, HP 1768536, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_arcana` | `special` | Arcana | **não** (só no NA) | **não** | `models/monster/arcana/arcana.mdl` (falta) | nv 115, HP 31625000, ATK 33050, DEF 38780 (1 linhas) | 0 |
| `npc_claire` | `special` | Inquisitor Claire | **não** (só no NA) | **não** | `models/monster/claire/claire.mdl` (falta) | nv 125, HP 40898000, ATK 41400, DEF 49120 (1 linhas) | 0 |
| `npc_golem` | `colru_special` | Craftsman Colru | sim | classe sim, variação **não** | `models/monster/golem/golem_colru_special.mdl` (falta) | nv 110, HP 49500000, ATK 30500, DEF 32800 (1 linhas) | 0 |
| `npc_cromcruach` | `special` | Cromm Cruaich | sim | classe sim, variação **não** | `models/monster/cromcruach/cromcruach.mdl` (já no 1.69) | nv 100, HP 19662500, ATK 24500, DEF 24000 (2 linhas) | 0 |
| `npc_glasgavelen` | `special` | Glas Ghaibhleann | sim | classe sim, variação **não** | `models/monster/glasgavelen/glasgavelen_special.mdl` (falta) | nv 100, HP 17875000, ATK 24500, DEF 24000 (2 linhas) | 0 |
| `npc_havan` | `special` | Havan | sim | classe sim, variação **não** | `models/monster/havan/havan.mdl` (já no 1.69) | nv 100, HP 21450000, ATK 24500, DEF 24000 (2 linhas) | 0 |
| `npc_mankind` | `ingkells_special` | Ingkells | sim | classe sim, variação **não** | `models/monster/mankind/mankind_ingkells.mdl` (já no 1.69) | nv 90, HP 6254640, ATK 16400, DEF 13000 (2 linhas) | 0 |
| `npc_goblin` | `kakrish_special` | Commander Kakrish | sim | classe sim, variação **não** | `models/monster/goblin2/goblin2_kakrish.mdl` (já no 1.69) | nv 90, HP 6254640, ATK 16400, DEF 13000 (2 linhas) | 0 |
| `npc_kadan` | `special` | Keaghan | sim | classe sim, variação **não** | `models/monster/kadan/kadan.mdl` (já no 1.69) | nv 90, HP 6254640, ATK 16400, DEF 13000 (3 linhas) | 0 |
| `npc_goblin` | `larken_special` | Raiding Party Captain Larken | sim | classe sim, variação **não** | `models/monster/goblin2/goblin2_larken.mdl` (já no 1.69) | nv 90, HP 6254640, ATK 16400, DEF 13000 (2 linhas) | 0 |
| `npc_guardian` | `ikrium_special` | Commander Ikrium | sim | classe sim, variação **não** | `models/monster/guardian/guardian_ikrium.mdl` (já no 1.69) | nv 90, HP 6254640, ATK 16400, DEF 13000 (2 linhas) | 0 |
| `npc_lughlamhfada2` | `special` | Lugh Lamhfada | **não** (só no NA) | **não** | `models/monster/lughlamhfada2/lughlamhfada2.mdl` (falta) | nv 120, HP 51390625, ATK 35250, DEF 43920 (1 linhas) | 0 |
| `npc_marject` | `special` | Marject | **não** (só no NA) | **não** | `models/monster/marject/marject.mdl` (falta) | nv 120, HP 41112500, ATK 35250, DEF 43920 (1 linhas) | 0 |
| `npc_neberez` | `special` | Nyle | **não** (só no NA) | **não** | `models/monster/neberez/neberez.mdl` (falta) | nv 125, HP 40898000, ATK 41400, DEF 49120 (1 linhas) | 0 |
| `npc_ragnahim` | `special` | Ragnahim | **não** (só no NA) | **não** | `models/monster/ragnahim/ragnahim.mdl` (falta) | nv 125, HP 40898000, ATK 41400, DEF 41920 (1 linhas) | 0 |
| `npc_regina` | `special` | Regina | sim | classe sim, variação **não** | `models/monster/regina/regina.mdl` (já no 1.69) | nv 110, HP 27500000, ATK 30000, DEF 32300 (2 linhas) | 0 |
| `npc_ogre` | `ridden_special` | Controlled Black Hammer | sim | classe sim, variação **não** | `models/monster/ogre/ogre_blackhammer_comeback.mdl` (já no 1.69) | nv 90, HP 6254640, ATK 16400, DEF 13000 (2 linhas) | 0 |
| `npc_puppet_ogre` | `muspell_dark_special` | Steel Muspell | sim | classe sim, variação **não** | — | nv 90, HP 6254640, ATK 16400, DEF 13000 (2 linhas) | 0 |
| `npc_ogre` | `combat_shakal_special` | Shining Shakarr | sim | classe sim, variação **não** | `models/monster/ogre/ogre_combat_shakal.mdl` (já no 1.69) | nv 90, HP 6254640, ATK 16400, DEF 13000 (2 linhas) | 0 |
| `npc_siete` | `special` | Siete | **não** (só no NA) | **não** | `models/monster/siete/siete.mdl` (falta) | nv 125, HP 40898000, ATK 41400, DEF 49120 (1 linhas) | 0 |
| `npc_succubus` | `queen_special` | Succubus Queen | sim | classe sim, variação **não** | `models/monster/succubus_queen/succubus_queen_before.mdl` (já no 1.69) | nv 125, HP 40898000, ATK 41400, DEF 49120 (1 linhas) | 0 |
| `npc_vamplord` | `hardcore_special` | The Blood Lord | não identificada | classe sim, variação **não** | `models/monster/vamplord/vamplord_hardcore.mdl` (já no 1.69) | nv 125, HP 40898000, ATK 41400, DEF 49120 (1 linhas) | 0 |
| `npc_vamplord` | `special` | The Blood Lord | não identificada | classe sim, variação **não** | `models/monster/vamplord/vamplord_normal.mdl` (já no 1.69) | nv 90, HP 6254640, ATK 16400, DEF 13000 (2 linhas) | 0 |
| `npc_lizardman` | `ekinar_special` | Assassin Ekinar | sim | classe sim, variação **não** | `models/monster/lizardman/lizardman_ekinar.mdl` (já no 1.69) | nv 90, HP 6254640, ATK 16400, DEF 13000 (2 linhas) | 0 |
| `npc_vanguard_knight` | `special` | His Divine Armor Cesar | **não** (só no NA) | **não** | `models/monster/vanguard_knight/vanguard_knight.mdl` (falta) | nv 125, HP 40898000, ATK 41400, DEF 41920 (1 linhas) | 0 |
| `npc_yulkes` | `special` | Inquisitor Ulchas | sim | classe sim, variação **não** | `models/monster/yulkes/yulkes.mdl` (já no 1.69) | nv 115, HP 31625000, ATK 33050, DEF 38780 (1 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 406 arquivos `.txt`, 546 eventos `AE_*` distintos; 205 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (205): `AE_ADD_ACCUMULATED_STATUS_EFFECT`, `AE_ADD_ACCUM_STATUS_EFFECT`, `AE_AESSIDHE_ACTIVATE_ANCHORS`, `AE_AESSIDHE_ACTIVATE_BLOCK_SLIDE`, `AE_AESSIDHE_ACTIVATE_CLIPS`, `AE_AESSIDHE_ACTIVATE_PORTAL_PLANE`, `AE_AESSIDHE_ACTIVATE_STORM`, `AE_AESSIDHE_ACTIVATE_VACUUM`, `AE_AESSIDHE_ATTACK_ALL_SPEARS`, `AE_AESSIDHE_ATTACK_SPEAR`, `AE_AESSIDHE_CHANGE_MOVETYPE`, `AE_AESSIDHE_CREATE_SPEAR`, `AE_AESSIDHE_DEACTIVATE_ANCHORS`, `AE_AESSIDHE_DEACTIVATE_BLOCK_SLIDE`, `AE_AESSIDHE_DEACTIVATE_VACUUM`, `AE_AESSIDHE_FIND_CHASING_TARGET`, `AE_AESSIDHE_LAZER_END`, `AE_AESSIDHE_LAZER_FIRE`, `AE_AESSIDHE_PORTAL_NORMAL_EFFECT`, `AE_AESSIDHE_PORTAL_WARNING_EFFECT` e mais 185.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `09_boss_special` | principal | 21.1 | falta | 584 | 21 | 0 |
| `11c_special` | principal | 29.0 | falta | 456 | 24 | 2 |

- `09_boss_special`: pontos de spawn `npc_spawn_point_actor_1`, `spawn_boss1`, `spawn_boss2`, `spawnpoint_gate_east`, `spawnpoint_gate_north`, `spawnpoint_gate_south`, `spawnpoint_gate_west`; gatilhos `boss`.
- `11c_special`: pontos de spawn `npc_spawn_point_actorcolru`, `npc_spawn_point_actorgolemB`, `npc_spawn_point_actorgolemC`, `npc_spawn_point_actorgolemD`, `npc_spawn_point_actorgolemE`, `spawnpoint_boss`, `spawnpoint_credne`, `spawnpoint_gevne`, `spawnpoint_gobanser`, `spawnpoint_luhda`; gatilhos `trigger_activate_protectwall1`, `trigger_activate_protectwall2`, `trigger_boss`, `trigger_failsafe`, `trigger_foottrap1`, `trigger_foottrap2`, `trigger_foottrap3`, `trigger_foottrap4`, `trigger_foottrap5`, `trigger_foottrap6` e mais 6.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/mankind` | 429 | 303 | 167.3 | 38 | — |
| `materials/models/monster/siete` | 175 | 175 | 135.4 | — | 15 |
| `materials/models/monster/neberez` | 36 | 36 | 79.3 | — | 6 |
| `materials/models/monster/aessidhe` | 34 | 34 | 70.3 | — | 1 |
| `materials/models/monster/claire` | 142 | 142 | 60.5 | — | 10 |
| `materials/models/monster/aidan` | 55 | 55 | 48.3 | — | 1 |
| `materials/models/monster/regina` | 132 | 98 | 48.2 | — | 4 |
| `models/monster/ragnahim` | 31 | 31 | 37.5 | 2 | — |
| `materials/models/monster/arcana` | 130 | 130 | 30.6 | — | 5 |
| `models/monster/arcana` | 41 | 41 | 30.4 | 1 | — |
| `models/monster/siete` | 32 | 32 | 27.0 | 10 | — |
| `models/monster/claire` | 81 | 81 | 22.4 | 6 | — |
| `materials/models/monster/ragnahim` | 14 | 14 | 22.1 | — | 2 |
| `models/monster/lughlamhfada2` | 27 | 27 | 21.7 | 1 | — |
| `materials/models/monster/mankind` | 80 | 47 | 21.6 | — | 13 |
| `models/monster/aessidhe` | 50 | 50 | 21.2 | 1 | — |
| `models/monster/neberez` | 37 | 37 | 18.9 | 2 | — |
| `models/monster/aidan` | 38 | 38 | 17.9 | 1 | — |
| `materials/models/monster/vanguard_knight` | 28 | 28 | 15.5 | — | 6 |
| `models/monster/vanguard_knight` | 14 | 14 | 14.8 | 1 | — |
| `materials/models/monster/agares` | 10 | 10 | 14.0 | — | 1 |
| `models/monster/marject` | 22 | 22 | 13.4 | 1 | — |
| `materials/models/monster/marject` | 7 | 7 | 12.7 | — | — |
| `sound/monster/arcana` | 38 | 38 | 12.3 | — | — |
| `models/monster/agares` | 14 | 14 | 11.8 | 1 | — |
| `materials/models/monster/lughlamhfada2` | 32 | 32 | 10.0 | — | 6 |
| `models/monster/regina` | 34 | 9 | 9.8 | 3 | — |
| `sound/monster/aessidhe` | 49 | 49 | 9.5 | — | — |
| `materials/models/monster/ogre` | 89 | 8 | 9.4 | — | — |
| `models/monster/ogre` | 218 | 39 | 9.2 | 8 | — |
| `models/monster/glasgavelen` | 37 | 13 | 8.4 | — | — |
| `models/monster/lizardman` | 148 | 24 | 5.6 | — | — |
| `materials/models/monster/succubus_queen` | 61 | 8 | 5.3 | — | — |
| `models/monster/glasgavelen_2` | 76 | 14 | 5.2 | — | — |
| `models/monster/goblin2` | 187 | 50 | 4.5 | 9 | — |
| `models/monster/golem` | 239 | 20 | 3.6 | — | — |
| `sound/monster/neberez` | 72 | 72 | 3.1 | — | — |
| `materials/models/monster/lizardman` | 106 | 6 | 3.0 | — | — |
| `materials/models/monster/golem` | 42 | 4 | 2.7 | — | 1 |
| `sound/monster/ragnahim` | 24 | 24 | 2.5 | — | — |
| `materials/models/monster/yulkes` | 44 | 14 | 2.3 | — | — |
| `sound/monster/aidan` | 56 | 56 | 1.7 | — | — |
| `models/monster/havan` | 173 | 6 | 1.3 | 1 | — |
| `sound/monster/agares` | 22 | 22 | 1.2 | — | — |
| `sound/monster/claire` | 20 | 20 | 1.2 | — | — |

_Mais 15 pastas menores omitidas (533 arquivos)._

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/npc_talk_menu.txt` | 7 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 72 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_special_aessidhe_120` (75 itens): `randomitem_special_dungeon_enchant_S4EP9`, `randomitem_special_dungeon_enchant_weeklyraid3`, `randomitem_special_twice_box_202412_kokr[EXPIRE:2024/12/19/0/0/0]`, `randomitem_special_twice_box_202411_kokr[EXPIRE:2024/12/17/7/0/0]`, `randomitem_special_twice_box_202411_kokr[EXPIRE:2024/12/17/1/0/0]`, `randomitem_hardcore_dungeon_bracelet_V2_S4EP4`, `jardin_steel`, `flask_metal_craft`, `flask_sewing_craft`, `recipescroll_armor_avatar_uaithne`, `recipescroll_armor_avatar_regina`, `recipescroll_armor_avatar_s2ep4_80lv`, `recipescroll_armor_avatar_chiulin`, `recipescroll_armor_avatar_uaithne_female`, `recipescroll_armor_avatar_regina_female`, `recipescroll_armor_avatar_s2ep4_80lv_female`, `recipescroll_armor_avatar_chiulin_female`, `recipescroll_sewing_avatar_uaithne`, `recipescroll_sewing_avatar_regina`, `recipescroll_sewing_avatar_glasgavelen`, `recipescroll_sewing_avatar_s2_pirate`, `recipescroll_sewing_avatar_uaithne_female`, `recipescroll_sewing_avatar_regina_female`, `recipescroll_sewing_avatar_glasgavelen_female`, `recipescroll_sewing_avatar_glasgavelen_dvol`, `recipescroll_sewing_avatar_s2_pirate_female`, `recipescroll_armor_avatar_orna`, `recipescroll_armor_avatar_orna_female`, `recipescroll_armor_avatar_braha`, `recipescroll_armor_avatar_braha_female`, `recipescroll_armor_avatar_s2_heremon`, `recipescroll_armor_avatar_s2_heremon_female`, `recipescroll_armor_avatar_ingkells`, `recipescroll_armor_avatar_ingkells_female`, `recipescroll_sewing_avatar_orna`, `recipescroll_sewing_avatar_orna_female`, `recipescroll_sewing_avatar_braha`, `recipescroll_sewing_avatar_braha_female`, `recipescroll_sewing_avatar_s2_royalguard`, `recipescroll_sewing_avatar_s2_royalguard_female`, `recipescroll_sewing_avatar_blackhammer2`, `recipescroll_sewing_avatar_blackhammer2_female`, `recipescroll_armor_avatar_milesians`, `recipescroll_armor_avatar_milesians_female`, `recipescroll_armor_avatar_guardian` e mais 30.
- `quest_special_agares_125` (26 itens): `randomitem_special_dungeon_enchant_S4EP12`, `randomitem_special_twice_box_202507[EXPIRE:2025/09/11/0/0/0]`, `randomitem_special_twice_box_202507[EXPIRE:2025/10/07/7/0/0]`, `randomitem_special_twice_box_202507[EXPIRE:2025/10/07/1/0/0]`, `randomitem_hardcore_dungeon_bracelet_V2_S4EP4`, `tarian_steel`, `randomitem_special_uaithne_equipbox_202506`, `flask_metal_craft`, `flask_sewing_craft`, `cash_enhance_potion_unstable_craft`, `recipescroll_armor_avatar_uaithne`, `recipescroll_armor_avatar_uaithne_female`, `recipescroll_armor_avatar_regina`, `recipescroll_armor_avatar_regina_female`, `recipescroll_armor_avatar_nighthawk`, `recipescroll_armor_avatar_nighthawk_female`, `recipescroll_armor_avatar_chiulin`, `recipescroll_armor_avatar_chiulin_female`, `recipescroll_sewing_avatar_uaithne`, `recipescroll_sewing_avatar_uaithne_female`, `recipescroll_sewing_avatar_regina`, `recipescroll_sewing_avatar_regina_female`, `recipescroll_sewing_avatar_phantom`, `recipescroll_sewing_avatar_phantom_female`, `recipescroll_sewing_avatar_s2_pirate`, `recipescroll_sewing_avatar_s2_pirate_female`.
- `quest_special_aidan_120` (75 itens): `randomitem_special_dungeon_enchant_S4EP9`, `randomitem_special_dungeon_enchant_weeklyraid3`, `randomitem_special_twice_box_202412_kokr[EXPIRE:2024/12/19/0/0/0]`, `randomitem_special_twice_box_202411_kokr[EXPIRE:2024/12/17/7/0/0]`, `randomitem_special_twice_box_202411_kokr[EXPIRE:2024/12/17/1/0/0]`, `randomitem_hardcore_dungeon_bracelet_V2_S4EP4`, `jardin_steel`, `flask_metal_craft`, `flask_sewing_craft`, `recipescroll_armor_avatar_uaithne`, `recipescroll_armor_avatar_regina`, `recipescroll_armor_avatar_s2ep4_80lv`, `recipescroll_armor_avatar_chiulin`, `recipescroll_armor_avatar_uaithne_female`, `recipescroll_armor_avatar_regina_female`, `recipescroll_armor_avatar_s2ep4_80lv_female`, `recipescroll_armor_avatar_chiulin_female`, `recipescroll_sewing_avatar_uaithne`, `recipescroll_sewing_avatar_regina`, `recipescroll_sewing_avatar_glasgavelen`, `recipescroll_sewing_avatar_s2_pirate`, `recipescroll_sewing_avatar_uaithne_female`, `recipescroll_sewing_avatar_regina_female`, `recipescroll_sewing_avatar_glasgavelen_female`, `recipescroll_sewing_avatar_glasgavelen_dvol`, `recipescroll_sewing_avatar_s2_pirate_female`, `recipescroll_armor_avatar_orna`, `recipescroll_armor_avatar_orna_female`, `recipescroll_armor_avatar_braha`, `recipescroll_armor_avatar_braha_female`, `recipescroll_armor_avatar_s2_heremon`, `recipescroll_armor_avatar_s2_heremon_female`, `recipescroll_armor_avatar_ingkells`, `recipescroll_armor_avatar_ingkells_female`, `recipescroll_sewing_avatar_orna`, `recipescroll_sewing_avatar_orna_female`, `recipescroll_sewing_avatar_braha`, `recipescroll_sewing_avatar_braha_female`, `recipescroll_sewing_avatar_s2_royalguard`, `recipescroll_sewing_avatar_s2_royalguard_female`, `recipescroll_sewing_avatar_blackhammer2`, `recipescroll_sewing_avatar_blackhammer2_female`, `recipescroll_armor_avatar_milesians`, `recipescroll_armor_avatar_milesians_female`, `recipescroll_armor_avatar_guardian` e mais 30.
- `quest_special_ancient_glasgavelen` (4 itens): `randomitem_special_dungeon_enchant_S4EP4`, `randomitem_hardcore_dungeon_bracelet_V2_S4EP4`, `damascus_steel`, `jardin_steel`.
- `quest_special_arcana` (6 itens): `randomitem_special_dungeon_enchant_S4EP7`, `randomitem_hardcore_dungeon_bracelet_V2_S4EP4`, `jardin_steel`, `randomitem_special_twice_box_2402_kokr[EXPIRE:2024/02/29/0/0/0]`, `randomitem_special_twice_box_2402_kokr[EXPIRE:2024/04/02/01/0/0]`, `randomitem_special_twice_box_2402_kokr[EXPIRE:2024/04/02/07/0/0]`.
- `quest_special_claire_125` (26 itens): `randomitem_special_dungeon_enchant_S4EP12`, `randomitem_special_twice_box_202507[EXPIRE:2025/09/11/0/0/0]`, `randomitem_special_twice_box_202507[EXPIRE:2025/10/07/7/0/0]`, `randomitem_special_twice_box_202507[EXPIRE:2025/10/07/1/0/0]`, `randomitem_hardcore_dungeon_bracelet_V2_S4EP4`, `tarian_steel`, `randomitem_special_uaithne_equipbox_202506`, `flask_metal_craft`, `flask_sewing_craft`, `cash_enhance_potion_unstable_craft`, `recipescroll_armor_avatar_uaithne`, `recipescroll_armor_avatar_uaithne_female`, `recipescroll_armor_avatar_regina`, `recipescroll_armor_avatar_regina_female`, `recipescroll_armor_avatar_nighthawk`, `recipescroll_armor_avatar_nighthawk_female`, `recipescroll_armor_avatar_chiulin`, `recipescroll_armor_avatar_chiulin_female`, `recipescroll_sewing_avatar_uaithne`, `recipescroll_sewing_avatar_uaithne_female`, `recipescroll_sewing_avatar_regina`, `recipescroll_sewing_avatar_regina_female`, `recipescroll_sewing_avatar_phantom`, `recipescroll_sewing_avatar_phantom_female`, `recipescroll_sewing_avatar_s2_pirate`, `recipescroll_sewing_avatar_s2_pirate_female`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `MonsterDropKeyItemInfo` | 926 | **não** | **não** |
| `QuestGroupComponent` | 350 | **não** | **não** |
| `QuestGoalInfo` | 95 | sim | sim |
| `QuestDifficultyInfo` | 93 | sim | sim |
| `DoublingScrollQuestInfo` | 51 | **não** | **não** |
| `QuestInfo` | 34 | sim | sim |
| `QuestCommonInfo` | 31 | **não** | **não** |
| `QuickQuestInfo` | 31 | **não** | **não** |
| `FeatureMatrix` | 20 | sim | sim |
| `AccountMissionGoalInfo` | 17 | **não** | **não** |
| `MonsterInfo` | 17 | sim | sim |
| `QuickQuestDifficultyInfo` | 17 | **não** | **não** |
| `QuestRestrictInfo` | 17 | **não** | **não** |
| `EventNotify` | 9 | sim | sim |
| `CoreBoostQuestInfo` | 8 | **não** | **não** |
| `QuestGroupInfo` | 6 | **não** | **não** |
| `QuestConstraintInfo` | 5 | sim | sim |
| `EventNotifyV2Info` | 4 | **não** | **não** |
| `AllUserGoalInfo` | 4 | sim | sim |
| `EventTemplate` | 4 | **não** | sim |
| `ChainingQuestInfo` | 2 | **não** | **não** |
| `ConditionInfo` | 2 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `CouponShopVersionInfo` | 1 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_special_ingkells_kakrish` | **nenhuma** |
| `quest_special_larken_ikrium` | **nenhuma** |
| `quest_special_ridden_muspell` | **nenhuma** |
| `quest_special_shining_kadan` | **nenhuma** |
| `quest_special_vamplord_ekinar` | **nenhuma** |
| `quest_special_cromcruach` | **nenhuma** |
| `quest_special_glasgavelen` | **nenhuma** |
| `quest_special_havan` | **nenhuma** |
| `quest_special_ancient_glasgavelen` | **nenhuma** |
| `quest_special_colru` | **nenhuma** |
| `quest_special_regina` | **nenhuma** |
| `quest_special_aessidhe` | **nenhuma** |
| `quest_special_arcana` | **nenhuma** |
| `quest_special_yulkes` | **nenhuma** |
| `quest_special_aessidhe_120` | **nenhuma** |
| `quest_special_aidan_120` | **nenhuma** |
| `quest_special_cromcruach_120` | **nenhuma** |
| `quest_special_glasgavelen_120` | **nenhuma** |
| `quest_special_havan_120` | **nenhuma** |
| `quest_special_kadan_120` | **nenhuma** |
| `quest_special_lughlamhfada_120` | **nenhuma** |
| `quest_special_marject_120` | **nenhuma** |
| `quest_special_regina_120` | **nenhuma** |
| `quest_special_agares_125` | **nenhuma** |
| `quest_special_claire_125` | **nenhuma** |
| `quest_special_neberez_125` | **nenhuma** |
| `quest_special_ragnahim_125` | **nenhuma** |
| `quest_special_siete_125` | **nenhuma** |
| `quest_special_succubus_125` | **nenhuma** |
| `quest_special_vamplord_125` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/sistema-masmorras-especiais`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_aessidhe` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
