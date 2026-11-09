# S4 EP6 — Enok

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 110.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_enok`.
- **Mapas novos (BSP):** 1 (40.3 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 176 (89.6 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep6_enok` | Great Ministry | Sen Mag Forest | 110 | 45 | sim | 1–4 | S4EP6 | falta |

- **Região no quadro do barco (`QuestSet`):** 45 = "Sen Mag Forest" (Lv. 110 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep6_enok` | 663400 | `kill npc_enok general` | 1 | principal | 3000000 | 64700 | growth_stamp |
| `quest_s4_ep6_enok` | 663401 | `hit_count (?!(npc_mankind\|npc_prop_knight)).* .* 8` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep6_enok` | 663402 | `status_effect_count` | 1 | bônus | 0 | 11100 | — |

- `QuestDifficultyInfo`: 4 linhas no NA para 1 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_enok` | `general` | Enok | **não** (só no NA) | **não** | `models/monster/enok/enok.mdl` (falta) | nv 110, HP 22000000, ATK 33050, DEF 37780 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 6 arquivos `.txt`, 86 eventos `AE_*` distintos; 25 não existem em nenhum DLL do 1.69:
  - próprios do chefe (11): `AE_ENOK_DISABLE_TRAIL_POINT`, `AE_ENOK_ENABLE_TRAIL_POINT`, `AE_ENOK_HIGHLIGHT_SUBWEAPON`, `AE_ENOK_KILL_EXECUTION`, `AE_ENOK_KILL_MODE_ACTIVATE`, `AE_ENOK_KILL_TAKE_MOUNT`, `AE_ENOK_PILLAR_MODE_ACTIVATE`, `AE_ENOK_PILLAR_MODE_CURSE`, `AE_ENOK_PILLAR_MODE_FAIL`, `AE_ENOK_PILLAR_MODE_SUCCESS`, `AE_ENOK_REMOVE_KILL_STATUS_EFFECT`;
  - genéricos do NA (14): `AE_CHECK_STUCK_DISABLE`, `AE_CHECK_STUCK_ENABLE`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_FORCE_START_TOUCH_TRIGGER`, `AE_MODIFY_HOLD_IMMUNE_GAUGE`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_NPC_TELEPORT_TO_ENTITY`, `AE_REMOVE_STATUS_EFFECT_IN_RADIUS`, `AE_SCALE_BONE_ONCE`, `AE_SV_NPC_SCREEN_FADE_IN`, `AE_SV_NPC_SCREEN_FADE_OUT`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `enok` | 22 | ACT 2, AE 11, COND 1, SCHED 2, TASK 6 | 12 | `CNPC_Enok`, `DT_NPC_Enok` |

<details><summary>Símbolos de <code>enok</code> (22)</summary>

`ACT_ENOK_KILL` `ACT_ENOK_SPECIAL_RUN` `AE_ENOK_DISABLE_TRAIL_POINT` `AE_ENOK_ENABLE_TRAIL_POINT` `AE_ENOK_HIGHLIGHT_SUBWEAPON` `AE_ENOK_KILL_EXECUTION` `AE_ENOK_KILL_MODE_ACTIVATE` `AE_ENOK_KILL_TAKE_MOUNT` `AE_ENOK_PILLAR_MODE_ACTIVATE` `AE_ENOK_PILLAR_MODE_CURSE` `AE_ENOK_PILLAR_MODE_FAIL` `AE_ENOK_PILLAR_MODE_SUCCESS` `AE_ENOK_REMOVE_KILL_STATUS_EFFECT` `COND_ENOK_KILL` `SCHED_ENOK_KILL` `SCHED_ENOK_SPECIAL` `TASK_ENOK_DO_ACTION` `TASK_ENOK_FACE_TO_PILLAR` `TASK_ENOK_KILL_END` `TASK_ENOK_KILL_PLAY` `TASK_ENOK_MOVE_PATH` `TASK_ENOK_SET_GOAL_TO_SPECIAL_POINT`

</details>

- ConVars de `enok`: `enok_attack_special_begin`, `enok_check_kill_action_start`, `enok_holy_water_bomb`, `enok_p4_teleport`, `enok_poison_mode`, `status_enok_kill_target`, `status_enok_pillar_curse`, `status_enok_pillar_invincible`, `status_enok_poison`, `take_snatch_enok`, `title_enok_clean`, `title_enok_snatch`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_11` | principal | 40.3 | falta | 1434 | 77 | 2 |
| `4_18` | cita `enok` | 65.2 | falta | 274 | 13 | 2 |
| `4_19` | cita `enok` | 47.2 | falta | 278 | 11 | 3 |

- `4_11`: pontos de spawn `spawn_room_01`, `spawn_room_02`, `spawn_room_03`, `spawn_room_04`, `spawn_room_05`, `spawn_room_06`, `spawn_room_07`, `spawn_room_door_01`, `spawn_room_door_02`, `spawn_room_door_03` e mais 7; gatilhos `kill_story_trigger`, `story_sound_boss`, `teleport_trig_assist`, `teleport_trig_assist_boss`, `teleport_trig_assist_boss2`, `trig_before_1`, `trig_before_2`, `trig_before_3`, `trig_boss`, `trig_break_wall_01` e mais 51.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/enok` | 39 | 39 | 73.6 | — | 1 |
| `models/monster/enok` | 24 | 24 | 13.6 | 7 | — |
| `sound/monster/enok` | 25 | 25 | 1.8 | — | — |
| `effects/monster/enok` | 83 | 83 | 0.6 | — | — |
| `scaleform/item_icon` | 2 | 2 | 0.0 | — | — |
| `scripts/monster` | 1 | 1 | 0.0 | — | — |
| `expressions/monster/enok` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `monster/enok`, `s4_enok` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 201 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_vehicle.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 191 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 53 | mesclar no arquivo do 1.69 |
| `scripts/monster/enok.txt` | 12 | arquivo novo |
| `scripts/monster/irusan.txt` | 1 | arquivo novo |
| `scripts/monster/managolem.txt` | 2 | arquivo novo |
| `scripts/monster_bone_flinch.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 7 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 89 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 214 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 33 | arquivo novo |
| `scripts/wide_area_attack.txt` | 27 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 2 itens em `ItemClassInfo` do NA com `_enok` no nome: GARBAGE 1, RAREITEM 1.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`randomitem_guaranteed_quest_s4_ep6_enok (GARBAGE)`, `sealed_power_enok (RAREITEM)`.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep6_enok` (9 itens): `sealed_power_enok`, `combine_apart1_foot_lv110_ardri_5_1`, `combine_apart2_lv110_5_1`, `combine_apart3_lv110_5_1`, `enchant_scroll[PREFIX:twisted]`, `enchant_scroll[PREFIX:nobility]`, `artifact_move_speed_v2_115`, `enhance_elixir_s4ep7`, `jardin_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 76 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 27 | **não** | **não** |
| `StatusEffectGroupInfo` | 12 | sim | sim |
| `ChainingQuestInfo` | 11 | **não** | **não** |
| `HeroJumpMissionInfo` | 6 | **não** | **não** |
| `QuestGoalInfo` | 6 | sim | sim |
| `StoryGoalInfo` | 6 | sim | sim |
| `ItemClassInfo` | 4 | sim | sim |
| `QuestDifficultyInfo` | 4 | sim | sim |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `EventNotifyV2Info` | 3 | **não** | **não** |
| `CoreBoostQuestInfo` | 2 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `MonsterInfo` | 2 | sim | sim |
| `QuestRestrictInfo` | 2 | **não** | **não** |
| `RareCoreItemInfo` | 2 | **não** | **não** |
| `CraftShopInfo` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `ManufactureMaterialInfo` | 1 | sim | sim |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `QuickBulkRandomItemInfo` | 1 | **não** | **não** |
| `QuickBulkRandomItemRecipeInfo_Client` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `RecipeMaterialInfo` | 1 | sim | sim |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |
| `TuningDecompositionCostInfo` | 1 | **não** | **não** |
| `TuningDecompositionRewardInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep6_enok` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 415 chaves em `heroes_text_english.txt` do NA com o conteúdo; 415 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep6-enok`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_enok` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
