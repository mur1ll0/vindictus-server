# S4 EP3 extra — Taratan

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 105.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_taratan`.
- **Mapas novos (BSP):** 3 (70.1 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 172 (84.4 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep3_ex1_taratan` | Royal Castle Dungeon | Taratha Royal Castle | 105 | 43 | sim | 1–4 | S4EP3_EX1&&!S4EP9 / S4EP3_EX1&&S4EP9 | falta |

- **Região no quadro do barco (`QuestSet`):** 43 = "Taratha Royal Castle" (Lv. 105 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep3_ex1_taratan` | 662700 | `kill npc_taratan general` | 1 | principal | 2800000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep3_ex1_taratan` | 662701 | `hit_count (?!(npc_mankind\|npc_prop_knight)).* .* 5` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep3_ex1_taratan` | 662702 | `status_effect_count` | 1 | bônus | 0 | 11100 | — |

- `QuestDifficultyInfo`: 13 linhas no NA para 1 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_taratan` | `general` | Tarathan | **não** (só no NA) | **não** | `models/monster/taratan/taratan.mdl` (falta) | nv 105, HP 26400000, ATK 30000, DEF 32300 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 7 arquivos `.txt`, 46 eventos `AE_*` distintos; 15 não existem em nenhum DLL do 1.69:
  - próprios do chefe (3): `AE_TARATAN_REMOVE_SNATCH_STATUS_EFFECT`, `AE_TARATAN_STAMP_IN_THE_CENTER`, `AE_TARATAN_TRY_SNATCH_ATTACK`;
  - genéricos do NA (12): `AE_CHECK_SUBGOAL`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CREATE_RANDOM_WIDE_AREA_ATTACK`, `AE_FULL_RESTORE_HOLD_IMMUNE_GAUGE`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_SV_NPC_SCREEN_FADE_IN`, `AE_SV_NPC_SCREEN_FADE_OUT`, `AE_SV_PLAY_EFFECT_IF`, `AE_WEAKPOINT_EVENT`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `taratan` | 18 | ACT 3, AE 6, COND 3, SCHED 3, TASK 3 | 16 | `CNPC_Taratan`, `DT_NPC_Taratan` |

<details><summary>Símbolos de <code>taratan</code> (18)</summary>

`ACT_TARATAN_ATTACK_JUMP_DURING` `ACT_TARATAN_ATTACK_JUMP_END` `ACT_TARATAN_SNATCH_SUCCESS` `AE_TARATAN_CHANGE_PHASE` `AE_TARATAN_LOCK_YAW` `AE_TARATAN_LOOK_AT_THE_CENTER` `AE_TARATAN_REMOVE_SNATCH_STATUS_EFFECT` `AE_TARATAN_STAMP_IN_THE_CENTER` `AE_TARATAN_TRY_SNATCH_ATTACK` `COND_TARATAN_MOVE_TO_CENTER_DURING` `COND_TARATAN_MOVE_TO_CENTER_END` `COND_TARATAN_ROTATE_TO_TARGET` `SCHED_TARATAN_MOVE_TO_CENTER_DURING` `SCHED_TARATAN_MOVE_TO_CENTER_END` `SCHED_TARATAN_ROTATE_TO_TARGET` `TASK_TARATAN_MOVE_TO_TARGET_DURING` `TASK_TARATAN_MOVE_TO_TARGET_END` `TASK_TARATAN_ROTATE_TO_TARGET`

</details>

- ConVars de `taratan`: `status_taratan_fire_burn`, `status_taratan_snatch_try`, `taratan_attack_jump_end`, `taratan_attack_snatch_5combo`, `taratan_attack_snatch_rage_rush`, `taratan_attack_snatch_success`, `taratan_fire_burn_explosion`, `taratan_fireburn_delaytime`, `taratan_ground_center_point`, `taratan_safe_radius`, `taratan_turnangle`, `taratan_turnspeed`, `taratan_wide_rage_blue`, `taratan_wide_rage_red`, `title_taratan_snatch`, `title_taratan_wide`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_06` | principal | 27.0 | falta | 1717 | 46 | 2 |
| `4_06_skill` | principal | 22.2 | falta | 693 | 17 | 0 |
| `4_06_skill2` | principal | 21.0 | falta | 730 | 16 | 0 |
| `w03` | cita `taratan` | 38.3 | falta | 553 | 49 | 3 |

- `4_06`: pontos de spawn `spawn_room_01`, `spawn_room_02`, `spawn_room_03`, `spawn_room_04`, `spawn_room_05`, `spawn_room_06`, `spawn_room_07`, `spawn_room_08`, `spawn_room_hall_01`, `spawn_room_hall_02` e mais 15; gatilhos `kill_story_trigger`, `teleport_trig_assist_01`, `teleport_trig_assist_02`, `teleport_trig_assist_boss`, `teleport_trig_assist_boss_01`, `trig_before_1`, `trig_boss`, `trig_break_wall_01`, `trig_break_wall_02`, `trig_break_wall_boss` e mais 18.
- `4_06_skill`: pontos de spawn `spawnpoint_taratan`, `spawnpoint_taratan_sector01`, `spawnpoint_taratan_sector02`, `spawnpoint_taratan_sector03`; gatilhos `teleport_trig_assist_boss_01`, `trig_boss`, `trig_break_wall_02`, `trig_break_wall_boss`, `trig_lock_wall_02`, `trig_lock_wall_boss`, `trig_start`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`.
- `4_06_skill2`: pontos de spawn `spawnpoint_taratan`, `spawnpoint_taratan_sector01`, `spawnpoint_taratan_sector02`, `spawnpoint_taratan_sector03`; gatilhos `teleport_trig_assist_boss_01`, `trig_boss`, `trig_break_wall_02`, `trig_break_wall_boss`, `trig_lock_wall_02`, `trig_lock_wall_boss`, `trig_start`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/taratan` | 31 | 31 | 56.4 | — | 4 |
| `models/monster/taratan` | 33 | 33 | 22.2 | 10 | — |
| `scaleform/loading/banner` | 2 | 2 | 2.0 | — | — |
| `sound/cutscene/s4_ch1_ep3_ex1_taratan` | 1 | 1 | 1.2 | — | — |
| `scaleform/loading` | 5 | 5 | 1.0 | — | — |
| `sound/monster/taratan` | 19 | 19 | 0.8 | — | — |
| `effects/monster/taratan` | 75 | 75 | 0.5 | — | — |
| `materials/worlds4/construct` | 2 | 2 | 0.3 | — | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | 1 | — |
| `scaleform/item_icon` | 1 | 1 | 0.0 | — | — |
| `csf` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `taratan` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 198 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 47 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 25 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 72 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 141 | arquivo novo |
| `scripts/wide_area_attack.txt` | 29 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep3_ex1_taratan` (9 itens): `combine_apart1_foot_lv105_milesians_5_1`, `combine_apart2_lv105_5_1`, `enchant_scroll[SUFFIX:creed]`, `enchant_scroll[SUFFIX:barrier]`, `enchant_scroll[SUFFIX:wish]`, `enchant_scroll[SUFFIX:soul]`, `enchant_scroll[SUFFIX:capture]`, `enchant_scroll[PREFIX:intense]`, `damascus_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 74 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 27 | **não** | **não** |
| `QuestDifficultyInfo` | 13 | sim | sim |
| `QuestGoalInfo` | 9 | sim | sim |
| `MonsterInfo` | 7 | sim | sim |
| `EventNotifyV2Info` | 4 | **não** | **não** |
| `StatusEffectGroupInfo` | 4 | sim | sim |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `ChainingQuestInfo` | 3 | **não** | **não** |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `StoryGoalInfo` | 3 | sim | sim |
| `StoryLineSkipGroupInfo` | 3 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `QuestInfo` | 2 | sim | sim |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 1 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `ItemClassInfo` | 1 | sim | sim |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `StorySkipInfo` | 1 | **não** | **não** |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep3_ex1_taratan` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 37 chaves em `heroes_text_english.txt` do NA com o conteúdo; 37 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep3-taratan`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_taratan` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
