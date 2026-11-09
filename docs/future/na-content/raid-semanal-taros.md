# Raid semanal — Taros

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 110–125.
- **Fases do NA neste conteúdo:** 2.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_unknown`, `npc_unknown_giant`.
- **Mapas novos (BSP):** 2 (130.8 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 717 (404.3 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_weekly_raid_taros` | Usurper's Fortress | Space Time Distortion | 110 | 9900 | sim | 1–8 | WeeklyRaid | falta |
| `quest_weekly_raid_taros_hell` | Usurper's Throne | Space Time Distortion | 125 | 9900 | sim | 1–8 | WeeklyRaid_Hell | falta |

- **Região no quadro do barco (`QuestSet`):** 9900 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_weekly_raid_taros` | 1000000 | `kill npc_unknown general` | 1 | principal | 2054000 | 450000 | — |
| `quest_weekly_raid_taros` | 1000001 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `quest_weekly_raid_taros_hell` | 1000300 | `kill npc_unknown general_hell` | 1 | principal | 2054000 | 1500000 | — |
| `quest_weekly_raid_taros_hell` | 1000301 | `hardcore_fail` | 1 | principal | 0 | 0 | — |

- `QuestDifficultyInfo`: 6 linhas no NA para 2 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_unknown` | `general` | Spirit Usurper Taros | **não** (só no NA) | **não** | `models/monster/unknown/unknown.mdl` (falta) | nv 110, HP 190080000, ATK 36000, DEF 40000 (1 linhas) | 0 |
| `npc_unknown` | `general_hell` | Spirit Lord Taros | **não** (só no NA) | **não** | `models/monster/unknown/unknown.mdl` (falta) | nv 125, HP 343200000, ATK 56000, DEF 74000 (1 linhas) | 0 |
| `npc_unknown` | `*` | Spirit Usurper Taros | **não** (só no NA) | **não** | `models/monster/unknown/unknown.mdl` (falta) | nv 110, HP 190080000, ATK 36000, DEF 40000 (4 linhas) | 0 |
| `npc_unknown_giant` | `*` | Spirit Usurper Taros | **não** (só no NA) | **não** | `models/monster/unknown/unknown_giant.mdl` (falta) | nv 110, HP 190080000, ATK 36000, DEF 40000 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 13 arquivos `.txt`, 107 eventos `AE_*` distintos; 34 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (34): `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CL_MONOTONE_OFF`, `AE_CL_MONOTONE_ON`, `AE_DETACH_ANIMATING_PROP`, `AE_FORCE_START_TOUCH_TRIGGER`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_NPC_TELEPORT_TO_ENTITY`, `AE_REMOVE_ANIMATING_AREA_ATTACK`, `AE_REMOVE_STATUS_EFFECT_IN_RADIUS`, `AE_SCALE_BONE_ONCE`, `AE_UNKNOWN_CHANGE`, `AE_UNKNOWN_GIANT_BLACKHOLE_START`, `AE_UNKNOWN_GIANT_BLACKHOLE_SWALLOW_PLAYERS`, `AE_UNKNOWN_GIANT_RETURN`, `AE_UNKNOWN_HELL_SWORD_DUAL_BEGIN` e mais 14.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `NPC_UNKNOWN` | 0 | — | 0 | `CNPC_Unknown`, `CNPC_Unknown_Giant`, `DT_NPC_Unknown`, `DT_NPC_Unknown_Giant` |
| `UNKNOWN_GIANT` | 5 | AE 3, SCHED 1, TASK 1 | 0 | `CNPC_Unknown_Giant`, `DT_NPC_Unknown_Giant` |
| `TAROS` | 0 | — | 0 | — |

<details><summary>Símbolos de <code>UNKNOWN_GIANT</code> (5)</summary>

`AE_UNKNOWN_GIANT_BLACKHOLE_START` `AE_UNKNOWN_GIANT_BLACKHOLE_SWALLOW_PLAYERS` `AE_UNKNOWN_GIANT_RETURN` `SCHED_UNKNOWN_GIANT_WAIT` `TASK_UNKNOWN_GIANT_WAIT`

</details>

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `w01` | principal | 65.4 | falta | 1038 | 41 | 3 |
| `w01h` | principal | 65.5 | falta | 1110 | 45 | 2 |

- `w01`: pontos de spawn `spawn_point_big`, `spawn_point_boss`, `spawn_point_change`, `spawn_point_giant_01`, `spawn_point_giant_02`, `spawn_point_giant_hell`, `spawn_point_hell`, `spawnpoint_actor_unknown`, `spawnpoint_actor_unknown2`; gatilhos `assist_trig`, `assist_trig_01`, `assist_trig_02`, `boss_cam`, `trig_boss`, `trig_break_floor_b1_left`, `trig_break_floor_b1_right`, `trig_break_floor_f1`, `trig_cam_boss`, `trig_cam_normal` e mais 22.
- `w01h`: pontos de spawn `spawn_point_big`, `spawn_point_boss`, `spawn_point_change`, `spawn_point_giant_01`, `spawn_point_giant_02`, `spawn_point_giant_hell`, `spawn_point_hell`, `spawnpoint_actor_unknown`, `spawnpoint_actor_unknown2`; gatilhos `assist_trig`, `assist_trig_01`, `assist_trig_02`, `boss_cam`, `trig_boss`, `trig_break_floor_b1_left`, `trig_break_floor_b1_right`, `trig_break_floor_f1`, `trig_cam_boss`, `trig_cam_normal` e mais 26.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/unknown` | 40 | 40 | 242.0 | — | 7 |
| `materials/models/armor/taros` | 36 | 36 | 71.7 | — | 7 |
| `models/armor/taros` | 192 | 192 | 41.1 | 40 | — |
| `models/monster/unknown` | 45 | 45 | 39.9 | 11 | — |
| `sound/monster/unknown` | 45 | 45 | 6.6 | — | — |
| `effects/monster/unknown` | 266 | 266 | 2.0 | — | — |
| `scaleform/herojump_challenge` | 2 | 2 | 0.3 | — | — |
| `scaleform/item_icon` | 29 | 28 | 0.2 | — | — |
| `scaleform/target_monster` | 2 | 2 | 0.1 | — | — |
| `models/clip` | 32 | 32 | 0.1 | — | — |
| `effects/avatar/taros` | 25 | 25 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | 1 | — |
| `scaleform/status_effect_icon` | 1 | 1 | 0.0 | — | — |
| `csf` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `taros` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 15 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 40 | mesclar no arquivo do 1.69 |
| `scripts/practice_mode.txt` | 6 | arquivo novo |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 36 itens em `ItemClassInfo` do NA com `_taros` no nome: RAREITEM 15, BRACELET 4, RHOD 4, AVATAR_PACKAGE 3, AVATAR_BOOTS 2, AVATAR_GLOVES 2, AVATAR_HELM 2, AVATAR_PANTS 2, AVATAR_TUNIC 2.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`bracelet_platinum_tarosHell_01 (BRACELET)`, `bracelet_platinum_tarosHell_02 (BRACELET)`, `bracelet_platinum_tarosHell_03 (BRACELET)`, `bracelet_platinum_tarosHell_04 (BRACELET)`, `decrease_play_count_taros (RAREITEM)`, `mana_ep4_tarosHell (RAREITEM)`, `mana_rhod_ep1_taros (RAREITEM)`, `mana_rhod_ep1_taros_01_acc (RAREITEM)`, `mana_rhod_ep1_taros_02_acc (RAREITEM)`, `mana_rhod_ep1_taros_03_acc (RAREITEM)`, `quest_ticket_weeklyraid_taros (RAREITEM)`, `quest_ticket_weeklyraid_tarosHell (RAREITEM)`, `quest_ticket_weeklyraid_tarosHell_acc (RAREITEM)`, `quest_ticket_weeklyraid_taros_acc (RAREITEM)`, `randomitem_rhod_ep1_taros_01_ac (RAREITEM)`, `randomitem_rhod_ep1_taros_02_ac (RAREITEM)`, `randomitem_rhod_ep1_taros_03_ac (RAREITEM)`, `weekly_tarosHell_stamp (RAREITEM)`, `weekly_taros_stamp (RAREITEM)`, `rhod_ep1_taros_01 (RHOD)`, `rhod_ep1_taros_02 (RHOD)`, `rhod_ep1_taros_03 (RHOD)`, `rhod_ep1_taros_04 (RHOD)`.

- Roupas de avatar: 13 itens (cosmético; fora do primeiro corte).

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `RandomItemV2Recipe_Client` | 54 | **não** | **não** |
| `ItemClassInfo` | 49 | sim | sim |
| `EquipItemInfo` | 31 | sim | sim |
| `QuestGroupComponent` | 26 | **não** | **não** |
| `CouponShopItemInfo` | 24 | sim | sim |
| `DressPointInfo` | 20 | **não** | **não** |
| `SelectGachaRecipe_Client` | 19 | **não** | **não** |
| `CustomizeDefaultInfo` | 15 | sim | sim |
| `QuickBulkRandomItemRecipeInfo_Client` | 15 | **não** | **não** |
| `DyeableParts` | 14 | sim | sim |
| `InventoryAvatarInfo` | 10 | **não** | **não** |
| `StatusEffectGroupInfo` | 9 | sim | sim |
| `EquipGiveItemClassInfo` | 8 | **não** | **não** |
| `EquipSharingItemClassInfo` | 8 | **não** | **não** |
| `QuestRestrictInfo` | 8 | **não** | **não** |
| `SynthesisPackage` | 7 | sim | sim |
| `DressSimulatePromotion` | 6 | **não** | **não** |
| `ItemClassRarityInfo` | 6 | **não** | **não** |
| `QuestDifficultyInfo` | 6 | sim | sim |
| `WeeklyRaidManaInjectionInfo` | 6 | **não** | **não** |
| `DressPointTooltipInfo` | 5 | **não** | **não** |
| `HeroJumpChallengeInfo` | 5 | **não** | **não** |
| `OpenDialogByItem` | 5 | **não** | **não** |
| `SynthesisItemClass` | 5 | sim | sim |
| `TitleGoalInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `ConditionInfo` | 4 | **não** | **não** |
| `QuestGoalInfo` | 4 | sim | sim |
| `ShopInfo` | 4 | sim | sim |
| `SimulationEquipItemInfo` | 4 | **não** | **não** |
| `WeeklyRaidTicketInfo` | 4 | **não** | **não** |
| `HeroJumpMissionInfo` | 3 | **não** | **não** |
| `HeroJumpRewardInfo` | 3 | **não** | **não** |
| `MissionGuideRewardInfo` | 3 | **não** | **não** |
| `QuickBulkRandomItemInfo` | 3 | **não** | **não** |
| `RandomItemV2_Client` | 3 | **não** | **não** |
| `WeeklyRaidManaExtractionInfo` | 3 | **não** | **não** |
| `ChainingQuestInfo` | 2 | **não** | **não** |
| `CoreBoostQuestInfo` | 2 | **não** | **não** |
| `CouponShopVersionInfo` | 2 | sim | sim |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `QuestCommonInfo` | 2 | **não** | **não** |
| `QuestCountSharingGroupInfo` | 2 | **não** | **não** |
| `QuestGroupInfo` | 2 | **não** | **não** |
| `QuestInfo` | 2 | sim | sim |
| `SelectPackageRecipe` | 2 | **não** | **não** |
| `WeeklyRaidInfo` | 2 | **não** | **não** |
| `WeeklyRaidSharingRewardInfo` | 2 | **não** | **não** |
| `CountryRestrictItemInfo` | 1 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_weekly_raid_taros` | **nenhuma** |
| `quest_weekly_raid_taros_hell` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 115 chaves em `heroes_text_english.txt` do NA com o conteúdo; 115 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/raid-semanal-taros`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_unknown` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
