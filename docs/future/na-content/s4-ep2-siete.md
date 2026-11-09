# S4 EP2 extra 2 — Siete

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 105.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_siete`.
- **Mapas novos (BSP):** 1 (30.7 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 650 (242.5 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep2_ex2_siete` | Under the Pale Moon | Mount Celsina | 105 | 42 | sim | 1–4 | S4EP2_EX2&&!S4EP9 / S4EP2_EX2&&S4EP9 | falta |

- **Região no quadro do barco (`QuestSet`):** 42 = "Mount Celsina" (Lv. 105 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep2_ex2_siete` | 661900 | `kill npc_siete general` | 1 | principal | 2800000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep2_ex2_siete` | 661901 | `weakpoint_break npc_siete general` | 1 | bônus | 0 | 19900 | — |
| `quest_s4_ep2_ex2_siete` | 661902 | `player_dead` | 1 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 13 linhas no NA para 1 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_siete` | `general` | Siete | **não** (só no NA) | **não** | `models/monster/siete/siete.mdl` (falta) | nv 105, HP 24200000, ATK 29300, DEF 32300 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 7 arquivos `.txt`, 87 eventos `AE_*` distintos; 26 não existem em nenhum DLL do 1.69:
  - próprios do chefe (11): `AE_SIETE_CLONE_GIVE_DAMAGE_TO_ORIGIN`, `AE_SIETE_CLONE_LAUNCH_SPIRIT`, `AE_SIETE_INSTANT_KILL_BEGIN`, `AE_SIETE_INSTANT_KILL_END`, `AE_SIETE_REMOVE_CLONE`, `AE_SIETE_REMOVE_SNATCH_STATUS_EFFECT`, `AE_SIETE_SUMMON_CLONE`, `AE_SIETE_TELEPORT_AND_FREEZE_PLAYER`, `AE_SIETE_TELEPORT_TO_CENTER`, `AE_SIETE_TRY_SNATCH_ATTACK`, `AE_SIETE_UNFREEZE_PLAYER`;
  - genéricos do NA (15): `AE_ATTACH_ANIMATING_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_DETACH_ANIMATING_PROP`, `AE_FULL_RESTORE_HOLD_IMMUNE_GAUGE`, `AE_MATE_TELEPORT_ENEMY`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_SCALE_BONE_ONCE`, `AE_SV_NPC_SCREEN_FADE_IN`, `AE_SV_NPC_SCREEN_FADE_OUT`, `AE_WEAKPOINT_EVENT`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `siete` | 45 | ACT 13, AE 11, COND 5, SCHED 6, TASK 10 | 18 | `CNPC_Siete`, `DT_NPC_Siete` |

<details><summary>Símbolos de <code>siete</code> (45)</summary>

`ACT_SIETE_CLONE_DYING` `ACT_SIETE_CLONE_EXPLOSION` `ACT_SIETE_CLONE_IDLE` `ACT_SIETE_SNATCH_ATTACK` `ACT_SIETE_SNATCH_ATTACK_SP` `ACT_SIETE_SNATCH_FAIL_ATTACK` `ACT_SIETE_SNATCH_FAIL_ATTACK_SP` `ACT_SIETE_SNATCH_RUN` `ACT_SIETE_SNATCH_RUN_SP` `ACT_SIETE_SNATCH_SUCCESS` `ACT_SIETE_SNATCH_SUCCESS_SP` `ACT_SIETE_SNATCH_TRY` `ACT_SIETE_SNATCH_TRY_SP` `AE_SIETE_CLONE_GIVE_DAMAGE_TO_ORIGIN` `AE_SIETE_CLONE_LAUNCH_SPIRIT` `AE_SIETE_INSTANT_KILL_BEGIN` `AE_SIETE_INSTANT_KILL_END` `AE_SIETE_REMOVE_CLONE` `AE_SIETE_REMOVE_SNATCH_STATUS_EFFECT` `AE_SIETE_SUMMON_CLONE` `AE_SIETE_TELEPORT_AND_FREEZE_PLAYER` `AE_SIETE_TELEPORT_TO_CENTER` `AE_SIETE_TRY_SNATCH_ATTACK` `AE_SIETE_UNFREEZE_PLAYER` `COND_SIETE_CLONE_SUICIDE_BOMBING` `COND_SIETE_CLONE_WAIT` `COND_SIETE_INSTANT_KILL` `COND_SIETE_SNATCH_ATTACK` `COND_SIETE_SNATCH_FAIL_ATTACK` `SCHED_SIETE_CLONE_SUICIDE_IMMEDIATE` `SCHED_SIETE_CLONE_SUICIDE_TRACE_TARGET` `SCHED_SIETE_CLONE_WAIT` `SCHED_SIETE_INSTANT_KILL` `SCHED_SIETE_SNATCH_ATTACK` `SCHED_SIETE_SNATCH_FAIL_ATTACK` `TASK_SIETE_CLONE_SUICIDE_BOMBING` `TASK_SIETE_CLONE_SUICIDE_SET_TARGET` `TASK_SIETE_CLONE_WAIT` `TASK_SIETE_INSTANT_KILL_FINISH` `TASK_SIETE_INSTANT_KILL_PLAY` `TASK_SIETE_INSTANT_KILL_READY` `TASK_SIETE_SNATCH_ATTACK` `TASK_SIETE_SNATCH_FAIL_ATTACK` `TASK_SIETE_SNATCH_RUN` `TASK_SIETE_SNATCH_TRY`

</details>

- ConVars de `siete`: `cc_siete_debug_logging`, `cc_siete_debug_suicide_trace_target`, `cc_siete_snatch_approach_dist`, `cc_siete_snatch_move_time`, `cc_siete_snatch_yaw_speed`, `cc_siete_spirit_launch_ratio`, `cc_siete_spirit_launch_spread_speed`, `cc_siete_spirit_launch_z_bias`, `cc_siete_wind_bais`, `cc_siete_wind_duration`, `cc_siete_wind_max_range`, `cc_siete_wind_velocity`, `siete_attack_combo_05`, `status_siete_snatch_try`, `take_snatch_siete`, `teleport_siete_special_attack`, `title_siete_clone_kill`, `title_siete_snatch`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_04` | principal | 30.7 | falta | 707 | 64 | 3 |
| `4_05` | cita `siete` | 45.6 | falta | 482 | 50 | 3 |

- `4_04`: pontos de spawn `boss_spawn`, `spawn_point_room_01_01`, `spawn_point_room_01_02`, `spawn_point_room_01_03`, `spawn_point_room_01_04`, `spawn_point_room_02_01`, `spawn_point_room_02_02`, `spawn_point_room_02_03`, `spawn_point_room_02_04`, `spawn_point_room_02_after_front_01` e mais 17; gatilhos `kill_story_trigger`, `trig_1`, `trig_before_1`, `trig_bgm`, `trig_bgm_off`, `trig_bgm_on`, `trig_boss`, `trig_break_wall_01`, `trig_break_wall_02`, `trig_break_wall_03` e mais 35.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/siete` | 175 | 175 | 135.4 | — | 15 |
| `models/monster/siete` | 32 | 32 | 27.0 | 10 | — |
| `materials/models/armor/siete` | 35 | 35 | 19.3 | — | 8 |
| `models/player/fiona` | 44 | 44 | 9.6 | 11 | — |
| `models/armor/siete` | 60 | 60 | 9.1 | 14 | — |
| `materials/models/weapon/_monster` | 14 | 14 | 7.5 | — | 3 |
| `models/player/vella` | 20 | 20 | 6.3 | 5 | — |
| `models/_externzhcn/monster` | 10 | 10 | 5.6 | 2 | — |
| `materials/models/player/fiona` | 16 | 16 | 5.4 | — | 2 |
| `models/objects/interactive` | 29 | 29 | 5.2 | 6 | — |
| `models/player/miri` | 20 | 20 | 3.2 | 5 | — |
| `models/weapon/_monster` | 30 | 30 | 2.8 | 5 | — |
| `materials/models/objects/interactive` | 6 | 6 | 1.7 | — | 1 |
| `sound/cutscene/s4_ch1_ep2_ex2_siete_start` | 1 | 1 | 1.2 | — | — |
| `scaleform/loading/banner` | 1 | 1 | 1.0 | — | — |
| `sound/monster/siete` | 17 | 17 | 0.9 | — | — |
| `models/monster/playable` | 2 | 2 | 0.8 | 1 | — |
| `effects/monster/siete` | 104 | 104 | 0.5 | — | — |
| `scaleform/target_monster` | 2 | 2 | 0.1 | — | — |
| `scaleform/item_icon` | 13 | 10 | 0.1 | — | — |
| `scaleform/emotion` | 1 | 1 | 0.0 | — | — |
| `scaleform/mate_portrait` | 1 | 1 | 0.0 | — | — |
| `models/clip` | 13 | 13 | 0.0 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | 1 | — |
| `expressions/monster/siete` | 2 | 2 | 0.0 | — | — |
| `scaleform/skill_icon` | 1 | 1 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `csf` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `monster/siete`, `s4_siete`, `_siete` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 190 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 5 | arquivo novo |
| `scripts/actionstate/common_state_etc.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_interactive_object.txt` | 1 | arquivo novo |
| `scripts/actionstate/common_state_vehicle.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/player_action_state_kay_crossgun.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 25 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/chat_commands.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/doll/doll_entity_data.txt` | 36 | arquivo novo |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 30 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 134 | mesclar no arquivo do 1.69 |
| `scripts/object/object.txt` | 6 | arquivo novo |
| `scripts/player_costume.txt` | 48 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 28 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 233 | arquivo novo |
| `scripts/weapon_chainbase_npc.txt` | 4 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 7 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 107 itens em `ItemClassInfo` do NA com `_siete` no nome: CASHITEM 25, HAIR 19, AVATAR_PACKAGE 13, INNERARMOR 12, AVATAR_PANTS 8, AVATAR_BOOTS 4, AVATAR_GLOVES 4, AVATAR_HELM 4, AVATAR_TUNIC 4, PANTS 4, BOOTS 2, GLOVES 2, HELM 2, TUNIC 2, OBJECT 1, RAREITEM 1.
- Já presentes no laboratório: 5.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 12 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`cash_free_hair_siete_cn_2104 (CASHITEM)`, `mate_create_siete (CASHITEM)`, `mate_create_siete_retrieve (CASHITEM)`, `randomitem_avatar_siete_dvol_female_all_ex_cn (CASHITEM)`, `randomitem_avatar_siete_dvol_female_all_ex_cn_nt (CASHITEM)`, `randomitem_avatar_siete_dvol_female_ex_cn (CASHITEM)`, `randomitem_avatar_siete_dvol_female_ex_cn_nt (CASHITEM)`, `randomitem_avatar_siete_normal_female_all_ex_cn (CASHITEM)`, `randomitem_avatar_siete_normal_female_all_ex_cn_nt (CASHITEM)`, `randomitem_avatar_siete_normal_female_ex_cn (CASHITEM)`, `randomitem_avatar_siete_normal_female_ex_cn_nt (CASHITEM)`, `randomitem_mate_siete_1t (CASHITEM)`, `randomitem_siete_lower_ex_cn (CASHITEM)`, `randomitem_siete_lower_ex_cn_nt (CASHITEM)`, `randomitem_siete_lower_mesh_ex_cn (CASHITEM)`, `randomitem_siete_lower_mesh_ex_cn_nt (CASHITEM)`, `randomitem_siete_vol_lower_ex_cn (CASHITEM)`, `randomitem_siete_vol_lower_ex_cn_nt (CASHITEM)`, `randomitem_siete_vol_lower_mesh_ex_cn (CASHITEM)`, `randomitem_siete_vol_lower_mesh_ex_cn_nt (CASHITEM)`, `select_package_avatar_siete_female_all_cn (CASHITEM)`, `select_package_avatar_siete_female_cn (CASHITEM)`, `select_package_avatar_siete_female_enus (CASHITEM)`, `select_package_avatar_siete_female_rare_kokr (CASHITEM)`, `select_package_siete_avatar_202209_zhtw (CASHITEM)`, `arisha_hair_siete (HAIR)`, `bel_hair_siete (HAIR)`, `calia_hair_siete (HAIR)`, `czern_hair_siete (HAIR)`, `danah_hair_siete (HAIR)`, `delia_hair_siete (HAIR)`, `evy_hair_siete (HAIR)`, `fiona_hair_siete (HAIR)`, `latiya_hair_siete (HAIR)`, `lethor_hair_siete (HAIR)`, `letty_hair_siete (HAIR)`, `lumielle_hair_siete (HAIR)`, `lynn_hair_siete (HAIR)`, `miri_hair_siete (HAIR)`, `miul_hair_siete (HAIR)`, `neamhain_hair_siete (HAIR)`, `sanyaa_hair_siete (HAIR)`, `tessa_hair_siete (HAIR)`, `vella_hair_siete (HAIR)`, `inner_siete_a_dvol_fiona (INNERARMOR)`, `inner_siete_a_dvol_miri (INNERARMOR)`, `inner_siete_a_dvol_vella (INNERARMOR)`, `inner_siete_a_normal_fiona (INNERARMOR)`, `inner_siete_a_normal_miri (INNERARMOR)`, `inner_siete_a_normal_vella (INNERARMOR)`, `inner_siete_b_dvol_fiona (INNERARMOR)`, `inner_siete_b_dvol_miri (INNERARMOR)`, `inner_siete_b_dvol_vella (INNERARMOR)`, `inner_siete_b_normal_fiona (INNERARMOR)`, `inner_siete_b_normal_miri (INNERARMOR)`, `inner_siete_b_normal_vella (INNERARMOR)`, `object_create_siete_chair (OBJECT)`, `sealed_power_siete (RAREITEM)`.

- Roupas de avatar: 37 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep2_ex2_siete` (10 itens): `sealed_power_siete`, `combine_apart1_lower_lv105_milesians_5_1`, `combine_wpart4_lv105_5_1`, `enchant_scroll[SUFFIX:creed]`, `enchant_scroll[SUFFIX:barrier]`, `enchant_scroll[SUFFIX:wish]`, `enchant_scroll[SUFFIX:soul]`, `enchant_scroll[SUFFIX:capture]`, `enchant_scroll[PREFIX:brutal]`, `damascus_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `CustomizePriceInfo` | 166 | sim | sim |
| `EquipItemInfo` | 123 | sim | sim |
| `ItemClassInfo` | 122 | sim | sim |
| `RandomItemV2Recipe_Client` | 107 | **não** | **não** |
| `QuestGroupComponent` | 98 | **não** | **não** |
| `CustomizeItemInfo` | 76 | sim | sim |
| `MonsterDropKeyItemInfo` | 57 | **não** | **não** |
| `DressPointInfo` | 52 | **não** | **não** |
| `ItemClassRarityInfo` | 50 | **não** | **não** |
| `SelectPackageRecipe` | 50 | **não** | **não** |
| `DressPointTooltipInfo` | 39 | **não** | **não** |
| `CustomizeDefaultInfo` | 36 | sim | sim |
| `InventoryAvatarInfo` | 36 | **não** | **não** |
| `DyeableParts` | 32 | sim | sim |
| `RandomItemV2_Client` | 22 | **não** | **não** |
| `CouponShopItemInfo` | 19 | sim | sim |
| `SelectGachaRecipe_Client` | 17 | **não** | **não** |
| `QuestDifficultyInfo` | 16 | sim | sim |
| `SkillRankInfo` | 16 | sim | sim |
| `DressSimulatePromotion` | 14 | **não** | **não** |
| `MateSkillRankInfo` | 14 | **não** | **não** |
| `MonsterInfo` | 14 | sim | sim |
| `QuestGoalInfo` | 12 | sim | sim |
| `SynthesisItemClass` | 12 | sim | sim |
| `SynthesisPackage` | 12 | sim | sim |
| `AttendanceRaceReward` | 6 | **não** | **não** |
| `DoublingScrollQuestInfo` | 6 | **não** | **não** |
| `MissionGuideMissionInfo` | 6 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 4 | **não** | **não** |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `ChainingQuestInfo` | 3 | **não** | **não** |
| `CountryRestrictItemInfo` | 3 | **não** | **não** |
| `QuestInfo` | 3 | sim | sim |
| `StoryGoalInfo` | 3 | sim | sim |
| `FeatureMatrix` | 2 | sim | sim |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `QuestCommonInfo` | 2 | **não** | **não** |
| `QuestGroupInfo` | 2 | **não** | **não** |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `StatusEffectGroupInfo` | 2 | sim | sim |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `CoreBoostQuestInfo` | 1 | **não** | **não** |
| `CraftShopInfo` | 1 | sim | sim |
| `CustomizeCouponInfo` | 1 | sim | sim |
| `Emotion` | 1 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 1 | **não** | **não** |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `MailTradeCondition` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep2_ex2_siete` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 509 chaves em `heroes_text_english.txt` do NA com o conteúdo; 509 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep2-siete`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_siete` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
