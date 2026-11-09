# Torre de Ein Lacher, Mirage Tower e campo de treino

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 10–110.
- **Fases do NA neste conteúdo:** 5.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_agares`, `npc_deathfreeze`, `npc_morbus`.
- **Mapas novos (BSP):** 3 (134.8 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 1219 (479.9 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_training_ground_free` | Free Grounds | Personal Training Site | 10 | 5020 | não | 1–1 | TrainingGround | falta |
| `quest_training_ground_record` | Proving Grounds | Personal Training Site | 10 | 5020 | não | 1–1 | TrainingGround | falta |
| `quest_mirage_tower` | Reverent Tower | Reverent Tower | 100 | 5010 | não | 1–1 | MirageTower | falta |
| `quest_struggle_tower_party` | Abyssal Arena | Abyssal Arena | 100 | 5000 | não | 1–4 | Penalty_struggle_suicide&&StruggleTower / !Penalty_struggle_suicide&&… | falta |
| `quest_struggle_tower_party_V2` | Abyssal Arena II | Abyssal Arena | 110 | 5000 | não | 1–4 | Penalty_struggle_suicide&&StruggleTower_V2 / !Penalty_struggle_suicid… | falta |

- **Região no quadro do barco (`QuestSet`):** 5000 = "Abyssal Arena" (Lv. 100 - {:maxlevel}); 5010 = "Reverent Tower" (Lv. 100 - {:maxlevel}); 5020 = "Personal Training Site" (Lv. 90 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_mirage_tower` | 661700 | `kill npc_mirage_floor 30` | 1 | principal | 50000 | 7000 | — |
| `quest_mirage_tower` | 661701 | `kill npc_mirage_floor 01` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661702 | `kill npc_mirage_floor 02` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661703 | `kill npc_mirage_floor 03` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661704 | `kill npc_mirage_floor 04` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661705 | `kill npc_mirage_floor 05` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661706 | `kill npc_mirage_floor 06` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661707 | `kill npc_mirage_floor 07` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661708 | `kill npc_mirage_floor 08` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661709 | `kill npc_mirage_floor 09` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661710 | `kill npc_mirage_floor 10` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661711 | `kill npc_mirage_floor 11` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661712 | `kill npc_mirage_floor 12` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661713 | `kill npc_mirage_floor 13` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661714 | `kill npc_mirage_floor 14` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661715 | `kill npc_mirage_floor 15` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661716 | `kill npc_mirage_floor 16` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661717 | `kill npc_mirage_floor 17` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661718 | `kill npc_mirage_floor 18` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661719 | `kill npc_mirage_floor 19` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661720 | `kill npc_mirage_floor 20` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661721 | `kill npc_mirage_floor 21` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661722 | `kill npc_mirage_floor 22` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661723 | `kill npc_mirage_floor 23` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661724 | `kill npc_mirage_floor 24` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661725 | `kill npc_mirage_floor 25` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661726 | `kill npc_mirage_floor 26` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661727 | `kill npc_mirage_floor 27` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661728 | `kill npc_mirage_floor 28` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661729 | `kill npc_mirage_floor 29` | 1 | bônus | 50000 | 7000 | — |
| `quest_mirage_tower` | 661730 | `player_dead` | 1 | principal | 0 | 0 | — |
| `quest_struggle_tower_party` | 810000 | `kill npc_zecallion general_tower` | 1 | principal | 3529950 | 7300 | — |
| `quest_struggle_tower_party` | 810001 | `kill npc_mankind ingkells_tower` | 1 | bônus | 809550 | 2700 | — |
| `quest_struggle_tower_party` | 810002 | `kill npc_ogre ridden_tower` | 1 | bônus | 932400 | 3200 | — |
| `quest_struggle_tower_party` | 810003 | `kill npc_guardian ikrium_tower` | 1 | bônus | 1054800 | 3700 | — |
| `quest_struggle_tower_party` | 810004 | `kill npc_lizardman chiulin_tower` | 1 | bônus | 1241550 | 4200 | — |
| `quest_struggle_tower_party` | 810005 | `kill npc_yulkes general_tower` | 1 | bônus | 1431450 | 4700 | — |
| `quest_struggle_tower_party` | 810006 | `kill npc_puppet_ogre (muspell_tower\|muspell_dark_tower)` | 2 | bônus | 1715100 | 5300 | — |
| `quest_struggle_tower_party` | 810007 | `kill npc_morbus pestis_tower` | 1 | bônus | 2006550 | 5800 | — |
| `quest_struggle_tower_party` | 810008 | `kill npc_woodenelf general_tower` | 1 | bônus | 2435700 | 6300 | — |

- `QuestDifficultyInfo`: 19 linhas no NA para 5 fases (dificuldades -1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_mirage_floor` | `30` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `01` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `02` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `03` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `04` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `05` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `06` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `07` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `08` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `09` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `10` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `11` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `12` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `13` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `14` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `15` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `16` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `17` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `18` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `19` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `20` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `21` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `22` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `23` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `24` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `25` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `26` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `27` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `28` | — | não identificada | **não** | — | — | 0 |
| `npc_mirage_floor` | `29` | — | não identificada | **não** | — | — | 0 |
| `npc_zecallion` | `general_tower` | Zecallion | sim | classe sim, variação **não** | `models/monster/zecallion/zecallion.mdl` (já no 1.69) | nv 80, HP 980200, ATK 12400, DEF 10000 (6 linhas) | 0 |
| `npc_mankind` | `ingkells_tower` | Ingkells | sim | classe sim, variação **não** | `models/monster/mankind/mankind_ingkells.mdl` (já no 1.69) | nv 80, HP 185900, ATK 4900, DEF 5200 (4 linhas) | 0 |
| `npc_ogre` | `ridden_tower` | Controlled Black Hammer | sim | classe sim, variação **não** | `models/monster/ogre/ogre_blackhammer_comeback.mdl` (já no 1.69) | nv 80, HP 263900, ATK 5900, DEF 5600 (4 linhas) | 0 |
| `npc_guardian` | `ikrium_tower` | Commander Ikrium | sim | classe sim, variação **não** | `models/monster/guardian/guardian_ikrium.mdl` (já no 1.69) | nv 80, HP 341900, ATK 5900, DEF 5600 (4 linhas) | 0 |
| `npc_lizardman` | `chiulin_tower` | Novice Chiulin | sim | classe sim, variação **não** | `models/monster/lizardman/lizardman_chiulin.mdl` (já no 1.69) | nv 80, HP 341900, ATK 6900, DEF 6000 (4 linhas) | 0 |
| `npc_yulkes` | `general_tower` | Inquisitor Ulchas | sim | classe sim, variação **não** | `models/monster/yulkes/yulkes.mdl` (já no 1.69) | nv 80, HP 419900, ATK 7900, DEF 6000 (4 linhas) | 0 |
| `npc_puppet_ogre` | `*` | — | sim | classe sim, variação **não** | `models/monster/ogre/ogre_normal.mdl` (falta) | nv 30, HP 20700, ATK 7200, DEF 2601 (44 linhas) | 42 |
| `npc_morbus` | `pestis_tower` | Pestis | **não** (só no NA) | classe sim, variação **não** | `models/monster/morbus/morbus_pestis_tower.mdl` (falta) | nv 80, HP 497900, ATK 7900, DEF 6400 (4 linhas) | 0 |
| `npc_woodenelf` | `general_tower` | Callidus | sim | classe sim, variação **não** | `models/monster/woodenelf/woodenelf_general.mdl` (já no 1.69) | nv 80, HP 575900, ATK 8900, DEF 6800 (4 linhas) | 0 |
| `npc_creta` | `capitan_tower` | Valus | sim | classe sim, variação **não** | `models/monster/creta/creta_capitan.mdl` (já no 1.69) | nv 80, HP 575900, ATK 8900, DEF 6800 (4 linhas) | 0 |
| `npc_agares` | `general_tower2` | Agares | **não** (só no NA) | **não** | `models/monster/agares/agares.mdl` (falta) | nv 110, HP 1848924, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_troll2` | `kieru_tower2` | Deathchief Kielu | sim | classe sim, variação **não** | `models/monster/troll2/troll2_kieru.mdl` (já no 1.69) | nv 110, HP 1303456, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_woodenelf` | `akadus_tower2` | Akadus | sim | classe sim, variação **não** | `models/monster/woodenelf/woodenelf_akadus.mdl` (já no 1.69) | nv 110, HP 1303456, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_vamplord` | `normal_tower2` | The Blood Lord | não identificada | classe sim, variação **não** | `models/monster/vamplord/vamplord_normal.mdl` (já no 1.69) | nv 110, HP 1303456, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_ogre` | `rage_tower2` | Vehemence | sim | classe sim, variação **não** | `models/monster/ogre/ogre_rage.mdl` (já no 1.69) | nv 110, HP 1303456, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_cromcruach` | `mirage_tower2` | Cromm Cruaich | sim | classe sim, variação **não** | `models/monster/cromcruach/cromcruach.mdl` (já no 1.69) | nv 110, HP 1303456, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_pantheum` | `normal_tower2` | Executioner Pantheum | sim | classe sim, variação **não** | — | nv 110, HP 1303456, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_ogre` | `infectee_furymace_tower2` | Lorgrach | sim | classe sim, variação **não** | `models/monster/ogre2/ogre2_infectee_furymace.mdl` (falta) | nv 110, HP 1303456, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_deathfreeze` | `johanus_tower2` | Johanus | **não** (só no NA) | **não** | `models/monster/deathfreeze/deathfreeze_johanus.mdl` (falta) | nv 110, HP 1303456, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_goblin` | `wild_greed_tower2` | Lubash the Usurper | sim | classe sim, variação **não** | `models/monster/goblin4/goblin4_greed.mdl` (falta) | nv 110, HP 1303456, ATK 30000, DEF 32300 (1 linhas) | 0 |
| `npc_puppet_goblin` | `pre_dps` | Free Training Wood Man | sim | classe sim, variação **não** | `models/monster/puppet_goblin/puppet_goblin_dps.mdl` (falta) | nv 125, HP 2600000, ATK 10, DEF 49120 (1 linhas) | 0 |
| `npc_puppet_goblin` | `dps` | Honor Training Wood Man | sim | classe sim, variação **não** | `models/monster/puppet_goblin/puppet_goblin_dps.mdl` (falta) | nv 105, HP 2600000, ATK 10, DEF 40000 (1 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 379 arquivos `.txt`, 371 eventos `AE_*` distintos; 84 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (84): `AE_ADD_ACCUMULATED_STATUS_EFFECT`, `AE_ADD_ACCUM_STATUS_EFFECT`, `AE_AGARES_BREAK_DETACHED_PILLAR`, `AE_AGARES_CHANGE_ACTIVITY_PILLAR`, `AE_AGARES_CHECK_EQUIP_HAMMER`, `AE_AGARES_DEATHPATTERN_FIND_TARGET_OFF`, `AE_AGARES_DEATHPATTERN_FIND_TARGET_ON`, `AE_AGARES_DETACH_WEAPON`, `AE_AGARES_DUEL_MAKE_ANIMATING_PROP`, `AE_AGARES_DUEL_REMOVE_ANIMATING_PROP`, `AE_AGARES_FADE_IN`, `AE_AGARES_PILLARPATTERN_CHECK_AND_START`, `AE_AGARES_PILLARPATTERN_DESTROY_PROP_PILLAR`, `AE_AGARES_PILLARPATTERN_END`, `AE_AGARES_PILLARPATTERN_REMOVE_AGARES_STOP_MOVE`, `AE_AGARES_TARGET_KILL`, `AE_AGARES_TARGET_MOUNT`, `AE_AGARES_WEAPON_CONTROLLER`, `AE_AGARES_WORLDDROP_ACTIVATE`, `AE_ATTACHED_ANIMATING_PROP_EVENT` e mais 64.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `struggle_tower` | principal | 65.0 | falta | 2394 | 63 | 0 |
| `struggle_tower_b` | principal | 62.3 | falta | 3145 | 70 | 0 |
| `lobby_dps` | principal | 7.5 | falta | 146 | 5 | 0 |

- `struggle_tower`: pontos de spawn `spawn_point_room10_Boss`, `spawn_point_room1_1p_1`, `spawn_point_room1_1p_2`, `spawn_point_room1_1p_3`, `spawn_point_room1_1p_4`, `spawn_point_room1_1p_5`, `spawn_point_room1_2p_1`, `spawn_point_room1_2p_2`, `spawn_point_room1_2p_3`, `spawn_point_room1_2p_4` e mais 116; gatilhos `trig_f01_break`, `trig_f02_break`, `trig_f03_break`, `trig_f04_break`, `trig_f05_break`, `trig_f06_break`, `trig_f07_break`, `trig_f08_break`, `trig_f09_break`, `trig_move_f01_door` e mais 26.
- `struggle_tower_b`: pontos de spawn `spawn_point_room10_Boss`, `spawn_point_room1_1p_1`, `spawn_point_room1_1p_2`, `spawn_point_room1_1p_3`, `spawn_point_room1_1p_4`, `spawn_point_room1_1p_5`, `spawn_point_room1_2p_1`, `spawn_point_room1_2p_2`, `spawn_point_room1_2p_3`, `spawn_point_room1_2p_4` e mais 120; gatilhos `trig_door_open`, `trig_f01_break`, `trig_f01_entry_boss`, `trig_f02_break`, `trig_f02_entry_boss`, `trig_f03_break`, `trig_f03_entry_boss`, `trig_f04_break`, `trig_f04_entry_boss`, `trig_f05_break` e mais 50.
- `lobby_dps`: pontos de spawn `spawn`; gatilhos `trig_snow_turnoff`, `trig_snow_turnon`, `trig_spawn`, `trig_spawn_multi`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/mankind` | 429 | 303 | 167.3 | 38 | — |
| `materials/models/monster/creta` | 80 | 52 | 66.2 | — | — |
| `materials/models/monster/goblin4` | 77 | 77 | 39.7 | — | — |
| `materials/models/monster/ogre2` | 45 | 45 | 22.2 | — | — |
| `materials/models/monster/mankind` | 80 | 47 | 21.6 | — | 13 |
| `models/monster/deathfreeze` | 114 | 114 | 20.4 | 4 | — |
| `models/monster/goblin4` | 79 | 79 | 18.2 | — | — |
| `models/monster/morbus` | 129 | 55 | 15.1 | — | — |
| `models/monster/ogre2` | 33 | 33 | 15.0 | 3 | — |
| `materials/models/monster/morbus` | 106 | 36 | 14.8 | — | — |
| `materials/models/monster/agares` | 10 | 10 | 14.0 | — | 1 |
| `models/monster/agares` | 14 | 14 | 11.8 | 1 | — |
| `materials/models/monster/ogre` | 89 | 8 | 9.4 | — | — |
| `models/monster/ogre` | 218 | 39 | 9.2 | 8 | — |
| `models/monster/creta` | 58 | 29 | 9.0 | — | — |
| `materials/models/monster/deathfreeze` | 39 | 39 | 7.7 | — | — |
| `models/monster/lizardman` | 148 | 24 | 5.6 | — | — |
| `materials/models/monster/lizardman` | 106 | 6 | 3.0 | — | — |
| `materials/models/monster/yulkes` | 44 | 14 | 2.3 | — | — |
| `sound/monster/deathfreeze` | 18 | 18 | 2.2 | — | — |
| `models/monster/woodenelf` | 158 | 11 | 1.6 | 1 | — |
| `sound/monster/agares` | 22 | 22 | 1.2 | — | — |
| `models/monster/puppet_goblin` | 88 | 12 | 0.7 | 2 | — |
| `sound/monster/morbus` | 46 | 3 | 0.5 | — | — |
| `effects/monster/ogre2` | 45 | 45 | 0.3 | — | — |
| `models/monster/guardian` | 77 | 1 | 0.2 | — | — |
| `models/monster/yulkes` | 27 | 6 | 0.2 | 1 | — |
| `effects/monster/goblin4` | 38 | 38 | 0.2 | — | — |
| `effects/monster/ogre` | 113 | 36 | 0.2 | — | — |
| `models/monster/vamplord` | 49 | 1 | 0.1 | — | — |
| `materials/models/monster/woodenelf` | 74 | 2 | 0.1 | — | — |

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/npc_talk_menu.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 35 | mesclar no arquivo do 1.69 |
| `scripts/sequencial_motion.txt` | 1 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_struggle_tower_party` (2 itens): `combine_craft_enhance_shard_struggle`, `combine_craft_enhance_shard_struggle_2`.
- `quest_struggle_tower_party_V2` (2 itens): `combine_craft_enhance_shard_struggle_2`, `combine_craft_enhance_shard_struggle_3`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `AccountMissionGoalInfo` | 52 | **não** | **não** |
| `VendingMachineMissionInfo` | 47 | **não** | **não** |
| `SelectPackageRecipe` | 38 | **não** | **não** |
| `QuestGroupComponent` | 15 | **não** | **não** |
| `StoryGoalInfo` | 10 | sim | sim |
| `ItemClassInfo` | 9 | sim | sim |
| `MirageTowerMonsterInfo_Client` | 9 | **não** | **não** |
| `TitleInfo` | 9 | sim | sim |
| `QuestGroupInfo` | 9 | **não** | **não** |
| `FeatureMatrix` | 8 | sim | sim |
| `MirageTowerRewardInfo` | 8 | **não** | **não** |
| `MissionGuideMissionInfo` | 8 | **não** | **não** |
| `TitleGoalInfo` | 8 | sim | sim |
| `CouponShopItemInfo` | 4 | sim | sim |
| `QuestInfo` | 4 | sim | sim |
| `EventNotify` | 4 | sim | sim |
| `PlayGuideTipInfo` | 4 | **não** | **não** |
| `QuestDifficultyInfo` | 3 | sim | sim |
| `BattlePassMissionInfo` | 3 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 2 | **não** | **não** |
| `StoryLineInfo` | 2 | sim | sim |
| `QuickQuestDifficultyInfo` | 2 | **não** | **não** |
| `HelpBookInfo` | 1 | **não** | **não** |
| `SelectPackageMultipleInfo` | 1 | **não** | **não** |
| `UIOpenCondition` | 1 | **não** | **não** |
| `RankDescription` | 1 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_training_ground_free` | **nenhuma** |
| `quest_training_ground_record` | **nenhuma** |
| `quest_mirage_tower` | **nenhuma** |
| `quest_struggle_tower_party` | **nenhuma** |
| `quest_struggle_tower_party_V2` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/sistema-torres-e-treino`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_agares` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
