# S4 EP7 — Irusan

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 115.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_irusan`.
- **Mapas novos (BSP):** 1 (11.6 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 371 (242.2 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep7_irusan` | The Winds of Lochlann | Lochlann Camp | 115 | 46 | sim | 1–4 | S4EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 46 = "Lochlann Camp" (Lv. 110 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep7_irusan` | 663900 | `kill npc_irusan general` | 1 | principal | 6400000 | 97000 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep7_irusan` | 663901 | `hit_count (?!(npc_mankind\|npc_prop_knight)).* .* 8` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep7_irusan` | 663902 | `status_effect_count` | 1 | bônus | 0 | 11100 | — |
| `quest_s4_ep7_irusan` | 663903 | `kill npc_irusan general` | 1 | bônus | 0 | 0 | heorplus_stamp |

- `QuestDifficultyInfo`: 5 linhas no NA para 1 fases (dificuldades 1–6; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_irusan` | `general` | Irusan | **não** (só no NA) | **não** | `models/monster/irusan/irusan.mdl` (falta) | nv 115, HP 22000000, ATK 33050, DEF 38780 (3 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 4 arquivos `.txt`, 63 eventos `AE_*` distintos; 20 não existem em nenhum DLL do 1.69:
  - próprios do chefe (10): `AE_IRUSAN_DISABLE_COLLISION_WITH_PLAYER`, `AE_IRUSAN_DISABLE_TRAIL_POINT`, `AE_IRUSAN_ENABLE_COLLISION_WITH_PLAYER`, `AE_IRUSAN_ENABLE_TRAIL_POINT`, `AE_IRUSAN_INSTANT_KILL_DISABLE`, `AE_IRUSAN_INSTANT_KILL_ENABLE`, `AE_IRUSAN_INSTANT_KILL_EXECUTE`, `AE_IRUSAN_STAMP_IN_THE_CENTER`, `AE_IRUSAN_STAMP_IN_THE_CENTER_END`, `AE_IRUSAN_TORNADO_FINISH_END`;
  - genéricos do NA (10): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_FULL_RESTORE_HOLD_IMMUNE_GAUGE`, `AE_HITTED_TITLE_ENABLE`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_REMOVE_ANIMATING_AREA_ATTACK`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `irusan` | 21 | ACT 3, AE 11, COND 2, SCHED 2, TASK 3 | 14 | `CNPC_Irusan`, `DT_NPC_Irusan` |

<details><summary>Símbolos de <code>irusan</code> (21)</summary>

`ACT_IRUSAN_SNATCH_FAILURE` `ACT_IRUSAN_SPECIAL_TORNADO_DURING` `ACT_IRUSAN_SPECIAL_TORNADO_END` `AE_IRUSAN_DISABLE_COLLISION_WITH_PLAYER` `AE_IRUSAN_DISABLE_TRAIL_POINT` `AE_IRUSAN_ENABLE_COLLISION_WITH_PLAYER` `AE_IRUSAN_ENABLE_TRAIL_POINT` `AE_IRUSAN_INSTANT_KILL_DISABLE` `AE_IRUSAN_INSTANT_KILL_ENABLE` `AE_IRUSAN_INSTANT_KILL_EXECUTE` `AE_IRUSAN_STAMP_IN_THE_CENTER` `AE_IRUSAN_STAMP_IN_THE_CENTER_END` `AE_IRUSAN_TORNADO_FINISH_END` `AE_IRUSAN_TORNADO_FINISH_START` `COND_IRUSAN_INSTANT_KILL` `COND_IRUSAN_SPECIAL_MOVE` `SCHED_IRUSAN_INSTANT_KILL` `SCHED_IRUSAN_SPECIAL_MOVE` `TASK_IRUSAN_INSTANT_KILL_END` `TASK_IRUSAN_INSTANT_KILL_START` `TASK_IRUSAN_PLAY_INSTANT_KILL_SEQUENCE`

</details>

- ConVars de `irusan`: `irusan_attack_snatch_begin`, `irusan_attack_snatch_succes_end`, `irusan_dash_schedule_valid_interval`, `irusan_jump_range_max`, `irusan_jump_range_min`, `irusan_nearest_min_dist`, `irusan_special_projectile_01`, `irusan_special_screw_projectile`, `irusan_turnspeed`, `status_irusan_bleed`, `status_irusan_fire_curse`, `take_snatch_irusan`, `title_irusan_clean`, `title_irusan_snatch`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_13` | principal | 11.6 | falta | 479 | 17 | 2 |

- `4_13`: pontos de spawn `spawnpoint_assistant_gun`, `spawnpoint_assistant_spear`, `spawnpoint_hob`, `spawnpoint_irusan`, `spawnpoint_noncom`, `spawnpoint_rocktune`; gatilhos `teleport_trig_assist_boss2`, `trig_assist_boss`, `trig_assist_boss1`, `trig_assist_boss3`, `trig_boss`, `trig_lock_wall_01`, `trig_start`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/armor/2025_irusan` | 51 | 51 | 171.3 | — | 8 |
| `materials/models/monster/irusan` | 36 | 36 | 25.7 | — | 6 |
| `materials/models/weapon/_monster` | 8 | 8 | 16.0 | — | 2 |
| `models/armor/2025_irusan` | 74 | 74 | 11.9 | 18 | — |
| `models/monster/irusan` | 18 | 18 | 10.5 | 6 | — |
| `sound/cutscene/s4_ch1_ep7_irusan_start` | 1 | 1 | 1.6 | — | — |
| `models/weapon/_monster` | 10 | 10 | 1.3 | 2 | — |
| `sound/monster/irusan` | 24 | 24 | 1.0 | — | — |
| `effects/monster/irusan` | 76 | 76 | 0.6 | — | — |
| `models/player/miri` | 8 | 8 | 0.4 | 2 | — |
| `models/player/vella` | 8 | 8 | 0.4 | 2 | — |
| `models/player/fiona` | 8 | 8 | 0.4 | 2 | — |
| `models/monster/mana_golem` | 1 | 1 | 0.4 | 1 | — |
| `scaleform/npc_portrait` | 1 | 1 | 0.3 | — | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `scaleform/status_effect_icon` | 11 | 11 | 0.1 | — | — |
| `scaleform/item_icon` | 10 | 9 | 0.1 | — | — |
| `effects/avatar/2025_irusan` | 6 | 6 | 0.0 | — | — |
| `effects/player` | 3 | 3 | 0.0 | — | — |
| `models/clip` | 8 | 8 | 0.0 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | 1 | — |
| `csf` | 2 | 2 | 0.0 | — | — |
| `models/weapon/_subweapon` | 5 | 5 | 0.0 | 1 | — |
| `scripts/monster` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `irusan` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 105 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 84 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 39 | mesclar no arquivo do 1.69 |
| `scripts/monster/irusan.txt` | 1 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 7 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 264 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 34 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 24 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 71 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 12 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 58 itens em `ItemClassInfo` do NA com `_irusan` no nome: AVATAR_PACKAGE 8, AVATAR_BOOTS 6, AVATAR_GLOVES 6, AVATAR_HELM 6, AVATAR_PANTS 6, AVATAR_TUNIC 6, INNERARMOR 6, CASHITEM 3, BOOTS 2, GLOVES 2, HELM 2, PANTS 2, TUNIC 2, GARBAGE 1.
- Já presentes no laboratório: 2.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 10 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`select_package_avatar_irusan_female_cn (CASHITEM)`, `select_package_avatar_irusan_female_cn_nt (CASHITEM)`, `select_package_avatar_irusan_mileage (CASHITEM)`, `randomitem_guaranteed_quest_s4_ep7_irusan (GARBAGE)`, `inner_irusan_dvol_fiona (INNERARMOR)`, `inner_irusan_dvol_miri (INNERARMOR)`, `inner_irusan_dvol_vella (INNERARMOR)`, `inner_irusan_normal_fiona (INNERARMOR)`, `inner_irusan_normal_miri (INNERARMOR)`, `inner_irusan_normal_vella (INNERARMOR)`.

- Roupas de avatar: 38 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep7_irusan` (9 itens): `sealed_power_orna`, `combine_wpart1_lv115_orna_5_1`, `combine_apart1_head_lv115_orna_5_1`, `combine_wpart2_lv115_5_1`, `combine_wpart3_lv115_5_1`, `enchant_scroll[PREFIX:revengeful]`, `enchant_scroll[PREFIX:prophetic]`, `enhance_elixir_s4ep7`, `jardin_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `ItemClassInfo` | 79 | sim | sim |
| `EquipItemInfo` | 76 | sim | sim |
| `DressPointInfo` | 70 | **não** | **não** |
| `CustomizeDefaultInfo` | 66 | sim | sim |
| `DyeableParts` | 66 | sim | sim |
| `QuestGroupComponent` | 65 | **não** | **não** |
| `CraftShopInfo` | 46 | sim | sim |
| `MonsterDropKeyItemInfo` | 44 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 43 | **não** | **não** |
| `InventoryAvatarInfo` | 30 | **não** | **não** |
| `DressPointTooltipInfo` | 21 | **não** | **não** |
| `HeroJumpMissionInfo` | 21 | **não** | **não** |
| `SynthesisPackage` | 16 | sim | sim |
| `ChainingQuestInfo` | 15 | **não** | **não** |
| `SynthesisItemClass` | 10 | sim | sim |
| `StatusEffectGroupInfo` | 9 | sim | sim |
| `RandomItemV2_Client` | 8 | **não** | **não** |
| `SelectPackageRecipe` | 8 | **não** | **não** |
| `ConditionInfo` | 7 | **não** | **não** |
| `QuestDifficultyInfo` | 5 | sim | sim |
| `TitleGoalInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `EventNotifyV2Info` | 4 | **não** | **não** |
| `QuestGoalInfo` | 4 | sim | sim |
| `CoreBoostQuestInfo` | 3 | **não** | **não** |
| `CouponShopItemInfo` | 3 | sim | sim |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `MonsterInfo` | 3 | sim | sim |
| `QuestRestrictInfo` | 3 | **não** | **não** |
| `AllUserGoalInfo` | 2 | sim | sim |
| `ConditionGroupInfo` | 2 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `QuickBulkRandomItemInfo` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `RareCoreItemInfo` | 1 | **não** | **não** |
| `SelectGachaRecipe_Client` | 1 | **não** | **não** |
| `StoryGoalInfo` | 1 | sim | sim |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep7_irusan` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 241 chaves em `heroes_text_english.txt` do NA com o conteúdo; 241 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep7-irusan`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_irusan` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
