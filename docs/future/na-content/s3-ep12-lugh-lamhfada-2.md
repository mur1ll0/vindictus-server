# S3 EP12 — Lugh Lamhfada (segunda luta)

Documento de migração futura gerado por `scripts/reverse/na_content_inventory.py` (catálogo em `scripts/reverse/na_content_catalog.py`). As contagens vêm do cliente NA (`F:\Games\vindictus\hfsExtracted`, só leitura) comparado com a cópia de laboratório 1.69 (`.cache/play-client`) e com o conteúdo do servidor 1.69 (`heroesContents.db3`). Nada foi copiado. O método comum, as conversões e os bloqueios estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md).

## 1. Resumo

- **Nível:** 100.
- **Fases do NA neste conteúdo:** 1 (mais 1 variantes `_equal` do Ein Lacher).
- **Classes nativas de monstro que o `server.dll` 1.69 não tem:** `npc_lughlamhfada2`.
- **Mapas novos (BSP):** 2 (63.9 MiB).
- **Arquivos do NA que faltam no laboratório (fora mapas):** 315 (81.6 MiB).

## 2. Fases (`QuestInfo` do NA)

| Fase | Título (NA) | Local | Nível | QuestSet | Raid | Membros | `Feature` das linhas | No servidor 1.69 |
|---|---|---|---|---|---|---|---|---|
| `quest_s3_ep12_lughlamhfada` | Brilliant Lugh | Astera | 100 | 39 | sim | 1–4 | S3EP12&&!S4EP7 / S3EP12&&S4EP7 | falta |

- **Região no quadro do barco (`QuestSet`):** 39 = "Astera" (Lv. 100 - 105). O cliente monta o nome por `#GameUI_Heroes_Quest_Set_%d`; a chave precisa existir em `heroes_text_english_eu.txt` (seção 9).
- O NA tem 13 colunas em `QuestInfo` que o 1.69 não tem (`PrecedingQuest`, `IsRaid`, `Season`, `MinMemberCount`…): a conversão copia só as colunas do 1.69 e escolhe **uma** linha por fase quando o NA tem duas (variações por `Feature`).

- Variantes do Ein Lacher (fora do primeiro corte, ver [sistema-ein-lacher.md](sistema-ein-lacher.md)): `quest_s3_ep12_lughlamhfada_equal`.

### Objetivos (`QuestGoalInfo`)

| Fase | ID | Alvo | Qtde | Tipo | XP | Ouro | Item |
|---|---|---|---|---|---|---|---|
| `quest_s3_ep12_lughlamhfada` | 658100 | `kill npc_lughlamhfada2 general` | 1 | principal | 2600000 | 64700 | slayer_stamp_limit>slayer_stamp |
| `quest_s3_ep12_lughlamhfada` | 658101 | `player_dead` | 1 | bônus | 0 | 19900 | — |
| `quest_s3_ep12_lughlamhfada` | 658102 | `armorbroken` | 5 | bônus | 0 | 19900 | — |

- `QuestDifficultyInfo`: 17 linhas no NA para 2 fases (dificuldades 1–999; o NA repete linhas por `Feature`). O NA tem colunas a mais; converter para as do 1.69.

## 3. Monstros

| Classe | Variação | Nome (NA) | Classe nativa no `server.dll` 1.69 | `npc_variations.txt` 1.69 | Modelo | `MonsterInfo` do NA | Linhas no servidor 1.69 |
|---|---|---|---|---|---|---|---|
| `npc_lughlamhfada2` | `general` | Lugh Lamhfada | **não** (só no NA) | **não** | `models/monster/lughlamhfada2/lughlamhfada2.mdl` (falta) | nv 100, HP 25740000, ATK 25500, DEF 26000 (6 linhas) | 0 |

- **Roteiros de animação** dos modelos novos: 7 arquivos `.txt`, 99 eventos `AE_*` distintos; 23 não existem em nenhum DLL do 1.69:
  - próprios do chefe (15): `AE_LUGHLAMHFADA2_CHANGE_BODYMODEL`, `AE_LUGHLAMHFADA2_CHANGE_SHIELD`, `AE_LUGHLAMHFADA2_DISABLE_GUARD`, `AE_LUGHLAMHFADA2_DISABLE_GUARD_GEM`, `AE_LUGHLAMHFADA2_DISPLACE_STATUS_EFFECT`, `AE_LUGHLAMHFADA2_DOWN_BACKWARD_BEGIN`, `AE_LUGHLAMHFADA2_DOWN_BACKWARD_END`, `AE_LUGHLAMHFADA2_ENABLE_GUARD`, `AE_LUGHLAMHFADA2_ENABLE_GUARD_GEM`, `AE_LUGHLAMHFADA2_FACING_SPECIFIC_POSITION`, `AE_LUGHLAMHFADA2_GATHER_TATHLUM_INFO`, `AE_LUGHLAMHFADA2_GUARD_GEM_EXPLOSION`, `AE_LUGHLAMHFADA2_LAUNCH_COUNTER_PROJECTILE`, `AE_LUGHLAMHFADA2_PREPARE_SNATCH`, `AE_LUGHLAMHFADA2_START_TATHLUM_ATTACK`;
  - genéricos do NA (8): `AE_CL_DISABLE_CAM_REGULAR_DIST`, `AE_CL_ENABLE_CAM_REGULAR_DIST`, `AE_NPC_APPER`, `AE_NPC_ATTACH_CAM`, `AE_NPC_CHANGE_WEAPON_SKIN`, `AE_NPC_DETACH_CAM`, `AE_NPC_DISAPPER`, `AE_NPC_PASS_SEQUENCE`.

## 4. Código nativo que o 1.69 não tem

Símbolos achados no `server.dll`/`client.dll` de 32 bits do NA (`appdata/en-US/bin`) e ausentes nos DLLs do laboratório. São a medida do comportamento próprio do chefe que só existe em código (agendas, tarefas, condições e eventos de animação).

| Palavra | Símbolos novos no servidor | Por tipo | ConVars | Classes/tabelas de rede no cliente |
|---|---|---|---|---|
| `lughlamhfada2` | 30 | ACT 2, AE 17, COND 3, SCHED 3, TASK 5 | 1 | `CNPC_Lughlamhfada2`, `DT_NPC_Lughlamhfada2` |

<details><summary>Símbolos de <code>lughlamhfada2</code> (30)</summary>

`ACT_LUGHLAMHFADA2_COUNTER_MELEE` `ACT_LUGHLAMHFADA2_COUNTER_PROJECTILE` `AE_LUGHLAMHFADA2_ABSORB_PROJECTILE` `AE_LUGHLAMHFADA2_CHANGE_BODYMODEL` `AE_LUGHLAMHFADA2_CHANGE_SHIELD` `AE_LUGHLAMHFADA2_DISABLE_GUARD` `AE_LUGHLAMHFADA2_DISABLE_GUARD_GEM` `AE_LUGHLAMHFADA2_DISPLACE_STATUS_EFFECT` `AE_LUGHLAMHFADA2_DOWN_BACKWARD_BEGIN` `AE_LUGHLAMHFADA2_DOWN_BACKWARD_END` `AE_LUGHLAMHFADA2_DOWN_BACKWARD_IMMEDIATELY` `AE_LUGHLAMHFADA2_ENABLE_GUARD` `AE_LUGHLAMHFADA2_ENABLE_GUARD_GEM` `AE_LUGHLAMHFADA2_FACING_SPECIFIC_POSITION` `AE_LUGHLAMHFADA2_GATHER_TATHLUM_INFO` `AE_LUGHLAMHFADA2_GUARD_GEM_EXPLOSION` `AE_LUGHLAMHFADA2_LAUNCH_COUNTER_PROJECTILE` `AE_LUGHLAMHFADA2_PREPARE_SNATCH` `AE_LUGHLAMHFADA2_START_TATHLUM_ATTACK` `COND_LUGHLAMHFADA2_CAN_GUARD` `COND_LUGHLAMHFADA2_COUNTER_MELEE` `COND_LUGHLAMHFADA2_COUNTER_PROJECTILE` `SCHED_LUGHLAMHFADA2_COUNTER_MELEE` `SCHED_LUGHLAMHFADA2_COUNTER_PROJECTILE` `SCHED_LUGHLAMHFADA2_GUARD` `TASK_LUGHLAMHFADA2_COUNTER_MELEE` `TASK_LUGHLAMHFADA2_COUNTER_PROJECTILE` `TASK_LUGHLAMHFADA2_GUARD_BEGIN` `TASK_LUGHLAMHFADA2_GUARD_END` `TASK_LUGHLAMHFADA2_GUARD_LOOP`

</details>

- ConVars de `lughlamhfada2`: `lughlamhfada2_tathlum_ready`.

## 5. Mapas

| BSP | Papel | MiB | No laboratório | Entidades no lump | Das classes que o servidor espelha | Arquivos irmãos (minimapa, .txt) |
|---|---|---|---|---|---|---|
| `3_29` | principal | 46.3 | falta | 287 | 35 | 2 |
| `3_29_skill` | principal | 17.6 | falta | 210 | 21 | 0 |

- `3_29`: pontos de spawn `boss_spawn`, `spawnpoint_lughlamhfada2`; gatilhos `teleport_trig`, `trig_boss`, `trig_equal`, `trig_lughlamhfada2_start`, `trig_set_freeze`, `trig_start_story`, `trig_teleport_01`, `trigger_afternoon`, `trigger_bgm`, `trigger_bgm_change` e mais 12.
- `3_29_skill`: pontos de spawn `boss_spawn`, `spawnpoint_lughlamhfada2`; gatilhos `teleport_trig`, `trig_boss`, `trigger_afternoon`, `trigger_bgm`, `trigger_bgm_change`, `trigger_bgm_stop`, `trigger_meteor_effect`, `trigger_shafts`, `trigger_shafts1`, `trigger_shafts2` e mais 3.

- O formato é o mesmo do 1.69 (VBSP 20, mesmas versões de lump). Os BSPs do NA **não** trazem os spawners das fases: eles vêm das tabelas `Entity`/`EntityAttribute` do servidor, que o cliente NA não tem. Os nomes acima (pontos de spawn e gatilhos) são as âncoras para escrever essas linhas (seção 8).

## 6. Arquivos a trazer do NA

| Pasta | Arquivos no NA | Faltam no laboratório | MiB que faltam | `.mdl` v45 (converter para v44) | VMT `heroes_pbs` (trocar shader) |
|---|---|---|---|---|---|
| `models/monster/lughlamhfada2` | 27 | 27 | 21.7 | 1 | — |
| `models/armor/lughlamhfada2` | 144 | 144 | 20.1 | 5 | — |
| `materials/models/armor/lughlamhfada2` | 33 | 33 | 17.7 | — | 6 |
| `materials/models/monster/lughlamhfada2` | 32 | 32 | 10.0 | — | 6 |
| `materials/models/weapon/battleaxe` | 3 | 3 | 6.7 | — | — |
| `models/monster/playable` | 8 | 8 | 2.9 | 2 | — |
| `sound/cutscene/s3_ep12_ex_lughlamhfada2` | 1 | 1 | 1.5 | — | — |
| `models/weapon/_monster` | 15 | 15 | 0.9 | 1 | — |
| `models/clip` | 24 | 24 | 0.1 | — | — |
| `effects/avatar/lughlamhfada2` | 18 | 18 | 0.0 | — | — |
| `scaleform/item_icon` | 7 | 7 | 0.0 | — | — |
| `models/editor/_anim` | 1 | 1 | 0.0 | — | — |
| `scripts/monster_actionstate` | 1 | 1 | 0.0 | — | — |
| `csf` | 1 | 1 | 0.0 | — | — |

- A lista é por nome (palavras `lughlamhfada2` e pastas dos modelos da seção 3). O fecho de dependências (materiais e texturas dos modelos, efeitos e sons citados nos roteiros) sai do preparador, como em `scripts/client/stage_na_class.py`.
- Pastas de armas de classes que o 1.69 não tem (`teide`, `blute`, `whip`, `lance`…) só entram junto com a classe ou a segunda arma.

### Scripts compartilhados (mesclar, não copiar)

| Script do NA | Linhas que citam o conteúdo | Ação |
|---|---|---|
| `scripts/action_table_npc.txt` | 44 | mesclar no arquivo do 1.69 |
| `scripts/action_table_playable_monster.txt` | 9 | arquivo novo |
| `scripts/animating_area_attack.txt` | 18 | mesclar no arquivo do 1.69 |
| `scripts/game_sounds_heroes_cutscene.txt` | 2 | mesclar no arquivo do 1.69 |
| `scripts/npc_variations.txt` | 31 | mesclar no arquivo do 1.69 |
| `scripts/player_costume.txt` | 30 | mesclar no arquivo do 1.69 |
| `scripts/projectile.txt` | 24 | mesclar no arquivo do 1.69 |
| `scripts/resource_list.txt` | 4 | arquivo novo |
| `scripts/weapon_meleebase.txt` | 4 | mesclar no arquivo do 1.69 |
| `scripts/wide_area_attack.txt` | 27 | mesclar no arquivo do 1.69 |

- A mescla segue `scripts/client/kv_merge.py`: entram só os blocos do conteúdo; o arquivo do 1.69 fica como está no resto.

## 7. Itens

- 30 itens em `ItemClassInfo` do NA com `_lugh2`, `lughlamhfada2` no nome: AVATAR_PACKAGE 6, AVATAR_BOOTS 3, AVATAR_GLOVES 3, AVATAR_HELM 3, AVATAR_PANTS 3, AVATAR_TUNIC 3, RAREITEM 3, BOOTS 1, ETC 1, GLOVES 1, HELM 1, PANTS 1, TUNIC 1.
- Já presentes no laboratório: 0.

### Armaduras

| `EquipClass` | `ClassRestriction` (NA) | Peças |
|---|---|---|
| CLOTH | man | 5 |

- `ClassRestriction` do NA é texto (`female`, `male`, nome da classe); no 1.69 é máscara de bits. A conversão é a de `scripts/content/class_imports.py`.

### Materiais, receitas e outros

`event_pre_lugh2_1904_tw (ETC)`, `coupon_lugh2_1905_cn (RAREITEM)`, `event_lugh2_coupon_201901_kokr (RAREITEM)`, `event_lugh2_coupon_201907_enus (RAREITEM)`.

- Roupas de avatar: 21 itens (cosmético; fora do primeiro corte).

## 8a. Drops: itens-chave que o NA mostra na fase (`MonsterDropKeyItemInfo`)

O NA só traz a lista de itens por dificuldade, sem pesos. As tabelas de peso (`MonsterDropItemInfo`) são do servidor e não vêm no cliente.

- `quest_s3_ep12_lughlamhfada` (9 itens): `sealed_power_lugh`, `combine_apart1_upper_lv100_macha_5_1`, `combine_apart3_lv100_5_1`, `enchant_scroll[PREFIX:chaos]`, `enchant_scroll[PREFIX:illimitable]`, `enchant_scroll[PREFIX:meaningful]`, `enchant_scroll[PREFIX:objective]`, `enchant_scroll[PREFIX:weep]`, `enchant_scroll[SUFFIX:barrier]`.

## 8. Banco: linhas do NA por tabela

| Tabela do NA | Linhas com o conteúdo | Existe no `heroes.db3` 1.69 | Existe no conteúdo do servidor 1.69 |
|---|---|---|---|
| `ItemClassInfo` | 25 | sim | sim |
| `MonsterInfo` | 7 | sim | sim |
| `QuestGoalInfo` | 4 | sim | sim |
| `StatusEffectGroupInfo` | 3 | sim | sim |
| `InteractionInfo` | 1 | **não** | **não** |
| `PlayableMonsterInfo` | 1 | **não** | **não** |
| `TitleGoalInfo` | 1 | sim | sim |

- Tabela que existe nos dois lados: converter as linhas para as colunas do 1.69 e aplicar pelas camadas de adição (`scripts/content/content_additions.py` no servidor, `scripts/client/apply_lab_content_additions.py` no cliente), sem tocar nos bancos originais.
- Tabela que o 1.69 não tem: é um sistema que o cliente 1.69 não lê; as linhas ficam de fora (ver [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)).

### O que precisa ser escrito no servidor (não vem no cliente NA)

| Fase | `Sectors` no servidor 1.69 (sequência:BSP) |
|---|---|
| `quest_s3_ep12_lughlamhfada` | **nenhuma** |

- `Sectors` (fase → sequência de BSPs), `SectorGroupInfo` (portais), `Entity` e `EntityAttribute` (spawners `npc_template_maker` com `TemplateName` "classe variação", gatilhos e contadores ligados aos nomes do BSP). Molde de um chefe de raid no servidor 1.69: `quest_s3_ep1_regina` (setor 11100, 4 entidades: `trig_boss`, `npc_boss`, `trigger_bgm`, `trigger_cam_mode`).
- `MonsterDropItemInfo` (pesos por monstro e dificuldade). Molde: as 420 linhas da Regina (`MonsterID` 781), trocando os itens pelos da seção 8a.
- `MonsterInfo` existe no cliente NA e é copiável (4 colunas a mais no NA: `Down_Damage`, `Res_Immunity`, `Res_Balance`, `Feature`).
- Histórias (`StoryLine`, falas e condições) ficam no servidor; o cliente NA só tem os textos (seção 9).
- Depois de aplicar as linhas, reexportar o perfil de missões (`scripts/content/export_npc_scripts.py`) e rodar os testes focados de missão.

## 9. Textos

- 11 chaves em `heroes_text_english.txt` do NA com o conteúdo; 11 não existem em `heroes_text_english_eu.txt` do laboratório.
- Entram por mescla de chaves (como `scripts/content/export_item_names.py` e a camada de textos das classes), nunca substituindo o arquivo do 1.69.

## 10. Passos da migração

1. **Medir de novo** com este script (os números mudam quando o laboratório ganha arquivos) e decidir o corte: só o chefe, ou a região inteira.
2. **Preparar os arquivos** numa pasta de preparação fora do Git (`.cache/private-assets/content/s3-ep12-lugh-lamhfada-2`): copiar as pastas da seção 6 e os BSPs da seção 5, converter `.mdl` v45 → v44 (`scripts/client/mdl_v45_to_v44.py`), trocar `heroes_pbs` por `Heroes_Armor`, fechar dependências de materiais, efeitos e sons, e mesclar os scripts compartilhados. Empacotar em `.hfs` novo com `scripts/client/hfs.py` (mapas podem ir soltos em `maps/`).
3. **Código nativo:** decidir entre (a) classe substituta: registrar a entidade nova sobre uma classe que o 1.69 já tem e aceitar o chefe sem as mecânicas próprias, retirando dos roteiros os eventos da seção 3 que o 1.69 não conhece; ou (b) reconstruir a classe nos dois DLLs com *stubs*, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`), lendo as funções no `server.dll` de 32 bits do NA. Ver 00-metodo-e-bloqueios.md, seção 4.
4. **Banco do cliente:** converter e aplicar as linhas das tabelas comuns (seção 8) na cópia do `heroes.db3`; textos da seção 9.
5. **Servidor:** as mesmas linhas no conteúdo do servidor, mais `Sectors`, `Entity`/`EntityAttribute` e `MonsterDropItemInfo` escritos à mão; `Feature` da fase ligada no `FeatureMatrix`; reexportar os perfis.
6. **Itens:** importar armas e armaduras das classes suportadas com receitas e materiais (seção 7), pelo mesmo caminho dos itens de classe (`scripts/content/class_imports.py`).
7. **Teste no cliente:** entrada nova em `docs/client-tests/` (fase aparece no quadro, mapa carrega, chefe nasce, luta, morre, drop, relogin). O primeiro carregamento do mapa é checkpoint de cliente.

## 11. Riscos e lacunas

- **Hipótese:** os BSPs do NA carregam no motor do 1.69 (mesma versão de BSP e de lumps; não testado no cliente). Materiais `heroes_pbs` de props do mapa podem aparecer sem textura até a troca de shader.
- A classe nativa é o maior custo. Sem ela, a entidade `npc_lughlamhfada2` não existe no `server.dll` 1.69 e o spawner não cria nada.
- Os pesos de drop, a sequência de setores e os spawns são reconstrução, não cópia: o NA não os publica no cliente.
- `Feature` das linhas do NA usa nomes que o 1.69 não conhece (`S4EP4`, `EqualQuest`…); a conversão precisa escolher a linha da época do conteúdo.
- Fases de raid dependem do multijogador (B5) para o grupo; solo já funciona pelo caminho do B2.
