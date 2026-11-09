# S3 EP11 — Agares

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 100.
- **Fases do NA neste conteúdo:** 1 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_agares`.
- **Mapas novos (BSP):** 1 (7.1 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 227 (48.4 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep11_agares` | Grave of Madness | Astera | 100 | 39 | sim | 1–4 | S3EP11&&!S4EP7 / S3EP11&&S4EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 39 = "Astera" (Lv. 100 - 105). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep11_agares_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep11_agares` | 658000 | `kill npc_agares general` | 1 | principal | 2600000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep11_agares` | 658001 | `weakpoint_break npc_agares general` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep11_agares` | 658002 | `armorbroken` | 5 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 17 linhas no NA para 2 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_agares` | `general` | Agares | **não** (só no NA) | **não** | `models/monster/agares/agares.mdl` (falta) | nv 100, HP 21450000, ATK 25000, DEF 25000 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 5 arquivos `.txt`, 56 eventos `AE_*` distintos; 22 não existem em nenhum DLL do 1.69:
  - próprios do chefe (17): `AE_AGARES_BREAK_DETACHED_PILLAR`, `AE_AGARES_CHANGE_ACTIVITY_PILLAR`, `AE_AGARES_CHECK_EQUIP_HAMMER`, `AE_AGARES_DEATHPATTERN_FIND_TARGET_OFF`, `AE_AGARES_DEATHPATTERN_FIND_TARGET_ON`, `AE_AGARES_DETACH_WEAPON`, `AE_AGARES_DUEL_MAKE_ANIMATING_PROP`, `AE_AGARES_DUEL_REMOVE_ANIMATING_PROP`, `AE_AGARES_FADE_IN`, `AE_AGARES_PILLARPATTERN_CHECK_AND_START`, `AE_AGARES_PILLARPATTERN_DESTROY_PROP_PILLAR`, `AE_AGARES_PILLARPATTERN_END`, `AE_AGARES_PILLARPATTERN_REMOVE_AGARES_STOP_MOVE`, `AE_AGARES_TARGET_KILL`, `AE_AGARES_TARGET_MOUNT`, `AE_AGARES_WEAPON_CONTROLLER`, `AE_AGARES_WORLDDROP_ACTIVATE`;
  - genéricos do NA (5): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_NPC_ATTACH_CAM`, `AE_NPC_DETACH_CAM`, `AE_NPC_SET_ATTACH_FOV`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `agares` | 33 | AE 18, COND 4, SCHED 4, TASK 7 | 15 | `CNPC_Agares`, `DT_NPC_Agares` |

<details><summary>Símbolos de <code>agares</code> (33)</summary>

`AE_AGARES_BREAK_DETACHED_PILLAR` `AE_AGARES_CHANGE_ACTIVITY_PILLAR` `AE_AGARES_CHECK_EQUIP_HAMMER` `AE_AGARES_DEATHPATTERN_FIND_TARGET_OFF` `AE_AGARES_DEATHPATTERN_FIND_TARGET_ON` `AE_AGARES_DETACH_WEAPON` `AE_AGARES_DUEL_MAKE_ANIMATING_PROP` `AE_AGARES_DUEL_REMOVE_ANIMATING_PROP` `AE_AGARES_FADE_IN` `AE_AGARES_FADE_OUT` `AE_AGARES_PILLARPATTERN_CHECK_AND_START` `AE_AGARES_PILLARPATTERN_DESTROY_PROP_PILLAR` `AE_AGARES_PILLARPATTERN_END` `AE_AGARES_PILLARPATTERN_REMOVE_AGARES_STOP_MOVE` `AE_AGARES_TARGET_KILL` `AE_AGARES_TARGET_MOUNT` `AE_AGARES_WEAPON_CONTROLLER` `AE_AGARES_WORLDDROP_ACTIVATE` `COND_AGARES_CALL_HAMMER` `COND_AGARES_PILLARPATTERN_END` `COND_AGARES_PILLARPATTERN_START` `COND_AGARES_PLAYER_DEADSCENE` `SCHED_AGARES_CALL_HAMMER` `SCHED_AGARES_PILLARPATTERN_END` `SCHED_AGARES_PILLARPATTERN_START` `SCHED_AGARES_PLAYER_DEADSCENE` `TASK_AGARES_CALL_HAMMER` `TASK_AGARES_PILLARPATTERN_END_BEGIN` `TASK_AGARES_PILLARPATTERN_END_END` `TASK_AGARES_PILLARPATTERN_START` `TASK_AGARES_PLAYER_DEADSCENE_END` `TASK_AGARES_PLAYER_DEADSCENE_PLAY` `TASK_AGARES_PLAYER_DEADSCENE_READY`

</details>

- ConVars de `agares`: `agares_animating`, `agares_attack_pillar_attack`, `agares_attack_strong_combo_end`, `agares_attack_strong_combo_snatch_success`, `agares_debug`, `agares_knock_back_heightspeed`, `agares_knock_back_magnitude`, `agares_lerp_bezier_weight`, `agares_lerp_exponent`, `agares_not_avoid`, `agares_projectile`, `agares_snatch_center_radius`, `agares_stopmove`, `agares_stopmove_sp`, `title_agares_extreme`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_28` | principal | 7.1 | falta | 239 | 21 | 2 |
| `struggle_tower_b` | cita `agares` | 62.3 | falta | 3145 | 70 | 0 |

- `3_28`: pontos de spawn `boss_spawn`, `spawnpoint_actor_agares`, `spawnpoint_npc_kill`; gatilhos `fog_trigger`, `kill_story_trigger`, `trig_agares_start`, `trig_bgm`, `trig_boss`, `trig_boss_bgm`, `trig_boss_bgm_off`, `trig_equal`, `trig_lock_1`, `trig_lock_break_1` e mais 7.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/agares` | 10 | 10 | 14.0 | — | 1 |
| `models/monster/agares` | 14 | 14 | 11.8 | 1 | — |
| `materials/models/weapon/_monster` | 12 | 12 | 7.3 | — | 1 |
| `models/monster/playable` | 8 | 8 | 4.5 | 2 | — |
| `materials/models/objects/m_struggle_tower` | 3 | 3 | 1.7 | — | — |
| `models/effects/mesh` | 4 | 4 | 1.5 | — | — |
| `sound/cutscene/s3_ep11_ex_agares` | 1 | 1 | 1.3 | — | — |
| `sound/monster/agares` | 22 | 22 | 1.2 | — | — |
| `models/weapon/_monster` | 60 | 60 | 1.1 | 1 | — |
| `scaleform/npc_background` | 2 | 2 | 1.0 | — | — |
| `models/objects/m_struggle_tower` | 4 | 4 | 1.0 | 1 | — |
| `scaleform/loading/banner` | 1 | 1 | 1.0 | — | — |
| `effects/monster/s3_agares` | 75 | 75 | 0.4 | — | — |
| `materials/worlds2/nature` | 2 | 2 | 0.3 | — | — |
| `scaleform/target_monster` | 3 | 3 | 0.2 | — | — |
| `models/editor/_anim` | 2 | 2 | 0.0 | — | — |
| `materials/effects` | 2 | 2 | 0.0 | — | — |
| `scaleform/item_icon` | 3 | 1 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `agares` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 129 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 8 | arquivo novo |
| `scripts/actionstate/common_state_vehicle.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 64 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 8 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 89 | mesclar no arquivo do 1.69 |
| `scripts/item_data.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/monster_actionstate/playable_monster_action_state_agares_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_aidan_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_arcana_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_balor_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_bear_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_brigit_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_claire_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_cromcruach_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_deathfreeze_arcbard_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_default_set.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_dullahan_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_eochaid_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_glasgavelen_2_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_gnoll_chieftain_new_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_gnoll_new_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_gnoll_warchief_scarredblack_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_goblin2_larken_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_goblin4_greed_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_guardian_ikrium_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_iset_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_kadan_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_kobold_chill_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_lughlamhfada2_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_macha_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_mankind_ingkells_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_mankind_silberin_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_marject_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_morbus_pestis_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_neamhain_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_ogre3_deathfreeze_glodarmor_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_ogre_blackhammer_playable.txt` | 1 | arquivo novo |
| `scripts/monster_actionstate/playable_monster_action_state_ogre_combat_shakal_playable.txt` | 1 | arquivo novo |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 2 itens em `ItemClassInfo` do NA com `_agares` no nome: CASHITEM 1, RAREITEM 1.
- Já presentes no laboratório: 0.

### Materiais, receitas e outros

`randomitem_agares_201903_enus (CASHITEM)`, `coupon_agares_201903_enus (RAREITEM)`.

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep11_agares` (8 itens): `spellbook_material_fomorbook_s3ep11`, `combine_apart1_upper_lv100_macha_5_1`, `combine_wpart4_lv100_5_1`, `enchant_scroll[PREFIX:chaos]`, `enchant_scroll[PREFIX:illimitable]`, `enchant_scroll[PREFIX:meaningful]`, `enchant_scroll[PREFIX:objective]`, `enchant_scroll[PREFIX:weep]`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 136 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 51 | **não** | **não** |
| `EqualQuestDifficulty` | 37 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 26 | **não** | **não** |
| `QuestDifficultyInfo` | 20 | sim | sim |
| `QuestGoalInfo` | 11 | sim | sim |
| `MonsterInfo` | 8 | sim | sim |
| `QuestInfo` | 4 | sim | sim |
| `TitleGoalInfo` | 4 | sim | sim |
| `TitleInfo` | 4 | sim | sim |
| `DoublingScrollQuestInfo` | 3 | **não** | **não** |
| `ItemClassInfo` | 3 | sim | sim |
| `QuestCommonInfo` | 3 | **não** | **não** |
| `QuestGroupInfo` | 3 | **não** | **não** |
| `SelectPackageRecipe` | 3 | **não** | **não** |
| `CraftShopInfo` | 2 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 2 | **não** | **não** |
| `QuickQuestInfo` | 2 | **não** | **não** |
| `StatusEffectGroupInfo` | 2 | sim | sim |
| `StoryLineSkipGroupInfo` | 2 | **não** | **não** |
| `ChainBattleInfo` | 1 | **não** | **não** |
| `ChainingQuestInfo` | 1 | **não** | **não** |
| `CoreBoostQuestInfo` | 1 | **não** | **não** |
| `CouponShopVersionInfo` | 1 | sim | sim |
| `EqualQuestInfo` | 1 | sim | sim |
| `EventNotify` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `InteractionInfo` | 1 | **não** | **não** |
| `MissionGuideMissionInfo` | 1 | **não** | **não** |
| `OpenDialogByItem` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `QuestRestrictInfo` | 1 | **não** | **não** |
| `RandomItemV2_Client` | 1 | **não** | **não** |
| `SkillInfo` | 1 | sim | sim |
| `StoryGoalInfo` | 1 | sim | sim |
| `StoryTagDisplayInfo` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep11_agares` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 45 chaves em `heroes_text_english.txt` do NA com o conteúdo; 45 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep11-agares`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_agares` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
