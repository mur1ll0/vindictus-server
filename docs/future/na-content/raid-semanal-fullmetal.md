# Raid semanal — Fullmetal

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 115.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_fullmetal`.
- **Mapas novos (BSP):** 1 (56.5 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 823 (405.6 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_weekly_raid_fullmetal` | Hall of Fallen Knights | Space Time Distortion | 115 | 9900 | sim | 1–8 | WeeklyRaid_lv2 | falta |

- **Região no quadro do barco (`QuestSet`):** 9900 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_weekly_raid_fullmetal` | 1000100 | `kill npc_fullmetal general` | 1 | principal | 2054000 | 600000 | — |
| `quest_weekly_raid_fullmetal` | 1000101 | `hardcore_fail` | 1 | principal | 0 | 0 | — |

- `QuestDifficultyInfo`: 4 linhas no NA para 1 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_fullmetal` | `general` | Fallen One Eisen Ritter | **não** (só no NA) | **não** | `models/monster/fullmetal/fullmetal.mdl` (falta) | nv 115, HP 327888000, ATK 41800, DEF 42850 (1 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 19 arquivos `.txt`, 100 eventos `AE_*` distintos; 40 não existem em nenhum DLL do 1.69:
  - próprios do chefe (23): `AE_FULLMETAL_ATTACH_DUMMY_WEAPON`, `AE_FULLMETAL_CALL_GIANT`, `AE_FULLMETAL_CHANGE`, `AE_FULLMETAL_DETACH_DUMMY_WEAPON_ALL`, `AE_FULLMETAL_DISAPPEAR_AND_PAUSE_AI`, `AE_FULLMETAL_GIANT_CALL_GENUINE`, `AE_FULLMETAL_GIANT_FADEOUT`, `AE_FULLMETAL_GIANT_RELEASE_PLAYERS`, `AE_FULLMETAL_GIANT_SNATCH_PLAYERS`, `AE_FULLMETAL_INSTANT_KILL_DISABLE`, `AE_FULLMETAL_INSTANT_KILL_ENABLE`, `AE_FULLMETAL_INSTANT_KILL_EXECUTE`, `AE_FULLMETAL_INTENSIVE_FIRE_SET_CUSTOM_POSITION`, `AE_FULLMETAL_INTENSIVE_FIRE_SET_POSITION_FROM_ANIM_AREA_ATTACK`, `AE_FULLMETAL_INTENSIVE_FIRE_START`, `AE_FULLMETAL_INTENSIVE_FIRE_STOP`, `AE_FULLMETAL_ON_START_CUTSCENE`, `AE_FULLMETAL_SELF_EXPLOSION_CREATE_SWORD`, `AE_FULLMETAL_SELF_EXPLOSION_DO_EXPLODE`, `AE_FULLMETAL_SELF_EXPLOSION_SWORD_ATTACK` e mais 3;
  - genéricos do NA (17): `AE_CHANGE_BODYMODEL`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_DETACH_ALL_ENTITY`, `AE_FORCE_START_TOUCH_TRIGGER`, `AE_NPC_ATTACH_CAM`, `AE_NPC_CHANGE_WEAPON_SKIN`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_NPC_TELEPORT_TO_ENTITY`, `AE_PULLING_ATTACK_BEGIN`, `AE_PULLING_ATTACK_END`, `AE_REMOVE_ANIMATING_AREA_ATTACK`, `AE_REMOVE_STATUS_EFFECT_IN_RADIUS`, `AE_SV_NPC_SCREEN_FADE_IN`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `fullmetal` | 53 | ACT 5, AE 28, COND 5, SCHED 5, TASK 10 | 19 | `CNPC_FullMetal_Giant`, `C_FullMetal_GiantDummy`, `DT_FullMetal_GiantDummy`, `DT_NPC_FullMetal`, `DT_NPC_FullMetal_Giant` |

<details><summary>Símbolos de <code>fullmetal</code> (53)</summary>

`ACT_FULLMETAL_GIANT_ATTACK_1` `ACT_FULLMETAL_GIANT_ATTACK_2` `ACT_FULLMETAL_GIANT_LOSE` `ACT_FULLMETAL_GIANT_MINIGAME` `ACT_FULLMETAL_GIANT_WIN` `AE_FULLMETAL_ATTACH_DUMMY_WEAPON` `AE_FULLMETAL_CALL_GIANT` `AE_FULLMETAL_CHANGE` `AE_FULLMETAL_DETACH_DUMMY_WEAPON` `AE_FULLMETAL_DETACH_DUMMY_WEAPON_ALL` `AE_FULLMETAL_DISAPPEAR_AND_PAUSE_AI` `AE_FULLMETAL_GIANT_CALL_GENUINE` `AE_FULLMETAL_GIANT_FADEOUT` `AE_FULLMETAL_GIANT_KILL_PLAYERS` `AE_FULLMETAL_GIANT_RELEASE_PLAYERS` `AE_FULLMETAL_GIANT_SNATCH_PLAYERS` `AE_FULLMETAL_INSTANT_KILL_DISABLE` `AE_FULLMETAL_INSTANT_KILL_ENABLE` `AE_FULLMETAL_INSTANT_KILL_EXECUTE` `AE_FULLMETAL_INTENSIVE_FIRE_SET_CUSTOM_POSITION` `AE_FULLMETAL_INTENSIVE_FIRE_SET_POSITION_FROM_ANIM_AREA_ATTACK` `AE_FULLMETAL_INTENSIVE_FIRE_START` `AE_FULLMETAL_INTENSIVE_FIRE_STOP` `AE_FULLMETAL_ON_START_CUTSCENE` `AE_FULLMETAL_SELF_EXPLOSION_COVER_SET_ANGLE` `AE_FULLMETAL_SELF_EXPLOSION_COVER_SET_ORIGIN` `AE_FULLMETAL_SELF_EXPLOSION_CREATE_SWORD` `AE_FULLMETAL_SELF_EXPLOSION_DO_EXPLODE` `AE_FULLMETAL_SELF_EXPLOSION_SWORD_ATTACK` `AE_FULLMETAL_WIDE_AREA_ATTACK_CREATE_ENTITY` `AE_FULLMETAL_WIDE_AREA_ATTACK_DO_ATTACK` `AE_FULLMETAL_WIDE_AREA_ATTACK_PLAY_EFFECT` `AE_FULLMETAL_WIDE_AREA_ATTACK_SET_OFFSET` `COND_FULLMETAL_GIANT_LOSE` `COND_FULLMETAL_GIANT_START_MINIGAME` `COND_FULLMETAL_GIANT_WIN` `COND_FULLMETAL_INSTANT_KILL` `COND_FULLMETAL_TEST_SERVER_ENDING` `SCHED_FULLMETAL_GIANT_MINIGAME` `SCHED_FULLMETAL_GIANT_MINIGAME_LOSE` `SCHED_FULLMETAL_GIANT_MINIGAME_WIN` `SCHED_FULLMETAL_INSTANT_KILL` `SCHED_FULLMETAL_TEST_SERVER_ENDING` `TASK_FULLMETAL_GIANT_ATTACK_1` `TASK_FULLMETAL_GIANT_ATTACK_2` `TASK_FULLMETAL_GIANT_LOSE` `TASK_FULLMETAL_GIANT_SPAWN_MOTION` `TASK_FULLMETAL_GIANT_WIN` `TASK_FULLMETAL_INSTANT_KILL` `TASK_FULLMETAL_INSTANT_KILL_FINISHED` `TASK_FULLMETAL_TEST_SERVER_ENDING_COMPLETE` `TASK_FULLMETAL_TEST_SERVER_ENDING_MOTION` `TASK_FULLMETAL_TEST_SERVER_ENDING_RAGDOLL`

</details>

- ConVars de `fullmetal`: `cc_fullmetal_on_end_ending_cutscene`, `fullmetal3_attack_kill`, `fullmetal3_attack_kill_begin`, `fullmetal_attach`, `fullmetal_big_dev`, `fullmetal_cover_prop_radius`, `fullmetal_cutscene_think`, `fullmetal_debug_force_success_minigame`, `fullmetal_debug_self_explosion`, `fullmetal_facing_limit_duration`, `fullmetal_giant_attack_1`, `fullmetal_giant_attack_2`, `fullmetal_giant_attack_end_fail`, `fullmetal_giant_attack_end_win`, `fullmetal_giant_spawn`, `fullmetal_hidden_point_entity`, `fullmetal_test_server_ending`, `sv_fullmetal_report_minigame`, `take_snatch_fullmetal`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `w02` | principal | 56.5 | falta | 628 | 41 | 3 |
| `start_2023_fullmetal_test` | evento/cutscene | 18.9 | falta | 380 | 33 | 0 |

- `w02`: pontos de spawn `spawn_point_big_dummy`, `spawn_point_boss`, `spawn_point_change_01`, `spawn_point_change_02`, `spawn_point_giant`, `spawn_point_giant_dummy`, `spawnpoint_actor_fullmetal`, `spawnpoint_actor_fullmetal2`, `spawnpoint_actor_fullmetal_01`, `spawnpoint_actor_fullmetal_02` e mais 2; gatilhos `trig_attack1`, `trig_attack2`, `trig_boss`, `trig_boss_giant`, `trig_elevator_start`, `trig_fullmetal_3phase`, `trig_fullmetal_6phase`, `trig_fullmetal_end`, `trig_fullmetal_start`, `trig_lock` e mais 19.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/armor/fullmetal` | 24 | 24 | 169.3 | — | 4 |
| `materials/models/monster/fullmetal` | 24 | 24 | 113.3 | — | 4 |
| `models/monster/fullmetal` | 98 | 98 | 49.6 | 23 | — |
| `models/armor/fullmetal` | 188 | 188 | 31.5 | 40 | — |
| `materials/models/weapon/_monster` | 26 | 26 | 20.7 | — | 8 |
| `models/weapon/_monster` | 80 | 80 | 9.0 | 18 | — |
| `sound/monster/fullmetal` | 36 | 36 | 4.1 | — | — |
| `sound/cutscene/s4_ch1_ep7_weeklyraid02_fullmetal` | 4 | 4 | 2.8 | — | — |
| `effects/monster/fullmetal` | 237 | 237 | 1.9 | — | — |
| `models/rear/fullmetal_wing` | 16 | 16 | 1.7 | 4 | — |
| `materials/effects/ey_test` | 2 | 2 | 0.7 | — | — |
| `scaleform/herojump_challenge` | 2 | 2 | 0.4 | — | — |
| `scaleform` | 2 | 2 | 0.3 | — | — |
| `effects/avatar/fullmetal` | 24 | 24 | 0.1 | — | — |
| `models/clip` | 44 | 44 | 0.1 | — | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `sound/effect` | 2 | 2 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | 1 | — |
| `scaleform/item_icon` | 6 | 6 | 0.0 | — | — |
| `csf` | 5 | 5 | 0.0 | — | — |
| `models/objects/start` | 1 | 1 | 0.0 | 1 | — |

- A lista é por nome (palavras `fullmetal` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 250 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 112 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 54 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_player.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 486 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 44 | mesclar no arquivo do 1.69 |
| `scripts/practice_mode.txt` | 7 | arquivo novo |
| `scripts/projectile.txt` | 68 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 271 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 30 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 67 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `ItemClassInfo` | 27 | sim | sim |
| `QuestGroupComponent` | 12 | **não** | **não** |
| `StatusEffectGroupInfo` | 9 | sim | sim |
| `MonsterInfo` | 6 | sim | sim |
| `HeroJumpChallengeInfo` | 4 | **não** | **não** |
| `QuestDifficultyInfo` | 4 | sim | sim |
| `QuestRestrictInfo` | 4 | **não** | **não** |
| `QuestGoalInfo` | 2 | sim | sim |
| `WeeklyRaidTicketInfo` | 2 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `CoreBoostQuestInfo` | 1 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 1 | **não** | **não** |
| `QuestBonusSailingInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestCountSharingGroupInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `StartMovieInfo` | 1 | **não** | **não** |
| `TitleGoalInfo` | 1 | sim | sim |
| `TitleInfo` | 1 | sim | sim |
| `WeeklyRaidInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_weekly_raid_fullmetal` | **nenhuma** |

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
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/raid-semanal-fullmetal`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_fullmetal` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
