# S4 EP4 — Romel

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 110.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_romel`.
- **Mapas novos (BSP):** 2 (58.2 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 524 (147.6 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep4_romel` | Royal Castle Topaz Hall | Taratha Royal Castle | 110 | 43 | sim | 1–4 | S4EP4 | falta |

- **Região no quadro do barco (`QuestSet`):** 43 = "Taratha Royal Castle" (Lv. 105 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep4_romel` | 662900 | `kill npc_romel general` | 1 | principal | 3000000 | 64700 | growth_stamp |
| `quest_s4_ep4_romel` | 662901 | `hit_count (?!(npc_mankind\|npc_prop_knight)).* .* 8` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep4_romel` | 662902 | `status_effect_count` | 1 | bônus | 0 | 11100 | — |

- `QuestDifficultyInfo`: 4 linhas no NA para 1 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_romel` | `general` | Romel | **não** (só no NA) | **não** | `models/monster/romel/romel.mdl` (falta) | nv 110, HP 22000000, ATK 30000, DEF 32300 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 7 arquivos `.txt`, 68 eventos `AE_*` distintos; 9 não existem em nenhum DLL do 1.69:
  - próprios do chefe (1): `AE_ROMEL_EVENT`;
  - genéricos do NA (8): `AE_ATTACH_SPECIFIC_CLASS_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_DETACH_ANIMATING_PROP`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_SCALE_BONE_ONCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `romel` | 5 | AE 1, COND 1, SCHED 1, TASK 2 | 24 | `CNPC_Romel`, `DT_NPC_Romel`, `DT_RomelGauntlet` |

<details><summary>Símbolos de <code>romel</code> (5)</summary>

`AE_ROMEL_EVENT` `COND_ROMEL_INSTANT_KILL` `SCHED_ROMEL_INSTANT_KILL` `TASK_ROMEL_INSTANT_KILL_END` `TASK_ROMEL_INSTANT_KILL_START`

</details>

- ConVars de `romel`: `clear_romel_wound`, `romel_attack_death_end`, `romel_attack_gauntlet_`, `romel_attack_gauntlet_combo_normal`, `romel_attack_gauntlet_shot`, `romel_attack_round_damage_lv1`, `romel_attack_round_damage_lv2`, `romel_attack_round_damage_lv3`, `romel_gauntlet_default_fade_in_out_duration`, `romel_projectile_angular_impulse`, `romel_projectile_debug`, `romel_projectile_max_duration_after_enter_last_mode`, `romel_projectile_thrower_dir_noise`, `romel_prop_begin`, `romel_wound_explosion_damage_force_scale`, `romel_wound_explosion_delay`, `romel_wound_explosion_interval`, `status_romel_target`, `status_romel_wound`, `sword_romel_begin`, `sword_romel_during`, `sword_romel_end`, `title_romel_target`, `title_romel_wound`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_07` | principal | 37.1 | falta | 738 | 38 | 3 |
| `4_07_skill` | principal | 21.1 | falta | 314 | 13 | 0 |

- `4_07`: pontos de spawn `spawn_romel_story01`, `spawn_room_01`, `spawn_room_02`, `spawn_room_03`, `spawn_room_04`, `spawn_room_05`, `spawn_room_06`, `spawn_room_07`, `spawn_room_door_01`, `spawn_room_door_02` e mais 16; gatilhos `kill_story_trigger`, `teleport_trig_assist`, `teleport_trig_assist_boss`, `trig_before_1`, `trig_boss`, `trig_break_wall_01`, `trig_break_wall_02`, `trig_break_wall_03`, `trig_lock_wall_01`, `trig_lock_wall_02` e mais 11.
- `4_07_skill`: pontos de spawn `spawnpoint_boss`, `spawnpoint_romel`; gatilhos `trig_boss`, `trig_break_wall_03`, `trig_lock_wall_03`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/romel` | 56 | 56 | 75.8 | — | 5 |
| `models/armor/romel` | 192 | 192 | 24.3 | 40 | — |
| `materials/models/armor/romel` | 38 | 38 | 20.1 | — | 6 |
| `models/monster/romel` | 32 | 32 | 14.8 | 9 | — |
| `materials/models/weapon/_monster` | 17 | 17 | 7.7 | — | 4 |
| `models/effects/mesh` | 21 | 21 | 2.2 | 4 | — |
| `models/weapon/_monster` | 10 | 10 | 1.1 | 2 | — |
| `sound/monster/romel` | 21 | 21 | 0.9 | — | — |
| `effects/monster/romel` | 54 | 54 | 0.3 | — | — |
| `effects/avatar/romel` | 25 | 25 | 0.1 | — | — |
| `models/clip` | 32 | 32 | 0.1 | — | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `scaleform/item_icon` | 10 | 9 | 0.1 | — | — |
| `scaleform/status_effect_icon` | 6 | 6 | 0.0 | — | — |
| `csf` | 8 | 8 | 0.0 | — | — |
| `expressions/monster/romel` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `romel` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 125 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_vehicle.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 36 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 37 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 78 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 40 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 91 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 83 | arquivo novo |
| `scripts/sv_effect.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/weapon_meleebase.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 28 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 22 itens em `ItemClassInfo` do NA com `_romel` no nome: AVATAR_PACKAGE 5, AVATAR_BOOTS 3, AVATAR_GLOVES 3, AVATAR_HELM 3, AVATAR_PANTS 3, AVATAR_TUNIC 3, GARBAGE 1, RAREITEM 1.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`randomitem_guaranteed_quest_s4_ep4_romel (GARBAGE)`, `randomitem_romel_2108_cn (RAREITEM)`.

- Roupas de avatar: 20 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep4_romel` (10 itens): `sealed_power_ardri`, `combine_wpart1_lv110_ardri_5_1`, `combine_apart1_head_lv110_ardri_5_1`, `combine_wpart2_lv110_5_1`, `enchant_scroll[SUFFIX:advance]`, `enchant_scroll[PREFIX:raging]`, `enchant_scroll[PREFIX:intense]`, `artifact_hp_up_v2_115`, `enhance_elixir_s4ep7`, `jardin_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 106 | **não** | **não** |
| `CraftShopInfo` | 49 | sim | sim |
| `RandomItemV2Recipe_Client` | 42 | **não** | **não** |
| `EquipItemInfo` | 41 | sim | sim |
| `ItemClassInfo` | 38 | sim | sim |
| `DressPointInfo` | 35 | **não** | **não** |
| `ItemClassRarityInfo` | 32 | **não** | **não** |
| `CustomizeDefaultInfo` | 25 | sim | sim |
| `DyeableParts` | 21 | sim | sim |
| `InventoryAvatarInfo` | 20 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 20 | **não** | **não** |
| `SelectGachaRecipe_Client` | 14 | **não** | **não** |
| `ChainingQuestInfo` | 11 | **não** | **não** |
| `DressPointTooltipInfo` | 11 | **não** | **não** |
| `CouponShopItemInfo` | 10 | sim | sim |
| `StatusEffectGroupInfo` | 8 | sim | sim |
| `SelectPackageRecipe` | 7 | **não** | **não** |
| `HeroJumpMissionInfo` | 6 | **não** | **não** |
| `QuestGoalInfo` | 6 | sim | sim |
| `RandomItemV2_Client` | 6 | **não** | **não** |
| `SynthesisItemClass` | 5 | sim | sim |
| `SynthesisPackage` | 5 | sim | sim |
| `EventNotifyV2Info` | 4 | **não** | **não** |
| `QuestDifficultyInfo` | 4 | sim | sim |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `ItemClassOverrideInfo` | 3 | sim | sim |
| `MissionGuideMissionInfo` | 3 | **não** | **não** |
| `CoreBoostQuestInfo` | 2 | **não** | **não** |
| `DressSimulatePromotion` | 2 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `MonsterInfo` | 2 | sim | sim |
| `QuestRestrictInfo` | 2 | **não** | **não** |
| `StoryGoalInfo` | 2 | sim | sim |
| `CountryRestrictItemInfo` | 1 | **não** | **não** |
| `FeatureMatrix` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `QuickBulkRandomItemInfo` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `RareCoreItemInfo` | 1 | **não** | **não** |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep4_romel` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 151 chaves em `heroes_text_english.txt` do NA com o conteúdo; 151 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep4-romel`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_romel` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
