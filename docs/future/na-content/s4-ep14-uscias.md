# S4 EP14 — Uscias

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 125.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_uscias`.
- **Mapas novos (BSP):** 1 (50.2 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 488 (275.8 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s4_ep14_uscias` | Where Earth Meets Sky | The Forgotten Land | 125 | 47 | sim | 1–4 | S4EP14 | falta |

- **Região no quadro do barco (`QuestSet`):** 47 = "The Forgotten Land" (Lv 125). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s4_ep14_uscias` | 666500 | `kill npc_uscias general` | 1 | principal | 6400000 | 142300 | slayer_stamp_limit>slayer_stamp |
| `quest_s4_ep14_uscias` | 666501 | `armorbroken` | 5 | bônus | 0 | 28800 | — |
| `quest_s4_ep14_uscias` | 666502 | `player_dead` | 1 | bônus | 0 | 11100 | — |
| `quest_s4_ep14_uscias` | 666503 | `kill npc_uscias general` | 1 | bônus | 0 | 0 | heorplus_stamp |

- `QuestDifficultyInfo`: 5 linhas no NA para 1 fases (dificuldades 1–6; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_uscias` | `general` | Uscias | **não** (só no NA) | **não** | `models/monster/uscias/uscias.mdl` (falta) | nv 125, HP 55927790, ATK 44900, DEF 54120 (3 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 9 arquivos `.txt`, 82 eventos `AE_*` distintos; 17 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (17): `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_ATTACH_MAIN_WEAPON`, `AE_BARBARIAN_ATTACH_MAIN_WEAPON`, `AE_DETACH_ANIMATING_PROP`, `AE_DETACH_MAIN_WEAPON`, `AE_END_GUARD`, `AE_EQUIP_NEW_MAIN_WEAPON`, `AE_FLEX_SET_BLINK_ENABLE`, `AE_MODIFY_HOLD_IMMUNE_GAUGE`, `AE_MORGANT_TRANSFORM_SWORD`, `AE_MORGANT_UNTRANSFORM_SWORD`, `AE_SCALE_BONE_ONCE`, `AE_SET_ACCESSORY_VISIBLE`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`, `AE_WEAPON_PLAY_SEQUENCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `uscias` | 0 | — | 2 | — |

- ConVars de `uscias`: `cc_uscias_on_end_ending_cutscene`, `trig_end_uscias`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `4_22` | principal | 50.2 | falta | 204 | 11 | 2 |

- `4_22`: pontos de spawn `spawnpoint_actor_uscias`, `spawnpoint_boss`; gatilhos `trig_assist_boss`, `trig_boss_uscias`, `trig_bosscam`, `trig_end_uscias`, `trig_lock_wall_01`, `trig_start_uscias`, `trig_teleport_restart`, `trigger_skip_cutscene_part_A_uscias`, `trigger_skip_cutscene_part_B_uscias`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/uscias` | 82 | 82 | 188.9 | — | 8 |
| `materials/models/weapon/_monster` | 6 | 6 | 45.3 | — | 1 |
| `models/monster/uscias` | 52 | 52 | 27.1 | 14 | — |
| `sound/monster/uscias` | 67 | 67 | 5.5 | — | — |
| `materials/effects` | 6 | 6 | 2.0 | — | — |
| `sound/cutscene/s4_ch1_ep14_uscias_start` | 1 | 1 | 1.9 | — | — |
| `effects/monster/uscias` | 192 | 192 | 1.6 | — | — |
| `materials/effects/ey_test` | 16 | 16 | 1.1 | — | — |
| `models/weapon/_monster` | 4 | 4 | 1.0 | 1 | — |
| `sound/cutscene/s4_ch1_ep14_uscias_end` | 2 | 2 | 0.9 | — | — |
| `scaleform/herojump_challenge` | 1 | 1 | 0.2 | — | — |
| `scaleform/status_effect_icon` | 21 | 21 | 0.1 | — | — |
| `models/editor/_anim` | 2 | 2 | 0.1 | 2 | — |
| `scaleform/target_monster` | 1 | 1 | 0.1 | — | — |
| `scaleform/item_icon` | 5 | 5 | 0.0 | — | — |
| `models/weapon/_subweapon` | 25 | 25 | 0.0 | 5 | — |
| `expressions/monster/uscias` | 2 | 2 | 0.0 | — | — |
| `scaleform/shop_icon` | 2 | 2 | 0.0 | — | — |
| `scripts/monster` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `uscias` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 374 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 217 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 6 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 81 | mesclar no arquivo do 1.69 |
| `scripts/monster/uscias.txt` | 10 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 316 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 110 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 277 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 63 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 3 itens em `ItemClassInfo` do NA com `_uscias` no nome: ETC 1, GARBAGE 1, RAREITEM 1.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`randomitem_sealed_power_uscias_ac (ETC)`, `randomitem_guaranteed_quest_s4_ep14_uscias (GARBAGE)`, `sealed_power_uscias (RAREITEM)`.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s4_ep14_uscias` (15 itens): `tuning_crystal_uaithne`, `sealed_power_uscias`, `combine_belt_lv125_eriu`, `combine_wpart1_lv125_eriu`, `combine_apart1_upper_lv125_eriu`, `combinecraft_wpart3_lv125`, `combinecraft_wpart4_lv125`, `combinecraft_apart4_lv125`, `enchant_scroll[PREFIX:eternal]`, `enchant_scroll[PREFIX:withered]`, `enhance_elixir_s4ep7`, `tarian_steel`, `recipescroll_eriu_upper`, `recipescroll_eriu_belt`, `recipescroll_eriu_sewing_upper`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `MonsterDropKeyItemInfo` | 45 | **não** | **não** |
| `StatusEffectGroupInfo` | 34 | sim | sim |
| `QuestGroupComponent` | 21 | **não** | **não** |
| `BattlePassV2MissionEventInfo` | 12 | **não** | **não** |
| `ItemRarityUpMaterialInfo` | 6 | **não** | **não** |
| `QuestDifficultyInfo` | 5 | sim | sim |
| `TitleGoalInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `ChainingQuestInfo` | 4 | **não** | **não** |
| `ItemClassInfo` | 4 | sim | sim |
| `QuestGoalInfo` | 4 | sim | sim |
| `WeeklyAchievementInfo` | 4 | **não** | **não** |
| `CoreBoostQuestInfo` | 3 | **não** | **não** |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `ManufactureMaterialInfo` | 3 | sim | sim |
| `MonsterInfo` | 3 | sim | sim |
| `QuestRestrictInfo` | 3 | **não** | **não** |
| `SelectPackageRecipe` | 3 | **não** | **não** |
| `ShopInfo` | 3 | sim | sim |
| `HeroJumpRecommendQuestInfo` | 2 | **não** | **não** |
| `QuestGroupInfo` | 2 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 2 | **não** | **não** |
| `RareCoreItemInfo` | 2 | **não** | **não** |
| `CouponShopItemInfo` | 1 | sim | sim |
| `GuaranteedDropQuestInfo` | 1 | **não** | **não** |
| `HeroJumpChallengeInfo` | 1 | **não** | **não** |
| `HeroJumpRewardInfo` | 1 | **não** | **não** |
| `HeroJumpSmartTipInfo` | 1 | **não** | **não** |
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
| `quest_s4_ep14_uscias` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 133 chaves em `heroes_text_english.txt` do NA com o conteúdo; 133 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s4-ep14-uscias`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_uscias` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
