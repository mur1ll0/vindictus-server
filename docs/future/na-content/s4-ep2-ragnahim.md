# S4 EP2 extra 1 — Ragnahim

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 105.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_ragnahim`.
- **Mapas novos (BSP):** 1 (2.8 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 216 (151.6 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep2_ex1_ragnahim` | Spearhead of Paradise Lost | Mount Celsina | 105 | 42 | sim | 1–4 | S4EP2_EX1&&!S4EP9 / S4EP2_EX1&&S4EP9 | falta |

- **Região no quadro do barco (`QuestSet`):** 42 = "Mount Celsina" (Lv. 105 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep2_ex1_ragnahim` | 661800 | `kill npc_ragnahim general` | 1 | principal | 2800000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep2_ex1_ragnahim` | 661801 | `player_dead` | 1 | bônus | 0 | 19900 | — |
| `quest_s4_ep2_ex1_ragnahim` | 661802 | `armorbroken` | 5 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 13 linhas no NA para 1 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_ragnahim` | `general` | Ragnahim | **não** (só no NA) | **não** | `models/monster/ragnahim/ragnahim.mdl` (falta) | nv 105, HP 26400000, ATK 29000, DEF 31200 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 6 arquivos `.txt`, 44 eventos `AE_*` distintos; 11 não existem em nenhum DLL do 1.69:
  - próprios do chefe (6): `AE_RAGNAHIM_CHANGE_PHASE`, `AE_RAGNAHIM_FALL_HOSE`, `AE_RAGNAHIM_FORCE_INVINCIBLE_HOSE`, `AE_RAGNAHIM_LOOK_AT_THE_CENTER`, `AE_RAGNAHIM_REMOVE_HOSES`, `AE_RAGNAHIM_SET_HOSE_HITCOUNT`;
  - genéricos do NA (5): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `ragnahim` | 15 | ACT 1, AE 6, COND 2, SCHED 2, TASK 4 | 38 | `CNPC_Ragnahim`, `DT_NPC_Ragnahim` |

<details><summary>Símbolos de <code>ragnahim</code> (15)</summary>

`ACT_RAGNAHIM_DURING` `AE_RAGNAHIM_CHANGE_PHASE` `AE_RAGNAHIM_FALL_HOSE` `AE_RAGNAHIM_FORCE_INVINCIBLE_HOSE` `AE_RAGNAHIM_LOOK_AT_THE_CENTER` `AE_RAGNAHIM_REMOVE_HOSES` `AE_RAGNAHIM_SET_HOSE_HITCOUNT` `COND_RAGNAHIM_MOVE_TO_CENTER` `COND_RAGNAHIM_ROUTE_BLOCKED` `SCHED_RAGNAHIM_MOVE_TO_CENTER` `SCHED_RAGNAHIM_ROUTE_BLOCKED` `TASK_RAGNAHIM_IGNORE_COLLISION_OFF` `TASK_RAGNAHIM_IGNORE_COLLISION_ON` `TASK_RAGNAHIM_MOVE_TO_TARGET` `TASK_RAGNAHIM_ROUTE_BLOCKED`

</details>

- ConVars de `ragnahim`: `ragnahim_attack_absorb`, `ragnahim_attack_absorb_begin`, `ragnahim_attack_absorb_begin_sp`, `ragnahim_attack_absorb_end`, `ragnahim_attack_absorb_end_sp`, `ragnahim_attack_absorb_snatch`, `ragnahim_attack_absorb_snatch_begin`, `ragnahim_attack_absorb_snatch_begin_sp`, `ragnahim_attack_absorb_snatch_end`, `ragnahim_attack_absorb_snatch_end_sp`, `ragnahim_attack_absorb_snatch_sp`, `ragnahim_attack_absorb_sp`, `ragnahim_attack_absorb_success`, `ragnahim_attack_absorb_success_sp`, `ragnahim_attack_snatch`, `ragnahim_attack_snatch_begin`, `ragnahim_attack_snatch_begin_sp`, `ragnahim_attack_snatch_combo2`, `ragnahim_attack_snatch_combo2_begin`, `ragnahim_attack_snatch_combo2_begin_sp`, `ragnahim_attack_snatch_combo2_end`, `ragnahim_attack_snatch_combo2_end_sp`, `ragnahim_attack_snatch_combo2_sp`, `ragnahim_attack_snatch_end`, `ragnahim_attack_snatch_end_sp` e mais 13.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_03` | principal | 2.8 | falta | 235 | 30 | 2 |
| `w_boss04_story` | cita `ragnahim` | 25.9 | falta | 587 | 66 | 0 |

- `4_03`: pontos de spawn `boss_spawn`, `spawnpoint_ragnahim`, `spawnpoint_wordless`; gatilhos `kill_story_trigger`, `trig_before_1`, `trig_bgm`, `trig_bgm_on`, `trig_boss`, `trig_camera_ragnahim_story_01`, `trig_camera_ragnahim_story_01_2`, `trig_camera_ragnahim_story_02`, `trig_camera_ragnahim_story_03`, `trig_camera_ragnahim_story_04` e mais 12.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/doll/doll_ragnahim` | 10 | 10 | 68.3 | — | 1 |
| `models/monster/ragnahim` | 31 | 31 | 37.5 | 2 | — |
| `materials/models/monster/ragnahim` | 14 | 14 | 22.1 | — | 2 |
| `models/monster/playable` | 8 | 8 | 10.8 | 2 | — |
| `models/objects/s4` | 16 | 16 | 4.2 | — | — |
| `sound/monster/ragnahim` | 24 | 24 | 2.5 | — | — |
| `sound/cutscene/s4_ch1_ep2_ex1_ragnahim_start` | 1 | 1 | 2.1 | — | — |
| `models/doll/doll_ragnahim` | 6 | 6 | 1.9 | 2 | — |
| `materials/models/objects/s4` | 11 | 11 | 1.2 | — | 3 |
| `materials/effects` | 4 | 4 | 0.3 | — | — |
| `effects/monster/ragnahim` | 57 | 57 | 0.3 | — | — |
| `scaleform/target_monster` | 2 | 2 | 0.1 | — | — |
| `models/objects/ragnahim_hose` | 6 | 6 | 0.1 | — | — |
| `effects/doll/doll_ragnahim` | 7 | 7 | 0.0 | — | — |
| `scaleform/item_icon` | 3 | 3 | 0.0 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |
| `models/weapon/_monster` | 8 | 8 | 0.0 | 1 | — |
| `resource/story_replay/english` | 1 | 1 | 0.0 | — | — |
| `scaleform/status_effect_icon` | 1 | 1 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `resource/story_replay/koreana` | 1 | 1 | 0.0 | — | — |
| `resource/story_replay/chinese` | 1 | 1 | 0.0 | — | — |
| `resource/story_replay/taiwan` | 1 | 1 | 0.0 | — | — |
| `effects` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `ragnahim` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 220 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 8 | arquivo novo |
| `scripts/animating_area_attack.txt` | 92 | mesclar no arquivo do 1.69 |
| `scripts/doll/doll_entity_data.txt` | 12 | arquivo novo |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 45 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 205 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 100 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 19 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 3 itens em `ItemClassInfo` do NA com `_ragnahim` no nome: AVATAR_DOLL 1, CASHITEM 1, RAREITEM 1.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`randomitem_spirit_create_ragnahim_1t (CASHITEM)`, `sealed_power_ragnahim (RAREITEM)`.

- Roupas de avatar: 1 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep2_ex1_ragnahim` (10 itens): `sealed_power_ragnahim`, `combine_apart1_upper_lv105_milesians_5_1`, `combine_wpart3_lv105_5_1`, `enchant_scroll[SUFFIX:creed]`, `enchant_scroll[SUFFIX:barrier]`, `enchant_scroll[SUFFIX:wish]`, `enchant_scroll[SUFFIX:soul]`, `enchant_scroll[SUFFIX:capture]`, `enchant_scroll[PREFIX:raging]`, `damascus_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 90 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 57 | **não** | **não** |
| `QuestDifficultyInfo` | 16 | sim | sim |
| `QuestGoalInfo` | 13 | sim | sim |
| `MonsterInfo` | 9 | sim | sim |
| `StoryGoalInfo` | 8 | sim | sim |
| `StoryLineSkipGroupInfo` | 7 | **não** | **não** |
| `DoublingScrollQuestInfo` | 6 | **não** | **não** |
| `StatusEffectGroupInfo` | 6 | sim | sim |
| `ChainingQuestInfo` | 4 | **não** | **não** |
| `ItemClassInfo` | 4 | sim | sim |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `QuestInfo` | 3 | sim | sim |
| `EquipItemInfo` | 2 | sim | sim |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `QuestCommonInfo` | 2 | **não** | **não** |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `AutoStoryBg` | 1 | **não** | **não** |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `CoreBoostQuestInfo` | 1 | **não** | **não** |
| `CraftShopInfo` | 1 | sim | sim |
| `DressPointInfo` | 1 | **não** | **não** |
| `DressPointTooltipInfo` | 1 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 1 | **não** | **não** |
| `EventNotify` | 1 | sim | sim |
| `GrowthMissionInfo` | 1 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `ManufactureMaterialInfo` | 1 | sim | sim |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuestRestrictInfo` | 1 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 1 | **não** | **não** |
| `RandomItemV2_Client` | 1 | **não** | **não** |
| `RecipeMaterialInfo` | 1 | sim | sim |
| `StoryLineInfo` | 1 | sim | sim |
| `StoryLineReplayInfo` | 1 | **não** | **não** |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep2_ex1_ragnahim` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 89 chaves em `heroes_text_english.txt` do NA com o conteúdo; 89 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep2-ragnahim`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_ragnahim` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
