# S3 EP10 — Claire (Astera)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 100.
- **Fases do NA neste conteúdo:** 1 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_claire`.
- **Mapas novos (BSP):** 1 (11.3 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 706 (143.7 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep10_claire` | Surprise Attack | Astera | 100 | 39 | sim | 1–4 | S3EP10_1&&!S4EP7 / S3EP10_1&&S4EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 39 = "Astera" (Lv. 100 - 105). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep10_claire_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep10_claire` | 657700 | `kill npc_claire general` | 1 | principal | 2600000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep10_claire` | 657701 | `weakpoint_break npc_claire general` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep10_claire` | 657702 | `claire_spear_break` | 5 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 17 linhas no NA para 2 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_claire` | `general` | Inquisitor Claire | **não** (só no NA) | **não** | `models/monster/claire/claire.mdl` (falta) | nv 100, HP 17875000, ATK 22000, DEF 21500 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 11 arquivos `.txt`, 55 eventos `AE_*` distintos; 11 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (11): `AE_ATTACH_ANIMATING_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_DETACH_ANIMATING_PROP`, `AE_MATE_TELEPORT_ENEMY`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_SCALE_BONE_ONCE`, `AE_WEAKPOINT_EVENT`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `claire` | 19 | ACT 8, COND 1, SCHED 1, TASK 9 | 15 | `CNPC_Claire`, `DT_ClaireArrowRain`, `DT_NPC_Claire` |

<details><summary>Símbolos de <code>claire</code> (19)</summary>

`ACT_CLAIRE_ATTACK_ARROW_STORM_BEGIN` `ACT_CLAIRE_ATTACK_ARROW_STORM_DURING` `ACT_CLAIRE_ATTACK_DASH_BEGIN2` `ACT_CLAIRE_ATTACK_DASH_DURING1` `ACT_CLAIRE_ATTACK_DASH_END` `ACT_CLAIRE_ATTACK_DASH_MID` `ACT_CLAIRE_ATTACK_DASH_RESTART` `ACT_CLAIRE_ATTACK_DASH_WAIT` `COND_CLAIRE_DASH` `SCHED_CLAIRE_DASH` `TASK_CLAIRE_DASH_MID_POINT` `TASK_CLAIRE_EVACUATE_BATTLE_FILED` `TASK_CLAIRE_EVACUATE_READY` `TASK_CLAIRE_FIND_PATH` `TASK_CLAIRE_FINISH` `TASK_CLAIRE_MID_ATTACK` `TASK_CLAIRE_RESTART_DASH` `TASK_CLAIRE_STAKEOUT` `TASK_CLAIRE_TELEPORT_CLOSEST_POINT_FROM_TARGET`

</details>

- ConVars de `claire`: `claire_animating_spear`, `claire_arrow`, `claire_arrow_start_height`, `claire_arrowstorm_avoid`, `claire_chain_arrow`, `claire_chain_arrow_attack_arrow_count`, `claire_chain_arrow_attack_arrow_radius`, `claire_chain_arrow_attack_cooltime`, `claire_chain_arrow_avoid`, `claire_dash_schedule_valid_interval`, `claire_explosion_spear_cooltime`, `claire_map_radius`, `claire_spear`, `claire_spear_break`, `claire_stakeout_interval`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_27a` | principal | 11.3 | falta | 763 | 45 | 2 |
| `4_05` | cita `claire` | 45.6 | falta | 482 | 50 | 3 |
| `4_09` | cita `claire` | 59.4 | falta | 1088 | 46 | 3 |
| `4_16` | cita `claire` | 13.8 | falta | 385 | 14 | 0 |
| `hw_s3_7` | evento/cutscene | 11.1 | falta | 713 | 31 | 0 |
| `hw_s3d` | evento/cutscene | 48.9 | falta | 882 | 57 | 0 |

- `3_27a`: pontos de spawn `boss_spawn`, `spawn_point_room1_knight`, `spawn_point_room1_templeknight`, `spawnpoint_actor_claire`, `spawnpoint_actor_claire1`, `spawnpoint_npc_player`; gatilhos `kill_story_trigger`, `trig_bgm_off`, `trig_bgm_on`, `trig_boss`, `trig_claire_end`, `trig_claire_start`, `trig_equal`, `trig_raid_teleport_assist`, `trig_start_cutscene`, `trig_teleport_01` e mais 11.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/claire` | 142 | 142 | 60.5 | — | 10 |
| `models/monster/claire` | 81 | 81 | 22.4 | 6 | — |
| `materials/models/armor/claire` | 36 | 36 | 20.1 | — | 6 |
| `models/armor/claire` | 192 | 192 | 15.3 | — | — |
| `materials/models/objects/m_raid` | 10 | 10 | 7.3 | — | — |
| `sound/cutscene/s3_ch3_ep2_claire_end` | 17 | 17 | 4.6 | — | — |
| `models/monster/playable` | 8 | 8 | 3.7 | 2 | — |
| `sound/cutscene/s3_ch3_ep2_claire_start` | 15 | 15 | 3.6 | — | — |
| `models/objects/m_raid` | 49 | 49 | 2.6 | 3 | — |
| `sound/monster/claire` | 20 | 20 | 1.2 | — | — |
| `materials/models/weapon/_monster` | 4 | 4 | 0.8 | — | — |
| `models/weapon/_monster` | 15 | 15 | 0.7 | 1 | — |
| `scaleform/npc_portrait` | 1 | 1 | 0.3 | — | — |
| `effects/monster/claire` | 44 | 44 | 0.2 | — | — |
| `scaleform/target_monster` | 3 | 3 | 0.2 | — | — |
| `scaleform/item_icon` | 16 | 16 | 0.1 | — | — |
| `models/clip` | 48 | 48 | 0.1 | — | — |
| `scaleform/emotion` | 1 | 1 | 0.0 | — | — |
| `scaleform/npc_small_portrait` | 1 | 1 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `expressions/monster/claire` | 2 | 2 | 0.0 | — | — |

- A lista é por nome (palavras `monster/claire`, `claire_` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 162 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 9 | arquivo novo |
| `scripts/animating_area_attack.txt` | 82 | mesclar no arquivo do 1.69 |
| `scripts/flashback_info.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 34 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 30 | mesclar no arquivo do 1.69 |
| `scripts/heropath/heropath_guide_common.txt` | 1 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 10 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 459 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 40 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 111 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 16 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 22 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 79 itens em `ItemClassInfo` do NA com `_claire` no nome: AVATAR_PACKAGE 21, AVATAR_BOOTS 6, AVATAR_GLOVES 6, AVATAR_HELM 6, AVATAR_PANTS 6, AVATAR_TUNIC 6, CASHITEM 6, BOOTS 4, GLOVES 4, HELM 4, PANTS 4, TUNIC 4, OBJECT 1, PATTERN 1.
- Já presentes no laboratório: 0.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 10 |
| CLOTH | man | 10 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`mate_create_claire (CASHITEM)`, `mate_create_claire_retrieve (CASHITEM)`, `randomitem_mate_claire_1t (CASHITEM)`, `randomitem_pattern_etc_claire (CASHITEM)`, `randomitem_pattern_etc_claire_cntw (CASHITEM)`, `select_package_avatar_claire_uni_cn (CASHITEM)`, `object_create_claire_beanbag (OBJECT)`, `pattern_etc_claire (PATTERN)`.

- Roupas de avatar: 51 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep10_claire` (8 itens): `combine_wpart1_lv100_macha_5_1`, `combine_wpart2_lv100_5_1`, `enchant_scroll[PREFIX:chaos]`, `enchant_scroll[PREFIX:illimitable]`, `enchant_scroll[PREFIX:meaningful]`, `enchant_scroll[PREFIX:objective]`, `enchant_scroll[PREFIX:weep]`, `enchant_scroll[SUFFIX:creed]`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 107 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 102 | **não** | **não** |
| `EquipItemInfo` | 83 | sim | sim |
| `ItemClassInfo` | 83 | sim | sim |
| `InventoryAvatarInfo` | 70 | **não** | **não** |
| `ItemClassRarityInfo` | 66 | **não** | **não** |
| `DressPointInfo` | 64 | **não** | **não** |
| `SelectPackageRecipe` | 61 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 51 | **não** | **não** |
| `CraftShopInfo` | 43 | sim | sim |
| `EqualQuestDifficulty` | 37 | **não** | **não** |
| `CouponShopItemInfo` | 34 | sim | sim |
| `SelectGachaRecipe_Client` | 31 | **não** | **não** |
| `CustomizeDefaultInfo` | 30 | sim | sim |
| `DressPointTooltipInfo` | 27 | **não** | **não** |
| `DyeableParts` | 24 | sim | sim |
| `RandomItemV2_Client` | 24 | **não** | **não** |
| `SkillInfo` | 22 | sim | sim |
| `QuestDifficultyInfo` | 20 | sim | sim |
| `SkillRankInfo` | 16 | sim | sim |
| `MateSkillRankInfo` | 14 | **não** | **não** |
| `SynthesisPackage` | 13 | sim | sim |
| `QuestGoalInfo` | 10 | sim | sim |
| `SynthesisItemClass` | 10 | sim | sim |
| `MonsterInfo` | 9 | sim | sim |
| `DressSimulatePromotion` | 6 | **não** | **não** |
| `AttendanceRaceReward` | 5 | **não** | **não** |
| `TitleGoalInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `QuestInfo` | 4 | sim | sim |
| `CountryRestrictItemInfo` | 3 | **não** | **não** |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `QuestCommonInfo` | 3 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 2 | **não** | **não** |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `StatusEffectGroupInfo` | 2 | sim | sim |
| `HeroPathProgressInfo` | 2 | **não** | **não** |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `CoreBoostQuestInfo` | 1 | **não** | **não** |
| `Emotion` | 1 | **não** | **não** |
| `EqualQuestInfo` | 1 | sim | sim |
| `FeatureMatrix` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `MailTradeCondition` | 1 | **não** | **não** |
| `MateInfo` | 1 | **não** | **não** |
| `ObjectInfo` | 1 | **não** | **não** |
| `PatternInfo` | 1 | sim | sim |
| `PatternInfoV2` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep10_claire` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 606 chaves em `heroes_text_english.txt` do NA com o conteúdo; 606 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.
- História `S3E10`: 20 linhas de história, 1745 chaves de texto. IDs: `S3E10_BETWEEN_M06_M07`, `S3E10_EX2_M01_INTRO`, `S3E10_EX2_M02_ANOTHER`, `S3E10_EX2_M03_RIVAL`, `S3E10_EX2_M04_ROCHEST`, `S3E10_EX2_S01_RUDEREK`, `S3E10_EX_M01_INTRO`, `S3E10_EX_M02_CRAZY`, `S3E10_EX_M03_HUNTER`, `S3E10_EX_M04_MEMORY`, `S3E10_M01_INTRO`, `S3E10_M02_ATTACK`, `S3E10_M03_DEATH`, `S3E10_M04_GODDESS`, `S3E10_M05_HERO`, `S3E10_M06_GEAS`, `S3E10_M07_CLIMAX`, `S3E10_M08_EPILOGUE`, `S3E10_S01_ELCLOUS`, `S3E10_S02_MACHA`.
  O roteiro (fases da história, condições, recompensas) é do servidor e precisa ser reescrito a partir desses textos.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep10-claire`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_claire` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
