# Hero Path, minijogos e PvP de monstros

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 1–90.
- **Fases do NA neste conteúdo:** 12.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_macha`.
- **Mapas novos (BSP):** 7 (58.7 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 131 (42.7 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_heropath_S1` | Hero's Path (Season 1) | — | 1 | 12000 | não | 1–1 | HeroPath | falta |
| `quest_pvp_brawl_monsters` | (테스트)몬스터 대난투 | 몬스터 대난투 | 1 | 1 | não | 1–4 | Disable | falta |
| `quest_pvp_mmatch` | Boss Brawl | Boss Brawl | 1 | 1002 | não | 1–4 | MMatch | já existe |
| `quest_pvp_pmatch` | Capture the Relic | Capture the Relic | 1 | 1003 | não | 1–4 | Pmatch | já existe |
| `quest_pvp_quest` | Duel Test | Sewer | 1 | 999 | não | 1–4 | — | já existe |
| `quest_pvp_sportsday_halloween` | Halloween: Pumpkin Smashing | Halloween | 1 | 1005 | não | 1–4 | Event_halloween_2013 | já existe |
| `quest_pvp_sportsday_summernight` | Summer Festival: Fruit Fight | Fruit Fight | 1 | 1006 | não | 1–4 | Event_fruit_match_summer_night | falta |
| `quest_pvp_sportsday_fruitcrush` | Sports Day Fruit Fight | Fruit Fight | 20 | 1004 | não | 1–4 | Sportsday_Match | já existe |
| `quest_minigame_javelin` | Spear Master | Alban Festival | 30 | 6000 | não | 1–1 | MinigameQuest | falta |
| `quest_minigame_wall` | Wall Master | Alban Festival | 30 | 6000 | não | 1–1 | MinigameQuest | falta |
| `quest_heropath_S2` | Hero's Path (Season 2) | — | 70 | 12000 | não | 1–1 | HeroPath | falta |
| `quest_heropath_S3` | Hero's Path (Season 3) | — | 90 | 12000 | não | 1–1 | HeroPath | falta |

- **Região no quadro do barco (`QuestSet`):** 1 = "Perilous Ruins" (Lv 1 - 10); 999 = "?" (sem faixa); 1002 = "Monster Brawl" (Lv 40 - {:maxlevel}); 1003 = "Capture the Relic" (Lv 1 - {:maxlevel}); 1004 = "Sports Day" (Lv 20 - {:maxlevel}); 1005 = "Pumpkin Smashing" (Lv 5 - {:maxlevel}); 1006 = "Fruit Fight" (Lv. 5 - {:maxlevel}); 6000 = "Alban Festival" (Lv. 30 - {:maxlevel}); 12000 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_heropath_S1` | 665800 | `kill npc_kadan heropath` | 1 | principal | 0 | 0 | — |
| `quest_heropath_S2` | 666200 | `kill npc_cromcruach heropath` | 1 | principal | 0 | 0 | — |
| `quest_heropath_S3` | 666300 | `kill npc_macha heropath` | 1 | principal | 0 | 0 | — |
| `quest_minigame_javelin` | 910000 | `kill npc_idiot mini_20_javelin` | 1 | principal | 0 | 0 | trophy_sportsday_gold |
| `quest_minigame_javelin` | 910001 | `kill npc_idiot mini_1_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910002 | `kill npc_idiot mini_2_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910003 | `kill npc_idiot mini_3_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910004 | `kill npc_idiot mini_4_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910005 | `kill npc_idiot mini_5_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910006 | `kill npc_idiot mini_6_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910007 | `kill npc_idiot mini_7_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910008 | `kill npc_idiot mini_8_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910009 | `kill npc_idiot mini_9_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910010 | `kill npc_idiot mini_10_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910011 | `kill npc_idiot mini_11_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910012 | `kill npc_idiot mini_12_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910013 | `kill npc_idiot mini_13_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910014 | `kill npc_idiot mini_14_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910015 | `kill npc_idiot mini_15_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910016 | `kill npc_idiot mini_16_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910017 | `kill npc_idiot mini_17_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910018 | `kill npc_idiot mini_18_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_javelin` | 910019 | `kill npc_idiot mini_19_javelin` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910100 | `kill npc_idiot mini_20_wall` | 1 | principal | 0 | 0 | trophy_sportsday_gold |
| `quest_minigame_wall` | 910101 | `kill npc_idiot mini_1_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910102 | `kill npc_idiot mini_2_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910103 | `kill npc_idiot mini_3_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910104 | `kill npc_idiot mini_4_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910105 | `kill npc_idiot mini_5_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910106 | `kill npc_idiot mini_6_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910107 | `kill npc_idiot mini_7_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910108 | `kill npc_idiot mini_8_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910109 | `kill npc_idiot mini_9_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910110 | `kill npc_idiot mini_10_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910111 | `kill npc_idiot mini_11_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910112 | `kill npc_idiot mini_12_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910113 | `kill npc_idiot mini_13_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910114 | `kill npc_idiot mini_14_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910115 | `kill npc_idiot mini_15_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |
| `quest_minigame_wall` | 910116 | `kill npc_idiot mini_16_wall` | 1 | bônus | 0 | 0 | trophy_sportsday |

- `QuestDifficultyInfo`: 32 linhas no NA para 12 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_kadan` | `heropath` | Keaghan | sim | classe sim, variação **não** | `models/monster/kadan/kadan.mdl` (já no 1.69) | nv 66, HP 120723, ATK 6521, DEF 7783 (1 linhas) | 0 |
| `npc_cromcruach` | `heropath` | Cromm Cruaich | sim | classe sim, variação **não** | `models/monster/cromcruach/cromcruach.mdl` (já no 1.69) | nv 88, HP 667682, ATK 11515, DEF 14980 (1 linhas) | 0 |
| `npc_macha` | `heropath` | Macha | **não** (só no NA) | **não** | `models/monster/macha/macha.mdl` (falta) | nv 112, HP 2015573, ATK 20700, DEF 29000 (1 linhas) | 0 |
| `npc_idiot` | `mini_20_javelin` | Check Spear Stage 20 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_1_javelin` | Check Spear Stage 1 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_2_javelin` | Check Spear Stage 2 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_3_javelin` | Check Spear Stage 3 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_4_javelin` | Check Spear Stage 4 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_5_javelin` | Check Spear Stage 5 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_6_javelin` | Check Spear Stage 6 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_7_javelin` | Check Spear Stage 7 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_8_javelin` | Check Spear Stage 8 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_9_javelin` | Check Spear Stage 9 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_10_javelin` | Check Spear Stage 10 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_11_javelin` | Check Spear Stage 11 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_12_javelin` | Check Spear Stage 12 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_13_javelin` | Check Spear Stage 13 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_14_javelin` | Check Spear Stage 14 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_15_javelin` | Check Spear Stage 15 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_16_javelin` | Check Spear Stage 16 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_17_javelin` | Check Spear Stage 17 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_18_javelin` | Check Spear Stage 18 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_19_javelin` | Check Spear Stage 19 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_20_wall` | Check Wall Stage 20 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_1_wall` | Check Wall Stage 1 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_2_wall` | Check Wall Stage 2 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_3_wall` | Check Wall Stage 3 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_4_wall` | Check Wall Stage 4 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_5_wall` | Check Wall Stage 5 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_6_wall` | Check Wall Stage 6 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_7_wall` | Check Wall Stage 7 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_8_wall` | Check Wall Stage 8 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_9_wall` | Check Wall Stage 9 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_10_wall` | Check Wall Stage 10 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_11_wall` | Check Wall Stage 11 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_12_wall` | Check Wall Stage 12 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_13_wall` | Check Wall Stage 13 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_14_wall` | Check Wall Stage 14 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_15_wall` | Check Wall Stage 15 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_16_wall` | Check Wall Stage 16 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_17_wall` | Check Wall Stage 17 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_18_wall` | Check Wall Stage 18 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |
| `npc_idiot` | `mini_19_wall` | Check Wall Stage 19 | sim | classe sim, variação **não** | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 1, HP 3500000, ATK 9218, DEF 9606 (1 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 53 arquivos `.txt`, 134 eventos `AE_*` distintos; 23 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (23): `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_DETACH_ANIMATING_PROP`, `AE_DISABLE_HITBOXES_BY_NAME`, `AE_MACHA_ACTIVATE_REFLECT_SWORD_TO_PLAYERS`, `AE_MACHA_ACTIVATE_SWORD_SHIELD`, `AE_MACHA_CREATE_HAMMER`, `AE_MACHA_DEACTIVATE_REFLECT_SWORD_TO_PLAYERS`, `AE_MACHA_DEACTIVATE_SWORD_SHIELD`, `AE_MACHA_REMOVE_HAMMER`, `AE_MACHA_SET_STATUS_EFFECT_TO_PLAYERS`, `AE_NPC_ATTACH_CAM`, `AE_NPC_CHANGE_WEAPON_SKIN`, `AE_NPC_DETACH_CAM`, `AE_REMOVE_ANIMATING_AREA_ATTACK`, `AE_RESTORE_DISABLED_HITBOXES`, `AE_SCALE_BONE_ONCE`, `AE_SCALE_BONE_ONCE_ONLY` e mais 3.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `minigame` | principal | 9.4 | falta | 443 | 16 | 0 |
| `minigame_wall` | principal | 4.0 | falta | 503 | 41 | 0 |
| `sc_mini01` | principal | 8.7 | falta | 386 | 11 | 2 |
| `sc_mini02` | principal | 9.2 | falta | 458 | 19 | 2 |
| `sc_mini03` | principal | 13.7 | falta | 847 | 8 | 2 |
| `pve_competition` | principal | 10.3 | falta | 166 | 8 | 0 |
| `nolwenn` | principal | 3.3 | falta | 211 | 18 | 1 |

- `minigame`: pontos de spawn `title_spawn`; gatilhos `trig_door1_open`, `trig_door2_open`, `trig_door3_open`, `trig_door_close`, `trig_fail`, `trig_moveprop`, `trig_regist`, `trig_start`, `trig_start1`, `trig_start2` e mais 4.
- `minigame_wall`: pontos de spawn `title_spawn`; gatilhos `trig`, `trig_cw`, `trig_cw1`, `trig_cw1_2`, `trig_cw2`, `trig_cw2_2`, `trig_cw3`, `trig_cw3_2`, `trig_cw4`, `trig_cw4_2` e mais 30.
- `sc_mini01`: pontos de spawn `idiot_spawn_point`, `spawn_point_fence1`, `spawn_point_fence2`, `spawn_point_fence3`, `spawn_point_fence4`, `spawn_point_fence5`, `spawn_point_fence6`, `spawn_point_fence_default`, `spawn_point_fence_main`, `spawn_point_second_wave` e mais 3; gatilhos `teleport_trig_from_catapult2`, `teleport_trig_from_catapult3`, `teleport_trig_to_catapult2`, `teleport_trig_to_catapult3`, `trig_assignment_spawn_end`, `trig_assignment_start`, `trig_shake`, `trigger`, `trigger_freeze`.
- `sc_mini02`: pontos de spawn `idiot_spawn_point`, `spawn_point_04a_building2`, `spawn_point_04a_tower1`, `spawn_point_04a_tower2`, `spawn_point_04a_way1`, `spawn_point_04a_way2`, `spawn_point_04a_way2_back`, `spawn_point_04a_way3`, `spawn_point_04abc_room1`, `spawn_point_04abc_room2` e mais 6; gatilhos `round_countdown_trigger`, `trig_assignment_gather_point1`, `trig_assignment_gather_point2`, `trig_assignment_gather_point3`, `trig_assignment_start`, `trigger_04a_open_room1`, `trigger_04a_open_room2`, `trigger_04a_room1`, `trigger_04a_room2`, `trigger_04a_start` e mais 8.
- `sc_mini03`: pontos de spawn `idiot_spawn_point`, `spawn_point_boss`, `spawn_point_zaco`; gatilhos `trig_assignment_sheep_end`, `trig_assignment_spawn_end`, `trig_assignment_start`, `trig_start`, `trigger_freeze`.
- `pve_competition`: pontos de spawn `info_player_dark_knight2`, `spawn_destination_team_a`, `spawn_destination_team_b`; gatilhos `start_trig`, `trig_bgm_off`, `trig_bgm_on`, `trig_pve_end_Blue_Win`, `trig_pve_end_Red_Win`, `trigger_start_pve_team_a`, `trigger_start_pve_team_b`.
- `nolwenn`: pontos de spawn —; gatilhos `trig_enter_building_nolwenn`, `trig_leave_building`, `trigger_camera_simple_move`, `trigger_camera_simple_off`, `trigger_camera_simple_off2`, `trigger_camera_simple_off3`, `trigger_camera_simple_off4`, `trigger_camera_simple_on`, `trigger_camera_simple_on2`, `trigger_camera_simple_on3` e mais 3.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/macha` | 42 | 42 | 23.5 | 4 | — |
| `materials/models/monster/macha` | 47 | 47 | 15.3 | — | 2 |
| `sound/monster/macha` | 42 | 42 | 3.9 | — | — |

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/npc_talk_menu.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 5 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `HeroPathStatusEffectInfo` | 1102 | **não** | **não** |
| `BrawlMonstersSeasonTierInfo` | 800 | **não** | **não** |
| `BrawlMonstersAchievementInfo` | 599 | **não** | **não** |
| `ItemClassInfo` | 449 | sim | sim |
| `HeroPathCompleteInfo` | 443 | **não** | **não** |
| `EquipItemInfo` | 439 | sim | sim |
| `HeroPathPresetInfo` | 255 | **não** | **não** |
| `BrawlMonstersSeasonInfo` | 246 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 207 | **não** | **não** |
| `StatusEffectGroupInfo` | 120 | sim | sim |
| `SelectPackageRecipe` | 73 | **não** | **não** |
| `StoryGoalInfo` | 51 | sim | sim |
| `QuestGoalInfo` | 40 | sim | sim |
| `MonsterInfo` | 28 | sim | sim |
| `HeroPathProgressInfo` | 28 | **não** | **não** |
| `HeroPathSelectionInfo` | 24 | **não** | **não** |
| `GuideDialogText` | 22 | **não** | **não** |
| `ShopInfo` | 14 | sim | sim |
| `QuestDifficultyInfo` | 9 | sim | sim |
| `PvpScheduleInfo` | 9 | **não** | **não** |
| `FeatureMatrix` | 8 | sim | sim |
| `HeroJumpMissionInfo` | 7 | **não** | **não** |
| `RandomItemV2_Client` | 6 | **não** | **não** |
| `TitleGoalInfo` | 6 | sim | sim |
| `AssignmentMinigameInfo` | 5 | **não** | **não** |
| `TitleInfo` | 5 | sim | sim |
| `QuestGroupComponent` | 4 | **não** | **não** |
| `PlayGuideTipInfo` | 4 | **não** | **não** |
| `QuestCommonInfo` | 3 | **não** | **não** |
| `QuestGroupInfo` | 3 | **não** | **não** |
| `QuestInfo` | 3 | sim | sim |
| `StoryLineInfo` | 3 | sim | sim |
| `HeroPathQuestInfo` | 3 | **não** | **não** |
| `Emotion` | 3 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 2 | **não** | **não** |
| `CouponShopVersionInfo` | 2 | sim | sim |
| `MissionGuideMissionInfo` | 2 | **não** | **não** |
| `ConsumableClassInfo` | 1 | **não** | **não** |
| `HeroJumpRewardInfo` | 1 | **não** | **não** |
| `ItemClassRarityInfo` | 1 | **não** | **não** |
| `MailTypeInfo` | 1 | sim | sim |
| `EventNotify` | 1 | sim | sim |
| `EventTemplate` | 1 | **não** | sim |
| `ForbiddenWords_zh-CN` | 1 | sim | sim |
| `GuildHouseJukeboxInfo` | 1 | **não** | **não** |
| `ManufactureRecipeInfo` | 1 | sim | sim |
| `HelpBookInfo` | 1 | **não** | **não** |
| `MissionGuideRewardInfo` | 1 | **não** | **não** |
| `UIOpenCondition` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_heropath_S1` | **nenhuma** |
| `quest_pvp_brawl_monsters` | **nenhuma** |
| `quest_pvp_mmatch` | **nenhuma** |
| `quest_pvp_pmatch` | **nenhuma** |
| `quest_pvp_quest` | 1:testlab\rahzel_pvp_protype |
| `quest_pvp_sportsday_halloween` | **nenhuma** |
| `quest_pvp_sportsday_summernight` | **nenhuma** |
| `quest_pvp_sportsday_fruitcrush` | **nenhuma** |
| `quest_minigame_javelin` | **nenhuma** |
| `quest_minigame_wall` | **nenhuma** |
| `quest_heropath_S2` | **nenhuma** |
| `quest_heropath_S3` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/sistema-heropath-e-minijogos`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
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
