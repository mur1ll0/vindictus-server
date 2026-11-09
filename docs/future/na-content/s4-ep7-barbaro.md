# S4 EP7 extra 2 — Bárbaro

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 115.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_barbarian`.
- **Mapas novos (BSP):** 1 (19.1 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 197 (70.8 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep7_ex2_barbarian` | Grave of Swords | Dimensional Rift | 115 | 44 | sim | 1–4 | S4EP7_EX2 | falta |

- **Região no quadro do barco (`QuestSet`):** 44 = "Dimensional Rift" (Lv. 110 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep7_ex2_barbarian` | 664000 | `kill npc_barbarian general` | 1 | principal | 6400000 | 97000 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep7_ex2_barbarian` | 664001 | `hit_count (?!(npc_mankind\|npc_prop_knight)).* .* 8` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep7_ex2_barbarian` | 664002 | `status_effect_count` | 1 | bônus | 0 | 11100 | — |
| `quest_s4_ep7_ex2_barbarian` | 664003 | `kill npc_barbarian general` | 1 | bônus | 0 | 0 | heorplus_stamp |

- `QuestDifficultyInfo`: 5 linhas no NA para 1 fases (dificuldades 1–6; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_barbarian` | `general` | Jarnir | **não** (só no NA) | **não** | `models/monster/barbarian/barbarian.mdl` (falta) | nv 115, HP 28600000, ATK 34550, DEF 42330 (3 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 5 arquivos `.txt`, 79 eventos `AE_*` distintos; 26 não existem em nenhum DLL do 1.69:
  - próprios do chefe (10): `AE_BARBARIAN_ATTACH_MAIN_WEAPON`, `AE_BARBARIAN_DETACH_MAIN_WEAPON`, `AE_BARBARIAN_EQUIP_NEW_MAIN_WEAPON`, `AE_BARBARIAN_GUARD_END`, `AE_BARBARIAN_GUARD_START`, `AE_BARBARIAN_INSTANT_KILL_DISABLE`, `AE_BARBARIAN_INSTANT_KILL_ENABLE`, `AE_BARBARIAN_INSTANT_KILL_EXECUTE`, `AE_BARBARIAN_STAMP_IN_THE_CENTER`, `AE_BARBARIAN_STAMP_IN_THE_CENTER_END`;
  - genéricos do NA (16): `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_DETACH_ANIMATING_PROP`, `AE_FORCE_START_TOUCH_TRIGGER`, `AE_HITTED_TITLE_ENABLE`, `AE_IRUSAN_DISABLE_COLLISION_WITH_PLAYER`, `AE_IRUSAN_ENABLE_COLLISION_WITH_PLAYER`, `AE_MODIFY_HOLD_IMMUNE_GAUGE`, `AE_NPC_APPEAR_WITH_SPEAR`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_DISAPPEAR_WITH_SPEAR`, `AE_NPC_SET_ATTACH_FOV`, `AE_PULLING_ATTACK_BEGIN`, `AE_PULLING_ATTACK_END`, `AE_SCALE_BONE_ONCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `barbarian` | 16 | ACT 1, AE 10, COND 1, SCHED 1, TASK 3 | 6 | `CNPC_Barbarian`, `DT_NPC_Barbarian` |

<details><summary>Símbolos de <code>barbarian</code> (16)</summary>

`ACT_BARBARIAN_SNATCH_FAILURE` `AE_BARBARIAN_ATTACH_MAIN_WEAPON` `AE_BARBARIAN_DETACH_MAIN_WEAPON` `AE_BARBARIAN_EQUIP_NEW_MAIN_WEAPON` `AE_BARBARIAN_GUARD_END` `AE_BARBARIAN_GUARD_START` `AE_BARBARIAN_INSTANT_KILL_DISABLE` `AE_BARBARIAN_INSTANT_KILL_ENABLE` `AE_BARBARIAN_INSTANT_KILL_EXECUTE` `AE_BARBARIAN_STAMP_IN_THE_CENTER` `AE_BARBARIAN_STAMP_IN_THE_CENTER_END` `COND_BARBARIAN_INSTANT_KILL` `SCHED_BARBARIAN_INSTANT_KILL` `TASK_BARBARIAN_INSTANT_KILL_END` `TASK_BARBARIAN_INSTANT_KILL_START` `TASK_BARBARIAN_PLAY_INSTANT_KILL_SEQUENCE`

</details>

- ConVars de `barbarian`: `barbarian_attack_snatch_begin`, `barbarian_attack_snatch_succes_end`, `status_fire_damage_barbarian`, `take_snatch_barbarian`, `title_barbarian_clean`, `title_barbarian_snatch`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_14` | principal | 19.1 | falta | 314 | 12 | 2 |

- `4_14`: pontos de spawn `spawnpoint_barbarian`, `spawnpoint_boss`; gatilhos `teleport_trig_assist_boss2`, `trig_assist_boss`, `trig_boss`, `trig_lock_wall_01`, `trig_start`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/barbarian` | 81 | 81 | 54.6 | — | 12 |
| `models/monster/barbarian` | 23 | 23 | 15.0 | 7 | — |
| `sound/monster/barbarian` | 24 | 24 | 0.7 | — | — |
| `effects/monster/barbarian` | 65 | 65 | 0.6 | — | — |
| `scaleform/item_icon` | 7 | 2 | 0.0 | — | — |
| `expressions/monster/barbarian` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `monster/barbarian`, `s4_barbarian` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 255 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 146 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 40 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 238 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 24 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 5 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 47 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 9 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 70 itens em `ItemClassInfo` do NA com `_barbarian` no nome: BOOTS 11, GLOVES 11, HELM 11, PANTS 11, TUNIC 11, AVATAR_PACKAGE 3, AVATAR_BOOTS 2, AVATAR_GLOVES 2, AVATAR_HELM 2, AVATAR_PANTS 2, AVATAR_TUNIC 2, GARBAGE 1, RAREITEM 1.
- Já presentes no laboratório: 45.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | kalok | 5 |
| PLATE_ARMOR | kalok | 50 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`randomitem_guaranteed_quest_s4_ep7_ex2_barbarian (GARBAGE)`, `sealed_power_barbarian (RAREITEM)`.

- Roupas de avatar: 13 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep7_ex2_barbarian` (9 itens): `sealed_power_barbarian`, `combine_apart1_lower_lv115_orna_5_1`, `combine_apart2_lv115_5_1`, `combine_apart3_lv115_5_1`, `enchant_scroll[PREFIX:victors]`, `enchant_scroll[PREFIX:adversarial]`, `enchant_scroll[SUFFIX:singleblow]`, `enhance_elixir_s4ep7`, `jardin_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `RandomItemRecipe_Client` | 171 | **não** | **não** |
| `SetEffectInfo` | 86 | sim | sim |
| `EquipItemInfo` | 82 | sim | sim |
| `ItemClassInfo` | 72 | sim | sim |
| `QuestGroupComponent` | 61 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 46 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 44 | **não** | **não** |
| `SelectPackageRecipe` | 40 | **não** | **não** |
| `SetItemInfo` | 40 | sim | sim |
| `DressPointInfo` | 26 | **não** | **não** |
| `ItemClassRarityInfo` | 22 | **não** | **não** |
| `HeroJumpMissionInfo` | 21 | **não** | **não** |
| `ManufactureMaterialInfo` | 21 | sim | sim |
| `ChainingQuestInfo` | 15 | **não** | **não** |
| `InventoryAvatarInfo` | 15 | **não** | **não** |
| `BriefDropItemInfo` | 10 | sim | sim |
| `CustomizeDefaultInfo` | 10 | sim | sim |
| `SetInfo` | 8 | sim | sim |
| `SynthesisPackage` | 6 | sim | sim |
| `DressPointTooltipInfo` | 5 | **não** | **não** |
| `ItemPackInfo` | 5 | **não** | **não** |
| `ManufactureRecipeInfo` | 5 | sim | sim |
| `QuestDifficultyInfo` | 5 | sim | sim |
| `ShopInfo` | 5 | sim | sim |
| `StoryGoalInfo` | 5 | sim | sim |
| `TitleGoalInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `DyeableParts` | 4 | sim | sim |
| `EventNotifyV2Info` | 4 | **não** | **não** |
| `EventTemplate` | 4 | **não** | sim |
| `QuestGoalInfo` | 4 | sim | sim |
| `CoreBoostQuestInfo` | 3 | **não** | **não** |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `MonsterInfo` | 3 | sim | sim |
| `QuestRestrictInfo` | 3 | **não** | **não** |
| `RandomItemV2_Client` | 3 | **não** | **não** |
| `StatusEffectGroupInfo` | 3 | sim | sim |
| `ConditionInfo` | 2 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `RareCoreItemInfo` | 2 | **não** | **não** |
| `AllUserGoalInfo` | 1 | sim | sim |
| `ConditionGroupInfo` | 1 | **não** | **não** |
| `CraftShopInfo` | 1 | sim | sim |
| `ForbiddenWords_zh-CN` | 1 | sim | sim |
| `GuaranteedDropQuestInfo` | 1 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `QuickBulkRandomItemInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep7_ex2_barbarian` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 232 chaves em `heroes_text_english.txt` do NA com o conteúdo; 91 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep7-barbaro`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_barbarian` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
