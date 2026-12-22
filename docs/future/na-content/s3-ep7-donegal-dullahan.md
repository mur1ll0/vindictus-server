# S3 EP7 — Donegal e Dullahan (nível 95)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 95.
- **Fases do NA neste conteúdo:** 8 (mais 6 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_deathfreeze`, `npc_dullahan`, `npc_ghost`, `npc_priest`.
- **Mapas novos (BSP):** 16 (540.8 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 1765 (531.8 MiB).

**Região nova:** `QuestSet` 36, "Donegal", faixa "Lv. 95 - 100". Seis batalhas livres mais a raid `quest_s3_ep7_dullahan` ("The Missing Soul").
A análise completa do pedido (teto de nível, região no barco, fases, monstros, drops, armas por classe e ordem de trabalho) está em
[01-nivel-95-dullahan.md](01-nivel-95-dullahan.md); este arquivo é o inventário medido.

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep7_arcbard_free_battle` | Impermanence | Donegal | 95 | 36 | não | 1–4 | S3EP7 | falta |
| `quest_s3_ep7_cannon_free_battle` | You Only Live Once | Donegal | 95 | 36 | não | 1–4 | S3EP7 | falta |
| `quest_s3_ep7_creta_ice_free_battle` | Nothing to Lose | Donegal | 95 | 36 | não | 1–4 | S3EP7 | falta |
| `quest_s3_ep7_dubanak_free_battle` | Frozen Land | Donegal | 95 | 36 | não | 1–4 | S3EP7 | falta |
| `quest_s3_ep7_dullahan` | The Missing Soul | Donegal | 95 | 36 | sim | 1–4 | S3EP7_X1&&!S4EP4 / S3EP7_X1&&S4EP4 | falta |
| `quest_s3_ep7_ice_spell_free_battle` | A Clue | Donegal | 95 | 36 | não | 1–4 | S3EP7 | falta |
| `quest_s3_ep7_johanus_free_battle` | What to Believe In | Donegal | 95 | 36 | não | 1–4 | S3EP7 | falta |
| `quest_s3_ep7_saw_free_battle` | A Long, Dark Path | Donegal | 95 | 36 | não | 1–4 | S3EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 36 = "Donegal" (Lv. 95 - 100). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep7_arcbard_free_battle_equal`, `quest_s3_ep7_cannon_free_battle_equal`, `quest_s3_ep7_dubanak_free_battle_equal`, `quest_s3_ep7_johanus_free_battle_equal`, `quest_s3_ep7_saw_free_battle_equal`, `quest_s3_ep7_dullahan_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep7_arcbard_free_battle` | 648700 | `kill npc_deathfreeze arcbard` | 1 | principal | 1900000 | 0 | — |
| `quest_s3_ep7_arcbard_free_battle` | 648701 | `kill npc_deathfreeze arcbard .*(_normal_attack.*\|evy_magic_bolt_new.*…` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep7_arcbard_free_battle` | 648702 | `get item iron_ore_lvl5` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep7_cannon_free_battle` | 648600 | `kill npc_kobold cannon` | 1 | principal | 1900000 | 0 | — |
| `quest_s3_ep7_cannon_free_battle` | 648601 | `kill npc_kobold.* javelin` | 3 | bônus | 0 | 0 | — |
| `quest_s3_ep7_cannon_free_battle` | 648602 | `get item iron_ore_lvl5` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep7_creta_ice_free_battle` | 648500 | `kill npc_creta ice_boss` | 1 | principal | 1900000 | 0 | — |
| `quest_s3_ep7_creta_ice_free_battle` | 648501 | `get item iron_ore_lvl5` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep7_creta_ice_free_battle` | 648502 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep7_dubanak_free_battle` | 648400 | `kill npc_deathfreeze dubanak` | 1 | principal | 1900000 | 0 | — |
| `quest_s3_ep7_dubanak_free_battle` | 648401 | `armorbroken` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep7_dubanak_free_battle` | 648402 | `kill.+kick.*` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep7_dullahan` | 649000 | `kill npc_dullahan general` | 1 | principal | 2400000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep7_dullahan` | 649001 | `weakpoint_break npc_dullahan general` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep7_dullahan` | 649002 | `spirit_separation` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep7_ice_spell_free_battle` | 648800 | `kill npc_priest ice_spell` | 1 | principal | 1900000 | 0 | — |
| `quest_s3_ep7_ice_spell_free_battle` | 648801 | `get item iron_ore_lvl5` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep7_ice_spell_free_battle` | 648802 | `kill.+kick.*` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep7_johanus_free_battle` | 648900 | `kill npc_deathfreeze johanus` | 1 | principal | 1900000 | 0 | — |
| `quest_s3_ep7_johanus_free_battle` | 648901 | `kill npc_deathfreeze johanus .*(_normal_attack.*\|evy_magic_bolt_new.*…` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep7_johanus_free_battle` | 648902 | `kill.+kick.*` | 5 | bônus | 0 | 0 | — |
| `quest_s3_ep7_saw_free_battle` | 648300 | `kill npc_kobold saw` | 1 | principal | 1900000 | 0 | — |
| `quest_s3_ep7_saw_free_battle` | 648301 | `kill npc_kobold saw .*(_normal_attack.*\|evy_magic_bolt_new.*\|evy_magi…` | 1 | bônus | 0 | 0 | — |
| `quest_s3_ep7_saw_free_battle` | 648302 | `armorbroken` | 5 | bônus | 0 | 0 | — |

- `QuestDifficultyInfo`: 59 linhas no NA para 14 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_deathfreeze` | `arcbard` | Erkanbald | **não** (só no NA) | **não** | `models/monster/deathfreeze/deathfreeze_arcbard.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (2 linhas) | 0 |
| `npc_kobold` | `cannon` | Abadok | sim | classe sim, variação **não** | `models/monster/kobold3/kobold3_cannon.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (2 linhas) | 0 |
| `npc_kobold` | `javelin` | — | sim | classe sim, variação **não** | — | — | 0 |
| `npc_creta` | `ice_boss` | Conall Cernach | sim | classe sim, variação **não** | `models/monster/creta/creta_ice_boss.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (1 linhas) | 0 |
| `npc_deathfreeze` | `dubanak` | Duvanak | **não** (só no NA) | **não** | `models/monster/deathfreeze/deathfreeze_dubanak.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (2 linhas) | 0 |
| `npc_dullahan` | `general` | Dullahan | **não** (só no NA) | **não** | `models/monster/dullahan/dullahan.mdl` (falta) | nv 95, HP 10442250, ATK 19400, DEF 17500 (4 linhas) | 0 |
| `npc_priest` | `ice_spell` | Cardante | **não** (só no NA) | **não** | `models/monster/priest/priest_ice_spell.mdl` (falta) | nv 92, HP 1190000, ATK 21120, DEF 15000 (1 linhas) | 0 |
| `npc_deathfreeze` | `johanus` | Johanus | **não** (só no NA) | **não** | `models/monster/deathfreeze/deathfreeze_johanus.mdl` (falta) | nv 92, HP 595000, ATK 17600, DEF 15000 (2 linhas) | 0 |
| `npc_kobold` | `saw` | Eviscerator | sim | classe sim, variação **não** | `models/monster/kobold3/kobold3_saw.mdl` (falta) | nv 92, HP 1190000, ATK 21120, DEF 15000 (2 linhas) | 0 |
| `npc_ghost` | `*` | Dullahan's Soul | **não** (só no NA) | **não** | `models/monster/ghost/ghost.mdl` (falta) | nv 95, HP 10040625, ATK 19400, DEF 18500 (1 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 74 arquivos `.txt`, 132 eventos `AE_*` distintos; 29 não existem em nenhum DLL do 1.69:
  - próprios do chefe (13): `AE_DEATHFREEZE_SHOULDER_BOW`, `AE_DEATHFREEZE_SHOULDER_SWORD`, `AE_DULLAHAN_ATTACK_SEAL_END`, `AE_DULLAHAN_ATTACK_SEAL_START`, `AE_DULLAHAN_GHOST_FUSION`, `AE_DULLAHAN_LOOKATTARGET`, `AE_DULLAHAN_MOVE_TO_CENTER`, `AE_DULLAHAN_SHIELD_CREATE`, `AE_DULLAHAN_SHIELD_REMOVE`, `AE_DULLAHAN_STOP_LOOKATTARGET`, `AE_DULLAHAN_STORM_BOLT_END`, `AE_DULLAHAN_STORM_BOLT_START`, `AE_GHOST_MOVE_TO_DULLAHAN`;
  - genéricos do NA (16): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_EFFECT`, `AE_GHOST_MARK_TARGET`, `AE_HEROES_CLEAR_TARGETS`, `AE_HEROPATH_BEGIN_GUIDE_TO_ALL`, `AE_NPC_FIND_TELEPORT_PLAYER_AND_MARK`, `AE_NPC_TELEPORT_TO_MARK_PLAYER`, `AE_SCALE_BONE_ONCE`, `AE_SCALE_BONE_ONCE_ONLY`, `AE_SCALE_BONE_RESET`, `AE_SET_LOSE_DAMAGE_AFTER_SEQUENCE`, `AE_WEAKPOINT_EVENT`, `AE_WEAPON_DISABLE_ATTACK_POINTS`, `AE_WEAPON_ENABLE_ATTACK_POINTS`, `AE_WEAPON_PLAY_SEQUENCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `dullahan` | 34 | ACT 3, AE 12, COND 6, SCHED 6, TASK 7 | 1 | `CNPC_Dullahan`, `DT_NPC_DULLAHAN` |
| `deathfreeze` | 2 | AE 2 | 4 | `CNPC_DeathFreeze`, `DT_NPC_DeathFreeze` |

<details><summary>Símbolos de <code>dullahan</code> (34)</summary>

`ACT_DULLAHAN_ESCAPE` `ACT_DULLAHAN_FUSION` `ACT_DULLAHAN_ROUTE_BLOCKED_ATTACK` `AE_DULLAHAN_ATTACK_SEAL_END` `AE_DULLAHAN_ATTACK_SEAL_START` `AE_DULLAHAN_GHOST_FUSION` `AE_DULLAHAN_LOOKATTARGET` `AE_DULLAHAN_MOVE_TO_CENTER` `AE_DULLAHAN_SET_PARAMETER` `AE_DULLAHAN_SHIELD_CREATE` `AE_DULLAHAN_SHIELD_REMOVE` `AE_DULLAHAN_STOP_LOOKATTARGET` `AE_DULLAHAN_STORM_BOLT_END` `AE_DULLAHAN_STORM_BOLT_START` `AE_GHOST_MOVE_TO_DULLAHAN` `COND_DULLAHAN_ATTACK_SEAL` `COND_DULLAHAN_EQUIP_SHIELD` `COND_DULLAHAN_MOVE_TO_CENTER` `COND_DULLAHAN_ROUTE_BLOCKED` `COND_DULLAHAN_SPIRIT_BATTLE_END` `COND_DULLAHAN_SPIRIT_BATTLE_START` `SCHED_DULLAHAN_ATTACK_SEAL` `SCHED_DULLAHAN_MOVE_TO_CENTER` `SCHED_DULLAHAN_RETURN_NORMAL_BATTLE` `SCHED_DULLAHAN_ROUTE_BLOCKED_ATTACK` `SCHED_DULLAHAN_SHIELD` `SCHED_DULLAHAN_SPIRIT_BATTLE` `TASK_DULLAHAN_EQUIP_SHIELD` `TASK_DULLAHAN_IGNORE_COLLISION_ON` `TASK_DULLAHAN_MOVE_TO_TARGET` `TASK_DULLAHAN_ROUTE_BLOCKED_ATTACK` `TASK_DULLAHAN_SPIRIT_COMBINE` `TASK_DULLAHAN_SPIRIT_SEPARATION` `TASK_DULLAHAN_TARGET_SEAL`

</details>

- ConVars de `dullahan`: `dullahan_separation_time`.

<details><summary>Símbolos de <code>deathfreeze</code> (2)</summary>

`AE_DEATHFREEZE_SHOULDER_BOW` `AE_DEATHFREEZE_SHOULDER_SWORD`

</details>

- ConVars de `deathfreeze`: `deathfreeze_jump_max_distance`, `deathfreeze_jump_min_distance`, `deathfreeze_jumpdown_max_height`, `deathfreeze_jumpdown_min_height`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_22a` | principal | 15.3 | falta | 312 | 12 | 2 |
| `3_22b` | principal | 19.8 | falta | 430 | 24 | 2 |
| `3_22c` | principal | 61.8 | falta | 415 | 22 | 2 |
| `3_22c_return` | principal | 61.8 | falta | 388 | 12 | 2 |
| `3_22d` | principal | 26.4 | falta | 283 | 19 | 2 |
| `3_22d_night` | principal | 26.8 | falta | 371 | 19 | 2 |
| `3_22e` | principal | 35.0 | falta | 487 | 31 | 3 |
| `3_22e_night` | principal | 35.0 | falta | 504 | 31 | 3 |
| `3_22f` | principal | 14.4 | falta | 393 | 22 | 2 |
| `3_22g` | principal | 9.4 | falta | 434 | 35 | 2 |
| `3_22g_night` | principal | 9.4 | falta | 490 | 39 | 0 |
| `3_22h` | principal | 27.6 | falta | 545 | 25 | 2 |
| `3_22h_mboss` | principal | 32.1 | falta | 794 | 46 | 3 |
| `3_23` | principal | 63.6 | falta | 289 | 25 | 2 |
| `3_23_ds` | principal | 63.5 | falta | 294 | 25 | 1 |
| `3_23_ending` | principal | 38.9 | falta | 269 | 27 | 0 |
| `hw_s3_4` | evento/cutscene | 33.1 | falta | 261 | 18 | 0 |
| `hw_s3b` | evento/cutscene | 50.0 | falta | 1040 | 86 | 0 |

- `3_22a`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room1_m5`, `spawn_point_room1_m6`, `spawn_point_room2_m1`, `spawn_point_room2_m2`, `spawn_point_room2_m3`, `spawn_point_room2_m4` e mais 12; gatilhos `round_countdown_trigger`, `trig_room1_door1`, `trig_room2_door1`, `trig_room3_door1`, `trig_room_1`, `trig_room_2`, `trig_room_2_1`, `trig_room_2_2`, `trig_room_3`, `trig_room_3_1`.
- `3_22b`: pontos de spawn `spawn_point_boss`, `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room2_m1`, `spawn_point_room2_m2`, `spawn_point_room3_m1`, `spawn_point_room3_m2`, `spawn_point_room3_m3` e mais 13; gatilhos `round_countdown_trigger`, `trig_door1`, `trig_door2`, `trig_door_close1`, `trig_door_room1`, `trig_equalquest`, `trig_equalquest_boss`, `trig_lock_1`, `trig_lock_break_1`, `trig_room_1` e mais 9.
- `3_22c`: pontos de spawn `spawn_point_boss`, `spawn_point_room1_m1`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room2_m1`, `spawn_point_room2_m2`, `spawn_point_room2_m3`, `spawn_point_room2_m4`, `spawn_point_room2_m5`, `spawn_point_room2_m6` e mais 20; gatilhos `round_countdown_trigger`, `trig_door_room1`, `trig_equalquest`, `trig_equalquest_2`, `trig_equalquest_boss`, `trig_lock_1`, `trig_lock_2`, `trig_lock_8`, `trig_lock_break_1`, `trig_lock_break_2` e mais 9.
- `3_22c_return`: pontos de spawn `spawn_point_room1_m1`, `spawn_point_room1_m10`, `spawn_point_room1_m2`, `spawn_point_room1_m3`, `spawn_point_room1_m4`, `spawn_point_room1_m5`, `spawn_point_room1_m6`, `spawn_point_room1_m7`, `spawn_point_room1_m8`, `spawn_point_room1_m9` e mais 18; gatilhos `round_countdown_trigger`, `trig_door_1`, `trig_lock_1`, `trig_lock_2`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_room_1`, `trig_room_2`, `trig_room_3`, `trig_room_3_1` e mais 1.
- `3_22d`: pontos de spawn `spawn_point_1_1_1`, `spawn_point_1_1_2`, `spawn_point_1_1_3`, `spawn_point_1_1_4`, `spawn_point_2_1_1`, `spawn_point_2_1_2`, `spawn_point_2_2_1`, `spawn_point_2_2_2`, `spawn_point_2_2_3`, `spawn_point_2_2_4` e mais 10; gatilhos `round_countdown_trigger`, `trig_infection1`, `trig_infection2`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`, `trig_room_1_1` e mais 7.
- `3_22d_night`: pontos de spawn `spawn_point_1_1_1`, `spawn_point_1_1_2`, `spawn_point_1_1_3`, `spawn_point_1_1_4`, `spawn_point_2_1_1`, `spawn_point_2_1_2`, `spawn_point_2_2_1`, `spawn_point_2_2_2`, `spawn_point_2_2_3`, `spawn_point_2_2_4` e mais 10; gatilhos `round_countdown_trigger`, `trig_infection1`, `trig_infection2`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`, `trig_room_1_1` e mais 7.
- `3_22e`: pontos de spawn `spawn_point_0_2_1`, `spawn_point_0_2_2`, `spawn_point_0_2_3`, `spawn_point_0_2_4`, `spawn_point_0_2_5`, `spawn_point_0_2_6`, `spawn_point_0_2_7`, `spawn_point_0_2_8`, `spawn_point_0_2_9`, `spawn_point_1_1_0_1` e mais 49; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_4`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`, `trig_lock_break_4`, `trig_raid_teleport_assist` e mais 16.
- `3_22e_night`: pontos de spawn `spawn_point_0_2_1`, `spawn_point_0_2_2`, `spawn_point_0_2_3`, `spawn_point_0_2_4`, `spawn_point_0_2_5`, `spawn_point_0_2_6`, `spawn_point_0_2_7`, `spawn_point_0_2_8`, `spawn_point_0_2_9`, `spawn_point_1_1_0_1` e mais 47; gatilhos `round_countdown_trigger`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_4`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`, `trig_lock_break_4`, `trig_raid_teleport_assist` e mais 16.
- `3_22f`: pontos de spawn `spawn_point_1_1`, `spawn_point_1_2`, `spawn_point_1_3`, `spawn_point_1_4`, `spawn_point_1_5`, `spawn_point_1_6_1`, `spawn_point_1_6_2`, `spawn_point_1_6_3`, `spawn_point_2_1_1`, `spawn_point_2_1_2` e mais 20; gatilhos `round_countdown_trigger`, `trig_infection1`, `trig_infection2`, `trig_infection3`, `trig_infection4`, `trig_infection5`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1` e mais 10.
- `3_22g`: pontos de spawn `spawn_point_0_1`, `spawn_point_1_1_1`, `spawn_point_1_1_2`, `spawn_point_1_1_3`, `spawn_point_1_1_4`, `spawn_point_1_1_5`, `spawn_point_1_2_1`, `spawn_point_1_2_2`, `spawn_point_1_2_3`, `spawn_point_1_2_4` e mais 24; gatilhos `trig_equalquest`, `trig_equalquest_boss`, `trig_hook`, `trig_infection1`, `trig_infection2`, `trig_infection3`, `trig_infection4`, `trig_infection5`, `trig_infection6`, `trig_infection7` e mais 20.
- `3_22g_night`: pontos de spawn `spawn_point_1_1_1`, `spawn_point_1_1_2`, `spawn_point_1_1_3`, `spawn_point_1_1_4`, `spawn_point_1_1_5`, `spawn_point_1_2_1`, `spawn_point_1_2_2`, `spawn_point_1_2_3`, `spawn_point_1_2_4`, `spawn_point_2_1_2` e mais 24; gatilhos `trig_equalquest`, `trig_hook`, `trig_infection1`, `trig_infection2`, `trig_infection3`, `trig_infection4`, `trig_infection5`, `trig_infection6`, `trig_infection7`, `trig_lock_1` e mais 24.
- `3_22h`: pontos de spawn `spawn_point_1_1_1`, `spawn_point_1_1_2`, `spawn_point_1_1_3`, `spawn_point_1_1_4`, `spawn_point_1_1_5`, `spawn_point_1_1_6`, `spawn_point_1_1_7`, `spawn_point_2_1_1`, `spawn_point_2_1_2`, `spawn_point_2_1_3` e mais 14; gatilhos `trig_lock_1`, `trig_lock_2`, `trig_lock_3`, `trig_lock_break_1`, `trig_lock_break_2`, `trig_lock_break_3`, `trig_room_1_1`, `trig_room_2_1`, `trig_room_3_1`, `trig_room_3_2` e mais 8.
- `3_22h_mboss`: pontos de spawn `spawn_point_1_1_1`, `spawn_point_1_1_2`, `spawn_point_1_1_3`, `spawn_point_1_1_4`, `spawn_point_1_1_5`, `spawn_point_1_1_6`, `spawn_point_1_1_7`, `spawn_point_2_1_1`, `spawn_point_2_1_2`, `spawn_point_2_1_3` e mais 20; gatilhos `trig_boss`, `trig_door_open`, `trig_equalquest`, `trig_equalquest_2`, `trig_equalquest_boss`, `trig_equalquest_boss_2`, `trig_johanus_start`, `trig_lock_1`, `trig_lock_2`, `trig_lock_3` e mais 26.
- `3_23`: pontos de spawn `boss_spawn`, `ghost_spawn_01`, `ghost_spawn_02`, `spawnpoint_actor_dullahan_begin`; gatilhos `trig_assist_freeze`, `trig_bomb`, `trig_bomb_disable`, `trig_boss`, `trig_boss_2`, `trig_dullahan_start`, `trig_head_break`, `trig_head_door`, `trig_npc_player`, `trig_teleport_01` e mais 9.
- `3_23_ds`: pontos de spawn `boss_spawn`, `ghost_spawn_01`, `ghost_spawn_02`, `spawnpoint_actor_dullahan_begin`; gatilhos `trig_assist_freeze`, `trig_bomb`, `trig_bomb_disable`, `trig_boss`, `trig_boss_2`, `trig_dullahan_start`, `trig_head_break`, `trig_head_door`, `trig_npc_player`, `trig_teleport_01` e mais 9.
- `3_23_ending`: pontos de spawn `boss_spawn`, `ghost_spawn_01`, `ghost_spawn_02`, `spawnpoint_actor_archer1`, `spawnpoint_actor_archer2`, `spawnpoint_actor_archer3`, `spawnpoint_actor_archer4`, `spawnpoint_actor_dullahan`, `spawnpoint_actor_dullahan_2`, `spawnpoint_actor_ruderek` e mais 1; gatilhos `trig_assist_freeze`, `trig_boss`, `trig_boss_2`, `trig_dullahan_start`, `trig_enter`, `trig_npc_player`, `trig_s3_ch2_ep3_dullahan_end`, `trig_show_feather`, `trig_start_story`, `trig_teleport_assist` e mais 8.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 5a. Fase → mapa das batalhas livres (N95-7, 22/12/2026) — RECONSTRUÇÃO

O NA não diz em nenhum arquivo do cliente que mapa cada fase usa nem o que nasce em cada ponto. A tabela é dedução a partir das entidades dos BSPs; o roteiro de cliente é o N95-7a–g.

| Fase | Chefe | Setores | Comuns |
|---|---|---|---|
| saw | `npc_kobold saw` em `spawn_point_boss` | 17011 `3_22a` → 17012 `3_22b` | Morbus de gelo, kobolds do exército |
| dubanak | `npc_deathfreeze dubanak` em `spawn_point_boss` | 17021 `3_22d` → 17022 `3_22c` | Death Freeze, Creta de gelo, Morbus |
| creta_ice | `npc_creta ice_boss` em `spawn_point_3_3_6` | 17031 `3_22e` → 17032 `3_22f` | Morbus, Death Freeze, Creta de gelo |
| cannon | `npc_kobold cannon` em `spawn_point_3_1` | 17041 `3_22g` | kobolds do exército, Morbus; reforço em `spawn_point_0_1` |
| arcbard | `npc_deathfreeze arcbard` em `spawn_point_3_1` | 17051 `3_22d_night` → 17052 `3_22e_night` → 17053 `3_22g_night` | Death Freeze, Creta de gelo, Morbus |
| ice_spell | `npc_priest ice_spell` em `spawn_point_boss` | 17061 `3_22c_return` → 17062 `3_22h` | Morbus, sacerdotes |
| johanus | `npc_deathfreeze johanus` em `spawn_point_4_1` | 17071 `3_22h_mboss` (subchefe `npc_priest manes_named_ep7`) | Death Freeze, sacerdotes |

**Evidência lida (não é dedução):**
- `trigger_changelevel` existe em `3_22a`, `b`, `c`, `c_return`, `d`, `d_night`, `e`, `e_night` e `f`; falta em `g`, `g_night`, `h` e `h_mboss`, que só podem ser o último mapa. No 1.69 todo mapa do meio de uma fase tem um (389 de 389 setores conferidos nas cópias dos BSPs que o NA traz) e 119 fases terminam num mapa que tem: `b`, `c` e `f` podem fechar uma fase. Dá sete mapas finais para sete fases.
- As fases com variante `_equal` (saw, dubanak, cannon, arcbard, johanus) precisam de um mapa com `trig_equalquest*`: `b`, `c`, `g`, `g_night`, `h_mboss`. As outras duas ficam com `f` e `h`.
- O ator da cena do `3_22h_mboss` é o Johanus. O objetivo de bônus da cannon (`kill npc_kobold.* javelin`, 3) pede kobolds comuns nessa fase.
- Os próprios BSPs trazem `trig_room_lock_N`, `trig_lock_N`, `trig_lock_break_N` e os `point_servercommand` `command_lock_N`/`command_lock_break_N`: a mecânica das travas é a deles. `trig_room1_door1`, `trig_door_room1` e semelhantes nascem desligados, à espera do contador da sala.
- Os monstros são o bloco contíguo do EP7 no `MonsterInfo` do NA (977–1010).

**Dedução:** qual das fases fica com cada mapa final, quais mapas vêm antes, quais monstros e quantos em cada ponto. A escolha entre `g` (cannon) e `g_night` (arcbard) é a mais fraca.

**Desvios de segurança:** pontos com `info_npc_spawn_jump_destination` (nenhum spawner do 1.69 os usa nos mapas conferidos) não contam para abrir nada; no `3_22b` a porta 2 abre ao toque por isso. O alcance dos pontos antes de cada trava foi conferido pelos nós de navegação do BSP.

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `materials/models/monster/creta` | 80 | 52 | 66.2 | — | — |
| `materials/models/monster/priest` | 28 | 28 | 58.7 | — | — |
| `sound/cutscene/s3_ch2_ep3_dullahan` | 44 | 44 | 40.0 | — | — |
| `materials/models/monster/ghost` | 23 | 23 | 25.6 | — | — |
| `models/armor/dullahan` | 178 | 178 | 20.9 | 12 | — |
| `models/monster/deathfreeze` | 114 | 114 | 20.4 | 4 | — |
| `materials/models/weapon/_monster` | 78 | 78 | 18.9 | — | — |
| `materials/models/monster/dullahan` | 13 | 13 | 17.8 | — | — |
| `models/monster/dullahan` | 37 | 37 | 16.7 | 1 | — |
| `models/monster/kobold3` | 65 | 65 | 16.6 | — | — |
| `models/monster/priest` | 63 | 63 | 16.2 | — | — |
| `sound/monster/dullahan` | 28 | 28 | 13.5 | — | — |
| `materials/models/armor/dullahan` | 17 | 17 | 13.2 | — | 3 |
| `materials/models/monster/ogre3` | 23 | 23 | 11.5 | — | — |
| `materials/models/weapon/hasta` | 10 | 10 | 10.7 | — | 2 |
| `models/monster/creta` | 58 | 29 | 9.0 | — | — |
| `models/monster/playable` | 23 | 23 | 8.3 | 5 | — |
| `materials/models/weapon/claymore` | 6 | 6 | 8.0 | — | — |
| `materials/models/weapon/arc` | 4 | 4 | 8.0 | — | 1 |
| `materials/models/monster/deathfreeze` | 39 | 39 | 7.7 | — | — |
| `models/weapon/_monster` | 96 | 96 | 7.6 | 2 | — |
| `models/monster/ogre3` | 23 | 23 | 5.7 | — | — |
| `materials/models/weapon/heavycannon` | 9 | 9 | 5.6 | — | 1 |
| `sound/monster/priest` | 26 | 26 | 5.0 | — | — |
| `sound/cutscene/s3_ch2_ep3_johanus` | 1 | 1 | 4.8 | — | — |
| `sound/monster/ghost` | 11 | 11 | 4.5 | — | — |
| `materials/models/weapon/katamadhar` | 6 | 6 | 4.0 | — | — |
| `models/monster/ghost` | 17 | 17 | 3.6 | — | — |
| `materials/models/weapon/orbis` | 4 | 4 | 3.3 | — | 1 |
| `materials/models/weapon/orientalblade` | 4 | 4 | 3.3 | — | 1 |
| `materials/models/weapon/crossgun` | 6 | 6 | 3.2 | — | — |
| `materials/models/weapon/lance` | 7 | 7 | 2.7 | — | 1 |
| `models/weapon/orientalblade` | 8 | 8 | 2.5 | 2 | — |
| `materials/models/weapon/greatsword` | 6 | 6 | 2.3 | — | — |
| `sound/monster/deathfreeze` | 18 | 18 | 2.2 | — | — |
| `materials/models/weapon/staff` | 6 | 6 | 2.1 | — | — |
| `materials/models/weapon/blute` | 10 | 10 | 2.0 | — | — |
| `materials/models/weapon/shield` | 6 | 6 | 2.0 | — | — |
| `materials/models/weapon/longsword` | 6 | 6 | 2.0 | — | — |
| `materials/models/weapon/hammer` | 6 | 6 | 2.0 | — | — |
| `materials/models/weapon/teide` | 3 | 3 | 2.0 | — | — |
| `materials/models/weapon/longblade` | 3 | 3 | 2.0 | — | — |
| `materials/models/weapon/pike` | 8 | 8 | 1.8 | — | 2 |
| `models/weapon/pike` | 4 | 4 | 1.8 | 1 | — |
| `models/weapon/soulblade` | 4 | 4 | 1.7 | 1 | — |

_Mais 72 pastas menores omitidas (593 arquivos)._

- A lista é por nome (palavras `dullahan`, `deathfreeze`, `s3_chapter2_ep3`, `s3_ch2_ep3` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 271 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 17 | arquivo novo |
| `scripts/animating_area_attack.txt` | 44 | mesclar no arquivo do 1.69 |
| `scripts/flashback_info.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 18 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_env.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_monster.txt` | 71 | mesclar no arquivo do 1.69 |
| `scripts/grandtarges.txt` | 1 | arquivo novo |
| `scripts/heropath/heropath_guide_common.txt` | 1 | arquivo novo |
| `scripts/npc_talk_menu.txt` | 5 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 1186 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 40 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 78 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 413 | arquivo novo |
| `scripts/sequencial_motion.txt` | 1 | mesclar no arquivo do 1.69 |
| `scripts/weapon_arc.txt` | 2 | arquivo novo |
| `scripts/weapon_battleaxe.txt` | 2 | arquivo novo |
| `scripts/weapon_blute.txt` | 2 | arquivo novo |
| `scripts/weapon_bow_npc.txt` | 3 | mesclar no arquivo do 1.69 |
| `scripts/weapon_claymore.txt` | 2 | arquivo novo |
| `scripts/weapon_crest.txt` | 2 | arquivo novo |
| `scripts/weapon_draker.txt` | 2 | arquivo novo |
| `scripts/weapon_dualknife.txt` | 2 | arquivo novo |
| `scripts/weapon_hasta.txt` | 2 | arquivo novo |
| `scripts/weapon_heavycannon.txt` | 2 | arquivo novo |
| `scripts/weapon_katamadhar.txt` | 2 | arquivo novo |
| `scripts/weapon_lance.txt` | 2 | arquivo novo |
| `scripts/weapon_manarevolver.txt` | 2 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 34 | mesclar no arquivo do 1.69 |
| `scripts/weapon_orbis.txt` | 2 | arquivo novo |
| `scripts/weapon_orientalblade.txt` | 2 | arquivo novo |
| `scripts/weapon_orientalblade_big.txt` | 2 | arquivo novo |
| `scripts/weapon_pike.txt` | 2 | arquivo novo |
| `scripts/weapon_rapier.txt` | 2 | arquivo novo |
| `scripts/weapon_soulblade.txt` | 2 | arquivo novo |
| `scripts/weapon_swordspear.txt` | 2 | arquivo novo |
| `scripts/weapon_teide.txt` | 2 | arquivo novo |
| `scripts/weapon_whip.txt` | 2 | arquivo novo |
| `scripts/wide_area_attack.txt` | 46 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 251 itens em `ItemClassInfo` do NA com `dullahan`, `_lv95` no nome: COMBINE_PART 75, WEAPON 36, RAREITEM 35, CASHITEM 14, AVATAR_PACKAGE 11, GARBAGE 11, ETC 6, AVATAR_BOOTS 5, AVATAR_GLOVES 5, AVATAR_HELM 5, AVATAR_PANTS 5, AVATAR_TUNIC 5, BOOTS 5, GLOVES 5, HELM 5, PANTS 5, TUNIC 5, BURNITEM 4, EPAULET 2, RECIPESCROLL 2, GRANDTARGE 1, LARGESHIELD 1, NECKLACE 1, PATTERN 1, SHIELD 1.
- Já presentes no laboratório: 2.

### Armas das classes que o laboratório suporta

| Item | Nome (NA) | `EquipClass` | Classe (NA) | Nível | ATK | MATK | `CostumeType` | Modelo (`scripts/weapon_<tipo>.txt` do NA) | Item já no laboratório |
|---|---|---|---|---|---|---|---|---|---|
| `largeshield_dullahan` | Dullahan Large Shield | LARGESHIELD | fiona | 95 | 0 | 0 | 75 | — | não |
| `smallshield_dullahan` | Dullahan Small Shield | SHIELD | fiona | 95 | 0 | 0 | 74 | — | não |
| `bastardsword_dullahan` | Dullahan Bastard Sword | BASTARDSWORD | delia | 95 | 14800 | 14800 | 45 | `models/weapon/bastardsword/bastardsword_s3_chapter2_ep3.mdl` (falta) | não |
| `battleglaive_dullahan` | Dullahan Glaive | BATTLEGLAIVE | lynn | 95 | 14800 | 14800 | 10006 | `models/weapon/battleglaive/battleglaive_s3_chapter2_ep3.mdl` (falta) | não |
| `blaster_dullahan` | Dullahan Cestus | BLASTER | kalok | 95 | 14800 | 14800 | 20008 | `models/weapon/blaster/blaster_s3_chapter2_ep3.mdl` (falta) | não |
| `bow_dullahan` | Dullahan Bow | BOW | kay | 95 | 14800 | 14800 | 10009 | `models/weapon/bow/bow_s3_chapter2_ep3.mdl` (falta) | não |
| `crossgun_dullahan` | Dullahan Cross Gun | CROSSGUN | kay | 95 | 14800 | 14800 | 20008 | `models/weapon/crossgun/crossgun_s3_chapter2_ep3.mdl` (falta) | não |
| `draker_dullahan` | Dullahan Dragonspine | DRAKER | miri | 95 | 14800 | 14800 | 28 | `models/weapon/draker/draker_dullahan.mdl` (falta) | sim |
| `dualblade_dullahan` | Dullahan Twin Chainblades | DUALBLADE | vella | 95 | 14800 | 14800 | 20008 | `models/weapon/dualblade/dualblade_s3_chapter2_ep3.mdl` (falta) | não |
| `dualspear_dullahan` | Dullahan Twin Spears | DUALSPEAR | lethita | 95 | 14800 | 14800 | 20007 | `models/weapon/dualspear/dualspear_s3_chapter2_ep3.mdl` (falta) | não |
| `dualsword_dullahan` | Dullahan Twin Swords | DUALSWORD | dualsword | 95 | 14800 | 14800 | 10008 | `models/weapon/dualsword/dualsword_s3_chapter2_ep3.mdl` (falta) | não |
| `greatsword_dullahan` | Dullahan Greatsword | GREATSWORD | hurk | 95 | 14800 | 14800 | 10011 | `models/weapon/greatsword/greatsword_s3_chapter2_ep3.mdl` (falta) | não |
| `longblade_dullahan` | Dullahan Spellsword | LONGBLADE | arisha | 95 | 14800 | 14800 | 10043 | `models/weapon/longblade/longblade_s3_chapter2_ep3.mdl` (falta) | não |
| `longhammer_dullahan` | Dullahan Long Hammer | HAMMER | fiona | 95 | 14800 | 14800 | 20008 | `models/weapon/hammer/hammer_s3_chapter2_ep3.mdl` (falta) | não |
| `longsword_dullahan` | Dullahan Longsword | LONGSWORD | fiona | 95 | 14800 | 14800 | 10008 | `models/weapon/longsword/longsword_s3_chapter2_ep3.mdl` (falta) | não |
| `phantomdagger_dullahan` | Dullahan Phantom Dagger | PHANTOMDAGGER | hagie | 95 | 14800 | 14800 | 10045 | `models/weapon/phantomdagger/phantomdagger_s3_chapter2_ep3.mdl` (falta) | não |
| `pillar_dullahan` | Dullahan Battle Pillar | PILLAR | kalok | 95 | 14800 | 14800 | 10007 | `models/weapon/pillar/pillar_s3_chapter2_ep3.mdl` (falta) | não |
| `scythe_dullahan` | Dullahan Scythe | SCYTHE | evy | 95 | 14800 | 14800 | 20007 | `models/weapon/scythe/scythe_s3_chapter2_ep3.mdl` (falta) | não |
| `staff_dullahan` | Dullahan Staff | STAFF | evy | 95 | 14800 | 14800 | 10008 | `models/weapon/staff/staff_s3_chapter2_ep3.mdl` (falta) | não |

- O modelo de cada arma vem do bloco do `CostumeType` no script da arma; esse bloco também precisa ser mesclado no script do 1.69.

- Armas de tipos que o 1.69 não tem (19), só depois da classe ou da segunda arma: `arc_dullahan (ARC)`, `battleaxe_dullahan (BATTLEAXE)`, `blute_dullahan (BLUTE)`, `claymore_dullahan (CLAYMORE)`, `crest_dullahan (CREST)`, `dualknife_dullahan (DUALKNIFE)`, `hasta_dullahan (HASTA)`, `heavycannon_dullahan (HEAVYCANNON)`, `katamadhar_dullahan (KATAMADHAR)`, `lance_dullahan (LANCE)`, `manarevolver_dullahan (MANAREVOLVER)`, `orbis_dullahan (ORBIS)`, `orientalblade_dullahan (ORIENTALBLADE)`, `pike_dullahan (PIKE)`, `rapier_dullahan (RAPIER)`, `soulblade_dullahan (SOULBLADE)`, `swordspear_dullahan (SWORDSPEAR)`, `teide_dullahan (TEIDE)`, `whip_dullahan (WHIP)`.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | female | 10 |
| CLOTH | man | 10 |
| PLATE_ARMOR | all | 5 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`etc_dullahan_ect_01 (BURNITEM)`, `etc_dullahan_ect_02 (BURNITEM)`, `etc_dullahan_ect_03 (BURNITEM)`, `etc_dullahan_ect_04 (BURNITEM)`, `coupon_wpart_lv95 (CASHITEM)`, `randomitem_17173_dullahan_201707_cn (CASHITEM)`, `randomitem_DUOWAN_dullahan_201707_cn (CASHITEM)`, `randomitem_Normal_dullahan_201707_cn (CASHITEM)`, `randomitem_SOGOU_dullahan_201707_cn (CASHITEM)`, `randomitem_XUNYOU_dullahan_201707_cn (CASHITEM)`, `randomitem_dullahan_201707_cn (CASHITEM)`, `randomitem_dullahan_201707_zhtw (CASHITEM)`, `randomitem_dullahan_201709_cn (CASHITEM)`, `randomitem_epaulet_dullahan_L_201707_cn (CASHITEM)`, `randomitem_epaulet_dullahan_R_201707_cn (CASHITEM)`, `randomitem_pattern_etc_dullahan (CASHITEM)`, `randomitem_pattern_etc_dullahan_cntw (CASHITEM)`, `randomitem_wpart_lv95 (CASHITEM)`, `combine_apart1_foot_lv95_dullahan (COMBINE_PART)`, `combine_apart1_foot_lv95_dullahan_3_1 (COMBINE_PART)`, `combine_apart1_foot_lv95_dullahan_4_1 (COMBINE_PART)`, `combine_apart1_foot_lv95_dullahan_5_1 (COMBINE_PART)`, `combine_apart1_foot_lv95_dullahan_tooltip (COMBINE_PART)`, `combine_apart1_hand_lv95_dullahan (COMBINE_PART)`, `combine_apart1_hand_lv95_dullahan_3_1 (COMBINE_PART)`, `combine_apart1_hand_lv95_dullahan_4_1 (COMBINE_PART)`, `combine_apart1_hand_lv95_dullahan_5_1 (COMBINE_PART)`, `combine_apart1_hand_lv95_dullahan_tooltip (COMBINE_PART)`, `combine_apart1_head_lv95_dullahan (COMBINE_PART)`, `combine_apart1_head_lv95_dullahan_3_1 (COMBINE_PART)`, `combine_apart1_head_lv95_dullahan_4_1 (COMBINE_PART)`, `combine_apart1_head_lv95_dullahan_5_1 (COMBINE_PART)`, `combine_apart1_head_lv95_dullahan_tooltip (COMBINE_PART)`, `combine_apart1_lower_lv95_dullahan (COMBINE_PART)`, `combine_apart1_lower_lv95_dullahan_3_1 (COMBINE_PART)`, `combine_apart1_lower_lv95_dullahan_4_1 (COMBINE_PART)`, `combine_apart1_lower_lv95_dullahan_5_1 (COMBINE_PART)`, `combine_apart1_lower_lv95_dullahan_tooltip (COMBINE_PART)`, `combine_apart1_upper_lv95_dullahan (COMBINE_PART)`, `combine_apart1_upper_lv95_dullahan_3_1 (COMBINE_PART)`, `combine_apart1_upper_lv95_dullahan_4_1 (COMBINE_PART)`, `combine_apart1_upper_lv95_dullahan_5_1 (COMBINE_PART)`, `combine_apart1_upper_lv95_dullahan_tooltip (COMBINE_PART)`, `combine_apart2_lv95 (COMBINE_PART)`, `combine_apart2_lv95_3_1 (COMBINE_PART)`, `combine_apart2_lv95_4_1 (COMBINE_PART)`, `combine_apart2_lv95_5_1 (COMBINE_PART)`, `combine_apart2_lv95_tooltip (COMBINE_PART)`, `combine_apart3_lv95 (COMBINE_PART)`, `combine_apart3_lv95_3_1 (COMBINE_PART)`, `combine_apart3_lv95_4_1 (COMBINE_PART)`, `combine_apart3_lv95_5_1 (COMBINE_PART)`, `combine_apart3_lv95_tooltip (COMBINE_PART)`, `combine_grandtarge_lv95_dullahan (COMBINE_PART)`, `combine_grandtarge_lv95_dullahan_3_1 (COMBINE_PART)`, `combine_grandtarge_lv95_dullahan_4_1 (COMBINE_PART)`, `combine_grandtarge_lv95_dullahan_5_1 (COMBINE_PART)`, `combine_grandtarge_lv95_dullahan_tooltip (COMBINE_PART)`, `combine_lshieldpart1_lv95_dullahan (COMBINE_PART)`, `combine_lshieldpart1_lv95_dullahan_3_1 (COMBINE_PART)` e mais 92.

- Roupas de avatar: 36 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep7_dullahan` (33 itens): `spellbook_material_fomorbook_s3ep7`, `sealed_power_dullahan`, `combine_wpart1_lv95_dullahan_5_1`, `combine_shieldpart1_lv95_dullahan_5_1`, `combine_lshieldpart1_lv95_dullahan_5_1`, `combine_apart1_head_lv95_dullahan_5_1`, `combine_apart1_upper_lv95_dullahan_5_1`, `combine_apart1_lower_lv95_dullahan_5_1`, `combine_apart1_hand_lv95_dullahan_5_1`, `combine_apart1_foot_lv95_dullahan_5_1`, `combine_grandtarge_lv95_dullahan_5_1`, `combine_wpart2_lv95_5_1`, `combine_wpart3_lv95_5_1`, `combine_wpart4_lv95_5_1`, `combine_wpart5_lv95_5_1`, `combine_apart2_lv95_5_1`, `combine_apart3_lv95_5_1`, `enchant_scroll[PREFIX:remember]`, `enchant_scroll[PREFIX:repeatsay]`, `enchant_scroll[PREFIX:time]`, `enchant_scroll[PREFIX:injustice]`, `enchant_scroll[PREFIX:justice]`, `enchant_scroll[SUFFIX:expedition]`, `enchant_scroll[SUFFIX:echo]`, `enchant_scroll[SUFFIX:stigma]`, `enchant_scroll[SUFFIX:judgment]`, `enchant_scroll[SUFFIX:convict]`, `enchant_scroll[PREFIX:fresh]`, `enchant_scroll[PREFIX:undead]`, `enchant_scroll[PREFIX:underseal]`, `enchant_scroll[PREFIX:delicate]`, `enchant_scroll[SUFFIX:truth]`, `randomitem_heromode_box`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `QuestGroupComponent` | 675 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 500 | **não** | **não** |
| `RecipeMaterialInfo` | 288 | sim | sim |
| `MonsterDropKeyItemInfo` | 261 | **não** | **não** |
| `ManufactureMaterialInfo` | 250 | sim | sim |
| `EqualQuestDifficulty` | 222 | **não** | **não** |
| `ReforgeInfo` | 215 | **não** | **não** |
| `ItemClassInfo` | 209 | sim | sim |
| `SelectPackageRecipe` | 208 | **não** | **não** |
| `EquipItemInfo` | 122 | sim | sim |
| `TuningDecompositionRewardInfo` | 121 | **não** | **não** |
| `ReforgeMaterialInfo` | 79 | **não** | **não** |
| `TuningDecompositionCostInfo` | 74 | **não** | **não** |
| `DressPointInfo` | 60 | **não** | **não** |
| `QuestDifficultyInfo` | 59 | sim | sim |
| `CraftShopInfo` | 47 | sim | sim |
| `DyeableParts` | 47 | sim | sim |
| `MonsterInfo` | 47 | sim | sim |
| `ManufactureRecipeInfo` | 46 | sim | sim |
| `CustomizeDefaultInfo` | 45 | sim | sim |
| `InventoryAvatarInfo` | 45 | **não** | **não** |
| `VariableStatClientInfo` | 45 | **não** | **não** |
| `ItemTuningGroupInfo` | 41 | **não** | **não** |
| `SetItemInfo` | 41 | sim | sim |
| `CombineCraftInfo` | 40 | sim | sim |
| `RandomItemV2_Client` | 37 | **não** | **não** |
| `RentShop` | 37 | **não** | **não** |
| `ItemClassRarityInfo` | 33 | **não** | **não** |
| `PartExtract` | 33 | **não** | **não** |
| `QuestGoalInfo` | 33 | sim | sim |
| `ShopInfo` | 33 | sim | sim |
| `CouponShopItemInfo` | 29 | sim | sim |
| `CombineCraftPartsInfo` | 27 | sim | sim |
| `VariableStatDisplayInfo` | 27 | **não** | **não** |
| `SelectGachaRecipe_Client` | 21 | **não** | **não** |
| `SetEffectInfo` | 20 | sim | sim |
| `StoryLineSkipGroupInfo` | 19 | **não** | **não** |
| `DressPointTooltipInfo` | 18 | **não** | **não** |
| `StoryGoalInfo` | 18 | sim | sim |
| `MirageTowerMonsterInfo_Client` | 18 | **não** | **não** |
| `StoryTagDisplayInfo` | 17 | **não** | **não** |
| `QuestInfo` | 15 | sim | sim |
| `EquipSharingNoSyncQuestInfo` | 14 | **não** | **não** |
| `QuestCommonInfo` | 14 | **não** | **não** |
| `TitleInfo` | 13 | sim | sim |
| `ChainBattleInfo` | 12 | **não** | **não** |
| `ItemClassOverrideInfo` | 9 | sim | sim |
| `StorySkipInfo` | 9 | **não** | **não** |
| `AllUserGoalInfo` | 8 | sim | sim |
| `QuickQuestInfo` | 8 | **não** | **não** |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep7_arcbard_free_battle` | **nenhuma** |
| `quest_s3_ep7_cannon_free_battle` | **nenhuma** |
| `quest_s3_ep7_creta_ice_free_battle` | **nenhuma** |
| `quest_s3_ep7_dubanak_free_battle` | **nenhuma** |
| `quest_s3_ep7_dullahan` | **nenhuma** |
| `quest_s3_ep7_ice_spell_free_battle` | **nenhuma** |
| `quest_s3_ep7_johanus_free_battle` | **nenhuma** |
| `quest_s3_ep7_saw_free_battle` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 554 chaves em `heroes_text_english.txt` do NA com o conteúdo; 554 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.
- História `S3E07`: 14 linhas de história, 931 chaves de texto. IDs: `S3E07_M01_INTRO`, `S3E07_M02_INSIDE`, `S3E07_M03_GOOUT`, `S3E07_M04_REUNION`, `S3E07_M05_ICE`, `S3E07_M06_UNREST`, `S3E07_M07_CONFLICT`, `S3E07_M08_BURST`, `S3E07_M09_END`, `S3E07_S01_GUARDIAN_WINTER`, `S3E07_S02_CRYSTAL_ETERNAL`, `S3E07_S03_FOOTSTEP`, `S3E07_S04_TWO_LEGIONS`, `S3E07_S05_GUNFIRING`.
  O roteiro (fases da história, condições, recompensas) é do servidor e precisa ser reescrito a partir desses textos.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep7-donegal-dullahan`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_deathfreeze` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
