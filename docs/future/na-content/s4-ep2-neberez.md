# S4 EP2 — Neberez

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 105.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_neberez`.
- **Mapas novos (BSP):** 1 (31.9 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 595 (339.9 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep2_neberez` | Clan of Darkness | Mount Celsina | 105 | 42 | sim | 1–4 | S4EP2&&!S4EP9 / S4EP2&&S4EP9 | falta |

- **Região no quadro do barco (`QuestSet`):** 42 = "Mount Celsina" (Lv. 105 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep2_neberez` | 661500 | `kill npc_neberez general` | 1 | principal | 2800000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep2_neberez` | 661501 | `weakpoint_break npc_neberez general` | 1 | bônus | 0 | 19900 | — |
| `quest_s4_ep2_neberez` | 661502 | `armorbroken` | 5 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 13 linhas no NA para 1 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_neberez` | `general` | Nyle | **não** (só no NA) | **não** | `models/monster/neberez/neberez.mdl` (falta) | nv 105, HP 22000000, ATK 28500, DEF 30100 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 6 arquivos `.txt`, 71 eventos `AE_*` distintos; 27 não existem em nenhum DLL do 1.69:
  - próprios do chefe (21): `AE_NEBEREZ_CHAIN_ATTACK_ATTACH`, `AE_NEBEREZ_CHAIN_ATTACK_DETTACH_ALL`, `AE_NEBEREZ_CHAIN_ATTACK_FADE_OUT`, `AE_NEBEREZ_CHAIN_ATTACK_SHOW`, `AE_NEBEREZ_INSTANT_KILL_ADD_RESIST_ALL`, `AE_NEBEREZ_INSTANT_KILL_EXECUTION_BEGIN`, `AE_NEBEREZ_INSTANT_KILL_EXECUTION_END`, `AE_NEBEREZ_INSTANT_KILL_EXECUTION_KILL`, `AE_NEBEREZ_INSTANT_KILL_FORCE_PREV_AI_MODE`, `AE_NEBEREZ_INSTANT_KILL_MARK_BEGIN`, `AE_NEBEREZ_INSTANT_KILL_MARK_END`, `AE_NEBEREZ_INSTANT_KILL_REMOVE_MARK_ALL`, `AE_NEBEREZ_INSTANT_KILL_STOP_FACING`, `AE_NEBEREZ_INSTANT_KILL_TARGET_EMPHASIS_OFF`, `AE_NEBEREZ_INSTANT_KILL_TARGET_EMPHASIS_ON`, `AE_NEBEREZ_PULLING_ATTACK_BEGIN`, `AE_NEBEREZ_PULLING_ATTACK_END`, `AE_NEBEREZ_ROPE_LINK_DUEL_PLAYER`, `AE_NEBEREZ_ROPE_UNLINK_DUEL_PLAYER`, `AE_NEBEREZ_WEAPON_ANIMATION_START_END` e mais 1;
  - genéricos do NA (6): `AE_ATTACH_ANIMATING_PROP`, `AE_DETACH_ANIMATING_PROP`, `AE_HEROES_RANDOM_CHOOSE_PLAYER_ENEMY`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `neberez` | 29 | ACT 2, AE 22, COND 1, SCHED 1, TASK 3 | 21 | `CNPC_Neberez`, `DT_NPC_Neberez`, `DT_Prop_NeberezChain` |

<details><summary>Símbolos de <code>neberez</code> (29)</summary>

`ACT_NEBEREZ_INSTANT_KILL` `ACT_NEBEREZ_INSTANT_KILL_SP` `AE_NEBEREZ_CHAIN_ATTACK_ATTACH` `AE_NEBEREZ_CHAIN_ATTACK_DETTACH_ALL` `AE_NEBEREZ_CHAIN_ATTACK_FADE_OUT` `AE_NEBEREZ_CHAIN_ATTACK_SHOW` `AE_NEBEREZ_INSTANT_KILL_ADD_RESIST_ALL` `AE_NEBEREZ_INSTANT_KILL_EXECUTION_BEGIN` `AE_NEBEREZ_INSTANT_KILL_EXECUTION_END` `AE_NEBEREZ_INSTANT_KILL_EXECUTION_KILL` `AE_NEBEREZ_INSTANT_KILL_FORCE_PREV_AI_MODE` `AE_NEBEREZ_INSTANT_KILL_MARK_BEGIN` `AE_NEBEREZ_INSTANT_KILL_MARK_END` `AE_NEBEREZ_INSTANT_KILL_REMOVE_MARK_ALL` `AE_NEBEREZ_INSTANT_KILL_STOP_FACING` `AE_NEBEREZ_INSTANT_KILL_TARGET_EMPHASIS_OFF` `AE_NEBEREZ_INSTANT_KILL_TARGET_EMPHASIS_ON` `AE_NEBEREZ_PULLING_ATTACK_BEGIN` `AE_NEBEREZ_PULLING_ATTACK_END` `AE_NEBEREZ_PULLING_ATTACK_KILL` `AE_NEBEREZ_ROPE_LINK_DUEL_PLAYER` `AE_NEBEREZ_ROPE_UNLINK_DUEL_PLAYER` `AE_NEBEREZ_WEAPON_ANIMATION_START_END` `AE_NEBEREZ_WEAPON_ANIMATION_START_SPIN` `COND_NEBEREZ_INSTANT_KILL` `SCHED_NEBEREZ_INSTANT_KILL` `TASK_NEBEREZ_INSTANT_KILL_FINISH` `TASK_NEBEREZ_INSTANT_KILL_PLAY` `TASK_NEBEREZ_INSTANT_KILL_READY`

</details>

- ConVars de `neberez`: `neberez_attack_chain`, `neberez_attack_spin`, `neberez_debug_draw`, `neberez_debug_force_kill`, `neberez_debug_force_mark`, `neberez_debug_rope_link_any_player`, `neberez_instant_kill_attach_cam_fov`, `neberez_instant_kill_face_angle_speed`, `neberez_instant_kill_fullmark_min`, `neberez_instant_kill_instance_facing`, `neberez_kill_view`, `neberez_pulling_attack_base_impulse`, `neberez_pulling_attack_base_velocity`, `neberez_pulling_attack_pulling_impulse`, `neberez_pulling_attack_velocity_scale`, `neberez_rope_material`, `neberez_rope_num_segment`, `neberez_rope_sub_div`, `neberez_rope_width`, `title_neberez_chain_kill`, `title_neberez_rage`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_02` | principal | 31.9 | falta | 791 | 71 | 4 |
| `4_04` | cita `neberez` | 30.7 | falta | 707 | 64 | 3 |

- `4_02`: pontos de spawn `neberez_kill_view`, `spawn_01`, `spawn_01_a`, `spawn_01_b`, `spawn_02`, `spawn_02_a`, `spawn_03`, `spawn_03_a`, `spawn_04_a`, `spawn_04_b` e mais 14; gatilhos `bossdooropen1`, `kill_story_trigger`, `trig_before_1`, `trig_boss`, `trig_break_wall_01`, `trig_break_wall_02`, `trig_break_wall_03`, `trig_break_wall_04`, `trig_break_wall_05`, `trig_enter_building_brigit` e mais 30.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/armor/neberez` | 41 | 41 | 125.3 | — | 12 |
| `materials/models/monster/neberez` | 36 | 36 | 79.3 | — | 6 |
| `materials/models/rear/neberez_wing` | 8 | 8 | 51.0 | — | 2 |
| `models/armor/neberez` | 192 | 192 | 36.4 | 40 | — |
| `models/monster/neberez` | 37 | 37 | 18.9 | 2 | — |
| `sound/cutscene/s4_ch1_ep2_neberez_start` | 39 | 39 | 10.0 | — | — |
| `models/rear/neberez_wing` | 16 | 16 | 7.5 | 4 | — |
| `models/monster/playable` | 8 | 8 | 5.4 | 2 | — |
| `sound/monster/neberez` | 72 | 72 | 3.1 | — | — |
| `models/weapon/_monster` | 10 | 10 | 1.0 | 1 | — |
| `materials/models/weapon/_monster` | 3 | 3 | 1.0 | — | — |
| `effects/monster/neberez` | 61 | 61 | 0.4 | — | — |
| `models/clip` | 32 | 32 | 0.1 | — | — |
| `scaleform/target_monster` | 2 | 2 | 0.1 | — | — |
| `effects/avatar/neberez` | 24 | 24 | 0.1 | — | — |
| `scaleform/item_icon` | 13 | 11 | 0.1 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `csf` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `neberez` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 140 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 10 | arquivo novo |
| `scripts/actionstate/common_state_etc.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 76 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 38 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 56 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 126 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 44 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 40 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 118 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 16 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 22 itens em `ItemClassInfo` do NA com `_neberez` no nome: AVATAR_PACKAGE 4, AVATAR_BOOTS 2, AVATAR_GLOVES 2, AVATAR_HELM 2, AVATAR_PANTS 2, AVATAR_TUNIC 2, RAREITEM 2, BOOTS 1, CASHITEM 1, GLOVES 1, HELM 1, PANTS 1, TUNIC 1.
- Já presentes no laboratório: 0.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | all | 5 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`randomitem_neberez_enchant_pack_2004_zhtw (CASHITEM)`, `randomitem_neberez_2005_cn (RAREITEM)`, `sealed_power_neberez (RAREITEM)`.

- Roupas de avatar: 14 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep2_neberez` (10 itens): `sealed_power_neberez`, `combine_apart1_head_lv105_milesians_5_1`, `combine_wpart5_lv105_5_1`, `enchant_scroll[SUFFIX:creed]`, `enchant_scroll[SUFFIX:barrier]`, `enchant_scroll[SUFFIX:wish]`, `enchant_scroll[SUFFIX:soul]`, `enchant_scroll[SUFFIX:capture]`, `enchant_scroll[PREFIX:nobility]`, `damascus_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 102 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 57 | **não** | **não** |
| `ItemClassInfo` | 30 | sim | sim |
| `RandomItemV2Recipe_Client` | 26 | **não** | **não** |
| `EquipItemInfo` | 25 | sim | sim |
| `DressPointInfo` | 24 | **não** | **não** |
| `CouponShopItemInfo` | 21 | sim | sim |
| `SelectGachaRecipe_Client` | 18 | **não** | **não** |
| `CustomizeDefaultInfo` | 17 | sim | sim |
| `QuestDifficultyInfo` | 16 | sim | sim |
| `DressSimulatePromotion` | 13 | **não** | **não** |
| `DyeableParts` | 13 | sim | sim |
| `QuestGoalInfo` | 12 | sim | sim |
| `InventoryAvatarInfo` | 10 | **não** | **não** |
| `DressPointTooltipInfo` | 8 | **não** | **não** |
| `ItemClassRarityInfo` | 8 | **não** | **não** |
| `MonsterInfo` | 7 | sim | sim |
| `SynthesisPackage` | 7 | sim | sim |
| `DoublingScrollQuestInfo` | 6 | **não** | **não** |
| `RandomItemV2_Client` | 6 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 5 | **não** | **não** |
| `SynthesisItemClass` | 5 | sim | sim |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `ChainingQuestInfo` | 3 | **não** | **não** |
| `QuestInfo` | 3 | sim | sim |
| `SelectPackageRecipe` | 3 | **não** | **não** |
| `StoryGoalInfo` | 3 | sim | sim |
| `CountryRestrictItemInfo` | 2 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `QuestCommonInfo` | 2 | **não** | **não** |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `CoreBoostQuestInfo` | 1 | **não** | **não** |
| `CraftShopInfo` | 1 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 1 | **não** | **não** |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `ItemClassOverrideInfo` | 1 | sim | sim |
| `ManufactureMaterialInfo` | 1 | sim | sim |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuestRestrictInfo` | 1 | **não** | **não** |
| `RecipeMaterialInfo` | 1 | sim | sim |
| `StatusEffectGroupInfo` | 1 | sim | sim |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep2_neberez` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 84 chaves em `heroes_text_english.txt` do NA com o conteúdo; 84 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep2-neberez`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_neberez` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
