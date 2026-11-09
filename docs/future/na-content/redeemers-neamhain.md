# Redeemers — Neamhain

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 90.
- **Fases do NA neste conteúdo:** 4.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_neamhain`, `npc_neit`.
- **Mapas novos (BSP):** 1 (22.2 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 509 (252.9 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_suicide_neamhain` | Sea of Reflection | Dimensional Rift | 90 | 9000 | sim | 1–4 | Penalty_struggle_suicide&&SuicideSquad / !Penalty_struggle_suicide&&S… | falta |
| `quest_suicide_neamhain_added` | [Passport] Sea of Reflection | Dimensional Rift | 90 | 9002 | sim | 1–8 | Disable | falta |
| `quest_suicide_neamhain_guild` | [Guild] Sea of Reflection | Dimensional Rift | 90 | 9001 | sim | 1–8 | Disable | falta |
| `quest_suicide_neamhain_hell` | [Hell] Sea of Reflection | Dimensional Rift | 90 | 9000 | sim | 1–4 | Penalty_struggle_suicide&&SuicideSquad&&SuicideSquad_hell / !Penalty_… | falta |

- **Região no quadro do barco (`QuestSet`):** 9000 = "Redeemers" (sem faixa); 9001 = "?" (sem faixa); 9002 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_suicide_neamhain` | 910200 | `kill npc_Neamhain general` | 1 | principal | 2054000 | 200000 | — |
| `quest_suicide_neamhain` | 910201 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_neamhain_added` | 910700 | `kill npc_Neamhain general` | 1 | principal | 2054000 | 200000 | — |
| `quest_suicide_neamhain_added` | 910701 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_neamhain_guild` | 910500 | `kill npc_Neamhain general` | 1 | principal | 2054000 | 200000 | — |
| `quest_suicide_neamhain_guild` | 910501 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_neamhain_hell` | 911100 | `kill npc_Neamhain general_hell` | 1 | principal | 2054000 | 1000000 | — |
| `quest_suicide_neamhain_hell` | 911101 | `hardcore_fail` | 1 | principal | 0 | 0 | — |

- `QuestDifficultyInfo`: 18 linhas no NA para 4 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_neamhain` | `general` | Neamhain | **não** (só no NA) | **não** | `models/monster/neamhain/neamhain_body.mdl` (falta) | — | 0 |
| `npc_neamhain` | `general_hell` | Neamhain | **não** (só no NA) | **não** | `models/monster/neamhain/neamhain_body.mdl` (falta) | — | 0 |
| `npc_neit` | `*` | — | **não** (só no NA) | **não** | `models/monster/neit/neit_core.mdl` (falta) | — | 0 |

- **Roteiros de animação** dos modelos novos: 24 arquivos `.txt`, 125 eventos `AE_*` distintos; 53 não existem em nenhum DLL do 1.69:
  - próprios do chefe (26): `AE_NEAMHAIN_CANCEL_MOTION_FOR_SPECIAL_MOVE`, `AE_NEAMHAIN_CHANGE_AI_ACTION_PARTNER`, `AE_NEAMHAIN_COORDINATED_ATTACK`, `AE_NEAMHAIN_DISABLE_CROSS_COUNTER`, `AE_NEAMHAIN_DISABLE_GUARD`, `AE_NEAMHAIN_DISABLE_SPECIAL_MOVE`, `AE_NEAMHAIN_ENABLE_CROSS_COUNTER`, `AE_NEAMHAIN_ENABLE_GUARD`, `AE_NEAMHAIN_ENABLE_SPECIAL_MOVE`, `AE_NEAMHAIN_END_ANTI_COUNTER`, `AE_NEAMHAIN_LAZER_END`, `AE_NEAMHAIN_LAZER_FIRE`, `AE_NEAMHAIN_LAZER_SNATCH`, `AE_NEAMHAIN_LOOKATTARGET`, `AE_NEAMHAIN_LOOKAT_TARGET_TO_ALL_END`, `AE_NEAMHAIN_LOOKAT_TARGET_TO_ALL_START`, `AE_NEAMHAIN_OFF_COUNTER_HINT`, `AE_NEAMHAIN_ON_COUNTER_HINT`, `AE_NEAMHAIN_POSSIBLE_ANTI_COUNTER`, `AE_NEAMHAIN_RELEASE_SPECIAL_MOVE_TARGET` e mais 6;
  - genéricos do NA (27): `AE_ATTACH_ANIMATING_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CL_TEXTURE_TRANSITION`, `AE_DETACH_ANIMATING_PROP`, `AE_DISABLE_CAM_REGULAR_DIST`, `AE_ENABLE_CAM_REGULAR_DIST`, `AE_MATE_TELEPORT_ENEMY`, `AE_NEIT_ALIGN_TO_GUIDE_CIRCLE`, `AE_NEIT_CHECK_ATTACK_CHAIN_SUCCESS`, `AE_NEIT_CROWD_CONTROLLER`, `AE_NEIT_DO_ATTACK_CHAIN`, `AE_NEIT_FACE_TO_CENTER`, `AE_NEIT_HANG_ON_CAM`, `AE_NEIT_KILL_HANGING_PLAYER`, `AE_NEIT_ORDER_TENTACLE`, `AE_NEIT_ORDER_TENTACLE_ALL`, `AE_NEIT_POSSIBLE_HANG_ON`, `AE_NEIT_POSSIBLE_LANDING`, `AE_NEIT_RECOVERY_DOWN_STATE` e mais 7.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `NEAMHAIN` | 87 | ACT 27, AE 20, COND 10, SCHED 9, TASK 21 | 0 | `CNPC_Neamhain`, `DT_HeroesPlayerNeamhain`, `DT_NPC_Neamhain` |
| `NEIT_` | 28 | ACT 1, AE 18, COND 1, SCHED 2, TASK 6 | 0 | `CNPC_Neit_Tentacle`, `DT_NPC_Neit_Tentacle` |

<details><summary>Símbolos de <code>NEAMHAIN</code> (87)</summary>

`ACT_MATE_SOCIAL_DANCE_NEAMHAIN` `ACT_NEAMHAIN_COORDINATED_ATTACK_BEGIN` `ACT_NEAMHAIN_COORDINATED_ATTACK_DURING` `ACT_NEAMHAIN_COORDINATED_ATTACK_END` `ACT_NEAMHAIN_COORDINATED_ATTACK_FAIL_DURING` `ACT_NEAMHAIN_COORDINATED_ATTACK_FAIL_END` `ACT_NEAMHAIN_COORDINATED_ATTACK_WAIT` `ACT_NEAMHAIN_MELEE_COUNTER` `ACT_NEAMHAIN_MELEE_COUNTER_FAIL_DURING` `ACT_NEAMHAIN_MELEE_COUNTER_FAIL_END` `ACT_NEAMHAIN_NOTIFY_CUTSCENE` `ACT_NEAMHAIN_RANGE_COUNTER_END` `ACT_NEAMHAIN_RANGE_COUNTER_START` `ACT_NEAMHAIN_REST_BEGIN` `ACT_NEAMHAIN_REST_DURING` `ACT_NEAMHAIN_REST_END` `ACT_NEAMHAIN_RIDE_PARTNER_DURING` `ACT_NEAMHAIN_RIDE_PARTNER_END` `ACT_NEAMHAIN_RIDE_PARTNER_START` `ACT_NEAMHAIN_SPECIAL_MOVE_1` `ACT_NEAMHAIN_SPECIAL_MOVE_2` `ACT_NEAMHAIN_SPECIAL_MOVE_3` `ACT_NEAMHAIN_SPECIAL_MOVE_4` `ACT_NEAMHAIN_TAKE_OFF_PARTNER_DURING` `ACT_NEAMHAIN_TAKE_OFF_PARTNER_END` `ACT_NEAMHAIN_TAKE_OFF_PARTNER_START` `ACT_PET_SOCIAL_DANCE_NEAMHAIN` `AE_NEAMHAIN_CANCEL_MOTION_FOR_SPECIAL_MOVE` `AE_NEAMHAIN_CHANGE_AI_ACTION_PARTNER` `AE_NEAMHAIN_COORDINATED_ATTACK` `AE_NEAMHAIN_DISABLE_GUARD` `AE_NEAMHAIN_DISABLE_SPECIAL_MOVE` `AE_NEAMHAIN_ENABLE_GUARD` `AE_NEAMHAIN_ENABLE_SPECIAL_MOVE` `AE_NEAMHAIN_LAZER_END` `AE_NEAMHAIN_LAZER_FIRE` `AE_NEAMHAIN_LAZER_SNATCH` `AE_NEAMHAIN_LOOKATTARGET` `AE_NEAMHAIN_OFF_COUNTER_HINT` `AE_NEAMHAIN_ON_COUNTER_HINT` `AE_NEAMHAIN_RELEASE_SPECIAL_MOVE_TARGET` `AE_NEAMHAIN_SET_KNOCK_BACK_ATTACK` `AE_NEAMHAIN_SNATCH_FOR_SPECIAL_MOVE` `AE_NEAMHAIN_SNATCH_TARGET_TAKE_DAMAGE` `AE_NEAMHAIN_SPECIAL_MOVE_TARGET_APPEAR` `AE_NEAMHAIN_SPECIAL_MOVE_TARGET_DISAPPEAR` `AE_NEAMHAIN_SPECIAL_MOVE_TARGET_MOTION_START` `COND_NEAMHAIN_CAN_GUARD` `COND_NEAMHAIN_COORDINATED_ATTACK` `COND_NEAMHAIN_DONE` `COND_NEAMHAIN_EXHAUSTED` `COND_NEAMHAIN_MELEE_COUNTER` `COND_NEAMHAIN_NOTIFY_CUTSCENE` `COND_NEAMHAIN_REST` `COND_NEAMHAIN_RIDE_PARTNER` `COND_NEAMHAIN_SPECIAL_MOVE` `COND_NEAMHAIN_TAKE_OFF_PARTNER` `SCHED_NEAMHAIN_COORDINATED_ATTACK` `SCHED_NEAMHAIN_EXHAUSTED` `SCHED_NEAMHAIN_GUARD` `SCHED_NEAMHAIN_MELEE_COUNTER` `SCHED_NEAMHAIN_NOTIFY_CUTSCENE` `SCHED_NEAMHAIN_REST` `SCHED_NEAMHAIN_RIDE_PARTNER` `SCHED_NEAMHAIN_SPECIAL_MOVE` `SCHED_NEAMHAIN_TAKE_OFF_PARTNER` `TASK_NEAMHAIN_COORDINATED_ATTACK_BEGIN` `TASK_NEAMHAIN_COORDINATED_ATTACK_DURING` `TASK_NEAMHAIN_COORDINATED_ATTACK_END` `TASK_NEAMHAIN_COORDINATED_ATTACK_WAIT` `TASK_NEAMHAIN_EXHAUSTED` `TASK_NEAMHAIN_GUARD_LOOP` `TASK_NEAMHAIN_MELEE_COUNTER` `TASK_NEAMHAIN_NOTIFY_CUTSCENE` `TASK_NEAMHAIN_REST_BEGIN` `TASK_NEAMHAIN_REST_DURING` `TASK_NEAMHAIN_REST_END` `TASK_NEAMHAIN_RIDE_PARTNER_DURING` `TASK_NEAMHAIN_RIDE_PARTNER_END` `TASK_NEAMHAIN_RIDE_PARTNER_START` `TASK_NEAMHAIN_SPECIAL_MOVE_1` `TASK_NEAMHAIN_SPECIAL_MOVE_2` `TASK_NEAMHAIN_SPECIAL_MOVE_3` `TASK_NEAMHAIN_SPECIAL_MOVE_4` `TASK_NEAMHAIN_TAKE_OFF_PARTNER_DURING` `TASK_NEAMHAIN_TAKE_OFF_PARTNER_END` `TASK_NEAMHAIN_TAKE_OFF_PARTNER_START`

</details>

<details><summary>Símbolos de <code>NEIT_</code> (28)</summary>

`ACT_NEIT_RESTORE` `AE_NEIT_ALIGN_TO_GUIDE_CIRCLE` `AE_NEIT_CHECK_ATTACK_CHAIN_SUCCESS` `AE_NEIT_CROWD_CONTROLLER` `AE_NEIT_DO_ATTACK_CHAIN` `AE_NEIT_FACE_TO_CENTER` `AE_NEIT_HANG_ON_CAM` `AE_NEIT_KILL_HANGING_PLAYER` `AE_NEIT_ORDER_TENTACLE` `AE_NEIT_ORDER_TENTACLE_ALL` `AE_NEIT_POSSIBLE_HANG_ON` `AE_NEIT_POSSIBLE_LANDING` `AE_NEIT_RECOVERY_DOWN_STATE` `AE_NEIT_REMOVE_SCAR` `AE_NEIT_SET_ENABLE_CHANGE_AI_ACTION` `AE_NEIT_TAG_SIGNAL` `AE_NEIT_TELEPORT` `AE_NEIT_TENTACLE_ATTACH` `AE_NEIT_TENTACLE_DETACH` `COND_NEIT_TAG` `SCHED_NEIT_TAG` `SCHED_NEIT_TENTACLE_PLAY_ANIM` `TASK_NEIT_TAG_BEGIN` `TASK_NEIT_TAG_DURING` `TASK_NEIT_TAG_END` `TASK_NEIT_TAG_RESTORE` `TASK_NEIT_TAG_WAIT` `TASK_NEIT_TENTACLE_PLAY_ANIM`

</details>

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `w_boss` | principal | 22.2 | falta | 488 | 51 | 3 |
| `3_game_start` | evento/cutscene | 6.0 | falta | 257 | 38 | 0 |
| `game_start_neamhain` | evento/cutscene | 5.8 | falta | 255 | 34 | 0 |
| `game_start_neamhain_kalok` | evento/cutscene | 6.0 | falta | 256 | 40 | 0 |
| `lobby_beautyshop_change` | evento/cutscene | 0.8 | já existe | 92 | 14 | 0 |
| `start_2024_neamhain` | evento/cutscene | 5.0 | falta | 307 | 34 | 0 |
| `tutorial` | evento/cutscene | 33.9 | já existe | 2334 | 101 | 1 |

- `w_boss`: pontos de spawn `spawn_point_neamhain`, `spawn_point_neit`, `spawnpoint_actor_core`, `spawnpoint_actor_core2`, `spawnpoint_actor_core3`, `spawnpoint_actor_dead_suicide`, `spawnpoint_actor_l_arm`, `spawnpoint_actor_l_arm2`, `spawnpoint_actor_l_arm3`, `spawnpoint_actor_l_tentacle_down` e mais 26; gatilhos `trig_1`, `trig_2`, `trig_3`, `trig_boss`, `trig_cc_modify_motion`, `trig_neamhain`, `trig_teleport`, `trig_teleport_story`, `trig_w_boss_during`, `trig_w_boss_during_alpha` e mais 14.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/neamhain` | 171 | 171 | 131.3 | — | 4 |
| `models/monster/neamhain` | 95 | 95 | 48.6 | 6 | — |
| `materials/models/monster/neit` | 39 | 39 | 31.8 | — | — |
| `models/monster/neit` | 84 | 84 | 25.4 | 18 | — |
| `models/_externzhcn/monster` | 20 | 20 | 15.1 | 4 | — |
| `effects/monster/s3_neamhain` | 96 | 96 | 0.6 | — | — |
| `scaleform/item_icon` | 2 | 2 | 0.0 | — | — |
| `expressions/monster/neamhain` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `monster/neamhain`, `monster/neit`, `monster/s3_neamhain` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 161 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 11 | arquivo novo |
| `scripts/action_table_player.txt` | 81 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_etc.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_vehicle.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/player_action_state_neamhain.txt` | 135 | arquivo novo |
| `scripts/animating_area_attack.txt` | 93 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 7 | mesclar no arquivo do 1.69 |
| `scripts/change_csf_info.txt` | 9 | arquivo novo |
| `scripts/character_random_voice_info.txt` | 7 | arquivo novo |
| `scripts/chat_commands.txt` | 68 | mesclar no arquivo do 1.69 |
| `scripts/competition_reward_entity_data.txt` | 1 | arquivo novo |
| `scripts/effects/calia_effect.txt` | 1 | arquivo novo |
| `scripts/effects/neamhain_effect_sound.txt` | 3 | arquivo novo |
| `scripts/expression/expression_table_neamhain.txt` | 1 | arquivo novo |
| `scripts/expression/expression_table_neamhain_common.txt` | 3 | arquivo novo |
| `scripts/expression/expression_table_neamhain_ex.txt` | 1 | arquivo novo |
| `scripts/face_layer.txt` | 13 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 37 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_npc_relationship_calia.txt` | 2 | arquivo novo |
| `scripts/game_sounds_heroes_npc_relationship_companion.txt` | 11 | arquivo novo |
| `scripts/game_sounds_heroes_npc_relationship_neamhain.txt` | 1274 | arquivo novo |
| `scripts/game_sounds_heroes_player.txt` | 90 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_player_quickchat.txt` | 100 | arquivo novo |
| `scripts/game_sounds_heroes_town_interaction.txt` | 30 | arquivo novo |
| `scripts/game_sounds_heroes_weapons.txt` | 67 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_manifest.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/heropath/heropath_guide_common.txt` | 1 | arquivo novo |
| `scripts/heropath/heropath_guide_neamhain.txt` | 36 | arquivo novo |
| `scripts/item_data.txt` | 9 | mesclar no arquivo do 1.69 |
| `scripts/new_character_info.txt` | 21 | arquivo novo |
| `scripts/npc_companion_info.txt` | 1 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 11 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 221 | mesclar no arquivo do 1.69 |
| `scripts/object/object.txt` | 6 | arquivo novo |
| `scripts/page_menu.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/pet/pet_state_mimic.txt` | 20 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 123 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 112 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 6 itens em `ItemClassInfo` do NA com `_neamhain_raid`, `neamhain_wing` no nome: AVATAR_PACKAGE 2, AVATAR_REAR 2, RAREITEM 2.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`coupon_neamhain_wing_cn (RAREITEM)`, `randomitem_neamhain_wing_202501_cn (RAREITEM)`.

- Roupas de avatar: 4 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_suicide_neamhain` (2 itens): `randomitem_squad_clear_lv1_today`, `randomitem_squad_clear_lv1_120`.
- `quest_suicide_neamhain_hell` (2 itens): `randomitem_squad_clear_lv1_today`, `randomitem_squad_clear_lv1_120`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `StoryGoalInfo` | 107 | sim | sim |
| `QuestGroupComponent` | 71 | **não** | **não** |
| `QuestDifficultyInfo` | 18 | sim | sim |
| `QuestGoalInfo` | 16 | sim | sim |
| `MonsterDropKeyItemInfo` | 14 | **não** | **não** |
| `QuestInfo` | 6 | sim | sim |
| `QuestCommonInfo` | 4 | **não** | **não** |
| `SuicideSquadInfo` | 4 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 2 | **não** | **não** |
| `TitleGoalInfo` | 2 | sim | sim |
| `WeeklyRaidTicketInfo` | 2 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `PlayGuideAddRecommandInfo` | 1 | **não** | **não** |
| `PlayGuideRecommandDetailInfo` | 1 | **não** | **não** |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_suicide_neamhain` | **nenhuma** |
| `quest_suicide_neamhain_added` | **nenhuma** |
| `quest_suicide_neamhain_guild` | **nenhuma** |
| `quest_suicide_neamhain_hell` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 3305 chaves em `heroes_text_english.txt` do NA com o conteúdo; 3305 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/redeemers-neamhain`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_neamhain` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
