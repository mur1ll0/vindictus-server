# S3 EP14 — Marject

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 100.
- **Fases do NA neste conteúdo:** 1 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_marject`.
- **Mapas novos (BSP):** 1 (7.6 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 169 (53.6 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep14_marject` | Dungeon Laboratory | Rocheste Outskirts | 100 | 40 | sim | 1–4 | S3EP14&&!S4EP7 / S3EP14&&S4EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 40 = "Rocheste Outskirts" (Lv. 100 - 105). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep14_marject_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep14_marject` | 660800 | `kill npc_marject general` | 1 | principal | 2600000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep14_marject` | 660801 | `player_dead` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep14_marject` | 660802 | `armorbroken` | 5 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 17 linhas no NA para 2 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_marject` | `general` | Marject | **não** (só no NA) | **não** | `models/monster/marject/marject.mdl` (falta) | nv 100, HP 24667500, ATK 26000, DEF 27000 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 5 arquivos `.txt`, 49 eventos `AE_*` distintos; 5 não existem em nenhum DLL do 1.69:
  - próprios do chefe (1): `AE_MARJECT_ENABLE_COLLISION_WITH_PLAYER`;
  - genéricos do NA (4): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_PARTICLE_ATTACK_END`, `AE_REMOVE_ANIMATING_AREA_ATTACK`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `marject` | 23 | ACT 12, AE 1, COND 2, SCHED 2, TASK 6 | 16 | `CNPC_Marject`, `DT_NPC_Marject` |

<details><summary>Símbolos de <code>marject</code> (23)</summary>

`ACT_MARJECT_CLIMB_BEGIN` `ACT_MARJECT_CLIMB_BEGIN_SP` `ACT_MARJECT_CLIMB_DURING` `ACT_MARJECT_CLIMB_DURING_SP` `ACT_MARJECT_CLIMB_END` `ACT_MARJECT_CLIMB_END_SP` `ACT_MARJECT_CLIMB_PROJECTILE` `ACT_MARJECT_CLIMB_PROJECTILE_SP` `ACT_MARJECT_CLIMB_RUN` `ACT_MARJECT_CLIMB_RUN_SP` `ACT_MARJECT_PHASE_CHANGE` `ACT_MARJECT_PHASE_CHANGE_SP` `AE_MARJECT_ENABLE_COLLISION_WITH_PLAYER` `COND_MARJECT_ENABLE_TO_CLIMB` `COND_MARJECT_ENABLE_TO_CLIMB_CUTSCENE` `SCHED_MARJECT_CLIMB` `SCHED_MARJECT_CLIMB_CUTSCENE` `TASK_MARJECT_CLIMB_BEGIN` `TASK_MARJECT_CLIMB_DURING` `TASK_MARJECT_CLIMB_END` `TASK_MARJECT_CLIMB_FACE_CLIMB_POINT` `TASK_MARJECT_CLIMB_GET_PATH_TO_CLIMB_POINT` `TASK_MARJECT_CLIMB_PROJECTILE`

</details>

- ConVars de `marject`: `debuff_marject`, `debuff_marject_icon`, `debug_marject_climb_info`, `debug_marject_duel`, `debug_marject_force_climb`, `debug_marject_ignore_climb_cool`, `marject_attack_climb_ready`, `marject_climb_cool`, `marject_climb_distance`, `marject_flame_gauge_max`, `marject_flame_gauge_min`, `marject_flame_gauge_variation_per_sec_in_area`, `marject_flame_gauge_variation_per_sec_out_of_area`, `marject_max_jump_distance`, `marject_min_jump_distance`, `marject_poison`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_31` | principal | 7.6 | falta | 228 | 20 | 2 |

- `3_31`: pontos de spawn `boss_spawn`, `spawnpoint_marject`; gatilhos `door_trigger`, `door_trigger_close`, `trig_boss`, `trig_center_penalty`, `trig_drop`, `trig_equal`, `trig_marject_start`, `trig_start_story`, `trig_teleport`, `trig_teleport_01` e mais 4.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/marject` | 22 | 22 | 13.4 | 1 | — |
| `materials/models/monster/marject` | 7 | 7 | 12.7 | — | — |
| `materials/worlds2/construct` | 20 | 20 | 8.7 | — | — |
| `models/monster/playable` | 8 | 8 | 7.1 | 2 | — |
| `materials/models/objects/m_raid` | 25 | 25 | 5.5 | — | 3 |
| `models/objects/m_raid` | 31 | 31 | 2.6 | — | — |
| `sound/cutscene/s3_ch3_ep4_marject_start` | 1 | 1 | 1.5 | — | — |
| `scaleform/loading/banner` | 1 | 1 | 0.9 | — | — |
| `materials/worlds2/blend` | 2 | 2 | 0.7 | — | — |
| `materials/decals` | 6 | 6 | 0.3 | — | — |
| `scaleform/target_monster` | 3 | 3 | 0.2 | — | — |
| `effects/monster/marject` | 34 | 34 | 0.2 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |
| `scaleform/item_icon` | 1 | 1 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `models/objects/start` | 4 | 4 | 0.0 | — | — |
| `materials/worlds2/nature` | 1 | 1 | 0.0 | — | — |
| `scripts/monster` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `marject` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 236 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 8 | arquivo novo |
| `scripts/animating_area_attack.txt` | 18 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/monster/marject.txt` | 1 | arquivo novo |
| `scripts/npc_variations.txt` | 208 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 5 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 59 | arquivo novo |
| `scripts/status_effect.txt` | 3 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep14_marject` (8 itens): `combine_apart1_foot_lv100_macha_5_1`, `combine_apart3_lv100_5_1`, `enchant_scroll[PREFIX:chaos]`, `enchant_scroll[PREFIX:illimitable]`, `enchant_scroll[PREFIX:meaningful]`, `enchant_scroll[PREFIX:objective]`, `enchant_scroll[PREFIX:weep]`, `enchant_scroll[SUFFIX:soul]`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 103 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 100 | **não** | **não** |
| `EqualQuestDifficulty` | 37 | **não** | **não** |
| `QuestDifficultyInfo` | 20 | sim | sim |
| `QuestGoalInfo` | 10 | sim | sim |
| `MonsterInfo` | 7 | sim | sim |
| `QuestInfo` | 4 | sim | sim |
| `StatusEffectGroupInfo` | 4 | sim | sim |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `QuestCommonInfo` | 3 | **não** | **não** |
| `SelectPackageRecipe` | 3 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 2 | **não** | **não** |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 2 | **não** | **não** |
| `TitleGoalInfo` | 2 | sim | sim |
| `TitleInfo` | 2 | sim | sim |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `EqualQuestInfo` | 1 | sim | sim |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `ItemClassInfo` | 1 | sim | sim |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuestRestrictInfo` | 1 | **não** | **não** |
| `StoryGoalInfo` | 1 | sim | sim |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep14_marject` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 31 chaves em `heroes_text_english.txt` do NA com o conteúdo; 31 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep14-marject`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_marject` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
