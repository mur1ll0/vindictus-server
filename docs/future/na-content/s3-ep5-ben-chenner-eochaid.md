# S3 EP5 — cume de Ben Chenner: Eochaid e Morbus

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 90.
- **Fases do NA neste conteúdo:** 6.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_eochaid`, `npc_morbus`.
- **Mapas novos (BSP):** 1 (57.4 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 389 (75.7 MiB).

**Estado no 1.69:** conteúdo pela metade. O banco do servidor e do cliente já têm as 3 fases, os mapas `3_16`–`3_19`, os modelos e o bloco de
`npc_variations.txt`, mas a *feature* `S3EP5` está desligada (`ZH-TW-X-GM` = vazio) e o `server.dll` 1.69 não tem `CNPC_Eochaid` nem `CNPC_Morbus`.
É o conteúdo mais barato em arquivos e o primeiro teste do método de classe nativa nova para monstro. Pré-requisito natural do nível 95.

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep5_01` | Lochlann Plains Entrance | Lochlann Plains | 90 | 34 | não | 1–4 | S3EP5 | já existe |
| `quest_s3_ep5_02` | Abandoned Ruins | Lochlann Plains | 90 | 34 | não | 1–4 | S3EP5 | já existe |
| `quest_s3_ep5_03` | Facing the Inevitable | Lochlann Plains | 90 | 34 | não | 1–4 | S3EP5 | já existe |
| `quest_s3_ep5_04` | Under the Surface | Lochlann Plains | 90 | 34 | não | 1–4 | S4EP1&&S3EP5_X1 / !S4EP1&&S3EP5_X1 | já existe |
| `quest_s3_ep5_eochaid` | Agony and Despair | Lochlann Plains | 90 | 34 | não | 1–4 | S4EP1&&S3EP5_X1 / !S4EP1&&S3EP5_X1 | já existe |
| `quest_s3_ep5_morbus_free_battle` | Lochlann Plains | Lochlann Plains | 90 | 34 | não | 1–4 | S3EP5 | já existe |

- **Região no quadro do barco (`QuestSet`):** 34 = "Lochlann Plains" (Lv. 90 - 95). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep5_01` | 646800 | `kill npc_gnoll infected_elite` | 1 | principal | 1457600 | 0 | — |
| `quest_s3_ep5_02` | 646900 | `kill npc_morbus epidemia_uniq` | 1 | principal | 1457600 | 0 | — |
| `quest_s3_ep5_03` | 647000 | `kill npc_morbus pestis` | 1 | principal | 1457600 | 0 | — |
| `quest_s3_ep5_04` | 647100 | `kill npc_eochaid general` | 1 | principal | 1749100 | 0 | — |
| `quest_s3_ep5_eochaid` | 646700 | `kill npc_eochaid general` | 1 | principal | 1800000 | 0 | — |
| `quest_s3_ep5_eochaid` | 646701 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep5_eochaid` | 646702 | `weakpoint_break npc_eochaid general` | 3 | bônus | 0 | 0 | — |
| `quest_s3_ep5_morbus_free_battle` | 646600 | `kill npc_morbus pestis` | 1 | principal | 1416000 | 0 | — |
| `quest_s3_ep5_morbus_free_battle` | 646601 | `kill npc_morbus epidemia_uniq` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep5_morbus_free_battle` | 646603 | `kill npc_morbus epidemia_named` | 1 | bônus | 0 | 0 | — |

- `QuestDifficultyInfo`: 50 linhas no NA para 6 fases (dificuldades 1–99; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_gnoll` | `infected_elite` | Infected Elite Gnoll | sim | sim | `models/monster/gnoll/gnoll_infected_unique.mdl` (já no 1.69) | nv 83, HP 260000, ATK 15000, DEF 11600 (1 linhas) | 1 |
| `npc_morbus` | `epidemia_uniq` | Epidemius | **não** (só no NA) | sim | `models/monster/morbus/morbus_epidemia.mdl` (já no 1.69) | nv 83, HP 520000, ATK 18000, DEF 11600 (1 linhas) | 1 |
| `npc_morbus` | `pestis` | Pestis | **não** (só no NA) | sim | `models/monster/morbus/morbus_pestis.mdl` (já no 1.69) | nv 83, HP 970000, ATK 18000, DEF 11600 (2 linhas) | 2 |
| `npc_eochaid` | `general` | Infected Eochaid | **não** (só no NA) | sim | `models/monster/eochaid/eochaid.mdl` (já no 1.69) | nv 90, HP 1202000, ATK 19680, DEF 13000 (3 linhas) | 2 |
| `npc_morbus` | `epidemia_named` | Epidemius of Destruction | **não** (só no NA) | sim | `models/monster/morbus/morbus_epidemia_named.mdl` (já no 1.69) | nv 83, HP 260000, ATK 15000, DEF 11600 (1 linhas) | 1 |
| `npc_morbus` | `*` | — | **não** (só no NA) | classe sim, variação **não** | `models/monster/morbus/morbus.mdl` (já no 1.69) | nv 80, HP 9296, ATK 4000, DEF 4000 (33 linhas) | 9 |

- **Roteiros de animação** dos modelos novos: 32 arquivos `.txt`, 82 eventos `AE_*` distintos; 18 não existem em nenhum DLL do 1.69:
  - próprios do chefe (11): `AE_EOCHAID_DISMOUNTING`, `AE_EOCHAID_FORCE_AI_MODE`, `AE_EOCHAID_HANGING_MODE`, `AE_EOCHAID_HARD_ENV_BALISTA_ON`, `AE_EOCHAID_MOUNTING`, `AE_EOCHAID_NORMAL_ENV_BALISTA_OFF`, `AE_EOCHAID_NORMAL_ENV_BALISTA_ON`, `AE_EOCHAID_RANDOM_CHANGE_MODE`, `AE_EOCHAID_RIDING_CAM`, `AE_EOCHAID_SUBMODEL_CHANGE`, `AE_EOCHAID_THROW_AWAY_RIDERS`;
  - genéricos do NA (7): `AE_ADD_ACCUM_STATUS_EFFECT`, `AE_CL_TEXTURE_TRANSITION`, `AE_HEROES_CLEAR_TARGETS`, `AE_HOOKSHOT_IGNORE_SUPERARMOR`, `AE_SCALE_BONE_ONCE`, `AE_SET_LOSE_DAMAGE_AFTER_SEQUENCE`, `AE_WEAKPOINT_EVENT`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `eochaid` | 35 | ACT 7, AE 12, COND 1, SCHED 2, TASK 13 | 23 | `CNPC_Eochaid`, `DT_NPC_EOCHAID` |
| `morbus` | 0 | — | 7 | `CNPC_Morbus`, `DT_NPC_Morbus` |

<details><summary>Símbolos de <code>eochaid</code> (35)</summary>

`ACT_EOCHAID_CLIMB_ACTION` `ACT_EOCHAID_CLIMB_ATTACK` `ACT_EOCHAID_CLIMB_BEGIN` `ACT_EOCHAID_CLIMB_DURING` `ACT_EOCHAID_CLIMB_END` `ACT_EOCHAID_CLIMB_END_BEGIN` `ACT_EOCHAID_CLIMB_LAND` `AE_EOCHAID_DISMOUNTING` `AE_EOCHAID_DISMOUNT_ALL` `AE_EOCHAID_FORCE_AI_MODE` `AE_EOCHAID_HANGING_MODE` `AE_EOCHAID_HARD_ENV_BALISTA_ON` `AE_EOCHAID_MOUNTING` `AE_EOCHAID_NORMAL_ENV_BALISTA_OFF` `AE_EOCHAID_NORMAL_ENV_BALISTA_ON` `AE_EOCHAID_RANDOM_CHANGE_MODE` `AE_EOCHAID_RIDING_CAM` `AE_EOCHAID_SUBMODEL_CHANGE` `AE_EOCHAID_THROW_AWAY_RIDERS` `COND_EOCHAID_HANGING_MOVE` `SCHED_EOCHAID_CLIFF_HANGING` `SCHED_EOCHAID_WEAKPOINT_BREAK` `TASK_EOCHAID_CLIMB_ANGLE_VERIFY` `TASK_EOCHAID_CLIMB_ATTACK` `TASK_EOCHAID_CLIMB_BEGIN` `TASK_EOCHAID_CLIMB_DURING` `TASK_EOCHAID_CLIMB_END` `TASK_EOCHAID_CLIMB_END_BEGIN` `TASK_EOCHAID_CLIMB_LAND` `TASK_EOCHAID_HURRY_TO_JUMP_POINT` `TASK_EOCHAID_JUMP_POINT_FACING` `TASK_EOCHAID_SET_GOAL_TO_JUMP_POINT` `TASK_EOCHAID_WEAKPOINT_BREAK_BEGIN` `TASK_EOCHAID_WEAKPOINT_BREAK_DURING` `TASK_EOCHAID_WEAKPOINT_BREAK_END`

</details>

- ConVars de `eochaid`: `cc_debug_force_eochaid_competition_spawn`, `cc_env_ballista_manager_regist_in_eochaid`, `cc_env_ballista_manager_regist_in_eochaid_end`, `cc_eochaid_cliff_hanger_now`, `cc_eochaid_jump_pos`, `cc_eochaid_ride`, `cc_eochaid_start_cliff_hanger`, `cl_eochaid_cam_off`, `cl_eochaid_cam_on`, `eochaid`, `eochaid_attack_ground`, `eochaid_attack_tail_explosion`, `eochaid_attack_tail_snatch`, `eochaid_debug`, `eochaid_force_angle_verify`, `eochaid_normal`, `eochaid_sky_manager`, `eochaid_sky_manager_hard`, `eochaid_wave_ground`, `go_eochaid_go`, `no_eochaid_no`, `status_eochaid_invincible`, `title_eochaid_climb`.

- ConVars de `morbus`: `morbus_pestis_attack_prop_begin`, `morbus_pestis_attack_prop_melee`, `morbus_pestis_attack_prop_range`, `morbus_pestis_attack_snatch_begin`, `morbus_pestis_attack_snatch_during`, `morbus_pestis_attack_snatch_fail`, `morbus_pestis_attack_snatch_success`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_16` | principal | 21.4 | já existe | 679 | 28 | 2 |
| `3_17` | principal | 52.7 | já existe | 3217 | 258 | 0 |
| `3_18` | principal | 24.8 | já existe | 1384 | 68 | 2 |
| `3_19` | principal | 57.5 | já existe | 601 | 21 | 2 |
| `3_19_ex` | principal | 57.4 | falta | 568 | 14 | 2 |
| `3_26g_01` | cita `eochaid` | 28.6 | falta | 764 | 33 | 2 |
| `3_26g_03` | cita `eochaid` | 23.6 | falta | 714 | 34 | 2 |
| `3_26i` | cita `eochaid` | 7.4 | falta | 212 | 17 | 2 |
| `3_20a` | cita `morbus` | 35.0 | falta | 439 | 23 | 2 |
| `3_20b` | cita `morbus` | 17.0 | falta | 498 | 18 | 2 |
| `3_20c` | cita `morbus` | 15.4 | falta | 709 | 21 | 2 |
| `3_20d` | cita `morbus` | 31.3 | falta | 575 | 18 | 2 |
| `3_20e` | cita `morbus` | 55.3 | falta | 1018 | 29 | 2 |
| `3_20f` | cita `morbus` | 47.1 | falta | 1016 | 40 | 2 |
| `3_20g` | cita `morbus` | 45.2 | falta | 1031 | 44 | 2 |
| `3_20h` | cita `morbus` | 17.2 | falta | 399 | 16 | 2 |
| `3_20i` | cita `morbus` | 15.1 | falta | 499 | 17 | 2 |
| `3_20j` | cita `morbus` | 31.3 | falta | 645 | 29 | 2 |
| `3_20k` | cita `morbus` | 58.5 | falta | 1047 | 37 | 2 |
| `3_22a` | cita `morbus` | 15.3 | falta | 312 | 12 | 2 |
| `3_22b` | cita `morbus` | 19.8 | falta | 430 | 24 | 2 |
| `3_22c` | cita `morbus` | 61.8 | falta | 415 | 22 | 2 |
| `3_22c_return` | cita `morbus` | 61.8 | falta | 388 | 12 | 2 |
| `3_22e` | cita `morbus` | 35.0 | falta | 487 | 31 | 3 |
| `3_22e_night` | cita `morbus` | 35.0 | falta | 504 | 31 | 3 |
| `3_22g` | cita `morbus` | 9.4 | falta | 434 | 35 | 2 |
| `3_22g_night` | cita `morbus` | 9.4 | falta | 490 | 39 | 0 |
| `3_22h` | cita `morbus` | 27.6 | falta | 545 | 25 | 2 |
| `3_22h_mboss` | cita `morbus` | 32.1 | falta | 794 | 46 | 3 |

- `3_16`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room1_m5`, `spawn_point_room2_m1`, `spawn_point_room2_m2`, `spawn_point_room2_m3`, `spawn_point_room2_m4`, `spawn_point_room2_m5` e mais 17; gatilhos `round_countdown_trigger`, `trig_infection1`, `trig_infection2`, `trig_infection3`, `trig_infection4`, `trig_leaf_fly`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_4` e mais 15.
- `3_17`: pontos de spawn `spawn_point_room10_1`, `spawn_point_room10_10`, `spawn_point_room10_11`, `spawn_point_room10_12`, `spawn_point_room10_13`, `spawn_point_room10_14`, `spawn_point_room10_15`, `spawn_point_room10_2`, `spawn_point_room10_3`, `spawn_point_room10_4` e mais 122; gatilhos `round_countdown_trigger`, `rtrig_way1_2_break1`, `siegecar_body_trigger1`, `siegecar_body_trigger2`, `trig_bridge_random`, `trig_door01`, `trig_door02`, `trig_door03`, `trig_door04`, `trig_door05` e mais 199.
- `3_18`: pontos de spawn `boss_spawn`, `event_spawn_2017add`, `idot_spawn_fail`, `idot_spawn_success`, `spawn_point_room1_1`, `spawn_point_room1_2`, `spawn_point_room1_3`, `spawn_point_room1_4`, `spawn_point_room1_5`, `spawn_point_room1_6` e mais 82; gatilhos `trig_arrow02`, `trig_arrow03`, `trig_boss`, `trig_boss_env`, `trig_bubble`, `trig_crow01`, `trig_crow02`, `trig_crow03`, `trig_door_break01`, `trig_door_break02` e mais 51.
- `3_19`: pontos de spawn `boss_spawn`, `spawnpoint_actor_eochaid`, `spawnpoint_actor_eochaid_2`, `title_spawn`; gatilhos `trig_assist_freeze`, `trig_boss`, `trig_eochaid_hit`, `trig_eochaid_start`, `trig_mapout`, `trig_mapout_01`, `trig_mapout_02`, `trig_mapout_03`, `trig_occluder`, `trig_raid_teleport_assist` e mais 8.
- `3_19_ex`: pontos de spawn `boss_spawn`, `title_spawn`; gatilhos `trig_assist_freeze`, `trig_mapout_01`, `trig_mapout_02`, `trig_mapout_03`, `trig_raid_teleport_assist`, `trig_s3_ch2_ep1_eochaid_idle`, `trigger_boss2`, `trigger_cam_mode`, `trigger_givehook3`, `trigger_npc_talk` e mais 2.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/armor/eochaid` | 61 | 61 | 17.7 | — | — |
| `models/armor/eochaid` | 160 | 160 | 15.2 | — | — |
| `models/monster/morbus` | 129 | 55 | 15.1 | — | — |
| `materials/models/monster/morbus` | 106 | 36 | 14.8 | — | — |
| `models/monster/playable` | 16 | 16 | 10.2 | 4 | — |
| `models/objects/misc` | 5 | 5 | 1.9 | — | — |
| `sound/monster/morbus` | 46 | 3 | 0.5 | — | — |
| `scaleform/item_icon` | 21 | 11 | 0.1 | — | — |
| `materials/vgui/pattern` | 2 | 2 | 0.1 | — | — |
| `models/clip` | 27 | 27 | 0.0 | — | — |
| `effects/monster/s3_morbus` | 30 | 3 | 0.0 | — | — |
| `scripts/monster_actionstate` | 2 | 2 | 0.0 | — | — |
| `effects/monster/s3_eochaid` | 49 | 4 | 0.0 | — | — |
| `csf` | 3 | 3 | 0.0 | — | — |
| `scaleform/skill_icon` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `eochaid`, `morbus` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 151 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 9 | arquivo novo |
| `scripts/actionstate/common_state_ladder.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_ladder_arisha.txt` | 1 | arquivo novo |
| `scripts/actionstate/common_state_ladder_grimden.txt` | 1 | arquivo novo |
| `scripts/actionstate/common_state_ladder_hurk.txt` | 1 | arquivo novo |
| `scripts/actionstate/common_state_ladder_kay.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_ladder_lynn.txt` | 1 | arquivo novo |
| `scripts/animating_area_attack.txt` | 12 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 86 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 98 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 349 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 56 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 56 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 317 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 7 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 15 itens em `ItemClassInfo` do NA com `_eochaid` no nome: RAREITEM 5, BURNITEM 4, CASHITEM 3, SUBWEAPON 2, PATTERN 1.
- Já presentes no laboratório: 8.

### Materiais, receitas e outros

`etc_eochaid_claw (BURNITEM)`, `etc_eochaid_fang (BURNITEM)`, `etc_eochaid_mane (BURNITEM)`, `etc_eochaid_tail (BURNITEM)`, `randomitem_2016_eochaid_zhtw (CASHITEM)`, `randomitem_pattern_etc_eochaid (CASHITEM)`, `randomitem_pattern_etc_eochaid_cntw (CASHITEM)`, `pattern_etc_eochaid (PATTERN)`, `event_eochaid_essence (RAREITEM)`, `randomitem_eochaid_useu (RAREITEM)`, `randomitem_sealed_power_eochaid (RAREITEM)`, `sealed_power_eochaid (RAREITEM)`, `story_request_raid_eochaid (RAREITEM)`, `hookshot_eochaid (SUBWEAPON)`, `hookshot_eochaid_normal (SUBWEAPON)`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 449 | **não** | **não** |
| `ItemClassInfo` | 55 | sim | sim |
| `QuestDifficultyInfo` | 51 | sim | sim |
| `MonsterInfo` | 33 | sim | sim |
| `RandomItemV2Recipe_Client` | 28 | **não** | **não** |
| `ItemClassOverrideInfo` | 15 | sim | sim |
| `QuestGoalInfo` | 14 | sim | sim |
| `AllUserGoalInfo` | 10 | sim | sim |
| `SelectPackageRecipe` | 9 | **não** | **não** |
| `CouponShopItemInfo` | 8 | sim | sim |
| `QuestInfo` | 8 | sim | sim |
| `StoryLineSkipGroupInfo` | 8 | **não** | **não** |
| `StatusEffectGroupInfo` | 7 | sim | sim |
| `TitleGoalInfo` | 7 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 6 | **não** | **não** |
| `QuestCommonInfo` | 6 | **não** | **não** |
| `QuickQuestInfo` | 6 | **não** | **não** |
| `RandomItemV2_Client` | 5 | **não** | **não** |
| `StoryGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `ChainBattleInfo` | 4 | **não** | **não** |
| `StoryTagDisplayInfo` | 4 | **não** | **não** |
| `CouponShopVersionInfo` | 2 | sim | sim |
| `CraftShopInfo` | 2 | sim | sim |
| `EventTemplate` | 2 | **não** | sim |
| `ManufactureMaterialInfo` | 2 | sim | sim |
| `RecipeMaterialInfo` | 2 | sim | sim |
| `FeatureMatrix` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `PatternInfo` | 1 | sim | sim |
| `PatternInfoV2` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `ShopInfo` | 1 | sim | sim |
| `SkillInfo` | 1 | sim | sim |
| `StorySkipInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep5_01` | **nenhuma** |
| `quest_s3_ep5_02` | **nenhuma** |
| `quest_s3_ep5_03` | **nenhuma** |
| `quest_s3_ep5_04` | **nenhuma** |
| `quest_s3_ep5_eochaid` | **nenhuma** |
| `quest_s3_ep5_morbus_free_battle` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 115 chaves em `heroes_text_english.txt` do NA com o conteúdo; 26 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.
- História `S3E05`: 9 linhas de história, 276 chaves de texto. IDs: `S3E05_M01_INTRO`, `S3E05_M02_CHEAT`, `S3E05_M03_SEREUHA`, `S3E05_M04_FORSAKEN`, `S3E05_M05_STATUE`, `S3E05_M06_DISLIKE`, `S3E05_M07_MEET`, `S3E05_S01_BRYN`, `S3E05_S01_BRYN_SUPPORT`.
  O roteiro (fases da história, condições, recompensas) é do servidor e precisa ser reescrito a partir desses textos.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep5-ben-chenner-eochaid`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_eochaid` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
