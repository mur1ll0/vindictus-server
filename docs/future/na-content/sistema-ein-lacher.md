# Ein Lacher (fases `_equal`, equipamento igualado)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 90+.
- **Fases do NA neste conteúdo:** 0 (mais 91 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_aessidhe`, `npc_agares`, `npc_aidan`, `npc_arcana`, `npc_claire`, `npc_deathfreeze`, `npc_dullahan`, `npc_elculous`, `npc_lughlamhfada2`, `npc_macha`, `npc_marject`, `npc_rupacitus` e mais 1.
- **Mapas novos (BSP):** 0 (0.0 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 2256 (890.7 MiB).

Reaproveita os mapas das fases normais com atributos igualados. Depende de tabelas que o 1.69 não tem inteiras (`EqualQuestDifficulty`, `EqualQuestGroupInfo`, `EqualQuestItemReward`, `SimulationEqualQuestTitleInfo`) e de interface própria no cliente (`equal_blesssailingdialog.gfx`). O servidor 1.69 tem só `EqualQuestTitleReward`.

## 2. Fases (`QuestInfo` do NA)

_Nada encontrado._

- **Região no quadro do barco (`QuestSet`):** . O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_bear_return_equal`, `quest_bear_urkul_equal`, `quest_desert_havan_equal`, `quest_desert_iset_equal`, `quest_dragon_bugeikloth_equal`, `quest_dragon_elculous_equal`, `quest_dragon_siglint_equal`, `quest_giant_spider_laghodessa_equal` e mais 83.

### Objetivos (`QuestGoalInfo`)

_Nada encontrado._

- `QuestDifficultyInfo`: 91 linhas no NA para 91 fases (dificuldades 999–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_bear` | `return` | Giant Polar Bear | não identificada | sim | `models/monster/bear/bear_return.mdl` (já no 1.69) | nv 40, HP 46200, ATK 4824, DEF 2503 (2 linhas) | 2 |
| `npc_bear` | `urkul_normal` | Irukul | não identificada | sim | `models/monster/bear/bear_urkul.mdl` (já no 1.69) | nv 58, HP 32200, ATK 7737, DEF 4023 (2 linhas) | 2 |
| `npc_havan` | `normal` | Havan | sim | sim | `models/monster/havan/havan.mdl` (já no 1.69) | nv 65, HP 336000, ATK 15600, DEF 9316 (3 linhas) | 5 |
| `npc_iset` | `return` | Iset | sim | sim | — | nv 65, HP 216000, ATK 19679, DEF 5620 (3 linhas) | 5 |
| `npc_dragon` | `bugeikloth` | Beokros | sim | sim | `models/monster/dragon/ep10_dragon_bugeikloth.mdl` (já no 1.69) | nv 66, HP 121579, ATK 11983, DEF 9606 (3 linhas) | 1 |
| `npc_dragon` | `elculous` | Elchulus | sim | sim | `models/monster/dragon/ep10_dragon_elculous.mdl` (já no 1.69) | nv 66, HP 88200, ATK 9218, DEF 9606 (3 linhas) | 2 |
| `npc_dragon` | `siglint` | Siglint | sim | sim | `models/monster/dragon/ep10_dragon_siglint.mdl` (já no 1.69) | nv 66, HP 112829, ATK 11983, DEF 9606 (3 linhas) | 2 |
| `npc_giant_spider` | `laghodessa` | Thorn Laghodessa | sim | sim | `models/monster/giant_spider/giant_spider_laghodessa.mdl` (já no 1.69) | nv 48, HP 46200, ATK 6061, DEF 3136 (2 linhas) | 2 |
| `npc_giant_spider` | `queen` | Spider Queen | sim | sim | `models/monster/giant_spider/giant_spider_queen.mdl` (já no 1.69) | nv 62, HP 52920, ATK 9731, DEF 5749 (2 linhas) | 2 |
| `npc_glasgavelen` | `general` | Glas Ghaibhleann | sim | sim | `models/monster/glasgavelen/glasgavelen.mdl` (já no 1.69) | nv 65, HP 117600, ATK 9218, DEF 7205 (3 linhas) | 2 |
| `npc_gnoll` | `blackbreeze` | Black Breeze | sim | sim | `models/monster/gnoll_new/gnoll_blackbreeze_new.mdl` (falta) | nv 34, HP 13860, ATK 3944, DEF 2028 (2 linhas) | 2 |
| `npc_gnoll` | `raid_chieftain` | Gnoll Chieftain | sim | sim | `models/monster/gnoll_new/gnoll_chieftain_raid_new.mdl` (falta) | nv 19, HP 27720, ATK 4525, DEF 2343 (2 linhas) | 2 |
| `npc_gnoll` | `scarredblack` | Warchief Black Scar | sim | sim | `models/monster/gnoll2/gnoll_warchief_scarredblack.mdl` (já no 1.69) | nv 42, HP 90622, ATK 7690, DEF 2655 (2 linhas) | 1 |
| `npc_gnoll` | `scarredblack_strong` | Warchief Black Scar | sim | sim | `models/monster/gnoll2/gnoll_warchief_scarredblack_strong.mdl` (já no 1.69) | nv 44, HP 39270, ATK 5447, DEF 2806 (2 linhas) | 2 |
| `npc_goblin` | `extra_jagursh` | Spear Instructor Jagursh | sim | sim | `models/monster/goblin2/goblin2_jagursh.mdl` (já no 1.69) | nv 61, HP 62370, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_goblin` | `extra_kakrish` | Commander Kakrish | sim | sim | `models/monster/goblin2/goblin2_kakrish.mdl` (já no 1.69) | nv 61, HP 68040, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_goblin` | `extra_kanjel` | Information Chief Kanjel | sim | sim | `models/monster/goblin2/goblin2_kanjel.mdl` (já no 1.69) | nv 61, HP 62370, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_goblin` | `extra_prompush` | Explosive Expert Prompush | sim | sim | `models/monster/goblin2/goblin2_prompush.mdl` (já no 1.69) | nv 61, HP 62370, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_goblin` | `kakrish` | Commander Kakrish | sim | sim | `models/monster/goblin2/goblin2_kakrish.mdl` (já no 1.69) | nv 60, HP 66990, ATK 8090, DEF 4197 (2 linhas) | 2 |
| `npc_goblin` | `kanjel` | Information Chief Kanjel | sim | sim | `models/monster/goblin2/goblin2_kanjel.mdl` (já no 1.69) | nv 60, HP 58800, ATK 8090, DEF 4197 (2 linhas) | 1 |
| `npc_goblin` | `larken` | Raiding Party Captain Larken | sim | sim | `models/monster/goblin2/goblin2_larken.mdl` (já no 1.69) | nv 61, HP 146286, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_golem` | `ahglan` | Ahglan | sim | sim | `models/monster/golem/golem_ahglan.mdl` (já no 1.69) | nv 64, HP 178794, ATK 12369, DEF 6930 (3 linhas) | 2 |
| `npc_golem` | `colru` | Craftsman Colru | sim | sim | `models/monster/golem/golem_colru.mdl` (já no 1.69) | nv 66, HP 83160, ATK 9218, DEF 7205 (2 linhas) | 2 |
| `npc_kadan` | `general` | Keaghan | sim | sim | `models/monster/kadan/kadan.mdl` (já no 1.69) | nv 66, HP 227556, ATK 11983, DEF 3842 (3 linhas) | 2 |
| `npc_kobold` | `calm` | Calm Ezroch | sim | sim | `models/monster/kobold2/kobold_calm.mdl` (já no 1.69) | nv 54, HP 39928, ATK 7069, DEF 3666 (2 linhas) | 2 |
| `npc_kobold` | `chill` | Cold Imich | sim | sim | `models/monster/kobold/kobold_chill.mdl` (já no 1.69) | nv 56, HP 43148, ATK 7397, DEF 3853 (2 linhas) | 2 |
| `npc_kobold` | `coward` | Yellow-bellied Ewynsoch | sim | sim | `models/monster/kobold2/kobold_coward.mdl` (já no 1.69) | nv 50, HP 36225, ATK 6396, DEF 3335 (2 linhas) | 2 |
| `npc_linotoss` | `general` | Lionotus | sim | sim | `models/monster/linotoss/general.mdl` (já no 1.69) | nv 65, HP 122808, ATK 11061, DEF 9606 (3 linhas) | 2 |
| `npc_lizardman` | `chiulin` | Novice Chiulin | sim | sim | `models/monster/lizardman/lizardman_chiulin.mdl` (já no 1.69) | nv 62, HP 107520, ATK 8462, DEF 6191 (2 linhas) | 2 |
| `npc_lizardman` | `ekinar` | Assassin Ekinar | sim | sim | `models/monster/lizardman/lizardman_ekinar.mdl` (já no 1.69) | nv 62, HP 231168, ATK 12693, DEF 5306 (2 linhas) | 2 |
| `npc_lizardman` | `ingkara` | Shadow Shaman Ingkara | sim | sim | `models/monster/lizardman/lizardman_ingkara.mdl` (já no 1.69) | nv 62, HP 231168, ATK 12693, DEF 5306 (2 linhas) | 2 |
| `npc_lizardman` | `keser` | Chaser Keser | sim | sim | `models/monster/lizardman/lizardman_keser.mdl` (já no 1.69) | nv 61, HP 107520, ATK 8462, DEF 4422 (2 linhas) | 2 |
| `npc_mankind` | `cloyan` | Cloyan | sim | sim | `models/monster/mankind/mankind_cloyan.mdl` (já no 1.69) | nv 62, HP 67200, ATK 8462, DEF 5306 (2 linhas) | 2 |
| `npc_mankind` | `ingkells` | Ingkells | sim | sim | `models/monster/mankind/mankind_ingkells.mdl` (já no 1.69) | nv 64, HP 166874, ATK 8835, DEF 6468 (2 linhas) | 2 |
| `npc_mankind` | `silberin` | Silberin | sim | sim | `models/monster/mankind/mankind_silberin.mdl` (já no 1.69) | nv 63, HP 50400, ATK 8835, DEF 5544 (2 linhas) | 2 |
| `npc_ogre` | `blackhammer` | Warlord Black Hammer | sim | sim | `models/monster/ogre/ogre_blackhammer.mdl` (já no 1.69) | nv 60, HP 164346, ATK 10517, DEF 5036 (2 linhas) | 2 |
| `npc_ogre` | `bloodfist` | Executor Blood Fist | sim | sim | `models/monster/ogre/ogre_bloodfist.mdl` (já no 1.69) | nv 60, HP 164346, ATK 8899, DEF 5036 (2 linhas) | 2 |
| `npc_ogre` | `centurion` | Ogre Centurion | sim | sim | `models/monster/ogre/ogre_centurion.mdl` (já no 1.69) | nv 60, HP 42000, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_ogre` | `jirkal` | Gatekeeper Jirkal | sim | sim | `models/monster/ogre/ogre_jirkal.mdl` (já no 1.69) | nv 60, HP 58800, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_ogre` | `ridden` | Controlled Black Hammer | sim | sim | `models/monster/ogre/ogre_blackhammer_comeback.mdl` (já no 1.69) | nv 64, HP 325080, ATK 8835, DEF 4620 (3 linhas) | 2 |
| `npc_ogre` | `combat_shakal` | Shining Shakarr | sim | sim | `models/monster/ogre/ogre_combat_shakal.mdl` (já no 1.69) | nv 65, HP 429828, ATK 11983, DEF 6244 (2 linhas) | 2 |
| `npc_ogre` | `titan` | Titan | sim | sim | `models/monster/ogre/ogre_titan.mdl` (já no 1.69) | nv 62, HP 159289, ATK 8899, DEF 6191 (3 linhas) | 2 |
| `npc_claire` | `general` | Inquisitor Claire | **não** (só no NA) | **não** | `models/monster/claire/claire.mdl` (falta) | nv 100, HP 17875000, ATK 22000, DEF 21500 (6 linhas) | 0 |
| `npc_elculous` | `general` | Eternal Elchulus | **não** (só no NA) | **não** | `models/monster/elculous_strong/elculous_strong.mdl` (falta) | nv 100, HP 19662500, ATK 23000, DEF 22000 (6 linhas) | 0 |
| `npc_macha` | `general` | Macha | **não** (só no NA) | **não** | `models/monster/macha/macha.mdl` (falta) | nv 100, HP 17875000, ATK 24000, DEF 22500 (6 linhas) | 0 |
| `npc_agares` | `general` | Agares | **não** (só no NA) | **não** | `models/monster/agares/agares.mdl` (falta) | nv 100, HP 21450000, ATK 25000, DEF 25000 (6 linhas) | 0 |
| `npc_lughlamhfada2` | `general` | Lugh Lamhfada | **não** (só no NA) | **não** | `models/monster/lughlamhfada2/lughlamhfada2.mdl` (falta) | nv 100, HP 25740000, ATK 25500, DEF 26000 (6 linhas) | 0 |
| `npc_selren` | `general` | Succubus Selren | **não** (só no NA) | **não** | `models/monster/selren/selren.mdl` (falta) | nv 100, HP 21450000, ATK 25500, DEF 26500 (6 linhas) | 0 |
| `npc_marject` | `general` | Marject | **não** (só no NA) | **não** | `models/monster/marject/marject.mdl` (falta) | nv 100, HP 24667500, ATK 26000, DEF 27000 (6 linhas) | 0 |
| `npc_regina` | `queen` | Regina | sim | sim | `models/monster/regina/regina.mdl` (já no 1.69) | nv 90, HP 673200, ATK 14924, DEF 13000 (3 linhas) | 2 |
| `npc_woodenelf` | `general` | Callidus | sim | sim | `models/monster/woodenelf/woodenelf_general.mdl` (já no 1.69) | nv 83, HP 634500, ATK 9000, DEF 11600 (2 linhas) | 2 |
| `npc_woodenelf` | `akadus` | Akadus | sim | sim | `models/monster/woodenelf/woodenelf_akadus.mdl` (já no 1.69) | nv 83, HP 485000, ATK 15000, DEF 12760 (2 linhas) | 2 |
| `npc_ancient_glasgavelen` | `general` | Lord Glas Ghaibhleann | sim | sim | `models/monster/glasgavelen_2/glasgavelen_2.mdl` (já no 1.69) | nv 90, HP 498000, ATK 16400, DEF 13000 (3 linhas) | 2 |
| `npc_gnoll` | `ancient_wolf` | Ancient Werewolf | sim | sim | `models/monster/gnoll2/_gnoll_ancient_wolf.mdl` (já no 1.69) | nv 83, HP 260000, ATK 15000, DEF 11600 (2 linhas) | 1 |
| `npc_lughlamhfada` | `general` | Lugh Lamhfada | sim | sim | `models/monster/lughlamhfada/lughlamhfada.mdl` (já no 1.69) | nv 90, HP 606000, ATK 18368, DEF 13000 (3 linhas) | 2 |
| `npc_creta` | `capitan` | Valus | sim | sim | `models/monster/creta/creta_capitan.mdl` (já no 1.69) | nv 83, HP 552000, ATK 16800, DEF 11600 (2 linhas) | 2 |
| `npc_goblin` | `captain` | Judge Jamiroff | sim | classe sim, variação **não** | `models/monster/goblin3/goblin3_captain.mdl` (falta) | nv 83, HP 512000, ATK 15000, DEF 11600 (2 linhas) | 0 |
| `npc_kobold` | `cook` | Orlaith | sim | classe sim, variação **não** | `models/monster/kobold3/kobold3_cook.mdl` (falta) | nv 83, HP 485000, ATK 15000, DEF 11600 (2 linhas) | 0 |
| `npc_kobold` | `doctor` | Odhran the Maniac | sim | classe sim, variação **não** | `models/monster/kobold3/kobold3_doctor.mdl` (falta) | nv 83, HP 485000, ATK 15000, DEF 11600 (2 linhas) | 0 |
| `npc_ogre` | `sixeye` | Hexad | sim | classe sim, variação **não** | `models/monster/ogre2/ogre2_sixeye.mdl` (falta) | nv 83, HP 512000, ATK 15000, DEF 11600 (2 linhas) | 0 |
| `npc_goblin` | `special_forces` | Captain Baethan | sim | classe sim, variação **não** | `models/monster/goblin3/goblin3_special_forces.mdl` (falta) | nv 83, HP 512000, ATK 15000, DEF 11600 (2 linhas) | 0 |
| `npc_deathfreeze` | `arcbard` | Erkanbald | **não** (só no NA) | **não** | `models/monster/deathfreeze/deathfreeze_arcbard.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (2 linhas) | 0 |
| `npc_kobold` | `cannon` | Abadok | sim | classe sim, variação **não** | `models/monster/kobold3/kobold3_cannon.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (2 linhas) | 0 |
| `npc_deathfreeze` | `dubanak` | Duvanak | **não** (só no NA) | **não** | `models/monster/deathfreeze/deathfreeze_dubanak.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (2 linhas) | 0 |
| `npc_dullahan` | `general` | Dullahan | **não** (só no NA) | **não** | `models/monster/dullahan/dullahan.mdl` (falta) | nv 95, HP 10442250, ATK 19400, DEF 17500 (4 linhas) | 0 |
| `npc_deathfreeze` | `johanus` | Johanus | **não** (só no NA) | **não** | `models/monster/deathfreeze/deathfreeze_johanus.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (2 linhas) | 0 |
| `npc_kobold` | `saw` | Eviscerator | sim | classe sim, variação **não** | `models/monster/kobold3/kobold3_saw.mdl` (falta) | nv 92, HP 1190000, ATK 21120, DEF 15000 (2 linhas) | 0 |
| `npc_aessidhe` | `general` | Aes Sidhe | **não** (só no NA) | **não** | `models/monster/aessidhe/aessidhe.mdl` (falta) | nv 95, HP 13000000, ATK 20400, DEF 18000 (4 linhas) | 0 |
| `npc_arcana` | `general` | Arcana | **não** (só no NA) | **não** | `models/monster/arcana/arcana.mdl` (falta) | nv 95, HP 13000000, ATK 20700, DEF 19000 (4 linhas) | 0 |
| `npc_goblin` | `wild_breeder` | Trainer Ruffman | sim | classe sim, variação **não** | `models/monster/goblin4/goblin4_breeder.mdl` (falta) | nv 93, HP 1190000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_ogre` | `deathfreeze_glodarmor` | Guardian Rashanad | sim | classe sim, variação **não** | `models/monster/ogre3/ogre3_deathfreeze_glodarmor.mdl` (falta) | nv 93, HP 595000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_goblin` | `wild_greed` | Lubash the Usurper | sim | classe sim, variação **não** | `models/monster/goblin4/goblin4_greed.mdl` (falta) | nv 93, HP 595000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_ogre` | `deathfreeze_guardian` | Holy Warrior Amos | sim | classe sim, variação **não** | `models/monster/ogre3/ogre3_deathfreeze_guardian.mdl` (falta) | nv 93, HP 1190000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_ogre` | `deathfreeze_icebound` | Cold Shaban | sim | classe sim, variação **não** | `models/monster/ogre3/ogre3_deathfreeze_icebound.mdl` (falta) | nv 93, HP 1190000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_goblin` | `wild_magic` | Quartermaster Ergash | sim | classe sim, variação **não** | `models/monster/goblin4/goblin4_magic.mdl` (falta) | nv 93, HP 595000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_rupacitus` | `general` | Rupacitus | **não** (só no NA) | **não** | `models/monster/rupacitus/rupacitus.mdl` (falta) | nv 95, HP 13000000, ATK 21100, DEF 20000 (4 linhas) | 0 |
| `npc_goblin` | `wild_strong` | Striker Antinoff | sim | classe sim, variação **não** | `models/monster/goblin4/goblin4_strong.mdl` (falta) | nv 93, HP 595000, ATK 18200, DEF 16000 (2 linhas) | 0 |
| `npc_aidan` | `general` | Aodhan | **não** (só no NA) | **não** | `models/monster/aidan/aidan.mdl` (falta) | nv 100, HP 24667500, ATK 26000, DEF 27600 (5 linhas) | 0 |
| `npc_succubus` | `succubus` | Succubus | sim | sim | `models/monster/succubus/succubus.mdl` (já no 1.69) | nv 62, HP 75600, ATK 8462, DEF 5749 (2 linhas) | 2 |
| `npc_toad` | `thor` | Thor | sim | sim | `models/monster/toad/thor.mdl` (já no 1.69) | nv 63, HP 110880, ATK 8835, DEF 6930 (3 linhas) | 2 |
| `npc_troll` | `famenu` | Famenu | sim | sim | `models/monster/troll/troll_famenu.mdl` (já no 1.69) | nv 58, HP 43470, ATK 7737, DEF 4828 (2 linhas) | 2 |
| `npc_troll` | `klaus` | Klaus | sim | sim | `models/monster/troll/troll_klaus.mdl` (já no 1.69) | nv 60, HP 53382, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_troll` | `meperdu` | Meperdu | sim | sim | `models/monster/troll/troll_meperdu.mdl` (já no 1.69) | nv 58, HP 41860, ATK 7737, DEF 4828 (2 linhas) | 1 |
| `npc_troll` | `taonu` | Taonu | sim | sim | `models/monster/troll/troll_taonu.mdl` (já no 1.69) | nv 60, HP 48216, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_troll` | `zyarga` | Zyarga | sim | sim | `models/monster/troll/troll_zyarga.mdl` (já no 1.69) | nv 60, HP 47040, ATK 8090, DEF 5036 (2 linhas) | 2 |
| `npc_vamplord` | `normal` | The Blood Lord | não identificada | sim | `models/monster/vamplord/vamplord_normal.mdl` (já no 1.69) | nv 48, HP 38808, ATK 6061, DEF 3136 (2 linhas) | 2 |
| `npc_cromcruach` | `general` | Cromm Cruaich | sim | sim | `models/monster/cromcruach/cromcruach.mdl` (já no 1.69) | nv 65, HP 433440, ATK 20250, DEF 5620 (3 linhas) | 5 |
| `npc_yulkes` | `general` | Inquisitor Ulchas | sim | sim | `models/monster/yulkes/yulkes.mdl` (já no 1.69) | nv 65, HP 412800, ATK 17550, DEF 5620 (3 linhas) | 5 |
| `npc_yeti` | `bighorn` | Big Horn | sim | sim | `models/monster/yeti/yeti_bighorn.mdl` (já no 1.69) | nv 52, HP 37433, ATK 6730, DEF 3499 (2 linhas) | 2 |
| `npc_yeti` | `blackvalley` | Black Belly | sim | sim | `models/monster/yeti/yeti_blackvalley.mdl` (já no 1.69) | nv 56, HP 109383, ATK 11095, DEF 3853 (2 linhas) | 2 |
| `npc_yeti` | `rockjaw` | Rockjaw | sim | sim | `models/monster/yeti/yeti_rockjaw.mdl` (já no 1.69) | nv 54, HP 107307, ATK 10603, DEF 3666 (2 linhas) | 2 |

- **Roteiros de animação** dos modelos novos: 217 arquivos `.txt`, 383 eventos `AE_*` distintos; 204 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (204): `AE_ADD_ACCUM_STATUS_EFFECT`, `AE_AESSIDHE_ACTIVATE_ANCHORS`, `AE_AESSIDHE_ACTIVATE_BLOCK_SLIDE`, `AE_AESSIDHE_ACTIVATE_CLIPS`, `AE_AESSIDHE_ACTIVATE_PORTAL_PLANE`, `AE_AESSIDHE_ACTIVATE_STORM`, `AE_AESSIDHE_ACTIVATE_VACUUM`, `AE_AESSIDHE_ATTACK_ALL_SPEARS`, `AE_AESSIDHE_ATTACK_SPEAR`, `AE_AESSIDHE_CHANGE_MOVETYPE`, `AE_AESSIDHE_CREATE_SPEAR`, `AE_AESSIDHE_DEACTIVATE_ANCHORS`, `AE_AESSIDHE_DEACTIVATE_BLOCK_SLIDE`, `AE_AESSIDHE_DEACTIVATE_VACUUM`, `AE_AESSIDHE_FIND_CHASING_TARGET`, `AE_AESSIDHE_LAZER_END`, `AE_AESSIDHE_LAZER_FIRE`, `AE_AESSIDHE_PORTAL_NORMAL_EFFECT`, `AE_AESSIDHE_PORTAL_WARNING_EFFECT`, `AE_AESSIDHE_REMOVE_ALL_SPEARS` e mais 184.

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/selren` | 77 | 77 | 76.4 | — | — |
| `materials/models/monster/aessidhe` | 34 | 34 | 70.3 | — | 1 |
| `materials/models/monster/claire` | 142 | 142 | 60.5 | — | 10 |
| `materials/models/monster/aidan` | 55 | 55 | 48.3 | — | 1 |
| `materials/models/monster/goblin4` | 77 | 77 | 39.7 | — | — |
| `materials/models/monster/elculous_strong` | 12 | 12 | 32.0 | — | — |
| `materials/models/monster/arcana` | 130 | 130 | 30.6 | — | 5 |
| `models/monster/arcana` | 41 | 41 | 30.4 | 1 | — |
| `materials/models/monster/rupacitus` | 21 | 21 | 24.5 | — | — |
| `models/monster/elculous_strong` | 32 | 32 | 24.2 | — | — |
| `models/monster/macha` | 42 | 42 | 23.5 | 4 | — |
| `models/monster/claire` | 81 | 81 | 22.4 | 6 | — |
| `materials/models/monster/ogre2` | 45 | 45 | 22.2 | — | — |
| `models/monster/lughlamhfada2` | 27 | 27 | 21.7 | 1 | — |
| `models/monster/aessidhe` | 50 | 50 | 21.2 | 1 | — |
| `models/monster/deathfreeze` | 114 | 114 | 20.4 | 4 | — |
| `models/monster/goblin4` | 79 | 79 | 18.2 | — | — |
| `models/monster/aidan` | 38 | 38 | 17.9 | 1 | — |
| `materials/models/monster/dullahan` | 13 | 13 | 17.8 | — | — |
| `materials/models/monster/ogre3` | 29 | 29 | 16.8 | — | — |
| `models/monster/dullahan` | 37 | 37 | 16.7 | 1 | — |
| `models/monster/kobold3` | 65 | 65 | 16.6 | — | — |
| `materials/models/monster/macha` | 47 | 47 | 15.3 | — | 2 |
| `models/monster/ogre2` | 33 | 33 | 15.0 | 3 | — |
| `sound/monster/rupacitus` | 27 | 27 | 14.6 | — | — |
| `materials/models/monster/agares` | 10 | 10 | 14.0 | — | 1 |
| `sound/monster/dullahan` | 28 | 28 | 13.5 | — | — |
| `models/monster/marject` | 22 | 22 | 13.4 | 1 | — |
| `materials/models/monster/marject` | 7 | 7 | 12.7 | — | — |
| `sound/monster/arcana` | 38 | 38 | 12.3 | — | — |
| `models/monster/ogre3` | 40 | 40 | 12.1 | — | — |
| `models/monster/agares` | 14 | 14 | 11.8 | 1 | — |
| `models/monster/selren` | 19 | 19 | 11.8 | — | — |
| `models/monster/rupacitus` | 20 | 20 | 10.9 | — | — |
| `materials/models/monster/lughlamhfada2` | 32 | 32 | 10.0 | — | 6 |
| `sound/monster/aessidhe` | 49 | 49 | 9.5 | — | — |
| `materials/models/monster/goblin3` | 9 | 9 | 8.0 | — | — |
| `materials/models/monster/deathfreeze` | 39 | 39 | 7.7 | — | — |
| `models/monster/goblin3` | 40 | 40 | 7.3 | 1 | — |
| `sound/monster/ogre3` | 16 | 16 | 6.1 | — | — |
| `sound/monster/macha` | 42 | 42 | 3.9 | — | — |
| `sound/monster/deathfreeze` | 18 | 18 | 2.2 | — | — |
| `sound/monster/aidan` | 56 | 56 | 1.7 | — | — |
| `sound/monster/agares` | 22 | 22 | 1.2 | — | — |
| `sound/monster/claire` | 20 | 20 | 1.2 | — | — |

_Mais 11 pastas menores omitidas (367 arquivos)._

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/monster_bone_flinch.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_flyer.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/npc_talk_menu.txt` | 9 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 108 | mesclar no arquivo do 1.69 |
| `scripts/sequencial_motion.txt` | 1 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `SelectPackageRecipe` | 309 | **não** | **não** |
| `QuestGroupComponent` | 181 | **não** | **não** |
| `QuestDifficultyInfo` | 102 | sim | sim |
| `QuestInfo` | 101 | sim | sim |
| `BattlePassRewardInfo` | 72 | **não** | **não** |
| `AccountMissionGoalInfo` | 55 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 32 | **não** | **não** |
| `StoryGoalInfo` | 31 | sim | sim |
| `CouponShopItemInfo` | 24 | sim | sim |
| `PatternInfoV2` | 24 | **não** | **não** |
| `ShopInfo` | 24 | sim | sim |
| `ItemClassInfo` | 23 | sim | sim |
| `QuestGoalInfo` | 20 | sim | sim |
| `StatusEffectGroupInfo` | 20 | sim | sim |
| `FeatureMatrix` | 19 | sim | sim |
| `EventNotifyV2Info` | 12 | **não** | **não** |
| `PatternInfo` | 12 | sim | sim |
| `HeroJumpChallengeInfo` | 11 | **não** | **não** |
| `MissionGuideMissionInfo` | 11 | **não** | **não** |
| `SimulationEqualQuestTitleInfo` | 7 | **não** | **não** |
| `EqualQuestItemReward` | 6 | **não** | **não** |
| `CouponAlertInfo` | 5 | **não** | **não** |
| `EventNotifyMainRewardInfo` | 4 | **não** | **não** |
| `MissionGuideRewardInfo` | 4 | **não** | **não** |
| `RandomItemV2_Client` | 4 | **não** | **não** |
| `StoryLineInfo` | 4 | sim | sim |
| `RankerIconInfo` | 3 | **não** | **não** |
| `SelectPackageHideDuplicateInfo` | 3 | **não** | **não** |
| `CouponShopVersionInfo` | 2 | sim | sim |
| `FoodInfo` | 2 | sim | sim |
| `QuestGroupInfo` | 2 | **não** | **não** |
| `TutorialPanelInfo` | 2 | **não** | **não** |
| `AttendanceReward` | 1 | sim | sim |
| `BingoReward` | 1 | sim | sim |
| `EqualQuestInfo` | 1 | sim | sim |
| `FeedingEventGradeInfo` | 1 | **não** | **não** |
| `HelpBookInfo` | 1 | **não** | **não** |
| `HeroJumpRewardInfo` | 1 | **não** | **não** |
| `OpenDialogByItem` | 1 | **não** | **não** |
| `RandomItemClassID` | 1 | **não** | **não** |
| `TitleInfo` | 1 | sim | sim |
| `UIOpenCondition` | 1 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

_Nada encontrado._

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/sistema-ein-lacher`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_aessidhe` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.

## 12. Conteúdo trazido (N95-12)

Conteúdo `ein-lacher` de `scripts/content/stage_additions.json`; banco `.cache/private-content/stage-imports/ein-lacher.db3`; arquivos `.cache/private-assets/content/ein-lacher/`. Desenho nativo: [ein-lacher-desenho.md](ein-lacher-desenho.md).

| Peça | Dado do NA | Reconstrução ou limite |
|---|---|---|
| 28 fases (`EqualQuestInfo` 28–30, 73–75, 80–89, 115–126) | `QuestInfo`, dificuldade 999, objetivo, banner, texto. A `Feature` das 115–126 no NA é `S4EP9`: não filtrar por ela | setores 95001–95028 |
| Chefes | uma linha 999 por chefe: HP 423.000, ataque e defesa do NA, **sem a escala 0,42** do laboratório, porque o modo tem fator de dano próprio. Substitui a linha 999 que o 1.69 tinha e não mexe nas outras dificuldades | – |
| Mapas | o gatilho `trig_equalquest` e a viagem até o chefe só existem nos BSPs do NA. Os seis que o 1.69 também tem entram ao lado, como `3_04_equal`, `3_05_equal`, `3_09_equal`, `3_12_equal`, `3_14_equal` e `3_15_equal` (cerca de 136 MB) | `3_11`, sem gatilho do modo, é o do 1.69 |
| Loja (`MINISHOP_EQUALQUEST_Shop`) | 16 das 23 linhas do NA | fora: 3 linhas de outras regiões (ordens 0, 2 e 3), 3 da poção de fadiga, só da Ásia (20 a 22), e a poção de EXP (6), que o NA tirou com `Stamp_Renewal` |
| Títulos | 160 recompensas na tabela; 39 `TitleInfo` importados | 121 pedem batalhas que não temos |
| Histórias | falas, condições e NPCs | o que elas dão: título 420927 na primeira, caixa do emblema em cada cerimônia. Nenhuma outra fonte do NA dá esses quatro prêmios |
| Painéis | cinco filmes e as imagens deles. Declarados em `UIElements.xml`: `EqualQuestDialog_List` e `SailingMenuDialog` | os outros três (medalhas e os dois rankings) esperam o código das entregas (b) e (c) |
