# S4 EP8 — Bres

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 115.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_bres`.
- **Mapas novos (BSP):** 2 (18.9 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 381 (604.8 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep8_bres` | Sidhe Palace | Sen Mag Forest | 115 | 45 | sim | 1–4 | S4EP8 | falta |

- **Região no quadro do barco (`QuestSet`):** 45 = "Sen Mag Forest" (Lv. 110 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep8_bres` | 664100 | `kill npc_bres general` | 1 | principal | 6400000 | 97000 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep8_bres` | 664101 | `hit_count (?!(npc_mankind\|npc_prop_knight)).* .* 8` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep8_bres` | 664102 | `status_effect_count` | 1 | bônus | 0 | 11100 | — |
| `quest_s4_ep8_bres` | 664103 | `kill npc_bres general` | 1 | bônus | 0 | 0 | heorplus_stamp |

- `QuestDifficultyInfo`: 5 linhas no NA para 1 fases (dificuldades 1–6; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_bres` | `general` | Bres | **não** (só no NA) | **não** | `models/monster/bres/bres.mdl` (falta) | nv 115, HP 28600000, ATK 35250, DEF 43860 (3 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 7 arquivos `.txt`, 96 eventos `AE_*` distintos; 31 não existem em nenhum DLL do 1.69:
  - próprios do chefe (6): `AE_BRES_ADD_SPECIAL_ATTACK_POSITION`, `AE_BRES_CLEAR_SPECIAL_ATTACK`, `AE_BRES_EXECUTE_SPECIAL_ATTACK`, `AE_BRES_INSTANT_KILL_DISABLE`, `AE_BRES_INSTANT_KILL_EXECUTE`, `AE_BRES_SET_SPECIAL_ANIMATINGATTACK_NAME`;
  - genéricos do NA (25): `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_BLOODGAUGE_DECREASE`, `AE_BLOODGAUGE_INCREASE`, `AE_BLOODGAUGE_SET_GAUGE`, `AE_BLOODGAUGE_SET_VISIBLE`, `AE_DETACH_ANIMATING_PROP`, `AE_FINISH_CHECK_GROGGY_MODE`, `AE_FORCE_REMOVE_CURRENT_BLOODATTACK_SECTION`, `AE_FORCE_START_TOUCH_TRIGGER`, `AE_FULL_RESTORE_HOLD_IMMUNE_GAUGE`, `AE_HITTED_TITLE_ENABLE`, `AE_MATE_TELEPORT_ENEMY`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_NPC_TELEPORT_TO_ENTITY`, `AE_PULLING_ATTACK_BEGIN`, `AE_PULLING_ATTACK_END`, `AE_RETURN_TO_PREV_MODE` e mais 5.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `BRES_` | 15 | ACT 1, AE 9, COND 1, SCHED 1, TASK 3 | 0 | — |

<details><summary>Símbolos de <code>BRES_</code> (15)</summary>

`ACT_BRES_ROUTE_BLOCKED_ATTACK` `AE_BRES_ADD_SPECIAL_ATTACK_POSITION` `AE_BRES_CLEAR_SPECIAL_ATTACK` `AE_BRES_DISABLE_COLLISION_WITH_PLAYER` `AE_BRES_ENABLE_COLLISION_WITH_PLAYER` `AE_BRES_EXECUTE_SPECIAL_ATTACK` `AE_BRES_INSTANT_KILL_DISABLE` `AE_BRES_INSTANT_KILL_ENABLE` `AE_BRES_INSTANT_KILL_EXECUTE` `AE_BRES_SET_SPECIAL_ANIMATINGATTACK_NAME` `COND_BRES_INSTANT_KILL` `SCHED_BRES_INSTANT_KILL` `TASK_BRES_INSTANT_KILL_END` `TASK_BRES_INSTANT_KILL_START` `TASK_BRES_PLAY_INSTANT_KILL_SEQUENCE`

</details>

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_15` | principal | 9.4 | falta | 196 | 18 | 3 |
| `4_15_skill` | principal | 9.4 | falta | 192 | 19 | 0 |

- `4_15`: pontos de spawn `spawnpoint_boss`, `spawnpoint_bres`; gatilhos `trig_actor`, `trig_assist_boss`, `trig_boss`, `trig_lock_wall_01`, `trig_start`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`.
- `4_15_skill`: pontos de spawn `spawnpoint_boss`, `spawnpoint_bres`; gatilhos `trig_actor`, `trig_assist_boss`, `trig_boss`, `trig_lock_wall_01`, `trig_start`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/bres` | 128 | 128 | 568.8 | — | 17 |
| `models/monster/bres` | 70 | 70 | 33.8 | 19 | — |
| `sound/monster/bres` | 28 | 28 | 1.1 | — | — |
| `effects/monster/bres` | 140 | 140 | 1.0 | — | — |
| `scaleform/item_icon` | 15 | 13 | 0.1 | — | — |
| `expressions/monster/bres` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `monster/bres`, `s4_bres` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 255 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 89 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 52 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 152 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 27 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 28 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 98 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 3 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 85 itens em `ItemClassInfo` do NA com `_bres` no nome: AVATAR_PACKAGE 8, AVATAR_BOOTS 6, AVATAR_GLOVES 6, AVATAR_HELM 6, AVATAR_PANTS 6, AVATAR_TUNIC 6, BOOTS 6, CASHITEM 6, GLOVES 6, HELM 6, PANTS 6, RAREITEM 6, TUNIC 6, INNERARMOR 3, GARBAGE 1, PATTERN 1.
- Já presentes no laboratório: 1.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 30 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`mate_create_bres (CASHITEM)`, `mate_create_bres_retrieve (CASHITEM)`, `randomitem_mate_bres_1t (CASHITEM)`, `select_package_avatar_bress_f_cashback (CASHITEM)`, `select_package_avatar_bress_female_cn (CASHITEM)`, `select_package_avatar_bress_female_cn_nt (CASHITEM)`, `randomitem_guaranteed_quest_s4_ep8_bres (GARBAGE)`, `inner_bres_dvol_fiona (INNERARMOR)`, `inner_bres_dvol_miri (INNERARMOR)`, `inner_bres_dvol_vella (INNERARMOR)`, `pattern_big_bres_cn (PATTERN)`, `randomitem_mate_bres_20260210_cn (RAREITEM)`, `randomitem_mate_bres_pre_20260210_cn (RAREITEM)`, `randomitem_pattern_big_bres_cn (RAREITEM)`, `sealed_power_bres_1 (RAREITEM)`, `sealed_power_bres_2 (RAREITEM)`, `select_package_mate_bres_20260210_cn (RAREITEM)`.

- Roupas de avatar: 38 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep8_bres` (10 itens): `sealed_power_bres_1`, `sealed_power_bres_2`, `combine_apart1_hand_lv115_orna_5_1`, `combine_apart1_foot_lv115_orna_5_1`, `combine_apart2_lv115_5_1`, `combine_apart3_lv115_5_1`, `enchant_scroll[PREFIX:elegant]`, `enchant_scroll[SUFFIX:praise]`, `enhance_elixir_s4ep7`, `jardin_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `ItemClassInfo` | 86 | sim | sim |
| `EquipItemInfo` | 73 | sim | sim |
| `MateSkillRankInfo` | 73 | **não** | **não** |
| `DressPointInfo` | 70 | **não** | **não** |
| `CustomizeDefaultInfo` | 63 | sim | sim |
| `QuestGroupComponent` | 58 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 56 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 48 | **não** | **não** |
| `DyeableParts` | 47 | sim | sim |
| `InventoryAvatarInfo` | 35 | **não** | **não** |
| `DressPointTooltipInfo` | 21 | **não** | **não** |
| `HeroJumpMissionInfo` | 21 | **não** | **não** |
| `SelectPackageRecipe` | 18 | **não** | **não** |
| `SkillRankInfo` | 16 | sim | sim |
| `SynthesisPackage` | 16 | sim | sim |
| `ChainingQuestInfo` | 15 | **não** | **não** |
| `RandomItemV2_Client` | 12 | **não** | **não** |
| `SynthesisItemClass` | 10 | sim | sim |
| `CouponShopItemInfo` | 9 | sim | sim |
| `QuestDifficultyInfo` | 5 | sim | sim |
| `TitleGoalInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `MonsterInfo` | 4 | sim | sim |
| `QuestGoalInfo` | 4 | sim | sim |
| `StatusEffectGroupInfo` | 4 | sim | sim |
| `CoreBoostQuestInfo` | 3 | **não** | **não** |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `QuestRestrictInfo` | 3 | **não** | **não** |
| `QuickBulkRandomItemRecipeInfo_Client` | 3 | **não** | **não** |
| `RareCoreItemInfo` | 3 | **não** | **não** |
| `ConditionInfo` | 2 | **não** | **não** |
| `CraftShopInfo` | 2 | sim | sim |
| `FeatureMatrix` | 2 | sim | sim |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `ManufactureMaterialInfo` | 2 | sim | sim |
| `RecipeMaterialInfo` | 2 | sim | sim |
| `ShopInfo` | 2 | sim | sim |
| `TuningDecompositionCostInfo` | 2 | **não** | **não** |
| `TuningDecompositionRewardInfo` | 2 | **não** | **não** |
| `ConditionGroupInfo` | 1 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 1 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `MateInfo` | 1 | **não** | **não** |
| `PatternInfoV2` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `QuickBulkRandomItemInfo` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `SkillInfo` | 1 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep8_bres` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 292 chaves em `heroes_text_english.txt` do NA com o conteúdo; 292 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep8-bres`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_bres` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
