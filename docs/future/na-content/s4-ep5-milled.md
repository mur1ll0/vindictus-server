# S4 EP5 — Milled

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 110.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_milled`.
- **Mapas novos (BSP):** 3 (98.7 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 263 (95.6 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep5_milled` | Dialectic of Death | Taratha Royal Castle | 110 | 43 | sim | 1–4 | S4EP5 | falta |

- **Região no quadro do barco (`QuestSet`):** 43 = "Taratha Royal Castle" (Lv. 105 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep5_milled` | 663200 | `kill npc_milled general` | 1 | principal | 3000000 | 64700 | growth_stamp |
| `quest_s4_ep5_milled` | 663201 | `hit_count (?!(npc_mankind\|npc_prop_knight\|npc_destroyee)).* .* 8` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep5_milled` | 663202 | `milled_gauge_fail` | 1 | bônus | 0 | 11100 | — |

- `QuestDifficultyInfo`: 4 linhas no NA para 1 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_milled` | `general` | Milo | **não** (só no NA) | **não** | `models/monster/milled/milled.mdl` (falta) | nv 110, HP 22000000, ATK 32020, DEF 35920 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 8 arquivos `.txt`, 65 eventos `AE_*` distintos; 14 não existem em nenhum DLL do 1.69:
  - próprios do chefe (9): `AE_MILLED_END_HELL_PATTERN`, `AE_MILLED_GAUGE_OFF`, `AE_MILLED_GAUGE_ON`, `AE_MILLED_INSTANT_KILL_DISABLE`, `AE_MILLED_INSTANT_KILL_ENABLE`, `AE_MILLED_INSTANT_KILL_EXECUTE`, `AE_MILLED_START_HELL_PATTERN`, `AE_MILLED_SUMMON_LAZER`, `AE_MILLED_TELEPORT_POINT`;
  - genéricos do NA (5): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_SCALE_BONE_ONCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `milled` | 15 | AE 11, COND 1, SCHED 1, TASK 2 | 14 | `CNPC_Milled`, `DT_NPC_Milled` |

<details><summary>Símbolos de <code>milled</code> (15)</summary>

`AE_MILLED_END_HELL_PATTERN` `AE_MILLED_GAUGE_OFF` `AE_MILLED_GAUGE_ON` `AE_MILLED_GAUGE_TICK_CHANGE` `AE_MILLED_GAUGE_VALUE_CHANGE` `AE_MILLED_INSTANT_KILL_DISABLE` `AE_MILLED_INSTANT_KILL_ENABLE` `AE_MILLED_INSTANT_KILL_EXECUTE` `AE_MILLED_START_HELL_PATTERN` `AE_MILLED_SUMMON_LAZER` `AE_MILLED_TELEPORT_POINT` `COND_MILLED_INSTANT_KILL` `SCHED_MILLED_INSTANT_KILL` `TASK_MILLED_INSTANT_KILL_END` `TASK_MILLED_INSTANT_KILL_START`

</details>

- ConVars de `milled`: `debug_milled`, `milled`, `milled_attack_hell`, `milled_attack_hell_wave`, `milled_attack_kill`, `milled_gauge_fail`, `milled_gauge_fail_check`, `status_milled_flame_down`, `status_milled_flame_full`, `status_milled_flame_up`, `status_milled_target`, `take_snatch_milled`, `title_milled_hell`, `title_milled_summon`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_09` | principal | 59.4 | falta | 1088 | 46 | 3 |
| `4_09_bossmap` | principal | 17.2 | falta | 223 | 16 | 0 |
| `4_09_skill` | principal | 22.0 | falta | 334 | 22 | 0 |

- `4_09`: pontos de spawn `spawn_point_summon_01`, `spawn_point_summon_02`, `spawn_point_summon_03`, `spawn_room_01`, `spawn_room_02`, `spawn_room_03`, `spawn_room_04`, `spawn_room_05`, `spawn_room_06`, `spawn_room_07` e mais 19; gatilhos `kill_story_trigger`, `teleport_trig_assist`, `teleport_trig_assist_01`, `teleport_trig_assist_boss`, `trig_before_1`, `trig_bg`, `trig_boss`, `trig_break_wall_01`, `trig_break_wall_02`, `trig_break_wall_boss` e mais 19.
- `4_09_bossmap`: pontos de spawn `spawn_point_summon_01`, `spawn_point_summon_02`, `spawn_point_summon_03`, `spawnpoint_boss`, `spawnpoint_iset`, `spawnpoint_milled`, `spawnpoint_milled_story`; gatilhos `trig_bg`, `trig_boss`, `trig_break_wall_boss`, `trig_end`, `trig_lock_wall_boss`, `trig_milled_cut`, `trig_start`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`, `trigger_skip_cutscene_part_B`.
- `4_09_skill`: pontos de spawn `spawn_point_summon_01`, `spawn_point_summon_02`, `spawn_point_summon_03`, `spawn_room_door_07`, `spawn_room_door_08`, `spawn_room_door_09`, `spawn_room_door_10`; gatilhos `kill_story_trigger`, `teleport_trig_assist_01`, `trig_bg`, `trig_boss`, `trig_break_wall_02`, `trig_break_wall_boss`, `trig_end`, `trig_enter_building_brigit`, `trig_freeze_story_end`, `trig_lock_wall_02` e mais 8.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/milled` | 54 | 54 | 73.4 | — | 3 |
| `models/monster/milled` | 37 | 37 | 18.9 | 10 | — |
| `sound/monster/milled` | 64 | 64 | 2.5 | — | — |
| `effects/monster/milled` | 104 | 104 | 0.8 | — | — |
| `scaleform/item_icon` | 4 | 2 | 0.0 | — | — |
| `expressions/monster/milled` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `monster/milled`, `s4_milled` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 107 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_vehicle.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 64 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 76 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 51 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_npc.txt` | 16 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_weapons.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/monster/uscias.txt` | 1 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 23 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 132 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 19 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 155 | arquivo novo |
| `scripts/soundscapes.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/weapon_meleebase.txt` | 5 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 29 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 4 itens em `ItemClassInfo` do NA com `_milled` no nome: RAREITEM 3, GARBAGE 1.
- Já presentes no laboratório: 2.

### Materiais, receitas e outros

`randomitem_guaranteed_quest_s4_ep5_milled (GARBAGE)`, `sealed_power_milled (RAREITEM)`, `story_milled_memo (RAREITEM)`, `storyitem_milled_treasure (RAREITEM)`.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep5_milled` (9 itens): `sealed_power_milled`, `combine_apart1_lower_lv110_ardri_5_1`, `combine_wpart3_lv110_5_1`, `enchant_scroll[SUFFIX:rage]`, `enchant_scroll[SUFFIX:lament]`, `enchant_scroll[PREFIX:cool]`, `artifact_vampiric_v2_115`, `enhance_elixir_s4ep7`, `jardin_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `StoryGoalInfo` | 174 | sim | sim |
| `QuestGroupComponent` | 109 | **não** | **não** |
| `StoryLineInfo` | 47 | sim | sim |
| `StoryLineSkipGroupInfo` | 42 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 27 | **não** | **não** |
| `ChainStoryInfo` | 12 | **não** | **não** |
| `StoryTagDisplayInfo` | 12 | **não** | **não** |
| `ChainBattleInfo` | 11 | **não** | **não** |
| `ChainingQuestInfo` | 11 | **não** | **não** |
| `ItemClassInfo` | 11 | sim | sim |
| `AutoStoryBg` | 10 | **não** | **não** |
| `StoryLineReplayInfo` | 10 | **não** | **não** |
| `StorySkipInfo` | 9 | **não** | **não** |
| `StatusEffectGroupInfo` | 8 | sim | sim |
| `QuestInfo` | 7 | sim | sim |
| `HeroJumpMissionInfo` | 6 | **não** | **não** |
| `QuestGoalInfo` | 6 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `MonsterInfo` | 4 | sim | sim |
| `QuestDifficultyInfo` | 4 | sim | sim |
| `TitleGoalInfo` | 4 | sim | sim |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `CoreBoostQuestInfo` | 2 | **não** | **não** |
| `EventNotifyV2Info` | 2 | **não** | **não** |
| `GrowthMissionInfo` | 2 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `QuestGroupInfo` | 2 | **não** | **não** |
| `QuestRestrictInfo` | 2 | **não** | **não** |
| `RareCoreItemInfo` | 2 | **não** | **não** |
| `CraftShopInfo` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `ManufactureMaterialInfo` | 1 | sim | sim |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuickBulkRandomItemInfo` | 1 | **não** | **não** |
| `QuickBulkRandomItemRecipeInfo_Client` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `RecipeMaterialInfo` | 1 | sim | sim |
| `TuningDecompositionCostInfo` | 1 | **não** | **não** |
| `TuningDecompositionRewardInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep5_milled` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 1880 chaves em `heroes_text_english.txt` do NA com o conteúdo; 888 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep5-milled`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_milled` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
