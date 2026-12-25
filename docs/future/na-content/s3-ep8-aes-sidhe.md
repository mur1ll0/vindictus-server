# S3 EP8 — Aes Sidhe

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 90–95.
- **Fases do NA neste conteúdo:** 2 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_aessidhe`.
- **Mapas novos (BSP):** 2 (50.3 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 430 (198.1 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep8_ex_story01` | Hidden Path | Donegal | 90 | 36 | não | 1–4 | S3EP8_EX | falta |
| `quest_s3_ep8_aessidhe` | The Price of Failure | Donegal | 95 | 36 | sim | 1–4 | S3EP8&&!S4EP4 / S3EP8&&S4EP4 | falta |

- **Região no quadro do barco (`QuestSet`):** 36 = "Donegal" (Lv. 95 - 100). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep8_aessidhe_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep8_aessidhe` | 40900 | `kill npc_aessidhe general` | 1 | principal | 2400000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep8_aessidhe` | 40901 | `weakpoint_break npc_aessidhe general` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep8_aessidhe` | 40902 | `^vacuum_success$` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep8_ex_story01` | 652200 | `kill npc_creta ice_boss` | 1 | principal | 1020000 | 0 | — |

- `QuestDifficultyInfo`: 18 linhas no NA para 3 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_aessidhe` | `general` | Aes Sidhe | **não** (só no NA) | **não** | `models/monster/aessidhe/aessidhe.mdl` (falta) | nv 95, HP 13000000, ATK 20400, DEF 18000 (4 linhas) | 0 |
| `npc_creta` | `ice_boss` | Conall Cernach | sim | classe sim, variação **não** | `models/monster/creta/creta_ice_boss.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (1 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 26 arquivos `.txt`, 105 eventos `AE_*` distintos; 30 não existem em nenhum DLL do 1.69:
  - próprios do chefe (27): `AE_AESSIDHE_ACTIVATE_ANCHORS`, `AE_AESSIDHE_ACTIVATE_BLOCK_SLIDE`, `AE_AESSIDHE_ACTIVATE_CLIPS`, `AE_AESSIDHE_ACTIVATE_PORTAL_PLANE`, `AE_AESSIDHE_ACTIVATE_STORM`, `AE_AESSIDHE_ACTIVATE_VACUUM`, `AE_AESSIDHE_ATTACK_ALL_SPEARS`, `AE_AESSIDHE_ATTACK_SPEAR`, `AE_AESSIDHE_CHANGE_MOVETYPE`, `AE_AESSIDHE_CREATE_SPEAR`, `AE_AESSIDHE_DEACTIVATE_ANCHORS`, `AE_AESSIDHE_DEACTIVATE_BLOCK_SLIDE`, `AE_AESSIDHE_DEACTIVATE_VACUUM`, `AE_AESSIDHE_FIND_CHASING_TARGET`, `AE_AESSIDHE_LAZER_END`, `AE_AESSIDHE_LAZER_FIRE`, `AE_AESSIDHE_PORTAL_NORMAL_EFFECT`, `AE_AESSIDHE_PORTAL_WARNING_EFFECT`, `AE_AESSIDHE_REMOVE_ALL_SPEARS`, `AE_AESSIDHE_RESTORE_MOVETYPE` e mais 7;
  - genéricos do NA (3): `AE_CL_ENABLE_EFFECT`, `AE_HEROPATH_BEGIN_GUIDE_TO_ALL`, `AE_SCALE_BONE_ONCE_ONLY`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `aessidhe` | 45 | ACT 4, AE 33, COND 2, SCHED 2, TASK 4 | 9 | `CNPC_Aessidhe`, `DT_AessidheSpear`, `DT_NPC_AESSIDHE` |

<details><summary>Símbolos de <code>aessidhe</code> (45)</summary>

`ACT_AESSIDHE_ATTACK_TELEPORT_1` `ACT_AESSIDHE_VACUUM_FAIL` `ACT_AESSIDHE_VACUUM_FAIL_EMPTY` `ACT_AESSIDHE_VACUUM_SUCCESS` `AE_AESSIDHE_ACTIVATE_ANCHORS` `AE_AESSIDHE_ACTIVATE_BLOCK_SLIDE` `AE_AESSIDHE_ACTIVATE_CLIPS` `AE_AESSIDHE_ACTIVATE_PORTAL_PLANE` `AE_AESSIDHE_ACTIVATE_STORM` `AE_AESSIDHE_ACTIVATE_VACUUM` `AE_AESSIDHE_ATTACK_ALL_SPEARS` `AE_AESSIDHE_ATTACK_SPEAR` `AE_AESSIDHE_CREATE_SPEAR` `AE_AESSIDHE_DEACTIVATE_ANCHORS` `AE_AESSIDHE_DEACTIVATE_BLOCK_SLIDE` `AE_AESSIDHE_DEACTIVATE_CLIPS` `AE_AESSIDHE_DEACTIVATE_STORM` `AE_AESSIDHE_DISABLE_PORTAL` `AE_AESSIDHE_DISABLE_PORTAL_ALL` `AE_AESSIDHE_ENABLE_PORTAL` `AE_AESSIDHE_ENABLE_PORTAL_ALL` `AE_AESSIDHE_FIND_CHASING_TARGET` `AE_AESSIDHE_LAZER_END` `AE_AESSIDHE_LAZER_FIRE` `AE_AESSIDHE_PORTAL_NORMAL_EFFECT` `AE_AESSIDHE_PORTAL_WARNING_EFFECT` `AE_AESSIDHE_REMOVE_ALL_SPEARS` `AE_AESSIDHE_REMOVE_SPEAR` `AE_AESSIDHE_SET_VACUUM_FAIL_CONDITION` `AE_AESSIDHE_SHOW_CHASING_TARGET_EFFECT` `AE_AESSIDHE_SUMMON` `AE_AESSIDHE_SUMMON_ACTIVATE_STORM` `AE_AESSIDHE_SUMMON_CREATE_WIDE_AREA_ATTACK_ON_LAZER_END` `AE_AESSIDHE_SUMMON_DEACTIVATE_STORM` `AE_AESSIDHE_SUMMON_END_SUMMON_ACTION` `AE_AESSIDHE_SUMMON_LAZER_END` `AE_AESSIDHE_SUMMON_LAZER_FIRE` `COND_AESSIDHE_VACUUM_FAIL` `COND_AESSIDHE_VACUUM_SUCCESS` `SCHED_AESSIDHE_VACUUM_FAIL` `SCHED_AESSIDHE_VACUUM_SUCCESS` `TASK_AESSIDHE_ATTACK_TELEPORT_1` `TASK_AESSIDHE_VACUUM_FAIL` `TASK_AESSIDHE_VACUUM_FAIL_EMPTY` `TASK_AESSIDHE_VACUUM_SUCCESS`

</details>

- ConVars de `aessidhe`: `aessidhe_attack_float_dash_front`, `aessidhe_battle_ground_x`, `aessidhe_battle_ground_y`, `aessidhe_battle_ground_z`, `aessidhe_debug_storm`, `aessidhe_notify_enter_portal`, `aessidhe_portal_debug`, `aessidhe_portal_pos_radius`, `aessidhe_target_effect_name`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_24` | principal | 21.9 | falta | 342 | 60 | 2 |
| `3_24_ending` | principal | 28.5 | falta | 348 | 62 | 0 |
| `3_23_ending` | cita `aessidhe` | 38.9 | falta | 269 | 27 | 0 |
| `hw_s3_5` | evento/cutscene | 16.8 | falta | 298 | 55 | 0 |
| `hw_s3c` | evento/cutscene | 29.4 | falta | 484 | 71 | 0 |
| `w_boss02` | cita `aessidhe` | 10.2 | falta | 299 | 30 | 2 |
| `w_boss02_ending` | cita `aessidhe` | 10.3 | falta | 335 | 51 | 0 |

- `3_24`: pontos de spawn `spawn_point_boss`, `spawn_point_braha_a`, `spawn_point_braha_b`, `spawn_point_braha_c`, `spawn_point_braha_d`, `spawn_point_kraken_a`, `spawn_point_kraken_b`, `spawn_point_kraken_c`, `spawn_point_kraken_d`, `spawnpoint_aessidhe`; gatilhos `potal_a_trig`, `potal_b_trig`, `potal_c_trig`, `potal_d_trig`, `trig_aessidhe_start`, `trig_boss`, `trig_clip_ground_a_off`, `trig_clip_ground_a_on`, `trig_clip_ground_b_off`, `trig_clip_ground_b_on` e mais 41.
- `3_24_ending`: pontos de spawn `spawn_point_boss`, `spawn_point_braha_a`, `spawn_point_braha_b`, `spawn_point_braha_c`, `spawn_point_braha_d`, `spawn_point_kraken_a`, `spawn_point_kraken_b`, `spawn_point_kraken_c`, `spawn_point_kraken_d`, `spawnpoint_actor_morrighan` e mais 1; gatilhos `potal_a_trig`, `potal_b_trig`, `potal_c_trig`, `potal_d_trig`, `trig_aessidhe_start`, `trig_boss`, `trig_clip_ground_a_off`, `trig_clip_ground_a_on`, `trig_clip_ground_b_off`, `trig_clip_ground_b_on` e mais 43.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/aessidhe` | 34 | 34 | 70.3 | — | 1 |
| `materials/models/monster/creta` | 80 | 52 | 66.2 | — | — |
| `models/monster/aessidhe` | 50 | 50 | 21.2 | 1 | — |
| `sound/monster/aessidhe` | 49 | 49 | 9.5 | — | — |
| `sound/cutscene/s3_ch2_ep4_aessidhe` | 2 | 2 | 9.4 | — | — |
| `models/monster/creta` | 58 | 29 | 9.0 | — | — |
| `materials/models/monster/braha` | 10 | 10 | 3.8 | — | — |
| `models/monster/glasgavelen` | 5 | 5 | 3.1 | — | — |
| `models/monster/glasgavelen_2` | 5 | 5 | 2.3 | — | — |
| `models/weapon/_monster` | 58 | 58 | 1.1 | — | — |
| `materials/models/weapon/_monster` | 3 | 3 | 1.0 | — | — |
| `effects/monster/s3_aessidhe` | 108 | 108 | 0.6 | — | — |
| `scaleform/target_monster` | 4 | 4 | 0.3 | — | — |
| `models/monster/kraken` | 7 | 7 | 0.2 | — | — |
| `materials/vgui/pattern` | 4 | 4 | 0.1 | — | — |
| `scaleform/item_icon` | 10 | 9 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `aessidhe` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 246 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 50 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 127 | mesclar no arquivo do 1.69 |
| `scripts/heropath/heropath_guide_common.txt` | 1 | arquivo novo |
| `scripts/npc_variations.txt` | 531 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 57 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 92 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 41 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 12 itens em `ItemClassInfo` do NA com `_aessidhe` no nome: CASHITEM 8, PATTERN 2, GARBAGE 1, RAREITEM 1.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`coupon_event_aessidhe (CASHITEM)`, `randomitem_event_aessidhe01 (CASHITEM)`, `randomitem_event_aessidhe02 (CASHITEM)`, `randomitem_event_aessidhe03 (CASHITEM)`, `randomitem_event_aessidhe04 (CASHITEM)`, `randomitem_pattern_aessidhe (CASHITEM)`, `randomitem_pattern_etc_aessidhe (CASHITEM)`, `randomitem_pattern_etc_aessidhe_cntw (CASHITEM)`, `randomitem_s3ep6_earing_aessidhe_15enh_enchant (GARBAGE)`, `pattern_aessidhe_kokr (PATTERN)`, `pattern_etc_aessidhe (PATTERN)`, `randomitem_sealed_power_aessidhe (RAREITEM)`.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep8_aessidhe` (24 itens): `spellbook_material_fomorbook_s3ep7`, `sealed_power_s3ep8`, `combine_wpart2_lv95_5_1`, `combine_wpart3_lv95_5_1`, `combine_wpart4_lv95_5_1`, `combine_wpart5_lv95_5_1`, `combine_apart2_lv95_5_1`, `combine_apart3_lv95_5_1`, `enchant_scroll[PREFIX:remember]`, `enchant_scroll[PREFIX:repeatsay]`, `enchant_scroll[PREFIX:time]`, `enchant_scroll[PREFIX:injustice]`, `enchant_scroll[PREFIX:justice]`, `enchant_scroll[SUFFIX:expedition]`, `enchant_scroll[SUFFIX:echo]`, `enchant_scroll[SUFFIX:stigma]`, `enchant_scroll[SUFFIX:judgment]`, `enchant_scroll[SUFFIX:convict]`, `enchant_scroll[PREFIX:fresh]`, `enchant_scroll[PREFIX:undead]`, `enchant_scroll[PREFIX:underseal]`, `enchant_scroll[PREFIX:delicate]`, `enchant_scroll[SUFFIX:truth]`, `randomitem_heromode_box`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `MonsterDropKeyItemInfo` | 272 | **não** | **não** |
| `QuestGroupComponent` | 247 | **não** | **não** |
| `EqualQuestDifficulty` | 74 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 44 | **não** | **não** |
| `QuestDifficultyInfo` | 30 | sim | sim |
| `MonsterInfo` | 26 | sim | sim |
| `CouponShopItemInfo` | 22 | sim | sim |
| `SelectPackageRecipe` | 17 | **não** | **não** |
| `QuestGoalInfo` | 15 | sim | sim |
| `ItemClassInfo` | 14 | sim | sim |
| `RandomItemV2_Client` | 9 | **não** | **não** |
| `QuestInfo` | 7 | sim | sim |
| `TitleGoalInfo` | 7 | sim | sim |
| `StoryLineSkipGroupInfo` | 6 | **não** | **não** |
| `CouponShopVersionInfo` | 5 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 5 | **não** | **não** |
| `OpenDialogByItem` | 5 | **não** | **não** |
| `QuestCommonInfo` | 5 | **não** | **não** |
| `TitleInfo` | 5 | sim | sim |
| `ChainBattleInfo` | 4 | **não** | **não** |
| `StoryTagDisplayInfo` | 4 | **não** | **não** |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `QuickQuestInfo` | 3 | **não** | **não** |
| `StoryGoalInfo` | 3 | sim | sim |
| `AllUserGoalInfo` | 2 | sim | sim |
| `CraftShopInfo` | 2 | sim | sim |
| `EqualQuestInfo` | 2 | sim | sim |
| `PatternInfo` | 2 | sim | sim |
| `PatternInfoV2` | 2 | **não** | **não** |
| `HeroPathProgressInfo` | 2 | **não** | **não** |
| `MirageTowerMonsterInfo_Client` | 2 | **não** | **não** |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuestRestrictInfo` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `StorySkipInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep8_ex_story01` | **nenhuma** |
| `quest_s3_ep8_aessidhe` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 81 chaves em `heroes_text_english.txt` do NA com o conteúdo; 81 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.
- História `S3E08`: 13 linhas de história, 587 chaves de texto. IDs: `S3E08_EX_M01_EYEWITNESS`, `S3E08_EX_M02_EVIDENCE`, `S3E08_EX_M03_ROUNDABOUT`, `S3E08_EX_M04_BEHINDSTAGE`, `S3E08_EX_S01_ARCANA`, `S3E08_M01_OMEN`, `S3E08_M02_HERESY`, `S3E08_M03_WIND`, `S3E08_M04_INVESTIGATION`, `S3E08_M05_EXECUTE`, `S3E08_M06_MAGUS`, `S3E08_M07_DOGMA`, `S3E08_M08_HERETICS`.
  O roteiro (fases da história, condições, recompensas) é do servidor e precisa ser reescrito a partir desses textos.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep8-aes-sidhe`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_aessidhe` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.

## 12. O que foi preparado (24/12/2026)

Conteúdo `s3-ep8-aes-sidhe`; nada foi jogado no cliente. Roteiro: N95-9b, N95-9d e N95-9e.

- **Do NA:** fase, objetivos, EXP, atributos do chefe e das seis invocações (HP pela proporção do Lugh: 5.462.185 no chefe), pontos de nascimento do mapa `3_24`, títulos 421145–421148, a essência `sealed_power_s3ep8` e os dois anéis de nível 90 feitos na Bryn. O NA não tem arma, armadura nem conjunto próprios deste chefe.
- **Invocações:** treze `npc_template_maker` no setor 18100, `summon_npc_template_maker_0` a `_12`, desligados, um monstro vivo por vez. 0 a 3 são os Brahas (jovem, jovem `_1`, velho, velho `_1`), 4 a 11 os tentáculos, 12 o Aes Sidhe gigante. Os pares 0/2 e 1/3 saem do roteiro de animação; qual do par é o jovem é escolha nossa.
- **Reconstrução:** pesos de drop (os do Dullahan), raid para 8 e revelada no quadro, setores, em qual cena cada conversa da história acontece.
- **História:** são 13 linhas, 8 principais (`S3E08_M01` a `M08`) e 5 extras (`S3E08_EX_M01` a `M04` e `EX_S01`): o plano contava só as principais.
- **Fora:** `_equal` (Ein Lacher), (pergaminhos `underseal`/`truth` vieram em 25/12) caixa do modo herói.
- **Cenas depois da batalha:** o mapa do NA traz as câmeras e a espada em gatilhos longe do jogador; quem os toca é a conversa, com `force_start_touch <gatilho>`, como as histórias do 1.69 (`S3E00_M03_Oblivion`). No roteiro é o passo `!gatilho` da `seq`. Os gatilhos, os tempos e os efeitos são do mapa; **em que fala cada um toca é reconstrução**, pelo texto:
  - `3_24_ending`, `S3E08_M07_Dogma`: `trigger_camera_morrigan1` antes da fala 3; `trigger_camera_morrigan2` e `trigger_S3EP8_sword_on` antes da 12 (os dois agem 1 s depois, sem escurecer); `trigger_S3EP8_sword_off` antes da 17; `trigger_camera_off_morrigan` antes da 18.
  - `3_23_ending`, `S3E08_M06_Magus`: `trigger_select_camera1` no começo, `2` antes da fala 4 e `3` antes da 13. O mapa não tem gatilho que desligue estas câmeras: a conversa termina na saída da missão. A pena da deusa (`feather_s3ep8`) não é ligada por nada no mapa; o setor 17109 a liga na entrada.
- **Quem já tinha terminado o EP7:** o login abre `S3E08_M01_Omen` (tabela `CONTINUES`).
