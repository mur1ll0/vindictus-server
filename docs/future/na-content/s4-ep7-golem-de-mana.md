# S4 EP7 extra 1 — Golem de Mana

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 115.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_mana_golem`.
- **Mapas novos (BSP):** 1 (28.9 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 241 (41.8 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep7_ex1_mana_golem` | The Sanctuary of Reconstruction | Dimensional Rift | 115 | 44 | sim | 1–4 | S4EP7_EX1 | falta |

- **Região no quadro do barco (`QuestSet`):** 44 = "Dimensional Rift" (Lv. 110 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep7_ex1_mana_golem` | 663500 | `kill npc_mana_golem general` | 1 | principal | 6400000 | 97000 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep7_ex1_mana_golem` | 663501 | `hit_count (?!(npc_deathfreeze\|npc_golem)).* .* 8` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep7_ex1_mana_golem` | 663502 | `status_effect_count` | 1 | bônus | 0 | 11100 | — |
| `quest_s4_ep7_ex1_mana_golem` | 663503 | `kill npc_mana_golem general` | 1 | bônus | 0 | 0 | heorplus_stamp |

- `QuestDifficultyInfo`: 5 linhas no NA para 1 fases (dificuldades 1–6; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_mana_golem` | `general` | Emmett | **não** (só no NA) | **não** | `models/monster/mana_golem/mana_golem.mdl` (falta) | nv 115, HP 22000000, ATK 33850, DEF 40180 (3 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 6 arquivos `.txt`, 76 eventos `AE_*` distintos; 27 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (27): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CL_HIDE_QUICKSLOT_HIGHLIGHT`, `AE_CL_SHOW_QUICKSLOT_HIGHLIGHT`, `AE_FORCE_START_TOUCH_TRIGGER`, `AE_HITTED_TITLE_ENABLE`, `AE_MANAGOLEM_BREAK_ALL_METALPARTS`, `AE_MANAGOLEM_BREAK_EFFECT_SET`, `AE_MANAGOLEM_DISABLE_BREAK_CORES`, `AE_MANAGOLEM_DISABLE_BREAK_METALPARTS`, `AE_MANAGOLEM_DISABLE_EFFECT`, `AE_MANAGOLEM_DISABLE_TRAIL_POINT`, `AE_MANAGOLEM_ENABLE_BREAK_METALPARTS`, `AE_MANAGOLEM_ENABLE_EFFECT`, `AE_MANAGOLEM_ENABLE_TRAIL_POINT`, `AE_MANAGOLEM_INSTANT_KILL_DISABLE`, `AE_MANAGOLEM_INSTANT_KILL_ENABLE`, `AE_MANAGOLEM_INSTANT_KILL_EXECUTE`, `AE_MODIFY_HOLD_IMMUNE_GAUGE`, `AE_NPC_ATTACH_CAM` e mais 7.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `MANAGOLEM` | 23 | ACT 2, AE 14, COND 1, SCHED 2, TASK 4 | 0 | `CNPC_ManaGolem`, `DT_NPC_ManaGolem` |
| `MANA_GOLEM` | 0 | — | 0 | — |

<details><summary>Símbolos de <code>MANAGOLEM</code> (23)</summary>

`ACT_HEROES_MANAGOLEM_ALL_BROKEN_METAL_PARTS` `ACT_HEROES_MANAGOLEM_SUCCESS_BROKEN_CORES` `AE_MANAGOLEM_BREAK_ALL_METALPARTS` `AE_MANAGOLEM_BREAK_EFFECT_SET` `AE_MANAGOLEM_DISABLE_BREAK_CORES` `AE_MANAGOLEM_DISABLE_BREAK_METALPARTS` `AE_MANAGOLEM_DISABLE_EFFECT` `AE_MANAGOLEM_DISABLE_TRAIL_POINT` `AE_MANAGOLEM_ENABLE_BREAK_CORES` `AE_MANAGOLEM_ENABLE_BREAK_METALPARTS` `AE_MANAGOLEM_ENABLE_EFFECT` `AE_MANAGOLEM_ENABLE_TRAIL_POINT` `AE_MANAGOLEM_INSTANT_KILL_DISABLE` `AE_MANAGOLEM_INSTANT_KILL_ENABLE` `AE_MANAGOLEM_INSTANT_KILL_EXECUTE` `AE_MANAGOLEM_RESTORE_ALL_METALPARTS` `COND_MANAGOLEM_INSTANT_KILL` `SCHED_MANAGOLEM_INSTANT_KILL` `SCHED_MANAGOLEM_PLAY_IDEAL_ACTIVITY` `TASK_MANAGOLEM_INSTANT_KILL_END` `TASK_MANAGOLEM_INSTANT_KILL_START` `TASK_MANAGOLEM_PLAY_IDEAL_ACTIVITY` `TASK_MANAGOLEM_PLAY_INSTANT_KILL_SEQUENCE`

</details>

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_12` | principal | 28.9 | falta | 463 | 26 | 3 |
| `start_2023_fullmetal_test` | evento/cutscene | 18.9 | falta | 380 | 33 | 0 |
| `w02` | cita `mana_golem` | 56.5 | falta | 628 | 41 | 3 |

- `4_12`: pontos de spawn `spawnpoint_boss`, `spawnpoint_mana_golem`, `spawnpoint_way_01`, `spawnpoint_way_02`, `spawnpoint_way_03`, `spawnpoint_way_04`, `spawnpoint_way_05`, `spawnpoint_way_06`, `spawnpoint_way_07`, `spawnpoint_way_08` e mais 3; gatilhos `trig_activate_electricattack_2nd_area`, `trig_assist`, `trig_assist_boss`, `trig_assist_wait`, `trig_boss`, `trig_break`, `trig_break_wall_02`, `trig_deactivate_electricattack_2nd_area`, `trig_floor_3rd_area_down`, `trig_floor_3rd_area_up` e mais 12.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/mana_golem` | 15 | 15 | 20.1 | — | 5 |
| `models/monster/mana_golem` | 55 | 55 | 11.9 | 14 | — |
| `sound/cutscene/s4_ch1_ep6_ex_mana_golem_start` | 1 | 1 | 6.5 | — | — |
| `sound/monster/mana_golem` | 22 | 22 | 2.3 | — | — |
| `effects/monster/mana_golem` | 143 | 143 | 0.9 | — | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | 1 | — |
| `scaleform/item_icon` | 2 | 2 | 0.0 | — | — |
| `scaleform/status_effect_icon` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `mana_golem` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 95 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 26 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 30 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 184 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 33 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 106 | arquivo novo |
| `scripts/wide_area_attack.txt` | 9 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 1 itens em `ItemClassInfo` do NA com `_mana_golem` no nome: GARBAGE 1.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`randomitem_guaranteed_quest_s4_ep7_ex1_mana_golem (GARBAGE)`.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep7_ex1_mana_golem` (8 itens): `sealed_power_managolem`, `combine_apart1_upper_lv115_orna_5_1`, `combine_wpart4_lv115_5_1`, `combine_wpart5_lv115_5_1`, `enchant_scroll[PREFIX:forgotten]`, `enchant_scroll[PREFIX:ancient]`, `enhance_elixir_s4ep7`, `jardin_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 62 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 39 | **não** | **não** |
| `HeroJumpMissionInfo` | 21 | **não** | **não** |
| `ChainingQuestInfo` | 15 | **não** | **não** |
| `ConditionInfo` | 7 | **não** | **não** |
| `StatusEffectGroupInfo` | 7 | sim | sim |
| `QuestDifficultyInfo` | 5 | sim | sim |
| `TitleGoalInfo` | 5 | sim | sim |
| `QuestGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `CoreBoostQuestInfo` | 3 | **não** | **não** |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `MonsterInfo` | 3 | sim | sim |
| `QuestRestrictInfo` | 3 | **não** | **não** |
| `ConditionGroupInfo` | 2 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `ItemClassInfo` | 2 | sim | sim |
| `AllUserGoalInfo` | 1 | sim | sim |
| `CraftShopInfo` | 1 | sim | sim |
| `EventNotifyV2Info` | 1 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 1 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `QuickBulkRandomItemInfo` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `RareCoreItemInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep7_ex1_mana_golem` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 36 chaves em `heroes_text_english.txt` do NA com o conteúdo; 36 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep7-golem-de-mana`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_mana_golem` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
