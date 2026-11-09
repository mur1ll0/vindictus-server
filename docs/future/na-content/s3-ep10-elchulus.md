# S3 EP10 — Elchulus (Astera)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 100.
- **Fases do NA neste conteúdo:** 1 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_elculous`.
- **Mapas novos (BSP):** 2 (92.7 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 239 (93.1 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep10_elculous` | Devil's Tower | Astera | 100 | 39 | sim | 1–4 | S3EP10_2&&!S4EP7 / S3EP10_2&&S4EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 39 = "Astera" (Lv. 100 - 105). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep10_elculous_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep10_elculous` | 657800 | `kill npc_elculous general` | 1 | principal | 2600000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep10_elculous` | 657801 | `weakpoint_break npc_elculous general` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep10_elculous` | 657802 | `armorbroken` | 5 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 17 linhas no NA para 2 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_elculous` | `general` | Eternal Elchulus | **não** (só no NA) | **não** | `models/monster/elculous_strong/elculous_strong.mdl` (falta) | nv 100, HP 19662500, ATK 23000, DEF 22000 (6 linhas) | 0 |
| `npc_elculous` | `*` | Eternal Elchulus | **não** (só no NA) | **não** | `models/monster/elculous_strong/elculous_strong.mdl` (falta) | nv 100, HP 19662500, ATK 23000, DEF 22000 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 8 arquivos `.txt`, 79 eventos `AE_*` distintos; 41 não existem em nenhum DLL do 1.69:
  - próprios do chefe (32): `AE_ELCULOUS_DEATH_MUST_PLAY_ANI`, `AE_ELCULOUS_DEATH_MUST_RAGDOLL`, `AE_ELCULOUS_DEFENCE_ALLY_SYNC_BEGIN`, `AE_ELCULOUS_DEFENCE_ALLY_SYNC_END`, `AE_ELCULOUS_DEFENCE_ATK_BEGIN`, `AE_ELCULOUS_DEFENCE_ATK_END`, `AE_ELCULOUS_DEFENCE_BREAK_WEEK_POINT`, `AE_ELCULOUS_DEFENCE_CHECK_SUCCESS`, `AE_ELCULOUS_DEFENCE_ENABLE_WEAK_HIT`, `AE_ELCULOUS_DEFENCE_TAKE_DAMAGE`, `AE_ELCULOUS_DISABLE_MONSTERCLIP`, `AE_ELCULOUS_DISMOUNT_ON_SUCCESS`, `AE_ELCULOUS_ENABLE_MONSTERCLIP`, `AE_ELCULOUS_FADE_IN_SUCCESS`, `AE_ELCULOUS_FADE_OUT`, `AE_ELCULOUS_FLY_ROTATE_ENABLE`, `AE_ELCULOUS_FLY_SET`, `AE_ELCULOUS_LASER_CREATE_ANI_ATTACK`, `AE_ELCULOUS_LASER_OFF`, `AE_ELCULOUS_LASER_ON` e mais 12;
  - genéricos do NA (9): `AE_ALLY_CHCHOL_TELPORT_AWAY`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_EFFECT`, `AE_IGNORE_STUCK_SOLVE_VELOCITY`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_WEAKPOINT_EVENT`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `elculous` | 63 | AE 34, COND 7, SCHED 8, TASK 14 | 6 | `CNPC_Elculous`, `DT_NPC_Elculous` |

<details><summary>Símbolos de <code>elculous</code> (63)</summary>

`AE_ELCULOUS_CHANGE_SKIN` `AE_ELCULOUS_DEATH_MUST_PLAY_ANI` `AE_ELCULOUS_DEATH_MUST_RAGDOLL` `AE_ELCULOUS_DEFENCE_ALLY_SYNC_BEGIN` `AE_ELCULOUS_DEFENCE_ALLY_SYNC_END` `AE_ELCULOUS_DEFENCE_ATK_BEGIN` `AE_ELCULOUS_DEFENCE_ATK_END` `AE_ELCULOUS_DEFENCE_BREAK_WEEK_POINT` `AE_ELCULOUS_DEFENCE_CHECK_SUCCESS` `AE_ELCULOUS_DEFENCE_ENABLE_WEAK_HIT` `AE_ELCULOUS_DEFENCE_TAKE_DAMAGE` `AE_ELCULOUS_DISABLE_MONSTERCLIP` `AE_ELCULOUS_DISMOUNT_ON_SUCCESS` `AE_ELCULOUS_ENABLE_MONSTERCLIP` `AE_ELCULOUS_FADE_IN` `AE_ELCULOUS_FADE_IN_SUCCESS` `AE_ELCULOUS_FADE_OUT` `AE_ELCULOUS_FLY_ROTATE_ENABLE` `AE_ELCULOUS_FLY_SET` `AE_ELCULOUS_LASER_CREATE_ANI_ATTACK` `AE_ELCULOUS_LASER_OFF` `AE_ELCULOUS_LASER_ON` `AE_ELCULOUS_MINIGAME_BEGIN` `AE_ELCULOUS_MINIGAME_END` `AE_ELCULOUS_MINIGAME_READY` `AE_ELCULOUS_MINIGAME_TAKE_DAMAGE` `AE_ELCULOUS_MOUNT_ATTACH_CAM` `AE_ELCULOUS_MOUNT_DETACH_CAM` `AE_ELCULOUS_MOUNT_ENABLE_BEGIN` `AE_ELCULOUS_MOUNT_ENABLE_END` `AE_ELCULOUS_PLAYER_DEFREEZE` `AE_ELCULOUS_PLAYER_FREEZE` `AE_ELCULOUS_PLAYER_TELEPORT_DEFENCE` `AE_ELCULOUS_PLAYER_TELEPORT_DISMOUNT` `COND_ELCULOUS_ALLY_CICHOL_DEFENCE_WAIT` `COND_ELCULOUS_ALLY_CICHOL_STOP_ATTACK` `COND_ELCULOUS_ALLY_CICHOL_TELEPORT_AWAY` `COND_ELCULOUS_ALLY_MORRIGHAN_DEFENCE_WAIT` `COND_ELCULOUS_ALLY_SLEEP` `COND_ELCULOUS_DEFENCE_SUCCESS` `COND_ELCULOUS_MINIGAME_READY` `SCHED_ELCULOUS_ALLY_CICHOL_DEFENCE_WAIT` `SCHED_ELCULOUS_ALLY_CICHOL_MINIGAME_FINISH` `SCHED_ELCULOUS_ALLY_CICHOL_STOP_ATTACK` `SCHED_ELCULOUS_ALLY_CICHOL_TELEPORT_AWAY` `SCHED_ELCULOUS_ALLY_MORRIGHAN_DEFENCE_WAIT` `SCHED_ELCULOUS_ALLY_SLEEP` `SCHED_ELCULOUS_DEFENCE_SUCCESS` `SCHED_ELCULOUS_MINIGAME` `TASK_ELCULOUS_ALLY_CICHOL_DEFENCE_WAIT` `TASK_ELCULOUS_ALLY_CICHOL_MINIGAME_FINISH` `TASK_ELCULOUS_ALLY_CICHOL_MOTION_WAIT` `TASK_ELCULOUS_ALLY_CICHOL_RESURRECTION_WAIT` `TASK_ELCULOUS_ALLY_CICHOL_TELEPORT_AWAY` `TASK_ELCULOUS_ALLY_MORRIGHAN_DEFENCE` `TASK_ELCULOUS_ALLY_SLEEP` `TASK_ELCULOUS_DEFENCE_SUCCESS` `TASK_ELCULOUS_MINIGAME_CHECK` `TASK_ELCULOUS_MINIGAME_END` `TASK_ELCULOUS_MINIGAME_FACE_TO_POINT` `TASK_ELCULOUS_MINIGAME_FLY` `TASK_ELCULOUS_MINIGAME_RUN_TO_POINT` `TASK_ELCULOUS_MINIGAME_STAY`

</details>

- ConVars de `elculous`: `elculous_minigame_fly_success`, `elculous_minigame_judge_success`, `elculous_strong_base_2_hold`, `sv_elculous_minigame_update`, `title_elculous_judge`, `title_elculous_minigame`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_27b` | principal | 47.5 | falta | 1190 | 31 | 2 |
| `3_27b_story` | principal | 45.2 | falta | 1124 | 17 | 0 |
| `12c` | cita `elculous` | 25.2 | já existe | 746 | 67 | 2 |
| `12c_ds` | cita `elculous` | 25.2 | falta | 736 | 62 | 1 |
| `17e` | cita `elculous` | 4.1 | já existe | 919 | 17 | 2 |
| `17e_ending` | cita `elculous` | 38.3 | já existe | 656 | 9 | 0 |
| `hw_s1c` | evento/cutscene | 86.6 | falta | 1895 | 122 | 0 |
| `hw_s2c` | evento/cutscene | 81.8 | falta | 2213 | 66 | 0 |

- `3_27b`: pontos de spawn `info_target_minigame2_wait`, `info_target_minigame_start`, `spawn_point_boss`, `spawnpoint_actor_cichol`, `spawnpoint_actor_cichol2`, `spawnpoint_actor_cichol3`, `spawnpoint_actor_elculous`, `spawnpoint_actor_elculous2`, `spawnpoint_actor_elculous_strong`, `spawnpoint_actor_elculous_strong2` e mais 4; gatilhos `trig_bgm`, `trig_boss`, `trig_elculous_end`, `trig_elculous_start`, `trig_elculous_strong_idleing`, `trig_equal`, `trig_start_cutscene`, `trig_teleport_01`, `trigger_boss_1`, `trigger_skip_cutscene` e mais 3.
- `3_27b_story`: pontos de spawn `info_target_minigame2_wait`, `spawn_point_morrigan_story`; gatilhos `trig_bgm`, `trig_bgm_off`, `trig_bgm_on`, `trig_boss`, `trig_story07`, `trig_story_cam01`, `trig_story_cam02`, `trig_story_cam03`, `trig_story_cam04`, `trig_story_s3ep11` e mais 2.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/elculous_strong` | 12 | 12 | 32.0 | — | — |
| `sound/cutscene/s3_ch3_ep2_elculous_strong_end` | 82 | 82 | 31.8 | — | — |
| `models/monster/elculous_strong` | 32 | 32 | 24.2 | — | — |
| `sound/cutscene/s3_ch3_ep2_elculous_strong_start` | 9 | 9 | 4.1 | — | — |
| `effects/monster/s3_elculous_strong` | 74 | 74 | 0.4 | — | — |
| `models/npc/ti` | 9 | 9 | 0.3 | — | — |
| `models/editor/_anim` | 2 | 2 | 0.1 | — | — |
| `models/weapon/_monster` | 8 | 8 | 0.0 | — | — |
| `effects/monster/elculous_strong` | 5 | 5 | 0.0 | — | — |
| `scaleform/item_icon` | 19 | 5 | 0.0 | — | — |
| `materials/worlds2/nature` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `elculous_strong`, `s3_elculous` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 85 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 34 | mesclar no arquivo do 1.69 |
| `scripts/expression/expression_table_base.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/flashback_info.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 272 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 22 | mesclar no arquivo do 1.69 |
| `scripts/monster_bone_flinch.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/npc_flyer.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 251 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 101 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 63 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 108 | arquivo novo |
| `scripts/soundscapes.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/weapon_battleglaive.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_bow.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_crossgun.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/weapon_dualblade.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_greatsword.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 31 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 46 itens em `ItemClassInfo` do NA com `_elculous` no nome: RAREITEM 18, AVATAR_PACKAGE 9, CASHITEM 7, WEAPON 6, AVATAR_REAR 2, AVATAR_HELM 1, HELM 1, PATTERN 1, SUBWEAPON 1.
- Já presentes no laboratório: 18.

### Armas das classes que o laboratório suporta

| Item | Nome (NA) | `EquipClass` | Classe (NA) | Nível | ATK | MATK | `CostumeType` | Modelo (`scripts/weapon_<tipo>.txt` do NA) | Item já no laboratório |
|---|---|---|---|---|---|---|---|---|---|
| `bastardsword_elculous` | Liberator | BASTARDSWORD | delia | 70 | 7676 | 0 | 26 | `models/weapon/bastardsword/bastardsword_delia.mdl` (já no 1.69) | sim |
| `bastardsword_elculous_30days` | Liberator (30 Days) | BASTARDSWORD | delia | 1 | 7676 | 0 | 26 | `models/weapon/bastardsword/bastardsword_delia.mdl` (já no 1.69) | sim |
| `bow_elculous` | Elchulus | BOW | kay | 70 | 7106 | 0 | 25 | `models/weapon/bow/bow_ep10.mdl` (já no 1.69) | sim |
| `greatsword_elculous` | Glissade | GREATSWORD | hurk | 70 | 8297 | 0 | 26 | — | sim |
| `greatsword_elculous_30days_event` | Glissade (30 Days, Event) | GREATSWORD | hurk | 0 | 8297 | 0 | 26 | — | sim |
| `greatsword_elculous_comback` | Glissade (30 Days) | GREATSWORD | hurk | 1 | 8297 | 0 | 26 | — | sim |

- O modelo de cada arma vem do bloco do `CostumeType` no script da arma; esse bloco também precisa ser mesclado no script do 1.69.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | all | 1 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`randomitem_pattern_etc_s3_ep10_elculous (CASHITEM)`, `randomitem_pattern_etc_s3_ep10_elculous_cntw (CASHITEM)`, `select_package_elculous_wing_ac_2602_zhtw (CASHITEM)`, `select_package_elculous_wing_kokr (CASHITEM)`, `select_package_metal_elculous_wing_202103_kokr (CASHITEM)`, `select_package_metal_elculous_wing_ac_2602_zhtw (CASHITEM)`, `select_package_metal_elculous_wing_enus (CASHITEM)`, `pattern_etc_s3_ep10_elculous (PATTERN)`, `ancient_elculous_bone (RAREITEM)`, `ancient_elculous_claw (RAREITEM)`, `ancient_elculous_horn (RAREITEM)`, `ancient_elculous_leather (RAREITEM)`, `ancient_elculous_scale (RAREITEM)`, `ancient_elculous_tail (RAREITEM)`, `ancient_elculous_tear (RAREITEM)`, `ancient_elculous_wings (RAREITEM)`, `randomitem_elculous_201509_zhcn (RAREITEM)`, `randomitem_elculous_2015_jajp (RAREITEM)`, `randomitem_elculous_cn_1507 (RAREITEM)`, `randomitem_elculous_kokr_1501 (RAREITEM)`, `randomitem_elculous_wing_rear_gold_cn_acc (RAREITEM)`, `randomitem_event_elculous_head (RAREITEM)`, `randomitem_gold_elculous_cn_201609 (RAREITEM)`, `randomitem_sealed_power_elculous (RAREITEM)`, `sealed_power_elculous (RAREITEM)`, `select_package_metal_elculous_wing_202010_zhtw (RAREITEM)`, `javelin_nocam_elculous (SUBWEAPON)`.

- Roupas de avatar: 12 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep10_elculous` (8 itens): `sealed_power_elculous`, `combine_apart1_head_lv100_macha_5_1`, `combine_wpart5_lv100_5_1`, `enchant_scroll[PREFIX:chaos]`, `enchant_scroll[PREFIX:illimitable]`, `enchant_scroll[PREFIX:meaningful]`, `enchant_scroll[PREFIX:objective]`, `enchant_scroll[PREFIX:weep]`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 176 | **não** | **não** |
| `ItemClassInfo` | 156 | sim | sim |
| `RandomItemV2Recipe_Client` | 122 | **não** | **não** |
| `RandomItemRecipe_Client` | 113 | **não** | **não** |
| `AllUserGoalInfo` | 104 | sim | sim |
| `EqualQuestDifficulty` | 74 | **não** | **não** |
| `CouponShopItemInfo` | 52 | sim | sim |
| `SelectGachaRecipe_Client` | 52 | **não** | **não** |
| `QuestDifficultyInfo` | 41 | sim | sim |
| `ItemClassRarityInfo` | 40 | **não** | **não** |
| `SelectPackageRecipe` | 38 | **não** | **não** |
| `BriefDropItemInfo` | 33 | sim | sim |
| `MonsterDropKeyItemInfo` | 28 | **não** | **não** |
| `DressPointTooltipInfo` | 27 | **não** | **não** |
| `DressPointInfo` | 25 | **não** | **não** |
| `EquipItemInfo` | 24 | sim | sim |
| `QuestGoalInfo` | 21 | sim | sim |
| `ShopInfo` | 21 | sim | sim |
| `ItemClassOverrideInfo` | 20 | sim | sim |
| `RandomItemV2_Client` | 17 | **não** | **não** |
| `MonsterInfo` | 16 | sim | sim |
| `GiantRaidLimitInfo` | 15 | **não** | **não** |
| `ManufactureMaterialInfo` | 14 | sim | sim |
| `CustomizeDefaultInfo` | 12 | sim | sim |
| `QuestInfo` | 9 | sim | sim |
| `TitleGoalInfo` | 9 | sim | sim |
| `QuestCommonInfo` | 7 | **não** | **não** |
| `CountryRestrictItemInfo` | 6 | **não** | **não** |
| `DressSimulatePromotion` | 6 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 6 | **não** | **não** |
| `EventTemplate` | 6 | **não** | sim |
| `TitleInfo` | 6 | sim | sim |
| `StoryLineSkipGroupInfo` | 4 | **não** | **não** |
| `ChainBattleInfo` | 3 | **não** | **não** |
| `ChangeItemInfo` | 3 | **não** | **não** |
| `CouponShopVersionInfo` | 3 | sim | sim |
| `ManufactureRecipeInfo` | 3 | sim | sim |
| `StoryGoalInfo` | 3 | sim | sim |
| `StoryTagDisplayInfo` | 3 | **não** | **não** |
| `BattlePassV2MissionEventInfo` | 3 | **não** | **não** |
| `AttendanceReward` | 2 | sim | sim |
| `CraftShopInfo` | 2 | sim | sim |
| `EqualQuestInfo` | 2 | sim | sim |
| `InteractionInfo` | 2 | **não** | **não** |
| `QuestGroupInfo` | 2 | **não** | **não** |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `RecipeMaterialInfo` | 2 | sim | sim |
| `BattlePassRewardInfo` | 1 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `FeatureMatrix` | 1 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep10_elculous` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 205 chaves em `heroes_text_english.txt` do NA com o conteúdo; 113 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep10-elchulus`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_elculous` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
