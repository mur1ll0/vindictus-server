# S3 EP13 — Selren

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 100.
- **Fases do NA neste conteúdo:** 1 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_selren`.
- **Mapas novos (BSP):** 1 (14.9 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 394 (183.6 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep13_selren` | Eweca's Nightmare | Rocheste Outskirts | 100 | 40 | sim | 1–4 | S3EP13&&!S4EP7 / S3EP13&&S4EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 40 = "Rocheste Outskirts" (Lv. 100 - 105). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep13_selren_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep13_selren` | 658500 | `kill npc_selren general` | 1 | principal | 2600000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep13_selren` | 658501 | `weakpoint_break npc_selren general` | 3 | bônus | 0 | 19900 | — |
| `quest_s3_ep13_selren` | 658502 | `armorbroken` | 5 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 17 linhas no NA para 2 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_selren` | `general` | Succubus Selren | **não** (só no NA) | **não** | `models/monster/selren/selren.mdl` (falta) | nv 100, HP 21450000, ATK 25500, DEF 26500 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 5 arquivos `.txt`, 69 eventos `AE_*` distintos; 18 não existem em nenhum DLL do 1.69:
  - próprios do chefe (11): `AE_SELREN_ABSORB_CHECK_AND_START`, `AE_SELREN_CHARM_END`, `AE_SELREN_CHARM_START`, `AE_SELREN_DUEL_SNATCH`, `AE_SELREN_FADE_IN`, `AE_SELREN_FADE_OUT`, `AE_SELREN_GIVE_AGGRO_EFFECT`, `AE_SELREN_PEER_CAM_UPDATE_TARGET`, `AE_SELREN_REMOVE_AGGRO_EFFECT`, `AE_SELREN_TELEPORT_AGGRO_TARGET_BEHIND`, `AE_SELREN_TOUCH_TRIGGER`;
  - genéricos do NA (7): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `selren` | 20 | AE 11, COND 3, SCHED 3, TASK 3 | 3 | `CNPC_Selren`, `DT_NPC_Selren` |

<details><summary>Símbolos de <code>selren</code> (20)</summary>

`AE_SELREN_ABSORB_CHECK_AND_START` `AE_SELREN_CHARM_END` `AE_SELREN_CHARM_START` `AE_SELREN_DUEL_SNATCH` `AE_SELREN_FADE_IN` `AE_SELREN_FADE_OUT` `AE_SELREN_GIVE_AGGRO_EFFECT` `AE_SELREN_PEER_CAM_UPDATE_TARGET` `AE_SELREN_REMOVE_AGGRO_EFFECT` `AE_SELREN_TELEPORT_AGGRO_TARGET_BEHIND` `AE_SELREN_TOUCH_TRIGGER` `COND_SELREN_ABSORBMODE_END` `COND_SELREN_ABSORBMODE_START` `COND_SELREN_CHARM_START` `SCHED_SELREN_ABSORBMODE_END` `SCHED_SELREN_ABSORBMODE_START` `SCHED_SELREN_CHARM_START` `TASK_SELREN_ABSORBMODE_END` `TASK_SELREN_ABSORBMODE_START` `TASK_SELREN_CHARM_START`

</details>

- ConVars de `selren`: `selren_absorb_attack_swing`, `selren_absorb_kill`, `selren_charm_overcome`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_30` | principal | 14.9 | falta | 532 | 31 | 2 |

- `3_30`: pontos de spawn `boss_spawn`, `spawnpoint_selren`; gatilhos `kill_story_trigger`, `teleport_trig`, `trig_bgm`, `trig_bgm_off`, `trig_bgm_on`, `trig_boss`, `trig_enter_building_selren`, `trig_equal`, `trig_leave_building`, `trig_motion_load` e mais 11.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/selren` | 77 | 77 | 76.4 | — | — |
| `materials/models/armor/selren` | 55 | 55 | 37.7 | — | 1 |
| `materials/models/player/fiona` | 18 | 18 | 24.0 | — | — |
| `models/monster/selren` | 19 | 19 | 11.8 | — | — |
| `models/_externzhcn/monster` | 10 | 10 | 6.9 | 2 | — |
| `models/monster/playable` | 8 | 8 | 5.1 | 2 | — |
| `models/weapon/_monster` | 15 | 15 | 3.8 | 1 | — |
| `models/armor/selren` | 28 | 28 | 3.7 | 7 | — |
| `materials/models/weapon/_monster` | 4 | 4 | 2.7 | — | — |
| `models/player/fiona` | 16 | 16 | 2.5 | 4 | — |
| `models/player/miri` | 16 | 16 | 2.5 | 4 | — |
| `models/player/vella` | 16 | 16 | 2.5 | 4 | — |
| `sound/cutscene/s3_ep12_ex_selren_start` | 1 | 1 | 1.5 | — | — |
| `models/rear/selren_wing` | 16 | 16 | 1.4 | 4 | — |
| `sound/monster/selren` | 25 | 25 | 0.7 | — | — |
| `scaleform/npc_portrait` | 1 | 1 | 0.3 | — | — |
| `effects/monster/s3_selren` | 47 | 47 | 0.2 | — | — |
| `scaleform/target_monster` | 2 | 2 | 0.1 | — | — |
| `scaleform/item_icon` | 12 | 10 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `csf` | 2 | 2 | 0.0 | — | — |
| `expressions/monster/selren` | 2 | 2 | 0.0 | — | — |
| `models/clip` | 4 | 4 | 0.0 | — | — |

- A lista é por nome (palavras `selren` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 113 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 3 | arquivo novo |
| `scripts/action_table_player.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_movement_kay.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/actionstate/common_state_vehicle.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 13 | mesclar no arquivo do 1.69 |
| `scripts/avata_costume_info.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 31 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 140 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 61 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 55 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 134 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 14 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 41 itens em `ItemClassInfo` do NA com `_selren` no nome: INNERARMOR 12, AVATAR_PACKAGE 7, AVATAR_PANTS 4, RAREITEM 4, AVATAR_BOOTS 2, AVATAR_GLOVES 2, AVATAR_HELM 2, AVATAR_TUNIC 2, PANTS 2, BOOTS 1, GLOVES 1, HELM 1, TUNIC 1.
- Já presentes no laboratório: 4.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 6 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`inner_exclusive_dvol_selren_a_fiona (INNERARMOR)`, `inner_exclusive_dvol_selren_a_miri (INNERARMOR)`, `inner_exclusive_dvol_selren_a_vella (INNERARMOR)`, `inner_exclusive_dvol_selren_b_fiona (INNERARMOR)`, `inner_exclusive_dvol_selren_b_miri (INNERARMOR)`, `inner_exclusive_dvol_selren_b_vella (INNERARMOR)`, `inner_exclusive_selren_a_fiona (INNERARMOR)`, `inner_exclusive_selren_a_miri (INNERARMOR)`, `inner_exclusive_selren_a_vella (INNERARMOR)`, `inner_exclusive_selren_b_fiona (INNERARMOR)`, `inner_exclusive_selren_b_miri (INNERARMOR)`, `inner_exclusive_selren_b_vella (INNERARMOR)`, `coupon_selren1_1907_cn (RAREITEM)`, `event_selren_coupon_201904_kokr (RAREITEM)`, `randomitem_sealed_power_selren (RAREITEM)`, `sealed_power_selren (RAREITEM)`.

- Roupas de avatar: 19 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep13_selren` (8 itens): `sealed_power_selren`, `combine_apart1_hand_lv100_macha_5_1`, `combine_apart2_lv100_5_1`, `enchant_scroll[PREFIX:chaos]`, `enchant_scroll[PREFIX:illimitable]`, `enchant_scroll[PREFIX:meaningful]`, `enchant_scroll[PREFIX:objective]`, `enchant_scroll[PREFIX:weep]`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 94 | **não** | **não** |
| `EquipItemInfo` | 55 | sim | sim |
| `ItemClassInfo` | 49 | sim | sim |
| `CustomizeDefaultInfo` | 37 | sim | sim |
| `EqualQuestDifficulty` | 37 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 35 | **não** | **não** |
| `ItemClassRarityInfo` | 31 | **não** | **não** |
| `DressPointInfo` | 28 | **não** | **não** |
| `SelectPackageRecipe` | 27 | **não** | **não** |
| `DyeableParts` | 25 | sim | sim |
| `MonsterDropKeyItemInfo` | 24 | **não** | **não** |
| `InventoryAvatarInfo` | 17 | **não** | **não** |
| `QuestDifficultyInfo` | 17 | sim | sim |
| `RandomItemV2_Client` | 8 | **não** | **não** |
| `QuestGoalInfo` | 7 | sim | sim |
| `DressPointTooltipInfo` | 6 | **não** | **não** |
| `MonsterInfo` | 6 | sim | sim |
| `SynthesisPackage` | 6 | sim | sim |
| `CouponShopVersionInfo` | 4 | sim | sim |
| `OpenDialogByItem` | 4 | **não** | **não** |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `QuestInfo` | 3 | sim | sim |
| `CraftShopInfo` | 2 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 2 | **não** | **não** |
| `ManufactureMaterialInfo` | 2 | sim | sim |
| `QuestCommonInfo` | 2 | **não** | **não** |
| `RecipeMaterialInfo` | 2 | sim | sim |
| `StoryLineSkipGroupInfo` | 2 | **não** | **não** |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `ChangeAvatarPartInfo` | 1 | **não** | **não** |
| `CouponShopItemInfo` | 1 | sim | sim |
| `EqualQuestInfo` | 1 | sim | sim |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `SelectGachaRecipe_Client` | 1 | **não** | **não** |
| `StoryGoalInfo` | 1 | sim | sim |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep13_selren` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 211 chaves em `heroes_text_english.txt` do NA com o conteúdo; 211 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep13-selren`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_selren` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
