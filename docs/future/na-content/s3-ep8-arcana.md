# S3 EP8 extra — Arcana (Jardin)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 95.
- **Fases do NA neste conteúdo:** 1 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_arcana`.
- **Mapas novos (BSP):** 2 (24.9 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 759 (189.1 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep8_extra_arcana` | Iron Fist | Jardin | 95 | 37 | sim | 1–4 | S3EP8_EX&&!S4EP4 / S3EP8_EX&&S4EP4 | falta |

- **Região no quadro do barco (`QuestSet`):** 37 = "Jardin" (Lv. 95 - 100). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep8_extra_arcana_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep8_extra_arcana` | 652100 | `kill npc_arcana general` | 1 | principal | 2400000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep8_extra_arcana` | 652101 | `weakpoint_break npc_arcana general` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep8_extra_arcana` | 652102 | `arcana_prison_success` | 1 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 12 linhas no NA para 2 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_arcana` | `general` | Arcana | **não** (só no NA) | **não** | `models/monster/arcana/arcana.mdl` (falta) | nv 95, HP 13000000, ATK 20700, DEF 19000 (4 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 10 arquivos `.txt`, 92 eventos `AE_*` distintos; 34 não existem em nenhum DLL do 1.69:
  - próprios do chefe (22): `AE_ARCANA_ABSORB_MINIGAME_START`, `AE_ARCANA_ABSORB_MODE`, `AE_ARCANA_ABSORB_TARGET_SNATCH_MOTION`, `AE_ARCANA_ABSORB_WALL_CREATE`, `AE_ARCANA_ABSORB_WALL_INFO`, `AE_ARCANA_GUARD_END`, `AE_ARCANA_GUARD_START`, `AE_ARCANA_HITSLOW_END`, `AE_ARCANA_HITSLOW_START`, `AE_ARCANA_INFIGHTER_BREAK_END`, `AE_ARCANA_INFIGHTER_BREAK_START`, `AE_ARCANA_INFIGHTER_INFO`, `AE_ARCANA_MINIGAME_FAIL`, `AE_ARCANA_SHOOTING_BEGIN`, `AE_ARCANA_SHOOTING_CAMERA_END`, `AE_ARCANA_SHOOTING_CAMERA_MOVE`, `AE_ARCANA_SHOOTING_END`, `AE_ARCANA_SHOOTING_KICK_INFO`, `AE_ARCANA_SHOOTING_START`, `AE_ARCANA_SHOOTING_TARGET_CHANGE` e mais 2;
  - genéricos do NA (12): `AE_ADD_ACCUM_STATUS_EFFECT`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_DETACH_ALL_ENTITY`, `AE_MATE_TELEPORT_ENEMY`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_SCALE_BONE_ONCE`, `AE_SCALE_BONE_ONCE_ONLY`, `AE_WEAKPOINT_EVENT`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `arcana` | 33 | ACT 6, AE 22, COND 1, SCHED 1, TASK 3 | 9 | `CNPC_Arcana`, `DT_NPC_ARCANA` |

<details><summary>Símbolos de <code>arcana</code> (33)</summary>

`ACT_ARCANA_ABSORB_BEGIN` `ACT_ARCANA_ABSORB_DURING` `ACT_ARCANA_ABSORB_END` `ACT_ARCANA_ABSORB_END_FAIL` `ACT_ARCANA_SHOOTING_CLEAR` `ACT_ARCANA_WEAK_BROKEN` `AE_ARCANA_ABSORB_MINIGAME_START` `AE_ARCANA_ABSORB_MODE` `AE_ARCANA_ABSORB_TARGET_SNATCH_MOTION` `AE_ARCANA_ABSORB_WALL_CREATE` `AE_ARCANA_ABSORB_WALL_INFO` `AE_ARCANA_GUARD_END` `AE_ARCANA_GUARD_START` `AE_ARCANA_HITSLOW_END` `AE_ARCANA_HITSLOW_START` `AE_ARCANA_INFIGHTER_BREAK_END` `AE_ARCANA_INFIGHTER_BREAK_START` `AE_ARCANA_INFIGHTER_INFO` `AE_ARCANA_MINIGAME_FAIL` `AE_ARCANA_SHOOTING_BEGIN` `AE_ARCANA_SHOOTING_CAMERA_END` `AE_ARCANA_SHOOTING_CAMERA_MOVE` `AE_ARCANA_SHOOTING_END` `AE_ARCANA_SHOOTING_KICK_INFO` `AE_ARCANA_SHOOTING_START` `AE_ARCANA_SHOOTING_TARGET_CHANGE` `AE_ARCANA_START_LOOKAT_TARGET` `AE_ARCANA_STOP_LOOKAT_TARGET` `COND_ARCANA_ABSORB_MODE` `SCHED_ARCANA_ABSORB_MODE` `TASK_ARCANA_ABSORB_BEGIN` `TASK_ARCANA_ABSORB_DURING` `TASK_ARCANA_ABSORB_END`

</details>

- ConVars de `arcana`: `arcana_broken_success`, `arcana_escape_success`, `arcana_infighter`, `arcana_kick_success`, `arcana_prison_success`, `arcana_reconnet_shooting_mode`, `arcana_shooting_mode`, `arcana_target_input`, `cc_arcana_infighter_attack_effect`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_25` | principal | 8.3 | falta | 192 | 14 | 2 |
| `3_25_ending` | principal | 16.6 | falta | 257 | 19 | 0 |
| `3_25_screenshot` | cita `arcana` | 16.3 | falta | 231 | 18 | 0 |
| `3_26e` | cita `arcana` | 35.2 | falta | 487 | 36 | 2 |
| `3_27a` | cita `arcana` | 11.3 | falta | 763 | 45 | 2 |
| `ft_c` | cita `arcana` | 31.2 | falta | 795 | 33 | 2 |
| `hw_s3_6` | evento/cutscene | 8.3 | falta | 193 | 15 | 0 |
| `hw_s3c` | evento/cutscene | 29.4 | falta | 484 | 71 | 0 |

- `3_25`: pontos de spawn `boss_spawn`, `spawnpoint_arcana`, `spawnpoint_arcana_inner`; gatilhos `trig_arcana_shooter_05`, `trig_arcana_start`, `trig_boss`, `trig_equalquest`, `trig_hurt_enable`, `trig_raid_teleport_assist`, `trig_shield_clip`, `trig_water_green`, `trig_water_purple`, `trigger_skip_cutscene` e mais 1.
- `3_25_ending`: pontos de spawn `boss_spawn`, `spawnpoint_arcana`, `spawnpoint_arcana_inner`; gatilhos `trig_arcana_shooter_01`, `trig_arcana_shooter_02`, `trig_arcana_shooter_03`, `trig_arcana_shooter_04`, `trig_arcana_shooter_05`, `trig_arcana_start`, `trig_boss`, `trig_hurt_enable`, `trig_start_story`, `trig_water_green` e mais 5.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/pet/arcana` | 105 | 105 | 50.9 | — | — |
| `materials/models/monster/arcana` | 130 | 130 | 30.6 | — | 5 |
| `models/monster/arcana` | 41 | 41 | 30.4 | 1 | — |
| `materials/models/armor/arcana` | 38 | 38 | 18.1 | — | — |
| `models/pet/arcana` | 66 | 66 | 17.6 | 16 | — |
| `sound/monster/arcana` | 38 | 38 | 12.3 | — | — |
| `sound/cutscene/s3_ch2_ex_arcana` | 1 | 1 | 5.3 | — | — |
| `models/weapon/_monster` | 20 | 20 | 5.3 | 1 | — |
| `models/armor/arcana` | 46 | 46 | 3.4 | 2 | — |
| `materials/models/weapon/_monster` | 5 | 5 | 2.8 | — | — |
| `materials/models/player/fiona` | 3 | 3 | 2.7 | — | — |
| `models/monster/playable` | 8 | 8 | 2.4 | 2 | — |
| `materials/models/objects/interactive` | 19 | 19 | 1.7 | — | 1 |
| `models/objects/interactive` | 20 | 20 | 1.7 | 5 | — |
| `sound/pet` | 32 | 32 | 1.1 | — | — |
| `scaleform/loading/banner` | 1 | 1 | 0.6 | — | — |
| `models/player/miri` | 4 | 4 | 0.4 | 1 | — |
| `models/player/vella` | 4 | 4 | 0.4 | 1 | — |
| `models/player/fiona` | 4 | 4 | 0.4 | 1 | — |
| `effects/monster/arcana` | 85 | 85 | 0.4 | — | — |
| `scaleform/target_monster` | 3 | 3 | 0.2 | — | — |
| `scaleform/item_icon` | 27 | 21 | 0.1 | — | — |
| `effects/pet/arcana` | 38 | 38 | 0.1 | — | — |
| `materials/vgui/pattern` | 4 | 4 | 0.1 | — | — |
| `scaleform/mate_portrait` | 1 | 1 | 0.0 | — | — |
| `effects` | 7 | 7 | 0.0 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |
| `models/clip` | 8 | 8 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `scaleform/skill_icon` | 1 | 1 | 0.0 | — | — |
| `csf` | 2 | 2 | 0.0 | — | — |
| `expressions/monster/arcana` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `arcana` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 283 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 10 | arquivo novo |
| `scripts/actionstate/common_state_movement.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_movement_achel.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_arisha.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_movement_arisha_ex.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_movement_bel.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_calia.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_czern.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_danah.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_ex.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_movement_fiona.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_grimden.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_hurk.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_kael.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_kalok.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_movement_kalok_ex.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_movement_kay.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_movement_kay_ex.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_movement_latiya.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_lumielle.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_lynn.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_miul.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_neamhain.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_sanyaa.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_sou.txt` | 4 | arquivo novo |
| `scripts/actionstate/common_state_movement_tessa.txt` | 4 | arquivo novo |
| `scripts/animating_area_attack.txt` | 107 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 132 | mesclar no arquivo do 1.69 |
| `scripts/heropath/heropath_guide_common.txt` | 1 | arquivo novo |
| `scripts/npc_variations.txt` | 1010 | mesclar no arquivo do 1.69 |
| `scripts/pet/petinfo.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 23 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 182 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 314 | arquivo novo |
| `scripts/status_effect.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_meleebase.txt` | 8 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 75 itens em `ItemClassInfo` do NA com `_arcana` no nome: CASHITEM 22, AVATAR_PACKAGE 9, RAREITEM 6, AVATAR_BOOTS 3, AVATAR_GLOVES 3, AVATAR_HELM 3, AVATAR_PANTS 3, AVATAR_TUNIC 3, BOOTS 3, GLOVES 3, HELM 3, INNERARMOR 3, PANTS 3, TUNIC 3, ETC 2, PATTERN 2, EPAULET 1.
- Já presentes no laboratório: 0.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 15 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`mate_create_arcana (CASHITEM)`, `mate_create_arcana_act (CASHITEM)`, `mate_create_arcana_period (CASHITEM)`, `mate_create_arcana_retrieve (CASHITEM)`, `package_arcana_a_201901_cn (CASHITEM)`, `package_arcana_b_201901_cn (CASHITEM)`, `pet_create_arcana (CASHITEM)`, `pet_create_arcana_bath (CASHITEM)`, `pet_create_arcana_bath_rare (CASHITEM)`, `pet_create_arcana_red (CASHITEM)`, `randomitem_arcana_1t (CASHITEM)`, `randomitem_arcana_bath_1t (CASHITEM)`, `randomitem_arcana_bath_rare_1t (CASHITEM)`, `randomitem_arcana_red_1t (CASHITEM)`, `randomitem_mate_arcana_1t (CASHITEM)`, `randomitem_mate_arcana_1t_2207_kokr (CASHITEM)`, `randomitem_mate_arcana_2p (CASHITEM)`, `randomitem_pattern_etc_arcana (CASHITEM)`, `randomitem_pattern_etc_arcana_cntw (CASHITEM)`, `select_package_avatar_arcana_rare_female_enus (CASHITEM)`, `select_package_pet_arcana_202305_zhtw (CASHITEM)`, `select_package_pet_arcana_enus (CASHITEM)`, `event_ready_arcana_2017_kokr_epaulet (EPAULET)`, `event_ready_arcana_2017_kokr_enhance_stone (ETC)`, `instruction_event_ready_arcana_2017_kokr (ETC)`, `inner_exclusive_arcana_bel (INNERARMOR)`, `inner_exclusive_arcana_fiona (INNERARMOR)`, `inner_exclusive_arcana_vella (INNERARMOR)`, `pattern_etc_arcana (PATTERN)`, `pattern_mate_arcana_cn (PATTERN)`, `questitem_s3e08_ex_arcana_01 (RAREITEM)`, `randomitem_arcana_title_1t (RAREITEM)`, `randomitem_event_ready_arcana_2017_kokr (RAREITEM)`, `randomitem_pattern_mate_arcana_cn (RAREITEM)`, `randomitem_pattern_mate_arcana_cn_1t (RAREITEM)`, `storyitem_s3e08_ex_arcana_01 (RAREITEM)`.

- Roupas de avatar: 24 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep8_extra_arcana` (23 itens): `spellbook_material_fomorbook_s3ep7`, `combine_wpart2_lv95_5_1`, `combine_wpart3_lv95_5_1`, `combine_wpart4_lv95_5_1`, `combine_wpart5_lv95_5_1`, `combine_apart2_lv95_5_1`, `combine_apart3_lv95_5_1`, `enchant_scroll[PREFIX:remember]`, `enchant_scroll[PREFIX:repeatsay]`, `enchant_scroll[PREFIX:time]`, `enchant_scroll[PREFIX:injustice]`, `enchant_scroll[PREFIX:justice]`, `enchant_scroll[SUFFIX:expedition]`, `enchant_scroll[SUFFIX:echo]`, `enchant_scroll[SUFFIX:stigma]`, `enchant_scroll[SUFFIX:judgment]`, `enchant_scroll[SUFFIX:convict]`, `enchant_scroll[PREFIX:fresh]`, `enchant_scroll[PREFIX:undead]`, `enchant_scroll[PREFIX:underseal]`, `enchant_scroll[PREFIX:delicate]`, `enchant_scroll[SUFFIX:truth]`, `randomitem_heromode_box`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 244 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 142 | **não** | **não** |
| `CouponShopItemInfo` | 90 | sim | sim |
| `SelectPackageRecipe` | 85 | **não** | **não** |
| `EnhanceStatInfo` | 81 | sim | sim |
| `ItemClassInfo` | 78 | sim | sim |
| `RandomItemV2Recipe_Client` | 75 | **não** | **não** |
| `ItemClassRarityInfo` | 61 | **não** | **não** |
| `EquipItemInfo` | 48 | sim | sim |
| `SelectGachaRecipe_Client` | 45 | **não** | **não** |
| `EqualQuestDifficulty` | 37 | **não** | **não** |
| `InventoryAvatarInfo` | 35 | **não** | **não** |
| `CustomizeDefaultInfo` | 28 | sim | sim |
| `DressPointInfo` | 25 | **não** | **não** |
| `DyeableParts` | 24 | sim | sim |
| `RandomItemV2_Client` | 24 | **não** | **não** |
| `SkillRankInfo` | 16 | sim | sim |
| `EnhanceInfo` | 15 | sim | sim |
| `QuestDifficultyInfo` | 15 | sim | sim |
| `MonsterInfo` | 13 | sim | sim |
| `DressPointTooltipInfo` | 11 | **não** | **não** |
| `QuestGoalInfo` | 10 | sim | sim |
| `CountryRestrictItemInfo` | 9 | **não** | **não** |
| `StoryGoalInfo` | 8 | sim | sim |
| `TitleInfo` | 7 | sim | sim |
| `MailTradeCondition` | 6 | **não** | **não** |
| `TitleGoalInfo` | 6 | sim | sim |
| `QuestInfo` | 5 | sim | sim |
| `StatusEffectGroupInfo` | 5 | sim | sim |
| `SynthesisPackage` | 5 | sim | sim |
| `Cashshop_PreviewInfo` | 4 | sim | sim |
| `PetInfo` | 4 | sim | sim |
| `DressSimulatePromotion` | 3 | **não** | **não** |
| `QuestCommonInfo` | 3 | **não** | **não** |
| `QuestGroupInfo` | 3 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 3 | **não** | **não** |
| `ChainBattleInfo` | 2 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 2 | **não** | **não** |
| `MirageTowerMonsterInfo_Client` | 2 | **não** | **não** |
| `PatternInfo` | 2 | sim | sim |
| `PatternInfoV2` | 2 | **não** | **não** |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `StoryTagDisplayInfo` | 2 | **não** | **não** |
| `TodayMissionAllClearReward` | 2 | **não** | **não** |
| `HeroPathProgressInfo` | 2 | **não** | **não** |
| `CouponShopVersionInfo` | 1 | sim | sim |
| `EqualQuestInfo` | 1 | sim | sim |
| `EventNotify` | 1 | sim | sim |
| `FeatureMatrix` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep8_extra_arcana` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 279 chaves em `heroes_text_english.txt` do NA com o conteúdo; 279 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep8-arcana`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_arcana` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.

## 12. O que foi preparado (24/12/2026)

Conteúdo `s3-ep8-arcana` (a raid e Hidden Path); nada foi jogado no cliente. Roteiro: N95-9a, N95-9c e N95-9d.

- **Do NA:** fase, objetivos, EXP, atributos da Arcana e da parede `npc_soul_absorb` (HP pela proporção do Lugh: 5.462.185 e 3.361), títulos 421180–421184, os efeitos `infighter_player` (1 a 3), `confinement_player` e `arcana_def_weakness`, os tipos `tie_up` e `arcana_infighter`, e as ações `TakeSnatchArcana` e `TakeSnatchFallingArcana` nos oito `common_state_movement*.txt`. As duas animações dessas ações o 1.69 já tem.
- **`As_Cond_Only_Kick` da Fiona:** vai pelo conteúdo `s3-linkrope`, que é quem troca os roteiros de ação dela. O NA só tem a condição no roteiro comum; nós a pusemos também no `_ex`, que o 1.69 usa.
- **Eventos da luta:** `arcana_prison_success` é objetivo da fase; `arcana_escape_success`, `arcana_kick_success` e `arcana_broken_success` são objetivos de título.
- **Região 37 (Jardin):** o filme do quadro do NA para na 36. A área é uma cópia da de Donegal, ao lado dela (`gfx_patch.with_board_region`).
- **Reconstrução:** Hidden Path usa os mapas e as salas de `3_22e` e `3_22f`; pesos de drop; raid para 8 e revelada no quadro.
- **Fora:** roupas, pet e companheira da Arcana (itens de loja paga).
