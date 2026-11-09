# Redeemers — Laura

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 105.
- **Fases do NA neste conteúdo:** 2.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_laura`, `npc_laura_stem`.
- **Mapas novos (BSP):** 2 (51.7 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 364 (100.1 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_suicide_laura` | Tree of Life | Dimensional Rift | 105 | 9000 | sim | 1–4 | Penalty_struggle_suicide&&SuicideSquad_lv4 / !Penalty_struggle_suicid… | falta |
| `quest_suicide_laura_hell` | [Hell] Tree of Life | Dimensional Rift | 105 | 9000 | sim | 1–4 | Penalty_struggle_suicide&&SuicideSquad_lv4&&SuicideSquad_lv4_hell / !… | falta |

- **Região no quadro do barco (`QuestSet`):** 9000 = "Redeemers" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_suicide_laura` | 911400 | `kill npc_laura general` | 1 | principal | 2054000 | 200000 | — |
| `quest_suicide_laura` | 911401 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_laura` | 911402 | `laura_fail` | 1 | principal | 0 | 0 | — |
| `quest_suicide_laura_hell` | 911600 | `kill npc_laura general_hell` | 1 | principal | 2054000 | 1000000 | — |
| `quest_suicide_laura_hell` | 911601 | `hardcore_fail` | 1 | principal | 0 | 0 | — |

- `QuestDifficultyInfo`: 9 linhas no NA para 2 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_laura` | `general` | Laura | **não** (só no NA) | **não** | `models/monster/laura/laura.mdl` (falta) | nv 105, HP 38000000, ATK 32000, DEF 35500 (2 linhas) | 0 |
| `npc_laura` | `general_hell` | Laura | **não** (só no NA) | **não** | `models/monster/laura/laura.mdl` (falta) | nv 105, HP 380000000, ATK 33050, DEF 37280 (1 linhas) | 0 |
| `npc_laura_stem` | `*` | — | **não** (só no NA) | **não** | `models/monster/laura_stem/laura_stem_phase_02.mdl` (falta) | nv 105, HP 38000000, ATK 32000, DEF 35500 (8 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 8 arquivos `.txt`, 87 eventos `AE_*` distintos; 35 não existem em nenhum DLL do 1.69:
  - próprios do chefe (21): `AE_LAURA_CHANGE_ACTION_COMMAND_TO_STEM`, `AE_LAURA_CLEAR_FORCE_TARGET_PLAYER`, `AE_LAURA_DISABLE_SYNC_CYCLE_WITH_WEAPON`, `AE_LAURA_DO_METEOR_ATTACK`, `AE_LAURA_ENABLE_SYNC_CYCLE_WITH_WEAPON`, `AE_LAURA_FIND_TELEPORT_TARGET_AND_SET_FORCE_TARGET_PLAYER`, `AE_LAURA_INSTANT_KILL_DISABLE`, `AE_LAURA_INSTANT_KILL_ENABLE`, `AE_LAURA_INSTANT_KILL_EXECUTE`, `AE_LAURA_METEOR_PATTERN_COMMAND_TO_STEM`, `AE_LAURA_METEOR_PATTERN_PREPROCESS`, `AE_LAURA_PEER_CAM_UPDATE_TARGET`, `AE_LAURA_START_METEOR_PATTERN`, `AE_LAURA_STEM_CALL_METEOR_ATTACK`, `AE_LAURA_STEM_DISABLE_PROCESS_COMMAND`, `AE_LAURA_STEM_DISABLE_RESTORE_YAW_DURING_AI_ACTION`, `AE_LAURA_STEM_ENABLE_PROCESS_COMMAND`, `AE_LAURA_STEM_ENABLE_RESTORE_YAW_DURING_AI_ACTION`, `AE_LAURA_STEM_LOCK_AIM_COVER_PROP`, `AE_LAURA_TRIGGER_FORCE_START_TOUCH` e mais 1;
  - genéricos do NA (14): `AE_ATTACH_ANIMATING_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CUR_TARGET_EFFECT_DISABLE`, `AE_CUR_TARGET_EFFECT_ENABLE`, `AE_DETACH_ANIMATING_PROP`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_SV_NPC_SCREEN_FADE_IN`, `AE_SV_NPC_SCREEN_FADE_OUT`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`, `AE_WEAPON_PLAY_SEQUENCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `LAURA_` | 53 | ACT 7, AE 23, COND 6, SCHED 7, TASK 10 | 0 | — |

<details><summary>Símbolos de <code>LAURA_</code> (53)</summary>

`ACT_LAURA_ENDING` `ACT_LAURA_ENDING_TEST_SERVER` `ACT_LAURA_INSTANT_KILL_SUCCESS` `ACT_LAURA_METEOR_ATTACK` `ACT_LAURA_METEOR_END` `ACT_LAURA_METEOR_START` `ACT_LAURA_METEOR_WAIT` `AE_LAURA_CHANGE_ACTION_COMMAND_TO_STEM` `AE_LAURA_CLEAR_FORCE_TARGET_PLAYER` `AE_LAURA_DISABLE_SYNC_CYCLE_WITH_WEAPON` `AE_LAURA_DO_METEOR_ATTACK` `AE_LAURA_ENABLE_SYNC_CYCLE_WITH_WEAPON` `AE_LAURA_FIND_TELEPORT_TARGET_AND_SET_FORCE_TARGET_PLAYER` `AE_LAURA_INSTANT_KILL_DISABLE` `AE_LAURA_INSTANT_KILL_ENABLE` `AE_LAURA_INSTANT_KILL_EXECUTE` `AE_LAURA_METEOR_PATTERN_COMMAND_TO_STEM` `AE_LAURA_METEOR_PATTERN_PREPROCESS` `AE_LAURA_PEER_CAM_UPDATE_TARGET` `AE_LAURA_START_METEOR_PATTERN` `AE_LAURA_STEM_APPEAR_LAURA` `AE_LAURA_STEM_CALL_METEOR_ATTACK` `AE_LAURA_STEM_DISABLE_PROCESS_COMMAND` `AE_LAURA_STEM_DISABLE_RESTORE_YAW_DURING_AI_ACTION` `AE_LAURA_STEM_DISAPPEAR_LAURA` `AE_LAURA_STEM_ENABLE_PROCESS_COMMAND` `AE_LAURA_STEM_ENABLE_RESTORE_YAW_DURING_AI_ACTION` `AE_LAURA_STEM_LOCK_AIM_COVER_PROP` `AE_LAURA_TRIGGER_FORCE_START_TOUCH` `AE_LAURA_WIN_COMBAT` `COND_LAURA_ENDING` `COND_LAURA_ENDING_TEST_SERVER` `COND_LAURA_METEOR_PATTERN` `COND_LAURA_PHASE_2ND` `COND_LAURA_SLEEP` `COND_LAURA_STEM_PLAYER_ALL_DIE` `SCHED_LAURA_ENDING` `SCHED_LAURA_ENDING_TEST_SERVER` `SCHED_LAURA_INSTANT_KILL` `SCHED_LAURA_METEOR_PATTERN` `SCHED_LAURA_PHASE_2` `SCHED_LAURA_SLEEP` `SCHED_LAURA_STEM_PLAYER_ALL_DIE` `TASK_LAURA_ENDING` `TASK_LAURA_ENDING_TEST_SERVER` `TASK_LAURA_INSTANT_KILL_SUCCESS` `TASK_LAURA_METEOR_ATTACK` `TASK_LAURA_METEOR_END` `TASK_LAURA_METEOR_START` `TASK_LAURA_METEOR_WAIT` `TASK_LAURA_PHASE_2ND` `TASK_LAURA_SLEEP` `TASK_LAURA_STEM_PLAYER_ALL_DIE`

</details>

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `w_boss04` | principal | 25.8 | falta | 515 | 29 | 2 |
| `w_boss04_story` | principal | 25.9 | falta | 587 | 66 | 0 |
| `start_2023_fullmetal_test` | evento/cutscene | 18.9 | falta | 380 | 33 | 0 |
| `w02` | cita `laura` | 56.5 | falta | 628 | 41 | 3 |

- `w_boss04`: pontos de spawn `spawn_point_laura`, `spawn_point_stem_01`, `spawn_point_stem_02`, `spawn_point_stem_03`, `spawn_point_stem_04`, `spawnpoint_actor_laura`, `spawnpoint_actor_laura_stem_01`, `spawnpoint_actor_laura_stem_02`, `spawnpoint_actor_laura_stem_03`, `spawnpoint_actor_laura_stem_04` e mais 1; gatilhos `trig_bgm`, `trig_bgm_off`, `trig_bgm_on`, `trig_boss`, `trig_laura_end`, `trig_laura_start`, `trig_motion_load`, `trig_phase2_start`, `trig_stem_spawn`, `trigger_skip_cutscene` e mais 2.
- `w_boss04_story`: pontos de spawn `spawn_laura_story_01`, `spawn_macha_story_sector`, `spawn_point_laura`, `spawn_point_stem_01`, `spawn_point_stem_02`, `spawn_point_stem_03`, `spawn_point_stem_04`, `spawn_ragnahim_story_01`, `spawn_ragnahim_story_02`, `spawn_ragnahim_story_03` e mais 12; gatilhos `trig_battle_start`, `trig_before_1`, `trig_before_2`, `trig_bgm`, `trig_bgm_off`, `trig_bgm_on`, `trig_bgm_ragnahim_on`, `trig_boss`, `trig_effect_gate_on1`, `trig_effect_gate_on2` e mais 27.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/laura` | 57 | 57 | 68.9 | — | 2 |
| `models/monster/laura` | 26 | 26 | 19.3 | 7 | — |
| `models/monster/laura_stem` | 30 | 30 | 4.4 | 7 | — |
| `models/_externzhcn/monster` | 5 | 5 | 4.1 | 1 | — |
| `sound/monster/laura` | 74 | 74 | 2.5 | — | — |
| `effects/monster/laura` | 139 | 139 | 0.8 | — | — |
| `effects/monster/laura_stem` | 31 | 31 | 0.2 | — | — |
| `expressions/monster/laura` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `monster/laura`, `s4_laura` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 327 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_vehicle.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 170 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/chat_commands.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 5 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 65 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_npc.txt` | 239 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 267 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 57 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 66 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 360 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 38 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_suicide_laura` (2 itens): `randomitem_squad_clear_lv4_today`, `randomitem_squad_clear_lv4_120`.
- `quest_suicide_laura_hell` (2 itens): `randomitem_squad_clear_lv4_today`, `randomitem_squad_clear_lv4_120`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `CustomizePriceInfo` | 152 | sim | sim |
| `EquipItemInfo` | 121 | sim | sim |
| `ItemClassInfo` | 116 | sim | sim |
| `RandomItemV2Recipe_Client` | 105 | **não** | **não** |
| `CustomizeItemInfo` | 76 | sim | sim |
| `QuestGroupComponent` | 60 | **não** | **não** |
| `DressPointInfo` | 52 | **não** | **não** |
| `CustomizeDefaultInfo` | 50 | sim | sim |
| `ItemClassRarityInfo` | 50 | **não** | **não** |
| `SelectPackageRecipe` | 44 | **não** | **não** |
| `DyeableParts` | 41 | sim | sim |
| `SelectGachaRecipe_Client` | 31 | **não** | **não** |
| `DressPointTooltipInfo` | 30 | **não** | **não** |
| `CouponShopItemInfo` | 29 | sim | sim |
| `InventoryAvatarInfo` | 24 | **não** | **não** |
| `StoryGoalInfo` | 21 | sim | sim |
| `RandomItemV2_Client` | 19 | **não** | **não** |
| `DressSimulatePromotion` | 18 | **não** | **não** |
| `QuestGoalInfo` | 15 | sim | sim |
| `MonsterInfo` | 12 | sim | sim |
| `QuestDifficultyInfo` | 9 | sim | sim |
| `AttendanceReward` | 5 | sim | sim |
| `MonsterDropKeyItemInfo` | 4 | **não** | **não** |
| `QuestInfo` | 4 | sim | sim |
| `StoryLineInfo` | 4 | sim | sim |
| `CountryRestrictItemInfo` | 3 | **não** | **não** |
| `TitleGoalInfo` | 3 | sim | sim |
| `TitleInfo` | 3 | sim | sim |
| `CraftShopInfo` | 2 | sim | sim |
| `QuestCommonInfo` | 2 | **não** | **não** |
| `StatusEffectGroupInfo` | 2 | sim | sim |
| `StoryLineSkipGroupInfo` | 2 | **não** | **não** |
| `SuicideSquadInfo` | 2 | **não** | **não** |
| `WeeklyRaidTicketInfo` | 2 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `ChangeAvatarPartInfo` | 1 | **não** | **não** |
| `Emotion` | 1 | **não** | **não** |
| `FeatureMatrix` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `PatternInfo` | 1 | sim | sim |
| `PatternInfoV2` | 1 | **não** | **não** |
| `PlayGuideAddRecommandInfo` | 1 | **não** | **não** |
| `PlayGuideRecommandDetailInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `StoryLineReplayInfo` | 1 | **não** | **não** |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_suicide_laura` | **nenhuma** |
| `quest_suicide_laura_hell` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 406 chaves em `heroes_text_english.txt` do NA com o conteúdo; 354 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/redeemers-laura`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_laura` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
