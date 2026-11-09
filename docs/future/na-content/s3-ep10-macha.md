# S3 EP10 — Macha (Astera)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 100.
- **Fases do NA neste conteúdo:** 1 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_macha`.
- **Mapas novos (BSP):** 2 (61.1 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 1213 (302.0 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep10_macha` | Red Stigma | Astera | 100 | 39 | sim | 1–4 | S3EP10_3&&!S4EP7 / S3EP10_3&&S4EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 39 = "Astera" (Lv. 100 - 105). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep10_macha_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep10_macha` | 657900 | `kill npc_macha general` | 1 | principal | 2600000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep10_macha` | 657901 | `weakpoint_break npc_macha general` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep10_macha` | 657902 | `player_dead` | 1 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 17 linhas no NA para 2 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_macha` | `general` | Macha | **não** (só no NA) | **não** | `models/monster/macha/macha.mdl` (falta) | nv 100, HP 17875000, ATK 24000, DEF 22500 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 8 arquivos `.txt`, 73 eventos `AE_*` distintos; 23 não existem em nenhum DLL do 1.69:
  - próprios do chefe (7): `AE_MACHA_ACTIVATE_REFLECT_SWORD_TO_PLAYERS`, `AE_MACHA_ACTIVATE_SWORD_SHIELD`, `AE_MACHA_CREATE_HAMMER`, `AE_MACHA_DEACTIVATE_REFLECT_SWORD_TO_PLAYERS`, `AE_MACHA_DEACTIVATE_SWORD_SHIELD`, `AE_MACHA_REMOVE_HAMMER`, `AE_MACHA_SET_STATUS_EFFECT_TO_PLAYERS`;
  - genéricos do NA (16): `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_DETACH_ANIMATING_PROP`, `AE_DISABLE_HITBOXES_BY_NAME`, `AE_NPC_ATTACH_CAM`, `AE_NPC_CHANGE_WEAPON_SKIN`, `AE_NPC_DETACH_CAM`, `AE_REMOVE_ANIMATING_AREA_ATTACK`, `AE_RESTORE_DISABLED_HITBOXES`, `AE_SCALE_BONE_ONCE`, `AE_SCALE_BONE_ONCE_ONLY`, `AE_WEAKPOINT_EVENT`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `macha` | 17 | ACT 2, AE 11, COND 1, SCHED 1, TASK 2 | 29 | `CNPC_Macha`, `DT_NPC_MACHA` |

<details><summary>Símbolos de <code>macha</code> (17)</summary>

`ACT_MACHA_COUNTER_PROJECTILE_FAIL` `ACT_MACHA_COUNTER_PROJECTILE_FAIL_STANDUP` `AE_EPONA_LAUNCH_MACHA_SWORD` `AE_EPONA_SUMMON_MACHA_SWORD` `AE_MACHA_ACTIVATE_REFLECT_SWORD_TO_PLAYERS` `AE_MACHA_ACTIVATE_SWORD_SHIELD` `AE_MACHA_CREATE_HAMMER` `AE_MACHA_CREATE_SWORD` `AE_MACHA_DEACTIVATE_REFLECT_SWORD_TO_PLAYERS` `AE_MACHA_DEACTIVATE_SWORD_SHIELD` `AE_MACHA_REMOVE_HAMMER` `AE_MACHA_SET_STATUS_EFFECT_TO_PLAYERS` `AE_MACHA_SET_STATUS_TO_SELF` `COND_MACHA_COUNTER_PROJECTILE_FAIL` `SCHED_MACHA_COUNTER_PROJECTILE_FAIL` `TASK_MACHA_COUNTER_PROJECTILE_FAIL` `TASK_MACHA_COUNTER_PROJECTILE_FAIL_STANDUP`

</details>

- ConVars de `macha`: `macha_additional_gave_damage_ratio_lv1`, `macha_additional_gave_damage_ratio_lv2`, `macha_additional_gave_damage_ratio_lv3`, `macha_additional_take_damage_ratio_lv1`, `macha_additional_take_damage_ratio_lv2`, `macha_additional_take_damage_ratio_lv3`, `macha_counter_projectile`, `macha_counter_projectile_player_angle`, `macha_counter_reflection_shield_radius`, `macha_create_wing`, `macha_cutscene_part_under_time`, `macha_destory_projectile`, `macha_end_cutscene_under`, `macha_minigame_win`, `macha_special_avoid`, `macha_start_cutscene_under`, `macha_stone_statue`, `macha_stone_statue_z_position`, `macha_sword`, `macha_sword_endpoint`, `macha_sword_player`, `macha_sword_reflection`, `macha_sword_shower`, `macha_sword_shower_angle`, `macha_sword_shower_falling_time` e mais 4.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_27c` | principal | 35.1 | falta | 271 | 31 | 2 |
| `3_27c_story` | principal | 25.9 | falta | 203 | 25 | 0 |
| `3_27b` | cita `macha` | 47.5 | falta | 1190 | 31 | 2 |
| `3_27b_story` | cita `macha` | 45.2 | falta | 1124 | 17 | 0 |
| `4_05` | cita `macha` | 45.6 | falta | 482 | 50 | 3 |
| `ft_c` | cita `macha` | 31.2 | falta | 795 | 33 | 2 |
| `hw_s3_8` | evento/cutscene | 26.5 | falta | 225 | 27 | 0 |
| `hw_s3d` | evento/cutscene | 48.9 | falta | 882 | 57 | 0 |
| `w_boss04_story` | cita `macha` | 25.9 | falta | 587 | 66 | 0 |

- `3_27c`: pontos de spawn `boss_spawn`, `spawnpoint_actor_ceara`, `spawnpoint_actor_macha`, `spawnpoint_actor_macha2`, `spawnpoint_actor_macha3`, `spawnpoint_npc_player`, `spawnpoint_npc_player2`; gatilhos `trig_bgm_under`, `trig_boss`, `trig_break_floor_2F`, `trig_equal`, `trig_freeze`, `trig_macha_during`, `trig_macha_end`, `trig_macha_start`, `trig_minimap_b`, `trig_minimap_c` e mais 8.
- `3_27c_story`: pontos de spawn `boss_spawn`, `spawnpoint_actor_ceara`, `spawnpoint_actor_macha`, `spawnpoint_actor_macha2`, `spawnpoint_actor_macha3`, `spawnpoint_npc_player`, `spawnpoint_npc_player2`; gatilhos `trig_boss`, `trig_break_floor_2F`, `trig_freeze`, `trig_macha_during`, `trig_macha_end`, `trig_macha_start`, `trig_minimap_b`, `trig_start_cutscene`, `trig_test`, `trigger_skip_cutscene` e mais 3.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/armor/macha` | 73 | 73 | 38.2 | — | 10 |
| `materials/models/weapon/pike` | 4 | 4 | 24.0 | — | 1 |
| `models/monster/macha` | 42 | 42 | 23.5 | 4 | — |
| `sound/cutscene/s3_ch3_ep2_macha_end` | 54 | 54 | 19.5 | — | — |
| `materials/models/weapon/arc` | 4 | 4 | 16.0 | — | 1 |
| `materials/models/monster/macha` | 47 | 47 | 15.3 | — | 2 |
| `models/armor/macha` | 172 | 172 | 12.2 | — | — |
| `materials/models/weapon/lance` | 4 | 4 | 12.0 | — | 1 |
| `materials/models/armor/macha_avatar` | 28 | 28 | 11.0 | — | 6 |
| `materials/models/weapon/hasta` | 8 | 8 | 10.7 | — | 2 |
| `materials/models/weapon/claymore` | 4 | 4 | 5.7 | — | 1 |
| `materials/models/weapon/_monster` | 23 | 23 | 5.6 | — | 6 |
| `sound/cutscene/s3_ch3_ep2_elculous_strong_end` | 19 | 19 | 5.2 | — | — |
| `sound/cutscene/s3_ch3_ep2_macha_start` | 31 | 31 | 4.0 | — | — |
| `materials/models/weapon/blaster` | 6 | 6 | 4.0 | — | — |
| `sound/monster/macha` | 42 | 42 | 3.9 | — | — |
| `sound/cutscene/s3_ch3_ep2_macha_during` | 15 | 15 | 3.6 | — | — |
| `materials/models/weapon/orientalblade` | 4 | 4 | 3.3 | — | 1 |
| `models/weapon/_monster` | 59 | 59 | 3.2 | 6 | — |
| `materials/models/weapon/heavycannon` | 4 | 4 | 2.8 | — | 1 |
| `models/weapon/orientalblade` | 8 | 8 | 2.7 | 2 | — |
| `materials/models/weapon/whip` | 6 | 6 | 2.7 | — | — |
| `materials/models/weapon/manarevolver` | 3 | 3 | 2.7 | — | — |
| `materials/models/weapon/battleglaive` | 3 | 3 | 2.7 | — | — |
| `materials/models/weapon/bow` | 3 | 3 | 2.7 | — | — |
| `materials/models/weapon/dualblade` | 3 | 3 | 2.7 | — | — |
| `materials/models/weapon/pillar` | 3 | 3 | 2.7 | — | — |
| `models/weapon/soulblade` | 4 | 4 | 2.4 | 1 | — |
| `materials/models/weapon/orbis` | 4 | 4 | 2.0 | — | 1 |
| `models/objects/w_boss` | 4 | 4 | 1.9 | — | — |
| `models/rear/macha_wing` | 16 | 16 | 1.9 | — | — |
| `models/weapon/dualblade` | 4 | 4 | 1.8 | — | — |
| `models/armor/macha_avatar` | 58 | 58 | 1.8 | 2 | — |
| `models/weapon/lance` | 4 | 4 | 1.7 | 1 | — |
| `materials/models/weapon/swordspear` | 5 | 5 | 1.7 | — | — |
| `materials/models/weapon/crossgun` | 3 | 3 | 1.7 | — | — |
| `models/weapon/swordspear` | 4 | 4 | 1.6 | 1 | — |
| `models/monster/elculous_strong` | 5 | 5 | 1.5 | — | — |
| `models/weapon/arc` | 4 | 4 | 1.5 | 1 | — |
| `models/weapon/crossgun` | 9 | 9 | 1.4 | — | — |
| `models/weapon/dualknife` | 12 | 12 | 1.4 | 3 | — |
| `materials/models/weapon/dualknife` | 3 | 3 | 1.3 | — | — |
| `models/weapon/heavycannon` | 4 | 4 | 1.2 | 1 | — |
| `models/monster/playable` | 2 | 2 | 1.2 | 1 | — |
| `models/weapon/pike` | 4 | 4 | 1.1 | 1 | — |

_Mais 60 pastas menores omitidas (392 arquivos)._

- A lista é por nome (palavras `monster/macha`, `_macha` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 120 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 10 | arquivo novo |
| `scripts/actionstate/common_state_vehicle.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/animating_area_attack.txt` | 67 | mesclar no arquivo do 1.69 |
| `scripts/flashback_info.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 140 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 73 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_items.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/grandtarges.txt` | 1 | arquivo novo |
| `scripts/heropath/heropath_guide_common.txt` | 1 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 15 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 281 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 72 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 52 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 102 | arquivo novo |
| `scripts/weapon_arc.txt` | 2 | arquivo novo |
| `scripts/weapon_bastardsword.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_battleaxe.txt` | 2 | arquivo novo |
| `scripts/weapon_battleglaive.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_blaster.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_blute.txt` | 2 | arquivo novo |
| `scripts/weapon_bow.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_claymore.txt` | 2 | arquivo novo |
| `scripts/weapon_crest.txt` | 2 | arquivo novo |
| `scripts/weapon_crossgun.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/weapon_draker.txt` | 2 | arquivo novo |
| `scripts/weapon_dualblade.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_dualknife.txt` | 6 | arquivo novo |
| `scripts/weapon_dualspear.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_dualsword.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_greatsword.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_hammer.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_hasta.txt` | 2 | arquivo novo |
| `scripts/weapon_heavycannon.txt` | 2 | arquivo novo |
| `scripts/weapon_katamadhar.txt` | 2 | arquivo novo |
| `scripts/weapon_lance.txt` | 2 | arquivo novo |
| `scripts/weapon_longblade.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_longsword.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/weapon_manarevolver.txt` | 2 | arquivo novo |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 170 itens em `ItemClassInfo` do NA com `_macha` no nome: WEAPON 43, COMBINE_PART 27, RAREITEM 19, AVATAR_PACKAGE 10, CASHITEM 8, BOOTS 6, GLOVES 6, HELM 6, PANTS 6, TUNIC 6, AVATAR_BOOTS 5, AVATAR_GLOVES 5, AVATAR_HELM 5, AVATAR_PANTS 5, AVATAR_TUNIC 5, RECIPESCROLL 4, GRANDTARGE 1, LARGESHIELD 1, PATTERN 1, SHIELD 1.
- Já presentes no laboratório: 1.

### Armas das classes que o laboratório suporta

| Item | Nome (NA) | `EquipClass` | Classe (NA) | Nível | ATK | MATK | `CostumeType` | Modelo (`scripts/weapon_<tipo>.txt` do NA) | Item já no laboratório |
|---|---|---|---|---|---|---|---|---|---|
| `largeshield_macha` | Astera Large Shield | LARGESHIELD | fiona | 100 | 0 | 0 | 75 | — | não |
| `smallshield_macha` | Astera Small Shield | SHIELD | fiona | 100 | 0 | 0 | 74 | — | não |
| `bastardsword_macha` | Astera Bastard Sword | BASTARDSWORD | delia | 100 | 18800 | 18800 | 47 | `models/weapon/bastardsword/bastardsword_macha.mdl` (falta) | não |
| `battleglaive_macha` | Astera Glaive | BATTLEGLAIVE | lynn | 100 | 18800 | 18800 | 10008 | `models/weapon/battleglaive/battleglaive_macha.mdl` (falta) | não |
| `blaster_macha` | Astera Cestus | BLASTER | kalok | 100 | 18800 | 18800 | 20010 | `models/weapon/blaster/blaster_macha.mdl` (falta) | não |
| `bow_macha` | Astera Bow | BOW | kay | 100 | 18800 | 18800 | 10011 | `models/weapon/bow/bow_macha.mdl` (falta) | não |
| `crossgun_macha` | Astera Cross Gun | CROSSGUN | kay | 100 | 18800 | 18800 | 20010 | `models/weapon/crossgun/crossgun_macha.mdl` (falta) | não |
| `draker_macha` | Astera Dragonspine | DRAKER | miri | 100 | 18800 | 18800 | 35 | `models/weapon/draker/draker_macha.mdl` (falta) | sim |
| `dualblade_macha` | Astera Twin Chainblades | DUALBLADE | vella | 100 | 18800 | 18800 | 20010 | `models/weapon/dualblade/dualblade_macha.mdl` (falta) | não |
| `dualspear_macha` | Astera Twin Spears | DUALSPEAR | lethita | 100 | 18800 | 18800 | 20009 | `models/weapon/dualspear/dualspear_macha.mdl` (falta) | não |
| `dualsword_macha` | Astera Twin Swords | DUALSWORD | dualsword | 100 | 18800 | 18800 | 10010 | `models/weapon/dualsword/dualsword_macha.mdl` (falta) | não |
| `greatsword_macha` | Astera Greatsword | GREATSWORD | hurk | 100 | 18800 | 18800 | 10013 | `models/weapon/greatsword/greatsword_macha.mdl` (falta) | não |
| `longblade_macha` | Astera Spellsword | LONGBLADE | arisha | 100 | 18800 | 18800 | 10045 | `models/weapon/longblade/longblade_macha.mdl` (falta) | não |
| `longhammer_macha` | Astera Long Hammer | HAMMER | fiona | 100 | 18800 | 18800 | 20010 | `models/weapon/hammer/hammer_macha.mdl` (falta) | não |
| `longsword_macha` | Astera Longsword | LONGSWORD | fiona | 100 | 18800 | 18800 | 10010 | `models/weapon/longsword/longsword_macha.mdl` (falta) | não |
| `phantomdagger_macha` | Astera Phantom Dagger | PHANTOMDAGGER | hagie | 100 | 18800 | 18800 | 10047 | `models/weapon/phantomdagger/phantomdagger_macha.mdl` (falta) | não |
| `pillar_macha` | Astera Battle Pillar | PILLAR | kalok | 100 | 18800 | 18800 | 10011 | `models/weapon/pillar/pillar_macha.mdl` (falta) | não |
| `scythe_macha` | Astera Scythe | SCYTHE | evy | 100 | 18800 | 18800 | 20009 | `models/weapon/scythe/scythe_macha.mdl` (falta) | não |
| `staff_macha` | Astera Staff | STAFF | evy | 100 | 18800 | 18800 | 10010 | `models/weapon/staff/staff_macha.mdl` (falta) | não |

- O modelo de cada arma vem do bloco do `CostumeType` no script da arma; esse bloco também precisa ser mesclado no script do 1.69.

- Armas de tipos que o 1.69 não tem (26), só depois da classe ou da segunda arma: `arc_macha (ARC)`, `battleaxe_macha (BATTLEAXE)`, `blute_macha (BLUTE)`, `claymore_macha (CLAYMORE)`, `claymore_macha_greenflame_2024 (CLAYMORE)`, `claymore_macha_redflame_2024 (CLAYMORE)`, `crest_macha (CREST)`, `dualknife_macha (DUALKNIFE)`, `dualknife_macha_greenflame_2024 (DUALKNIFE)`, `dualknife_macha_redflame_2024 (DUALKNIFE)`, `hasta_macha (HASTA)`, `heavycannon_macha (HEAVYCANNON)`, `katamadhar_macha (KATAMADHAR)`, `katamadhar_macha_test (KATAMADHAR)`, `lance_macha (LANCE)`, `manarevolver_macha (MANAREVOLVER)`, `orbis_macha (ORBIS)`, `orientalblade_macha (ORIENTALBLADE)`, `pike_macha (PIKE)`, `pike_macha_greenflame_2024 (PIKE)`, `pike_macha_redflame_2024 (PIKE)`, `rapier_macha (RAPIER)`, `soulblade_macha (SOULBLADE)`, `swordspear_macha (SWORDSPEAR)`, `teide_macha (TEIDE)`, `whip_macha (WHIP)`.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 20 |
| CLOTH | man | 5 |
| PLATE_ARMOR | all | 5 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`dancing_pipe_201903_macha (CASHITEM)`, `randomitem_macha_event_enus (CASHITEM)`, `randomitem_macha_wing_rare_cashback (CASHITEM)`, `randomitem_pattern_etc_macha (CASHITEM)`, `randomitem_pattern_etc_macha_cntw (CASHITEM)`, `select_package_avatar_macha_rare_female_enus (CASHITEM)`, `select_package_avatar_macha_rare_female_zhtw (CASHITEM)`, `select_package_macha_ts (CASHITEM)`, `combine_apart1_foot_lv100_macha (COMBINE_PART)`, `combine_apart1_foot_lv100_macha_5_1 (COMBINE_PART)`, `combine_apart1_foot_lv100_macha_tooltip (COMBINE_PART)`, `combine_apart1_hand_lv100_macha (COMBINE_PART)`, `combine_apart1_hand_lv100_macha_5_1 (COMBINE_PART)`, `combine_apart1_hand_lv100_macha_tooltip (COMBINE_PART)`, `combine_apart1_head_lv100_macha (COMBINE_PART)`, `combine_apart1_head_lv100_macha_5_1 (COMBINE_PART)`, `combine_apart1_head_lv100_macha_tooltip (COMBINE_PART)`, `combine_apart1_lower_lv100_macha (COMBINE_PART)`, `combine_apart1_lower_lv100_macha_5_1 (COMBINE_PART)`, `combine_apart1_lower_lv100_macha_tooltip (COMBINE_PART)`, `combine_apart1_upper_lv100_macha (COMBINE_PART)`, `combine_apart1_upper_lv100_macha_5_1 (COMBINE_PART)`, `combine_apart1_upper_lv100_macha_tooltip (COMBINE_PART)`, `combine_grandtarge_lv100_macha (COMBINE_PART)`, `combine_grandtarge_lv100_macha_5_1 (COMBINE_PART)`, `combine_grandtarge_lv100_macha_tooltip (COMBINE_PART)`, `combine_lshieldpart1_lv100_macha (COMBINE_PART)`, `combine_lshieldpart1_lv100_macha_5_1 (COMBINE_PART)`, `combine_lshieldpart1_lv100_macha_tooltip (COMBINE_PART)`, `combine_shieldpart1_lv100_macha (COMBINE_PART)`, `combine_shieldpart1_lv100_macha_5_1 (COMBINE_PART)`, `combine_shieldpart1_lv100_macha_tooltip (COMBINE_PART)`, `combine_wpart1_lv100_macha (COMBINE_PART)`, `combine_wpart1_lv100_macha_5_1 (COMBINE_PART)`, `combine_wpart1_lv100_macha_tooltip (COMBINE_PART)`, `grandtarge_macha (GRANDTARGE)`, `pattern_etc_macha (PATTERN)`, `foot_macha (RAREITEM)`, `hand_macha (RAREITEM)`, `head_macha (RAREITEM)`, `lower_macha (RAREITEM)`, `randomitem_combine_wpart1_lv100_macha_5_1 (RAREITEM)`, `randomitem_gd_rnd_macha_mila_gd_2102_zhtw (RAREITEM)`, `randomitem_gold_rnd_macha_mila_gold_1912_kokr (RAREITEM)`, `randomitem_gold_rnd_macha_mila_gold_2102_cn (RAREITEM)`, `randomitem_macha_202003_enus (RAREITEM)`, `randomitem_macha_golden_2001_cn (RAREITEM)`, `randomitem_macha_middle_2004_cn (RAREITEM)`, `randomitem_macha_mila_golden_1912_kokr (RAREITEM)`, `randomitem_macha_mila_golden_202007_enus (RAREITEM)`, `randomitem_sealed_power_macha (RAREITEM)`, `randomitem_testserver_grimden_macha_set (RAREITEM)`, `sealed_power_macha (RAREITEM)`, `select_package_combine_apart1_lv100_macha_5_1 (RAREITEM)`, `upper_macha (RAREITEM)`, `weapon_macha (RAREITEM)`, `recipescroll_armor_avatar_macha (RECIPESCROLL)`, `recipescroll_armor_avatar_macha_female (RECIPESCROLL)`, `recipescroll_sewing_avatar_macha (RECIPESCROLL)`, `recipescroll_sewing_avatar_macha_female (RECIPESCROLL)`.

- Roupas de avatar: 35 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep10_macha` (9 itens): `sealed_power_macha`, `combine_apart1_lower_lv100_macha_5_1`, `combine_wpart3_lv100_5_1`, `enchant_scroll[PREFIX:chaos]`, `enchant_scroll[PREFIX:illimitable]`, `enchant_scroll[PREFIX:meaningful]`, `enchant_scroll[PREFIX:objective]`, `enchant_scroll[PREFIX:weep]`, `enchant_scroll[SUFFIX:capture]`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `ReforgeInfo` | 605 | **não** | **não** |
| `ReforgeStoneNumOverrideInfo` | 491 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 292 | **não** | **não** |
| `RecipeMaterialInfo` | 276 | sim | sim |
| `ManufactureMaterialInfo` | 270 | sim | sim |
| `ItemClassInfo` | 184 | sim | sim |
| `EquipItemInfo` | 130 | sim | sim |
| `SelectPackageRecipe` | 105 | **não** | **não** |
| `QuestGroupComponent` | 103 | **não** | **não** |
| `TuningDecompositionRewardInfo` | 90 | **não** | **não** |
| `MonsterDropKeyItemInfo` | 81 | **não** | **não** |
| `ReforgeMaterialInfo` | 79 | **não** | **não** |
| `DressPointInfo` | 74 | **não** | **não** |
| `ItemClassRarityInfo` | 52 | **não** | **não** |
| `ManufactureRecipeInfo` | 52 | sim | sim |
| `TuningDecompositionCostInfo` | 48 | **não** | **não** |
| `CraftShopInfo` | 43 | sim | sim |
| `DyeableParts` | 41 | sim | sim |
| `ItemTuningGroupInfo` | 41 | **não** | **não** |
| `SetItemInfo` | 41 | sim | sim |
| `CombineCraftInfo` | 39 | sim | sim |
| `CouponShopItemInfo` | 38 | sim | sim |
| `CustomizeDefaultInfo` | 37 | sim | sim |
| `EqualQuestDifficulty` | 37 | **não** | **não** |
| `RentShop` | 37 | **não** | **não** |
| `InventoryAvatarInfo` | 35 | **não** | **não** |
| `SimulationEquipItemInfo` | 33 | **não** | **não** |
| `SelectGachaRecipe_Client` | 31 | **não** | **não** |
| `VariableStatClientInfo` | 27 | **não** | **não** |
| `DressPointTooltipInfo` | 26 | **não** | **não** |
| `RandomItemV2_Client` | 25 | **não** | **não** |
| `SetEffectInfo` | 20 | sim | sim |
| `VariableStatDisplayInfo` | 18 | **não** | **não** |
| `QuestDifficultyInfo` | 17 | sim | sim |
| `CombineCraftPartsInfo` | 15 | sim | sim |
| `MonsterInfo` | 9 | sim | sim |
| `DressSimulatePromotion` | 8 | **não** | **não** |
| `QuestGoalInfo` | 8 | sim | sim |
| `MirageTowerMonsterInfo_Client` | 6 | **não** | **não** |
| `PartExtract` | 6 | **não** | **não** |
| `QuickCraftInfo` | 6 | **não** | **não** |
| `SynthesisPackage` | 6 | sim | sim |
| `ItemClassOverrideInfo` | 5 | sim | sim |
| `SynthesisItemClass` | 5 | sim | sim |
| `TitleGoalInfo` | 5 | sim | sim |
| `TitleInfo` | 5 | sim | sim |
| `CountryRestrictItemInfo` | 4 | **não** | **não** |
| `ManufactureCraftCountGroupInfo` | 4 | **não** | **não** |
| `RareCoreItemInfo` | 4 | **não** | **não** |
| `StoryGoalInfo` | 4 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep10_macha` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 688 chaves em `heroes_text_english.txt` do NA com o conteúdo; 680 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep10-macha`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_macha` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
