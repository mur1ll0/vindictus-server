# Raids gigantes em servidor dedicado (`*_ds`, Total War)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 30–125.
- **Fases do NA neste conteúdo:** 28.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_dullahan`, `npc_rupacitus`.
- **Mapas novos (BSP):** 8 (244.1 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 265 (123.4 MiB).

Dependem do `srcds.exe` (servidor dedicado), decisão D-S2 do B5. Os mapas `_ds` são cópias dos mapas de raid com ajustes para 24 jogadores.

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_ancient_rupacitus_ds` | Corrupting Evil | Unknown Expanse | 30 | 2000 | sim | 1–12 | S3EP9_GiantRaid&&!2019_new_GiantRaid | falta |
| `quest_ancient_rupacitus_event_ds` | Corrupting Evil | Unknown Expanse | 30 | 2000 | sim | 1–12 | Event_rupacitus_ds_2018_kokr | falta |
| `quest_bear_giant_event` | Frosted Omen | Unknown Expanse | 30 | 2100 | sim | 1–12 | — | falta |
| `quest_crescent_rakiora_ds` | The Peerless One | Unknown Expanse | 30 | 2000 | sim | 1–12 | !2019_new_GiantRaid | falta |
| `quest_crescent_rakiora_ds_event` | The Peerless One | Unknown Expanse | 30 | 2100 | sim | 1–12 | — | falta |
| `quest_dragon_ancient_bugeikloth_event` | Guardian of the West | Unknown Expanse | 30 | 2100 | sim | 1–12 | — | falta |
| `quest_dragon_ancient_elculous_event` | The God of Fomors | Unknown Expanse | 30 | 2100 | sim | 1–12 | — | falta |
| `quest_dragon_ancient_siglint_event` | Guardian of the East | Unknown Expanse | 30 | 2100 | sim | 1–12 | — | falta |
| `quest_giant_spider_all_event` | An Ancient Race | Unknown Expanse | 30 | 2100 | sim | 1–12 | — | falta |
| `quest_ancient_lavasat_ds` | Gates of Hell | Unknown Expanse | 60 | 2000 | sim | 12–12 | Disable | falta |
| `quest_ancient_thor_ds` | The Dark, Dank Sewers | Unknown Expanse | 60 | 2000 | sim | 12–12 | Disable | falta |
| `quest_ancient_titan_ds` | The Giant | Unknown Expanse | 60 | 2000 | sim | 12–12 | Disable | falta |
| `quest_ancient_elahan_ds` | Burning Temple | Unknown Expanse | 110 | 2000 | sim | 1–12 | !S4EP7&&2021_new_GiantRaid&&!DSStartableMemberCount_enUS / !S4EP7&&20… | falta |
| `quest_ancient_juggernaut_ds` | Into the Abyss | Unknown Expanse | 110 | 2000 | sim | 1–12 | !S4EP7&&2021_new_GiantRaid&&!DSStartableMemberCount_enUS / !S4EP7&&20… | falta |
| `quest_ancient_lughlamhfada_ds` | Radiance | Unknown Expanse | 110 | 2000 | sim | 1–12 | !S4EP7&&2021_new_GiantRaid&&!DSStartableMemberCount_enUS / !S4EP7&&20… | falta |
| `quest_dragon_ancient_bugeikloth_ds` | Guardian of the West | Unknown Expanse | 115 | 2000 | sim | 1–12 | Disable | falta |
| `quest_dragon_ancient_elculous_ds` | The God of Fomors | Unknown Expanse | 115 | 2000 | sim | 1–12 | Disable | falta |
| `quest_dragon_ancient_siglint_ds` | Guardian of the East | Unknown Expanse | 115 | 2000 | sim | 1–12 | Disable | falta |
| `quest_totalwar_01_ds` | Final Fortress [Sat, Sun] | Unknown Expanse | 115 | 2000 | sim | 1–12 | Disable | falta |
| `quest_ancient_elahan_120_ds` | Burning Temple | Unknown Expanse | 120 | 2000 | sim | 1–12 | Disable | falta |
| `quest_ancient_juggernaut_120_ds` | Into the Abyss | Unknown Expanse | 120 | 2000 | sim | 1–12 | Disable | falta |
| `quest_ancient_lavasat_120_ds` | Gates of Hell | Unknown Expanse | 120 | 2000 | sim | 1–12 | Disable | falta |
| `quest_ancient_linotoss_120_ds` | The Evil One | Unknown Expanse | 120 | 2000 | sim | 1–12 | Disable | falta |
| `quest_ancient_thor_120_ds` | The Dark, Dank Sewers | Unknown Expanse | 120 | 2000 | sim | 1–12 | Disable | falta |
| `quest_ancient_titan_120_ds` | The Giant | Unknown Expanse | 120 | 2000 | sim | 1–12 | Disable | falta |
| `quest_ancient_bear_125_ds` | Frosted Omen | Unknown Expanse | 125 | 2000 | sim | 1–12 | 125_GiantRaid&&!DSStartableMemberCount_enUS / 125_GiantRaid&&DSStarta… | falta |
| `quest_ancient_dullahan_125_ds` | The Missing Soul | Unknown Expanse | 125 | 2000 | sim | 1–12 | 125_GiantRaid&&!DSStartableMemberCount_enUS / 125_GiantRaid&&DSStarta… | falta |
| `quest_ancient_havan_125_ds` | Memory of the Past | Unknown Expanse | 125 | 2000 | sim | 1–12 | 125_GiantRaid&&!DSStartableMemberCount_enUS / 125_GiantRaid&&DSStarta… | falta |

- **Região no quadro do barco (`QuestSet`):** 2000 = "Unknown Area" (Lv 120 - {:maxlevel}); 2100 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_ancient_bear_125_ds` | 72900 | `kill npc_bear ancient_ds` | 1 | principal | 200000 | 192000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_dullahan_125_ds` | 73000 | `kill npc_dullahan ancient_ds` | 1 | principal | 200000 | 192000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_elahan_120_ds` | 72700 | `kill npc_elahan ancient` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_elahan_ds` | 70603 | `kill npc_elahan ancient` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_havan_125_ds` | 73100 | `kill npc_havan ancient_ds` | 1 | principal | 200000 | 192000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_juggernaut_120_ds` | 72600 | `kill npc_juggernaut ancient` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_juggernaut_ds` | 70601 | `kill npc_juggernaut ancient` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_lavasat_120_ds` | 72300 | `kill npc_lavasat general_ds` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_lavasat_ds` | 70501 | `kill npc_lavasat general_ds` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_linotoss_120_ds` | 72800 | `kill npc_linotoss general_ds` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_lughlamhfada_ds` | 70602 | `kill npc_lughlamhfada ancient` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_rupacitus_ds` | 70400 | `kill npc_rupacitus ancient_rupacitus` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_rupacitus_event_ds` | 70410 | `kill npc_rupacitus ancient_rupacitus` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_thor_120_ds` | 72400 | `kill npc_toad thor_ds` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_thor_ds` | 70502 | `kill npc_toad thor_ds` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_titan_120_ds` | 72500 | `kill npc_ogre titan_ds` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_ancient_titan_ds` | 70503 | `kill npc_ogre titan_ds` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_bear_giant_event` | 70218 | `kill npc_bear ds_giant` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_crescent_rakiora_ds` | 70300 | `kill npc_snake rakiora_ds` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_crescent_rakiora_ds_event` | 70310 | `kill npc_snake rakiora_ds` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_dragon_ancient_bugeikloth_ds` | 72200 | `kill npc_dragon ancient_bugeikloth` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_dragon_ancient_bugeikloth_event` | 71123 | `kill npc_dragon ancient_bugeikloth` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_dragon_ancient_bugeikloth_event` | 71124 | `kill npc_idiot bugeikloth` | 1 | bônus | 0 | 5000 | — |
| `quest_dragon_ancient_bugeikloth_event` | 71125 | `kill npc_idiot bugeikloth` | 3 | bônus | 0 | 5000 | — |
| `quest_dragon_ancient_bugeikloth_event` | 71126 | `weakpoint_break npc_dragon ancient_bugeikloth` | 4 | bônus | 0 | 5000 | — |
| `quest_dragon_ancient_elculous_ds` | 72000 | `kill npc_dragon ancient_elculous` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_dragon_ancient_elculous_event` | 70011 | `kill npc_dragon ancient_elculous` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_dragon_ancient_elculous_event` | 70012 | `weakpoint_break npc_dragon ancient_elculous` | 1 | bônus | 0 | 5000 | — |
| `quest_dragon_ancient_elculous_event` | 70013 | `weakpoint_break npc_dragon ancient_elculous` | 3 | bônus | 0 | 5000 | — |
| `quest_dragon_ancient_elculous_event` | 70014 | `weakpoint_break npc_dragon ancient_elculous` | 6 | bônus | 0 | 5000 | — |
| `quest_dragon_ancient_siglint_ds` | 72100 | `kill npc_dragon ancient_siglint` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_dragon_ancient_siglint_event` | 71019 | `kill npc_dragon ancient_siglint` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_dragon_ancient_siglint_event` | 71020 | `kill npc_idiot siglint` | 1 | bônus | 0 | 5000 | — |
| `quest_dragon_ancient_siglint_event` | 71021 | `kill npc_idiot siglint` | 3 | bônus | 0 | 5000 | — |
| `quest_dragon_ancient_siglint_event` | 71022 | `weakpoint_break npc_dragon ancient_siglint` | 4 | bônus | 0 | 5000 | — |
| `quest_giant_spider_all_event` | 70115 | `kill npc_giant_spider ds_starve_queen` | 1 | principal | 200000 | 12000 | slayer_stamp_limit>slayer_stamp |
| `quest_giant_spider_all_event` | 70116 | `kill npc_giant_spider ds_toxic_spine` | 1 | principal | 0 | 0 | — |
| `quest_giant_spider_all_event` | 70117 | `kill npc_giant_spider ds_viscid` | 1 | principal | 0 | 0 | — |
| `quest_totalwar_01_ds` | 70701 | `kill npc_ogre combat_shakal_totalwar` | 1 | principal | 3000000 | 65000 | — |
| `quest_totalwar_01_ds` | 70702 | `totalwar_fail` | 1 | principal | 0 | 0 | — |

- `QuestDifficultyInfo`: 105 linhas no NA para 28 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_bear` | `ancient_ds` | Ancient Stribog | não identificada | classe sim, variação **não** | `models/monster/bear/bear_ds.mdl` (já no 1.69) | nv 125, HP 59376240, ATK 35250, DEF 43920 (2 linhas) | 0 |
| `npc_dullahan` | `ancient_ds` | Ancient Dullahan | **não** (só no NA) | **não** | `models/monster/dullahan/dullahan.mdl` (falta) | nv 125, HP 59376240, ATK 35250, DEF 43920 (2 linhas) | 0 |
| `npc_elahan` | `ancient` | Ancient Enzo | sim | classe sim, variação **não** | `models/monster/elahan/elahan.mdl` (já no 1.69) | nv 105, HP 49087500, ATK 24000, DEF 23000 (4 linhas) | 0 |
| `npc_havan` | `ancient_ds` | Ancient Havan | sim | classe sim, variação **não** | `models/monster/havan/havan.mdl` (já no 1.69) | nv 125, HP 59376240, ATK 35250, DEF 43920 (2 linhas) | 0 |
| `npc_juggernaut` | `ancient` | Ancient Juggernaut | sim | classe sim, variação **não** | `models/monster/juggernaut/juggernaut.mdl` (já no 1.69) | nv 105, HP 49087500, ATK 24000, DEF 23000 (4 linhas) | 0 |
| `npc_lavasat` | `general_ds` | Ancient Lavasat | sim | classe sim, variação **não** | `models/monster/lavasat/lavasat.mdl` (já no 1.69) | nv 100, HP 39270000, ATK 24000, DEF 23000 (3 linhas) | 0 |
| `npc_linotoss` | `general_ds` | Ancient Lionotus | sim | classe sim, variação **não** | `models/monster/linotoss/general.mdl` (já no 1.69) | nv 120, HP 49480200, ATK 33050, DEF 38780 (2 linhas) | 0 |
| `npc_lughlamhfada` | `ancient` | Ancient Lugh Lamhfada | sim | classe sim, variação **não** | `models/monster/lughlamhfada/lughlamhfada.mdl` (já no 1.69) | nv 105, HP 49087500, ATK 24000, DEF 23000 (2 linhas) | 0 |
| `npc_rupacitus` | `ancient_rupacitus` | Ancient Rupacitus | **não** (só no NA) | **não** | `models/monster/rupacitus/rupacitus.mdl` (falta) | nv 90, HP 35700000, ATK 16500, DEF 13000 (2 linhas) | 0 |
| `npc_toad` | `thor_ds` | Ancient Thor | sim | classe sim, variação **não** | `models/monster/toad/thor.mdl` (já no 1.69) | nv 100, HP 39270000, ATK 24000, DEF 23000 (3 linhas) | 0 |
| `npc_ogre` | `titan_ds` | Ancient Titan | sim | classe sim, variação **não** | `models/monster/ogre/ogre_titan.mdl` (já no 1.69) | nv 100, HP 39270000, ATK 24000, DEF 23000 (3 linhas) | 0 |
| `npc_bear` | `ds_giant` | Stribog | não identificada | sim | `models/monster/bear/bear_ds.mdl` (já no 1.69) | nv 90, HP 31500000, ATK 16500, DEF 13000 (2 linhas) | 1 |
| `npc_snake` | `rakiora_ds` | Ancient Lakoria | sim | classe sim, variação **não** | `models/monster/snake/snake_rakiora_small.mdl` (já no 1.69) | nv 90, HP 35700000, ATK 16500, DEF 13000 (2 linhas) | 0 |
| `npc_dragon` | `ancient_bugeikloth` | Ancient Beokros | sim | sim | `models/monster/dragon/ep10_dragon_bugeikloth.mdl` (já no 1.69) | nv 115, HP 34361250, ATK 27000, DEF 33000 (2 linhas) | 1 |
| `npc_idiot` | `bugeikloth` | For checking Beokros Ice Shard | sim | sim | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 66, HP 4200000, ATK 9218, DEF 9606 (1 linhas) | 1 |
| `npc_dragon` | `ancient_elculous` | Ancient Elchulus | sim | sim | `models/monster/dragon/dragon_elculous_ex.mdl` (já no 1.69) | nv 115, HP 34361250, ATK 27000, DEF 33000 (2 linhas) | 1 |
| `npc_dragon` | `ancient_siglint` | Ancient Siglint | sim | sim | `models/monster/dragon/ep10_dragon_siglint.mdl` (já no 1.69) | nv 115, HP 34361250, ATK 27000, DEF 33000 (2 linhas) | 1 |
| `npc_idiot` | `siglint` | For checking Siglint crash landing | sim | sim | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 66, HP 4200000, ATK 9218, DEF 9606 (1 linhas) | 1 |
| `npc_giant_spider` | `ds_starve_queen` | Ravenous Queen | sim | sim | `models/monster/giant_spider/giant_spider_queen_ds.mdl` (já no 1.69) | nv 90, HP 31500000, ATK 16500, DEF 13000 (2 linhas) | 1 |
| `npc_giant_spider` | `ds_toxic_spine` | Thorn Spider | sim | sim | `models/monster/giant_spider/giant_spider_laghodessa_ds.mdl` (já no 1.69) | nv 90, HP 31500000, ATK 16500, DEF 13000 (2 linhas) | 1 |
| `npc_giant_spider` | `ds_viscid` | Giant Cloaking Spider | sim | sim | `models/monster/giant_spider/giant_spider_ds.mdl` (já no 1.69) | nv 90, HP 31500000, ATK 16500, DEF 13000 (2 linhas) | 1 |
| `npc_ogre` | `combat_shakal_totalwar` | Commander Shakarr | sim | classe sim, variação **não** | `models/monster/ogre/ogre_combat_shakal_totalwar.mdl` (falta) | nv 110, HP 30630600, ATK 30000, DEF 32300 (4 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 142 arquivos `.txt`, 238 eventos `AE_*` distintos; 57 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (57): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_EFFECT`, `AE_CL_NPC_LIGTH_EFFECT`, `AE_DISABLE_APPEAR_CENTER_POSITION`, `AE_DULLAHAN_ATTACK_SEAL_END`, `AE_DULLAHAN_ATTACK_SEAL_START`, `AE_DULLAHAN_GHOST_FUSION`, `AE_DULLAHAN_LOOKATTARGET`, `AE_DULLAHAN_MOVE_TO_CENTER`, `AE_DULLAHAN_SHIELD_CREATE`, `AE_DULLAHAN_SHIELD_REMOVE`, `AE_DULLAHAN_STOP_LOOKATTARGET`, `AE_DULLAHAN_STORM_BOLT_END`, `AE_DULLAHAN_STORM_BOLT_START`, `AE_ENABLE_APPEAR_CENTER_POSITION`, `AE_END_FIND_BITE_TARGET`, `AE_END_IGNORE_STUCK`, `AE_HEROPATH_BEGIN_GUIDE_TO_ALL`, `AE_HIDE_AND_FREEZE_PLAYER` e mais 37.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `02_boss_ds` | principal | 5.5 | falta | 324 | 15 | 1 |
| `12a_ds` | principal | 21.7 | falta | 403 | 24 | 1 |
| `12b_ds` | principal | 29.5 | falta | 428 | 29 | 1 |
| `12c_ds` | principal | 25.2 | falta | 736 | 62 | 1 |
| `15_boss_ds` | principal | 37.7 | falta | 839 | 62 | 1 |
| `3_23_ds` | principal | 63.5 | falta | 294 | 25 | 1 |
| `3_26l_ds` | principal | 29.2 | falta | 481 | 16 | 2 |
| `totalwar_01` | principal | 31.8 | falta | 534 | 35 | 2 |

- `02_boss_ds`: pontos de spawn `npc_spawn_point_actor_1`, `npc_spawn_point_actor_2`, `spawn_point_room_1`, `spawnpoint_boss`; gatilhos `trig_assist_enable`, `trig_cutscene_1`, `trig_cutscene_2`, `trig_cutscene_raid_start`, `trig_cutscene_start`, `trig_equal_quest`, `trig_player_assist`, `trig_room_1`, `trig_telepathy_tutorial`, `trigger_assistplayer_fix` e mais 3.
- `12a_ds`: pontos de spawn `spawnpoint_siglint`; gatilhos `tigger_boss`, `trig_assist_freeze`, `trig_mapout`, `trigger_givebomb_turtorial_01`, `trigger_givebomb_turtorial_02`, `trigger_givebomb_turtorial_03`, `trigger_givebomb_turtorial_04`, `trigger_qyrmigal_disable`, `trigger_rain`, `trigger_skip_cutscene` e mais 9.
- `12b_ds`: pontos de spawn `spawnpoint_buigeikloth`, `spawnpoint_kadan`; gatilhos `bro_pillar_trig01`, `bro_pillar_trig02`, `bro_pillar_trig03`, `trig_assist_freeze`, `trig_mapout`, `trig_telepathy_start`, `trig_telepathy_tutorial`, `trigger_assist_start`, `trigger_assistplayer_fix`, `trigger_boss` e mais 8.
- `12c_ds`: pontos de spawn `npc_spawn_point_actor_1`, `npc_spawn_point_actor_elclous`, `npc_spawn_point_actor_kadan`, `npc_spawn_point_actor_ti`, `npc_spawn_point_actor_verafim`, `npc_spawn_point_boss`, `npc_spawn_point_boss_1`, `npc_spawn_point_boss_2`, `npc_spawn_point_devil`, `npc_spawn_point_devil_kadan_dopple` e mais 3; gatilhos `trig_barrier`, `trig_change_env`, `trig_dragon_a`, `trig_dragon_b`, `trig_dragon_c`, `trig_dragon_d`, `trig_kadan_barrier`, `trig_start`, `trig_telepathy_bunker`, `trig_telepathy_puddle` e mais 22.
- `15_boss_ds`: pontos de spawn `spawn_point_room_1`, `spawn_point_room_2`, `spawn_point_room_3`, `spawn_point_room_boss_1`, `spawn_point_room_boss_2`, `spawn_point_way_1`, `spawn_point_way_2`, `spawn_point_way_boss`, `spawnpoint_actor_broken_giant_havan`, `spawnpoint_actor_giant_havan` e mais 5; gatilhos `out_door_trig`, `out_trigger`, `trig_1`, `trig_2`, `trig_3`, `trig_assist_freeze`, `trig_bridge`, `trig_equalquest`, `trig_equalquest_2`, `trig_equalquest_havan` e mais 36.
- `3_23_ds`: pontos de spawn `boss_spawn`, `ghost_spawn_01`, `ghost_spawn_02`, `spawnpoint_actor_dullahan_begin`; gatilhos `trig_assist_freeze`, `trig_bomb`, `trig_bomb_disable`, `trig_boss`, `trig_boss_2`, `trig_dullahan_start`, `trig_head_break`, `trig_head_door`, `trig_npc_player`, `trig_teleport_01` e mais 9.
- `3_26l_ds`: pontos de spawn `boss_spawn`, `spawnpoint_rupacitus`; gatilhos `trig_boss`, `trig_raid_teleport_assist`, `trig_rupacitus_start`, `trig_start`, `trig_telepathy_tutorial`, `trig_teleport_1`, `trig_teleport_2`, `trig_teleport_3`, `trig_teleport_4`, `trigger_skip_cutscene` e mais 1.
- `totalwar_01`: pontos de spawn `npc_gnoll_scarredblack_totalwar_p1_s2`, `npc_gnoll_sentinel_totalwar_p1_s2_01`, `npc_gnoll_sentinel_totalwar_p1_s2_02`, `npc_goblin_assistant_spear_totalwar_p2_s2`, `npc_goblin_assistant_sword_totalwar_p2_s2`, `npc_goblin_gunner_totalwar_p1_s4_01`, `npc_goblin_gunner_totalwar_p1_s4_02`, `npc_goblin_gunner_totalwar_p2_s1_01`, `npc_goblin_gunner_totalwar_p2_s1_02`, `npc_goblin_gunner_totalwar_p2_s1_03` e mais 26; gatilhos `trig_Tutorial_01`, `trig_bgm_off`, `trig_bgm_on`, `trig_lock_1`, `trig_lock_break_1`, `trig_phase_01_cut`, `trig_phase_01_sector_01`, `trig_phase_01_sector_02`, `trig_phase_01_sector_03`, `trig_phase_01_sector_04` e mais 17.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/rupacitus` | 21 | 21 | 24.5 | — | — |
| `materials/models/monster/dullahan` | 13 | 13 | 17.8 | — | — |
| `models/monster/dullahan` | 37 | 37 | 16.7 | 1 | — |
| `sound/monster/rupacitus` | 27 | 27 | 14.6 | — | — |
| `sound/monster/dullahan` | 28 | 28 | 13.5 | — | — |
| `models/monster/rupacitus` | 20 | 20 | 10.9 | — | — |
| `materials/models/monster/ogre` | 89 | 8 | 9.4 | — | — |
| `models/monster/ogre` | 218 | 39 | 9.2 | 8 | — |
| `models/monster/lughlamhfada` | 33 | 8 | 4.2 | — | — |
| `models/monster/havan` | 173 | 6 | 1.3 | 1 | — |
| `materials/models/monster/havan` | 23 | 5 | 1.0 | — | 1 |
| `effects/monster/ogre` | 113 | 36 | 0.2 | — | — |
| `effects/monster/snake` | 65 | 16 | 0.1 | — | — |
| `effects/monster/bear` | 64 | 1 | 0.0 | — | — |

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/monster_bone_flinch.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/npc_flyer.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 8 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_ancient_bear_125_ds` (4 itens): `randomitem_giantraid_reward_lv3`, `randomitem_giantraid_reward_lv4`, `randomitem_giantraid_reward_lv5`, `randomitem_giantraid_reward_lv6`.
- `quest_ancient_dullahan_125_ds` (4 itens): `randomitem_giantraid_reward_lv3`, `randomitem_giantraid_reward_lv4`, `randomitem_giantraid_reward_lv5`, `randomitem_giantraid_reward_lv6`.
- `quest_ancient_elahan_120_ds` (3 itens): `randomitem_giantraid_reward_lv3`, `randomitem_giantraid_reward_lv4`, `randomitem_giantraid_reward_lv5`.
- `quest_ancient_elahan_ds` (4 itens): `randomitem_giantraid_reward_lv2_ver2`, `randomitem_giantraid_reward_lv3`, `randomitem_giantraid_reward_lv4`, `randomitem_giantraid_reward_lv5`.
- `quest_ancient_havan_125_ds` (4 itens): `randomitem_giantraid_reward_lv3`, `randomitem_giantraid_reward_lv4`, `randomitem_giantraid_reward_lv5`, `randomitem_giantraid_reward_lv6`.
- `quest_ancient_juggernaut_120_ds` (3 itens): `randomitem_giantraid_reward_lv3`, `randomitem_giantraid_reward_lv4`, `randomitem_giantraid_reward_lv5`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `ItemClassInfo` | 19095 | sim | sim |
| `SelectPackageRecipe` | 837 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 552 | **não** | **não** |
| `QuestGroupComponent` | 357 | **não** | **não** |
| `CouponShopItemInfo` | 356 | sim | sim |
| `StorySkipInfo` | 317 | **não** | **não** |
| `RandomItemRecipe_Client` | 312 | **não** | **não** |
| `EquipItemInfo` | 306 | sim | sim |
| `ManufactureMaterialInfo` | 305 | sim | sim |
| `AutoStoryBg` | 276 | **não** | **não** |
| `SkillRankInfo` | 272 | sim | sim |
| `StoryGoalInfo` | 252 | sim | sim |
| `RecipeMaterialInfo` | 167 | sim | sim |
| `GiantRaidMinStatInfo` | 149 | **não** | **não** |
| `QuestInfo` | 148 | sim | sim |
| `ReforgeInfo` | 140 | **não** | **não** |
| `ReforgeStoneNumOverrideInfo` | 132 | **não** | **não** |
| `MonsterInfo` | 110 | sim | sim |
| `QuestDifficultyInfo` | 97 | sim | sim |
| `TuningDecompositionRewardInfo` | 90 | **não** | **não** |
| `ReforgeMaterialInfo` | 80 | **não** | **não** |
| `SetItemInfo` | 73 | sim | sim |
| `MonsterDropKeyItemInfo` | 62 | **não** | **não** |
| `ManufactureRecipeInfo` | 62 | sim | sim |
| `FeatureMatrix` | 55 | sim | sim |
| `GiantRaidLimitInfo` | 54 | **não** | **não** |
| `ShopInfo` | 50 | sim | sim |
| `SkillArgumentInfo` | 48 | sim | sim |
| `SetEffectInfo` | 47 | sim | sim |
| `TuningDecompositionCostInfo` | 46 | **não** | **não** |
| `RandomItemV2_Client` | 44 | **não** | **não** |
| `ItemTuningGroupInfo` | 44 | **não** | **não** |
| `QuestGoalInfo` | 43 | sim | sim |
| `BriefDropItemInfo` | 42 | sim | sim |
| `RentShop` | 40 | **não** | **não** |
| `BattlePassV2MissionEventInfo` | 39 | **não** | **não** |
| `ManufactureAttributeInfo` | 36 | **não** | **não** |
| `EquipGiveItemClassInfo` | 32 | **não** | **não** |
| `EquipSharingItemClassInfo` | 32 | **não** | **não** |
| `StatusEffectGroupInfo` | 31 | sim | sim |
| `ForbiddenWords_zh-CN` | 30 | sim | sim |
| `CraftShopInfo` | 27 | sim | sim |
| `QuestCommonInfo` | 27 | **não** | **não** |
| `TitleInfo` | 24 | sim | sim |
| `ItemPackInfo` | 24 | **não** | **não** |
| `CustomizePriceInfo` | 23 | sim | sim |
| `EnchantInfo` | 23 | sim | sim |
| `ForbiddenWords_en-EU` | 23 | sim | sim |
| `GiantRaidMinStatInfoTotalWar` | 22 | **não** | **não** |
| `CombineCraftInfo` | 21 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_ancient_rupacitus_ds` | **nenhuma** |
| `quest_ancient_rupacitus_event_ds` | **nenhuma** |
| `quest_bear_giant_event` | **nenhuma** |
| `quest_crescent_rakiora_ds` | **nenhuma** |
| `quest_crescent_rakiora_ds_event` | **nenhuma** |
| `quest_dragon_ancient_bugeikloth_event` | **nenhuma** |
| `quest_dragon_ancient_elculous_event` | **nenhuma** |
| `quest_dragon_ancient_siglint_event` | **nenhuma** |
| `quest_giant_spider_all_event` | **nenhuma** |
| `quest_ancient_lavasat_ds` | **nenhuma** |
| `quest_ancient_thor_ds` | **nenhuma** |
| `quest_ancient_titan_ds` | **nenhuma** |
| `quest_ancient_elahan_ds` | **nenhuma** |
| `quest_ancient_juggernaut_ds` | **nenhuma** |
| `quest_ancient_lughlamhfada_ds` | **nenhuma** |
| `quest_dragon_ancient_bugeikloth_ds` | **nenhuma** |
| `quest_dragon_ancient_elculous_ds` | **nenhuma** |
| `quest_dragon_ancient_siglint_ds` | **nenhuma** |
| `quest_totalwar_01_ds` | **nenhuma** |
| `quest_ancient_elahan_120_ds` | **nenhuma** |
| `quest_ancient_juggernaut_120_ds` | **nenhuma** |
| `quest_ancient_lavasat_120_ds` | **nenhuma** |
| `quest_ancient_linotoss_120_ds` | **nenhuma** |
| `quest_ancient_thor_120_ds` | **nenhuma** |
| `quest_ancient_titan_120_ds` | **nenhuma** |
| `quest_ancient_bear_125_ds` | **nenhuma** |
| `quest_ancient_dullahan_125_ds` | **nenhuma** |
| `quest_ancient_havan_125_ds` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/sistema-raids-gigantes-ds`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_dullahan` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
