# Red Moon's Energy (masmorras de farm da S4)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 110.
- **Fases do NA neste conteúdo:** 4.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** nenhuma (só variações de classes que o 1.69 já tem, ou conteúdo sem monstro próprio).
- **Mapas novos (BSP):** 8 (76.5 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 456 (208.7 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep1_farming_01` | Bathed in Red | Red Moon's Energy | 110 | 10000 | não | 1–1 | S4EP1&&!FarmingDungeon_02 / S4EP1&&FarmingDungeon_02 | falta |
| `quest_s4_ep2_farming_02` | Ainle at Stake | Red Moon's Energy | 110 | 10000 | não | 1–1 | FarmingDungeon_02 | falta |
| `quest_s4_ep3_farming_03` | Ortel Castle in Red | Red Moon's Energy | 110 | 10000 | não | 1–1 | FarmingDungeon_03 | falta |
| `quest_s4_ep7_farming_04` | Hilder Forest Ruins in Red | Red Moon's Energy | 110 | 10000 | não | 1–1 | FarmingDungeon_04 | falta |

- **Região no quadro do barco (`QuestSet`):** 10000 = "Red Moon's Energy" (Lv 110 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep1_farming_01` | 2010000 | `kill (npc_seiren queen_monarka_farming_01\|npc_pirate captain_farming_…` | 1 | principal | 16000000 | 25200 | — |
| `quest_s4_ep1_farming_01` | 2010001 | `kill npc_seiren .*(_strong_.*\|_charge_magic.*)` | 3 | bônus | 0 | 4200 | — |
| `quest_s4_ep1_farming_01` | 2010002 | `kill npc_pirate .*(_normal_attack.*\|evy_magic_bolt_new.*\|evy_magic_bo…` | 5 | bônus | 0 | 4200 | — |
| `quest_s4_ep1_farming_01` | 2010003 | `destroynamedprop (ep[0-9]*_ore.*\|ore.*)` | 1 | bônus | 0 | 4200 | — |
| `quest_s4_ep1_farming_01` | 2010004 | `gathering (gathering_s4ep1_farming\|rare_gathering_s4ep1_farming)` | 1 | bônus | 0 | 4200 | — |
| `quest_s4_ep2_farming_02` | 2010100 | `kill (npc_goblin kalish_farming_02\|npc_vampire prince_farming_02\|npc_…` | 1 | principal | 16000000 | 25200 | — |
| `quest_s4_ep2_farming_02` | 2010101 | `kill npc_vampire .*(_strong_.*\|_charge_magic.*)` | 3 | bônus | 0 | 4200 | — |
| `quest_s4_ep2_farming_02` | 2010102 | `kill npc_goblin .*(_normal_attack.*\|evy_magic_bolt_new.*\|evy_magic_bo…` | 5 | bônus | 0 | 4200 | — |
| `quest_s4_ep2_farming_02` | 2010103 | `destroynamedprop (ep[0-9]*_ore.*\|ore.*)` | 1 | bônus | 0 | 4200 | — |
| `quest_s4_ep2_farming_02` | 2010104 | `gathering (gathering_s4ep1_farming\|rare_gathering_s4ep1_farming)` | 1 | bônus | 0 | 4200 | — |
| `quest_s4_ep3_farming_03` | 2010200 | `kill npc_mankind ingkells_farming_03` | 1 | principal | 16000000 | 25200 | — |
| `quest_s4_ep3_farming_03` | 2010201 | `kill npc_attackdog small_farming_03.*(_strong_.*\|_charge_magic.*)` | 3 | bônus | 0 | 4200 | — |
| `quest_s4_ep3_farming_03` | 2010202 | `kill npc_prop_knight small_farming_03` | 3 | bônus | 0 | 4200 | — |
| `quest_s4_ep3_farming_03` | 2010203 | `destroynamedprop (ep[0-9]*_ore.*\|ore.*)` | 1 | bônus | 0 | 4200 | — |
| `quest_s4_ep3_farming_03` | 2010204 | `gathering (gathering_s4ep1_farming\|rare_gathering_s4ep1_farming)` | 1 | bônus | 0 | 4200 | — |
| `quest_s4_ep7_farming_04` | 2010300 | `kill (npc_troll taonu_farming_04\|npc_troll klaus_farming_04)` | 1 | principal | 16000000 | 25200 | — |
| `quest_s4_ep7_farming_04` | 2010301 | `kill npc_troll small_farming_04.*(_strong_.*\|_charge_magic.*)` | 3 | bônus | 0 | 4200 | — |
| `quest_s4_ep7_farming_04` | 2010302 | `kill npc_troll ranger_farming_04` | 10 | bônus | 0 | 4200 | — |
| `quest_s4_ep7_farming_04` | 2010303 | `destroynamedprop (ep[0-9]*_ore.*\|ore.*)` | 1 | bônus | 0 | 4200 | — |
| `quest_s4_ep7_farming_04` | 2010304 | `gathering (gathering_s4ep1_farming\|rare_gathering_s4ep1_farming)` | 1 | bônus | 0 | 4200 | — |

- `QuestDifficultyInfo`: 16 linhas no NA para 4 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_seiren` | `*` | — | sim | classe sim, variação **não** | `models/monster/seiren/seiren_witch.mdl` (já no 1.69) | nv 59, HP 346150, ATK 15000, DEF 5023 (23 linhas) | 30 |
| `npc_pirate` | `*` | — | sim | classe sim, variação **não** | `models/monster/pirate/npc_pirate_chiefmate.mdl` (já no 1.69) | nv 59, HP 161000, ATK 10500, DEF 5023 (22 linhas) | 35 |
| `npc_vampire` | `*` | — | sim | classe sim, variação **não** | `models/monster/vampire/vampire.mdl` (já no 1.69) | nv 22, HP 1073, ATK 2298, DEF 1215 (55 linhas) | 30 |
| `npc_goblin` | `*` | — | sim | classe sim, variação **não** | `models/monster/goblin/goblin_servant.mdl` (já no 1.69) | nv 12, HP 51970, ATK 2523, DEF 1262 (161 linhas) | 47 |
| `npc_mankind` | `ingkells_farming_03` | Ingkells | sim | classe sim, variação **não** | `models/monster/mankind/mankind_ingkells.mdl` (já no 1.69) | nv 110, HP 3120000, ATK 30000, DEF 32300 (2 linhas) | 0 |
| `npc_attackdog` | `small_farming_03` | Hound | não identificada | classe sim, variação **não** | `models/monster/attackdog/attackdog_small.mdl` (já no 1.69) | nv 105, HP 18000, ATK 23333, DEF 18125 (2 linhas) | 0 |
| `npc_prop_knight` | `small_farming_03` | Knight | sim | classe sim, variação **não** | `models/monster/prop_knight/prop_knight_small.mdl` (já no 1.69) | nv 105, HP 54000, ATK 23333, DEF 18125 (2 linhas) | 0 |
| `npc_troll` | `small_farming_04` | Troll | sim | classe sim, variação **não** | `models/monster/troll/troll_small.mdl` (já no 1.69) | nv 105, HP 18000, ATK 23333, DEF 18125 (2 linhas) | 0 |
| `npc_troll` | `ranger_farming_04` | Troll Hunter | sim | classe sim, variação **não** | `models/monster/troll/troll_ranger.mdl` (já no 1.69) | nv 105, HP 18000, ATK 23333, DEF 18125 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 213 arquivos `.txt`, 232 eventos `AE_*` distintos; 39 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (39): `AE_ADD_ACCUMULATED_STATUS_EFFECT`, `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_AVOID_MOTION_SET_DIRECTION`, `AE_CL_ADD_PLAYER_HUD_INFO_HEIGHT`, `AE_CL_ENABLE_EFFECT`, `AE_CL_EYE_TARGET_CUSTOM_DISABLE`, `AE_CL_EYE_TARGET_CUSTOM_ENABLE`, `AE_CL_PLAYSOUND_CUSTOM`, `AE_CL_SNAP_OWNER_EYE_POSITION`, `AE_CL_TEXTURE_TRANSITION`, `AE_CL_UNSNAP_OWNER_EYE_POSITION`, `AE_COMPANION_FORCE_AI_MODE`, `AE_COMPANION_TIRED_SCHED`, `AE_CREATE_CZERN_CONFUSION_HALL`, `AE_DELIA_RAGDOLL_LAUNCH`, `AE_DETACH_ALL_ENTITY`, `AE_DETACH_ANIMATING_PROP`, `AE_DISABLE_COLLISION_EXCEPT_COMBAT_CHARACTER`, `AE_ENABLE_COLLISION_EXCEPT_COMBAT_CHARACTER` e mais 19.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `03j_farming` | principal | 9.0 | falta | 914 | 11 | 2 |
| `13_mboss_farming` | principal | 5.9 | falta | 839 | 21 | 2 |
| `13a_farming` | principal | 10.8 | falta | 364 | 13 | 2 |
| `13c_farming` | principal | 8.4 | falta | 459 | 10 | 2 |
| `13d_farming` | principal | 8.2 | falta | 362 | 14 | 2 |
| `13e_farming` | principal | 13.8 | falta | 661 | 27 | 2 |
| `13f_farming` | principal | 9.1 | falta | 452 | 13 | 2 |
| `13g_farming` | principal | 11.3 | falta | 614 | 32 | 2 |

- `03j_farming`: pontos de spawn `spawn_point_prop1`, `spawn_point_prop2`, `spawn_point_room_1`, `spawn_point_room_2`, `spawn_point_room_farming_1`, `spawn_point_room_farming_2`, `spawn_point_room_farming_3`, `spawn_point_room_farming_4`, `spawn_point_room_farming_5`, `spawn_point_way_1`; gatilhos `round_countdown_trigger`, `trig_prop1`, `trig_prop2`, `trig_room_1`, `trig_room_2`, `trig_way_1`.
- `13_mboss_farming`: pontos de spawn `spawn_point_5_a`, `spawn_point_5_boss`, `spawnpoint_actor_pirate`; gatilhos `round_countdown_trigger_end2`, `trig_boss`, `trig_equal`, `trig_lock`, `trig_lock_b`, `trig_lock_break_b`, `trig_spawn`, `trig_teleport_1`, `trig_teleport_2`, `trigger_cutscene_pirate_start` e mais 5.
- `13a_farming`: pontos de spawn `spawn_point_1_a`, `spawn_point_1_b`, `spawn_point_1_c`, `spawn_point_1_d`; gatilhos `round_countdown_trigger_end2`, `trig_lock_a`, `trig_lock_break_a`, `trig_spawn_start`, `trigger_leave_building`, `trigger_npc_13a`, `up_trig_1`, `up_trig_2`.
- `13c_farming`: pontos de spawn `spawn_point_3_a`, `spawn_point_3_b`, `spawn_point_3_c`, `spawn_point_3_c_2`; gatilhos `round_countdown_trigger_end2`, `trig_lock_break_c`, `trig_lock_c`, `trig_portal_enable_1`, `trig_portal_enable_2`, `trig_spawn_3_1`, `trig_spawn_3_2`.
- `13d_farming`: pontos de spawn `spawn_point_4_A`, `spawn_point_4_b`, `spawn_point_4_boss`; gatilhos `round_countdown_trigger_end2`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_spawn_4_1`, `trigger_leave_building`, `trigger_npc_13d`, `trigger_signboard`.
- `13e_farming`: pontos de spawn `spawn_point_6_a`, `spawn_point_6_b`, `spawn_point_6_boss`, `spawn_point_6_c`, `spawn_point_6_d`; gatilhos `round_countdown_trigger_end2`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_lock_break_c`, `trig_lock_break_d`, `trig_lock_break_e`, `trig_lock_break_f`, `trig_lock_c` e mais 12.
- `13f_farming`: pontos de spawn `spawn_point_7_a`, `spawn_point_7_b`, `spawn_point_7_boss`, `spawn_point_7_c`; gatilhos `round_countdown_trigger_end2`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_spawn_f_1`, `trig_spawn_f_2`, `trig_start_2`, `up_trig_1`, `up_trig_2`.
- `13g_farming`: pontos de spawn `spawn_point_8_a`, `spawn_point_8_b`, `spawn_point_8_boss`, `spawn_point_8_boss_01`, `spawn_point_8_c`, `spawn_point_8_d`, `spawn_point_8_e`, `spawn_point_8_f`, `spawn_point_treasure`, `spawnpoint_actor_seiren`; gatilhos `fog_effects_trig_01`, `fog_effects_trig_03`, `trig_boss`, `trig_lock_2`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_lock_break_c`, `trig_lock_break_d` e mais 16.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/mankind` | 429 | 303 | 167.3 | 38 | — |
| `materials/models/monster/mankind` | 80 | 47 | 21.6 | — | 13 |
| `models/monster/vampire` | 160 | 43 | 7.6 | 7 | — |
| `materials/models/monster/prop_knight` | 14 | 8 | 7.5 | — | 2 |
| `models/monster/prop_knight` | 85 | 33 | 3.9 | 1 | — |
| `materials/models/monster/pirate` | 66 | 5 | 0.8 | — | — |
| `effects/monster/goblin` | 45 | 17 | 0.1 | — | — |

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 700 | **não** | **não** |
| `MonsterInfo` | 102 | sim | sim |
| `VendingMachineMissionInfo` | 87 | **não** | **não** |
| `BattlePassV2MissionInfo` | 39 | **não** | **não** |
| `MateSkillRankInfo` | 28 | **não** | **não** |
| `AccountMissionGoalInfo` | 21 | **não** | **não** |
| `QuestGoalInfo` | 20 | sim | sim |
| `QuestGroupInfo` | 17 | **não** | **não** |
| `HeroJumpMissionInfo` | 16 | **não** | **não** |
| `QuestDifficultyInfo` | 16 | sim | sim |
| `MissionGuideMissionInfo` | 11 | **não** | **não** |
| `BattlePassMissionInfo` | 10 | **não** | **não** |
| `QuestRestrictInfo` | 8 | **não** | **não** |
| `FeatureMatrix` | 6 | sim | sim |
| `StoryGoalInfo` | 6 | sim | sim |
| `QuestInfo` | 5 | sim | sim |
| `HeroJumpRecommendQuestInfo` | 4 | **não** | **não** |
| `PlayGuideTipInfo` | 4 | **não** | **não** |
| `QuestCommonInfo` | 4 | **não** | **não** |
| `PlayGuideAddRecommandInfo` | 3 | **não** | **não** |
| `PlayGuideRecommandDetailInfo` | 3 | **não** | **não** |
| `StatusEffectGroupInfo` | 2 | sim | sim |
| `HelpBookInfo` | 1 | **não** | **não** |
| `UIOpenCondition` | 1 | **não** | **não** |
| `EventNotify` | 1 | sim | sim |
| `EventNotifyV2Info` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep1_farming_01` | **nenhuma** |
| `quest_s4_ep2_farming_02` | **nenhuma** |
| `quest_s4_ep3_farming_03` | **nenhuma** |
| `quest_s4_ep7_farming_04` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/sistema-red-moon-farming`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** nenhuma classe nova; conferir só os eventos `AE_*` da seção 3 que o 1.69 não conhece.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
