# S3 EX — história extra (9 missões de nível 80)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 80.
- **Fases do NA neste conteúdo:** 9.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_morbus`.
- **Mapas novos (BSP):** 0 (0.0 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 444 (219.3 MiB).

Missões de história que reaproveitam mapas antigos. Os BSPs de cada missão não saem do cliente (a ligação fase → mapa é do servidor): precisam ser reconstruídos a partir dos textos da história e das variantes `_return`/`_ex` dos mapas.

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ex01_training` | Continued Training | Perilous Ruins | 80 | 1 | não | 1–1 | S3EX1 | **implementada** (BB-10) |
| `quest_s3_ex02_spite` | Malice | Fomorian Base | 80 | 8 | não | 1–1 | S3EX1 | **implementada** (BB-10) |
| `quest_s3_ex03_coincidence` | An Accidental Meeting | Sewers | 80 | 9 | não | 1–1 | S3EX1 | **implementada** (BB-10) |
| `quest_s3_ex04_revisitation` | A Revisit | Sewers | 80 | 9 | não | 1–1 | S3EX1 | **implementada** (BB-10) |
| `quest_s3_ex05_beyond` | Over the Edge | Ben Chenner Entrance | 80 | 30 | não | 1–1 | S3EX1 | **implementada** (BB-10) |
| `quest_s3_ex06_through` | Far Off Still | Ben Chenner Trailhead | 80 | 31 | não | 1–1 | S3EX1 | **implementada** (BB-10) |
| `quest_s3_ex07_nowhere` | Refuge | Ben Chenner Summit | 80 | 33 | não | 1–1 | S3EX1 | **implementada** (BB-10) |
| `quest_s3_ex08_temple` | The Trial | Lochlann Plains | 80 | 34 | não | 1–1 | S3EX1 | **implementada** (BB-10) |
| `quest_s3_ex09_end` | Drifting | Lochlann Plains | 80 | 34 | não | 1–1 | S3EX1 | **implementada** (BB-10) |

- **Região no quadro do barco (`QuestSet`):** 1 = "Perilous Ruins" (Lv 1 - 10); 8 = "Fomorian Base" (Lv 57 - 59); 9 = "Sewer" (Lv 59 - 60); 30 = "Ben Chenner Entrance" (Lv. 80 - 90); 31 = "Ben Chenner Trailhead" (Lv. 90 - 95); 33 = "Ben Chenner Summit" (Lv. 90 - 95); 34 = "Lochlann Plains" (Lv. 90 - 95). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ex01_training` | 649100 | `kill npc_gnoll watchman` | 1 | principal | 300 | 0 | — |
| `quest_s3_ex02_spite` | 649200 | `kill npc_gnoll infected` | 1 | principal | 1020000 | 0 | — |
| `quest_s3_ex03_coincidence` | 649300 | `kill npc_gnoll infected_elite` | 1 | principal | 1020000 | 0 | — |
| `quest_s3_ex04_revisitation` | 649400 | `kill npc_lizardman ingkara` | 1 | principal | 1020000 | 0 | — |
| `quest_s3_ex05_beyond` | 649500 | `kill npc_morbus epidemia_uniq` | 1 | principal | 1020000 | 0 | — |
| `quest_s3_ex06_through` | 649600 | `kill npc_morbus epidemia_uniq` | 1 | principal | 1020000 | 0 | — |
| `quest_s3_ex07_nowhere` | 649700 | `kill npc_morbus epidemia_uniq` | 1 | principal | 1020000 | 0 | — |
| `quest_s3_ex08_temple` | 649800 | `kill npc_mankind ceara_ex01` | 1 | principal | 1020000 | 0 | — |
| `quest_s3_ex09_end` | 649900 | `kill npc_morbus normal` | 1 | principal | 1020000 | 0 | — |

- `QuestDifficultyInfo`: 54 linhas no NA para 9 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_gnoll` | `watchman` | Wood Man Guard | sim | sim | `models/monster/gnoll/gnoll_watchman.mdl` (já no 1.69) | nv 1, HP 2363, ATK 740, DEF 117 (1 linhas) | 1 |
| `npc_gnoll` | `infected` | Infected Gnoll | sim | sim | `models/monster/gnoll/gnoll_infected.mdl` (já no 1.69) | nv 81, HP 13260, ATK 14600, DEF 11200 (1 linhas) | 1 |
| `npc_gnoll` | `infected_elite` | Infected Elite Gnoll | sim | sim | `models/monster/gnoll/gnoll_infected_unique.mdl` (já no 1.69) | nv 83, HP 260000, ATK 15000, DEF 11600 (1 linhas) | 1 |
| `npc_lizardman` | `ingkara` | Shadow Shaman Ingkara | sim | sim | `models/monster/lizardman/lizardman_ingkara.mdl` (já no 1.69) | nv 62, HP 231168, ATK 12693, DEF 5306 (2 linhas) | 2 |
| `npc_morbus` | `epidemia_uniq` | Epidemius | **não** (só no NA) | sim | `models/monster/morbus/morbus_epidemia.mdl` (já no 1.69) | nv 83, HP 520000, ATK 18000, DEF 11600 (1 linhas) | 1 |
| `npc_mankind` | `ceara_ex01` | Ceara | sim | classe sim, variação **não** | `models/monster/mankind/mankind_fiona.mdl` (já no 1.69) | nv 90, HP 42000, ATK 8090, DEF 4000 (1 linhas) | 0 |
| `npc_morbus` | `normal` | Morbus | **não** (só no NA) | sim | `models/monster/morbus/morbus.mdl` (já no 1.69) | nv 81, HP 13260, ATK 14600, DEF 11200 (1 linhas) | 1 |

- **Roteiros de animação** dos modelos novos: 121 arquivos `.txt`, 227 eventos `AE_*` distintos; 40 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (40): `AE_ADD_ACCUMULATED_STATUS_EFFECT`, `AE_ADD_ACCUM_STATUS_EFFECT`, `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_AVOID_MOTION_SET_DIRECTION`, `AE_CL_ADD_PLAYER_HUD_INFO_HEIGHT`, `AE_CL_ENABLE_EFFECT`, `AE_CL_EYE_TARGET_CUSTOM_DISABLE`, `AE_CL_EYE_TARGET_CUSTOM_ENABLE`, `AE_CL_PLAYSOUND_CUSTOM`, `AE_CL_SNAP_OWNER_EYE_POSITION`, `AE_CL_TEXTURE_TRANSITION`, `AE_CL_UNSNAP_OWNER_EYE_POSITION`, `AE_COMPANION_FORCE_AI_MODE`, `AE_COMPANION_TIRED_SCHED`, `AE_CREATE_CZERN_CONFUSION_HALL`, `AE_DELIA_RAGDOLL_LAUNCH`, `AE_DETACH_ALL_ENTITY`, `AE_DETACH_ANIMATING_PROP`, `AE_DISABLE_COLLISION_EXCEPT_COMBAT_CHARACTER` e mais 20.

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/mankind` | 429 | 303 | 167.3 | 38 | — |
| `materials/models/monster/mankind` | 80 | 47 | 21.6 | — | 13 |
| `models/monster/morbus` | 129 | 55 | 15.1 | — | — |
| `materials/models/monster/morbus` | 106 | 36 | 14.8 | — | — |
| `sound/monster/morbus` | 46 | 3 | 0.5 | — | — |

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 479 | **não** | **não** |
| `QuestDifficultyInfo` | 54 | sim | sim |
| `StoryLineSkipGroupInfo` | 18 | **não** | **não** |
| `ChainBattleInfo` | 9 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 9 | **não** | **não** |
| `PlayGuideAddRecommandInfo` | 9 | **não** | **não** |
| `PlayGuideRecommandDetailInfo` | 9 | **não** | **não** |
| `QuestCommonInfo` | 9 | **não** | **não** |
| `QuestGoalInfo` | 9 | sim | sim |
| `QuestInfo` | 9 | sim | sim |
| `StoryGoalInfo` | 9 | sim | sim |
| `StoryTagDisplayInfo` | 9 | **não** | **não** |
| `StorySkipInfo` | 8 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ex01_training` | **nenhuma** |
| `quest_s3_ex02_spite` | **nenhuma** |
| `quest_s3_ex03_coincidence` | **nenhuma** |
| `quest_s3_ex04_revisitation` | **nenhuma** |
| `quest_s3_ex05_beyond` | **nenhuma** |
| `quest_s3_ex06_through` | **nenhuma** |
| `quest_s3_ex07_nowhere` | **nenhuma** |
| `quest_s3_ex08_temple` | **nenhuma** |
| `quest_s3_ex09_end` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 27 chaves em `heroes_text_english.txt` do NA com o conteúdo; 27 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.
- História `S3EX01`: 11 linhas de história, 698 chaves de texto. IDs: `S3EX01_M00_INTERLUDE`, `S3EX01_M00_TEASING`, `S3EX01_M01_VOICE`, `S3EX01_M02_FRICTION`, `S3EX01_M02_TEST`, `S3EX01_M03_BLOCKADE`, `S3EX01_M04_BREAKTHROUGH`, `S3EX01_M05_PERSUADE`, `S3EX01_M06_CHOICE`, `S3EX01_M07_CHOSEN`, `S3EX01_M08_INTERSECTION`.
  O roteiro (fases da história, condições, recompensas) é do servidor e precisa ser reescrito a partir desses textos.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ex-historia-extra`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_morbus` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
