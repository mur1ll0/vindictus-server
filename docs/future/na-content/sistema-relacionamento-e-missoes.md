# Relacionamento com NPCs e missões de designação (`assignment_*`)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 1.
- **Fases do NA neste conteúdo:** 24.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** nenhuma (só variações de classes que o 1.69 já tem, ou conteúdo sem monstro próprio).
- **Mapas novos (BSP):** 0 (0.0 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 0 (0.0 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `assignment_guard_01` | Colhen Night Patrol Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_guard_02` | Colhen Night Patrol Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_guard_03` | Colhen Night Patrol Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_guard_04` | Colhen Night Patrol Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_guard_05` | Colhen Night Patrol Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_normal_guard` | Colhen Night Patrol Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_normal_recon` | Infiltration and Recon Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_normal_supply` | Basic Supply Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_normal_volunteer` | Town Support Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_recon_01` | Infiltration and Recon Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_recon_02` | Infiltration and Recon Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_recon_03` | Infiltration and Recon Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_recon_04` | Infiltration and Recon Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_recon_05` | Infiltration and Recon Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_supply_01` | Basic Supply Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_supply_02` | Basic Supply Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_supply_03` | Basic Supply Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_supply_04` | Basic Supply Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_supply_05` | Basic Supply Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_volunteer_01` | Town Support Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_volunteer_02` | Town Support Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_volunteer_03` | Town Support Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_volunteer_04` | Town Support Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |
| `assignment_volunteer_05` | Town Support Mission | Mission | 1 | 8000 | não | 1–1 | Relationship | falta |

- **Região no quadro do barco (`QuestSet`):** 8000 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `assignment_guard_01` | 658700 | `kill npc_gnoll raid_chieftain` | 1 | principal | 4200 | 0 | — |
| `assignment_guard_01` | 658701 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `assignment_guard_01` | 658702 | `assignment_lose` | 1 | principal | 0 | 0 | — |
| `assignment_guard_02` | 659200 | `kill npc_gnoll raid_chieftain` | 1 | principal | 4200 | 0 | — |
| `assignment_guard_02` | 659201 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `assignment_guard_02` | 659202 | `assignment_lose` | 1 | principal | 0 | 0 | — |
| `assignment_guard_03` | 659300 | `kill npc_gnoll raid_chieftain` | 1 | principal | 4200 | 0 | — |
| `assignment_guard_03` | 659301 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `assignment_guard_03` | 659302 | `assignment_lose` | 1 | principal | 0 | 0 | — |
| `assignment_guard_04` | 659400 | `kill npc_gnoll raid_chieftain` | 1 | principal | 4200 | 0 | — |
| `assignment_guard_04` | 659401 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `assignment_guard_04` | 659402 | `assignment_lose` | 1 | principal | 0 | 0 | — |
| `assignment_guard_05` | 659500 | `kill npc_gnoll raid_chieftain` | 1 | principal | 4200 | 0 | — |
| `assignment_guard_05` | 659501 | `hardcore_fail` | 1 | principal | 0 | 0 | — |
| `assignment_guard_05` | 659502 | `assignment_lose` | 1 | principal | 0 | 0 | — |
| `assignment_normal_guard` | 660900 | `kill npc_gnoll snowskin` | 1 | principal | 4200 | 0 | — |
| `assignment_normal_guard` | 660901 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_normal_recon` | 661000 | `kill npc_gnoll dimgray` | 1 | principal | 4200 | 0 | — |
| `assignment_normal_recon` | 661001 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_normal_supply` | 661100 | `kill npc_gnoll snowskin` | 1 | principal | 4200 | 0 | — |
| `assignment_normal_supply` | 661101 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_normal_volunteer` | 661200 | `kill npc_gnoll blackbreeze` | 1 | principal | 4200 | 0 | — |
| `assignment_normal_volunteer` | 661201 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_recon_01` | 658800 | `assignment_win` | 2 | principal | 4200 | 0 | — |
| `assignment_recon_01` | 658801 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_recon_02` | 660000 | `assignment_win` | 2 | principal | 4200 | 0 | — |
| `assignment_recon_02` | 660001 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_recon_03` | 660100 | `assignment_win` | 2 | principal | 4200 | 0 | — |
| `assignment_recon_03` | 660101 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_recon_04` | 660200 | `assignment_win` | 2 | principal | 4200 | 0 | — |
| `assignment_recon_04` | 660201 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_recon_05` | 660300 | `assignment_win` | 2 | principal | 4200 | 0 | — |
| `assignment_recon_05` | 660301 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_supply_01` | 658600 | `kill npc_gnoll snowskin` | 1 | principal | 4200 | 0 | — |
| `assignment_supply_01` | 658601 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_supply_02` | 659600 | `kill npc_gnoll snowskin` | 1 | principal | 4200 | 0 | — |
| `assignment_supply_02` | 659601 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_supply_03` | 659700 | `kill npc_gnoll snowskin` | 1 | principal | 4200 | 0 | — |
| `assignment_supply_03` | 659701 | `player_dead` | 1 | principal | 0 | 0 | — |
| `assignment_supply_04` | 659800 | `kill npc_gnoll snowskin` | 1 | principal | 4200 | 0 | — |

- `QuestDifficultyInfo`: 72 linhas no NA para 24 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_gnoll` | `raid_chieftain` | Gnoll Chieftain | sim | sim | `models/monster/gnoll_new/gnoll_chieftain_raid_new.mdl` (falta) | nv 19, HP 27720, ATK 4525, DEF 2343 (2 linhas) | 2 |
| `npc_gnoll` | `snowskin` | Foul Snowpaw | sim | sim | `models/monster/gnoll_new/gnoll_snowskin_new.mdl` (falta) | nv 8, HP 9030, ATK 3318, DEF 402 (1 linhas) | 1 |
| `npc_gnoll` | `dimgray` | Dim Gray | sim | sim | `models/monster/gnoll2/gnoll_everwhite.mdl` (já no 1.69) | nv 38, HP 26950, ATK 4525, DEF 2343 (1 linhas) | 1 |
| `npc_gnoll` | `blackbreeze` | Black Breeze | sim | sim | `models/monster/gnoll_new/gnoll_blackbreeze_new.mdl` (falta) | nv 34, HP 13860, ATK 3944, DEF 2028 (2 linhas) | 2 |

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `Emotion` | 2689 | **não** | **não** |
| `CouponShopItemInfo` | 1375 | sim | sim |
| `AssignmentStoryInfo` | 664 | **não** | **não** |
| `QuestDialogueVoice` | 376 | **não** | **não** |
| `AttendanceRaceReward` | 375 | **não** | **não** |
| `StoryGoalInfo` | 290 | sim | sim |
| `RelationshipAchieveInfo` | 281 | **não** | **não** |
| `MonsterRebalanceInfo` | 221 | **não** | **não** |
| `StoryLineInfo` | 182 | sim | sim |
| `LoadingBanner` | 171 | **não** | **não** |
| `TitleInfo` | 152 | sim | sim |
| `RelationshipExpInfo` | 112 | **não** | **não** |
| `FeatureMatrix` | 86 | sim | sim |
| `ItemClassInfo` | 79 | sim | sim |
| `RandomItemV2Recipe_Client` | 73 | **não** | **não** |
| `QuestDifficultyInfo` | 72 | sim | sim |
| `RelationshipAchieveReward` | 68 | **não** | **não** |
| `QuestGoalInfo` | 58 | sim | sim |
| `RelationshipPostfixNameInfo` | 55 | **não** | **não** |
| `GuideDialogText` | 52 | **não** | **não** |
| `SelectPackageRecipe` | 51 | **não** | **não** |
| `RelationshipSkillInfo` | 30 | **não** | **não** |
| `RelationshipCharacterCostume` | 28 | **não** | **não** |
| `EqualQuestInfo` | 24 | sim | sim |
| `QuestInfo` | 24 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 24 | **não** | **não** |
| `QuestCommonInfo` | 24 | **não** | **não** |
| `RelationshipGiftInfo` | 22 | **não** | **não** |
| `CharacterRestrictionInfo` | 19 | **não** | **não** |
| `RelationshipSkillPartnerInfo` | 16 | **não** | **não** |
| `AttendanceReturnFreeRewardInfo` | 15 | **não** | **não** |
| `ShopInfo` | 15 | sim | sim |
| `BattlePassMissionInfo` | 14 | **não** | **não** |
| `AssignmentGroupInfo` | 13 | **não** | **não** |
| `GuideItem` | 12 | **não** | **não** |
| `MonsterInfo` | 9 | sim | sim |
| `CouponShopVersionInfo` | 7 | sim | sim |
| `OpenDialogByItem` | 6 | **não** | **não** |
| `AttendanceReturnCashRewardInfo` | 5 | **não** | **não** |
| `CouponAlertInfo` | 5 | **não** | **não** |
| `SelectPackageMultipleInfo` | 5 | **não** | **não** |
| `EventNotifyV2ItemInfo` | 3 | **não** | **não** |
| `MissionGuideRewardInfo` | 3 | **não** | **não** |
| `RandomItemV2_Client` | 3 | **não** | **não** |
| `RelationshipKeywordInfo` | 3 | **não** | **não** |
| `BattlePassV2MissionEventInfo` | 3 | **não** | **não** |
| `BattlePassV2MissionInfo` | 3 | **não** | **não** |
| `AttendanceReward` | 2 | sim | sim |
| `GuideTypeInfo` | 2 | **não** | **não** |
| `HeroJumpGuideInfo` | 2 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `assignment_guard_01` | **nenhuma** |
| `assignment_guard_02` | **nenhuma** |
| `assignment_guard_03` | **nenhuma** |
| `assignment_guard_04` | **nenhuma** |
| `assignment_guard_05` | **nenhuma** |
| `assignment_normal_guard` | **nenhuma** |
| `assignment_normal_recon` | **nenhuma** |
| `assignment_normal_supply` | **nenhuma** |
| `assignment_normal_volunteer` | **nenhuma** |
| `assignment_recon_01` | **nenhuma** |
| `assignment_recon_02` | **nenhuma** |
| `assignment_recon_03` | **nenhuma** |
| `assignment_recon_04` | **nenhuma** |
| `assignment_recon_05` | **nenhuma** |
| `assignment_supply_01` | **nenhuma** |
| `assignment_supply_02` | **nenhuma** |
| `assignment_supply_03` | **nenhuma** |
| `assignment_supply_04` | **nenhuma** |
| `assignment_supply_05` | **nenhuma** |
| `assignment_volunteer_01` | **nenhuma** |
| `assignment_volunteer_02` | **nenhuma** |
| `assignment_volunteer_03` | **nenhuma** |
| `assignment_volunteer_04` | **nenhuma** |
| `assignment_volunteer_05` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
3. **Código nativo:** nenhuma classe nova; conferir só os eventos `AE_*` da seção 3 que o 1.69 não conhece.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
