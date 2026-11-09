# S4 EP10 — Spinos

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 120.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_spinos`.
- **Mapas novos (BSP):** 1 (33.7 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 230 (139.8 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep10_spinos` | False Confession | Sen Mag Forest | 120 | 45 | sim | 1–4 | S4EP10 | falta |

- **Região no quadro do barco (`QuestSet`):** 45 = "Sen Mag Forest" (Lv. 110 - {:maxlevel}). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep10_spinos` | 665200 | `kill npc_spinos general` | 1 | principal | 6400000 | 135800 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep10_spinos` | 665201 | `hit_count (?!(npc_mankind\|npc_prop_knight)).* .* 8` | 1 | bônus | 0 | 28800 | — |
| `quest_s4_ep10_spinos` | 665202 | `player_dead` | 1 | bônus | 0 | 11100 | — |
| `quest_s4_ep10_spinos` | 665203 | `kill npc_spinos general` | 1 | bônus | 0 | 0 | heorplus_stamp |

- `QuestDifficultyInfo`: 5 linhas no NA para 1 fases (dificuldades 1–6; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_spinos` | `general` | Spinos | **não** (só no NA) | **não** | `models/monster/spinos/spinos.mdl` (falta) | nv 120, HP 37180000, ATK 36850, DEF 45920 (3 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 5 arquivos `.txt`, 67 eventos `AE_*` distintos; 21 não existem em nenhum DLL do 1.69:
  - próprios do chefe (12): `AE_SPINOS_ANIMATINGATTACK_ADD_POSITION`, `AE_SPINOS_ANIMATINGATTACK_CLEAR_POSITIONS`, `AE_SPINOS_ANIMATINGATTACK_DESTROY_ATTACKS`, `AE_SPINOS_ANIMATINGATTACK_EXECUTE`, `AE_SPINOS_BIGWAVE_GIVE_DAMAGE`, `AE_SPINOS_BIGWAVE_HARDROCK_FIRE`, `AE_SPINOS_BIGWAVE_SOFTROCK_GATHER_SPAWN_INFO`, `AE_SPINOS_BIGWAVE_SOFTROCK_SPAWN_END`, `AE_SPINOS_BIGWAVE_SOFTROCK_SPAWN_START`, `AE_SPINOS_INTENSIVE_FIRE_SET_POSITION_FROM_ENTITY`, `AE_SPINOS_INTENSIVE_FIRE_START`, `AE_SPINOS_INTENSIVE_FIRE_STOP`;
  - genéricos do NA (9): `AE_FORCE_START_TOUCH_TRIGGER`, `AE_HIDE_AND_FREEZE_PLAYER`, `AE_IRUSAN_DISABLE_COLLISION_WITH_PLAYER`, `AE_IRUSAN_ENABLE_COLLISION_WITH_PLAYER`, `AE_MODIFY_HOLD_IMMUNE_GAUGE`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`, `AE_NPC_TELEPORT_TO_ENTITY`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `spinos` | 19 | AE 19 | 44 | — |

<details><summary>Símbolos de <code>spinos</code> (19)</summary>

`AE_SPINOS_ANIMATINGATTACK_ADD_POSITION` `AE_SPINOS_ANIMATINGATTACK_CLEAR_POSITIONS` `AE_SPINOS_ANIMATINGATTACK_DESTROY_ATTACKS` `AE_SPINOS_ANIMATINGATTACK_EXECUTE` `AE_SPINOS_BIGWAVE_GIVE_DAMAGE` `AE_SPINOS_BIGWAVE_HARDROCK_FIRE` `AE_SPINOS_BIGWAVE_SOFTROCK_GATHER_SPAWN_INFO` `AE_SPINOS_BIGWAVE_SOFTROCK_SPAWN_END` `AE_SPINOS_BIGWAVE_SOFTROCK_SPAWN_START` `AE_SPINOS_HEATSTROKE_STATUS_EFFECT_GRADE` `AE_SPINOS_HEATSTROKE_TRIGGER_DISABLE` `AE_SPINOS_HEATSTROKE_TRIGGER_ENABLE` `AE_SPINOS_INTENSIVE_FIRE_SET_CUSTOM_POSITION` `AE_SPINOS_INTENSIVE_FIRE_SET_POSITION_FROM_ENTITY` `AE_SPINOS_INTENSIVE_FIRE_START` `AE_SPINOS_INTENSIVE_FIRE_STOP` `AE_SPINOS_WATERDROP_GATHER_SPAWN_INFO` `AE_SPINOS_WATERDROP_SPAWN_END` `AE_SPINOS_WATERDROP_SPAWN_START`

</details>

- ConVars de `spinos`: `spinos_attack_3combo_transform`, `spinos_attack_bigwave_end`, `spinos_attack_bigwave_hardrock_projectile`, `spinos_attack_bigwave_projectile`, `spinos_attack_hero_5combo_teleport_start`, `spinos_attack_hero_bigwave_end`, `spinos_attack_hero_jump_start_02`, `spinos_attack_hero_jump_start_02_heatstroke`, `spinos_attack_hero_thunder_animating_start`, `spinos_attack_hero_thunder_wide`, `spinos_attack_jump_start`, `spinos_attack_jump_start_heatstroke`, `spinos_attack_quicksand_animating`, `spinos_attack_quicksand_animating_during_01`, `spinos_attack_rush_02`, `spinos_attack_tathlum_collide`, `spinos_bigwave_bunker_safe_zone_height`, `spinos_bigwave_bunker_safe_zone_x`, `spinos_bigwave_bunker_safe_zone_y`, `spinos_bigwave_hardrock_fire_target_candidates_count`, `spinos_bigwave_hardrock_spawn_candidates_count`, `spinos_bigwave_rock`, `spinos_bigwave_rock_fire_target_height`, `spinos_bigwave_rock_rotation_speed_max`, `spinos_bigwave_rock_rotation_speed_min` e mais 19.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_17` | principal | 33.7 | falta | 230 | 21 | 2 |

- `4_17`: pontos de spawn `spawnpoint_boss`, `spawnpoint_spinos`; gatilhos `boss_cam`, `trig_assist_bgm_change`, `trig_assist_boss`, `trig_bgm_change`, `trig_bgm_phase_2_change`, `trig_bigwave_end_spinos`, `trig_boss`, `trig_cam_boss`, `trig_cam_normal`, `trig_lock_wall_01` e mais 5.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/spinos` | 45 | 45 | 110.0 | — | 6 |
| `materials/models/weapon/_monster` | 4 | 4 | 13.3 | — | 1 |
| `models/monster/spinos` | 19 | 19 | 10.1 | 6 | — |
| `sound/monster/spinos` | 33 | 33 | 3.0 | — | — |
| `sound/cutscene/s4_ch1_ep10_spinos_start` | 1 | 1 | 1.3 | — | — |
| `models/weapon/_monster` | 9 | 9 | 0.6 | 2 | — |
| `effects/monster/spinos` | 96 | 96 | 0.6 | — | — |
| `scaleform/npc_portrait` | 2 | 2 | 0.5 | — | — |
| `scaleform/herojump_challenge` | 1 | 1 | 0.2 | — | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `scaleform/status_effect_icon` | 10 | 10 | 0.1 | — | — |
| `scaleform/client_portrait` | 1 | 1 | 0.0 | — | — |
| `scaleform/npc_small_portrait` | 2 | 2 | 0.0 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | 1 | — |
| `scaleform/item_icon` | 3 | 3 | 0.0 | — | — |
| `scaleform/shop_icon` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `spinos` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 169 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 76 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 58 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 137 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 61 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 58 | arquivo novo |
| `scripts/soundscapes.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/weapon_meleebase.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 18 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 3 itens em `ItemClassInfo` do NA com `_spinos` no nome: ETC 1, GARBAGE 1, RAREITEM 1.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`randomitem_sealed_power_spinos_ac (ETC)`, `randomitem_guaranteed_quest_s4_ep10_spinos (GARBAGE)`, `sealed_power_spinos (RAREITEM)`.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep10_spinos` (14 itens): `tuning_crystal_uaithne`, `sealed_power_spinos`, `combine_earring_lv120_uaitne`, `combine_wpart1_lv120_uaitne`, `combine_apart1_lower_lv120_uaitne`, `combinecraft_wpart2_lv120`, `combinecraft_wpart3_lv120`, `combinecraft_apart3_lv120`, `enchant_scroll[SUFFIX:contemplation]`, `enhance_elixir_s4ep7`, `jardin_steel`, `recipescroll_uaithne_lower`, `recipescroll_uaithne_earring`, `recipescroll_uaithne_sewing_lower`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 47 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 42 | **não** | **não** |
| `ChainingQuestInfo` | 10 | **não** | **não** |
| `HeroJumpMissionInfo` | 10 | **não** | **não** |
| `StatusEffectGroupInfo` | 10 | sim | sim |
| `SelectPackageRecipe` | 9 | **não** | **não** |
| `ItemRarityUpMaterialInfo` | 6 | **não** | **não** |
| `QuestDifficultyInfo` | 5 | sim | sim |
| `TitleGoalInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `ItemClassInfo` | 4 | sim | sim |
| `QuestGoalInfo` | 4 | sim | sim |
| `ShopInfo` | 4 | sim | sim |
| `CoreBoostQuestInfo` | 3 | **não** | **não** |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `ManufactureMaterialInfo` | 3 | sim | sim |
| `MonsterInfo` | 3 | sim | sim |
| `QuestRestrictInfo` | 3 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 3 | **não** | **não** |
| `CouponShopItemInfo` | 2 | sim | sim |
| `HeroJumpChallengeInfo` | 2 | **não** | **não** |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `HeroJumpRewardInfo` | 2 | **não** | **não** |
| `QuestGroupInfo` | 2 | **não** | **não** |
| `RareCoreItemInfo` | 2 | **não** | **não** |
| `WeeklyAchievementInfo` | 2 | **não** | **não** |
| `GuaranteedDropQuestInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `QuestCommonInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `QuickBulkRandomItemInfo` | 1 | **não** | **não** |
| `QuickBulkRandomItemRecipeInfo_Client` | 1 | **não** | **não** |
| `QuickQuestInfo` | 1 | **não** | **não** |
| `RandomItemV2_Client` | 1 | **não** | **não** |
| `StoryGoalInfo` | 1 | sim | sim |
| `WeeklyAchievementGoalInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s4_ep10_spinos` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 277 chaves em `heroes_text_english.txt` do NA com o conteúdo; 275 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep10-spinos`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_spinos` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
