# S4 EP3 — Epona

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 105.
- **Fases do NA neste conteúdo:** 3.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_epona`, `npc_ragnahim`, `npc_vanguard_two_hand`.
- **Mapas novos (BSP):** 1 (45.6 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 730 (489.7 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep3_epona` | Ladaton Bridge | Taratha Royal Castle | 105 | 43 | sim | 1–4 | S4EP3&&!S4EP9 / S4EP3&&S4EP9 | falta |
| `quest_s4_ep3_story01` | Undying Knight | Taratha Royal Castle | 105 | 43 | não | 1–1 | S4EP3 | falta |
| `quest_s4_ep3_story02_suicide` | Paradise Crossed | Taratha Royal Castle | 105 | 43 | não | 1–1 | SuicideSquad_lv4 | falta |

- **Região no quadro do barco (`QuestSet`):** 43 = "Taratha Royal Castle" (Lv. 105 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep3_epona` | 662300 | `kill npc_epona general` | 1 | principal | 2800000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep3_epona` | 662301 | `weakpoint_break npc_epona general` | 1 | bônus | 0 | 19900 | — |
| `quest_s4_ep3_epona` | 662302 | `player_dead` | 1 | bônus | 0 | 19900 | — |
| `quest_s4_ep3_story01` | 662400 | `kill npc_vanguard_two_hand general` | 1 | principal | 1499200 | 0 | — |
| `quest_s4_ep3_story02_suicide` | 662500 | `kill npc_ragnahim story_boss` | 1 | principal | 1499200 | 0 | — |

- `QuestDifficultyInfo`: 19 linhas no NA para 3 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_epona` | `general` | Epona | **não** (só no NA) | **não** | `models/monster/epona/epona.mdl` (falta) | nv 105, HP 22000000, ATK 29700, DEF 32300 (6 linhas) | 0 |
| `npc_vanguard_two_hand` | `general` | Lazar | **não** (só no NA) | **não** | `models/monster/vanguard_two_hand/vanguard_two_hand.mdl` (falta) | nv 105, HP 2750000, ATK 29700, DEF 32300 (5 linhas) | 0 |
| `npc_ragnahim` | `story_boss` | Commander Type Ragnahim | **não** (só no NA) | **não** | `models/monster/ragnahim/ragnahim.mdl` (falta) | nv 105, HP 768000, ATK 15000, DEF 18000 (1 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 18 arquivos `.txt`, 86 eventos `AE_*` distintos; 22 não existem em nenhum DLL do 1.69:
  - próprios do chefe (7): `AE_EPONA_CHECK_FLYING_END`, `AE_EPONA_DISABLE_VANGUARD_PROP`, `AE_EPONA_FLYING_START`, `AE_EPONA_LAUNCH_MACHA_SWORD`, `AE_EPONA_SPAWN_REVIVAL_VANGUARD`, `AE_EPONA_SUMMON_MACHA_SWORD`, `AE_VANGUARD_REVIVAL_START_EPONA_ATTACK`;
  - genéricos do NA (15): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_MATE_TELEPORT_ENEMY`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_RAGNAHIM_CHANGE_PHASE`, `AE_RAGNAHIM_FALL_HOSE`, `AE_RAGNAHIM_FORCE_INVINCIBLE_HOSE`, `AE_RAGNAHIM_LOOK_AT_THE_CENTER`, `AE_RAGNAHIM_REMOVE_HOSES`, `AE_RAGNAHIM_SET_HOSE_HITCOUNT`, `AE_VANGUARD_REVIVAL_ACTIVATE_CLIP_TRIGGER`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `epona` | 16 | ACT 3, AE 6, COND 2, SCHED 2, TASK 3 | 5 | `CNPC_Epona`, `DT_NPC_Epona` |

<details><summary>Símbolos de <code>epona</code> (16)</summary>

`ACT_EPONA_FLYING_ATTACK` `ACT_EPONA_FLYING_DURING` `ACT_EPONA_FLYING_END` `AE_EPONA_DISABLE_VANGUARD_PROP` `AE_EPONA_FLYING_START` `AE_EPONA_LAUNCH_MACHA_SWORD` `AE_EPONA_SPAWN_REVIVAL_VANGUARD` `AE_EPONA_SUMMON_MACHA_SWORD` `AE_VANGUARD_REVIVAL_START_EPONA_ATTACK` `COND_EPONA_FLYING` `COND_EPONA_NONE` `SCHED_EPONA_FLYING` `SCHED_EPONA_NONE` `TASK_EPONA_FLYING_DURING` `TASK_EPONA_FLYING_END` `TASK_EPONA_NONE`

</details>

- ConVars de `epona`: `epona_create_vanguard_prop`, `epona_disable_monster_clip`, `epona_harp_attack_outside`, `title_epona_area`, `title_epona_snatch`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_05` | principal | 45.6 | falta | 482 | 50 | 3 |
| `w_boss04_story` | cita `epona` | 25.9 | falta | 587 | 66 | 0 |

- `4_05`: pontos de spawn `boss_spawn`, `middle_boss_spawn`, `spawn_epona_story_sector`, `spawn_epona_story_sector2`, `spawn_macha_story_sector`, `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room1_m5` e mais 5; gatilhos `kill_story_trigger`, `trig_activate_clip_vanguard`, `trig_battle`, `trig_battle_start`, `trig_battle_start_two`, `trig_battle_two`, `trig_before_1`, `trig_bgm`, `trig_bgm_off`, `trig_bgm_on` e mais 26.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/epona` | 115 | 115 | 226.1 | — | 5 |
| `materials/models/armor/epona` | 34 | 34 | 68.8 | — | 4 |
| `materials/models/monster/vanguard_two_hand` | 28 | 28 | 46.7 | — | 6 |
| `models/monster/ragnahim` | 31 | 31 | 37.5 | 2 | — |
| `materials/models/monster/ragnahim` | 14 | 14 | 22.1 | — | 2 |
| `models/monster/epona` | 31 | 31 | 19.5 | 9 | — |
| `models/armor/epona` | 68 | 68 | 14.8 | 14 | — |
| `models/monster/vanguard_two_hand` | 20 | 20 | 10.5 | 7 | — |
| `models/player/fiona` | 36 | 36 | 8.7 | 9 | — |
| `materials/models/weapon/_monster` | 10 | 10 | 7.0 | — | 1 |
| `models/_externzhcn/monster` | 10 | 10 | 6.9 | 2 | — |
| `materials/models/player/fiona` | 15 | 15 | 5.5 | — | 1 |
| `sound/monster/epona` | 55 | 55 | 3.9 | — | — |
| `sound/monster/ragnahim` | 24 | 24 | 2.5 | — | — |
| `models/weapon/_monster` | 24 | 24 | 2.4 | 5 | — |
| `sound/cutscene/s4_ch1_ep3_ex2_epona_start` | 1 | 1 | 1.9 | — | — |
| `models/player/miri` | 8 | 8 | 1.7 | 2 | — |
| `models/player/vella` | 8 | 8 | 1.7 | 2 | — |
| `effects/monster/epona` | 59 | 59 | 0.4 | — | — |
| `materials/effects` | 4 | 4 | 0.3 | — | — |
| `effects/monster/ragnahim` | 57 | 57 | 0.3 | — | — |
| `effects/monster/vanguard_two_hand` | 32 | 32 | 0.1 | — | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `scaleform/item_icon` | 15 | 11 | 0.1 | — | — |
| `models/clip` | 12 | 12 | 0.0 | — | — |
| `resource/story_replay/english` | 1 | 1 | 0.0 | — | — |
| `effects/avatar/epona` | 7 | 7 | 0.0 | — | — |
| `scaleform/mate_portrait` | 1 | 1 | 0.0 | — | — |
| `resource/story_replay/koreana` | 1 | 1 | 0.0 | — | — |
| `resource/story_replay/chinese` | 1 | 1 | 0.0 | — | — |
| `resource/story_replay/taiwan` | 1 | 1 | 0.0 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | 1 | — |
| `csf` | 5 | 5 | 0.0 | — | — |
| `scaleform/skill_icon` | 1 | 1 | 0.0 | — | — |
| `expressions/monster/epona` | 2 | 2 | 0.0 | — | — |
| `scripts/monster` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `epona` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 93 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 22 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/cn_mdlcensor_info.txt` | 14 | arquivo novo |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 154 | mesclar no arquivo do 1.69 |
| `scripts/monster/epona.txt` | 2 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 66 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 31 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 37 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 64 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 49 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 73 itens em `ItemClassInfo` do NA com `_epona` no nome: HAIR 19, INNERARMOR 9, AVATAR_PACKAGE 6, CASHITEM 5, RAREITEM 4, AVATAR_BOOTS 3, AVATAR_GLOVES 3, AVATAR_HELM 3, AVATAR_PANTS 3, AVATAR_TUNIC 3, BOOTS 3, GLOVES 3, HELM 3, PANTS 3, TUNIC 3.
- Já presentes no laboratório: 4.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 15 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`mate_create_epona_event (CASHITEM)`, `mate_create_epona_retrieve (CASHITEM)`, `randomitem_mate_epona_event (CASHITEM)`, `select_package_avatar_epona_rare_female_enus (CASHITEM)`, `select_package_epona_avatar_zhtw (CASHITEM)`, `arisha_hair_epona (HAIR)`, `bel_hair_epona (HAIR)`, `calia_hair_epona (HAIR)`, `czern_hair_epona (HAIR)`, `danah_hair_epona (HAIR)`, `delia_hair_epona (HAIR)`, `evy_hair_epona (HAIR)`, `fiona_hair_epona (HAIR)`, `latiya_hair_epona (HAIR)`, `lethor_hair_epona (HAIR)`, `letty_hair_epona (HAIR)`, `lumielle_hair_epona (HAIR)`, `lynn_hair_epona (HAIR)`, `miri_hair_epona (HAIR)`, `miul_hair_epona (HAIR)`, `neamhain_hair_epona (HAIR)`, `sanyaa_hair_epona (HAIR)`, `tessa_hair_epona (HAIR)`, `vella_hair_epona (HAIR)`, `inner_exclusive_epona_fiona (INNERARMOR)`, `inner_exclusive_epona_miri (INNERARMOR)`, `inner_exclusive_epona_vella (INNERARMOR)`, `inner_exclusive_epona_vol_fiona (INNERARMOR)`, `inner_exclusive_epona_vol_fiona_cn (INNERARMOR)`, `inner_exclusive_epona_vol_miri (INNERARMOR)`, `inner_exclusive_epona_vol_miri_cn (INNERARMOR)`, `inner_exclusive_epona_vol_vella (INNERARMOR)`, `inner_exclusive_epona_vol_vella_cn (INNERARMOR)`, `sealed_power_epona (RAREITEM)`, `select_package_epona_avatar_2021_07kr (RAREITEM)`, `storyitem_s4ep3_epona_01 (RAREITEM)`, `storyitem_s4ep3_epona_02 (RAREITEM)`.

- Roupas de avatar: 21 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep3_epona` (10 itens): `sealed_power_epona`, `combine_apart1_hand_lv105_milesians_5_1`, `combine_apart3_lv105_5_1`, `enchant_scroll[SUFFIX:creed]`, `enchant_scroll[SUFFIX:barrier]`, `enchant_scroll[SUFFIX:wish]`, `enchant_scroll[SUFFIX:soul]`, `enchant_scroll[SUFFIX:capture]`, `enchant_scroll[PREFIX:sorrowful]`, `damascus_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `CustomizePriceInfo` | 183 | sim | sim |
| `QuestGroupComponent` | 87 | **não** | **não** |
| `CustomizeItemInfo` | 76 | sim | sim |
| `EquipItemInfo` | 76 | sim | sim |
| `ItemClassInfo` | 74 | sim | sim |
| `ItemClassRarityInfo` | 39 | **não** | **não** |
| `CustomizeDefaultInfo` | 36 | sim | sim |
| `DressPointInfo` | 35 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 32 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 30 | **não** | **não** |
| `DyeableParts` | 24 | sim | sim |
| `SelectGachaRecipe_Client` | 23 | **não** | **não** |
| `CouponShopItemInfo` | 18 | sim | sim |
| `SkillRankInfo` | 16 | sim | sim |
| `InventoryAvatarInfo` | 15 | **não** | **não** |
| `DressSimulatePromotion` | 14 | **não** | **não** |
| `StoryGoalInfo` | 14 | sim | sim |
| `QuestDifficultyInfo` | 13 | sim | sim |
| `DressPointTooltipInfo` | 11 | **não** | **não** |
| `QuestGoalInfo` | 9 | sim | sim |
| `SelectPackageRecipe` | 9 | **não** | **não** |
| `AttendanceReward` | 8 | sim | sim |
| `MonsterInfo` | 7 | sim | sim |
| `RandomItemV2_Client` | 7 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 7 | **não** | **não** |
| `SynthesisPackage` | 7 | sim | sim |
| `EventNotifyMainRewardInfo` | 6 | **não** | **não** |
| `SynthesisItemClass` | 5 | sim | sim |
| `MissionGuideMissionInfo` | 4 | **não** | **não** |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `ChainingQuestInfo` | 3 | **não** | **não** |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `FeedingEventGradeInfo` | 3 | **não** | **não** |
| `StoryTagDisplayInfo` | 3 | **não** | **não** |
| `CountryRestrictItemInfo` | 2 | **não** | **não** |
| `EquipItemOverrideInfo` | 2 | **não** | **não** |
| `FeatureMatrix` | 2 | sim | sim |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `QuestGroupInfo` | 2 | **não** | **não** |
| `QuestInfo` | 2 | sim | sim |
| `AutoStoryBg` | 1 | **não** | **não** |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `CraftShopInfo` | 1 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 1 | **não** | **não** |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `ManufactureMaterialInfo` | 1 | sim | sim |
| `MateInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep3_epona` | **nenhuma** |
| `quest_s4_ep3_story01` | **nenhuma** |
| `quest_s4_ep3_story02_suicide` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 357 chaves em `heroes_text_english.txt` do NA com o conteúdo; 357 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep3-epona`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_epona` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
