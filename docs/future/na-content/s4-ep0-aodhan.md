# S4 EP0 — Aodhan

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 100.
- **Fases do NA neste conteúdo:** 1 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_aidan`.
- **Mapas novos (BSP):** 1 (14.3 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 198 (68.1 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep0_aidan` | Remembrance | Rocheste Outskirts | 100 | 40 | sim | 1–4 | S4EP0&&!S4EP7 / S4EP0&&S4EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 40 = "Rocheste Outskirts" (Lv. 100 - 105). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s4_ep0_aidan_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep0_aidan` | 661300 | `kill npc_aidan general` | 1 | principal | 2600000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep0_aidan` | 661301 | `weakpoint_break npc_aidan general` | 1 | bônus | 0 | 19900 | — |
| `quest_s4_ep0_aidan` | 661302 | `player_dead` | 1 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 14 linhas no NA para 2 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_aidan` | `general` | Aodhan | **não** (só no NA) | **não** | `models/monster/aidan/aidan.mdl` (falta) | nv 100, HP 24667500, ATK 26000, DEF 27600 (5 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 8 arquivos `.txt`, 68 eventos `AE_*` distintos; 21 não existem em nenhum DLL do 1.69:
  - próprios do chefe (11): `AE_AIDAN_BEGIN_THUNDER_ATTACK`, `AE_AIDAN_CHANGE_GAUGE_UI`, `AE_AIDAN_CHARGE_RAGE`, `AE_AIDAN_DASH`, `AE_AIDAN_DISABLE_SHOCK_ATTACK`, `AE_AIDAN_ENABLE_SHOCK_ATTACK`, `AE_AIDAN_LAUNCH_DASH`, `AE_AIDAN_MARK_SHOCK_STATUS_EFFECT`, `AE_AIDAN_SET_GAUGE_UI_VALUE`, `AE_AIDAN_TELEPORT_TO_CENTER`, `AE_AIDAN_VISIBLE_DASH_TARGET_UI`;
  - genéricos do NA (10): `AE_ADD_ACCUM_STATUS_EFFECT`, `AE_ATTACH_ANIMATING_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_DETACH_ANIMATING_PROP`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `aidan` | 34 | ACT 14, AE 10, COND 3, SCHED 2, TASK 5 | 11 | `CNPC_Aidan`, `DT_NPC_Aidan` |

<details><summary>Símbolos de <code>aidan</code> (34)</summary>

`ACT_AIDAN_DASH_ATTACK_01` `ACT_AIDAN_DASH_ATTACK_01_SP` `ACT_AIDAN_DASH_ATTACK_02` `ACT_AIDAN_DASH_ATTACK_02_SP` `ACT_AIDAN_DASH_ATTACK_03` `ACT_AIDAN_DASH_ATTACK_03_SP` `ACT_AIDAN_DASH_ATTACK_04` `ACT_AIDAN_DASH_ATTACK_04_SP` `ACT_AIDAN_DASH_ATTACK_SINGLE_01` `ACT_AIDAN_DASH_ATTACK_SINGLE_01_SP` `ACT_AIDAN_DASH_END` `ACT_AIDAN_DASH_END_SP` `ACT_AIDAN_DASH_WIDE_END` `ACT_AIDAN_DASH_WIDE_END_SP` `AE_AIDAN_BEGIN_THUNDER_ATTACK` `AE_AIDAN_CHANGE_GAUGE_UI` `AE_AIDAN_DASH` `AE_AIDAN_DISABLE_SHOCK_ATTACK` `AE_AIDAN_ENABLE_SHOCK_ATTACK` `AE_AIDAN_LAUNCH_DASH` `AE_AIDAN_MARK_SHOCK_STATUS_EFFECT` `AE_AIDAN_SET_GAUGE_UI_VALUE` `AE_AIDAN_TELEPORT_TO_CENTER` `AE_AIDAN_VISIBLE_DASH_TARGET_UI` `COND_AIDAN_DASH` `COND_AIDAN_DASH_WIDE` `COND_AIDAN_FORCE_DUEL_ACTION` `SCHED_AIDAN_DASH` `SCHED_AIDAN_DASH_WIDE` `TASK_AIDAN_DASH_DURING` `TASK_AIDAN_DASH_DURING_WIDE` `TASK_AIDAN_DASH_END` `TASK_AIDAN_DASH_END_WIDE` `TASK_AIDAN_FORCE_DUEL_ACTION`

</details>

- ConVars de `aidan`: `aidan_attack_body`, `aidan_attack_body_avoid`, `aidan_attack_dash`, `aidan_attack_dash_wide`, `aidan_attack_dash_wide_end`, `aidan_attack_rage_thunder`, `aidan_lethal`, `aidan_rage_end`, `aidan_target`, `aidan_target_thunder`, `aidan_thunder`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_00` | principal | 14.3 | falta | 447 | 46 | 2 |
| `3_15_ending` | cita `aidan` | 9.7 | já existe | 306 | 22 | 0 |
| `4_00_cut_jh` | cita `aidan` | 11.0 | falta | 418 | 23 | 0 |
| `s2_startcut` | evento/cutscene | 5.3 | falta | 249 | 42 | 0 |
| `t01_fire` | cita `aidan` | 8.3 | já existe | 636 | 22 | 2 |
| `tutorial` | evento/cutscene | 33.9 | já existe | 2334 | 101 | 1 |

- `4_00`: pontos de spawn `boss_spawn`, `spawnpoint_actor_aidan`, `spawnpoint_actor_aidan2`, `spawnpoint_actor_aidan_end`, `spawnpoint_actor_aidan_face`, `spawnpoint_actor_marrec`; gatilhos `kill_story_trigger`, `teleport_trig_assist`, `trig_aidan`, `trig_aidan_end`, `trig_aidan_ending`, `trig_aidan_start`, `trig_aidan_story`, `trig_boss`, `trig_equalquest`, `trig_heavy_rain` e mais 12.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/aidan` | 55 | 55 | 48.3 | — | 1 |
| `models/monster/aidan` | 38 | 38 | 17.9 | 1 | — |
| `sound/monster/aidan` | 56 | 56 | 1.7 | — | — |
| `effects/monster/aidan` | 45 | 45 | 0.3 | — | — |
| `scaleform/item_icon` | 10 | 2 | 0.0 | — | — |
| `expressions/monster/aidan` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `monster/aidan`, `s4_aidan` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 160 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 8 | arquivo novo |
| `scripts/animating_area_attack.txt` | 30 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 130 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene_effect.txt` | 62 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 66 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_npc.txt` | 65 | mesclar no arquivo do 1.69 |
| `scripts/monster_actionstate/playable_monster_action_state_aidan_playable.txt` | 1 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 13 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 202 | mesclar no arquivo do 1.69 |
| `scripts/page_menu.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 44 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 121 | arquivo novo |
| `scripts/status_effect.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/sv_effect.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/weapon_bow.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_dualsword.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_greatsword.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_longsword.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_meleebase.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/weapon_staff.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 22 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 33 itens em `ItemClassInfo` do NA com `_aidan` no nome: WEAPON 4, AVATAR_PACKAGE 3, RAREITEM 3, AVATAR_BOOTS 2, AVATAR_GLOVES 2, AVATAR_HELM 2, AVATAR_PANTS 2, AVATAR_TUNIC 2, BOOTS 2, GLOVES 2, HELM 2, PANTS 2, TUNIC 2, CASHITEM 1, EPAULET 1, PATTERN 1.
- Já presentes no laboratório: 6.

### Armas das classes que o laboratório suporta

| Item | Nome (NA) | `EquipClass` | Classe (NA) | Nível | ATK | MATK | `CostumeType` | Modelo (`scripts/weapon_<tipo>.txt` do NA) | Item já no laboratório |
|---|---|---|---|---|---|---|---|---|---|
| `bow_aidan` | Aodhan's Bow | BOW | kay | 8 | 1496 | 0 | 0 | `models/weapon/bow/bow_aidan.mdl` (já no 1.69) | sim |
| `dualsword_aidan` | Aodhan's Twin Swords | DUALSWORD | dualsword | 8 | 1560 | 0 | 14 | `models/weapon/dualsword/dualsword_aidan.mdl` (já no 1.69) | sim |
| `longsword_aidan` | Aodhan's Sword | LONGSWORD | fiona | 8 | 1548 | 0 | 19 | `models/weapon/longsword/longsword_aidan.mdl` (já no 1.69) | sim |
| `staff_aidan` | Aodhan's Staff | STAFF | evy | 8 | 1551 | 1503 | 8 | `models/weapon/staff/staff_aidan.mdl` (já no 1.69) | sim |

- O modelo de cada arma vem do bloco do `CostumeType` no script da arma; esse bloco também precisa ser mesclado no script do 1.69.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | all | 10 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`randomitem_aidanpack_202002_enus (CASHITEM)`, `epaulet_aidan_202002_enus (EPAULET)`, `pattern_aidan_doll (PATTERN)`, `randomitem_aidan_1912_cn (RAREITEM)`, `storyitem_s3e00_aidan (RAREITEM)`, `storyitem_s3e00_letter_aidan (RAREITEM)`.

- Roupas de avatar: 13 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep0_aidan` (7 itens): `combine_apart2_lv100_5_1`, `enchant_scroll[PREFIX:chaos]`, `enchant_scroll[PREFIX:illimitable]`, `enchant_scroll[PREFIX:meaningful]`, `enchant_scroll[PREFIX:objective]`, `enchant_scroll[PREFIX:weep]`, `enchant_scroll[SUFFIX:wish]`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 102 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 97 | **não** | **não** |
| `StoryGoalInfo` | 57 | sim | sim |
| `ItemClassInfo` | 44 | sim | sim |
| `EqualQuestDifficulty` | 37 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 36 | **não** | **não** |
| `EquipItemInfo` | 34 | sim | sim |
| `GuideDialogText` | 23 | **não** | **não** |
| `SelectGachaRecipe_Client` | 21 | **não** | **não** |
| `CustomizeDefaultInfo` | 20 | sim | sim |
| `DressPointInfo` | 20 | **não** | **não** |
| `ItemClassRarityInfo` | 18 | **não** | **não** |
| `QuestDifficultyInfo` | 17 | sim | sim |
| `ManufactureMaterialInfo` | 16 | sim | sim |
| `CouponShopItemInfo` | 14 | sim | sim |
| `QuestInfo` | 14 | sim | sim |
| `SelectPackageRecipe` | 14 | **não** | **não** |
| `StoryLineInfo` | 13 | sim | sim |
| `DyeableParts` | 12 | sim | sim |
| `StatusEffectGroupInfo` | 12 | sim | sim |
| `InventoryAvatarInfo` | 10 | **não** | **não** |
| `QuestGoalInfo` | 10 | sim | sim |
| `SynthesisPackage` | 7 | sim | sim |
| `MonsterInfo` | 6 | sim | sim |
| `DressPointTooltipInfo` | 5 | **não** | **não** |
| `DressSimulatePromotion` | 5 | **não** | **não** |
| `RandomItemV2_Client` | 5 | **não** | **não** |
| `SynthesisItemClass` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `ManufactureRecipeInfo` | 4 | sim | sim |
| `TitleGoalInfo` | 4 | sim | sim |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `ItemClassOverrideInfo` | 3 | sim | sim |
| `QuestCommonInfo` | 3 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 2 | **não** | **não** |
| `ForbiddenWords_zh-CN` | 2 | sim | sim |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 2 | **não** | **não** |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `CountryRestrictItemInfo` | 1 | **não** | **não** |
| `EqualQuestInfo` | 1 | sim | sim |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `PatternInfo` | 1 | sim | sim |
| `PatternInfoV2` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep0_aidan` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 1627 chaves em `heroes_text_english.txt` do NA com o conteúdo; 298 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep0-aodhan`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_aidan` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
