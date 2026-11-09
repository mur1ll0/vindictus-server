# Eventos sazonais (Halloween, inverno, mapas `hw_*`)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 1–70.
- **Fases do NA neste conteúdo:** 40.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** nenhuma (só variações de classes que o 1.69 já tem, ou conteúdo sem monstro próprio).
- **Mapas novos (BSP):** 29 (996.5 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 411 (198.6 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_event_christmas_2011_kokr` | 크리스마스 선물을 지켜라! | 얼음 계곡 | 1 | 2 | não | 1–4 | Event_kokr_christmas_2011 | já existe |
| `quest_event_christmas_2011_oversea` | Defend the Goodies! | Hoarfrost Hollow | 1 | 2 | não | 1–4 | Event_oversea_christmas_2011 | já existe |
| `quest_event_christmas_2012_enus` | Ye Olde Christmas Energy | Hoarfrost Hollow | 1 | 2 | não | 1–4 | Event_enus_christmas_2012 | já existe |
| `quest_event_christmas_2013_kokr` | 산타의 선물을 지켜라! | 얼음 계곡 | 1 | 2 | não | 1–4 | Event_kokr_christmas_2013 | já existe |
| `quest_event_christmas_2016` | Christmas Defender | Hoarfrost Hollow | 1 | 2 | não | 1–4 | Event_christmas_2016 | falta |
| `quest_event_halloween` | Two Pumpkins | Perilous Ruins | 1 | 1 | não | 1–4 | Event_enus_halloween_2011 | já existe |
| `quest_event_kong` | 두 개의 박 | Perilous Ruins | 1 | 1 | não | 1–4 | Event_thanksgiving_day_2011\|\|Event_zhtw_thanksgiving_day_2012 | já existe |
| `quest_event_mayball_2012` | The Cookie Jar | Perilous Ruins | 1 | 1 | não | 1–4 | Event_mayball_2012 | já existe |
| `quest_event_nobless_christmas_2014_kokr` | Santa's Gift | Hoarfrost Hollow | 1 | 2 | não | 1–4 | Event_kokr_christmas_2014 | já existe |
| `quest_event_zhcn_defence_2012` | 춘절! 선물을 지켜라! | 얼음 계곡 | 1 | 2 | não | 1–4 | Event_zhcn_defence_2012 | já existe |
| `quest_event_summer_2011` | Goddess Statue of Ruins | Perilous Ruins | 5 | 1 | não | 1–4 | Event_Summer_2011 | já existe |
| `quest_event_foolsday_2016` | Kobold the Liar | Hoarfrost Hollow | 10 | 2 | não | 1–4 | Event_foolsday_2016 | já existe |
| `quest_event_nobless_valentine_2015_kokr` | Kidnapped Lady | Hoarfrost Hollow | 10 | 2 | não | 1–4 | Event_valentine_2015_kokr | já existe |
| `quest_event_nobless_valentine_2016_jajp` | 납치당한 레이디, 구출! | 얼음 계곡 | 10 | 2 | não | 1–4 | Event_valentine_2016_jajp | já existe |
| `quest_event_school_battle_2017_kokr` | 진학교무쌍 | 북쪽 폐허 | 10 | 1 | não | 1–1 | Event_schoolbattle_kokr | falta |
| `quest_event_valentine_2014` | Rescue the Kidnapped Lady! | Hoarfrost Hollow | 10 | 2 | não | 1–4 | Event_valentine_2014 | já existe |
| `quest_event_child` | A Toad on the Playground | Perilous Ruins | 14 | 1 | não | 1–4 | Event_Children\|\|Event_child2012_zhcn\|\|Event_enus_2012_child\|\|Event_ch… | já existe |
| `quest_event_child2012_enus` | The Toad Strikes Back | Perilous Ruins | 14 | 1 | não | 1–4 | Event_enus_2012_child | já existe |
| `quest_event_child_pet` | 아이들의 놀이터 | Perilous Ruins | 14 | 1 | não | 1–4 | Event_child_2013_zhcn\|\|Event_child_2013_kokr\|\|Event_child_2013_jajp | já existe |
| `quest_event_christmas_2012_rudolf` | Missing Cake | Hoarfrost Hollow | 16 | 2 | não | 1–4 | event_christmas_santa_2012 | já existe |
| `quest_event_christmas_2012_santa` | Gift Delivery | Hoarfrost Hollow | 20 | 2 | não | 1–4 | event_christmas_santa_2012 | já existe |
| `quest_event_newyear_2014` | Chewy, Tasty Rice Cake | Ainle | 22 | 3 | não | 1–4 | Event_newyear_2014 | já existe |
| `quest_event_nobless_newyear_2015_kokr` | Chewy, Tasty Rice Cake | 아율른 | 22 | 3 | não | 1–4 | Event_newyear_2015_kokr | já existe |
| `quest_event_tgs_2015` | TGS 2015 | 얼음 계곡 | 24 | 2 | não | 1–4 | Event_TGS_2015_thTH | já existe |
| `quest_event_halloween_2012_green` | Human Mimicry | Ainle | 30 | 3 | não | 1–4 | Event_halloween_2012_pack | já existe |
| `quest_event_halloween_2012_red` | The Walking Pumpkin | Ainle | 30 | 3 | não | 1–4 | Event_halloween_2012_pack | já existe |
| `quest_event_halloween_2012_yellow` | Pumpkin Dreams | Ainle | 30 | 3 | não | 1–4 | Event_halloween_2012_pack | já existe |
| `quest_event_halloween_dream_2014` | A Midfall Night's Dream | Hoarfrost Hollow | 30 | 2 | não | 1–4 | Event_halloween_oversea_2014_story | já existe |
| `quest_event_nobless_winds_attack` | 바람이 부는 곳 | 북쪽 폐허 | 50 | 1 | não | 1–1 | Event_winds_attack | falta |
| `quest_event_nobless_strange_dungeon` | Gremlin's Bizarre Journey | Perilous Ruins | 60 | 1 | não | 1–1 | Event_strange_dungeon_2018_kokr | falta |
| `quest_event_nobless_strange_dungeon2` | Gremlin's Bizarre Journey | Perilous Ruins | 60 | 1 | não | 1–1 | Event_strange_dungeon_v2_quest | falta |
| `quest_event_pax_2011` | E3 2011 | Ortel Castle | 64 | 10 | não | 1–4 | Event_PAX_2011_enUS | já existe |
| `quest_event_nobless_daily_dungeon_2018_kokr1` | Gathering Dungeon [Mon] | Perilous Ruins | 70 | 1 | não | 1–1 | Event_daily_dungeon_2018_kokr | falta |
| `quest_event_nobless_daily_dungeon_2018_kokr2` | Gathering Dungeon [Tue] | Perilous Ruins | 70 | 1 | não | 1–1 | Event_daily_dungeon_2018_kokr | falta |
| `quest_event_nobless_daily_dungeon_2018_kokr3` | Gathering Dungeon [Wed] | Perilous Ruins | 70 | 1 | não | 1–1 | Event_daily_dungeon_2018_kokr | falta |
| `quest_event_nobless_daily_dungeon_2018_kokr4` | Gathering Dungeon [Thu] | Perilous Ruins | 70 | 1 | não | 1–1 | Event_daily_dungeon_2018_kokr | falta |
| `quest_event_nobless_daily_dungeon_2018_kokr5` | Gathering Dungeon [Fri] | Perilous Ruins | 70 | 1 | não | 1–1 | Event_daily_dungeon_2018_kokr | falta |
| `quest_event_nobless_daily_dungeon_2018_kokr6` | Gathering Dungeon [Sat] | Perilous Ruins | 70 | 1 | não | 1–1 | Event_daily_dungeon_2018_kokr | falta |
| `quest_event_nobless_daily_dungeon_2018_kokr7` | Gathering Dungeon [Sun] | Perilous Ruins | 70 | 1 | não | 1–1 | Event_daily_dungeon_2018_kokr | falta |
| `quest_event_nobless_gathering_2017_kokr` | Luminary Dungeon | Perilous Ruins | 70 | 1 | não | 1–1 | Event_ruminary_dungeon_2017_kokr | falta |

- **Região no quadro do barco (`QuestSet`):** 1 = "Perilous Ruins" (Lv 1 - 10); 2 = "Hoarfrost Hollow" (Lv 10 - 21); 3 = "Ainle" (Lv 22 - 31); 10 = "Ortel Castle" (Lv 50 - 65). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_event_child` | 110000 | `kill npc_toad event_big` | 1 | principal | 0 | 0 | — |
| `quest_event_child2012_enus` | 110300 | `kill npc_toad event_big` | 2 | principal | 0 | 0 | — |
| `quest_event_child_pet` | 120000 | `kill npc_toad event_big` | 1 | principal | 0 | 0 | — |
| `quest_event_christmas_2011_kokr` | 510900 | `kill npc_(runner\|protectee) (chieftain\|blackhammer\|present)_christmas…` | 1 | principal | 1300 | 0 | — |
| `quest_event_christmas_2011_kokr` | 510901 | `kill npc_protectee present_box.*` | 1 | principal | 0 | 0 | — |
| `quest_event_christmas_2011_oversea` | 511000 | `kill npc_(runner\|protectee) (chieftain\|blackhammer\|present)_christmas…` | 1 | principal | 1300 | 0 | — |
| `quest_event_christmas_2011_oversea` | 511001 | `kill npc_protectee present_box.*` | 1 | principal | 0 | 0 | — |
| `quest_event_christmas_2012_enus` | 511900 | `kill npc_(runner\|protectee) (chieftain\|blackhammer\|present)_christmas…` | 1 | principal | 1300 | 0 | — |
| `quest_event_christmas_2012_enus` | 511901 | `kill npc_protectee present_box.*` | 1 | principal | 0 | 0 | — |
| `quest_event_christmas_2012_rudolf` | 511600 | `kill npc_ratman big_rudolf_ratman.*` | 1 | principal | 7200 | 1400 | — |
| `quest_event_christmas_2012_santa` | 511700 | `kill npc_ratman santa_ratman.*` | 1 | principal | 10800 | 2000 | — |
| `quest_event_christmas_2012_santa` | 511701 | `kill npc_ratman big_rudolf_ratman.*` | 1 | principal | 0 | 0 | — |
| `quest_event_christmas_2013_kokr` | 512200 | `kill npc_(runner\|protectee) (chieftain\|blackhammer\|present)_christmas…` | 1 | principal | 1300 | 0 | — |
| `quest_event_christmas_2013_kokr` | 512201 | `kill npc_protectee present_box.*` | 1 | principal | 0 | 0 | — |
| `quest_event_christmas_2016` | 513400 | `kill npc_(runner\|protectee) (chieftain\|blackhammer\|present)_christmas…` | 1 | principal | 1300 | 0 | event_christmas_2016_coupon_limit>event… |
| `quest_event_christmas_2016` | 513401 | `kill npc_protectee present_box.*` | 1 | principal | 0 | 0 | — |
| `quest_event_foolsday_2016` | 80100 | `kill npc_kobold foolsday` | 1 | principal | 3900 | 1100 | — |
| `quest_event_halloween` | 510600 | `kill pumpkin_for_player.*` | 1 | principal | 1300 | 1000 | — |
| `quest_event_halloween` | 510601 | `kill pumpkin_for_npc.*` | 1 | principal | 0 | 0 | — |
| `quest_event_halloween_2012_green` | 511500 | `kill npc_vampire green_pumpkin.*` | 1 | principal | 10800 | 2700 | — |
| `quest_event_halloween_2012_green` | 511501 | `kill npc_vampire red_pumpkin.*` | 1 | principal | 0 | 0 | — |
| `quest_event_halloween_2012_green` | 511502 | `kill npc_vampire yellow_pumpkin.*` | 1 | principal | 0 | 0 | — |
| `quest_event_halloween_2012_red` | 511300 | `kill npc_vampire red_pumpkin.*` | 1 | principal | 7200 | 1400 | — |
| `quest_event_halloween_2012_yellow` | 511400 | `kill npc_vampire yellow_pumpkin.*` | 1 | principal | 7200 | 1400 | — |
| `quest_event_halloween_dream_2014` | 512500 | `kill npc_kobold ghost_pumpkin` | 1 | principal | 9600 | 1200 | — |
| `quest_event_kong` | 510500 | `kill gourd_for_player.*` | 1 | principal | 1300 | 1000 | — |
| `quest_event_kong` | 510501 | `kill gourd_for_npc.*` | 1 | principal | 0 | 0 | — |
| `quest_event_mayball_2012` | 511200 | `kill gourd_for_player.*` | 1 | principal | 1300 | 1000 | — |
| `quest_event_mayball_2012` | 511201 | `kill gourd_for_npc.*` | 1 | principal | 0 | 0 | — |
| `quest_event_newyear_2014` | 512300 | `kill npc_jelly ricecake_king` | 1 | principal | 1300 | 0 | — |
| `quest_event_nobless_christmas_2014_kokr` | 512600 | `kill npc_(runner\|protectee) (chieftain\|blackhammer\|present)_christmas…` | 1 | principal | 1300 | 0 | — |
| `quest_event_nobless_christmas_2014_kokr` | 512601 | `kill npc_protectee present_box.*` | 1 | principal | 0 | 0 | — |
| `quest_event_nobless_daily_dungeon_2018_kokr1` | 656000 | `kill npc_prop_monster revenger` | 1 | principal | 0 | 0 | — |
| `quest_event_nobless_daily_dungeon_2018_kokr2` | 656100 | `kill npc_prop_monster revenger` | 1 | principal | 0 | 0 | — |
| `quest_event_nobless_daily_dungeon_2018_kokr3` | 656200 | `kill npc_prop_monster revenger` | 1 | principal | 0 | 0 | — |
| `quest_event_nobless_daily_dungeon_2018_kokr4` | 656300 | `kill npc_prop_monster revenger` | 1 | principal | 0 | 0 | — |
| `quest_event_nobless_daily_dungeon_2018_kokr5` | 656400 | `kill npc_prop_monster revenger` | 1 | principal | 0 | 0 | — |
| `quest_event_nobless_daily_dungeon_2018_kokr6` | 656500 | `kill npc_prop_monster revenger` | 1 | principal | 0 | 0 | — |
| `quest_event_nobless_daily_dungeon_2018_kokr7` | 656600 | `kill npc_prop_monster revenger` | 1 | principal | 0 | 0 | — |
| `quest_event_nobless_gathering_2017_kokr` | 652000 | `kill npc_prop_monster revenger` | 1 | principal | 0 | 0 | — |

- `QuestDifficultyInfo`: 131 linhas no NA para 40 fases (dificuldades 1–99; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_toad` | `event_big` | Big Toad | sim | sim | `models/monster/toad/toad_event_big.mdl` (já no 1.69) | nv 14, HP 5978, ATK 1501, DEF 865 (1 linhas) | 1 |
| `npc_protectee` | `present_box` | Gift Box | sim | sim | `models/objects/ustage/u_statue01.mdl` (já no 1.69) | nv 1, HP 1500, ATK 740, DEF 0 (1 linhas) | 1 |
| `npc_ratman` | `big_rudolf_ratman` | Big Brother Rudolph | sim | sim | `models/monster/ratman/ratman_rudolf_big.mdl` (já no 1.69) | nv 16, HP 3359, ATK 1650, DEF 839 (1 linhas) | 1 |
| `npc_ratman` | `santa_ratman` | Santa Ratman | sim | sim | `models/monster/ratman/ratman_santa.mdl` (já no 1.69) | nv 16, HP 15123, ATK 1650, DEF 839 (1 linhas) | 1 |
| `npc_kobold` | `foolsday` | Kobold the Liar | sim | sim | `models/monster/kobold/kobold_foolsday.mdl` (já no 1.69) | nv 22, HP 37125, ATK 2298, DEF 1215 (1 linhas) | 1 |
| `npc_vampire` | `green_pumpkin` | The Green Pumpkin | sim | sim | `models/monster/vampire/vampire_prince.mdl` (já no 1.69) | nv 30, HP 7407, ATK 2118, DEF 2198 (1 linhas) | 1 |
| `npc_vampire` | `red_pumpkin` | The Red Pumpkin | sim | sim | `models/monster/vampire/vampire_redbone.mdl` (já no 1.69) | nv 30, HP 7147, ATK 1832, DEF 1887 (1 linhas) | 1 |
| `npc_vampire` | `yellow_pumpkin` | The Yellow Pumpkin | sim | sim | `models/monster/vampire/vampire_drinker.mdl` (já no 1.69) | nv 30, HP 7147, ATK 1832, DEF 1887 (1 linhas) | 1 |
| `npc_kobold` | `ghost_pumpkin` | Ghost Kobold Pumpkin | sim | sim | `models/monster/kobold/kobold_warrior.mdl` (já no 1.69) | nv 30, HP 14479, ATK 2813, DEF 1476 (1 linhas) | 1 |
| `npc_jelly` | `ricecake_king` | Big Jelly Rice Cake | sim | sim | `models/monster/jelly/jelly_greed.mdl` (já no 1.69) | nv 26, HP 7433, ATK 2813, DEF 1476 (1 linhas) | 1 |
| `npc_prop_monster` | `revenger` | Vengeful Langro | sim | sim | `models/monster/prop_monster/prop_monster_revenger.mdl` (já no 1.69) | nv 54, HP 112968, ATK 12000, DEF 4666 (1 linhas) | 4 |
| `npc_gremlin` | `event_strange_dungeon_boss` | Burly G | sim | classe sim, variação **não** | `models/monster/gremlin/gremlin_sting_event_small.mdl` (falta) | nv 1, HP 1000, ATK 100, DEF 2806 (1 linhas) | 0 |
| `npc_vampire` | `*` | — | sim | classe sim, variação **não** | `models/monster/vampire/vampire.mdl` (já no 1.69) | nv 22, HP 1073, ATK 2298, DEF 1215 (55 linhas) | 30 |
| `npc_kobold` | `healthy_love` | Lovestruck Kobold | sim | sim | `models/monster/kobold/kobold_healthy_love.mdl` (já no 1.69) | nv 22, HP 37125, ATK 2298, DEF 1215 (1 linhas) | 1 |
| `npc_hired` | `fiona_bride` | Kidnapped Lady | sim | sim | `models/monster/mankind/mankind_fiona.mdl` (já no 1.69) | nv 22, HP 9282, ATK 2298, DEF 1215 (1 linhas) | 1 |
| `npc_mankind` | `event_winds_attack_boss` | 이명 | sim | classe sim, variação **não** | `models/monster/mankind/mankind_ingkells.mdl` (já no 1.69) | nv 50, HP 832830, ATK 8835, DEF 6468 (1 linhas) | 0 |
| `npc_mankind` | `e3_2011_ingkells` | Ingkells | sim | sim | `models/monster/mankind/mankind_ingkells.mdl` (já no 1.69) | nv 64, HP 42174, ATK 8835, DEF 6468 (1 linhas) | 1 |
| `npc_mankind` | `schoolbattle_boss` | 고교연합 총대장 | sim | classe sim, variação **não** | `models/monster/mankind/mankind_kalok.mdl` (já no 1.69) | nv 1, HP 1000, ATK 100, DEF 2806 (1 linhas) | 0 |
| `npc_gnoll` | `event_sharptooth` | Jagged Tooth | sim | sim | `models/monster/gnoll/gnoll_sharptooth.mdl` (já no 1.69) | nv 7, HP 25000, ATK 919, DEF 204 (1 linhas) | 1 |
| `npc_gnoll` | `event_wolftail` | Wolf Tail | sim | sim | `models/monster/gnoll/gnoll_wolftail.mdl` (já no 1.69) | nv 7, HP 25000, ATK 1011, DEF 299 (1 linhas) | 1 |
| `npc_protectee` | `goddess_event` | Goddess Statue | sim | sim | `models/objects/ustage/u_statue01.mdl` (já no 1.69) | nv 7, HP 21850, ATK 1106, DEF 402 (1 linhas) | 1 |
| `npc_bear` | `normal` | Giant Polar Bear | não identificada | sim | `models/monster/bear/bear.mdl` (já no 1.69) | nv 28, HP 30040, ATK 4977, DEF 1608 (1 linhas) | 1 |

- **Roteiros de animação** dos modelos novos: 172 arquivos `.txt`, 226 eventos `AE_*` distintos; 39 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (39): `AE_ADD_ACCUMULATED_STATUS_EFFECT`, `AE_ATTACHED_ANIMATING_PROP_EVENT`, `AE_ATTACH_ANIMATING_PROP`, `AE_AVOID_MOTION_SET_DIRECTION`, `AE_CL_ADD_PLAYER_HUD_INFO_HEIGHT`, `AE_CL_ENABLE_EFFECT`, `AE_CL_EYE_TARGET_CUSTOM_DISABLE`, `AE_CL_EYE_TARGET_CUSTOM_ENABLE`, `AE_CL_PLAYSOUND_CUSTOM`, `AE_CL_SNAP_OWNER_EYE_POSITION`, `AE_CL_TEXTURE_TRANSITION`, `AE_CL_UNSNAP_OWNER_EYE_POSITION`, `AE_COMPANION_FORCE_AI_MODE`, `AE_COMPANION_TIRED_SCHED`, `AE_CREATE_CZERN_CONFUSION_HALL`, `AE_DELIA_RAGDOLL_LAUNCH`, `AE_DETACH_ALL_ENTITY`, `AE_DETACH_ANIMATING_PROP`, `AE_DISABLE_COLLISION_EXCEPT_COMBAT_CHARACTER`, `AE_ENABLE_COLLISION_EXCEPT_COMBAT_CHARACTER` e mais 19.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `hw_s1a` | principal | 81.7 | falta | 2453 | 60 | 0 |
| `hw_s1b` | principal | 83.7 | falta | 1247 | 56 | 0 |
| `hw_s1c` | principal | 86.6 | falta | 1895 | 122 | 0 |
| `hw_s2a` | principal | 59.2 | falta | 1644 | 80 | 0 |
| `hw_s2b` | principal | 38.3 | falta | 721 | 51 | 0 |
| `hw_s2c` | principal | 81.8 | falta | 2213 | 66 | 0 |
| `hw_s3_1` | principal | 8.7 | falta | 256 | 13 | 0 |
| `hw_s3_2` | principal | 3.7 | falta | 170 | 23 | 0 |
| `hw_s3_3` | principal | 12.8 | falta | 796 | 70 | 0 |
| `hw_s3_4` | principal | 33.1 | falta | 261 | 18 | 0 |
| `hw_s3_5` | principal | 16.8 | falta | 298 | 55 | 0 |
| `hw_s3_6` | principal | 8.3 | falta | 193 | 15 | 0 |
| `hw_s3_7` | principal | 11.1 | falta | 713 | 31 | 0 |
| `hw_s3_8` | principal | 26.5 | falta | 225 | 27 | 0 |
| `hw_s3a` | principal | 19.8 | falta | 432 | 35 | 0 |
| `hw_s3b` | principal | 50.0 | falta | 1040 | 86 | 0 |
| `hw_s3c` | principal | 29.4 | falta | 484 | 71 | 0 |
| `hw_s3d` | principal | 48.9 | falta | 882 | 57 | 0 |
| `f01_halloween` | principal | 26.7 | falta | 624 | 22 | 2 |
| `lobby_fishingcraft_halloween` | principal | 10.5 | falta | 1106 | 5 | 0 |
| `lobby_multiplayer_halloween` | principal | 4.3 | falta | 364 | 8 | 0 |
| `p06_halloween` | principal | 7.8 | já existe | 236 | 7 | 0 |
| `p_halloween` | principal | 8.7 | já existe | 562 | 3 | 1 |
| `s4_lobby_multiplayer_halloween` | principal | 21.3 | falta | 406 | 10 | 0 |
| `t01_halloween` | principal | 42.6 | falta | 2888 | 149 | 3 |
| `t02_halloween` | principal | 34.1 | falta | 2466 | 119 | 3 |
| `t04_halloween` | principal | 42.2 | falta | 1001 | 31 | 3 |
| `lobby_fishingcraft_winter` | principal | 10.7 | falta | 1057 | 5 | 0 |
| `s3_lobby_multiplayer_winter` | principal | 32.4 | falta | 515 | 12 | 0 |
| `t04_winter` | principal | 42.1 | falta | 1026 | 33 | 3 |
| `t05_school` | principal | 29.4 | falta | 466 | 19 | 1 |

- `hw_s1a`: pontos de spawn `npc_spawn_point_actor_3`, `npc_spawn_point_room_1`, `spawn_point_actor_kobold`, `spawn_point_boss`, `spawn_point_hard`, `spawn_point_kalish_room_1`, `spawn_point_kalish_room_1_boss`, `spawn_point_prop1`, `spawn_point_room1`, `spawn_point_room1_prop` e mais 15; gatilhos `trig_Way1`, `trig_blackvalley_to_klaus`, `trig_boss`, `trig_boss_blackvalley`, `trig_boss_kalish`, `trig_boss_singleshot`, `trig_chieftain_raid_start`, `trig_cutscene_1_kobold`, `trig_equal`, `trig_gnollchieftain_to_kobold` e mais 39.
- `hw_s1b`: pontos de spawn `npc_spawn_point_actor_1`, `npc_spawn_point_actor_thor`, `npc_spawn_point_titan_actor`, `spawn_boss_ingkells`, `spawn_boss_thor`, `spawn_point_04_boss`, `spawn_point_04_boss_key`, `spawn_point_titan`, `spawn_room_1`, `spawn_room_boss` e mais 4; gatilhos `trig_boss_thor`, `trig_boss_titan`, `trig_cutscene_inkels_entry`, `trig_cutscene_thor_entry`, `trig_guide_ingkells`, `trig_guide_thor`, `trig_guide_titan`, `trig_next`, `trig_room_1`, `trig_start_ingkells` e mais 24.
- `hw_s1c`: pontos de spawn `npc_spawn_point_actor_1`, `npc_spawn_point_actor_blackhammer`, `npc_spawn_point_actor_elclous`, `npc_spawn_point_actor_glasgavelen`, `npc_spawn_point_actor_kadan`, `npc_spawn_point_actor_ti`, `npc_spawn_point_actor_verafim`, `npc_spawn_point_boss`, `npc_spawn_point_boss_1`, `npc_spawn_point_boss_2` e mais 8; gatilhos `2nd_floor_bridge_trig_a`, `2nd_floor_bridge_trig_b`, `2nd_floor_bridge_trig_d`, `2nd_floor_bridge_trig_e`, `trig_blackhammer_to_kadan`, `trig_change_env`, `trig_cutscene_start_blackhammer2`, `trig_glasgavelen_to_blackhammer`, `trig_guide_blackhammer`, `trig_guide_glasgavelen` e mais 33.
- `hw_s2a`: pontos de spawn `minigame_spawnpoint_big1`, `minigame_spawnpoint_big2`, `minigame_spawnpoint_big3`, `minigame_spawnpoint_big4`, `minigame_spawnpoint_big5`, `npc_spawn_point_rakiora_heart`, `spawn_point_8_boss`, `spawn_point_head`, `spawn_point_legs_left_01`, `spawn_point_legs_left_02` e mais 24; gatilhos `finish_cutscene_trig`, `tre_phy_bosspillar`, `tre_phy_bosspillar_b`, `trig_boss_kieru`, `trig_boss_kraken`, `trig_first`, `trig_gathering`, `trig_guide_kieru`, `trig_guide_kraken`, `trig_guide_rakiora` e mais 32.
- `hw_s2b`: pontos de spawn `spawn_point_room_1`, `spawn_point_room_2`, `spawn_point_room_3`, `spawn_point_room_boss_1`, `spawn_point_room_boss_2`, `spawn_point_way_boss`, `spawnpoint_actor_broken_giant_havan`, `spawnpoint_actor_giant_havan`, `spawnpoint_actor_havan`, `spawnpoint_actor_iset` e mais 3; gatilhos `out_door_trig`, `trig_1`, `trig_2`, `trig_3`, `trig_bridge`, `trig_guide_havan`, `trig_guide_iset`, `trig_iset_to_havan`, `trig_leave`, `trig_next` e mais 27.
- `hw_s2c`: pontos de spawn `boss_spawn`, `cruach_center`, `npc_spawn_point_boss`, `npc_spawn_point_idiot`, `pillar_spawn`, `spawnpoint_actor_cromcruach_cromcruach`, `spawnpoint_actor_cromcruach_elahan`, `spawnpoint_actor_eire_cromcruach`, `spawnpoint_actor_eire_elahan`, `spawnpoint_actor_elahan_elahan` e mais 7; gatilhos `charger_effect_trig`, `charger_trig`, `speed_down_trig`, `speed_up_trig`, `teleport_trig`, `trig_bgm_boss_elahan`, `trig_boss_cromcruach`, `trig_boss_elahan`, `trig_boss_juggernaut`, `trig_crom_end` e mais 35.
- `hw_s3_1`: pontos de spawn `spawn_point_room_4_boss`, `spawnpoint_actor_callidus`; gatilhos `trig_boss`, `trig_callidus_start`, `trig_lock_break_c`, `trig_lock_c`, `trig_lock_c_a`, `trig_next`, `trig_notify_callidus`, `trig_start_callidus`, `trigger_npc_talk`, `trigger_skip_cutscene` e mais 1.
- `hw_s3_2`: pontos de spawn `spawn_point_queen`, `spawnpoint_actor_regina`; gatilhos `trig_boss`, `trig_mapout`, `trig_next`, `trig_notify_regina`, `trig_regina_contamination_1`, `trig_regina_contamination_2`, `trig_regina_contamination_3`, `trig_regina_contamination_4`, `trig_regina_contamination_5`, `trig_regina_contamination_6` e mais 8.
- `hw_s3_3`: pontos de spawn `boss_spawn`, `spawnpoint_actor_lughlamhfada`; gatilhos `trig_boss`, `trig_bridge_sprite`, `trig_dust01`, `trig_dust02`, `trig_hide`, `trig_lughlamhfada_start`, `trig_minimap_b`, `trig_next`, `trig_notify_lughlamhfada`, `trig_pillar` e mais 58.
- `hw_s3_4`: pontos de spawn `boss_spawn`, `ghost_spawn_01`, `ghost_spawn_02`, `spawnpoint_actor_dullahan_begin`; gatilhos `trig_bomb`, `trig_bomb_disable`, `trig_boss`, `trig_boss_2`, `trig_dullahan_start`, `trig_head_break`, `trig_head_door`, `trig_next`, `trig_notify_dullahan`, `trig_npc_player` e mais 4.
- `hw_s3_5`: pontos de spawn `spawn_point_boss`, `spawn_point_braha_a`, `spawn_point_braha_b`, `spawn_point_braha_c`, `spawn_point_braha_d`, `spawn_point_kraken_a`, `spawn_point_kraken_b`, `spawn_point_kraken_c`, `spawn_point_kraken_d`, `spawnpoint_aessidhe`; gatilhos `potal_a_trig`, `potal_b_trig`, `potal_c_trig`, `potal_d_trig`, `trig_aessidhe_start`, `trig_boss`, `trig_clip_ground_a_off`, `trig_clip_ground_a_on`, `trig_clip_ground_b_off`, `trig_clip_ground_b_on` e mais 39.
- `hw_s3_6`: pontos de spawn `boss_spawn`, `spawnpoint_arcana`, `spawnpoint_arcana_inner`; gatilhos `trig_arcana_shooter_05`, `trig_arcana_start`, `trig_boss`, `trig_hurt_enable`, `trig_next`, `trig_notify_arcana`, `trig_shield_clip`, `trig_start_arcana`, `trig_water_green`, `trig_water_purple` e mais 2.
- `hw_s3_7`: pontos de spawn `boss_spawn`, `spawnpoint_actor_claire`, `spawnpoint_actor_claire1`, `spawnpoint_npc_player`; gatilhos `trig_bgm_off`, `trig_bgm_on`, `trig_boss`, `trig_claire_end`, `trig_claire_start`, `trig_next`, `trig_notify_claire`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`, `trigger_skip_cutscene_part_B`.
- `hw_s3_8`: pontos de spawn `boss_spawn`, `spawnpoint_actor_ceara`, `spawnpoint_actor_macha`, `spawnpoint_actor_macha2`, `spawnpoint_actor_macha3`, `spawnpoint_npc_player`, `spawnpoint_npc_player2`; gatilhos `trig_bgm_under`, `trig_boss`, `trig_break_floor_2F`, `trig_freeze`, `trig_macha_during`, `trig_macha_end`, `trig_macha_start`, `trig_minimap_c`, `trig_notify_macha`, `trig_test` e mais 4.
- `hw_s3a`: pontos de spawn `spawn_point_queen`, `spawn_point_room_4_boss`, `spawnpoint_actor_callidus`, `spawnpoint_actor_regina`; gatilhos `trig_boss_callidus`, `trig_boss_regina`, `trig_callidus_start`, `trig_callidus_to_regina`, `trig_lock_break_c`, `trig_lock_c`, `trig_lock_c_a`, `trig_mapout`, `trig_next`, `trig_notify_callidus` e mais 21.
- `hw_s3b`: pontos de spawn `boss_spawn`, `ghost_spawn_01`, `ghost_spawn_02`, `spawnpoint_actor_dullahan_begin`, `spawnpoint_actor_lughlamhfada`; gatilhos `trig_bomb`, `trig_bomb_disable`, `trig_boss_dullahan`, `trig_boss_dullahan2`, `trig_boss_lughlamhfada`, `trig_bridge_sprite`, `trig_dullahan_start`, `trig_dust01`, `trig_dust02`, `trig_head_break` e mais 71.
- `hw_s3c`: pontos de spawn `boss_spawn`, `spawn_point_boss`, `spawn_point_braha_a`, `spawn_point_braha_b`, `spawn_point_braha_c`, `spawn_point_braha_d`, `spawn_point_kraken_a`, `spawn_point_kraken_b`, `spawn_point_kraken_c`, `spawn_point_kraken_d` e mais 3; gatilhos `potal_a_trig`, `potal_b_trig`, `potal_c_trig`, `potal_d_trig`, `trig_aessidhe_start`, `trig_aessidhe_to_arcana`, `trig_arcana_shooter_05`, `trig_arcana_start`, `trig_boss_aessidhe`, `trig_boss_arcana` e mais 53.
- `hw_s3d`: pontos de spawn `boss_spawn`, `boss_spawn_claire`, `spawnpoint_actor_ceara`, `spawnpoint_actor_claire`, `spawnpoint_actor_claire1`, `spawnpoint_actor_macha`, `spawnpoint_actor_macha2`, `spawnpoint_actor_macha3`, `spawnpoint_npc_player`, `spawnpoint_npc_player2`; gatilhos `trig_bgm_off`, `trig_bgm_on`, `trig_bgm_under`, `trig_boss_claire`, `trig_boss_macha`, `trig_break_floor_2F`, `trig_claire_end`, `trig_claire_first`, `trig_claire_start`, `trig_claire_to_macha` e mais 23.
- `f01_halloween`: pontos de spawn `npc_spawn_point_actor_1`, `npc_spawn_point_actor_2`, `npc_spawn_point_actor_3`; gatilhos `trig_cutscene_1`, `trig_story_freeze`, `trigger_S3E04_M05_Past`, `trigger_enable_templecam`, `trigger_enter_colhen`, `trigger_fadeout_cichol`, `trigger_fadeout_temple`, `trigger_skip_cutscene_part_A`, `trigger_sound01`, `trigger_turnoff_dragon_field` e mais 1.
- `lobby_fishingcraft_halloween`: pontos de spawn `fish_spawn_group_A`, `fish_spawn_group_B`, `fish_spawn_group_C`, `fish_spawn_group_D`, `fish_spawn_group_E`, `fish_spawn_group_F`, `fish_spawn_group_G`, `fish_spawn_group_H`, `fish_spawn_group_I`; gatilhos `trigger_get_harpoon`, `trigger_mailbox`.
- `lobby_multiplayer_halloween`: pontos de spawn —; gatilhos `trigger_fireworks`, `trigger_intro_in`, `trigger_intro_out`, `trigger_mailbox`, `trigger_minishop`.
- `p06_halloween`: pontos de spawn —; gatilhos `trig_Item_Box_0`, `trig_Item_Box_1`, `trig_item_center`, `trig_remove_status_1`, `trig_room_end_round`, `trig_room_notice_gamerule`, `trig_room_start_round`.
- `p_halloween`: pontos de spawn `spawn_boss`, `spawn_fanstic`, `spawn_normal`, `spawn_ranger`; gatilhos `trig_start`.
- `s4_lobby_multiplayer_halloween`: pontos de spawn —; gatilhos `trigger`, `trigger_afternoon`, `trigger_fireworks`, `trigger_intro_in`, `trigger_intro_out`, `trigger_mailbox`, `trigger_minishop`.
- `t01_halloween`: pontos de spawn —; gatilhos `trig_bgm_colhen_inn_sereuha_off`, `trig_bgm_colhen_inn_sereuha_on`, `trig_bgm_harp_loop_off`, `trig_bgm_harp_loop_on`, `trig_bgm_hero`, `trig_bgm_hero_off`, `trig_bgm_inn_on`, `trig_bgm_inn_on_end`, `trig_bgmoff_hero_terrace`, `trig_bgmon_hero_terrace` e mais 101.
- `t02_halloween`: pontos de spawn —; gatilhos `trig_rochest_pvp`, `trigger_ambientsound_start`, `trigger_beggar`, `trigger_changestate_square`, `trigger_changestate_wharf`, `trigger_children`, `trigger_door_open_rochest_dormitory`, `trigger_fadeout`, `trigger_fadeout_dormitory`, `trigger_fightcouple` e mais 94.
- `t04_halloween`: pontos de spawn —; gatilhos `trig_SuicideSquad`, `trig_inn`, `trig_s3ep10_bgm_off`, `trig_s3ep10_bgm_on`, `trig_totown`, `trigger_berbe_cutscene_intro`, `trigger_changestate_square`, `trigger_changestate_wharf`, `trigger_fadeout`, `trigger_fadeout_inn` e mais 11.
- `lobby_fishingcraft_winter`: pontos de spawn `fish_spawn_group_A`, `fish_spawn_group_B`, `fish_spawn_group_C`, `fish_spawn_group_D`, `fish_spawn_group_E`, `fish_spawn_group_F`, `fish_spawn_group_G`, `fish_spawn_group_H`, `fish_spawn_group_I`; gatilhos `trigger_get_harpoon`, `trigger_mailbox`.
- `s3_lobby_multiplayer_winter`: pontos de spawn —; gatilhos `trigger_fireworks`, `trigger_intro_in`, `trigger_intro_out`, `trigger_mailbox`, `trigger_minishop`, `trigger_snow`, `trigger_sound01`, `trigger_turnoff_dragon_field`, `trigger_turnon_dragon_field`.
- `t04_winter`: pontos de spawn —; gatilhos `trig_SuicideSquad`, `trig_inn`, `trig_s3ep10_bgm_off`, `trig_s3ep10_bgm_on`, `trig_totown`, `trigger_berbe_cutscene_intro`, `trigger_changestate_square`, `trigger_changestate_wharf`, `trigger_fadeout`, `trigger_fadeout_inn` e mais 13.
- `t05_school`: pontos de spawn `spawn_point_group_01`, `spawn_point_group_02`, `spawn_point_group_03`, `spawn_point_group_04`, `spawn_point_group_05`, `spawn_point_group_06`, `spawn_point_group_07`, `spawn_point_group_08`, `spawn_point_group_09`; gatilhos `bro_pillar_trig01`, `bro_pillar_trig02`, `bro_pillar_trig03`, `trig_mapout`, `trig_telepathy_start`, `trigger_assistplayer_fix`, `trigger_dragon_breath01`, `trigger_dragon_breath02`, `trigger_dragon_breath03`, `trigger_once_1` e mais 3.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/mankind` | 429 | 303 | 167.3 | 38 | — |
| `materials/models/monster/mankind` | 80 | 47 | 21.6 | — | 13 |
| `models/monster/vampire` | 160 | 43 | 7.6 | 7 | — |
| `models/monster/gremlin` | 72 | 17 | 2.2 | 1 | — |
| `effects/monster/bear` | 64 | 1 | 0.0 | — | — |

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestDifficultyInfo` | 131 | sim | sim |
| `QuestGroupComponent` | 61 | **não** | **não** |
| `QuestGoalInfo` | 58 | sim | sim |
| `QuestCommonInfo` | 41 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 40 | **não** | **não** |
| `QuestInfo` | 40 | sim | sim |
| `QuickQuestInfo` | 38 | **não** | **não** |
| `PlayGuideAddRecommandInfo` | 37 | **não** | **não** |
| `StoryGoalInfo` | 21 | sim | sim |
| `StoryTagDisplayInfo` | 17 | **não** | **não** |
| `FeatureMatrix` | 3 | sim | sim |
| `QuestConstraintInfo` | 3 | sim | sim |
| `EventTemplate` | 2 | **não** | sim |
| `TitleGoalInfo` | 1 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_event_christmas_2011_kokr` | 1:event_xmas_a |
| `quest_event_christmas_2011_oversea` | 1:event_xmas_a |
| `quest_event_christmas_2012_enus` | -1:event_xmas_a |
| `quest_event_christmas_2013_kokr` | -1:event_xmas_b, 1:event_xmas_a |
| `quest_event_christmas_2016` | **nenhuma** |
| `quest_event_halloween` | 1:p_halloween |
| `quest_event_kong` | 1:p_event |
| `quest_event_mayball_2012` | 1:p_event |
| `quest_event_nobless_christmas_2014_kokr` | -1:event_xmas14_b, 1:event_xmas_a |
| `quest_event_zhcn_defence_2012` | 1:event_xmas_a |
| `quest_event_summer_2011` | 1:01_event |
| `quest_event_foolsday_2016` | **nenhuma** |
| `quest_event_nobless_valentine_2015_kokr` | 1:02_mboss |
| `quest_event_nobless_valentine_2016_jajp` | **nenhuma** |
| `quest_event_school_battle_2017_kokr` | **nenhuma** |
| `quest_event_valentine_2014` | 1:02_mboss |
| `quest_event_child` | 1:01_mboss |
| `quest_event_child2012_enus` | 1:01_mboss |
| `quest_event_child_pet` | 1:01_mboss |
| `quest_event_christmas_2012_rudolf` | -1:event_xmas_b, 1:02c, 2:02a, 3:event_xmas_b |
| `quest_event_christmas_2012_santa` | -1:event_xmas_b, 1:02f, 2:02h, 3:02j, 4:event_xmas_b |
| `quest_event_newyear_2014` | 1:event_newyear_2014 |
| `quest_event_nobless_newyear_2015_kokr` | 1:event_newyear_2015 |
| `quest_event_tgs_2015` | **nenhuma** |
| `quest_event_halloween_2012_green` | -1:event_halloween_a, 1:03e, 2:03a, 3:event_halloween_a |
| `quest_event_halloween_2012_red` | -1:event_halloween_a, 1:03a, 2:03b, 3:event_halloween_a |
| `quest_event_halloween_2012_yellow` | -1:event_halloween_a, 1:03c, 2:03d, 3:event_halloween_a |
| `quest_event_halloween_dream_2014` | -1:event_halloween_dream, 1:02g, 2:06_mboss |
| `quest_event_nobless_winds_attack` | **nenhuma** |
| `quest_event_nobless_strange_dungeon` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/sistema-eventos-sazonais`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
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
