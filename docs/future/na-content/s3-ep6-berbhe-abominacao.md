# S3 EP6 — Berbhe (cidade e cais), centro de Berbhe e a Abominação

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 90.
- **Fases do NA neste conteúdo:** 9 (mais 5 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_habitant`, `npc_morbus`.
- **Mapas novos (BSP):** 17 (619.7 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 779 (220.7 MiB).

**Região nova:** `QuestSet` 35, "Downtown Berbhe" (o texto do 1.69 já tem a chave 35, em coreano). É aqui que o NA introduz a cidade de **Berbhe**
(`t04.bsp`) e o cais próprio (`lobby_multiplayer_berbe.bsp`, bloco `berbe` de `scripts/lobby_data.txt`). O `client.dll` 1.69 não tem nenhuma
string `berbe` (o NA tem `EnterBerbeFromColhen`, `EnterBerbeFromRochest`, `cc_enter_berbe_from_colhen`): **a cidade exige código de cliente novo**.
Sem a cidade, as fases podem ser oferecidas no quadro de Rocheste/Colhen (o quadro lista por `QuestSet`), que é o caminho recomendado para o primeiro corte.
A raid é `quest_s3_ep6_habitant` (Abominação), classe nativa `CNPC_Habitant`.

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep6_captain_free_battle` | World of Pain | Downtown Berbhe | 90 | 35 | não | 1–4 | S3EP6 | falta |
| `quest_s3_ep6_cook_free_battle` | The Devil's Cook | Downtown Berbhe | 90 | 35 | não | 1–4 | S3EP6 | falta |
| `quest_s3_ep6_doctor_free_battle` | The Operating Room | Downtown Berbhe | 90 | 35 | não | 1–4 | S3EP6 | falta |
| `quest_s3_ep6_furymace_free_battle` | Shattered Will | Downtown Berbhe | 90 | 35 | não | 1–4 | S3EP6 | falta |
| `quest_s3_ep6_habitant` | Denizen of the Deep | Downtown Berbhe | 90 | 35 | não | 1–4 | S4EP1&&S3EP6_X1 / !S4EP1&&S3EP6_X1 | falta |
| `quest_s3_ep6_rock_free_battle` | Deep Corruption | Downtown Berbhe | 90 | 35 | não | 1–4 | S3EP6 | falta |
| `quest_s3_ep6_sixeye_free_battle` | A Moment's Notice | Downtown Berbhe | 90 | 35 | não | 1–4 | S3EP6 | falta |
| `quest_s3_ep6_spearman_free_battle` | Burning Vice | Downtown Berbhe | 90 | 35 | não | 1–4 | S3EP6 | falta |
| `quest_s3_ep6_special_forces_free_battle` | Rescue Mission | Downtown Berbhe | 90 | 35 | não | 1–4 | S3EP6 | falta |

- **Região no quadro do barco (`QuestSet`):** 35 = "Downtown Berbhe" (Lv. 90 - 95). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep6_captain_free_battle_equal`, `quest_s3_ep6_cook_free_battle_equal`, `quest_s3_ep6_doctor_free_battle_equal`, `quest_s3_ep6_sixeye_free_battle_equal`, `quest_s3_ep6_special_forces_free_battle_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep6_captain_free_battle` | 647200 | `kill npc_goblin captain` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep6_captain_free_battle` | 647201 | `kill npc_goblin captain .*(_normal_attack.*\|evy_magic_bolt_new.*\|evy_…` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep6_captain_free_battle` | 647202 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep6_cook_free_battle` | 647300 | `kill npc_kobold cook` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep6_cook_free_battle` | 647301 | `kill npc_kobold cook .*(_strong_.*\|_charge_magic.*)` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep6_cook_free_battle` | 647302 | `kill.+kick.*` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep6_doctor_free_battle` | 647500 | `kill npc_kobold doctor` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep6_doctor_free_battle` | 647501 | `kill npc_kobold.* javelin` | 3 | bônus | 0 | 0 | — |
| `quest_s3_ep6_doctor_free_battle` | 647502 | `get item iron_ore_lvl5` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep6_furymace_free_battle` | 647900 | `kill npc_ogre infectee_furymace` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep6_furymace_free_battle` | 647901 | `kill npc_ogre infectee_furymace.*kick.*` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep6_furymace_free_battle` | 647902 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep6_habitant` | 648000 | `kill npc_habitant general` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep6_habitant` | 648001 | `weakpoint_break npc_habitant general` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep6_habitant` | 648002 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep6_rock_free_battle` | 647700 | `kill npc_morbus rock` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep6_rock_free_battle` | 647701 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep6_rock_free_battle` | 647702 | `kill.+kick.*` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep6_sixeye_free_battle` | 647800 | `kill npc_ogre sixeye` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep6_sixeye_free_battle` | 647801 | `kill npc_ogre sixeye .*(_normal_attack.*\|evy_magic_bolt_new.*\|evy_mag…` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep6_sixeye_free_battle` | 647802 | `kill.+kick.*` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep6_spearman_free_battle` | 647400 | `kill npc_goblin infectee_spearman` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep6_spearman_free_battle` | 647401 | `kill npc_goblin.* javelin` | 3 | bônus | 0 | 0 | — |
| `quest_s3_ep6_spearman_free_battle` | 647402 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep6_special_forces_free_battle` | 647600 | `kill npc_goblin special_forces` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep6_special_forces_free_battle` | 647601 | `kill npc_goblin special_forces.*kick.*` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep6_special_forces_free_battle` | 647602 | `get item iron_ore_lvl5` | 1 | bônus | 0 | 0 | — |

- `QuestDifficultyInfo`: 78 linhas no NA para 14 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_goblin` | `captain` | Judge Jamiroff | sim | classe sim, variação **não** | `models/monster/goblin3/goblin3_captain.mdl` (falta) | nv 83, HP 512000, ATK 15000, DEF 11600 (2 linhas) | 0 |
| `npc_kobold` | `cook` | Orlaith | sim | classe sim, variação **não** | `models/monster/kobold3/kobold3_cook.mdl` (falta) | nv 83, HP 485000, ATK 15000, DEF 11600 (2 linhas) | 0 |
| `npc_kobold` | `doctor` | Odhran the Maniac | sim | classe sim, variação **não** | `models/monster/kobold3/kobold3_doctor.mdl` (falta) | nv 83, HP 485000, ATK 15000, DEF 11600 (2 linhas) | 0 |
| `npc_kobold` | `javelin` | — | sim | classe sim, variação **não** | — | — | 0 |
| `npc_ogre` | `infectee_furymace` | Lorgrach | sim | classe sim, variação **não** | `models/monster/ogre2/ogre2_infectee_furymace.mdl` (falta) | nv 83, HP 1149333, ATK 18000, DEF 11600 (2 linhas) | 0 |
| `npc_habitant` | `general` | Abomination | **não** (só no NA) | **não** | `models/monster/habitant/habitant.mdl` (falta) | nv 90, HP 577000, ATK 17400, DEF 13000 (2 linhas) | 0 |
| `npc_morbus` | `rock` | Mad Morbus | **não** (só no NA) | classe sim, variação **não** | `models/monster/morbus/morbus_rock.mdl` (falta) | nv 83, HP 1024000, ATK 18000, DEF 11600 (1 linhas) | 0 |
| `npc_ogre` | `sixeye` | Hexad | sim | classe sim, variação **não** | `models/monster/ogre2/ogre2_sixeye.mdl` (falta) | nv 83, HP 512000, ATK 15000, DEF 11600 (2 linhas) | 0 |
| `npc_goblin` | `infectee_spearman` | Hagan | sim | classe sim, variação **não** | `models/monster/goblin3/goblin3_infectee_spearman.mdl` (falta) | nv 83, HP 512000, ATK 15000, DEF 11600 (1 linhas) | 0 |
| `npc_goblin` | `javelin` | — | sim | classe sim, variação **não** | — | — | 0 |
| `npc_goblin` | `special_forces` | Captain Baethan | sim | classe sim, variação **não** | `models/monster/goblin3/goblin3_special_forces.mdl` (falta) | nv 83, HP 512000, ATK 15000, DEF 11600 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 66 arquivos `.txt`, 119 eventos `AE_*` distintos; 21 não existem em nenhum DLL do 1.69:
  - próprios do chefe (9): `AE_HABITANT_CLIMB_MODE`, `AE_HABITANT_CLIMB_POSITION_TELEPORT`, `AE_HABITANT_HANG_FACTOR`, `AE_HABITANT_INTERRUPT_ATTACK`, `AE_HABITANT_KEYINPUT_COUNT`, `AE_HABITANT_MINIGAME_END`, `AE_HABITANT_MINIGAME_INPUT_DISABLE`, `AE_HABITANT_MINIGAME_START`, `AE_HABITANT_SET_ATTACK_HEIGHT`;
  - genéricos do NA (12): `AE_ADD_ACCUM_STATUS_EFFECT`, `AE_CL_TEXTURE_TRANSITION`, `AE_COCOONGAUGE_ADD_ACTIVE_LINE`, `AE_COCOONGAUGE_DAMAGE_PERCENT`, `AE_HEROES_CLEAR_TARGETS`, `AE_IGNORE_STUCK_SOLVE_VELOCITY`, `AE_NPC_CHANGE_WEAPON_SKIN`, `AE_NPC_ROPE_TARGET_STATE`, `AE_OGRE_ABSORB_DAMAGE_EXPLOSION`, `AE_OGRE_SET_ABSORB_DAMAGE`, `AE_SCALE_BONE_ONCE`, `AE_WEAPON_PLAY_SEQUENCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `habitant` | 40 | ACT 8, AE 9, COND 6, SCHED 6, TASK 11 | 17 | `CNPC_Habitant`, `DT_NPC_HABITANT` |

<details><summary>Símbolos de <code>habitant</code> (40)</summary>

`ACT_HABITANT_ATTACK_LEFT` `ACT_HABITANT_ATTACK_NORMAL_B` `ACT_HABITANT_ATTACK_RIGHT` `ACT_HABITANT_CLIMB_DURING` `ACT_HABITANT_CLIMB_FAIL` `ACT_HABITANT_CLIMB_SUCCESS` `ACT_HABITANT_TRACE_ATTACK_2` `ACT_HABITANT_TRACE_ATTACK_PROJECTILE` `AE_HABITANT_CLIMB_MODE` `AE_HABITANT_CLIMB_POSITION_TELEPORT` `AE_HABITANT_HANG_FACTOR` `AE_HABITANT_INTERRUPT_ATTACK` `AE_HABITANT_KEYINPUT_COUNT` `AE_HABITANT_MINIGAME_END` `AE_HABITANT_MINIGAME_INPUT_DISABLE` `AE_HABITANT_MINIGAME_START` `AE_HABITANT_SET_ATTACK_HEIGHT` `COND_HABITANT_APPROCH_ATTACK` `COND_HABITANT_CLIMB_MODE` `COND_HABITANT_COCOON_CHANGE` `COND_HABITANT_INTERRUPT_ATTACK` `COND_HABITANT_PROJECTILE_ATTACK` `COND_HABITANT_ROUTE_BLOCKED_ATTACK` `SCHED_HABITANT_APPROCH_ATTACK` `SCHED_HABITANT_CLIMB_MODE` `SCHED_HABITANT_COCOON_CHANGE` `SCHED_HABITANT_INTERRUPT_ATTACK` `SCHED_HABITANT_PROJECTILE_ATTACK` `SCHED_HABITANT_ROUTE_BLOCKED_ATTACK` `TASK_HABITANT_CLIMB_BEGIN` `TASK_HABITANT_CLIMB_DURING` `TASK_HABITANT_CLIMB_END` `TASK_HABITANT_CLIMB_MOVE_POSITION` `TASK_HABITANT_COCOON_CHANGE` `TASK_HABITANT_FACING` `TASK_HABITANT_HEIGHT_ATTACK` `TASK_HABITANT_PROJECTILE_ATTACK` `TASK_HABITANT_ROUTE_BLOCKED_ATTACK` `TASK_HABITANT_SET_APPROCH_POSITION` `TASK_HABITANT_SET_INTERRUPT`

</details>

- ConVars de `habitant`: `cc_habitant_minigame_end`, `cc_habitant_minigame_start`, `cl_habitant_cam_off`, `habitant_battle_prepare`, `habitant_climb_begin`, `habitant_climb_during`, `habitant_climb_start`, `habitant_cocoon_break`, `habitant_key_input`, `habitant_process_teleport`, `habitant_rope_bell`, `habitant_rope_hang`, `habitant_rope_motion_load`, `habitant_rope_move`, `revive_invincible_habitant_raid`, `title_habitant_rope_bell`, `title_habitant_rope_move`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_20a` | principal | 35.0 | falta | 439 | 23 | 2 |
| `3_20b` | principal | 17.0 | falta | 498 | 18 | 2 |
| `3_20c` | principal | 15.4 | falta | 709 | 21 | 2 |
| `3_20d` | principal | 31.3 | falta | 575 | 18 | 2 |
| `3_20e` | principal | 55.3 | falta | 1018 | 29 | 2 |
| `3_20f` | principal | 47.1 | falta | 1016 | 40 | 2 |
| `3_20g` | principal | 45.2 | falta | 1031 | 44 | 2 |
| `3_20h` | principal | 17.2 | falta | 399 | 16 | 2 |
| `3_20i` | principal | 15.1 | falta | 499 | 17 | 2 |
| `3_20j` | principal | 31.3 | falta | 645 | 29 | 2 |
| `3_20k` | principal | 58.5 | falta | 1047 | 37 | 2 |
| `3_21` | principal | 51.6 | falta | 473 | 23 | 2 |
| `t04` | principal | 42.2 | falta | 1027 | 34 | 3 |
| `t04_halloween` | principal | 42.2 | falta | 1001 | 31 | 3 |
| `t04_winter` | principal | 42.1 | falta | 1026 | 33 | 3 |
| `lobby_multiplayer_berbe` | principal | 36.6 | falta | 531 | 8 | 0 |
| `lobby_multiplayer_berbe_hall` | principal | 36.5 | falta | 495 | 7 | 0 |

- `3_20a`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room1_m5`, `spawn_point_room1_m6`, `spawn_point_room1_m7`, `spawn_point_room1_m8`, `spawn_point_room2_m1`, `spawn_point_room2_m2` e mais 17; gatilhos `round_countdown_trigger`, `trig_bat1`, `trig_bat2`, `trig_door_1`, `trig_door_2`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap_a`, `trig_minimap_b`, `trig_room_1` e mais 8.
- `3_20b`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m10`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room1_m5`, `spawn_point_room1_m6`, `spawn_point_room1_m7`, `spawn_point_room1_m8`, `spawn_point_room1_m9` e mais 12; gatilhos `round_countdown_trigger`, `trig_door_close1`, `trig_lock_1`, `trig_lock_break_1`, `trig_room_1`, `trig_room_1_1`, `trig_room_1_2`, `trig_room_2`, `trig_room_2_1`, `trig_room_3` e mais 3.
- `3_20c`: pontos de spawn `spawn_point_boss`, `spawn_point_room1_M1`, `spawn_point_room1_M2`, `spawn_point_room1_M3`, `spawn_point_room1_M4`, `spawn_point_room2_M1`, `spawn_point_room2_M2`, `spawn_point_room2_M3`, `spawn_point_room2_M4`, `spawn_point_room2_M5` e mais 13; gatilhos `round_countdown_trigger`, `trig_equalquest`, `trig_equalquest_boss`, `trig_lock`, `trig_lock_break`, `trig_room_1`, `trig_room_1_1`, `trig_room_2`, `trig_room_2_1`, `trig_room_3` e mais 5.
- `3_20d`: pontos de spawn `spawn_point_room1_D1`, `spawn_point_room1_D2`, `spawn_point_room1_D3`, `spawn_point_room1_D4`, `spawn_point_room1_D5`, `spawn_point_room1_D6`, `spawn_point_room1_D7`, `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3` e mais 12; gatilhos `round_countdown_trigger`, `trig_battle_subweapon`, `trig_move_room4_1`, `trig_move_room4_2`, `trig_room1_bridge`, `trig_room_1`, `trig_room_2`, `trig_room_2_1`, `trig_room_3`, `trig_room_3_1` e mais 6.
- `3_20e`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room1_m5`, `spawn_point_room1_m6`, `spawn_point_room1_m7`, `spawn_point_room1_m8`, `spawn_point_room1_m9`, `spawn_point_room2_m1` e mais 12; gatilhos `round_countdown_trigger_end1`, `round_countdown_trigger_end2`, `round_countdown_trigger_end3`, `trig_door2`, `trig_door3`, `trig_door4`, `trig_random1_freeze`, `trig_random2_freeze`, `trig_random3_freeze`, `trig_room1_door1` e mais 5.
- `3_20f`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room1_m5`, `spawn_point_room1_m6`, `spawn_point_room1_m7`, `spawn_point_room1_m8`, `spawn_point_room2_m1`, `spawn_point_room2_m2` e mais 21; gatilhos `round_countdown_trigger`, `trig_random1_freeze`, `trig_random2_freeze`, `trig_random3_freeze`, `trig_room1_door1`, `trig_room1_random`, `trig_room2_freeze`, `trig_room5_door1`, `trig_room_1`, `trig_room_2` e mais 5.
- `3_20g`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room1_m5`, `spawn_point_room1_m6`, `spawn_point_room1_m7`, `spawn_point_room1_m8`, `spawn_point_room2_m1`, `spawn_point_room2_m2` e mais 21; gatilhos `round_countdown_trigger`, `trig_equalquest`, `trig_equalquest_boss`, `trig_equalquest_sub`, `trig_lock`, `trig_random1_freeze`, `trig_random2_freeze`, `trig_random3_freeze`, `trig_room1_door1`, `trig_room1_random` e mais 10.
- `3_20h`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m10`, `spawn_point_room1_m11`, `spawn_point_room1_m12`, `spawn_point_room1_m13`, `spawn_point_room1_m14`, `spawn_point_room1_m15`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4` e mais 11; gatilhos `round_countdown_trigger`, `trig_door_1`, `trig_minimap_b`, `trig_room_1`, `trig_room_1_1`, `trig_room_2`, `trig_room_3`, `trig_room_4`, `trigger_wall_stair`.
- `3_20i`: pontos de spawn `spawn_point_boss`, `spawn_point_room1_M1`, `spawn_point_room1_M2`, `spawn_point_room1_M3`, `spawn_point_room1_M5`, `spawn_point_room1_M6`, `spawn_point_room1_M7`, `spawn_point_room1_M8`, `spawn_point_room1_M9`, `spawn_point_room2_M1` e mais 3; gatilhos `round_countdown_trigger`, `trig_box_random`, `trig_lock`, `trig_lock_break`, `trig_room2_door1`, `trig_room2_door2`, `trig_room_1`, `trig_room_2`, `trig_start_story`, `trig_teleport` e mais 4.
- `3_20j`: pontos de spawn `spawn_point_boss`, `spawn_point_room1_M1`, `spawn_point_room1_M2`, `spawn_point_room1_M3`, `spawn_point_room1_M4`, `spawn_point_room2_M1`, `spawn_point_room2_M2`, `spawn_point_room3_M1`, `spawn_point_room3_M2`, `spawn_point_room3_M3` e mais 8; gatilhos `round_countdown_trigger`, `trig_equalquest`, `trig_equalquest_2`, `trig_lock`, `trig_lock_2`, `trig_lock_8`, `trig_lock_break`, `trig_lock_break_2`, `trig_room1_door1`, `trig_room2_door1` e mais 14.
- `3_20k`: pontos de spawn `spawn_point_room1_M1`, `spawn_point_room1_M2`, `spawn_point_room1_M3`, `spawn_point_room1_M4`, `spawn_point_room1_M5`, `spawn_point_room1_M6`, `spawn_point_room1_M7`, `spawn_point_room1_M8`, `spawn_point_room1_M9`, `spawn_point_room2_m1` e mais 10; gatilhos `trig_boss`, `trig_boss2`, `trig_bridge_boss`, `trig_door_room1`, `trig_equalquest`, `trig_equalquest_2`, `trig_jump_start`, `trig_lock`, `trig_lock_break`, `trig_motion_load` e mais 15.
- `3_21`: pontos de spawn `boss_spawn`, `spawnpoint_actor_habitant`; gatilhos `boss_cocoon_break_01`, `boss_cocoon_break_02`, `boss_cocoon_break_03`, `boss_cocoon_break_04`, `trig_assist_freeze`, `trig_boss`, `trig_cam_bell`, `trig_fall_bell`, `trig_habitant_start`, `trig_stage` e mais 11.
- `t04`: pontos de spawn —; gatilhos `trig_SuicideSquad`, `trig_bgm_inn_off`, `trig_inn`, `trig_s3ep10_bgm_off`, `trig_s3ep10_bgm_on`, `trig_totown`, `trigger_berbe_cutscene_intro`, `trigger_changestate_square`, `trigger_changestate_wharf`, `trigger_fadeout` e mais 14.
- `t04_halloween`: pontos de spawn —; gatilhos `trig_SuicideSquad`, `trig_inn`, `trig_s3ep10_bgm_off`, `trig_s3ep10_bgm_on`, `trig_totown`, `trigger_berbe_cutscene_intro`, `trigger_changestate_square`, `trigger_changestate_wharf`, `trigger_fadeout`, `trigger_fadeout_inn` e mais 11.
- `t04_winter`: pontos de spawn —; gatilhos `trig_SuicideSquad`, `trig_inn`, `trig_s3ep10_bgm_off`, `trig_s3ep10_bgm_on`, `trig_totown`, `trigger_berbe_cutscene_intro`, `trigger_changestate_square`, `trigger_changestate_wharf`, `trigger_fadeout`, `trigger_fadeout_inn` e mais 13.
- `lobby_multiplayer_berbe`: pontos de spawn —; gatilhos `trigger_fireworks`, `trigger_intro_in`, `trigger_intro_out`, `trigger_mailbox4`, `trigger_minishop`.
- `lobby_multiplayer_berbe_hall`: pontos de spawn —; gatilhos `trigger_intro_in`, `trigger_intro_out`, `trigger_mailbox4`, `trigger_minishop`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/ogre2` | 45 | 45 | 22.2 | — | — |
| `models/monster/kobold3` | 65 | 65 | 16.6 | — | — |
| `materials/models/monster/habitant` | 12 | 12 | 15.3 | — | — |
| `models/monster/morbus` | 129 | 55 | 15.1 | — | — |
| `models/monster/ogre2` | 33 | 33 | 15.0 | 3 | — |
| `materials/models/monster/morbus` | 106 | 36 | 14.8 | — | — |
| `materials/models/weapon/hasta` | 8 | 8 | 14.7 | — | 2 |
| `models/monster/habitant` | 21 | 21 | 11.2 | — | — |
| `sound/cutscene/s3_ch2_ep2_habitant` | 21 | 21 | 10.7 | — | — |
| `materials/models/monster/goblin3` | 9 | 9 | 8.0 | — | — |
| `models/monster/goblin3` | 40 | 40 | 7.3 | 1 | — |
| `sound/monster/habitant` | 24 | 24 | 5.9 | — | — |
| `materials/models/weapon/orientalblade` | 4 | 4 | 4.0 | — | 1 |
| `materials/models/weapon/heavycannon` | 4 | 4 | 2.8 | — | 1 |
| `models/weapon/orientalblade` | 8 | 8 | 2.7 | 2 | — |
| `materials/models/weapon/swordspear` | 3 | 3 | 2.7 | — | — |
| `materials/models/weapon/katamadhar` | 3 | 3 | 2.7 | — | — |
| `materials/models/weapon/lance` | 3 | 3 | 2.7 | — | — |
| `models/weapon/soulblade` | 4 | 4 | 2.6 | 1 | — |
| `models/weapon/lance` | 4 | 4 | 2.2 | 1 | — |
| `materials/models/weapon/blute` | 6 | 6 | 2.2 | — | — |
| `materials/models/weapon/battleaxe` | 3 | 3 | 2.0 | — | — |
| `models/weapon/pike` | 4 | 4 | 1.7 | 1 | — |
| `materials/models/weapon/manarevolver` | 3 | 3 | 1.7 | — | — |
| `materials/models/weapon/soulblade` | 3 | 3 | 1.7 | — | — |
| `models/weapon/dualblade` | 4 | 4 | 1.6 | — | — |
| `materials/models/weapon/whip` | 12 | 12 | 1.4 | — | — |
| `materials/models/weapon/pike` | 4 | 4 | 1.3 | — | 1 |
| `models/weapon/dualspear` | 4 | 4 | 1.1 | — | — |
| `models/weapon/manarevolver` | 4 | 4 | 1.1 | — | — |
| `models/weapon/swordspear` | 4 | 4 | 1.1 | 1 | — |
| `models/weapon/crossgun` | 4 | 4 | 1.1 | — | — |
| `models/weapon/rapier` | 4 | 4 | 1.1 | 1 | — |
| `models/weapon/dualsword` | 4 | 4 | 1.0 | — | — |
| `models/weapon/whip` | 4 | 4 | 1.0 | — | — |
| `materials/models/weapon/dualknife` | 3 | 3 | 1.0 | — | — |
| `models/weapon/battleaxe` | 4 | 4 | 0.9 | — | — |
| `models/weapon/battleglaive` | 4 | 4 | 0.9 | — | — |
| `models/weapon/pillar` | 5 | 5 | 0.9 | — | — |
| `models/weapon/heavycannon` | 4 | 4 | 0.8 | 1 | — |
| `models/weapon/draker` | 4 | 4 | 0.8 | — | — |
| `models/weapon/bow` | 4 | 4 | 0.7 | — | — |
| `models/weapon/grandtarge` | 4 | 4 | 0.7 | 1 | — |
| `models/weapon/greatsword` | 4 | 4 | 0.7 | — | — |
| `materials/models/weapon/orbis` | 4 | 4 | 0.7 | — | 1 |

_Mais 36 pastas menores omitidas (270 arquivos)._

- A lista é por nome (palavras `habitant`, `berbe` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 58 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 38 | mesclar no arquivo do 1.69 |
| `scripts/grandtarges.txt` | 1 | arquivo novo |
| `scripts/npc_variations.txt` | 144 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 39 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 49 | arquivo novo |
| `scripts/weapon_arc.txt` | 2 | arquivo novo |
| `scripts/weapon_battleaxe.txt` | 2 | arquivo novo |
| `scripts/weapon_blute.txt` | 2 | arquivo novo |
| `scripts/weapon_claymore.txt` | 2 | arquivo novo |
| `scripts/weapon_crest.txt` | 2 | arquivo novo |
| `scripts/weapon_draker.txt` | 2 | arquivo novo |
| `scripts/weapon_dualknife.txt` | 2 | arquivo novo |
| `scripts/weapon_hasta.txt` | 2 | arquivo novo |
| `scripts/weapon_heavycannon.txt` | 2 | arquivo novo |
| `scripts/weapon_katamadhar.txt` | 2 | arquivo novo |
| `scripts/weapon_lance.txt` | 2 | arquivo novo |
| `scripts/weapon_manarevolver.txt` | 2 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/weapon_orbis.txt` | 2 | arquivo novo |
| `scripts/weapon_orientalblade.txt` | 2 | arquivo novo |
| `scripts/weapon_orientalblade_big.txt` | 2 | arquivo novo |
| `scripts/weapon_pike.txt` | 2 | arquivo novo |
| `scripts/weapon_rapier.txt` | 2 | arquivo novo |
| `scripts/weapon_soulblade.txt` | 2 | arquivo novo |
| `scripts/weapon_swordspear.txt` | 2 | arquivo novo |
| `scripts/weapon_teide.txt` | 2 | arquivo novo |
| `scripts/weapon_whip.txt` | 2 | arquivo novo |
| `scripts/wide_area_attack.txt` | 2 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 188 itens em `ItemClassInfo` do NA com `_habitant` no nome: COMBINE_PART 87, WEAPON 36, RAREITEM 35, BURNITEM 4, CASHITEM 3, AVATAR_BOOTS 2, AVATAR_GLOVES 2, AVATAR_HELM 2, AVATAR_PACKAGE 2, AVATAR_PANTS 2, AVATAR_TUNIC 2, RECIPESCROLL 2, BOOTS 1, GLOVES 1, GRANDTARGE 1, HELM 1, LARGESHIELD 1, PANTS 1, PATTERN 1, SHIELD 1, TUNIC 1.
- Já presentes no laboratório: 1.

### Armas das classes que o laboratório suporta

| Item | Nome (NA) | `EquipClass` | Classe (NA) | Nível | ATK | MATK | `CostumeType` | Modelo (`scripts/weapon_<tipo>.txt` do NA) | Item já no laboratório |
|---|---|---|---|---|---|---|---|---|---|
| `largeshield_habitant` | Abomination Large Shield | LARGESHIELD | fiona | 90 | 0 | 0 | 72 | — | não |
| `smallshield_habitant` | Abomination Small Shield | SHIELD | fiona | 90 | 0 | 0 | 73 | — | não |
| `bastardsword_habitant` | Abomination Bastard Sword | BASTARDSWORD | delia | 90 | 11800 | 11800 | 44 | `models/weapon/bastardsword/bastardsword_s3_ep6.mdl` (falta) | não |
| `battleglaive_habitant` | Abomination Glaive | BATTLEGLAIVE | lynn | 90 | 11800 | 11800 | 10005 | `models/weapon/battleglaive/battleglaive_s3_ep6.mdl` (falta) | não |
| `blaster_habitant` | Abomination Cestus | BLASTER | kalok | 90 | 11800 | 11800 | 20007 | `models/weapon/blaster/blaster_s3_ep6.mdl` (falta) | não |
| `bow_habitant` | Abomination Bow | BOW | kay | 90 | 11800 | 11800 | 10008 | `models/weapon/bow/bow_s3_ep6.mdl` (falta) | não |
| `crossgun_habitant` | Abomination Cross Gun | CROSSGUN | kay | 90 | 11800 | 11800 | 20007 | `models/weapon/crossgun/crossgun_s3_ep6.mdl` (falta) | não |
| `draker_habitant` | Abomination Dragonspine | DRAKER | miri | 90 | 11800 | 11800 | 27 | `models/weapon/draker/draker_habitant.mdl` (falta) | sim |
| `dualblade_habitant` | Abomination Twin Chainblades | DUALBLADE | vella | 90 | 11800 | 11800 | 20007 | `models/weapon/dualblade/dualblade_s3_ep6.mdl` (falta) | não |
| `dualspear_habitant` | Abomination Twin Spears | DUALSPEAR | lethita | 90 | 11800 | 11800 | 20006 | `models/weapon/dualspear/dualspear_s3_ep6.mdl` (falta) | não |
| `dualsword_habitant` | Abomination Twin Swords | DUALSWORD | dualsword | 90 | 11800 | 11800 | 10007 | `models/weapon/dualsword/dualsword_s3_ep6.mdl` (falta) | não |
| `greatsword_habitant` | Abomination Greatsword | GREATSWORD | hurk | 90 | 11800 | 11800 | 10010 | `models/weapon/greatsword/greatsword_s3_ep6.mdl` (falta) | não |
| `longblade_habitant` | Abomination Spellsword | LONGBLADE | arisha | 90 | 11800 | 11800 | 10042 | `models/weapon/longblade/longblade_s3_ep6.mdl` (falta) | não |
| `longhammer_habitant` | Abomination Long Hammer | HAMMER | fiona | 90 | 11800 | 11800 | 20007 | `models/weapon/hammer/hammer_s3_ep6.mdl` (falta) | não |
| `longsword_habitant` | Abomination Longsword | LONGSWORD | fiona | 90 | 11800 | 11800 | 10007 | `models/weapon/longsword/longsword_s3_ep6.mdl` (falta) | não |
| `phantomdagger_habitant` | Abomination Phantom Dagger | PHANTOMDAGGER | hagie | 90 | 11800 | 11800 | 10044 | `models/weapon/phantomdagger/phantomdagger_s3_ep6.mdl` (falta) | não |
| `pillar_habitant` | Abomination Battle Pillar | PILLAR | kalok | 90 | 11800 | 11800 | 10006 | `models/weapon/pillar/pillar_s3_ep6.mdl` (falta) | não |
| `scythe_habitant` | Abomination Scythe | SCYTHE | evy | 90 | 11800 | 11800 | 20006 | `models/weapon/scythe/scythe_s3_ep6.mdl` (falta) | não |
| `staff_habitant` | Abomination Staff | STAFF | evy | 90 | 11800 | 11800 | 10007 | `models/weapon/staff/staff_s3_ep6.mdl` (falta) | não |

- O modelo de cada arma vem do bloco do `CostumeType` no script da arma; esse bloco também precisa ser mesclado no script do 1.69.

- Armas de tipos que o 1.69 não tem (19), só depois da classe ou da segunda arma: `arc_habitant (ARC)`, `battleaxe_habitant (BATTLEAXE)`, `blute_habitant (BLUTE)`, `claymore_habitant (CLAYMORE)`, `crest_habitant (CREST)`, `dualknife_habitant (DUALKNIFE)`, `hasta_habitant (HASTA)`, `heavycannon_habitant (HEAVYCANNON)`, `katamadhar_habitant (KATAMADHAR)`, `lance_habitant (LANCE)`, `manarevolver_habitant (MANAREVOLVER)`, `orbis_habitant (ORBIS)`, `orientalblade_habitant (ORIENTALBLADE)`, `pike_habitant (PIKE)`, `rapier_habitant (RAPIER)`, `soulblade_habitant (SOULBLADE)`, `swordspear_habitant (SWORDSPEAR)`, `teide_habitant (TEIDE)`, `whip_habitant (WHIP)`.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| PLATE_ARMOR | all | 5 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`etc_habitant_forewing (BURNITEM)`, `etc_habitant_saliva (BURNITEM)`, `etc_habitant_shackles (BURNITEM)`, `etc_habitant_tergite (BURNITEM)`, `randomitem_habitant_201701_zhtw (CASHITEM)`, `randomitem_pattern_etc_habitant (CASHITEM)`, `randomitem_pattern_etc_habitant_cntw (CASHITEM)`, `combine_apart1_foot_lv90_habitant (COMBINE_PART)`, `combine_apart1_foot_lv90_habitant_3_1 (COMBINE_PART)`, `combine_apart1_foot_lv90_habitant_4_1 (COMBINE_PART)`, `combine_apart1_foot_lv90_habitant_4_2 (COMBINE_PART)`, `combine_apart1_foot_lv90_habitant_4_3 (COMBINE_PART)`, `combine_apart1_foot_lv90_habitant_4_4 (COMBINE_PART)`, `combine_apart1_foot_lv90_habitant_4_5 (COMBINE_PART)`, `combine_apart1_foot_lv90_habitant_5_1 (COMBINE_PART)`, `combine_apart1_foot_lv90_habitant_tooltip (COMBINE_PART)`, `combine_apart1_hand_lv90_habitant (COMBINE_PART)`, `combine_apart1_hand_lv90_habitant_3_1 (COMBINE_PART)`, `combine_apart1_hand_lv90_habitant_4_1 (COMBINE_PART)`, `combine_apart1_hand_lv90_habitant_4_2 (COMBINE_PART)`, `combine_apart1_hand_lv90_habitant_4_3 (COMBINE_PART)`, `combine_apart1_hand_lv90_habitant_4_4 (COMBINE_PART)`, `combine_apart1_hand_lv90_habitant_4_5 (COMBINE_PART)`, `combine_apart1_hand_lv90_habitant_5_1 (COMBINE_PART)`, `combine_apart1_hand_lv90_habitant_tooltip (COMBINE_PART)`, `combine_apart1_head_lv90_habitant (COMBINE_PART)`, `combine_apart1_head_lv90_habitant_3_1 (COMBINE_PART)`, `combine_apart1_head_lv90_habitant_4_1 (COMBINE_PART)`, `combine_apart1_head_lv90_habitant_4_2 (COMBINE_PART)`, `combine_apart1_head_lv90_habitant_4_3 (COMBINE_PART)`, `combine_apart1_head_lv90_habitant_4_4 (COMBINE_PART)`, `combine_apart1_head_lv90_habitant_4_5 (COMBINE_PART)`, `combine_apart1_head_lv90_habitant_5_1 (COMBINE_PART)`, `combine_apart1_head_lv90_habitant_tooltip (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_3_1 (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_4_1 (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_4_2 (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_4_3 (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_4_4 (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_4_5 (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_5_1 (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_5_2 (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_5_3 (COMBINE_PART)`, `combine_apart1_lower_lv90_habitant_tooltip (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_3_1 (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_4_1 (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_4_2 (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_4_3 (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_4_4 (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_4_5 (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_5_1 (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_5_2 (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_5_3 (COMBINE_PART)`, `combine_apart1_upper_lv90_habitant_tooltip (COMBINE_PART)`, `combine_grandtarge_lv90_habitant (COMBINE_PART)`, `combine_grandtarge_lv90_habitant_3_1 (COMBINE_PART)`, `combine_grandtarge_lv90_habitant_4_1 (COMBINE_PART)`, `combine_grandtarge_lv90_habitant_4_2 (COMBINE_PART)` e mais 73.

- Roupas de avatar: 12 itens (cosmético; fora do primeiro corte).

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 728 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 330 | **não** | **não** |
| `RecipeMaterialInfo` | 288 | sim | sim |
| `ManufactureMaterialInfo` | 250 | sim | sim |
| `ReforgeMaterialInfo` | 227 | **não** | **não** |
| `ReforgeInfo` | 215 | **não** | **não** |
| `ItemClassInfo` | 198 | sim | sim |
| `EqualQuestDifficulty` | 185 | **não** | **não** |
| `TuningDecompositionRewardInfo` | 157 | **não** | **não** |
| `PartExtract` | 129 | **não** | **não** |
| `TuningDecompositionCostInfo` | 113 | **não** | **não** |
| `VariableStatClientInfo` | 99 | **não** | **não** |
| `EquipItemInfo` | 80 | sim | sim |
| `QuestDifficultyInfo` | 78 | sim | sim |
| `CombineCraftPartsInfo` | 69 | sim | sim |
| `CombineCraftInfo` | 65 | sim | sim |
| `ShopInfo` | 59 | sim | sim |
| `CraftShopInfo` | 46 | sim | sim |
| `ManufactureRecipeInfo` | 46 | sim | sim |
| `SelectPackageRecipe` | 43 | **não** | **não** |
| `CouponShopItemInfo` | 41 | sim | sim |
| `ItemTuningGroupInfo` | 41 | **não** | **não** |
| `SetItemInfo` | 41 | sim | sim |
| `DressPointInfo` | 40 | **não** | **não** |
| `VariableStatDisplayInfo` | 39 | **não** | **não** |
| `QuestGoalInfo` | 35 | sim | sim |
| `RandomItemV2_Client` | 31 | **não** | **não** |
| `CustomizeDefaultInfo` | 20 | sim | sim |
| `DyeableParts` | 20 | sim | sim |
| `SetEffectInfo` | 20 | sim | sim |
| `StoryGoalInfo` | 19 | sim | sim |
| `StoryTagDisplayInfo` | 17 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 16 | **não** | **não** |
| `QuestInfo` | 15 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 14 | **não** | **não** |
| `QuestCommonInfo` | 14 | **não** | **não** |
| `ItemClassRarityInfo` | 12 | **não** | **não** |
| `MirageTowerMonsterInfo_Client` | 12 | **não** | **não** |
| `InventoryAvatarInfo` | 10 | **não** | **não** |
| `QuickQuestInfo` | 9 | **não** | **não** |
| `ChainBattleInfo` | 9 | **não** | **não** |
| `DressPointTooltipInfo` | 8 | **não** | **não** |
| `StorySkipInfo` | 8 | **não** | **não** |
| `ItemClassOverrideInfo` | 5 | sim | sim |
| `TitleGoalInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `EqualQuestInfo` | 5 | sim | sim |
| `AllUserGoalInfo` | 4 | sim | sim |
| `MonsterInfo` | 3 | sim | sim |
| `CouponShopVersionInfo` | 2 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep6_captain_free_battle` | **nenhuma** |
| `quest_s3_ep6_cook_free_battle` | **nenhuma** |
| `quest_s3_ep6_doctor_free_battle` | **nenhuma** |
| `quest_s3_ep6_furymace_free_battle` | **nenhuma** |
| `quest_s3_ep6_habitant` | **nenhuma** |
| `quest_s3_ep6_rock_free_battle` | **nenhuma** |
| `quest_s3_ep6_sixeye_free_battle` | **nenhuma** |
| `quest_s3_ep6_spearman_free_battle` | **nenhuma** |
| `quest_s3_ep6_special_forces_free_battle` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 539 chaves em `heroes_text_english.txt` do NA com o conteúdo; 486 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.
- História `S3E06`: 19 linhas de história, 1082 chaves de texto. IDs: `S3E06_M01_INTRO`, `S3E06_M02_TEST`, `S3E06_M03_VANISH`, `S3E06_M04_TRUTH`, `S3E06_M05_DOUBT`, `S3E06_M06_LEAK`, `S3E06_M07_SILENCE`, `S3E06_M08_SPREAD`, `S3E06_M09_TRUST`, `S3E06_M10_WILL`, `S3E06_M11_END`, `S3E06_S01_W_EXPECTATION`, `S3E06_S02_CAITHLEAN_REQUEST`, `S3E06_S03_RESHAU_BELIEF`, `S3E06_S04_ROMU_REQUEST`, `S3E06_S05_REMU_DOLL`, `S3E06_S06_FURY_GONE`, `S3E06_S07_WANT_INN`, `S3E06_S08_HABITANT`.
  O roteiro (fases da história, condições, recompensas) é do servidor e precisa ser reescrito a partir desses textos.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep6-berbhe-abominacao`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_habitant` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.

## 12. A fenda de Berbhe: Peer into the Rift (N95-11, 24/12/2026)

Conteúdo `s3-ep6-fenda` e as histórias `SuicideSquad_M01_Invisible`, `M02_Pollution` e `M03_Friction`; nada foi jogado no cliente. Roteiro: N95-11a e N95-11b.

- **Do NA:** a fase `quest_suicidesquad_rock` (região 35, nível 80, só um jogador, 60 minutos, fadiga 100, `S3_common`), o objetivo 648100 (EXP 1.020.000, AP 20) e o chefe `npc_morbus rock` (`MonsterInfo` 905, já trazido com o EP6, HP 1.024.000 no NA e 430.252 depois da escala dos importados). O NA não tem banner para ela.
- **Ordem (`StoryLineSkipGroupInfo`, grupo 81, dado do NA):** `S3E06_M11_End` completa e abre `M01`; `M01` → `M02` → `M03`; a batalha é dada quando `M03` entra na fase `E`. O fim de `M03` abre a história principal seguinte, `S3EX01_M00_Interlude` (o texto de `M03` diz "Proceeding with the Main Stream", e o grupo 83 começa ali). Antes, o nosso `S3E06_M11_End` abria o interlúdio direto.
- **Para quem já passou do EP6:** a entrada no jogo abre `M01` (`CONTINUES`). No fim de `M03`, um interlúdio já aberto ou completo não muda.
- **Ligação com `SuicideSquad_lv2` (EP9):** não há condição entre as duas. A `lv1` fica entre o EP6 e o interlúdio; a `lv2`, depois de `S3E09_M11_Epilogue` (grupo 95, que segue para o EP10). Nas duas, a quarta história pede uma raid Redeemers: a da Neamhain na `lv1`, a do Balor na `lv2`.
- **Reconstrução:**

| Setor | Mapa | O que é |
|---|---|---|
| 16091 | `3_20e` | igual ao 16051 (batalha livre do mesmo chefe) |
| 16092 | `3_20g` | igual ao 16052, com o Rock no ponto `mboss` |
| 16099 | `3_20g` | a conversa do fim de `M03` (`Sequence` -1) |

  O NA diz que há mais de um setor (`EnterLastSector` 81016 dá entrada própria ao último), mas não quais. O `3_20g` tem `trig_start_story`, `teleport_story` e `trigger_npc_talk` na sala do chefe, o que combina com a cena; o `3_20e` é escolha nossa. Também são nossos os monstros de cada sala, os drops (lista 790, como nos chefes do EP6), quem fala as linhas sem nome da cena (Voice e Neamhain) e a escolha de duas respostas em `M01`, fase `E`.
- **A figura da praça (`BERBHE_SQUAD`, "Tuathal"):** o `t04` já traz o modelo, o gatilho (`enter_building berbe.squad`) e a placa, todos com `feature` `SuicideSquad`; a `Feature` entrou no `FeatureMatrix` com esse nome. O roteiro padrão usa as falas do NA. O botão "Story" é nosso (o NA só tem partida, loja e fim).
- **Fora, por depender do modo Redeemers:**
  - `SuicideSquad_M04_Pulldown` (fases `A` a `D`) e o título 421013: a fase `B` pede `quest_suicide_neamhain` (classes `npc_neamhain` e `npc_neit`, mapa `w_boss`; [redeemers-neamhain.md](redeemers-neamhain.md)). A fase `A` sozinha deixaria uma história que não se completa.
  - Em `M03`, fase `G`, as cinco falas sobre "Pulldown" (o aviso, "Proceed", "No"): fica só a que segue a história.
  - Na figura: "Redeemers Departure" e "Redeemers Shop". Na cidade: o ícone `berbe_squad` do mapa, que não existe nos filmes do 1.69.
  - As tabelas `SuicideSquad*Info`, a loja `SUICIDESQUAD_Shop`, as habilidades `ability_suicidesquad_*` e a invocação de personagens. A batalha e as três histórias não usam nada disso.
