# Redeemers — Brigid

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 100.
- **Fases do NA neste conteúdo:** 2.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_brigit`.
- **Mapas novos (BSP):** 1 (21.9 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 885 (367.5 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_suicide_brigit` | Tempering the Sword | Dimensional Rift | 100 | 9000 | sim | 1–4 | Penalty_struggle_suicide&&SuicideSquad_lv3 / !Penalty_struggle_suicid… | falta |
| `quest_suicide_brigit_hell` | [Hell] Tempering the Sword | Dimensional Rift | 100 | 9000 | sim | 1–4 | Penalty_struggle_suicide&&SuicideSquad_lv3&&SuicideSquad_hell&&Suicid… | falta |

- **Região no quadro do barco (`QuestSet`):** 9000 = "Redeemers" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_suicide_brigit` | 911300 | `kill npc_brigit general` | 1 | principal | 2054000 | 200000 | — |
| `quest_suicide_brigit` | 911301 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_brigit` | 911302 | `brigit_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_brigit_hell` | 911500 | `kill npc_brigit general_hell` | 1 | principal | 2054000 | 1000000 | — |
| `quest_suicide_brigit_hell` | 911501 | `hardcore_fail` | 1 | principal | 0 | 0 | — |

- `QuestDifficultyInfo`: 12 linhas no NA para 2 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_brigit` | `general` | Brigid | **não** (só no NA) | **não** | `models/monster/brigit/brigit.mdl` (falta) | nv 100, HP 31680000, ATK 29000, DEF 30000 (2 linhas) | 0 |
| `npc_brigit` | `general_hell` | Brigid | **não** (só no NA) | **não** | `models/monster/brigit/brigit.mdl` (falta) | nv 100, HP 316800000, ATK 32000, DEF 35500 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 7 arquivos `.txt`, 90 eventos `AE_*` distintos; 32 não existem em nenhum DLL do 1.69:
  - próprios do chefe (20): `AE_BRIGIT_ATTACK_SWORD`, `AE_BRIGIT_CREATE_AND_LAUNCH_HELLFIRE`, `AE_BRIGIT_CREATE_SWORD`, `AE_BRIGIT_END_THROWN_FIVE_SWORD`, `AE_BRIGIT_END_WEAPON_FLAME`, `AE_BRIGIT_FLEX_FADE_IN`, `AE_BRIGIT_FLEX_FADE_OUT`, `AE_BRIGIT_PLAY_EFFECT_SAFE_HELLFIRE_ORIGIN`, `AE_BRIGIT_RELEASE_SPECIAL_ATTACK_RUSH_SWORD_TARGET`, `AE_BRIGIT_RELEASE_SPECIAL_ATTACK_RUSH_WING_TARGET`, `AE_BRIGIT_REMOVE_ALL_SWORDS`, `AE_BRIGIT_SET_WEAPON_FLAME_ACTION_NAME`, `AE_BRIGIT_SET_WEAPON_FLAME_EFX_FILE`, `AE_BRIGIT_SLEEP`, `AE_BRIGIT_SNATCH_SPECIAL_ATTACK_RUSH_SWORD_TARGET`, `AE_BRIGIT_SNATCH_SPECIAL_ATTACK_RUSH_WING_TARGET`, `AE_BRIGIT_SPECIAL_ATTACK_RUSH_SWORD_ENABLE`, `AE_BRIGIT_SPECIAL_ATTACK_RUSH_WING_ENABLE`, `AE_BRIGIT_START_THROWN_FIVE_SWORD`, `AE_BRIGIT_START_WEAPON_FLAME`;
  - genéricos do NA (12): `AE_ATTACH_ANIMATING_PROP`, `AE_CHANGE_BODYMODEL`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CUR_TARGET_EFFECT_DISABLE`, `AE_CUR_TARGET_EFFECT_ENABLE`, `AE_DETACH_ANIMATING_PROP`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_OFF_CRASH_ALL_ARMOR`, `AE_NPC_ON_CRASH_ALL_ARMOR`, `AE_NPC_SET_ATTACH_FOV`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `brigit` | 43 | ACT 6, AE 20, COND 4, SCHED 6, TASK 7 | 8 | `CNPC_Brigit`, `DT_BrigitSword`, `DT_NPC_Brigit` |

<details><summary>Símbolos de <code>brigit</code> (43)</summary>

`ACT_BRIGIT_PHASE_2_START` `ACT_BRIGIT_PHASE_3_START` `ACT_BRIGIT_PLAYERS_DEFEAT` `ACT_BRIGIT_READY_TO_END` `ACT_BRIGIT_SPECIAL_ATTACK_RUSH_SWORD_SUCCESS` `ACT_BRIGIT_SPECIAL_ATTACK_RUSH_WING_SUCCESS` `AE_BRIGIT_CREATE_AND_LAUNCH_HELLFIRE` `AE_BRIGIT_CREATE_SWORD` `AE_BRIGIT_END_THROWN_FIVE_SWORD` `AE_BRIGIT_END_WEAPON_FLAME` `AE_BRIGIT_FLEX_FADE_IN` `AE_BRIGIT_FLEX_FADE_OUT` `AE_BRIGIT_PLAY_EFFECT_SAFE_HELLFIRE_ORIGIN` `AE_BRIGIT_RELEASE_SPECIAL_ATTACK_RUSH_SWORD_TARGET` `AE_BRIGIT_RELEASE_SPECIAL_ATTACK_RUSH_WING_TARGET` `AE_BRIGIT_REMOVE_ALL_SWORDS` `AE_BRIGIT_SET_WEAPON_FLAME_ACTION_NAME` `AE_BRIGIT_SET_WEAPON_FLAME_EFX_FILE` `AE_BRIGIT_SLEEP` `AE_BRIGIT_SNATCH_SPECIAL_ATTACK_RUSH_SWORD_TARGET` `AE_BRIGIT_SNATCH_SPECIAL_ATTACK_RUSH_WING_TARGET` `AE_BRIGIT_SPECIAL_ATTACK_RUSH_SWORD_ENABLE` `AE_BRIGIT_SPECIAL_ATTACK_RUSH_WING_ENABLE` `AE_BRIGIT_START_THROWN_FIVE_SWORD` `AE_BRIGIT_START_WEAPON_FLAME` `AE_BRIGIT_STOP_EFFECT_SAFE_HELLFIRE_ORIGIN` `COND_BRIGIT_PHASE_2_START` `COND_BRIGIT_PHASE_3_START` `COND_BRIGIT_SPECIAL_ATTACK_RUSH_SWORD_START` `COND_BRIGIT_SPECIAL_ATTACK_RUSH_WING_START` `SCHED_BRIGIT_COMBAT_FINISH` `SCHED_BRIGIT_PHASE_2_SPECIAL_ATTACK` `SCHED_BRIGIT_PHASE_2_START` `SCHED_BRIGIT_PHASE_3_SPECIAL_ATTACK` `SCHED_BRIGIT_PHASE_3_START` `SCHED_BRIGIT_TEST_SERVER_END` `TASK_BRIGIT_PLAY_END_CUTSCENE` `TASK_BRIGIT_PLAY_SELECTED_ACTIVITY` `TASK_BRIGIT_PLAY_TEST_SERVER_END` `TASK_BRIGIT_READY_TO_END` `TASK_BRIGIT_SLEEP` `TASK_BRIGIT_SPECIAL_ATTACK_RUSH_SWORD_START` `TASK_BRIGIT_SPECIAL_ATTACK_RUSH_WING_START`

</details>

- ConVars de `brigit`: `brigit_attack_combo_phase2_6`, `brigit_attack_rush_sword_special`, `brigit_attack_rush_wing_special`, `brigit_fail`, `brigit_special_move_rush_wing_damage_motion`, `brigit_sword_flame`, `brigit_test_server`, `trig_brigit_end`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `w_boss03` | principal | 21.9 | falta | 417 | 45 | 2 |
| `4_01` | cita `brigit` | 44.9 | falta | 1180 | 48 | 4 |
| `4_02` | cita `brigit` | 31.9 | falta | 791 | 71 | 4 |
| `4_03` | cita `brigit` | 2.8 | falta | 235 | 30 | 2 |
| `4_04` | cita `brigit` | 30.7 | falta | 707 | 64 | 3 |
| `4_05` | cita `brigit` | 45.6 | falta | 482 | 50 | 3 |
| `4_09` | cita `brigit` | 59.4 | falta | 1088 | 46 | 3 |
| `4_09_bossmap` | cita `brigit` | 17.2 | falta | 223 | 16 | 0 |
| `4_09_skill` | cita `brigit` | 22.0 | falta | 334 | 22 | 0 |
| `4_11` | cita `brigit` | 40.3 | falta | 1434 | 77 | 2 |
| `start_2022_unknown` | evento/cutscene | 10.2 | falta | 436 | 33 | 0 |
| `w01` | cita `brigit` | 65.4 | falta | 1038 | 41 | 3 |
| `w01h` | cita `brigit` | 65.5 | falta | 1110 | 45 | 2 |

- `w_boss03`: pontos de spawn `spawnpoint_actor_brigit`, `spawnpoint_actor_brigit2`, `spawnpoint_brigit`, `spawnpoint_npc_player`, `spawnpoint_npc_player2`; gatilhos `break_trigger`, `kill_story_trigger`, `sword_trigger_off`, `sword_trigger_on`, `trig_boss`, `trig_brigit`, `trig_brigit_end`, `trig_brigit_start`, `trig_brigit_story_effect_off`, `trig_brigit_story_effect_on` e mais 16.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/armor/2024_brigit` | 36 | 36 | 178.8 | — | 9 |
| `models/monster/brigit` | 47 | 47 | 36.3 | 1 | — |
| `materials/models/monster/brigit` | 86 | 86 | 30.0 | — | 6 |
| `materials/models/armor/brigit` | 27 | 27 | 29.2 | — | 6 |
| `models/armor/brigit` | 196 | 196 | 21.5 | 40 | — |
| `materials/models/player/fiona` | 6 | 6 | 13.3 | — | — |
| `models/_externzhcn/monster` | 10 | 10 | 10.1 | 2 | — |
| `materials/models/rear/brigit_wing` | 7 | 7 | 9.3 | — | 1 |
| `models/rear/brigit_wing` | 16 | 16 | 5.0 | 4 | — |
| `sound/monster/brigit` | 43 | 43 | 4.7 | — | — |
| `sound/cutscene/s3_ch3_ep4_w_boss_brigit_end` | 1 | 1 | 4.6 | — | — |
| `models/monster/playable` | 8 | 8 | 3.8 | 2 | — |
| `models/armor/2024_brigit` | 66 | 66 | 3.5 | 15 | — |
| `models/objects/brigit_wing` | 20 | 20 | 3.1 | — | — |
| `models/effects/mesh` | 16 | 16 | 3.1 | — | — |
| `sound/cutscene/s3_ch3_ep4_w_boss_brigit_start` | 1 | 1 | 2.7 | — | — |
| `models/player/miri` | 8 | 8 | 1.5 | 2 | — |
| `models/player/vella` | 8 | 8 | 1.5 | 2 | — |
| `models/player/fiona` | 8 | 8 | 1.5 | 2 | — |
| `materials/models/weapon/_monster` | 10 | 10 | 1.3 | — | 1 |
| `models/weapon/_monster` | 24 | 24 | 1.3 | 1 | — |
| `effects/monster/brigit` | 125 | 125 | 0.6 | — | — |
| `scaleform/target_monster` | 2 | 2 | 0.1 | — | — |
| `models/clip` | 48 | 48 | 0.1 | — | — |
| `scaleform/item_icon` | 21 | 18 | 0.1 | — | — |
| `effects/avatar/brigit` | 32 | 32 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |
| `scaleform/emotion` | 1 | 1 | 0.0 | — | — |
| `csf` | 9 | 9 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `effects/cutscene/s2_change` | 1 | 1 | 0.0 | — | — |
| `expressions/monster/brigit` | 2 | 2 | 0.0 | — | — |
| `effects` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `brigit` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 434 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 10 | arquivo novo |
| `scripts/action_table_player.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_vehicle.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 391 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 5 | mesclar no arquivo do 1.69 |
| `scripts/chat_commands.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 92 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 257 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 80 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 93 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 426 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 31 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 109 itens em `ItemClassInfo` do NA com `_brigit` no nome: AVATAR_PACKAGE 9, INNERARMOR 9, AVATAR_BOOTS 8, AVATAR_GLOVES 8, AVATAR_HELM 8, AVATAR_PANTS 8, AVATAR_TUNIC 8, BOOTS 8, CASHITEM 8, GLOVES 8, HELM 8, PANTS 8, TUNIC 8, RAREITEM 2, GARBAGE 1.
- Já presentes no laboratório: 3.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | all | 15 |
| CLOTH | female | 25 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`emo_brigit_success (CASHITEM)`, `randomitem_avatar_24brigit_dvol_female_ex_cn (CASHITEM)`, `randomitem_avatar_24brigit_dvol_fm_ex_cn_nt (CASHITEM)`, `randomitem_avatar_24brigit_female_ex_cn (CASHITEM)`, `randomitem_avatar_24brigit_female_ex_cn_nt (CASHITEM)`, `select_package_avatar_24brigit_female_cn (CASHITEM)`, `select_package_avatar_24brigit_female_kokr (CASHITEM)`, `select_package_avatar_24brigit_rare_female_enus (CASHITEM)`, `randomitem_fix_sorrybox_squad_brigit (GARBAGE)`, `inner_24brigit_bp_fiona (INNERARMOR)`, `inner_24brigit_bp_miri (INNERARMOR)`, `inner_24brigit_bp_vella (INNERARMOR)`, `inner_24brigit_dvol_fiona (INNERARMOR)`, `inner_24brigit_dvol_miri (INNERARMOR)`, `inner_24brigit_dvol_vella (INNERARMOR)`, `inner_24brigit_normal_fiona (INNERARMOR)`, `inner_24brigit_normal_miri (INNERARMOR)`, `inner_24brigit_normal_vella (INNERARMOR)`, `decrease_play_count_brigit (RAREITEM)`, `randomitem_brigit_key_fragment_2003_cn (RAREITEM)`.

- Roupas de avatar: 49 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_suicide_brigit` (2 itens): `randomitem_squad_clear_lv3_today`, `randomitem_squad_clear_lv3_120`.
- `quest_suicide_brigit_hell` (2 itens): `randomitem_squad_clear_lv3_today`, `randomitem_squad_clear_lv3_120`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `RandomItemV2Recipe_Client` | 119 | **não** | **não** |
| `ItemClassInfo` | 114 | sim | sim |
| `EquipItemInfo` | 110 | sim | sim |
| `DressPointInfo` | 94 | **não** | **não** |
| `CustomizeDefaultInfo` | 76 | sim | sim |
| `DyeableParts` | 69 | sim | sim |
| `QuestGroupComponent` | 64 | **não** | **não** |
| `ItemClassRarityInfo` | 57 | **não** | **não** |
| `InventoryAvatarInfo` | 45 | **não** | **não** |
| `SelectGachaRecipe_Client` | 37 | **não** | **não** |
| `CouponShopItemInfo` | 33 | sim | sim |
| `DressPointTooltipInfo` | 31 | **não** | **não** |
| `DressSimulatePromotion` | 26 | **não** | **não** |
| `SelectGacha` | 24 | **não** | **não** |
| `SynthesisPackage` | 22 | sim | sim |
| `SelectPackageRecipe` | 21 | **não** | **não** |
| `QuestGoalInfo` | 15 | sim | sim |
| `RandomItemV2_Client` | 15 | **não** | **não** |
| `SynthesisItemClass` | 15 | sim | sim |
| `QuestDifficultyInfo` | 12 | sim | sim |
| `BattlePassRewardInfo` | 5 | **não** | **não** |
| `CountryRestrictItemInfo` | 5 | **não** | **não** |
| `ItemClassOverrideInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `MonsterDropKeyItemInfo` | 4 | **não** | **não** |
| `MonsterInfo` | 4 | sim | sim |
| `QuestInfo` | 4 | sim | sim |
| `StoryGoalInfo` | 4 | sim | sim |
| `TitleGoalInfo` | 3 | sim | sim |
| `QuestCommonInfo` | 2 | **não** | **não** |
| `SuicideSquadInfo` | 2 | **não** | **não** |
| `WeeklyRaidTicketInfo` | 2 | **não** | **não** |
| `AttendanceReward` | 1 | sim | sim |
| `BattlePassMissionInfo` | 1 | **não** | **não** |
| `BuildingNodeInfo` | 1 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `Emotion` | 1 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `OpenDialogByItem` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `PlayGuideAddRecommandInfo` | 1 | **não** | **não** |
| `PlayGuideRecommandDetailInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuickCraftInfo` | 1 | **não** | **não** |
| `StatusEffectGroupInfo` | 1 | sim | sim |
| `StoryLineSkipGroupInfo` | 1 | **não** | **não** |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_suicide_brigit` | **nenhuma** |
| `quest_suicide_brigit_hell` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 311 chaves em `heroes_text_english.txt` do NA com o conteúdo; 311 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/redeemers-brigid`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_brigit` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
