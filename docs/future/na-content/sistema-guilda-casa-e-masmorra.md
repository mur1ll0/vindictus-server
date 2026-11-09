# Casa de guilda e masmorra de guilda

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 120.
- **Fases do NA neste conteúdo:** 1.
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** nenhuma (só variações de classes que o 1.69 já tem, ou conteúdo sem monstro próprio).
- **Mapas novos (BSP):** 8 (80.5 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 13 (0.8 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_crescent_guild` | Dusk on Crescent Moon Island | Guild Dungeon | 120 | 7000 | não | 1–4 | GuildDungeon | falta |

- **Região no quadro do barco (`QuestSet`):** 7000 = "?" (sem faixa). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_crescent_guild` | 658400 | `kill npc_troll2 kieru_guild` | 1 | principal | 1020000 | 75000 | — |
| `quest_crescent_guild` | 658401 | `kill npc_troll2 karu_guild` | 1 | bônus | 0 | 25000 | — |
| `quest_crescent_guild` | 658402 | `kill npc_troll2 zakarum_guild` | 1 | bônus | 0 | 25000 | — |
| `quest_crescent_guild` | 658404 | `kill npc_ratman charles_guild` | 1 | bônus | 0 | 25000 | — |

- `QuestDifficultyInfo`: 3 linhas no NA para 1 fases (dificuldades 1–3; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_troll2` | `kieru_guild` | Deathchief Kielu | sim | classe sim, variação **não** | `models/monster/troll2/troll2_kieru.mdl` (já no 1.69) | nv 92, HP 828750, ATK 17600, DEF 4000 (1 linhas) | 0 |
| `npc_troll2` | `karu_guild` | Legtrap Kaula | sim | classe sim, variação **não** | `models/monster/troll2/troll2_karu.mdl` (já no 1.69) | nv 92, HP 828750, ATK 17600, DEF 4000 (1 linhas) | 0 |
| `npc_troll2` | `zakarum_guild` | Earthshaker Zaka | sim | classe sim, variação **não** | `models/monster/troll2/troll2_zakarum.mdl` (já no 1.69) | nv 92, HP 828750, ATK 17600, DEF 4000 (1 linhas) | 0 |
| `npc_ratman` | `charles_guild` | Charles the Treasure Hunter | sim | classe sim, variação **não** | `models/monster/ratman/ratman_charles_guild.mdl` (falta) | nv 92, HP 580125, ATK 17600, DEF 4000 (1 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 39 arquivos `.txt`, 59 eventos `AE_*` distintos; 2 não existem em nenhum DLL do 1.69:
  - próprios do chefe (0): —;
  - genéricos do NA (2): `AE_ADVENT_MONSTER_ESCAPE`, `AE_ENABLE_HITBOX_ATTACK_GROUP_SCALE`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `g01` | principal | 51.0 | falta | 5851 | 173 | 2 |
| `14a_guild` | principal | 5.3 | falta | 465 | 9 | 3 |
| `14b_guild` | principal | 3.2 | falta | 589 | 9 | 3 |
| `14c_guild` | principal | 1.5 | falta | 671 | 13 | 3 |
| `14d_guild` | principal | 1.7 | falta | 525 | 15 | 3 |
| `14e_guild` | principal | 1.1 | falta | 395 | 9 | 3 |
| `14f_guild` | principal | 1.5 | falta | 716 | 28 | 3 |
| `lobby_multiplayer_guild` | principal | 15.2 | falta | 221 | 6 | 0 |

- `g01`: pontos de spawn —; gatilhos `trig_Guild_Dungeon`, `trig_Guild_Pet_Preschool`, `trig_bgm_guildhouse_off`, `trig_bgm_guildhouse_on`, `trig_close_gate_1F`, `trig_close_gate_2F`, `trig_close_gate_2F_hole`, `trig_close_gate_bath_1F`, `trig_close_gate_bath_2F`, `trig_close_gate_bedroom_1F` e mais 68.
- `14a_guild`: pontos de spawn `spawn_advent`, `spawn_point_1_a`, `spawn_point_1_b`, `spawn_point_treasure`; gatilhos `trigger_leave_building`, `trigger_npc_14a`, `trigger_signboard`.
- `14b_guild`: pontos de spawn `spawn_advent`, `spawn_point_2_a`, `spawn_point_2_b`, `spawn_point_2_c`, `spawn_point_2_d`, `spawn_point_treasure`; gatilhos —.
- `14c_guild`: pontos de spawn `spawn_advent`, `spawn_point_3_a`, `spawn_point_3_b`, `spawn_point_3_c`, `spawn_point_3_d`, `spawn_point_3_d_2017add`, `spawn_point_boss`, `spawn_point_treasure`; gatilhos —.
- `14d_guild`: pontos de spawn `spawn_advent`, `spawn_point_4_A`, `spawn_point_4_b`, `spawn_point_4_c`, `spawn_point_4_d`, `spawn_point_4_e`, `spawn_point_boss`, `spawn_point_treasure`; gatilhos `trigger_leave_building`, `trigger_npc_14d`, `trigger_signboard`.
- `14e_guild`: pontos de spawn `spawn_advent`, `spawn_point_7_a`, `spawn_point_7_b`, `spawn_point_7_c`, `spawn_point_7_d`, `spawn_point_boss`; gatilhos —.
- `14f_guild`: pontos de spawn `spawn_point_8_a`, `spawn_point_8_b`, `spawn_point_8_boss`, `spawn_point_treasure`, `spawnpoint_actor_kieru`; gatilhos `trig_boss`, `trig_lock_1`, `trig_lock_2`, `trigger_cutscene_kieru_start`, `trigger_leave_building`, `trigger_npc_14_mboss`, `trigger_signboard`, `trigger_skip_cutscene`, `trigger_skip_cutscene_part_A`.
- `lobby_multiplayer_guild`: pontos de spawn —; gatilhos `trigger_fireworks`, `trigger_intro_in`, `trigger_intro_out`, `trigger_mailbox`, `trigger_minishop`.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/ratman` | 102 | 8 | 0.8 | 1 | — |
| `effects/monster/ratman` | 27 | 5 | 0.0 | — | — |

- A lista é por nome (palavras — e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `GuildHouseJukeboxInfo` | 89 | **não** | **não** |
| `AccountMissionGoalInfo` | 48 | **não** | **não** |
| `RandomItemV2Recipe_Client` | 46 | **não** | **não** |
| `ItemClassInfo` | 19 | sim | sim |
| `FeatureMatrix` | 16 | sim | sim |
| `MonsterInfo` | 12 | sim | sim |
| `GuildHouseTeleportInfo` | 11 | **não** | **não** |
| `ShopInfo` | 10 | sim | sim |
| `GuildHouseRent` | 8 | **não** | **não** |
| `AttendanceRaceReward` | 5 | **não** | **não** |
| `SelectPackageRecipe` | 5 | **não** | **não** |
| `DressPointInfo` | 4 | **não** | **não** |
| `DressPointTooltipInfo` | 4 | **não** | **não** |
| `Emotion` | 4 | **não** | **não** |
| `RandomItemV2_Client` | 4 | **não** | **não** |
| `StatusEffectGroupInfo` | 3 | sim | sim |
| `TitleInfo` | 3 | sim | sim |
| `CouponShopItemInfo` | 2 | sim | sim |
| `GuildHouseVendingObject` | 2 | **não** | **não** |
| `ItemClassRarityInfo` | 2 | **não** | **não** |
| `ManufactureRecipeInfo` | 2 | sim | sim |
| `EventNotifyV2Info` | 1 | **não** | **não** |
| `GuildHouseObjectInfo` | 1 | **não** | **não** |
| `ObjectInfo` | 1 | **não** | **não** |
| `EqualQuestGroupInfo` | 1 | **não** | **não** |
| `EqualQuestInfo` | 1 | sim | sim |
| `QuestGroupComponent` | 1 | **não** | **não** |
| `QuestGroupInfo` | 1 | **não** | **não** |
| `QuestInfo` | 1 | sim | sim |
| `StoryLineInfo` | 1 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_crescent_guild` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/sistema-guilda-casa-e-masmorra`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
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
