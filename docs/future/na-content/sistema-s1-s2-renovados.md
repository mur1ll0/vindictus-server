# Temporadas 1 e 2 renovadas (fases e mapas `_new`)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 65–77.
- **Fases do NA neste conteúdo:** 36.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** nenhuma (só variações de classes que o 1.69 já tem, ou conteúdo sem monstro próprio).
- **Mapas novos (BSP):** 74 (1358.4 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 36 (4.5 MiB).

O NA refez os mapas de Perilous Ruins, Hoarfrost, Ainle, Ortel e da Temporada 2 e trocou as fases antigas por versões `_new`. Não é conteúdo novo de jogo: é substituição. Só interessa se o objetivo for a paridade com o NA.

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s2_ep1_karu_new` | Troll Hunter | Crescent Moon Island | 65 | 20 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_kieru_new` | The Chief of Death | Crescent Moon Island | 65 | 20 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_quicia_new` | Wasp Conqueror | Crescent Moon Island | 65 | 20 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_zakarum_new` | Earth Shaker | Crescent Moon Island | 65 | 20 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_bosun_new` | Appreciate a Pirate's Greatness | Ship Graveyard | 67 | 21 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_captain_new` | Lost and Damned | Ship Graveyard | 67 | 21 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_chiefmate_new` | Appreciate a Pirate's Magnificence | Ship Graveyard | 67 | 21 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_comes_new` | Stormy Seas | Ship Graveyard | 67 | 21 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_markio_new` | Tone Deaf Siren | Ship Graveyard | 67 | 21 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_monarka_new` | Treasure Hunt | Ship Graveyard | 67 | 21 | não | 1–4 | S2EP1 | falta |
| `quest_s2_ep1_kraken_new` | Devil in the Water | — | 70 | 21 | não | 1–4 | S2EP1_X1 | falta |
| `quest_s2_ep1_rakiora_new` | A Ruler's Refuge | Crescent Moon Island | 70 | 20 | não | 1–4 | S2EP1_X1 | falta |
| `quest_s2_ep2_akanan_new` | Search for the Destiny Stone | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2 | falta |
| `quest_s2_ep2_altheron_new` | Underground City | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2 | falta |
| `quest_s2_ep2_bakram_new` | Desert Passage | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2 | falta |
| `quest_s2_ep2_desertrak_new` | The Last Meeting | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2 | falta |
| `quest_s2_ep2_extra_pantheum_new` | Death's Shadow | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2_EX | falta |
| `quest_s2_ep2_havan_new` | Memory of the Past | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2_X1 | falta |
| `quest_s2_ep2_ikrium_new` | Endless Questions | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2 | falta |
| `quest_s2_ep2_iset_new` | Desert Princess | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2_X1 | falta |
| `quest_s2_ep2_maios_new` | The Way Home | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2 | falta |
| `quest_s2_ep2_meses_new` | Voices in the Dark | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2 | falta |
| `quest_s2_ep2_zenon_new` | Cave of the Reaper | Twilight Desert | 70 | 22 | não | 1–4 | S2EP2 | falta |
| `quest_s2_ep3_benzi_new` | Just to be Sure | Misty Summit | 75 | 23 | não | 1–4 | S2EP3 | falta |
| `quest_s2_ep3_chino_new` | The Vanishing Magician | Misty Summit | 75 | 23 | não | 1–4 | S2EP3 | falta |
| `quest_s2_ep3_gianoo_new` | Crumbling Mine | Misty Summit | 75 | 23 | não | 1–4 | S2EP3 | falta |
| `quest_s2_ep3_markan_new` | Under the Moonlight | Misty Summit | 75 | 23 | não | 1–4 | S2EP3 | falta |
| `quest_s2_ep3_muspell_new` | Mine Rendezvous | Misty Summit | 75 | 23 | não | 1–4 | S2EP3 | falta |
| `quest_s2_ep3_venukan_new` | No Man's Mine | Misty Summit | 75 | 23 | não | 1–4 | S2EP3 | falta |
| `quest_s2_ep3_bark_mk1_new` | Bizarre Machine | Misty Summit | 77 | 23 | não | 1–4 | S2EP3_X1 | falta |
| `quest_s2_ep3_charles_train_new` | Charles Expedition | Misty Summit | 77 | 23 | não | 1–4 | Charles_train | falta |
| `quest_s2_ep3_juggernaut_new` | Into the Abyss | Misty Summit | 77 | 23 | não | 1–4 | S2EP3_X1 | falta |
| `quest_s2_ep4_cromcruach_new` | God of Death | Annwyn | 77 | 24 | não | 1–4 | S2EP4_4 | falta |
| `quest_s2_ep4_elahan_new` | Burning Temple | Annwyn | 77 | 24 | não | 1–4 | S2EP4_3 | falta |
| `quest_s2_ep4_lavasat_new` | Gates of Hell | Annwyn | 77 | 24 | não | 1–4 | S2EP4_2 | falta |
| `quest_s2_ep4_yulkes_new` | Desolate Malina | Annwyn | 77 | 24 | não | 1–4 | S2EP4_1 | falta |

- **Região no quadro do barco (`QuestSet`):** 20 = "Crescent Moon Island" (Lv. 65 - 70); 21 = "Ship Graveyard" (Lv. 67 - 70); 22 = "Twilight Desert" (Lv. 70 - 75); 23 = "Misty Summit" (Lv. 75 - 77); 24 = "Annwyn" (Lv. 77 - 80). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s2_ep1_bosun_new` | 1010600 | `kill npc_pirate bosun` | 1 | principal | 312100 | 0 | — |
| `quest_s2_ep1_bosun_new` | 1010601 | `kill npc_pirate bosun.*kick.*` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_bosun_new` | 1010602 | `kill npc_pirate.+lift.*` | 5 | bônus | 0 | 0 | — |
| `quest_s2_ep1_bosun_new` | 1010603 | `get item iron_ore` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_captain_new` | 1010900 | `kill npc_pirate captain` | 1 | principal | 331600 | 0 | — |
| `quest_s2_ep1_captain_new` | 1010901 | `kill npc_pirate .*(_strong_.*\|_charge_magic.*)` | 5 | bônus | 0 | 0 | — |
| `quest_s2_ep1_captain_new` | 1010902 | `armorbroken` | 3 | bônus | 0 | 0 | — |
| `quest_s2_ep1_captain_new` | 1010903 | `weakpoint_break npc_pirate captain` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_chiefmate_new` | 1010800 | `kill npc_pirate chiefmate` | 1 | principal | 312100 | 0 | — |
| `quest_s2_ep1_chiefmate_new` | 1010801 | `kill npc_pirate chiefmate .*(_normal_attack.*\|evy_magic_bolt_new.*\|ev…` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_chiefmate_new` | 1010802 | `kill npc_pirate.+lift.*` | 5 | bônus | 0 | 0 | — |
| `quest_s2_ep1_chiefmate_new` | 1010803 | `armorbroken` | 2 | bônus | 0 | 0 | — |
| `quest_s2_ep1_comes_new` | 1010500 | `kill npc_seiren comes` | 1 | principal | 312100 | 0 | — |
| `quest_s2_ep1_comes_new` | 1010501 | `get item magic_powder` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_comes_new` | 1010502 | `armorbroken` | 2 | bônus | 0 | 0 | — |
| `quest_s2_ep1_comes_new` | 1010503 | `kill npc_seiren comes .*(_strong_.*\|_charge_magic.*)` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_karu_new` | 1010100 | `kill npc_troll2 karu` | 1 | principal | 312100 | 0 | — |
| `quest_s2_ep1_karu_new` | 1010101 | `kill npc_troll2 karu.*kick.*` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_karu_new` | 1010102 | `kill.+kick.*` | 3 | bônus | 0 | 0 | — |
| `quest_s2_ep1_karu_new` | 1010103 | `get item iron_ore` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_kieru_new` | 1010300 | `kill npc_troll2 kieru` | 1 | principal | 312100 | 0 | — |
| `quest_s2_ep1_kieru_new` | 1010301 | `kill npc_troll2 .*(_strong_.*\|_charge_magic.*)` | 15 | bônus | 0 | 0 | — |
| `quest_s2_ep1_kieru_new` | 1010302 | `armorbroken` | 3 | bônus | 0 | 0 | — |
| `quest_s2_ep1_kieru_new` | 1010303 | `weakpoint_break npc_troll2 kieru` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_kraken_new` | 1011100 | `kill npc_octopus head` | 1 | principal | 925300 | 0 | — |
| `quest_s2_ep1_kraken_new` | 1011101 | `ship_broken` | 1 | principal | 0 | 0 | — |
| `quest_s2_ep1_kraken_new` | 1011102 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s2_ep1_kraken_new` | 1011103 | `weakpoint_break npc_octopus head` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_kraken_new` | 1011104 | `weakpoint_break npc_octopus head` | 4 | bônus | 0 | 0 | — |
| `quest_s2_ep1_kraken_new` | 1011105 | `weakpoint_break npc_octopus head` | 6 | bônus | 0 | 0 | — |
| `quest_s2_ep1_kraken_new` | 1011106 | `ship_hp_50` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_markio_new` | 1010700 | `kill npc_seiren markio` | 1 | principal | 312100 | 0 | — |
| `quest_s2_ep1_markio_new` | 1010701 | `kill npc_seiren.* javelin` | 3 | bônus | 0 | 0 | — |
| `quest_s2_ep1_markio_new` | 1010702 | `player_dead` | 3 | bônus | 0 | 0 | — |
| `quest_s2_ep1_markio_new` | 1010703 | `armorbroken` | 3 | bônus | 0 | 0 | — |
| `quest_s2_ep1_monarka_new` | 1011000 | `kill npc_seiren queen_monarka` | 1 | principal | 331600 | 0 | — |
| `quest_s2_ep1_monarka_new` | 1011001 | `kill npc_seiren.* javelin` | 3 | bônus | 0 | 0 | — |
| `quest_s2_ep1_monarka_new` | 1011002 | `player_dead` | 3 | bônus | 0 | 0 | — |
| `quest_s2_ep1_monarka_new` | 1011003 | `weakpoint_break npc_seiren queen_monarka` | 1 | bônus | 0 | 0 | — |
| `quest_s2_ep1_quicia_new` | 1010200 | `kill npc_hornet quicia` | 1 | principal | 312160 | 0 | — |

- `QuestDifficultyInfo`: 142 linhas no NA para 36 fases (dificuldades 2–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_pirate` | `bosun` | Longboot Matty | sim | sim | `models/monster/pirate/npc_pirate_bosun.mdl` (já no 1.69) | nv 61, HP 168000, ATK 10500, DEF 5197 (1 linhas) | 4 |
| `npc_pirate` | `*` | — | sim | classe sim, variação **não** | `models/monster/pirate/npc_pirate_chiefmate.mdl` (já no 1.69) | nv 59, HP 161000, ATK 10500, DEF 5023 (22 linhas) | 35 |
| `npc_pirate` | `captain` | Mad Willy Flint | sim | sim | `models/monster/pirate/pirate_captain.mdl` (já no 1.69) | nv 65, HP 168000, ATK 11000, DEF 6544 (2 linhas) | 5 |
| `npc_pirate` | `chiefmate` | Barnacle Bill Simmons | sim | sim | `models/monster/pirate/npc_pirate_chiefmate.mdl` (já no 1.69) | nv 59, HP 161000, ATK 10500, DEF 5023 (1 linhas) | 4 |
| `npc_seiren` | `comes` | Sea Hag Kamina | sim | sim | `models/monster/seiren/seiren_comes.mdl` (já no 1.69) | nv 59, HP 346150, ATK 15000, DEF 5023 (1 linhas) | 4 |
| `npc_troll2` | `karu` | Legtrap Kaula | sim | sim | `models/monster/troll2/troll2_karu.mdl` (já no 1.69) | nv 63, HP 168000, ATK 11000, DEF 5197 (1 linhas) | 4 |
| `npc_troll2` | `kieru` | Deathchief Kielu | sim | sim | `models/monster/troll2/troll2_kieru.mdl` (já no 1.69) | nv 65, HP 325080, ATK 15138, DEF 6544 (2 linhas) | 5 |
| `npc_troll2` | `*` | — | sim | classe sim, variação **não** | `models/monster/troll2/troll2_spear.mdl` (já no 1.69) | nv 59, HP 5175, ATK 10500, DEF 5023 (24 linhas) | 30 |
| `npc_octopus` | `head` | Kraken | sim | sim | `models/monster/kraken/kraken_body.mdl` (já no 1.69) | nv 65, HP 309600, ATK 17000, DEF 11164 (1 linhas) | 4 |
| `npc_seiren` | `markio` | Slithering Mare | sim | sim | `models/monster/seiren/seiren_markio.mdl` (já no 1.69) | nv 63, HP 168000, ATK 11000, DEF 5864 (2 linhas) | 5 |
| `npc_seiren` | `javelin` | — | sim | classe sim, variação **não** | — | — | 0 |
| `npc_seiren` | `queen_monarka` | Muckrot Monark | sim | sim | `models/monster/seiren/seiren_queen_monarka.mdl` (já no 1.69) | nv 65, HP 317765, ATK 15000, DEF 6544 (2 linhas) | 5 |
| `npc_hornet` | `quicia` | Hive Queen | sim | sim | `models/monster/hornet/hornet_quicia.mdl` (já no 1.69) | nv 61, HP 72000, ATK 11000, DEF 5197 (1 linhas) | 4 |
| `npc_hornet` | `*` | — | sim | classe sim, variação **não** | `models/monster/hornet/hornet.mdl` (falta) | nv 55, HP 1725, ATK 10500, DEF 4666 (8 linhas) | 32 |
| `npc_snake` | `rakiora` | Lakoria | sim | sim | `models/monster/snake/snake_rakiora_small.mdl` (já no 1.69) | nv 65, HP 206400, ATK 16400, DEF 9316 (2 linhas) | 4 |
| `npc_idiot` | `ballista_rakiora` | Pinned Lakoria | sim | sim | `models/monster/jelly/jelly_blood.mdl` (já no 1.69) | nv 80, HP 8580, ATK 14417, DEF 9000 (1 linhas) | 4 |
| `npc_troll2` | `zakarum` | Earthshaker Zaka | sim | sim | `models/monster/troll2/troll2_zakarum.mdl` (já no 1.69) | nv 61, HP 168000, ATK 11000, DEF 5864 (2 linhas) | 5 |
| `npc_guardian` | `akanan` | Akanan the Sluice-Keeper | sim | sim | `models/monster/guardian/guardian_akanan.mdl` (já no 1.69) | nv 54, HP 185150, ATK 11500, DEF 4666 (1 linhas) | 4 |
| `npc_guardian` | `*` | — | sim | classe sim, variação **não** | `models/monster/guardian/guardian_ikrium.mdl` (já no 1.69) | nv 54, HP 185150, ATK 11500, DEF 4666 (46 linhas) | 71 |
| `npc_grimreaper` | `altheron` | Alteron the Chief Priest | sim | sim | `models/monster/grimreaper/grimreaper_altheron.mdl` (já no 1.69) | nv 65, HP 415380, ATK 19500, DEF 5620 (1 linhas) | 4 |
| `npc_grimreaper` | `*` | — | sim | classe sim, variação **não** | `models/monster/grimreaper/grimreaper_altheron.mdl` (já no 1.69) | nv 54, HP 185150, ATK 11500, DEF 4666 (19 linhas) | 62 |
| `npc_guardian` | `bakram` | Judge Vakram | sim | sim | `models/monster/guardian/guardian_bakram.mdl` (já no 1.69) | nv 54, HP 398073, ATK 17647, DEF 4666 (2 linhas) | 5 |
| `npc_crab` | `desertrak` | Desert Roc | sim | sim | `models/monster/crab/crab_desertrak.mdl` (já no 1.69) | nv 54, HP 158700, ATK 11500, DEF 5399 (1 linhas) | 4 |
| `npc_crab` | `desert_small` | Small Desert Crab | sim | sim | `models/monster/crab/crab_desert.mdl` (já no 1.69) | nv 50, HP 2588, ATK 11000, DEF 4335 (1 linhas) | 4 |
| `npc_pantheum` | `normal` | Executioner Pantheum | sim | sim | `models/monster/pantheum/pantheum.mdl` (já no 1.69) | nv 65, HP 117600, ATK 12500, DEF 9316 (2 linhas) | 4 |
| `npc_havan` | `normal` | Havan | sim | sim | `models/monster/havan/havan.mdl` (já no 1.69) | nv 65, HP 336000, ATK 15600, DEF 9316 (3 linhas) | 5 |
| `npc_guardian` | `ikrium` | Commander Ikrium | sim | sim | `models/monster/guardian/guardian_ikrium.mdl` (já no 1.69) | nv 65, HP 415380, ATK 19679, DEF 5620 (2 linhas) | 5 |
| `npc_guardian` | `soldier` | Guardian Soldier | sim | sim | `models/monster/guardian/guardian_soldier.mdl` (já no 1.69) | nv 54, HP 5175, ATK 11000, DEF 4666 (1 linhas) | 4 |
| `npc_iset` | `return` | Iset | sim | sim | — | nv 65, HP 216000, ATK 19679, DEF 5620 (3 linhas) | 5 |
| `npc_grimreaper` | `maios` | Maios | sim | sim | `models/monster/grimreaper/grimreaper_maios.mdl` (já no 1.69) | nv 54, HP 185150, ATK 11500, DEF 4666 (1 linhas) | 4 |
| `npc_grimreaper` | `meses` | Meses | sim | sim | `models/monster/grimreaper/grimreaper_meses.mdl` (já no 1.69) | nv 54, HP 185150, ATK 11500, DEF 4666 (1 linhas) | 4 |
| `npc_grimreaper` | `zenon` | Zenon | sim | sim | `models/monster/grimreaper/grimreaper_zenon.mdl` (já no 1.69) | nv 54, HP 185150, ATK 11500, DEF 4666 (2 linhas) | 5 |
| `npc_grimreaper` | `javelin` | — | sim | classe sim, variação **não** | — | — | 0 |
| `npc_tank` | `bark_mk1` | Bark No. 1 | sim | sim | `models/monster/tank/tank_bark_mk1_body.mdl` (já no 1.69) | nv 65, HP 168000, ATK 19500, DEF 9316 (1 linhas) | 4 |
| `npc_tank_part` | `*` | — | sim | classe sim, variação **não** | `models/monster/tank/tank_bark_mk1_drill_front.mdl` (já no 1.69) | nv 65, HP 18000, ATK 13000, DEF 9316 (10 linhas) | 40 |
| `npc_gremlin2` | `benzi` | Quick-Hand Seira | sim | sim | `models/monster/gremlin2/gremlin2_benzi.mdl` (já no 1.69) | nv 58, HP 161000, ATK 12500, DEF 5023 (2 linhas) | 5 |
| `npc_gremlin2` | `*` | — | sim | classe sim, variação **não** | `models/monster/gremlin2/gremlin2.mdl` (já no 1.69) | nv 1, HP 1000, ATK 100, DEF 2806 (20 linhas) | 66 |
| `npc_miner` | `pocket_charles` | Charles with a Pouch | sim | sim | `models/monster/ratman/pocket_charles.mdl` (já no 1.69) | nv 80, HP 2632500, ATK 14417, DEF 9000 (1 linhas) | 4 |
| `npc_gremlin2` | `chino` | Crazy Masaka | sim | sim | `models/monster/gremlin2/gremlin2_chino.mdl` (já no 1.69) | nv 65, HP 180000, ATK 12500, DEF 5620 (1 linhas) | 4 |
| `npc_gremlin2` | `gianoo` | Excavator Gianoo | sim | sim | `models/monster/gremlin2/gremlin2_gianoo.mdl` (já no 1.69) | nv 54, HP 115000, ATK 12500, DEF 4666 (1 linhas) | 4 |
| `npc_juggernaut` | `normal` | Juggernaut | sim | sim | `models/monster/juggernaut/juggernaut.mdl` (já no 1.69) | nv 65, HP 412800, ATK 19500, DEF 9316 (2 linhas) | 4 |
| `npc_puppet_ogre` | `markan_dark` | Foreman Markan | sim | sim | `models/monster/puppet_ogre/puppet_ogre_markan.mdl` (já no 1.69) | nv 58, HP 189980, ATK 12500, DEF 5023 (1 linhas) | 4 |
| `npc_puppet_ogre` | `muspell_dark` | Steel Muspell | sim | sim | — | nv 65, HP 198240, ATK 12500, DEF 5620 (2 linhas) | 5 |
| `npc_puppet_goblin` | `venukan` | Elite Commander Venukan | sim | sim | `models/monster/puppet_goblin/puppet_goblin_venukan.mdl` (já no 1.69) | nv 58, HP 161000, ATK 12500, DEF 5023 (2 linhas) | 5 |
| `npc_cromcruach` | `general` | Cromm Cruaich | sim | sim | `models/monster/cromcruach/cromcruach.mdl` (já no 1.69) | nv 65, HP 433440, ATK 20250, DEF 5620 (3 linhas) | 5 |
| `npc_elahan` | `general` | Enzo | sim | sim | `models/monster/elahan/elahan.mdl` (já no 1.69) | nv 65, HP 412800, ATK 20250, DEF 5620 (3 linhas) | 5 |
| `npc_lavasat` | `general` | Lavasat the Hellacious | sim | sim | `models/monster/lavasat/lavasat.mdl` (já no 1.69) | nv 65, HP 309600, ATK 17550, DEF 5620 (1 linhas) | 4 |
| `npc_yulkes` | `general` | Inquisitor Ulchas | sim | sim | `models/monster/yulkes/yulkes.mdl` (já no 1.69) | nv 65, HP 412800, ATK 17550, DEF 5620 (3 linhas) | 5 |

- **Roteiros de animação** dos modelos novos: 152 arquivos `.txt`, 123 eventos `AE_*` distintos; 2 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (2): `AE_NPC_CUSTOM_SUMMON_ZACCO_MAX_COUNT`, `AE_TANK_PART_DIE_EFFECT`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `01_boss_new` | principal | 30.0 | falta | 409 | 15 | 2 |
| `01_mboss_new` | principal | 18.0 | falta | 401 | 9 | 2 |
| `01a_new` | principal | 30.6 | falta | 573 | 30 | 2 |
| `01b_new` | principal | 25.4 | falta | 431 | 18 | 2 |
| `01c_new` | principal | 18.0 | falta | 326 | 13 | 2 |
| `01d_new` | principal | 22.8 | falta | 344 | 10 | 3 |
| `01e_new` | principal | 18.9 | falta | 315 | 7 | 2 |
| `01f_new` | principal | 24.1 | falta | 406 | 9 | 2 |
| `01g_new` | principal | 15.7 | falta | 292 | 10 | 2 |
| `01h_new` | principal | 26.3 | falta | 511 | 13 | 3 |
| `07a_new` | principal | 17.7 | falta | 991 | 12 | 2 |
| `07b_new` | principal | 11.5 | falta | 977 | 19 | 2 |
| `07c_new` | principal | 13.3 | falta | 745 | 9 | 2 |
| `07d_new` | principal | 14.0 | falta | 789 | 8 | 2 |
| `07e_new` | principal | 15.0 | falta | 911 | 15 | 2 |
| `07f_new` | principal | 19.4 | falta | 1133 | 15 | 2 |
| `07g_new` | principal | 12.6 | falta | 817 | 10 | 2 |
| `07i_new` | principal | 11.7 | falta | 632 | 12 | 2 |
| `07j_new` | principal | 9.2 | falta | 837 | 17 | 2 |
| `09a_new` | principal | 21.4 | falta | 1341 | 31 | 2 |
| `09b_new` | principal | 26.8 | falta | 1745 | 24 | 2 |
| `09c_new` | principal | 23.9 | falta | 1826 | 31 | 2 |
| `09d_new` | principal | 10.4 | falta | 969 | 20 | 2 |
| `13_mboss_new` | principal | 5.9 | falta | 842 | 23 | 0 |
| `13a_new` | principal | 10.8 | falta | 361 | 13 | 2 |
| `13b_new` | principal | 8.5 | falta | 375 | 11 | 2 |
| `13c_new` | principal | 8.4 | falta | 457 | 10 | 2 |
| `13d_new` | principal | 8.0 | falta | 383 | 18 | 2 |
| `13e_new` | principal | 13.8 | falta | 659 | 28 | 0 |
| `13f_new` | principal | 9.1 | falta | 450 | 14 | 0 |
| `13g_new` | principal | 11.3 | falta | 619 | 34 | 2 |
| `13h_new` | principal | 8.5 | falta | 401 | 11 | 2 |
| `14_mboss_new` | principal | 1.9 | falta | 671 | 26 | 2 |
| `14a_new` | principal | 4.3 | falta | 362 | 12 | 2 |
| `14b_new` | principal | 1.0 | falta | 547 | 6 | 2 |
| `14c_new` | principal | 1.6 | falta | 692 | 18 | 2 |
| `14d_new` | principal | 2.0 | falta | 526 | 13 | 2 |
| `14e_new` | principal | 1.7 | falta | 203 | 6 | 2 |
| `14f_new` | principal | 2.9 | falta | 270 | 16 | 2 |
| `14g_new` | principal | 1.9 | falta | 396 | 13 | 2 |
| `15a_new` | principal | 7.9 | falta | 434 | 22 | 3 |
| `15b_new` | principal | 9.9 | falta | 376 | 19 | 3 |
| `15c_new` | principal | 12.4 | falta | 1007 | 21 | 3 |
| `15d_new` | principal | 9.0 | falta | 232 | 17 | 3 |
| `15e_new` | principal | 24.8 | falta | 825 | 28 | 3 |
| `15i_new` | principal | 8.5 | falta | 374 | 10 | 3 |
| `15k_new` | principal | 13.4 | falta | 301 | 14 | 3 |
| `16a_new` | principal | 44.7 | falta | 275 | 6 | 2 |
| `16b_new` | principal | 41.4 | falta | 504 | 9 | 2 |
| `16c_new` | principal | 49.7 | falta | 615 | 13 | 2 |
| `16e_new` | principal | 32.9 | falta | 294 | 10 | 2 |
| `16f_new` | principal | 16.5 | falta | 833 | 35 | 1 |
| `16h_new` | principal | 45.9 | falta | 768 | 10 | 2 |
| `16i_new` | principal | 43.1 | falta | 500 | 13 | 2 |
| `16j_new` | principal | 38.5 | falta | 327 | 10 | 2 |
| `16m_new` | principal | 17.6 | falta | 761 | 22 | 1 |
| `16n_new` | principal | 43.6 | falta | 739 | 11 | 2 |
| `3_13_new` | principal | 19.1 | falta | 965 | 58 | 2 |
| `15b_new_night` | principal | 15.1 | falta | 387 | 20 | 1 |
| `15c_new_night` | principal | 12.4 | falta | 1009 | 21 | 1 |
| `15d_new_night` | principal | 9.0 | falta | 233 | 18 | 1 |
| `15i_new_night` | principal | 8.5 | falta | 373 | 10 | 1 |
| `15j_new_night` | principal | 4.9 | falta | 301 | 14 | 1 |
| `15k_new_night` | principal | 13.4 | falta | 309 | 14 | 1 |
| `16d_new_night` | principal | 47.0 | falta | 912 | 14 | 0 |
| `16f_new_night` | principal | 16.1 | falta | 844 | 29 | 0 |
| `16g_new_night` | principal | 51.5 | falta | 634 | 14 | 0 |
| `16k_new_night` | principal | 30.4 | falta | 676 | 20 | 2 |
| `16l_new_night` | principal | 48.2 | falta | 325 | 10 | 0 |
| `16o_new_night` | principal | 45.9 | falta | 696 | 11 | 0 |
| `15f_new_dusk` | principal | 13.1 | falta | 359 | 17 | 3 |
| `15g_new_dusk` | principal | 15.8 | falta | 707 | 14 | 3 |
| `15j_new_dusk` | principal | 4.9 | falta | 305 | 15 | 3 |
| `01_boss` | principal | 5.0 | falta | 655 | 3 | 3 |

- `01_boss_new`: pontos de spawn `spawn_point_boss`, `spawn_point_room_01`, `spawn_point_room_01_a`, `spawn_point_room_01_archer`, `spawnpoint_actor_chieftain_raid`, `spawnpoint_actor_drum_stick`, `spawnpoint_actor_torch`; gatilhos `TRIG_TEST_MOVE`, `trig_assignment_start`, `trig_boss`, `trig_boss_cam`, `trig_chieftain_raid_start`, `trig_room_01`, `trig_start`, `trig_teleport`, `trigger_freeze`, `trigger_skip_cutscene` e mais 1.
- `01_mboss_new`: pontos de spawn `spawn_point_midboss`, `spawn_point_wave_01`, `spawn_point_wave_01_a`, `spawn_point_wave_02_a`, `spawn_point_wave_02_b`, `spawn_point_wave_03`, `spawn_point_wave_03_a`, `spawn_point_wave_boss`; gatilhos `cutscene_trigger_1`, `trig_room_1`, `trig_room_3`, `trig_room_4`, `trig_start`, `trigger_skip_cutscene`, `trigger_teleport_point`, `trigger_teleport_point_2`.
- `01a_new`: pontos de spawn `spawn_point_room1`, `spawn_point_room2`, `spawn_point_room3_a`, `spawn_point_room3_b`, `spawn_point_room3_c`, `spawn_point_room4`, `spawn_point_room_boss`, `spawn_point_way2`, `spawn_point_way3`, `spawnpoint_actor_wolftail`; gatilhos `trig_boss`, `trig_equalquest`, `trig_metal_wall_down`, `trig_metal_wall_up`, `trig_mon_01`, `trig_mon_02`, `trig_mon_03`, `trig_mon_04`, `trig_mon_05`, `trig_mon_06` e mais 15.
- `01b_new`: pontos de spawn `spawn_point_bridge_01`, `spawn_point_down_01`, `spawn_point_room_01`, `spawn_point_room_02`, `spawn_point_room_02_a`, `spawn_point_room_02_b`, `spawn_point_room_03`, `spawn_point_room_boss`, `spawn_point_way_01`, `spawn_point_way_02`; gatilhos `round_countdown_trigger_end2`, `trig_bridge`, `trig_bridge_01`, `trig_equalquest`, `trig_room_01`, `trig_room_02`, `trig_room_03`, `trig_tuto_01`, `trig_tuto_02`, `trig_tuto_03` e mais 5.
- `01c_new`: pontos de spawn `spawn_point_room_01`, `spawn_point_room_02`, `spawn_point_room_02_a`, `spawn_point_room_03_a`, `spawn_point_room_03_b`, `spawn_point_room_boss`, `spawnpoint_actor_shadowfang`; gatilhos `trig_areaportal01`, `trig_areaportal02`, `trig_boss`, `trig_room_01`, `trig_room_02`, `trig_room_03`, `trig_shadowfang_start`, `trig_tuto_01`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A` e mais 1.
- `01d_new`: pontos de spawn `spawn_point_room_01`, `spawn_point_room_01_a`, `spawn_point_room_02`, `spawn_point_room_02_a`, `spawn_point_room_02_b`, `spawn_point_room_boss`, `spawn_point_way_01`; gatilhos `round_countdown_trigger_end2`, `trig_Way3`, `trig_equalquest`, `trig_room_01`, `trig_room_02`, `trig_tuto_01`, `trig_way_01`, `trigger_teleport_point`.
- `01e_new`: pontos de spawn `spawn_point_room_01`, `spawn_point_room_01_boss`, `spawn_point_room_02`, `spawn_point_room_02_a`, `spawn_point_room_03`, `spawn_point_room_03_a`, `spawn_point_room_03_boss`, `spawn_point_room_03_boss_jump`, `spawn_point_way_01`; gatilhos `trig_assignment_start`, `trig_room_01`, `trig_room_02`, `trig_room_03`, `trig_tuto_2000`, `trigger_freeze`.
- `01f_new`: pontos de spawn `spawn_point_room_01`, `spawn_point_room_01_a`, `spawn_point_room_02`, `spawn_point_room_02_a`, `spawn_point_top_01`, `spawn_point_way_01`, `spawn_point_way_02`; gatilhos `round_countdown_trigger_end2`, `trig_ore`, `trig_room_01`, `trig_room_02`, `trig_subweapon_01`, `trig_way_01`, `trig_way_02`, `up_trig_1`.
- `01g_new`: pontos de spawn `spawn_point_room_01`, `spawn_point_room_02`, `spawn_point_room_02_a`, `spawn_point_room_02_b`, `spawn_point_room_boss`; gatilhos `round_countdown_trigger`, `trig_areaportal01`, `trig_door01`, `trig_room_01`, `trig_room_02`.
- `01h_new`: pontos de spawn `spawn_point_room_01`, `spawn_point_room_02`, `spawn_point_room_02_a`, `spawn_point_way_01`, `spawn_point_way_01_a`, `spawn_point_way_01_b`, `spawn_point_way_01_c`; gatilhos `round_countdown_trigger_end2`, `trig_room_01`, `trig_room_02`, `trig_room_2_2`, `trig_start_story`, `trig_tuto_01`, `trig_way_01`.
- `07a_new`: pontos de spawn `spawn_room_1`, `spawn_room_1_high`, `spawn_room_2`, `spawn_room_3`, `spawn_room_4`, `spawn_way_1`, `spawn_way_1_high`, `spawn_way_2`; gatilhos `round_countdown_trigger`, `trig_room_1`, `trig_room_2`, `trig_room_3`, `trig_room_4`, `trig_way_1`, `trig_way_2`, `trigger_spr_a`.
- `07b_new`: pontos de spawn `spawn_room_1`, `spawn_room_2`, `spawn_room_3`, `spawn_way_1`, `spawn_way_2`, `spawn_way_2_high`, `spawn_way_3`; gatilhos `round_countdown_trigger`, `trig_break_topwall`, `trig_room_1`, `trig_room_2`, `trig_room_3`, `trig_way_1`, `trig_way_2`, `trig_way_3`.
- `07c_new`: pontos de spawn `spawn_room_1`, `spawn_room_2`, `spawn_room_2_high`, `spawn_way_1`, `spawn_way_2`; gatilhos `round_countdown_trigger`, `trig_room_1`, `trig_room_2`, `trig_way_1`, `trig_way_2`, `trigger_spr_a`.
- `07d_new`: pontos de spawn `spawn_room_1`, `spawn_room_1_high`, `spawn_room_2`, `spawn_room_2_high`, `spawn_way_1`; gatilhos `round_countdown_trigger`, `trig_room_1`, `trig_room_2`, `trig_way_1`, `trigger_spr_b`, `trigger_switch_down`.
- `07e_new`: pontos de spawn `spawn_room_1`, `spawn_room_1_high`, `spawn_room_2`, `spawn_room_2_high`, `spawn_way_1`, `spawn_way_2`, `spawn_way_3`, `spawn_way_4`, `spawn_way_4_high`; gatilhos `round_countdown_trigger`, `trig_cutscene_1`, `trig_room_1`, `trig_room_2`, `trig_way_1`, `trig_way_2`, `trig_way_3`, `trig_way_4`, `trigger_skip_cutscene_part_A`, `trigger_switch_down`.
- `07f_new`: pontos de spawn `spawn_room_1`, `spawn_room_1_high`, `spawn_room_2`, `spawn_room_2_high`, `spawn_way_1`, `spawn_way_2`, `spawn_way_2_under`, `spawn_way_3`; gatilhos `round_countdown_trigger`, `trig_room_1`, `trig_room_2`, `trig_way_1`, `trig_way_2`, `trig_way_3`, `trigger_reset`, `trigger_switch_start`.
- `07g_new`: pontos de spawn `spawn_room_1`, `spawn_room_2`, `spawn_room_2_high`, `spawn_way_1`, `spawn_way_1_high`; gatilhos `round_countdown_trigger`, `trig_room_1`, `trig_room_2`, `trig_way_1`, `trigger_spr_a`, `trigger_spr_b`.
- `07i_new`: pontos de spawn `spawn_room_1`, `spawn_room_1_under`, `spawn_room_2`, `spawn_way_1`, `spawn_way_3`; gatilhos `round_countdown_trigger`, `trig_room_1`, `trig_room_2`, `trig_way_1`, `trig_way_2`, `trig_way_3`, `trigger_spr_b`.
- `07j_new`: pontos de spawn `spawn_room_1`, `spawn_room_2`, `spawn_way_1`, `spawn_way_2`, `spawn_way_2_high`, `spawn_way_3`, `spawn_way_4`; gatilhos `round_countdown_trigger`, `trig_equalquest`, `trig_equalquest_2`, `trig_room_1`, `trig_room_2`, `trig_way_1`, `trig_way_2`, `trig_way_3`, `trig_way_4`, `trigger_teleport_point`.
- `09a_new`: pontos de spawn `spawn_room_2`, `spawn_room_2a`, `spawn_room_4`, `spawn_room_5`, `spawn_room_5_boss`, `spawn_room_5a`, `spawn_way_1`, `spawn_way_2_guarder_1`, `spawn_way_2_guarder_2`, `spawn_way_2_guarder_3` e mais 4; gatilhos `round_countdown_trigger`, `round_countdown_trigger_E3`, `trig_farming`, `trig_room1a`, `trig_room2a`, `trig_room_2`, `trig_room_4_back`, `trig_room_4_front`, `trig_room_5`, `trig_start` e mais 13.
- `09b_new`: pontos de spawn `spawn_room_1`, `spawn_room_1a`, `spawn_room_3`, `spawn_room_3_boss`, `spawn_room_5`, `spawn_room_5a`, `spawn_room_equal`, `spawn_way_1`, `spawn_way_1_guarder`, `spawn_way_1_ranger` e mais 10; gatilhos `round_countdown_trigger`, `trig_equalquest`, `trig_room_1`, `trig_room_3`, `trig_room_5`, `trig_way_1`, `trig_way_2`, `trig_way_3`, `trig_way_4`, `trig_way_5` e mais 5.
- `09c_new`: pontos de spawn `spawn_room_1`, `spawn_room_2`, `spawn_room_3`, `spawn_room_4`, `spawn_room_5`, `spawn_room_6`, `spawn_room_6_boss`, `spawn_way_1`, `spawn_way_10_guarder`, `spawn_way_10_ranger` e mais 10; gatilhos `round_countdown_trigger`, `trig_3f_farming`, `trig_farming`, `trig_room_1_front`, `trig_room_2`, `trig_room_3`, `trig_room_4`, `trig_room_5`, `trig_room_6`, `trig_room_8` e mais 14.
- `09d_new`: pontos de spawn `npc_spawn_point_actor_1`, `npc_spawn_point_boss`, `spawn_new_1`, `spawn_room_2`, `spawn_way_10`, `spawn_way_new_10`; gatilhos `trig_activate_logtrap`, `trig_boss`, `trig_farming`, `trig_room_2`, `trig_room_new_1`, `trig_start`, `trig_way_10`, `trig_way_11`, `trig_way_new_10`, `trigger_active_arrowtrap` e mais 5.
- `13_mboss_new`: pontos de spawn `spawn_point_5_a`, `spawn_point_5_boss`, `spawnpoint_actor_pirate`; gatilhos `round_countdown_trigger_end2`, `trig_boss`, `trig_equal`, `trig_lock`, `trig_lock_b`, `trig_lock_break_b`, `trig_minimap_a`, `trig_minimap_b`, `trig_spawn`, `trig_teleport_1` e mais 7.
- `13a_new`: pontos de spawn `spawn_point_1_a`, `spawn_point_1_b`, `spawn_point_1_c`, `spawn_point_1_d`; gatilhos `round_countdown_trigger_end2`, `trig_lock_a`, `trig_lock_break_a`, `trig_spawn_start`, `trigger_leave_building`, `trigger_npc_13a`, `up_trig_1`, `up_trig_2`.
- `13b_new`: pontos de spawn `spawn_point_2_a`, `spawn_point_2_b`; gatilhos `round_countdown_trigger_end2`, `trig_lock_b`, `trig_lock_break_b`, `trig_spawn_2_1`, `up_trig_1`, `up_trig_2`, `up_trig_3`.
- `13c_new`: pontos de spawn `spawn_point_3_a`, `spawn_point_3_b`, `spawn_point_3_c`, `spawn_point_3_c_2`; gatilhos `round_countdown_trigger_end2`, `trig_lock_break_c`, `trig_lock_c`, `trig_portal_enable_1`, `trig_portal_enable_2`, `trig_spawn_3_1`, `trig_spawn_3_2`.
- `13d_new`: pontos de spawn `spawn_point_4_A`, `spawn_point_4_b`, `spawn_point_4_boss`; gatilhos `round_countdown_trigger_end2`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_spawn_4_1`, `trigger_leave_building`, `trigger_lock`, `trigger_npc_13d`, `trigger_signboard` e mais 3.
- `13e_new`: pontos de spawn `spawn_point_6_a`, `spawn_point_6_b`, `spawn_point_6_boss`, `spawn_point_6_c`, `spawn_point_6_d`; gatilhos `round_countdown_trigger_end2`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_lock_break_c`, `trig_lock_break_d`, `trig_lock_break_e`, `trig_lock_break_f`, `trig_lock_c` e mais 13.
- `13f_new`: pontos de spawn `spawn_point_7_a`, `spawn_point_7_b`, `spawn_point_7_boss`, `spawn_point_7_c`; gatilhos `round_countdown_trigger_end2`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_minimap_b`, `trig_spawn_f_1`, `trig_spawn_f_2`, `trig_start_2`, `up_trig_1` e mais 1.
- `13g_new`: pontos de spawn `spawn_point_8_a`, `spawn_point_8_b`, `spawn_point_8_boss`, `spawn_point_8_boss_01`, `spawn_point_8_c`, `spawn_point_8_d`, `spawn_point_8_e`, `spawn_point_8_f`, `spawn_point_treasure`, `spawnpoint_actor_seiren`; gatilhos `fog_effects_trig_01`, `fog_effects_trig_03`, `trig_boss`, `trig_equalquest`, `trig_lock_2`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_lock_break_c` e mais 18.
- `13h_new`: pontos de spawn `spawn_point_4_a`, `spawn_point_4_b`, `spawn_point_4_c`; gatilhos `round_countdown_trigger_end2`, `trig_kill_sector_1`, `trig_kill_sector_2`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_spawn_h_1`.
- `14_mboss_new`: pontos de spawn `spawn_point_8_a`, `spawn_point_8_a_1`, `spawn_point_8_b`, `spawn_point_8_boss`, `spawn_point_8_c`, `spawnpoint_actor_kieru`; gatilhos `trig_boss`, `trig_minimap`, `trig_spawn_8_7`, `trigger_cutscene_kieru_start`, `trigger_leave_building`, `trigger_npc_14_mboss`, `trigger_signboard`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`, `trigger_story_teleport_point` e mais 2.
- `14a_new`: pontos de spawn `spawn_point_1_a`, `spawn_point_1_b`, `spawn_point_1_c`, `spawn_point_treasure`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start`, `trigger_leave_building`, `trigger_npc_14a`, `trigger_signboard`.
- `14b_new`: pontos de spawn `spawn_point_2_a`, `spawn_point_2_b`, `spawn_point_2_c`, `spawn_point_2_d`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_2_1`.
- `14c_new`: pontos de spawn `spawn_point_3_a`, `spawn_point_3_b`, `spawn_point_3_boss`, `spawn_point_3_c`, `spawn_point_3_c_1`, `spawn_point_3_d`, `spawn_point_treasure`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`, `trig_minimap`, `trig_spawn_3_2`, `trig_spawn_3_3` e mais 1.
- `14d_new`: pontos de spawn `spawn_point_4_A`, `spawn_point_4_b`, `spawn_point_4_boss`, `spawn_point_4_c`, `spawn_point_4_d`, `spawn_point_4_e`, `spawn_point_treasure`; gatilhos `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_4_3`, `trig_spawn_4_4`, `trigger_leave_building`, `trigger_npc_14d`, `trigger_signboard`.
- `14e_new`: pontos de spawn `spawn_point_5_a`, `spawn_point_5_b`, `spawn_point_5_boss`, `spawn_point_5_c`, `spawn_point_treasure`; gatilhos `trig_minimap`, `trig_spawn_5_4`.
- `14f_new`: pontos de spawn `spawn_point_6_a`, `spawn_point_6_b`, `spawn_point_6_boss`, `spawn_point_treasure`; gatilhos `trig_equalquest`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_message_01`, `trig_minmap`, `trig_spawn_6_2`, `trigger_leave_building`, `trigger_npc_14f` e mais 1.
- `14g_new`: pontos de spawn `spawn_point_7_a`, `spawn_point_7_b`, `spawn_point_7_c`, `spawn_point_7_c_1`, `spawn_point_7_d`, `spawn_point_treasure`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_minimap`, `trig_spawn_7_4`, `trig_spawn_7_5`, `trig_spawn_7_6`.
- `15a_new`: pontos de spawn `spawn_point_15a_room_1`, `spawn_point_15a_room_2`, `spawn_point_15a_way_1`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start`, `trig_start`, `trigger_upstair1`, `trigger_upstair10`, `trigger_upstair11`, `trigger_upstair12` e mais 11.
- `15b_new`: pontos de spawn `spawn_point_15b_room_1`, `spawn_point_15b_room_2`, `spawn_point_15b_room_2_1`, `spawn_point_15b_room_2_2`, `spawn_point_15b_room_2_boss`, `spawn_point_15b_way_1`, `spawn_point_15b_way_2`, `spawn_point_15b_way_5`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_minimap`, `trig_spawn_a`, `trig_spawn_b`, `trig_spawn_c`, `trig_start` e mais 8.
- `15c_new`: pontos de spawn `spawn_point_15c_boss`, `spawn_point_15c_room_1`, `spawn_point_miniroom_a`, `spawn_point_miniroom_a_boss`, `spawn_point_miniroom_b`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start`, `trig_start`, `trigger_leave_building`, `trigger_miniroom_a`, `trigger_miniroom_b`, `trigger_npc_talk` e mais 1.
- `15d_new`: pontos de spawn `spawn_point_15d_boss`, `spawn_point_15d_way_1`, `spawn_point_15d_way_2`, `spawn_point_15d_way_2_1`, `spawn_point_15d_way_3`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start_1`, `trig_spawn_start_2`, `trig_start`, `trigger_leave_building`, `trigger_npc_cutscene_01`, `trigger_npc_cutscene_02` e mais 2.
- `15e_new`: pontos de spawn `spawn_point_15e_way_1`, `spawn_point_15e_way_2`, `spawn_point_15e_way_3`, `spawn_point_15e_way_4`, `spawn_point_miniroom_a_1`, `spawn_point_miniroom_a_2`, `spawn_point_miniroom_a_boss`, `spawnpoint_actor_altheron`; gatilhos `boss_room_in`, `trig_boss`, `trig_effect`, `trig_equalquest`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start_1`, `trig_spawn_start_2`, `trigger_cutscene_altheron_start` e mais 10.
- `15i_new`: pontos de spawn `spawn_point_15i_extra`, `spawn_point_15i_room_3`, `spawn_point_15i_way_2`, `spawn_point_15i_way_4`, `spawn_point_15i_way_4_1`, `spawn_point_15i_way_4_2`, `spawn_point_15i_way_4_boss`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_miniamp`, `trig_spawn_start_1`, `trig_spawn_start_2`, `trig_start`.
- `15k_new`: pontos de spawn `spawn_point_15k_room_1`, `spawn_point_15k_room_1_1`, `spawn_point_15k_room_2`, `spawn_point_15k_room_3`, `spawn_point_15k_room_3_1`, `spawn_point_15k_room_3_2`, `spawn_point_15k_way_1`, `spawn_point_15k_way_2`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start`, `trig_spawn_start_1`, `trig_spawn_start_2`, `trig_start`, `trigger_upstair3`, `trigger_upstair4` e mais 1.
- `16a_new`: pontos de spawn `spawn_point_16a_room_1`, `spawn_point_16a_room_2`, `spawn_point_16a_room_3`, `spawn_point_16a_room_4`, `spawn_point_16a_room_5`, `spawn_point_16a_room_6`, `spawn_point_16a_room_7`, `spawn_point_16a_room_8`, `spawn_point_16a_room_9`; gatilhos `round_countdown_trigger`, `trig_lock_a`, `trig_lock_break_a`, `trig_spawn_start`, `trigger_default`.
- `16b_new`: pontos de spawn `spawn_point_16b_room_1`, `spawn_point_16b_room_17`, `spawn_point_16b_room_18`, `spawn_point_16b_room_19`, `spawn_point_16b_room_2`, `spawn_point_16b_room_20`, `spawn_point_16b_room_21`, `spawn_point_16b_room_22`, `spawn_point_16b_room_23`, `spawn_point_16b_room_24` e mais 11; gatilhos `round_countdown_trigger`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_spawn_1`, `trig_spawn_2`, `trigger_default`.
- `16c_new`: pontos de spawn `spawn_point_16c_room_1`, `spawn_point_16c_room_10`, `spawn_point_16c_room_11`, `spawn_point_16c_room_12`, `spawn_point_16c_room_13`, `spawn_point_16c_room_14`, `spawn_point_16c_room_15`, `spawn_point_16c_room_16`, `spawn_point_16c_room_17`, `spawn_point_16c_room_18` e mais 19; gatilhos `round_countdown_trigger`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_lock_break_c`, `trig_lock_c`, `trig_spawn_1`, `trig_spawn_2`, `trig_spawn_3` e mais 1.
- `16e_new`: pontos de spawn `spawn_point_16e_room_1`, `spawn_point_16e_room_2`, `spawn_point_16e_room_3`, `spawn_point_16e_room_4`, `spawn_point_16e_room_5`, `spawn_point_16e_room_6`, `spawn_point_16e_room_7`, `spawn_point_16e_room_8`, `spawn_point_16e_room_9`; gatilhos `trig_break_door`, `trig_break_door_wood_hurt`, `trig_fallingrock02`, `trig_lock`, `trig_spawn_1`, `trig_spawn_2`, `trig_teleport_1`, `trigger_default`, `trigger_npc_talk`.
- `16f_new`: pontos de spawn `spawn_point_16f_room_1`, `spawn_point_16f_room_2`, `spawn_point_16f_room_3`, `spawn_point_16f_room_4`, `spawn_point_16f_room_5`, `spawn_point_16f_room_6`, `spawn_point_16f_room_7`; gatilhos `round_countdown_trigger`, `trig_lock`, `trig_lock_1`, `trig_lock_break_1`, `trig_mining_move01`, `trig_mining_move03`, `trig_spawn_1`, `trig_spawn_2`, `trig_teleport_1`, `trig_teleport_2` e mais 5.
- `16h_new`: pontos de spawn `spawn_point_16h_room_1`, `spawn_point_16h_room_10`, `spawn_point_16h_room_11`, `spawn_point_16h_room_12`, `spawn_point_16h_room_13`, `spawn_point_16h_room_14`, `spawn_point_16h_room_15`, `spawn_point_16h_room_16`, `spawn_point_16h_room_2`, `spawn_point_16h_room_3` e mais 8; gatilhos `round_countdown_trigger`, `trig_lock_a`, `trig_lock_break_a`, `trig_lock_break_c`, `trig_lock_c`, `trig_spawn_1`, `trig_spawn_2`, `trigger_default`, `trigger_gas`.
- `16i_new`: pontos de spawn `spawn_point_16i_room_1`, `spawn_point_16i_room_10`, `spawn_point_16i_room_11`, `spawn_point_16i_room_12`, `spawn_point_16i_room_13`, `spawn_point_16i_room_2`, `spawn_point_16i_room_3`, `spawn_point_16i_room_4`, `spawn_point_16i_room_5`, `spawn_point_16i_room_6` e mais 4; gatilhos `trig_equalquest_2`, `trig_lock`, `trig_spawn_1`, `trig_spawn_2`, `trig_teleport_1`, `trig_teleport_2`, `trigger_default`, `trigger_npc_talk`.
- `16j_new`: pontos de spawn `spawn_point_16l_room_1`, `spawn_point_16l_room_2`, `spawn_point_16l_room_3`, `spawn_point_16l_room_4`, `spawn_point_16l_room_5`, `spawn_point_16l_room_6`, `spawn_point_16l_room_7`, `spawn_point_16l_room_8`; gatilhos `round_countdown_trigger`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_spawn_1`, `trig_spawn_2`, `trigger_default`.
- `16m_new`: pontos de spawn `spawn_point_16m_room_1`, `spawn_point_16m_room_10`, `spawn_point_16m_room_11`, `spawn_point_16m_room_2`, `spawn_point_16m_room_3`, `spawn_point_16m_room_4`, `spawn_point_16m_room_5`, `spawn_point_16m_room_6`, `spawn_point_16m_room_7`; gatilhos `round_countdown_trigger`, `trig_lock_a`, `trig_lock_b`, `trig_lock_break_a`, `trig_lock_break_b`, `trig_spawn_1`, `trig_spawn_2`, `trig_spawn_3`, `trigge_stone_rack`, `trigger_default` e mais 1.
- `16n_new`: pontos de spawn `spawn_point_16n_room_1`, `spawn_point_16n_room_10`, `spawn_point_16n_room_11`, `spawn_point_16n_room_12`, `spawn_point_16n_room_13`, `spawn_point_16n_room_2`, `spawn_point_16n_room_3`, `spawn_point_16n_room_4`, `spawn_point_16n_room_5`, `spawn_point_16n_room_6` e mais 5; gatilhos `trig_boss`, `trig_chino_start`, `trig_lock`, `trig_spawn_1`, `trig_teleport_1`, `trigger_default`, `trigger_npc_talk`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`.
- `3_13_new`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room2_m1`, `spawn_point_room2_m2`, `spawn_point_room2_m3`, `spawn_point_room2_m4`, `spawn_point_room2_m5`, `spawn_point_room3_m1` e mais 27; gatilhos `round_countdown_trigger`, `trig_1f_start`, `trig_1f_stop`, `trig_3f_stop`, `trig_close`, `trig_env_ele`, `trig_env_sun`, `trig_fog`, `trig_lock_a`, `trig_lock_b` e mais 37.
- `15b_new_night`: pontos de spawn `spawn_point_15b_room_1`, `spawn_point_15b_room_2`, `spawn_point_15b_room_2_1`, `spawn_point_15b_room_2_2`, `spawn_point_15b_room_2_boss`, `spawn_point_15b_way_1`, `spawn_point_15b_way_2`, `spawn_point_15b_way_5`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_minimap`, `trig_spawn_a`, `trig_spawn_b`, `trig_spawn_c`, `trig_start` e mais 9.
- `15c_new_night`: pontos de spawn `spawn_point_15c_boss`, `spawn_point_15c_room_1`, `spawn_point_15c_way`, `spawn_point_miniroom_a`, `spawn_point_miniroom_a_boss`, `spawn_point_miniroom_b`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start`, `trig_start`, `trigger_leave_building`, `trigger_miniroom_a`, `trigger_miniroom_b`, `trigger_npc_talk` e mais 1.
- `15d_new_night`: pontos de spawn `spawn_point_15d_boss`, `spawn_point_15d_way_1`, `spawn_point_15d_way_2`, `spawn_point_15d_way_2_1`, `spawn_point_15d_way_3`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start_1`, `trig_spawn_start_2`, `trig_start`, `trigger_cubemap3`, `trigger_leave_building`, `trigger_npc_cutscene_01` e mais 3.
- `15i_new_night`: pontos de spawn `spawn_point_15i_extra`, `spawn_point_15i_room_3`, `spawn_point_15i_way_2`, `spawn_point_15i_way_4`, `spawn_point_15i_way_4_1`, `spawn_point_15i_way_4_2`, `spawn_point_15i_way_4_boss`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_miniamp`, `trig_spawn_start_1`, `trig_spawn_start_2`, `trig_start`.
- `15j_new_night`: pontos de spawn `spawn_point_15j_room_2`, `spawn_point_15j_room_3`, `spawn_point_15j_room_3_1`, `spawn_point_15j_room_4`, `spawn_point_15j_room_4_boss`, `spawn_point_15j_room_5`, `spawn_point_15j_room_6`; gatilhos `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start`, `trig_spawn_start_1`, `trig_start`, `trig_teleport`, `trigger_leave_building`, `trigger_npc_talk`.
- `15k_new_night`: pontos de spawn `spawn_point_15k_room_1`, `spawn_point_15k_room_1_1`, `spawn_point_15k_room_2`, `spawn_point_15k_room_3`, `spawn_point_15k_room_3_1`, `spawn_point_15k_room_3_2`, `spawn_point_15k_way_1`, `spawn_point_15k_way_2`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start`, `trig_spawn_start_1`, `trig_spawn_start_2`, `trig_start`, `trigger_upstair3`, `trigger_upstair4` e mais 1.
- `16d_new_night`: pontos de spawn `spawn_point_16d_room_1`, `spawn_point_16d_room_10`, `spawn_point_16d_room_11`, `spawn_point_16d_room_12`, `spawn_point_16d_room_13`, `spawn_point_16d_room_14`, `spawn_point_16d_room_15`, `spawn_point_16d_room_16`, `spawn_point_16d_room_17`, `spawn_point_16d_room_18` e mais 15; gatilhos `round_countdown_trigger`, `trig_bomb_spawn`, `trig_lock_a`, `trig_lock_break_a`, `trig_lock_break_c`, `trig_lock_c`, `trig_spawn_1`, `trig_spawn_2`, `trig_spawn_3`, `trigger_default`.
- `16f_new_night`: pontos de spawn `spawn_point_16f_room_1`, `spawn_point_16f_room_10`, `spawn_point_16f_room_11`, `spawn_point_16f_room_2`, `spawn_point_16f_room_3`, `spawn_point_16f_room_4`, `spawn_point_16f_room_5`, `spawn_point_16f_room_6`, `spawn_point_16f_room_7`, `spawn_point_16f_room_8` e mais 1; gatilhos `round_countdown_trigger`, `trig_lock`, `trig_lock_a`, `trig_lock_break_a`, `trig_lock_break_c`, `trig_lock_c`, `trig_spawn_1`, `trig_spawn_2`, `trig_spawn_3`, `trig_teleport_1` e mais 4.
- `16g_new_night`: pontos de spawn `spawn_point_16g_boss`, `spawn_point_16g_room_1`, `spawn_point_16g_room_2`, `spawn_point_16g_room_3`, `spawn_point_16g_room_4`, `spawn_point_16g_room_5`, `spawn_point_16g_room_6`, `spawnpoint_actor_muspell`; gatilhos `trig_boss`, `trig_equal`, `trig_lock`, `trig_muspell_start`, `trig_snowball_break`, `trig_teleport_1`, `trig_teleport_2`, `trigger_default`, `trigger_npc_talk`, `trigger_skip_cutscene` e mais 2.
- `16k_new_night`: pontos de spawn `spawn_point_16k_room_1`, `spawn_point_16k_room_2`, `spawn_point_16k_room_3`, `spawn_point_16k_room_4`, `spawn_point_16k_room_5`, `spawn_point_16k_room_6`, `spawn_point_16k_room_7`, `spawn_point_16k_room_8`, `spawn_point_16k_room_9`, `spawn_point_16k_way_1`; gatilhos `board_trigger`, `board_trigger1`, `round_countdown_trigger`, `trig_lock_a`, `trig_lock_break_a`, `trig_lock_break_c`, `trig_lock_c`, `trig_spawn_1`, `trig_spawn_2`, `trig_spawn_3` e mais 1.
- `16l_new_night`: pontos de spawn `spawn_point_16l_room_1`, `spawn_point_16l_room_2`, `spawn_point_16l_room_3`, `spawn_point_16l_room_4`, `spawn_point_16l_room_5`, `spawn_point_16l_room_6`, `spawn_point_16l_room_7`, `spawn_point_16l_room_8`; gatilhos `round_countdown_trigger`, `trig_lock_a`, `trig_lock_break_a`, `trig_lock_break_c`, `trig_lock_c`, `trig_spawn_1`, `trig_spawn_2`, `trigger_default`.
- `16o_new_night`: pontos de spawn `spawn_point_16o_room_1`, `spawn_point_16o_room_2`, `spawn_point_16o_room_3`, `spawn_point_16o_room_4`; gatilhos `trig_lock_a`, `trig_lock_break_a`, `trig_spawn_1`, `trigger_default`, `trigger_incomplete_miniroom_battle`, `trigger_miniroom_a`.
- `15f_new_dusk`: pontos de spawn `spawn_point_15f_room1`, `spawn_point_15f_room1_1`, `spawn_point_15f_room1_2`, `spawn_point_15f_room1_boss`, `spawn_point_15f_room2`, `spawn_point_15f_way_3`, `spawn_point_15f_way_4`, `spawn_point_15f_way_5`, `spawn_point_15f_way_5_1`, `spawnpoint_actor_ikrium`; gatilhos `trig_boss`, `trig_minimap`, `trig_spawn_start_1`, `trig_spawn_start_2`, `trig_start`, `trigger_cutscene_ikrium_start`, `trigger_leave_building`, `trigger_npc_talk`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A` e mais 3.
- `15g_new_dusk`: pontos de spawn `spawn_point_15g_room_2`, `spawn_point_15g_room_3`, `spawn_point_15g_room_3_1`, `spawn_point_15g_way_1`, `spawn_point_miniroom_b`; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_minimap`, `trig_spawn_start`, `trig_spawn_start_1`, `trig_start`, `trigger_miniroom_b`.
- `15j_new_dusk`: pontos de spawn `spawn_point_15j_room_2`, `spawn_point_15j_room_3`, `spawn_point_15j_room_3_1`, `spawn_point_15j_room_4`, `spawn_point_15j_room_4_boss`, `spawn_point_15j_room_5`, `spawn_point_15j_room_6`; gatilhos `trig_equalquest`, `trig_lock_1`, `trig_lock_break_1`, `trig_minimap`, `trig_spawn_start`, `trig_spawn_start_1`, `trig_start`, `trig_teleport`, `trigger_leave_building`, `trigger_teleport_point` e mais 1.
- `01_boss`: pontos de spawn `npc_spawn_point_room_1`, `npc_spawn_point_room_2`; gatilhos `trig_equal`, `trig_room`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/gremlin2` | 173 | 28 | 2.9 | — | — |
| `materials/models/monster/pirate` | 66 | 5 | 0.8 | — | — |
| `models/monster/grimreaper` | 82 | 2 | 0.5 | 1 | — |
| `models/monster/guardian` | 77 | 1 | 0.2 | — | — |

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 2308 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 2152 | **não** | **não** |
| `ManufactureMaterialInfo` | 1761 | sim | sim |
| `ItemClassInfo` | 1297 | sim | sim |
| `RandomItemRecipe_Client` | 803 | **não** | **não** |
| `EquipItemInfo` | 447 | sim | sim |
| `SelectPackageRecipe` | 432 | **não** | **não** |
| `StoryGoalInfo` | 420 | sim | sim |
| `SelectGachaRecipe_Client` | 379 | **não** | **não** |
| `AttendanceRaceReward` | 357 | **não** | **não** |
| `DressPointInfo` | 279 | **não** | **não** |
| `ItemClassRarityInfo` | 269 | **não** | **não** |
| `RandomItemV2_Client` | 264 | **não** | **não** |
| `CouponShopItemInfo` | 255 | sim | sim |
| `ShopInfo` | 220 | sim | sim |
| `QuestGoalInfo` | 201 | sim | sim |
| `EventNotifyV2Info` | 167 | **não** | **não** |
| `CustomizeDefaultInfo` | 164 | sim | sim |
| `Emotion` | 150 | **não** | **não** |
| `QuestDifficultyInfo` | 148 | sim | sim |
| `InventoryAvatarInfo` | 145 | **não** | **não** |
| `DyeableParts` | 82 | sim | sim |
| `DressPointTooltipInfo` | 79 | **não** | **não** |
| `FeedingEventGradeInfo` | 71 | **não** | **não** |
| `StoryLineSkipGroupInfo` | 70 | **não** | **não** |
| `FeatureMatrix` | 67 | sim | sim |
| `GiantRaidMinStatInfo` | 64 | **não** | **não** |
| `RandomItem_Client` | 57 | **não** | **não** |
| `CustomizePriceInfo` | 53 | sim | sim |
| `StoryTagDisplayInfo` | 53 | **não** | **não** |
| `StatusEffectGroupInfo` | 52 | sim | sim |
| `TitleInfo` | 52 | sim | sim |
| `QuestInfo` | 51 | sim | sim |
| `ManufactureRecipeInfo` | 49 | sim | sim |
| `SynthesisPackage` | 49 | sim | sim |
| `ShadowRaidRewardInfo` | 48 | **não** | **não** |
| `CustomizeItemInfo` | 45 | sim | sim |
| `CouponShopVersionInfo` | 43 | sim | sim |
| `StoryLineInfo` | 43 | sim | sim |
| `ChainBattleInfo` | 41 | **não** | **não** |
| `CustomizeColorInfo` | 40 | sim | sim |
| `QuickQuestInfo` | 40 | **não** | **não** |
| `HeroPathCompleteInfo` | 40 | **não** | **não** |
| `EquipSharingNoSyncQuestInfo` | 38 | **não** | **não** |
| `QuestCommonInfo` | 38 | **não** | **não** |
| `BingoReward` | 36 | sim | sim |
| `MirageTowerMonsterInfo_Client` | 32 | **não** | **não** |
| `QuickBulkRandomItemRecipeInfo_Client` | 30 | **não** | **não** |
| `OpenDialogByItem` | 29 | **não** | **não** |
| `FoodInfo` | 25 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s2_ep1_karu_new` | **nenhuma** |
| `quest_s2_ep1_kieru_new` | **nenhuma** |
| `quest_s2_ep1_quicia_new` | **nenhuma** |
| `quest_s2_ep1_zakarum_new` | **nenhuma** |
| `quest_s2_ep1_bosun_new` | **nenhuma** |
| `quest_s2_ep1_captain_new` | **nenhuma** |
| `quest_s2_ep1_chiefmate_new` | **nenhuma** |
| `quest_s2_ep1_comes_new` | **nenhuma** |
| `quest_s2_ep1_markio_new` | **nenhuma** |
| `quest_s2_ep1_monarka_new` | **nenhuma** |
| `quest_s2_ep1_kraken_new` | **nenhuma** |
| `quest_s2_ep1_rakiora_new` | **nenhuma** |
| `quest_s2_ep2_akanan_new` | **nenhuma** |
| `quest_s2_ep2_altheron_new` | **nenhuma** |
| `quest_s2_ep2_bakram_new` | **nenhuma** |
| `quest_s2_ep2_desertrak_new` | **nenhuma** |
| `quest_s2_ep2_extra_pantheum_new` | **nenhuma** |
| `quest_s2_ep2_havan_new` | **nenhuma** |
| `quest_s2_ep2_ikrium_new` | **nenhuma** |
| `quest_s2_ep2_iset_new` | **nenhuma** |
| `quest_s2_ep2_maios_new` | **nenhuma** |
| `quest_s2_ep2_meses_new` | **nenhuma** |
| `quest_s2_ep2_zenon_new` | **nenhuma** |
| `quest_s2_ep3_benzi_new` | **nenhuma** |
| `quest_s2_ep3_chino_new` | **nenhuma** |
| `quest_s2_ep3_gianoo_new` | **nenhuma** |
| `quest_s2_ep3_markan_new` | **nenhuma** |
| `quest_s2_ep3_muspell_new` | **nenhuma** |
| `quest_s2_ep3_venukan_new` | **nenhuma** |
| `quest_s2_ep3_bark_mk1_new` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/sistema-s1-s2-renovados`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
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
