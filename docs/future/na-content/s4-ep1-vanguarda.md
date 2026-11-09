# S4 EP1 — Vanguarda (Fort Cessair)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 105.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_vanguard_knight`.
- **Mapas novos (BSP):** 1 (44.9 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 188 (91.1 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep1_vanguard` | Battle of Rocheste | Fort Cessair | 105 | 41 | sim | 1–4 | S4EP1&&!S4EP9 / S4EP1&&S4EP9 | falta |

- **Região no quadro do barco (`QuestSet`):** 41 = "Fort Cessair" (Lv 105 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep1_vanguard` | 661400 | `kill npc_vanguard_knight general` | 1 | principal | 2800000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep1_vanguard` | 661401 | `weakpoint_break npc_vanguard_knight general` | 1 | bônus | 0 | 19900 | — |
| `quest_s4_ep1_vanguard` | 661402 | `player_dead` | 1 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 13 linhas no NA para 1 fases (dificuldades 1–5; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_vanguard_knight` | `general` | His Divine Armor Cesar | **não** (só no NA) | **não** | `models/monster/vanguard_knight/vanguard_knight.mdl` (falta) | nv 105, HP 22000000, ATK 28000, DEF 29000 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 5 arquivos `.txt`, 49 eventos `AE_*` distintos; 10 não existem em nenhum DLL do 1.69:
  - próprios do chefe (2): `AE_VANGUARD_KNIGHT_SNATCH_TURN_END`, `AE_VANGUARD_KNIGHT_STONE_CHANGE_MODE`;
  - genéricos do NA (8): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_FULL_RESTORE_HOLD_IMMUNE_GAUGE`, `AE_NPC_DETACH_CAM`, `AE_RESTORE_HOLD_IMMUNE_GAUGE`, `AE_RESTORE_HOLD_IMMUNE_GAUGE_CONDITIONAL`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `vanguard` | 9 | AE 6, COND 1, SCHED 1, TASK 1 | 16 | `CNPC_Vanguard_Revival`, `DT_NPC_Vanguard_Revival` |

<details><summary>Símbolos de <code>vanguard</code> (9)</summary>

`AE_EPONA_DISABLE_VANGUARD_PROP` `AE_EPONA_SPAWN_REVIVAL_VANGUARD` `AE_VANGUARD_KNIGHT_SNATCH_TURN_END` `AE_VANGUARD_KNIGHT_STONE_CHANGE_MODE` `AE_VANGUARD_REVIVAL_ACTIVATE_CLIP_TRIGGER` `AE_VANGUARD_REVIVAL_START_EPONA_ATTACK` `COND_VANGUARD_REVIVAL_NONE` `SCHED_VANGUARD_REVIVAL_NONE` `TASK_VANGUARD_REVIVAL_NONE`

</details>

- ConVars de `vanguard`: `epona_create_vanguard_prop`, `point_vanguard_revival`, `prop_vanguard_revival`, `revival_vanguard_dyingtime`, `status_fire_damage_vanguard`, `title_vanguard_border`, `title_vanguard_extreme`, `trig_activate_clip_vanguard`, `vanguard_knight_attack_combo1_snetch`, `vanguard_knight_attack_combo1_snetch_sp`, `vanguard_knight_attack_rage_combo`, `vanguard_knight_attack_rage_combo_sp`, `vanguard_knight_debug`, `vanguard_two_hand_attack_snatch`, `vanguard_two_hand_attack_snatch_revive`, `vanguard_two_hand_revive_during`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_01` | principal | 44.9 | falta | 1180 | 48 | 4 |
| `4_05` | cita `vanguard` | 45.6 | falta | 482 | 50 | 3 |
| `4_07` | cita `vanguard` | 37.1 | falta | 738 | 38 | 3 |
| `4_07_skill` | cita `vanguard` | 21.1 | falta | 314 | 13 | 0 |
| `4_09` | cita `vanguard` | 59.4 | falta | 1088 | 46 | 3 |
| `4_09_bossmap` | cita `vanguard` | 17.2 | falta | 223 | 16 | 0 |
| `4_09_skill` | cita `vanguard` | 22.0 | falta | 334 | 22 | 0 |
| `kael_teaser` | evento/cutscene | 18.1 | falta | 62 | 3 | 0 |
| `w_boss04` | cita `vanguard` | 25.8 | falta | 515 | 29 | 2 |
| `w_boss04_story` | cita `vanguard` | 25.9 | falta | 587 | 66 | 0 |

- `4_01`: pontos de spawn `boss_spawn`, `center_point`, `spawn_point_arrow`, `spawn_point_arrow2`, `spawn_point_room1_m1`, `spawn_point_room1_m10`, `spawn_point_room1_m11`, `spawn_point_room1_m12`, `spawn_point_room1_m13`, `spawn_point_room1_m14` e mais 29; gatilhos `ballistaTrigger`, `kill_story_trigger`, `trig_bgm`, `trig_boss`, `trig_cam_field`, `trig_disable_portal_rochest_mid`, `trig_draw_water`, `trig_enable_gate_cam`, `trig_enable_portal_rochest_mid`, `trig_enter_building_brigit` e mais 28.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/vanguard_two_hand` | 28 | 28 | 46.7 | — | 6 |
| `materials/models/monster/vanguard_knight` | 28 | 28 | 15.5 | — | 6 |
| `models/monster/vanguard_knight` | 14 | 14 | 14.8 | 1 | — |
| `models/monster/vanguard_two_hand` | 20 | 20 | 10.5 | 7 | — |
| `models/monster/vanguard_revival` | 6 | 6 | 2.4 | 1 | — |
| `sound/monster/vanguard` | 20 | 20 | 0.9 | — | — |
| `effects/monster/vanguard_knight` | 33 | 33 | 0.2 | — | — |
| `effects/monster/vanguard_two_hand` | 32 | 32 | 0.1 | — | — |
| `scaleform/item_icon` | 7 | 7 | 0.0 | — | — |

- A lista é por nome (palavras `monster/vanguard` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 203 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 60 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 35 | mesclar no arquivo do 1.69 |
| `scripts/monster/epona.txt` | 1 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 173 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 40 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 163 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 89 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 6 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 47 itens em `ItemClassInfo` do NA com `_vanguard` no nome: AVATAR_PACKAGE 10, AVATAR_BOOTS 5, AVATAR_GLOVES 5, AVATAR_HELM 5, AVATAR_PANTS 5, AVATAR_TUNIC 5, BOOTS 2, CASHITEM 2, GLOVES 2, HELM 2, PANTS 2, TUNIC 2.
- Já presentes no laboratório: 0.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 5 |
| CLOTH | man | 5 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`coupon_selectg_vanguard_crystal_2024_enus (CASHITEM)`, `selectg_vanguard_crystal_2024_enus (CASHITEM)`.

- Roupas de avatar: 35 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep1_vanguard` (10 itens): `sealed_power_milesians`, `combine_wpart1_lv105_milesians_5_1`, `combine_wpart2_lv105_5_1`, `enchant_scroll[SUFFIX:creed]`, `enchant_scroll[SUFFIX:barrier]`, `enchant_scroll[SUFFIX:wish]`, `enchant_scroll[SUFFIX:soul]`, `enchant_scroll[SUFFIX:capture]`, `enchant_scroll[PREFIX:cool]`, `damascus_steel`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `SelectGachaRecipe_Client` | 129 | **não** | **não** |
| `QuestGroupComponent` | 97 | **não** | **não** |
| `EquipItemInfo` | 73 | sim | sim |
| `ItemClassInfo` | 66 | sim | sim |
| `MonsterDropKeyItemInfo` | 57 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 55 | **não** | **não** |
| `CraftShopInfo` | 54 | sim | sim |
| `DressPointInfo` | 50 | **não** | **não** |
| `ItemClassRarityInfo` | 49 | **não** | **não** |
| `CustomizeDefaultInfo` | 45 | sim | sim |
| `InventoryAvatarInfo` | 30 | **não** | **não** |
| `DyeableParts` | 27 | sim | sim |
| `MonsterInfo` | 16 | sim | sim |
| `QuestDifficultyInfo` | 16 | sim | sim |
| `SynthesisPackage` | 16 | sim | sim |
| `DressPointTooltipInfo` | 14 | **não** | **não** |
| `QuestGoalInfo` | 13 | sim | sim |
| `DressSimulatePromotion` | 12 | **não** | **não** |
| `RandomItemV2_Client` | 10 | **não** | **não** |
| `SynthesisItemClass` | 10 | sim | sim |
| `CouponShopItemInfo` | 8 | sim | sim |
| `DoublingScrollQuestInfo` | 6 | **não** | **não** |
| `SelectPackageRecipe` | 6 | **não** | **não** |
| `StoryGoalInfo` | 5 | sim | sim |
| `StoryLineSkipGroupInfo` | 5 | **não** | **não** |
| `ChainingQuestInfo` | 4 | **não** | **não** |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `ItemClassOverrideInfo` | 3 | sim | sim |
| `QuestInfo` | 3 | sim | sim |
| `CountryRestrictItemInfo` | 2 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 2 | **não** | **não** |
| `OpenDialogByItem` | 2 | **não** | **não** |
| `QuestCommonInfo` | 2 | **não** | **não** |
| `QuickCraftInfo` | 2 | **não** | **não** |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `CoreBoostQuestInfo` | 1 | **não** | **não** |
| `CouponShopVersionInfo` | 1 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 1 | **não** | **não** |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuestRestrictInfo` | 1 | **não** | **não** |
| `SelectGacha` | 1 | **não** | **não** |
| `StatusEffectGroupInfo` | 1 | sim | sim |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep1_vanguard` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 144 chaves em `heroes_text_english.txt` do NA com o conteúdo; 144 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep1-vanguarda`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_vanguard_knight` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
