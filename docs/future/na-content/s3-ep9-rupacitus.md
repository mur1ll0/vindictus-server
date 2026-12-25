# S3 EP9 — região do 3_26 e Rupacitus

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 95.
- **Fases do NA neste conteúdo:** 11 (mais 8 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_deathfreeze`, `npc_rupacitus`.
- **Mapas novos (BSP):** 18 (395.5 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 587 (228.4 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep9_breeder_free_battle` | Repeated Alert | Aidan | 95 | 38 | não | 1–4 | S3EP9 | falta |
| `quest_s3_ep9_glodarmor_free_battle` | Broken Interdiction | Aidan | 95 | 38 | não | 1–4 | S3EP9 | falta |
| `quest_s3_ep9_greed_free_battle` | Greed's End | Aidan | 95 | 38 | não | 1–4 | S3EP9 | falta |
| `quest_s3_ep9_guardian_free_battle` | Light's Warning | Aidan | 95 | 38 | não | 1–4 | S3EP9 | falta |
| `quest_s3_ep9_icebound_free_battle` | Cold Comfort | Aidan | 95 | 38 | não | 1–4 | S3EP9 | falta |
| `quest_s3_ep9_magic_free_battle` | Supply Lines | Aidan | 95 | 38 | não | 1–4 | S3EP9 | falta |
| `quest_s3_ep9_rupacitus` | Distorted Truth | Aidan | 95 | 38 | sim | 1–4 | S3EP9_X1&&!S4EP4 / S3EP9_X1&&S4EP4 | falta |
| `quest_s3_ep9_story01` | The Birch Forest | Aidan | 95 | 38 | não | 1–1 | S3EP9 | falta |
| `quest_s3_ep9_story02` | Forest Edge | Aidan | 95 | 38 | não | 1–1 | S3EP9 | falta |
| `quest_s3_ep9_story03` | Back to the Forest | Aidan | 95 | 38 | não | 1–1 | S3EP9 | falta |
| `quest_s3_ep9_strong_free_battle` | Fort of Oblivion | Aidan | 95 | 38 | não | 1–4 | S3EP9 | falta |

- **Região no quadro do barco (`QuestSet`):** 38 = "Aidan" (Lv. 95 - 100). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep9_breeder_free_battle_equal`, `quest_s3_ep9_glodarmor_free_battle_equal`, `quest_s3_ep9_greed_free_battle_equal`, `quest_s3_ep9_guardian_free_battle_equal`, `quest_s3_ep9_icebound_free_battle_equal`, `quest_s3_ep9_magic_free_battle_equal`, `quest_s3_ep9_rupacitus_equal`, `quest_s3_ep9_strong_free_battle_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep9_breeder_free_battle` | 655300 | `kill npc_goblin wild_breeder` | 1 | principal | 2000000 | 0 | — |
| `quest_s3_ep9_breeder_free_battle` | 655301 | `kill npc_goblin wild.* javelin` | 3 | bônus | 0 | 0 | — |
| `quest_s3_ep9_breeder_free_battle` | 655302 | `get item magic_powder` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep9_glodarmor_free_battle` | 655500 | `kill npc_ogre deathfreeze_glodarmor` | 1 | principal | 2000000 | 0 | — |
| `quest_s3_ep9_glodarmor_free_battle` | 655501 | `get item iron_ore_lvl5` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep9_glodarmor_free_battle` | 655502 | `kill.+kick.*` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep9_greed_free_battle` | 655600 | `kill npc_goblin wild_greed` | 1 | principal | 2000000 | 0 | — |
| `quest_s3_ep9_greed_free_battle` | 655601 | `kill npc_goblin wild_greed.*(_normal_attack.*\|evy_magic_bolt_new.*\|ev…` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep9_greed_free_battle` | 655602 | `weakpoint_break npc_goblin wild_greed` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep9_guardian_free_battle` | 655200 | `kill npc_ogre deathfreeze_guardian` | 1 | principal | 2000000 | 0 | — |
| `quest_s3_ep9_guardian_free_battle` | 655201 | `get item iron_ore_lvl5` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep9_guardian_free_battle` | 655202 | `player_dead` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep9_icebound_free_battle` | 655400 | `kill npc_ogre deathfreeze_icebound` | 1 | principal | 2000000 | 0 | — |
| `quest_s3_ep9_icebound_free_battle` | 655401 | `kill npc_ogre deathfreeze_icebound.*(_strong_.*\|_charge_magic.*)` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep9_icebound_free_battle` | 655402 | `kill npc_deathfreeze.*(_normal_attack.*\|evy_magic_bolt_new.*\|evy_magi…` | 7 | bônus | 0 | 0 | — |
| `quest_s3_ep9_magic_free_battle` | 655100 | `kill npc_goblin wild_magic` | 1 | principal | 2000000 | 0 | — |
| `quest_s3_ep9_magic_free_battle` | 655101 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep9_magic_free_battle` | 655102 | `kill.+kick.*` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep9_rupacitus` | 652300 | `kill npc_rupacitus general` | 1 | principal | 2400000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep9_rupacitus` | 652301 | `weakpoint_break npc_rupacitus general` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep9_rupacitus` | 652302 | `rupacitus_out_of_water_success` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep9_story01` | 655700 | `kill npc_creta ice_ep9` | 1 | principal | 0 | 0 | — |
| `quest_s3_ep9_story02` | 655800 | `kill npc_creta ice_ep9` | 1 | principal | 0 | 0 | — |
| `quest_s3_ep9_story03` | 655900 | `kill npc_creta ice_ep9` | 1 | principal | 0 | 0 | — |
| `quest_s3_ep9_strong_free_battle` | 655000 | `kill npc_goblin wild_strong` | 1 | principal | 2000000 | 0 | — |
| `quest_s3_ep9_strong_free_battle` | 655001 | `kill npc_goblin wild_strong.*(_normal_attack.*\|evy_magic_bolt_new.*\|e…` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep9_strong_free_battle` | 655002 | `armorbroken` | 5 | bônus | 0 | 0 | — |

- `QuestDifficultyInfo`: 79 linhas no NA para 19 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_goblin` | `wild_breeder` | Trainer Ruffman | sim | classe sim, variação **não** | `models/monster/goblin4/goblin4_breeder.mdl` (falta) | nv 93, HP 1190000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_goblin` | `wild` | — | sim | classe sim, variação **não** | — | — | 0 |
| `npc_ogre` | `deathfreeze_glodarmor` | Guardian Rashanad | sim | classe sim, variação **não** | `models/monster/ogre3/ogre3_deathfreeze_glodarmor.mdl` (falta) | nv 93, HP 595000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_goblin` | `wild_greed` | Lubash the Usurper | sim | classe sim, variação **não** | `models/monster/goblin4/goblin4_greed.mdl` (falta) | nv 93, HP 595000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_ogre` | `deathfreeze_guardian` | Holy Warrior Amos | sim | classe sim, variação **não** | `models/monster/ogre3/ogre3_deathfreeze_guardian.mdl` (falta) | nv 93, HP 1190000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_ogre` | `deathfreeze_icebound` | Cold Shaban | sim | classe sim, variação **não** | `models/monster/ogre3/ogre3_deathfreeze_icebound.mdl` (falta) | nv 93, HP 1190000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_deathfreeze` | `*` | — | **não** (só no NA) | **não** | `models/monster/goblin/goblin_servant.mdl` (já no 1.69) | nv 90, HP 17850, ATK 16400, DEF 13000 (35 linhas) | 0 |
| `npc_goblin` | `wild_magic` | Quartermaster Ergash | sim | classe sim, variação **não** | `models/monster/goblin4/goblin4_magic.mdl` (falta) | nv 93, HP 595000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_rupacitus` | `general` | Rupacitus | **não** (só no NA) | **não** | `models/monster/rupacitus/rupacitus.mdl` (falta) | nv 95, HP 13000000, ATK 21100, DEF 20000 (4 linhas) | 0 |
| `npc_creta` | `ice_ep9` | Conall Ancient | sim | classe sim, variação **não** | `models/monster/creta/creta_ice.mdl` (falta) | nv 92, HP 142800, ATK 17600, DEF 15000 (1 linhas) | 0 |
| `npc_goblin` | `wild_strong` | Striker Antinoff | sim | classe sim, variação **não** | `models/monster/goblin4/goblin4_strong.mdl` (falta) | nv 93, HP 595000, ATK 18200, DEF 16000 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 61 arquivos `.txt`, 128 eventos `AE_*` distintos; 21 não existem em nenhum DLL do 1.69:
  - próprios do chefe (12): `AE_RUPACITUS_DISABLE_BLOCK_RAGE_MODE`, `AE_RUPACITUS_DUEL_HOLD_END`, `AE_RUPACITUS_ENABLE_BLOCK_RAGE_MODE`, `AE_RUPACITUS_PULLING_END`, `AE_RUPACITUS_PULLING_ON`, `AE_RUPACITUS_PULLING_TARGET_UNLOCK`, `AE_RUPACITUS_RESERVE_RAGE_MODE`, `AE_RUPACITUS_START_ENTER_WATER_GROUND`, `AE_RUPACITUS_START_ENTER_WATER_JUMP`, `AE_RUPACITUS_SWIM_CREATE_ANIMATING_AREA_ATTACK`, `AE_RUPACITUS_TELEPORT_TO_ENTER_GROUND_END`, `AE_RUPACITUS_TELEPORT_TO_RUSH_GROUND_END`;
  - genéricos do NA (9): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_GOBLIN_BOMB_CHECK`, `AE_GOBLIN_BOMB_TRIGGER`, `AE_HEROES_RANDOM_CHOOSE_PLAYER_ENEMY`, `AE_SCALE_BONE_ONCE`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`, `AE_WEAPON_PLAY_SEQUENCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `rupacitus` | 51 | ACT 13, AE 12, COND 10, SCHED 8, TASK 8 | 20 | `CNPC_Rupacitus`, `DT_NPC_Rupacitus` |

<details><summary>Símbolos de <code>rupacitus</code> (51)</summary>

`ACT_RUPACITUS_ENTER_WATER_GROUND_BEGIN` `ACT_RUPACITUS_ENTER_WATER_GROUND_END_LEFT` `ACT_RUPACITUS_ENTER_WATER_GROUND_END_RIGHT` `ACT_RUPACITUS_ENTER_WATER_LEFT` `ACT_RUPACITUS_ENTER_WATER_RIGHT` `ACT_RUPACITUS_ESCAPE_WATER_LANDING` `ACT_RUPACITUS_SWIMMING_HORIZONTAL` `ACT_RUPACITUS_SWIMMING_RUSH_GROUND` `ACT_RUPACITUS_SWIMMING_RUSH_GROUND_END_LEFT` `ACT_RUPACITUS_SWIMMING_RUSH_GROUND_END_RIGHT` `ACT_RUPACITUS_SWIMMING_TAIL_SWING_LEFT` `ACT_RUPACITUS_SWIMMING_TAIL_SWING_RIGHT` `ACT_RUPACITUS_SWIMMING_VERTICAL` `AE_RUPACITUS_DISABLE_BLOCK_RAGE_MODE` `AE_RUPACITUS_DUEL_HOLD_END` `AE_RUPACITUS_ENABLE_BLOCK_RAGE_MODE` `AE_RUPACITUS_PULLING_END` `AE_RUPACITUS_PULLING_ON` `AE_RUPACITUS_PULLING_TARGET_UNLOCK` `AE_RUPACITUS_RESERVE_RAGE_MODE` `AE_RUPACITUS_START_ENTER_WATER_GROUND` `AE_RUPACITUS_SWIM_CREATE_ANIMATING_AREA_ATTACK` `AE_RUPACITUS_TELEPORT_TO_ENTER_GROUND_END` `AE_RUPACITUS_TELEPORT_TO_GROUND_CENTER` `AE_RUPACITUS_TELEPORT_TO_RUSH_GROUND_END` `COND_RUPACITUS_ENABLE_BLOCK_RAGE_MODE` `COND_RUPACITUS_ENTER_WATER_GROUND` `COND_RUPACITUS_ESCAPE_WATER` `COND_RUPACITUS_MOVE_TO_ENTER_WATER_JUMP_POINT` `COND_RUPACITUS_OFF_SWIM_MODE` `COND_RUPACITUS_RESERVE_RAGE_MODE` `COND_RUPACITUS_SNATCH_SUCCESS` `COND_RUPACITUS_SWIMMING_READY` `COND_RUPACITUS_SWIMMING_ZONE_AREA_ATTACK` `COND_RUPACITUS_SWIMMING_ZONE_PROJECTILE` `SCHED_RUPACITUS_ENTER_WATER_GROUND` `SCHED_RUPACITUS_ESCAPE_WATER` `SCHED_RUPACITUS_MOVE_TO_ENTER_WATER_JUMP_POINT` `SCHED_RUPACITUS_OFF_SWIM_MODE` `SCHED_RUPACITUS_SNATCH_SUCCESS` `SCHED_RUPACITUS_SWIMMING_READY` `SCHED_RUPACITUS_SWIMMING_ZONE_AREA_ATTACK` `SCHED_RUPACITUS_SWIMMING_ZONE_PROJECTILE` `TASK_RUPACITUS_ACTION` `TASK_RUPACITUS_ENTER_WATER_GROUND_BEGIN` `TASK_RUPACITUS_ENTER_WATER_GROUND_END` `TASK_RUPACITUS_ENTER_WATER_JUMP` `TASK_RUPACITUS_FACING_CENTER` `TASK_RUPACITUS_JUMP_POINT_FACING` `TASK_RUPACITUS_MOVE_TO_JUMP_POINT` `TASK_RUPACITUS_OFF_SWIM_MODE`

</details>

- ConVars de `rupacitus`: `cc_rupacitus_blackhole_angle`, `cc_rupacitus_pulling_debug`, `ent_rupacitus_pulling`, `rupacitus_attack_absorb`, `rupacitus_attack_absorb_success`, `rupacitus_blackhole_delay`, `rupacitus_bubble_pop`, `rupacitus_bubble_prison`, `rupacitus_debug`, `rupacitus_debug_ai_group_name`, `rupacitus_debug_enter_water_cardinalpoint`, `rupacitus_debug_enter_water_direction`, `rupacitus_debug_enter_water_is_once`, `rupacitus_debug_facing_number`, `rupacitus_debug_snatch_free_move`, `rupacitus_low_health`, `rupacitus_minigame_judge_success`, `rupacitus_out_of_water_success`, `rupacitus_show_swim_info`, `rupacitus_show_vectors`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_26a` | principal | 21.6 | falta | 919 | 16 | 3 |
| `3_26a_1` | principal | 18.2 | falta | 558 | 14 | 2 |
| `3_26b` | principal | 17.3 | falta | 465 | 20 | 2 |
| `3_26c` | principal | 24.9 | falta | 521 | 15 | 2 |
| `3_26d` | principal | 15.0 | falta | 457 | 12 | 2 |
| `3_26e` | principal | 35.2 | falta | 487 | 36 | 2 |
| `3_26f` | principal | 15.0 | falta | 414 | 12 | 2 |
| `3_26g_01` | principal | 28.6 | falta | 764 | 33 | 2 |
| `3_26g_02` | principal | 21.3 | falta | 702 | 29 | 2 |
| `3_26g_03` | principal | 23.6 | falta | 714 | 34 | 2 |
| `3_26g_04` | principal | 18.6 | falta | 835 | 25 | 2 |
| `3_26h` | principal | 20.8 | falta | 388 | 11 | 2 |
| `3_26i` | principal | 7.4 | falta | 212 | 17 | 2 |
| `3_26j` | principal | 13.5 | falta | 402 | 12 | 2 |
| `3_26k` | principal | 26.7 | falta | 1094 | 30 | 2 |
| `3_26l` | principal | 29.3 | falta | 482 | 19 | 2 |
| `3_26l_ds` | principal | 29.2 | falta | 481 | 16 | 2 |
| `3_26l_ending` | principal | 29.3 | falta | 489 | 23 | 0 |
| `start_2024_medusa` | evento/cutscene | 12.4 | falta | 392 | 33 | 0 |
| `w03` | cita `rupacitus` | 38.3 | falta | 553 | 49 | 3 |

- `3_26a`: pontos de spawn `spawn_room01`, `spawn_room01_top_a`, `spawn_room01_top_b`, `spawn_room01_top_c`, `spawn_room02`, `spawn_room02_top`, `spawn_way01_a`, `spawn_way01_b`, `spawn_way01_c`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_start`, `trig_start_story`, `trigger_npc_talk`, `up_trig_1`.
- `3_26a_1`: pontos de spawn `spawn_room01`, `spawn_room02`, `spawn_room02_top01`, `spawn_room02_top02`, `spawn_room03`, `spawn_room03_a`, `spawn_room03_b`, `spawn_way01`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`, `trig_start_story`, `trigger_npc_talk`.
- `3_26b`: pontos de spawn `spawn_boss`, `spawn_room01`, `spawn_room01_a`, `spawn_room01_b`, `spawn_room02`, `spawn_room02_a`, `spawn_room03`, `spawn_room03_a`, `spawn_room03_b`, `spawn_room03_c` e mais 2; gatilhos `round_countdown_trigger`, `trig_equalquest`, `trig_last_gate`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_5`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3` e mais 5.
- `3_26c`: pontos de spawn `spawn_room01`, `spawn_room01_a`, `spawn_room01_b`, `spawn_room02`, `spawn_room03`, `spawn_room03_a`, `spawn_room03_b`, `spawn_room04`, `spawn_room04_a`; gatilhos `r3_trigger_upstair`, `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_room1_bridge`.
- `3_26d`: pontos de spawn `spawn_room01`, `spawn_room01_a`, `spawn_room01_b`, `spawn_room02`, `spawn_room02_a`, `spawn_room02_b`, `spawn_room02_c`, `spawn_room02_d`, `spawn_room02_e`, `spawn_room02_top01` e mais 7; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`.
- `3_26e`: pontos de spawn `spawn_boss`, `spawn_room01_a`, `spawn_room01_b`, `spawn_room02`, `spawn_room03`, `spawn_room03_a`, `spawn_room03_b`, `spawn_room03_c`, `spawn_room03_d`, `spawn_way01` e mais 11; gatilhos `round_countdown_trigger`, `trig_arcana_shooter_05`, `trig_battle_subweapon`, `trig_boss`, `trig_equalquest`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2` e mais 14.
- `3_26f`: pontos de spawn `spawn_room01`, `spawn_room02`, `spawn_room02_a`, `spawn_room02_b`, `spawn_room02_c`, `spawn_room02_e`, `spawn_room02_top`, `spawn_room02_top_a`, `spawn_room02_top_b`, `spawn_room03` e mais 6; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`.
- `3_26g_01`: pontos de spawn `spawn_boss`, `spawn_room01`, `spawn_room01_top_a`, `spawn_room01_top_b`, `spawn_room02`, `spawn_room02_a`, `spawn_room02_b`, `spawn_room02_c`, `spawn_room02_d`, `spawn_room02_e` e mais 6; gatilhos `spawn_boss`, `trig_equalquest`, `trig_equalquest_2`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_4`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3` e mais 10.
- `3_26g_02`: pontos de spawn `spawn_boss`, `spawn_room01`, `spawn_room01_top_a`, `spawn_room01_top_b`, `spawn_room02`, `spawn_room02_a`, `spawn_room02_b`, `spawn_room02_c`, `spawn_way01`, `spawn_way02` e mais 2; gatilhos `spawn_boss`, `trig_equalquest`, `trig_equalquest_2`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`, `trig_lock_equal` e mais 9.
- `3_26g_03`: pontos de spawn `spawn_boss`, `spawn_room01`, `spawn_room01_top_a`, `spawn_room01_top_b`, `spawn_room01_top_c`, `spawn_room01_top_d`, `spawn_room01_top_e`, `spawn_room01_top_f`, `spawn_room02`, `spawn_room02_a` e mais 9; gatilhos `spawn_boss`, `trig_equalquest`, `trig_equalquest_2`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_8`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3` e mais 11.
- `3_26g_04`: pontos de spawn `spawn_boss`, `spawn_room01`, `spawn_room02`, `spawn_room02_a`, `spawn_room02_b`, `spawn_room03`, `spawn_room03_a`, `spawn_room03_b`, `spawn_room03_c`, `spawn_way01` e mais 7; gatilhos `spawn_boss`, `trig_equalquest`, `trig_equalquest_2`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`, `trig_lock_break_equal` e mais 8.
- `3_26h`: pontos de spawn `spawn_room01`, `spawn_room01_a`, `spawn_room01_b`, `spawn_room01_c`, `spawn_room01_top`, `spawn_room02`, `spawn_room02_top_a`, `spawn_room02_top_b`, `spawn_room02_top_c`, `spawn_room03` e mais 7; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`.
- `3_26i`: pontos de spawn `spawn_room01`, `spawn_room01_top_a`, `spawn_room01_top_b`, `spawn_room01_top_c`, `spawn_room01_top_d`, `spawn_room01_top_e`, `spawn_room01_top_f`, `spawn_room01_top_g`, `spawn_room01_top_h`, `spawn_room02` e mais 3; gatilhos `round_countdown_trigger`, `trig_00`, `trig_01`, `trig_02`, `trig_03`, `trig_04`, `trig_05`, `trig_ele_start`, `trig_ele_stop`, `trig_minimap_3_26i_a` e mais 1.
- `3_26j`: pontos de spawn `spawn_room01`, `spawn_room01_a`, `spawn_room02`, `spawn_room02_a`, `spawn_room02_c`, `spawn_room02_d`, `spawn_room02_e`, `spawn_room02_f`, `spawn_room03_a`, `spawn_room03_b` e mais 11; gatilhos `round_countdown_trigger`, `trig_areaportal01`, `trig_areaportal02`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trigger_upstair1`.
- `3_26k`: pontos de spawn `spawn_boss`, `spawn_room01`, `spawn_room01_a`, `spawn_room01_b01`, `spawn_room01_b02`, `spawn_room01_b03`, `spawn_room01_b04`, `spawn_room01_top_a01`, `spawn_room01_top_a02`, `spawn_room01_top_a03` e mais 18; gatilhos `trig_boss`, `trig_equal`, `trig_equalquest`, `trig_greed_start`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3` e mais 13.
- `3_26l`: pontos de spawn `boss_spawn`, `spawnpoint_rupacitus`; gatilhos `trig_boss`, `trig_equal`, `trig_equalquest`, `trig_raid_teleport_assist`, `trig_rupacitus_start`, `trig_start`, `trig_teleport_01`, `trig_teleport_1`, `trig_teleport_2`, `trig_teleport_3` e mais 4.
- `3_26l_ds`: pontos de spawn `boss_spawn`, `spawnpoint_rupacitus`; gatilhos `trig_boss`, `trig_raid_teleport_assist`, `trig_rupacitus_start`, `trig_start`, `trig_telepathy_tutorial`, `trig_teleport_1`, `trig_teleport_2`, `trig_teleport_3`, `trig_teleport_4`, `trigger_skip_cutscene` e mais 1.
- `3_26l_ending`: pontos de spawn `boss_spawn`, `spawnpoint_actor_cichol_real`, `spawnpoint_rupacitus`; gatilhos `trig_boss`, `trig_freeze`, `trig_rupacitus_start`, `trig_show_feather`, `trig_show_feather_pc`, `trig_start`, `trig_start_story`, `trig_start_story_teleport`, `trig_teleport_1`, `trig_teleport_2` e mais 7.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/creta` | 80 | 52 | 66.2 | — | — |
| `materials/models/monster/goblin4` | 77 | 77 | 39.7 | — | — |
| `materials/models/monster/rupacitus` | 21 | 21 | 24.5 | — | — |
| `models/monster/goblin4` | 79 | 79 | 18.2 | — | — |
| `materials/models/monster/ogre3` | 29 | 29 | 16.8 | — | — |
| `sound/monster/rupacitus` | 27 | 27 | 14.6 | — | — |
| `models/monster/ogre3` | 40 | 40 | 12.1 | — | — |
| `models/monster/rupacitus` | 20 | 20 | 10.9 | — | — |
| `models/monster/creta` | 58 | 29 | 9.0 | — | — |
| `sound/monster/ogre3` | 16 | 16 | 6.1 | — | — |
| `sound/cutscene/s3_ch3_ep1_rupacitus` | 1 | 1 | 5.3 | — | — |
| `models/armor/standalone` | 16 | 16 | 2.2 | — | — |
| `materials/models/armor/standalone` | 11 | 11 | 1.7 | — | — |
| `scaleform/target_monster` | 4 | 4 | 0.3 | — | — |
| `effects/monster/ogre3` | 44 | 44 | 0.2 | — | — |
| `effects/monster/s3_rupacitus` | 53 | 53 | 0.2 | — | — |
| `effects/monster/goblin4` | 38 | 38 | 0.2 | — | — |
| `materials/vgui/pattern` | 2 | 2 | 0.1 | — | — |
| `effects/monster/goblin` | 45 | 17 | 0.1 | — | — |
| `scaleform/item_icon` | 4 | 4 | 0.0 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |
| `models/weapon/_subweapon` | 5 | 5 | 0.0 | — | — |
| `csf` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `rupacitus` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 68 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 15 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 5 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 54 | mesclar no arquivo do 1.69 |
| `scripts/monster_bone_flinch.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/npc_flyer.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_flyer_action.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 233 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 111 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 34 | arquivo novo |
| `scripts/sequencial_motion.txt` | 1 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 7 itens em `ItemClassInfo` do NA com `_rupacitus` no nome: CASHITEM 2, HELM 2, AVATAR_HELM 1, AVATAR_PACKAGE 1, PATTERN 1.
- Já presentes no laboratório: 0.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | all | 2 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`randomitem_pattern_etc_rupacitus (CASHITEM)`, `randomitem_pattern_etc_rupacitus_cntw (CASHITEM)`, `pattern_etc_rupacitus (PATTERN)`.

- Roupas de avatar: 2 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep9_rupacitus` (23 itens): `spellbook_material_fomorbook_s3ep7`, `combine_wpart2_lv95_5_1`, `combine_wpart3_lv95_5_1`, `combine_wpart4_lv95_5_1`, `combine_wpart5_lv95_5_1`, `combine_apart2_lv95_5_1`, `combine_apart3_lv95_5_1`, `enchant_scroll[PREFIX:remember]`, `enchant_scroll[PREFIX:repeatsay]`, `enchant_scroll[PREFIX:time]`, `enchant_scroll[PREFIX:injustice]`, `enchant_scroll[PREFIX:justice]`, `enchant_scroll[SUFFIX:expedition]`, `enchant_scroll[SUFFIX:echo]`, `enchant_scroll[SUFFIX:stigma]`, `enchant_scroll[SUFFIX:judgment]`, `enchant_scroll[SUFFIX:convict]`, `enchant_scroll[PREFIX:fresh]`, `enchant_scroll[PREFIX:undead]`, `enchant_scroll[PREFIX:underseal]`, `enchant_scroll[PREFIX:delicate]`, `enchant_scroll[SUFFIX:truth]`, `randomitem_heromode_box`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 755 | **não** | **não** |
| `EqualQuestDifficulty` | 296 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 133 | **não** | **não** |
| `QuestDifficultyInfo` | 79 | sim | sim |
| `QuestGoalInfo` | 38 | sim | sim |
| `SelectPackageRecipe` | 24 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 24 | **não** | **não** |
| `QuestInfo` | 20 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 19 | **não** | **não** |
| `QuestCommonInfo` | 19 | **não** | **não** |
| `MirageTowerMonsterInfo_Client` | 18 | **não** | **não** |
| `ChainBattleInfo` | 14 | **não** | **não** |
| `StoryGoalInfo` | 13 | sim | sim |
| `StoryTagDisplayInfo` | 13 | **não** | **não** |
| `GiantRaidLimitInfo` | 12 | **não** | **não** |
| `QuickQuestInfo` | 11 | **não** | **não** |
| `StorySkipInfo` | 11 | **não** | **não** |
| `ItemClassInfo` | 9 | sim | sim |
| `RandomItemV2Recipe_Client` | 9 | **não** | **não** |
| `EqualQuestInfo` | 8 | sim | sim |
| `StatusEffectGroupInfo` | 7 | sim | sim |
| `MonsterInfo` | 6 | sim | sim |
| `TitleGoalInfo` | 6 | sim | sim |
| `TitleInfo` | 6 | sim | sim |
| `EquipItemInfo` | 5 | sim | sim |
| `ChangeItemInfo` | 4 | **não** | **não** |
| `DressPointInfo` | 4 | **não** | **não** |
| `ShopInfo` | 4 | sim | sim |
| `CouponShopItemInfo` | 3 | sim | sim |
| `RandomItemV2_Client` | 3 | **não** | **não** |
| `ItemClassRarityInfo` | 2 | **não** | **não** |
| `AttendanceRaceReward` | 1 | **não** | **não** |
| `AttendanceReward` | 1 | sim | sim |
| `BingoReward` | 1 | sim | sim |
| `CustomizeDefaultInfo` | 1 | sim | sim |
| `DyeableParts` | 1 | sim | sim |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `PatternInfo` | 1 | sim | sim |
| `PatternInfoV2` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `SynthesisItemClass` | 1 | sim | sim |
| `SynthesisPackage` | 1 | sim | sim |
| `PlayableMonsterInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep9_breeder_free_battle` | **nenhuma** |
| `quest_s3_ep9_glodarmor_free_battle` | **nenhuma** |
| `quest_s3_ep9_greed_free_battle` | **nenhuma** |
| `quest_s3_ep9_guardian_free_battle` | **nenhuma** |
| `quest_s3_ep9_icebound_free_battle` | **nenhuma** |
| `quest_s3_ep9_magic_free_battle` | **nenhuma** |
| `quest_s3_ep9_rupacitus` | **nenhuma** |
| `quest_s3_ep9_story01` | **nenhuma** |
| `quest_s3_ep9_story02` | **nenhuma** |
| `quest_s3_ep9_story03` | **nenhuma** |
| `quest_s3_ep9_strong_free_battle` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 122 chaves em `heroes_text_english.txt` do NA com o conteúdo; 122 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.
- História `S3E09`: 12 linhas de história, 556 chaves de texto. IDs: `S3E09_M01_FAVOR`, `S3E09_M01_INTRO`, `S3E09_M02_CAPTIVE`, `S3E09_M03_MIST`, `S3E09_M04_STRUGGLE`, `S3E09_M05_CAUSE`, `S3E09_M06_SHELTER`, `S3E09_M07_GUIDE`, `S3E09_M08_COLLIDE`, `S3E09_M09_OBLIVION`, `S3E09_M10_END`, `S3E09_M11_EPILOGUE`.
  O roteiro (fases da história, condições, recompensas) é do servidor e precisa ser reescrito a partir desses textos.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep9-rupacitus`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_deathfreeze` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.

## 12. O que foi preparado (24/12/2026)

Conteúdo `s3-ep9-rupacitus` (a raid, as 7 batalhas livres e as 3 da história); nada foi jogado no cliente. Roteiro: N95-10a a N95-10k.

- **Do NA:** fases, objetivos, EXP, quem pede cada uma, atributos dos 25 monstros (HP pela proporção do Lugh, 0,42), títulos 421224–421228, 421233 e 421236–421244, o efeito `rupacitus_bubble_prison` com o tipo `bubble_prison`, o lança-bomba `javelin_bomb`, a escama `rupacitus_etc`, e as falas da história. Dos mapas: pontos de nascimento, travas, pontes, elevador, ganchos, câmeras, cenas de abertura e os gatilhos das conversas.
- **Qual mapa é de qual batalha:** só quatro têm prova no próprio mapa: `3_26k` (cena do Lubash), `3_26e` (estátua de Cichol, de que falam as duas conversas do Ergash), `3_26g_02` (sombras de Cichol e da Morrighan, conversa do Ruffman) e `3_26l` (Rupacitus). O resto é reconstrução:

| Batalha | Mapas | Setores | História |
|---|---|---|---|
| `strong` (Antinoff) | `3_26a` → `3_26b` | 19011, 19012 | 19019 |
| `magic` (Ergash) | `3_26h` → `3_26e` | 19021, 19022 | 19029 (`M03`), 19028 (`M08`) |
| `icebound` (Shaban) | `3_26c` → `3_26g_01` | 19031, 19032 | 19039 |
| `breeder` (Ruffman) | `3_26d` → `3_26g_02` | 19041, 19042 | 19049 |
| `guardian` (Amos) | `3_26f` → `3_26g_03` | 19051, 19052 | 19059 |
| `glodarmor` (Rashanad) | `3_26j` → `3_26g_04` | 19061, 19062 | 19069 (`M07`), 19068 (`M11`), no `3_26b` |
| `greed` (Lubash) | `3_26i` → `3_26k` | 19071, 19072 | 19079 |
| `rupacitus` | `3_26l` | 19100 | 19109, no `3_26l_ending` |
| `story01` | `3_26a` | 60911 | 60919 |
| `story02` | `3_26a_1` | 60921 | 60929 |
| `story03` | `3_26a` → `3_26a_1` | 60931, 60932 | 60939 |

- **Outras reconstruções:** quais monstros há em cada sala e quantos; pesos de drop (raid: a lista da Arcana, que é a do NA (`underseal` e `truth` vieram em 25/12) sem a caixa do modo herói, mais a escama, que o NA não lista entre os itens da fase; chefes e comuns: as listas de Donegal); raid para 8 e fases reveladas no quadro; quando o elevador do `3_26i` anda; em que fala cada gatilho toca; no trecho de câmera de lado do `3_26g_01`, onde não se ataca, os três pontos do mapa junto às alavancas (`spawn_way02_a` a `_c`) ficam vazios, porque o NA não diz o que nasce ali; a lua da última cena (`npc_background/s3ep9_moon1` e `moon2`: a imagem é do NA, mas nenhum roteiro dele diz onde entra).
- **Região 38 (Aidan):** como Jardin, acrescentada ao filme do quadro, abaixo de Berbhe e Jardin, com o desenho de Donegal.
- **História:** as 12 linhas de `S3E09` e as três primeiras de `SuicideSquad_lv2`, porque só elas dão `quest_s3_ep9_story03`. A quarta (`M04_Reincarnation`) pede a raid do Balor e fica fora.
- **Onde a história começa:** depois de `S3E08_EX_M04_BehindStage`, e não de `S3E08_M08_Heretics`. O NA não publica o que abre `S3E09_M01_Intro`, mas as falas dela contam a volta de Jardin e o encontro com a Ceara, que acontecem em `S3E08_EX_M02` a `M04`.
- **Equipamento:** o NA não tem. `ItemClassInfo` só traz a escama, o chapéu de evento (e o avatar dele), a estampa e caixas de evento; `RecipeMaterialInfo`, as tabelas de Combine Craft e `SetInfo` não têm linha do Rupacitus nem do EP9.
- **Nativo:** classe `npc_rupacitus` (HK15) e as faltas que o conteúdo achou (HK16): a bolha que prende, o lança-bomba e o `ammo_javelin_change_*` do mapa, `AE_GOBLIN_BOMB_CHECK`/`TRIGGER`, o projétil `generic_linked_bomb`, `AE_HEROES_RANDOM_CHOOSE_PLAYER_ENEMY`, o nome `npc_mimic` e `angle_fix_move_cam_start`/`end`. Os roteiros e os setores já os chamam. As 86 classes de entidade dos 18 mapas existem nas DLLs do laboratório.
- **Fora:** `_equal` (Ein Lacher), Ancient Rupacitus (`3_26l_ds`: o mapa vai junto, a fase não), chapéu, estampa e caixas de evento.
