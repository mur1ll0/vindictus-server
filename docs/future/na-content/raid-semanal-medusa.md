# Raid semanal — Medusa e Jormungandr

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 120.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_jormungandr`, `npc_medusa`.
- **Mapas novos (BSP):** 1 (38.3 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 1006 (456.5 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_weekly_raid_medusa` | The Watcher's Temple | Space Time Distortion | 120 | 9900 | sim | 1–8 | WeeklyRaid_lv3 | falta |

- **Região no quadro do barco (`QuestSet`):** 9900 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_weekly_raid_medusa` | 1000200 | `kill npc_medusa general` | 1 | principal | 2054000 | 1200000 | — |
| `quest_weekly_raid_medusa` | 1000201 | `hardcore_fail` | 1 | principal | 0 | 0 | — |

- `QuestDifficultyInfo`: 3 linhas no NA para 1 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_medusa` | `general` | Watcher Jordra | **não** (só no NA) | **não** | `models/monster/medusa/medusa.mdl` (falta) | nv 120, HP 327888000, ATK 40000, DEF 45000 (1 linhas) | 0 |
| `npc_jormungandr` | `*` | — | **não** (só no NA) | **não** | `models/monster/jormungandr/jormungandr.mdl` (falta) | nv 120, HP 500888000, ATK 40000, DEF 45000 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 15 arquivos `.txt`, 95 eventos `AE_*` distintos; 29 não existem em nenhum DLL do 1.69:
  - próprios do chefe (12): `AE_JORMUNGANDR_APPEAR_MEDUSA`, `AE_JORMUNGANDR_DISAPPEAR_MEDUSA`, `AE_MEDUSA_CREATE_SAFE_ZONE`, `AE_MEDUSA_DISAPPEAR_AND_PAUSE_AI`, `AE_MEDUSA_ENABLE_SNAKE_ATTACK`, `AE_MEDUSA_INSTANT_KILL_DISABLE`, `AE_MEDUSA_INSTANT_KILL_ENABLE`, `AE_MEDUSA_INSTANT_KILL_EXECUTE`, `AE_MEDUSA_INSTANT_KILL_PETRIFY_VICTIM`, `AE_MEDUSA_REMOVE_SAFE_ZONE`, `AE_MEDUSA_SNAKE_MINIGAME_END`, `AE_MEDUSA_SNAKE_MINIGAME_START`;
  - genéricos do NA (17): `AE_ATTACH_ANIMATING_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CL_EYE_TARGET_CUSTOM_DISABLE`, `AE_CL_EYE_TARGET_CUSTOM_ENABLE`, `AE_DETACH_ANIMATING_PROP`, `AE_FLEX_SET_BLINK_ENABLE`, `AE_FORCE_START_TOUCH_TRIGGER`, `AE_MATE_TELEPORT_ENEMY`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_NPC_TELEPORT_TO_ENTITY`, `AE_SV_NPC_SCREEN_FADE_IN`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`, `AE_WEAPON_PLAY_SEQUENCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `medusa` | 19 | AE 14, COND 1, SCHED 1, TASK 3 | 12 | `CNPC_Medusa`, `DT_MEDUSA_MINIGAME_STATE`, `DT_NPC_Medusa` |

<details><summary>Símbolos de <code>medusa</code> (19)</summary>

`AE_JORMUNGANDR_APPEAR_MEDUSA` `AE_JORMUNGANDR_DISAPPEAR_MEDUSA` `AE_MEDUSA_APPEAR_AND_RESUME_AI` `AE_MEDUSA_CREATE_SAFE_ZONE` `AE_MEDUSA_DISABLE_SNAKE_ATTACK` `AE_MEDUSA_DISAPPEAR_AND_PAUSE_AI` `AE_MEDUSA_ENABLE_SNAKE_ATTACK` `AE_MEDUSA_INSTANT_KILL_DISABLE` `AE_MEDUSA_INSTANT_KILL_ENABLE` `AE_MEDUSA_INSTANT_KILL_EXECUTE` `AE_MEDUSA_INSTANT_KILL_PETRIFY_VICTIM` `AE_MEDUSA_REMOVE_SAFE_ZONE` `AE_MEDUSA_SNAKE_MINIGAME_END` `AE_MEDUSA_SNAKE_MINIGAME_START` `COND_MEDUSA_INSTANT_KILL` `SCHED_MEDUSA_INSTANT_KILL` `TASK_MEDUSA_INSTANT_KILL_END` `TASK_MEDUSA_INSTANT_KILL_START` `TASK_MEDUSA_PLAY_INSTANT_KILL_SEQUENCE`

</details>

- ConVars de `medusa`: `cc_medusa_appear`, `cc_medusa_disappear`, `cc_medusa_on_end_ending_cutscene`, `cl_medusa_depetrify`, `medusa2_attack_kill_end`, `medusa_freeze_player`, `medusa_safe_zone_circle_radius`, `medusa_safe_zone_filter_dist`, `medusa_snake_stone_throw`, `medusa_test_server_ending`, `sv_medusa_minigame_on_finished`, `take_snatch_medusa`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `w03` | principal | 38.3 | falta | 553 | 49 | 3 |
| `start_2024_medusa` | evento/cutscene | 12.4 | falta | 392 | 33 | 0 |

- `w03`: pontos de spawn `spawnpoint_actor_bone_snake_a`, `spawnpoint_actor_bone_snake_b`, `spawnpoint_actor_bone_snake_small_a`, `spawnpoint_actor_bone_snake_small_b`, `spawnpoint_actor_jormungandr`, `spawnpoint_actor_jormungandr2`, `spawnpoint_actor_medusa`, `spawnpoint_actor_medusa2`, `spawnpoint_actor_medusa3`, `spawnpoint_boss` e mais 3; gatilhos `trig_boss`, `trig_boss_bgm`, `trig_freeze_phase1`, `trig_medusa_effect_off`, `trig_medusa_effect_on`, `trig_medusa_end`, `trig_medusa_phase3`, `trig_medusa_phase5`, `trig_medusa_phase6`, `trig_medusa_start` e mais 20.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/medusa` | 151 | 151 | 191.9 | — | 16 |
| `materials/models/armor/2025_medusa` | 47 | 47 | 71.5 | — | 6 |
| `models/monster/medusa` | 69 | 69 | 69.5 | 18 | — |
| `materials/models/weapon/_monster` | 21 | 21 | 21.3 | — | 8 |
| `models/armor/2025_medusa` | 100 | 100 | 17.9 | 25 | — |
| `materials/models/monster/jormungandr` | 9 | 9 | 12.7 | — | — |
| `materials/models/objects/interactive` | 15 | 15 | 11.4 | — | 1 |
| `models/rear/medusa_snake` | 16 | 16 | 10.1 | 4 | — |
| `models/weapon/_monster` | 78 | 78 | 7.6 | 16 | — |
| `sound/cutscene/s4_ch1_ep10_weeklyraid03_medusa` | 5 | 5 | 6.2 | — | — |
| `models/monster/jormungandr` | 13 | 13 | 5.8 | 4 | — |
| `sound/monster/medusa` | 39 | 39 | 3.6 | — | — |
| `models/player/miri` | 12 | 12 | 3.3 | 3 | — |
| `models/player/vella` | 12 | 12 | 3.3 | 3 | — |
| `models/player/fiona` | 12 | 12 | 3.3 | 3 | — |
| `materials/models/rear/medusa_snake` | 4 | 4 | 3.3 | — | 1 |
| `models/objects/interactive` | 12 | 12 | 2.9 | 3 | — |
| `materials/models/player/fiona` | 4 | 4 | 2.7 | — | 1 |
| `effects/monster/medusa` | 269 | 269 | 2.6 | — | — |
| `models/armor/2025_medusa_test` | 4 | 4 | 1.8 | 1 | — |
| `scaleform` | 2 | 2 | 1.0 | — | — |
| `materials/effects/ey_test` | 5 | 5 | 0.8 | — | — |
| `materials/effects` | 8 | 8 | 0.5 | — | — |
| `materials/effects/yj_test` | 4 | 4 | 0.5 | — | — |
| `scaleform/item_icon` | 43 | 38 | 0.2 | — | — |
| `scaleform/herojump_challenge` | 1 | 1 | 0.2 | — | — |
| `scaleform/status_effect_icon` | 22 | 22 | 0.1 | — | — |
| `scaleform/pattern_preview` | 1 | 1 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.1 | 1 | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `effects/avatar/2025_medusa` | 8 | 8 | 0.1 | — | — |
| `materials/vgui/pattern` | 2 | 2 | 0.1 | — | — |
| `scaleform/mate_portrait` | 1 | 1 | 0.0 | — | — |
| `expressions/monster/medusa` | 4 | 4 | 0.0 | — | — |
| `csf` | 7 | 7 | 0.0 | — | — |
| `scripts/monster` | 1 | 1 | 0.0 | — | — |
| `models/clip` | 4 | 4 | 0.0 | — | — |
| `scaleform/skill_icon` | 1 | 1 | 0.0 | — | — |
| `models/objects/start` | 1 | 1 | 0.0 | 1 | — |
| `effects/monster/morgant` | 1 | 1 | 0.0 | — | — |
| `effects/pet/medusa` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `medusa` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 178 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 77 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/cn_mdlcensor_info.txt` | 3 | arquivo novo |
| `scripts/game_sounds_heroes_cutscene.txt` | 10 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 68 | mesclar no arquivo do 1.69 |
| `scripts/item_data.txt` | 32 | mesclar no arquivo do 1.69 |
| `scripts/monster/medusa.txt` | 13 | arquivo novo |
| `scripts/npc_variations.txt` | 172 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 68 | mesclar no arquivo do 1.69 |
| `scripts/practice_mode.txt` | 7 | arquivo novo |
| `scripts/projectile.txt` | 71 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 192 | arquivo novo |
| `scripts/status_effect.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_meleebase.txt` | 30 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 100 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 128 itens em `ItemClassInfo` do NA com `_medusa` no nome: CASHITEM 27, ARTIFACT 16, AVATAR_HELM 16, INNERARMOR 9, AVATAR_BOOTS 8, AVATAR_GLOVES 8, AVATAR_PACKAGE 8, AVATAR_PANTS 8, AVATAR_TUNIC 8, RAREITEM 7, HELM 4, BOOTS 2, GLOVES 2, PANTS 2, TUNIC 2, PATTERN 1.
- Já presentes no laboratório: 3.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 12 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`artifact_atk_up_Medusa_01 (ARTIFACT)`, `artifact_atk_up_Medusa_02 (ARTIFACT)`, `artifact_atk_up_Medusa_03 (ARTIFACT)`, `artifact_atk_up_Medusa_04 (ARTIFACT)`, `artifact_move_speed_Medusa_01 (ARTIFACT)`, `artifact_move_speed_Medusa_02 (ARTIFACT)`, `artifact_move_speed_Medusa_03 (ARTIFACT)`, `artifact_move_speed_Medusa_04 (ARTIFACT)`, `artifact_sp_recovery_Medusa_01 (ARTIFACT)`, `artifact_sp_recovery_Medusa_02 (ARTIFACT)`, `artifact_sp_recovery_Medusa_03 (ARTIFACT)`, `artifact_sp_recovery_Medusa_04 (ARTIFACT)`, `artifact_vampiric_Medusa_01 (ARTIFACT)`, `artifact_vampiric_Medusa_02 (ARTIFACT)`, `artifact_vampiric_Medusa_03 (ARTIFACT)`, `artifact_vampiric_Medusa_04 (ARTIFACT)`, `mate_create_medusa (CASHITEM)`, `mate_create_medusa_retrieve (CASHITEM)`, `mate_create_medusa_retrieve_zhcn (CASHITEM)`, `mate_create_medusa_zhcn (CASHITEM)`, `randomitem_avatar_medusa_dvol_fm_ex_cn (CASHITEM)`, `randomitem_avatar_medusa_dvol_fm_ex_cn_nt (CASHITEM)`, `randomitem_avatar_medusa_dvol_head2_ex_cn (CASHITEM)`, `randomitem_avatar_medusa_dvol_head2_ex_cn_nt (CASHITEM)`, `randomitem_avatar_medusa_dvol_head_ex_cn (CASHITEM)`, `randomitem_avatar_medusa_dvol_head_ex_cn_nt (CASHITEM)`, `randomitem_avatar_medusa_female_ex_cn (CASHITEM)`, `randomitem_avatar_medusa_female_ex_cn_nt (CASHITEM)`, `randomitem_avatar_medusa_head2_ex_cn_nt (CASHITEM)`, `randomitem_avatar_medusa_head_ex_cn_nt (CASHITEM)`, `randomitem_avatar_medusa_normal_head2_ex_cn (CASHITEM)`, `randomitem_avatar_medusa_normal_head_ex_cn (CASHITEM)`, `randomitem_mate_medusa_1t (CASHITEM)`, `randomitem_mate_medusa_1t_cn (CASHITEM)`, `select_package_avatar_medusa_female_cn (CASHITEM)`, `select_package_avatar_medusa_female_cn_nt (CASHITEM)`, `select_package_avatar_medusa_mileage (CASHITEM)`, `select_package_mate_medusa_2507_kokr (CASHITEM)`, `select_package_mate_medusa_2507_kokr_ac (CASHITEM)`, `select_package_medusa_dvol_head_cn_all_nt (CASHITEM)`, `select_package_medusa_dvol_lower_cn_all (CASHITEM)`, `select_package_medusa_normal_head_cn_all (CASHITEM)`, `select_package_medusa_normal_head_cn_all_nt (CASHITEM)`, `inner_medusa_bp_fiona (INNERARMOR)`, `inner_medusa_bp_miri (INNERARMOR)`, `inner_medusa_bp_vella (INNERARMOR)`, `inner_medusa_dvol_fiona (INNERARMOR)`, `inner_medusa_dvol_miri (INNERARMOR)`, `inner_medusa_dvol_vella (INNERARMOR)`, `inner_medusa_normal_fiona (INNERARMOR)`, `inner_medusa_normal_miri (INNERARMOR)`, `inner_medusa_normal_vella (INNERARMOR)`, `pattern_big_medusa_cn (PATTERN)`, `mana_ep3_Medusa (RAREITEM)`, `quest_ticket_weeklyraid_Medusa (RAREITEM)`, `quest_ticket_weeklyraid_Medusa_acc (RAREITEM)`, `randomitem_medusa_cash_2508_cn (RAREITEM)`, `randomitem_medusa_pre_cash_2508_cn (RAREITEM)`, `select_package_event_medusa_artifact (RAREITEM)`, `weekly_Medusa_stamp (RAREITEM)`.

- Roupas de avatar: 56 itens (cosmético; fora do primeiro corte).

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `RandomItemV2Recipe_Client` | 201 | **não** | **não** |
| `ItemClassInfo` | 166 | sim | sim |
| `MateSkillRankInfo` | 152 | **não** | **não** |
| `EquipItemInfo` | 147 | sim | sim |
| `DressPointInfo` | 124 | **não** | **não** |
| `CustomizeDefaultInfo` | 107 | sim | sim |
| `DyeableParts` | 93 | sim | sim |
| `StatusEffectGroupInfo` | 53 | sim | sim |
| `InventoryAvatarInfo` | 48 | **não** | **não** |
| `DressPointTooltipInfo` | 43 | **não** | **não** |
| `SelectPackageRecipe` | 40 | **não** | **não** |
| `RandomItemV2_Client` | 24 | **não** | **não** |
| `CouponShopItemInfo` | 20 | sim | sim |
| `TrainingGroundUsableItemInfo` | 20 | **não** | **não** |
| `SynthesisPackage` | 18 | sim | sim |
| `EquipGiveItemClassInfo` | 16 | **não** | **não** |
| `EquipSharingItemClassInfo` | 16 | **não** | **não** |
| `ShadowRaidUsableItemInfo` | 16 | **não** | **não** |
| `SkillRankInfo` | 16 | sim | sim |
| `SuicideSquadUsableItem` | 16 | **não** | **não** |
| `WeeklyRaidUsableItem` | 16 | **não** | **não** |
| `SynthesisItemClass` | 12 | sim | sim |
| `WeeklyRaidManaExtractionInfo` | 12 | **não** | **não** |
| `WeeklyRaidManaInjectionInfo` | 12 | **não** | **não** |
| `QuestGroupComponent` | 10 | **não** | **não** |
| `MonsterInfo` | 4 | sim | sim |
| `QuestBonusSailingInfo` | 4 | **não** | **não** |
| `QuestRestrictInfo` | 4 | **não** | **não** |
| `QuestDifficultyInfo` | 3 | sim | sim |
| `FeatureMatrix` | 2 | sim | sim |
| `HeroJumpChallengeInfo` | 2 | **não** | **não** |
| `MateInfo` | 2 | **não** | **não** |
| `QuestGoalInfo` | 2 | sim | sim |
| `TitleInfo` | 2 | sim | sim |
| `WeeklyRaidTicketInfo` | 2 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `CoreBoostQuestInfo` | 1 | **não** | **não** |
| `CountryRestrictItemInfo` | 1 | **não** | **não** |
| `CouponShopVersionInfo` | 1 | sim | sim |
| `HeroJumpRecommendQuestInfo` | 1 | **não** | **não** |
| `HeroJumpRewardInfo` | 1 | **não** | **não** |
| `OpenDialogByItem` | 1 | **não** | **não** |
| `PatternInfoV2` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestCountSharingGroupInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `SkillInfo` | 1 | sim | sim |
| `StartMovieInfo` | 1 | **não** | **não** |
| `StartMovieSetting` | 1 | **não** | **não** |
| `TitleGoalInfo` | 1 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_weekly_raid_medusa` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 435 chaves em `heroes_text_english.txt` do NA com o conteúdo; 435 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/raid-semanal-medusa`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_jormungandr` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
