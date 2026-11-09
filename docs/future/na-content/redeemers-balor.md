# Redeemers — Balor

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 90.
- **Fases do NA neste conteúdo:** 4.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_balor`, `npc_balor_horse`.
- **Mapas novos (BSP):** 2 (20.5 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 565 (114.2 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_suicide_balor` | Dark Side of the Moon | Dimensional Rift | 90 | 9000 | sim | 1–4 | Penalty_struggle_suicide&&SuicideSquad_lv2 / !Penalty_struggle_suicid… | falta |
| `quest_suicide_balor_added` | [Passport] Dark Side of the Moon | Dimensional Rift | 90 | 9002 | sim | 1–8 | Disable | falta |
| `quest_suicide_balor_guild` | [Guild] Dark Side of the Moon | Dimensional Rift | 90 | 9001 | sim | 1–8 | Disable | falta |
| `quest_suicide_balor_hell` | [Hell] Dark Side of the Moon | Dimensional Rift | 90 | 9000 | sim | 1–4 | Penalty_struggle_suicide&&SuicideSquad_lv2&&SuicideSquad_hell / !Pena… | falta |

- **Região no quadro do barco (`QuestSet`):** 9000 = "Redeemers" (sem faixa); 9001 = "?" (sem faixa); 9002 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_suicide_balor` | 910800 | `kill npc_balor general` | 1 | principal | 2054000 | 200000 | — |
| `quest_suicide_balor` | 910801 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_balor` | 910802 | `balor_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_balor_added` | 911000 | `kill npc_balor general` | 1 | principal | 2054000 | 200000 | — |
| `quest_suicide_balor_added` | 911001 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_balor_added` | 911002 | `balor_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_balor_guild` | 910900 | `kill npc_balor general` | 1 | principal | 2054000 | 200000 | — |
| `quest_suicide_balor_guild` | 910901 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_balor_guild` | 910902 | `balor_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_balor_hell` | 911200 | `kill npc_balor general_hell` | 1 | principal | 2054000 | 1000000 | — |
| `quest_suicide_balor_hell` | 911201 | `hardcore_fail` | 1 | principal | 0 | 0 | — |

- `QuestDifficultyInfo`: 18 linhas no NA para 4 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_balor` | `general` | Balor | **não** (só no NA) | **não** | `models/monster/balor/balor.mdl` (falta) | nv 95, HP 26640000, ATK 24000, DEF 23500 (1 linhas) | 0 |
| `npc_balor` | `general_hell` | Balor | **não** (só no NA) | **não** | `models/monster/balor/balor.mdl` (falta) | nv 100, HP 264000000, ATK 29000, DEF 29000 (1 linhas) | 0 |
| `npc_balor_horse` | `*` | Balor | **não** (só no NA) | **não** | `models/monster/balor/balor_horse.mdl` (falta) | nv 95, HP 26640000, ATK 24000, DEF 23500 (2 linhas) | 0 |
| `npc_balor_horse_rider` | `*` | Balor | não identificada | **não** | `models/monster/balor/balor_horse_rider.mdl` (falta) | nv 95, HP 26640000, ATK 24000, DEF 23500 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 9 arquivos `.txt`, 96 eventos `AE_*` distintos; 52 não existem em nenhum DLL do 1.69:
  - próprios do chefe (46): `AE_BALOR_AGGRO_IGNORE_HIT_DISABLE`, `AE_BALOR_AGGRO_IGNORE_HIT_ENABLE`, `AE_BALOR_AGGRO_KILL_EABLE`, `AE_BALOR_AGGRO_SET_COOLTIME`, `AE_BALOR_DISABLE_TRAIL_POINT`, `AE_BALOR_ENABLE_TRAIL_POINT`, `AE_BALOR_FLEX_DISABLE_PROCESS_SCENE`, `AE_BALOR_FLEX_ENABLE_PROCESS_SCENE`, `AE_BALOR_HORSE_COMBO_ATTACH`, `AE_BALOR_HORSE_COMBO_DRAG_TO_NODE`, `AE_BALOR_HORSE_COMBO_KILL`, `AE_BALOR_HORSE_DISABLE_TRAIL_POINT`, `AE_BALOR_HORSE_ENABLE_TRAIL_POINT`, `AE_BALOR_HORSE_PEER_CAM_UPDATE_TARGET`, `AE_BALOR_MINIGAME_END_DAMAGE`, `AE_BALOR_MINIGAME_END_SAFE`, `AE_BALOR_MINIGAME_GIVE_DAMAGE`, `AE_BALOR_MINIGAME_STOP_FACE_TARGET`, `AE_BALOR_MINIGAME_TO_SLASH`, `AE_BALOR_PEER_CAM_UPDATE_TARGET` e mais 26;
  - genéricos do NA (6): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_WEAPON_HOLD_ATTACK_POINTS_NPC`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `balor` | 120 | ACT 17, AE 49, COND 15, SCHED 16, TASK 23 | 12 | `CNPC_Balor`, `CNPC_BalorHorse`, `CNPC_BalorRider`, `DT_BALOR_FLEX_INFO`, `DT_BALOR_PEER_CAM_INFO`, `DT_BALOR_TRAIL_INFO` e mais 3 |

<details><summary>Símbolos de <code>balor</code> (120)</summary>

`ACT_BALOR_HORSE_COMBO_DURING` `ACT_BALOR_HORSE_COMBO_KILL` `ACT_BALOR_HORSE_COMBO_RUN` `ACT_BALOR_HORSE_POWER_ATTACK` `ACT_BALOR_MINIGAME_SLASH_LEFT` `ACT_BALOR_MINIGAME_SLASH_LEFT_HELL` `ACT_BALOR_MINIGAME_SLASH_RIGHT` `ACT_BALOR_MINIGAME_SLASH_RIGHT_HELL` `ACT_BALOR_PHASE_2_END` `ACT_BALOR_PHASE_2_START` `ACT_BALOR_PHASE_4_START` `ACT_BALOR_PHASE_5` `ACT_BALOR_PHASE_CUTSCENE` `ACT_BALOR_POWER_ATTACK` `ACT_BALOR_RIDER_PHASE_1_END` `ACT_BALOR_RIDER_PHASE_3_END` `ACT_BALOR_RIDER_PHASE_3_START` `AE_BALOR_AGGRO_IGNORE_HIT_DISABLE` `AE_BALOR_AGGRO_IGNORE_HIT_ENABLE` `AE_BALOR_AGGRO_KILL_DISABLE` `AE_BALOR_AGGRO_KILL_EABLE` `AE_BALOR_AGGRO_SET_COOLTIME` `AE_BALOR_DISABLE_TRAIL_POINT` `AE_BALOR_ENABLE_TRAIL_POINT` `AE_BALOR_FLEX_DISABLE_CUSTOM_VIEW_TARGET` `AE_BALOR_FLEX_DISABLE_PROCESS_SCENE` `AE_BALOR_FLEX_ENABLE_CUSTOM_VIEW_TARGET` `AE_BALOR_FLEX_ENABLE_PROCESS_SCENE` `AE_BALOR_HORSE_COMBO_ATTACH` `AE_BALOR_HORSE_COMBO_DRAG_TO_NODE` `AE_BALOR_HORSE_COMBO_KILL` `AE_BALOR_HORSE_DISABLE_TRAIL_POINT` `AE_BALOR_HORSE_ENABLE_TRAIL_POINT` `AE_BALOR_MINIGAME_END_DAMAGE` `AE_BALOR_MINIGAME_END_SAFE` `AE_BALOR_MINIGAME_GIVE_DAMAGE` `AE_BALOR_MINIGAME_STOP_FACE_TARGET` `AE_BALOR_MINIGAME_TO_SLASH` `AE_BALOR_PEER_CAM_UPDATE_TARGET` `AE_BALOR_PHASE_CHANGE_SKIN` `AE_BALOR_PHASE_SCREEN_FADE_IN` `AE_BALOR_PHASE_SCREEN_FADE_OUT` `AE_BALOR_PHASE_SET_PLAYER_INVINCIBLE` `AE_BALOR_PHASE_TO_SLEEP` `AE_BALOR_POWER_ATTACK_DISABLE` `AE_BALOR_POWER_ATTACK_EANBLE` `AE_BALOR_POWER_ATTACK_KILL` `AE_BALOR_RIDER_DISABLE_PEER_BASE_ATTACK` `AE_BALOR_RIDER_DISABLE_TRAIL_POINT_HORSE` `AE_BALOR_RIDER_DISABLE_TRAIL_POINT_RIDER` `AE_BALOR_RIDER_EANBLE_PEER_BASE_ATTACK` `AE_BALOR_RIDER_ENABLE_TRAIL_POINT_HORSE` `AE_BALOR_RIDER_ENABLE_TRAIL_POINT_RIDER` `AE_BALOR_RIDER_FLEX_DISABLE_CUSTOM_VIEW_TARGET` `AE_BALOR_RIDER_FLEX_DISABLE_PROCESS_SCENE` `AE_BALOR_RIDER_FLEX_ENABLE_CUSTOM_VIEW_TARGET` `AE_BALOR_RIDER_FLEX_ENABLE_PROCESS_SCENE` `AE_BALOR_RIDER_PHASE_CAHNGE_SKIN` `AE_BALOR_RIDER_PHASE_SET_PLAYER_INVINCIBLE` `AE_BALOR_RIDER_PHASE_TO_SLEEP` `AE_BALOR_RIDER_RESOLVE_BLOCK_DISABLE` `AE_BALOR_RIDER_RESOLVE_BLOCK_ENABLE` `AE_BALOR_RIDER_ROTATE_ENABLE` `AE_BALOR_RIDER_ROTATE_SET_ANGLE` `AE_BALOR_RIDER_ROTATE_SET_DISTANCE` `AE_BALOR_RIDER_ROTATE_SET_LERP_RATIO` `COND_BALOR_HORSE_COMBO_KILL` `COND_BALOR_HORSE_POWER_ATTACK` `COND_BALOR_HORSE_SLEEP` `COND_BALOR_MINIGAME_READY` `COND_BALOR_MINIGAME_SLASH` `COND_BALOR_PHASE_2_END` `COND_BALOR_PHASE_2_START` `COND_BALOR_PHASE_4_START` `COND_BALOR_PHASE_5` `COND_BALOR_PHASE_6_ENDING` `COND_BALOR_POWER_ATTACK` `COND_BALOR_RIDER_PHASE_1_END` `COND_BALOR_RIDER_PHASE_3_END` `COND_BALOR_RIDER_PHASE_3_START` `COND_BALOR_RIDER_PHASE_SLEEP` `SCHED_BALOR_HORSE_COMBO_KILL` `SCHED_BALOR_HORSE_POWER_ATTACK` `SCHED_BALOR_HORSE_SLEEP` `SCHED_BALOR_MINIGAME_SLASH` `SCHED_BALOR_PHASE_2_END` `SCHED_BALOR_PHASE_2_START` `SCHED_BALOR_PHASE_2_TEST_END` `SCHED_BALOR_PHASE_4_START` `SCHED_BALOR_PHASE_5` `SCHED_BALOR_PHASE_6_ENDING` `SCHED_BALOR_PHASE_SLEEP` `SCHED_BALOR_POWER_ATTACK` `SCHED_BALOR_RIDER_PHASE_1_END` `SCHED_BALOR_RIDER_PHASE_3_END` `SCHED_BALOR_RIDER_PHASE_3_START` `SCHED_BALOR_RIDER_PHASE_SLEEP` `TASK_BALOR_HORSE_COMBO_DRAG` `TASK_BALOR_HORSE_COMBO_DURING` `TASK_BALOR_HORSE_COMBO_READY` `TASK_BALOR_HORSE_COMBO_RUN` `TASK_BALOR_HORSE_POWER_ATTACK` `TASK_BALOR_HORSE_SLEEP` `TASK_BALOR_MINIGAME_SLASH` `TASK_BALOR_PHASE_END` `TASK_BALOR_PHASE_ENDING` `TASK_BALOR_PHASE_HORSE` `TASK_BALOR_PHASE_PLAY_SEQ` `TASK_BALOR_PHASE_SLEEP` `TASK_BALOR_PHASE_TEST_FINISH` `TASK_BALOR_PHASE_TRANSIT` `TASK_BALOR_POWER_ATTACK` `TASK_BALOR_POWER_FINISH` `TASK_BALOR_POWER_READY` `TASK_BALOR_RIDER_PHASE_BALOR` `TASK_BALOR_RIDER_PHASE_END` `TASK_BALOR_RIDER_PHASE_PLAY_SEQ` `TASK_BALOR_RIDER_PHASE_READY` `TASK_BALOR_RIDER_PHASE_SLEEP` `TASK_BALOR_RIDER_PHASE_TRANSIT`

</details>

- ConVars de `balor`: `balor_attack_turnleft_hell`, `balor_attack_turnright`, `balor_attack_turnright_hell`, `balor_fail`, `balor_magic_combo`, `balor_minigame`, `balor_special_move_damage_motion`, `balor_stopmove`, `sv_balor_minigame_guarantee`, `sv_balor_minigame_update`, `sv_balor_rider_peer_damage`, `trig_boss_balor`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `w_boss02` | principal | 10.2 | falta | 299 | 30 | 2 |
| `w_boss02_ending` | principal | 10.3 | falta | 335 | 51 | 0 |

- `w_boss02`: pontos de spawn `info_target_center`, `info_target_combo_ready`, `info_target_sleep`, `spawnpoint_actor_balor`, `spawnpoint_actor_balor_2`, `spawnpoint_balor`, `spawnpoint_balor_horse_rider`, `spawnpoint_npc_player`; gatilhos `trig_bgm`, `trig_boss`, `trig_boss_2`, `trig_boss_balor`, `trig_boss_balor_horse_rider`, `trig_clip_monster_off`, `trig_clip_monster_on`, `trig_efx`, `trig_eweca_del`, `trig_freeze` e mais 8.
- `w_boss02_ending`: pontos de spawn `info_target_center`, `info_target_combo_ready`, `info_target_sleep`, `spawnpoint_actor_balor`, `spawnpoint_actor_balor_2`, `spawnpoint_actor_balor_story`, `spawnpoint_actor_cichol_real`, `spawnpoint_balor`, `spawnpoint_balor_horse_rider`, `spawnpoint_npc_player`; gatilhos `trig_bgm_off`, `trig_bgm_on`, `trig_boss`, `trig_boss_2`, `trig_boss_balor`, `trig_boss_balor_horse_rider`, `trig_clip_monster_off`, `trig_clip_monster_on`, `trig_efx`, `trig_enter_building_4_02` e mais 25.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/balor` | 54 | 54 | 47.6 | — | 2 |
| `models/monster/balor` | 30 | 30 | 22.6 | — | — |
| `materials/effects` | 4 | 4 | 10.7 | — | — |
| `materials/models/armor/balor` | 25 | 25 | 9.8 | — | 4 |
| `models/armor/balor` | 144 | 144 | 9.7 | — | — |
| `sound/monster/balor` | 36 | 36 | 5.5 | — | — |
| `models/monster/playable` | 8 | 8 | 3.3 | 2 | — |
| `models/rear/balor_wing` | 16 | 16 | 1.8 | — | — |
| `effects/monster/balor` | 144 | 144 | 0.8 | — | — |
| `scaleform/npc_portrait` | 2 | 2 | 0.7 | — | — |
| `scaleform` | 2 | 2 | 0.3 | — | — |
| `scaleform/target_monster` | 4 | 4 | 0.3 | — | — |
| `materials/models/weapon/_monster` | 3 | 3 | 0.3 | — | — |
| `scaleform/npc_background` | 1 | 1 | 0.2 | — | — |
| `models/weapon/_monster` | 8 | 8 | 0.1 | 1 | — |
| `models/rear/balor_event_wing` | 16 | 16 | 0.1 | — | — |
| `scaleform/emotion` | 2 | 2 | 0.1 | — | — |
| `scaleform/item_icon` | 15 | 12 | 0.1 | — | — |
| `models/clip` | 24 | 24 | 0.1 | — | — |
| `effects/avatar/balor` | 18 | 18 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |
| `effects` | 4 | 4 | 0.0 | — | — |
| `effects/monster/brigit` | 2 | 2 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `csf` | 2 | 2 | 0.0 | — | — |
| `expressions/monster/balor` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `balor` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 290 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 10 | arquivo novo |
| `scripts/actionstate/common_state_battle_interaction.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_vehicle.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 219 | mesclar no arquivo do 1.69 |
| `scripts/chat_commands.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 94 | mesclar no arquivo do 1.69 |
| `scripts/item_data.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 440 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 68 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 256 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 262 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 90 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 36 itens em `ItemClassInfo` do NA com `_balor` no nome: AVATAR_PACKAGE 11, AVATAR_BOOTS 3, AVATAR_GLOVES 3, AVATAR_HELM 3, AVATAR_PANTS 3, AVATAR_TUNIC 3, CASHITEM 2, RAREITEM 2, BOOTS 1, GARBAGE 1, GLOVES 1, HELM 1, PANTS 1, TUNIC 1.
- Já presentes no laboratório: 0.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | man | 5 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`coupon_balor_event_1808_cn (CASHITEM)`, `emo_balor_success (CASHITEM)`, `randomitem_fix_sorrybox_squad_balor (GARBAGE)`, `coupon_event_balor_enus (RAREITEM)`, `decrease_play_count_balor (RAREITEM)`.

- Roupas de avatar: 26 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_suicide_balor` (2 itens): `randomitem_squad_clear_lv2_today`, `randomitem_squad_clear_lv2_120`.
- `quest_suicide_balor_hell` (2 itens): `randomitem_squad_clear_lv2_today`, `randomitem_squad_clear_lv2_120`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `RandomItemV2Recipe_Client` | 108 | **não** | **não** |
| `StoryGoalInfo` | 75 | sim | sim |
| `QuestGroupComponent` | 67 | **não** | **não** |
| `ItemClassInfo` | 49 | sim | sim |
| `EquipItemInfo` | 47 | sim | sim |
| `ItemClassRarityInfo` | 42 | **não** | **não** |
| `DressPointInfo` | 39 | **não** | **não** |
| `SelectGachaRecipe_Client` | 37 | **não** | **não** |
| `CouponShopItemInfo` | 30 | sim | sim |
| `InventoryAvatarInfo` | 30 | **não** | **não** |
| `DyeableParts` | 25 | sim | sim |
| `SelectGacha` | 23 | **não** | **não** |
| `CustomizeDefaultInfo` | 22 | sim | sim |
| `QuestGoalInfo` | 21 | sim | sim |
| `QuestDifficultyInfo` | 18 | sim | sim |
| `DressPointTooltipInfo` | 17 | **não** | **não** |
| `SelectPackageRecipe` | 14 | **não** | **não** |
| `RandomItemV2_Client` | 12 | **não** | **não** |
| `StatusEffectGroupInfo` | 12 | sim | sim |
| `DressSimulatePromotion` | 7 | **não** | **não** |
| `MonsterInfo` | 6 | sim | sim |
| `QuestInfo` | 6 | sim | sim |
| `SynthesisPackage` | 6 | sim | sim |
| `MonsterDropKeyItemInfo` | 4 | **não** | **não** |
| `QuestCommonInfo` | 4 | **não** | **não** |
| `SuicideSquadInfo` | 4 | **não** | **não** |
| `TitleInfo` | 4 | sim | sim |
| `TownVisualEffectInfo` | 4 | sim | sim |
| `OpenDialogByItem` | 3 | **não** | **não** |
| `TitleGoalInfo` | 3 | sim | sim |
| `CountryRestrictItemInfo` | 2 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 2 | **não** | **não** |
| `QuickCraftInfo` | 2 | **não** | **não** |
| `WeeklyRaidTicketInfo` | 2 | **não** | **não** |
| `AttendanceReward` | 1 | sim | sim |
| `BattlePassMissionInfo` | 1 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `CouponShopVersionInfo` | 1 | sim | sim |
| `Emotion` | 1 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `PlayGuideAddRecommandInfo` | 1 | **não** | **não** |
| `PlayGuideRecommandDetailInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 1 | **não** | **não** |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_suicide_balor` | **nenhuma** |
| `quest_suicide_balor_added` | **nenhuma** |
| `quest_suicide_balor_guild` | **nenhuma** |
| `quest_suicide_balor_hell` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 203 chaves em `heroes_text_english.txt` do NA com o conteúdo; 203 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/redeemers-balor`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_balor` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
