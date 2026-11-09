# S4 EP5 extra — Ceasair

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 110.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_ceasair`.
- **Mapas novos (BSP):** 2 (65.2 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 306 (101.5 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep5_ex1_ceasair` | Cavern of Enmity | Dimensional Rift | 110 | 44 | sim | 1–4 | S4EP5_EX1 | falta |

- **Região no quadro do barco (`QuestSet`):** 44 = "Dimensional Rift" (Lv. 110 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep5_ex1_ceasair` | 663300 | `kill npc_ceasair general` | 1 | principal | 3000000 | 64700 | growth_stamp |
| `quest_s4_ep5_ex1_ceasair` | 663301 | `hit_count (?!(npc_mankind\|npc_prop_knight)).* .* 8` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep5_ex1_ceasair` | 663302 | `status_effect_count` | 1 | bônus | 0 | 11100 | — |

- `QuestDifficultyInfo`: 4 linhas no NA para 1 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_ceasair` | `general` | Cessair | **não** (só no NA) | **não** | `models/monster/ceasair/ceasair.mdl` (falta) | nv 110, HP 22000000, ATK 33050, DEF 37780 (2 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 6 arquivos `.txt`, 67 eventos `AE_*` distintos; 25 não existem em nenhum DLL do 1.69:
  - próprios do chefe (17): `AE_CEASAIR_ALL_PLAYER_HP_MAX`, `AE_CEASAIR_ANIBONE_FLYSWORD_ALL_FADE`, `AE_CEASAIR_HOLYSPEAR_MODE_END`, `AE_CEASAIR_HOLYSPEAR_MODE_READY`, `AE_CEASAIR_HOLYSPEAR_MOVE`, `AE_CEASAIR_JIGGLEBONE_FLYSWORD_ALL_FADE`, `AE_CEASAIR_LOOKATTARGET`, `AE_CEASAIR_MUSTKILL_HINT_EFFECT_OFF`, `AE_CEASAIR_MUSTKILL_HINT_EFFECT_ON`, `AE_CEASAIR_SPECIAL_ATTACK_1PLAYER_CHECK`, `AE_CEASAIR_SPECIAL_ATTACK_END`, `AE_CEASAIR_SPECIAL_ATTACK_READY`, `AE_CEASAIR_SPECIAL_ATTACK_TARGET_HOLD`, `AE_CEASAIR_SPECIAL_ATTACK_TARGET_UNHOLD`, `AE_CEASAIR_TARGET_EFFECT_OFF`, `AE_CEASAIR_TARGET_EFFECT_ON`, `AE_CEASAIR_TRIGGER_GIVE_HOLY_SPEAR_ENABLE`;
  - genéricos do NA (8): `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_DETACH_ANIMATING_PROP`, `AE_FORCE_START_TOUCH_TRIGGER`, `AE_FULL_RESTORE_HOLD_IMMUNE_GAUGE`, `AE_NPC_TARGET_CHANGE`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `ceasair` | 45 | ACT 8, AE 14, COND 9, SCHED 6, TASK 8 | 21 | `CNPC_Ceasair`, `DT_NPC_Ceasair` |

<details><summary>Símbolos de <code>ceasair</code> (45)</summary>

`ACT_CEASAIR_ATTACK_HOLYSPEAR_DURING` `ACT_CEASAIR_ATTACK_HOLYSPEAR_END` `ACT_CEASAIR_ATTACK_HOLYSPEAR_PC_FAIR` `ACT_CEASAIR_ATTACK_HOLYSPEAR_PC_SUCCESS` `ACT_CEASAIR_ATTACK_MUSTKILL_BEGIN` `ACT_CEASAIR_ATTACK_MUSTKILL_DURING` `ACT_CEASAIR_ATTACK_MUSTKILL_PC_FAIR` `ACT_CEASAIR_ATTACK_MUSTKILL_PC_SUCCESS` `AE_CEASAIR_ALL_PLAYER_HP_MAX` `AE_CEASAIR_HOLYSPEAR_MODE_END` `AE_CEASAIR_HOLYSPEAR_MODE_READY` `AE_CEASAIR_HOLYSPEAR_MOVE` `AE_CEASAIR_LOOKATTARGET` `AE_CEASAIR_MUSTKILL_HINT_EFFECT_OFF` `AE_CEASAIR_MUSTKILL_HINT_EFFECT_ON` `AE_CEASAIR_SPECIAL_ATTACK_END` `AE_CEASAIR_SPECIAL_ATTACK_READY` `AE_CEASAIR_SPECIAL_ATTACK_TARGET_HOLD` `AE_CEASAIR_SPECIAL_ATTACK_TARGET_UNHOLD` `AE_CEASAIR_TARGET_EFFECT_OFF` `AE_CEASAIR_TARGET_EFFECT_ON` `AE_CEASAIR_TRIGGER_GIVE_HOLY_SPEAR_ENABLE` `COND_CEASAIR_ATTACK_HOLYSPEAR_PC_CHECK` `COND_CEASAIR_ATTACK_HOLYSPEAR_PC_FAIR` `COND_CEASAIR_ATTACK_HOLYSPEAR_PC_SUCCESS` `COND_CEASAIR_ATTACK_HOLYSPEAR_READY` `COND_CEASAIR_ATTACK_MUSTKILL_NOTARGET_FAIL` `COND_CEASAIR_ATTACK_MUSTKILL_PC_CHECK` `COND_CEASAIR_ATTACK_MUSTKILL_PC_FAIR` `COND_CEASAIR_ATTACK_MUSTKILL_PC_SUCCESS` `COND_CEASAIR_ATTACK_MUSTKILL_READY` `SCHED_CEASAIR_ATTACK_HOLYSPEAR` `SCHED_CEASAIR_ATTACK_HOLYSPEAR_PC_FAIR` `SCHED_CEASAIR_ATTACK_HOLYSPEAR_PC_SUCCESS` `SCHED_CEASAIR_ATTACK_MUSTKILL` `SCHED_CEASAIR_ATTACK_MUSTKILL_PC_FAIR` `SCHED_CEASAIR_ATTACK_MUSTKILL_PC_SUCCESS` `TASK_CEASAIR_ATTACK_HOLYSPEAR_DURING` `TASK_CEASAIR_ATTACK_HOLYSPEAR_END` `TASK_CEASAIR_ATTACK_HOLYSPEAR_PC_FAIR` `TASK_CEASAIR_ATTACK_HOLYSPEAR_PC_SUCCESS` `TASK_CEASAIR_ATTACK_MUSTKILL_BEGIN` `TASK_CEASAIR_ATTACK_MUSTKILL_DURING` `TASK_CEASAIR_ATTACK_MUSTKILL_PC_FAIR` `TASK_CEASAIR_ATTACK_MUSTKILL_PC_SUCCESS`

</details>

- ConVars de `ceasair`: `ceasair_animatingattack_floor_above_offset`, `ceasair_freeze_player_second`, `ceasair_holyspear_get_position`, `ceasair_holyspear_set_position`, `ceasair_knock_back_force`, `ceasair_knock_back_high`, `ceasair_knock_back_mass`, `ceasair_knock_back_z`, `ceasair_manual_deul_compare_value`, `ceasair_mustkill_end_projectile_attack`, `ceasair_mustkill_end_wave`, `ceasair_mustkill_hint_effect`, `ceasair_mustkill_hint_effect_distacne`, `ceasair_mustkill_projectile`, `ceasair_mustkill_projectile_attack`, `ceasair_special_attack_helper_angle`, `ceasair_special_attack_helper_length`, `ceasair_target_effect`, `javelin_ceasair`, `title_ceasair_holyspear_count`, `title_ceasair_snatch`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_10` | principal | 41.4 | falta | 893 | 20 | 3 |
| `4_10_skill` | principal | 23.8 | falta | 448 | 19 | 0 |

- `4_10`: pontos de spawn `spawn_point_boss`, `spawn_point_summon2_01`, `spawn_point_summon2_02`, `spawn_point_summon2_03`, `spawn_point_summon2_04`, `spawn_point_summon3_01`, `spawn_point_summon3_02`, `spawn_point_summon3_03`, `spawn_point_summon_01`, `spawn_point_summon_02` e mais 8; gatilhos `teleport_trig_assist_boss`, `trig_boss`, `trig_glow`, `trig_glow2`, `trig_map_preset`, `trig_ob`, `trig_ring`, `trig_ring2`, `trig_room_01`, `trig_start` e mais 3.
- `4_10_skill`: pontos de spawn `spawn_point_boss`, `spawn_point_summon2_01`, `spawn_point_summon2_02`, `spawn_point_summon2_03`, `spawn_point_summon2_04`, `spawn_point_summon3_01`, `spawn_point_summon3_02`, `spawn_point_summon3_03`, `spawn_point_summon_01`, `spawn_point_summon_02` e mais 8; gatilhos `teleport_trig_assist_boss`, `trig_boss`, `trig_glow`, `trig_glow2`, `trig_ob`, `trig_ring`, `trig_ring2`, `trig_room_01`, `trig_start`, `trigger_skip_cutscene` e mais 1.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/ceasair` | 68 | 68 | 73.5 | — | 9 |
| `models/monster/ceasair` | 53 | 53 | 17.6 | 15 | — |
| `materials/models/weapon/_monster` | 6 | 6 | 3.2 | — | 1 |
| `sound/cutscene/s4_ch1_ep5_ex1_ceasair_start` | 2 | 2 | 2.9 | — | — |
| `sound/monster/ceasair` | 46 | 46 | 2.3 | — | — |
| `models/weapon/_monster` | 12 | 12 | 1.3 | 3 | — |
| `effects/monster/ceasair` | 89 | 89 | 0.5 | — | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `scaleform/item_icon` | 4 | 3 | 0.0 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | 1 | — |
| `materials/models/monster/barbarian` | 19 | 19 | 0.0 | — | 7 |
| `csf` | 4 | 4 | 0.0 | — | — |
| `expressions/monster/ceasair` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `ceasair` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 50 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 61 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 57 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_weapons.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 65 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 41 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 60 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 2 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 3 itens em `ItemClassInfo` do NA com `_ceasair` no nome: GARBAGE 1, RAREITEM 1, SUBWEAPON 1.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`randomitem_guaranteed_quest_s4_ep5_ex1_ceasair (GARBAGE)`, `sealed_power_ceasair (RAREITEM)`, `javelin_ceasair (SUBWEAPON)`.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep5_ex1_ceasair` (9 itens): `sealed_power_ceasair`, `combine_apart1_hand_lv110_ardri_5_1`, `combine_wpart4_lv110_5_1`, `enchant_scroll[SUFFIX:madness]`, `enchant_scroll[SUFFIX:frenzy]`, `enchant_scroll[PREFIX:brutal]`, `artifact_sp_recovery_v2_115`, `enhance_elixir_s4ep7`, `jardin_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 90 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 27 | **não** | **não** |
| `ChainingQuestInfo` | 11 | **não** | **não** |
| `HeroJumpMissionInfo` | 6 | **não** | **não** |
| `QuestGoalInfo` | 6 | sim | sim |
| `ItemClassInfo` | 4 | sim | sim |
| `MissionGuideMissionInfo` | 4 | **não** | **não** |
| `QuestDifficultyInfo` | 4 | sim | sim |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `CoreBoostQuestInfo` | 2 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `MonsterInfo` | 2 | sim | sim |
| `QuestGroupInfo` | 2 | **não** | **não** |
| `QuestRestrictInfo` | 2 | **não** | **não** |
| `RareCoreItemInfo` | 2 | **não** | **não** |
| `CraftShopInfo` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `ManufactureMaterialInfo` | 1 | sim | sim |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `QuickBulkRandomItemInfo` | 1 | **não** | **não** |
| `QuickBulkRandomItemRecipeInfo_Client` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `RecipeMaterialInfo` | 1 | sim | sim |
| `StatusEffectGroupInfo` | 1 | sim | sim |
| `TuningDecompositionCostInfo` | 1 | **não** | **não** |
| `TuningDecompositionRewardInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep5_ex1_ceasair` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 35 chaves em `heroes_text_english.txt` do NA com o conteúdo; 35 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep5-ceasair`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_ceasair` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
