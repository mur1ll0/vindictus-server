# Recursos nativos do NA que o 1.69 não tem

Regra do operador (23/12/2026): um recurso que falta é **implementado**. Não se troca por teleporte, regra própria ou simplificação. Conteúdo que depende de um recurso ausente fica fora do ar até ele existir. Este arquivo é a lista do que falta, com a evidência, e do que já foi trocado por um substituto antes desta regra.

Evidência: `client.dll` e `server.dll` x64 do NA (`.cache/bin_x64`), mapas e scripts do NA. Endereços do NA são RVA.

## 1. Feitos

| Recurso | Mapas | Como é no NA | No 1.69 |
|---|---|---|---|
| `cc_jumpable_set_client`/`cc_jumpable_set` (pular o vão correndo) | `3_20k` | marca no jogador (cliente `0xae5a20`, servidor `0x6cb390`); a condição de salto aceita a marca (`0x22faf0`, `0x262310`) e a decolagem a apaga (`AE_PLAYER_JUMP_STATUS_SET`) | `patch_na_map_commands.py`, nas duas DLLs |
| `combat_status_update_trigger_disable`/`_reset` (salas sorteadas) | `3_20e`, `3_20f`, `3_20g` | um byte do objeto de estado de combate (`0xb34d50`, `0xb34d70`), lido por `trigger_sector_move` (`0xd00ccd`) | `patch_na_map_commands.py`, no `server.dll`; sem ele as três passagens sorteadas reabrem juntas |

`point_teleport` existe nas duas versões: não falta nada.

Fora das DLLs, também em 23/12: o lugar "Berbhe" na lista de histórias (`gfx_patch.with_story_stage`), os cinco títulos das histórias (`stage_additions.json`, `titles`), Berbhe vazia até o EP6 (`S3E06_Goodbye_Berbhe`) e o olho estranho da batalha `quest_s3_ep5_02` (`S3E05_S01_Bryn_Support`; o "prédio dentro da fase" `colhen.3_16_sample` usa o mecanismo que as criptas de Malina já tinham).

## 2. Gancho (`linkrope`) — feito em 23/12 (HK1, HK2), menos o puxão direto para o chefe

A arma de gancho com corda: o jogador recebe `linkrope` num gatilho do mapa, mira numa âncora e é puxado, ou balança e sobe.

- **Mapas que usam** (`trigger_usable_hook`): `3_20a`, `3_20d`, `3_20h`, `3_20i`, `3_20j`, `3_21` (19 gatilhos, raid da Abominação), `3_22g`, `3_22g_night`, `3_24`, `3_24_ending`, `3_26c`, `3_26e`, `3_26g_02` a `_04`, `4_02`, `hw_s3_5`, `hw_s3c`. Ou seja: EP6, EP7 e episódios seguintes.
- **Servidor** (a maior parte): arma `CWeaponLinkrope`, entidades `trigger_usable_hook`, `hook_anchor_prop` (com a entrada `Inactive`), condições `As_Cond_Rope_Fire` e `COND_LINKROPE_ACTIVATED`, eventos `AE_ATTACH_ROPE`, `AE_REMOVE_ROPE`, `AE_ROPEDASH_MOVE_SCALE`, comandos `ammo_linkrope_change_infinite`/`_original`, `fire_rope`, `falling_rope_reset`, `battle_rope_move`, `rope_falling_invincible`, `update_battle_subweapon_sync` (`0x6d1040`), `rope_air_speed`.
- **Cliente**: `C_WeaponLinkrope` e o desenho da corda (`m_RopeLength`, `m_ropeEndEntity`, `m_ropeMoveSeqIndex`, `m_ropeMovingZVelcity`, `m_ropeTargetHeight`), que chegam por uma tabela de rede (`DT_WeaponLinkrope`) presente nas duas DLLs.
- **Dados**: `scripts/weapon_linkrope.txt`, `scripts/actionstate/common_state_rope.txt`, animações de corda por personagem.
- **1.69**: tem as atividades do gancho antigo (`ACT_HEROES_*_HOOK_*`, subarma `hookshot`), não a arma, nem as entidades, nem a tabela de rede.

Não cabe num remendo de bytes como os da seção 1: são classes novas nas duas DLLs, com tabela de rede. O caminho é o fonte em C++ das DLLs (`client-native/`, outra sessão). A conversão do `client.dll` (NA e 1.69) terminou em 23/12 (`docs/client-source.md`). O gancho, a Abominação e a transformação precisam também do `server.dll`, do NA e do 1.69, que ainda não foi analisado.

## 3. Abominação (`npc_habitant`) — feita (HK5 e HK6); falta o cliente real

Raid `quest_s3_ep6_habitant`, mapa `3_21`, publicada no quadro e na história (`S3E06_S08_Habitant`). Fonte: servidor em `server-native/src/habitant.cpp`, `trigger_aggro.cpp`, `event_queue.cpp` e `linkrope.cpp` (puxão direto até o chefe); cliente em `client-native/src/habitant.cpp` (medidor do casulo e câmera), `minigame_panel.cpp` (tecla do minijogo) e `entity_camera.cpp` (câmera presa a um ponto do monstro, para reusar no Eochaid). Limite: a extração do NA não tem a música `bgm_s3ep6_x1_habitant`. O que a peça pedia:

- classe `CNPC_Habitant`/`C_NPC_Habitant` com tabela de rede (`DT_NPC_HABITANT`), agenda própria (`SCHED/TASK/COND_*_HABITANT_*`), controle de agarrão (`SnatchControllerHabitant`);
- minijogo e câmera: `cc_habitant_minigame_start`/`_end`, `cl_habitant_cam_on`/`_off`, `habitant_key_input`;
- mapa: `func_move_shuttle` (6), `trigger_aggro` (4), `title_habitant_rope_bell`, `title_habitant_rope_move` (12), `habitant_cocoon_break` (5), `habitant_battle_prepare`, `eventqueue_clear` (`0x602490`).

## 3b. Transformação em NPC (Ceara) e o interlúdio — escritos (HK12 e BB-10, 23/12/2026)

O interlúdio entre o EP6 e o EP7 (`S3EX01_M00` a `M08`, 9 batalhas `quest_s3_ex01_training` a `quest_s3_ex09_end`) é vivido pela Ceara. O próprio texto do NA diz que as batalhas 1 a 8 só abrem **transformado**.

- **Dados do NA**: item `polymorph_ceara_s3ex01` (guardado no baú de itens de história; usar de novo desfaz), que em `FoodInfo` dá o estado `npc_roleplay_ceara01` por 7 dias; `StoryLineInfo.RPStatus` = `CEARA` nas histórias `M01` a `M07`; `scripts/status_effect.txt` `npc_polymorph` (tipo `polymorph_csf`).
- **Cliente**: troca a classe desenhada do jogador (`cl_polymorph_playerclass`, `npc_polymorph`) e recusa transformar dentro de prédio ou numa conversa, zarpar sem a forma certa, exército real, batalha rápida.
- **Servidor da fase** (`server.dll`): tipo de estado `polymorph_csf` e a mesma variável de classe.
- **1.69**: nada disso existia. Escrito em `client-native/src/polymorph.cpp` e `server-native/src/polymorph.cpp` (mapa em `06-mapa-server-dll.md`, §5.3 e §7), conteúdo `s3-interlude` e o uso do item em `minimum_use.rs` (liga e desliga, sem gastar o item; sair do jogo desfaz). Conferir no BB-9.
- **O interlúdio** (BB-10): `S3E06_M11` abre o `S3EX01_M00` e o `M08` abre o `S3E07_M01`. As nove histórias, com as escolhas, são montadas por `story_lines.py`; o que cada NPC diz à Ceara está em `npc_forms.py` (50 NPCs; os de viagem, loja e ofício falam como sempre). A `npc_mankind ceara_ex01` usa a classe, o modelo e os golpes que o 1.69 já tem.
- **Regra da forma** (servidor): a história com `RPStatus` só é oferecida, e a batalha dela só parte, com o estado da forma ativo; transformado, qualquer outra batalha é recusada. O teste é um só (`digest_constraint`), usado ao criar, entrar e recomendar barcos.
- **Reconstruído**: as salas das nove batalhas. O NA local só traz o conjunto e o objetivo de cada uma; usamos mapas do mesmo lugar com a disposição de batalhas que o 1.69 ou o EP5 já têm e os monstros trocados (`swap` em `stage_additions.json`). A `Refuge` usa o `3_14`, porque a arena do topo (`3_15`) abre com a cena do Lugh.
- **De fora**: o pergaminho que percorre a história sozinho (`story_auto_progress_skip_interlude`, item pago por conta), o atalho para quem já terminou com outro personagem e a linha `S3EX01_Goodbye_Interlude`, que não tem texto nenhum.

## 3c. Aes Sidhe (`npc_aessidhe`) — escrita (HK13, 24/12/2026); falta o cliente real

Classes próprias no `server.dll`: a chefe (`server-native/src/aessidhe.cpp`, `aessidhe_parts.cpp`), a invocada `npc_aessidhe_summon` e a lança `prop_aessidhe_spear` (`aessidhe_summon.cpp`) e os destroços `prop_wide_atk_debris` (`wide_attack_debris.cpp`, que os roteiros de Romel, Sreng e Spinos também usam).

O que o 1.69 não tinha e foi implementado como no NA, nas duas DLLs quando passa pela rede:

| Recurso | No NA | No 1.69 |
|---|---|---|
| Largura do feixe (`m_hullSize` de `DT_RazeEntity`) | propriedade de rede, 20 por padrão | propriedade nova nas duas DLLs (`raze_hull.cpp` de cada lado); o traço do cliente usa o valor |
| Soltar o alvo travado quando a invocada some | `180668160` | `locked_targets.cpp`, para Lynn e Arisha; as outras duas classes que o NA trata não existem no 1.69 |
| Invocada que não gira depois de ativa | marca `+0x50a`, lida por `SetAbsAngles` (`18047cb10`) | marca na classe própria, lida em `4010cfe0` |
| `player_height_checker` (mapas `3_24`, `3_24_ending`): quem cai da arena volta | `CPlayerHeightChecker`, `180702120` a `180702da0` | `height_checker.cpp`, com as mesmas chaves e entradas |
| Dano na invocada contado para a chefe | `180be13c0`: só de jogador, e entra no registro de combate (`18053deb0`) | igual, pelo registro do 1.69 (`40685bc0`) |
| Perder o duelo de teclas do Kalok (`COND_HEROES_DUEL_LOSE_DAMAGE`) | condição, agenda e tarefa da classe base (`0x96`, `0xb1`, `0x100`; virtual 922): na hora de escolher vem depois das quebras e antes dos ataques, só um recuo forçado a interrompe, e a Aes Sidhe a testa para esquecer o fim do vácuo | o 1.69 toca a mesma animação com a condição de qualquer atividade forçada (`0x77`, virtual 844). Os três números do NA já são os privados de cada classe no 1.69, então cada chefe nosso tem os seus; a regra é uma só, em `server-native/include/duel_loss.h` |

O duelo perdido vale também para Arcana, Rupacitus, Dullahan, Eochaid e Abominação, os outros chefes nossos cujo modelo tem `ACT_HEROES_DUEL_LOSE_DAMAGE`. Morbus e Death Freeze não têm a animação, e os chefes que já eram do 1.69 seguem com `0x77`. De fora: a lista de entidades avisadas no fim (`+0x5658`, virtual 736), que só a Delia preenche (`1806ec100`), classe que o 1.69 não tem.

Sem efeito também no NA, por isso não portados: `set_target_origin_on_laser_end` (só aparece em linha comentada do roteiro) e `ent_aessidhe_portal` (entidade inerte).

## 3d. Arcana (`npc_arcana`) — escrita (HK14, 24/12/2026); falta o cliente real

Classes próprias nas duas DLLs: a chefe e a parede de energia `npc_soul_absorb` (`server-native/src/arcana.cpp`, `arcana_wall.cpp`, `arcana_effects.cpp`), os eventos de animação genéricos do EP8 (`generic_events_ep8.cpp`) e, no cliente, `arcana.cpp`, `arcana_keys.cpp` e `arcana_camera.cpp`.

| Recurso | No NA | No 1.69 |
|---|---|---|
| Só chute (`m_isOnlyKickMovement`) | propriedade de rede de `DT_HeroesPlayer` (servidor `18068d950`, cliente `180ab9870`), com o filtro de teclas em `181513ab0` e `181513ce0` | propriedade nova nas duas DLLs e o mesmo filtro (`380efba0`, `380efa20`); cada comando de tecla volta a passar por ele |
| Câmera fixa, tipo 13 | transição própria com giro, `180a6d3f0`; ordem em `180a63a10` | o mesmo passo; o gerente do 1.69 só tem lugar para uma transição, então a nossa faz os dois papéis |
| Efeito do ponto fraco | `1809c7e70` procura a chefe pela classe | classes de rede `CNPC_Arcana` e `CNPC_SoulAbsorb` nas duas DLLs |

Sem par no 1.69 e sem efeito nesta batalha, por isso fora:

- `rebalanceGroupName` (`180248930`): nenhuma das 533 linhas de `MonsterRebalanceInfo` do NA é da Arcana ou da parede.
- Fratura do Kalok e contra-ataque da Tessa contra a parede (virtual 414): as duas classes não existem no `server.dll` do 1.69. O caso da Lynn está feito.
- Bloqueio de teclas com máscara (`18069cd50`): o resultado no NA é sempre o botão `0x26`, o único que o 1.69 já deixa (`381edc20`). Conclusão de leitura, não testada.
- `AE_REMOVE_UNTHROWN_PROJECTIL` (o NA não o registra), `AE_MATE_TELEPORT_ENEMY` (só da companheira) e `AE_DETACH_ALL_ENTITY` (só a companheira e os bichos o usam).

## 3e. Rupacitus (`npc_rupacitus`, EP9) — escrito (HK15, 24/12/2026); falta o cliente real

Classe própria nas duas DLLs (`server-native/src/rupacitus.cpp`, `rupacitus_swim.cpp`, `rupacitus_pull.cpp`, `rupacitus_map.cpp`; `client-native/src/rupacitus.cpp`): as três fases, o nado pela trilha, o buraco que puxa e captura, a fúria com dardos, o medidor das bolhas e as oito entidades dos mapas `3_26l*` que o 1.69 não tem. `m_areaAttackPos` é propriedade de rede nas duas DLLs, como no NA; por isso as duas são publicadas juntas.

| Diferença em relação ao NA | Por quê |
|---|---|
| Ritmo do jogador no buraco (`1806be870`, `1806bd020`) | o NA guarda dois fatores e multiplica; o 1.69 só tem a propriedade do produto. Os fatores ficam na classe e o produto vai na propriedade: mesmo valor no cliente |
| Golpe de água na borda (`18073fe20`) | feito com os eventos `0xf7` e `0xf8` do 1.69; a equivalência foi lida no código, não jogada |
| Listas de tamanho fixo (4 grupos, 6 ações, 16 pontos, 32 jogadores) | o conteúdo do NA cabe nelas |

Fora, sem perda: o desenho de depuração do buraco (o NA nunca o liga) e `rupacitus_escape_water_track` (citado no roteiro, mas o NA não o registra nem o põe em mapa).

## 3f. O que as outras batalhas do EP9 pediam — escrito (HK16, 24/12/2026); falta o cliente real

| Recurso | No NA | No 1.69 |
|---|---|---|
| Prisão de bolha (`rupacitus_bubble_prison`, tipo `bubble_prison`, e `prop_bubble`) | `180ad40e0` a `180ad4d60`, `180ad3a40` a `180ad3fa0` | `server-native/src/bubble_prison.cpp`; só o dardo fura a bolha. O cliente não precisa de nada |
| Dardo com bomba (`cc_set_sub_weapon javelin_bomb 1`) | tipo 5 do `CJavelin`: `18052b700`, `180529dc0`, `18052a670`, `1805294d0` | `javelin_bomb.cpp` |
| `ammo_javelin_change_infinite` / `_original` | servidor `18020cff0` / `18020d030`, cliente `180209580` / `1802095c0` | `linkrope.cpp` das duas DLLs |
| Goblin bombardeiro (`AE_GOBLIN_BOMB_CHECK`, `AE_GOBLIN_BOMB_TRIGGER`) | `CNPC_Goblin` `1808ce340`, `1808ce1e0` | `goblin_bomber.cpp`, no próprio `CNPC_Goblin` do 1.69 |
| Projétil `generic_linked_bomb` (`goblin4_barrel_bomb`) | `CGenericLinkedBombProjectile` `180a49a40`, `180a62790`, `180a511b0` | `generic_linked_bomb.cpp`; o bloco `on_linked_bomb` o 1.69 já lê |
| `AE_HEROES_RANDOM_CHOOSE_PLAYER_ENEMY` | `CAI_ScriptBehavior` `180511b20` | `random_enemy.cpp` |
| `npc_mimic` | `CNPC_Mimic` `180941c70` a `1809421c0`: só nomes e criação | nome sobre `CNPC_NormalMonster`, como o Priest (`patch_npc_entities.py`) |
| `angle_fix_move_cam_start` / `_end` | `180ae48e0` / `180ae4850`, câmera de tipo 14 (`180a638f0`) | `arcana_camera.cpp` (câmera), `arcana.cpp` (comandos), `arcana_keys.cpp` (teclas e dicas de ação que somem) no cliente |
| `collision_bbox_min` / `collision_bbox_max` (`npc_variations`) | `1805b9410` / `1805b9340`, aplicados em `180570a80` | `collision_box.cpp`; o HK15 não tratava. Hoje só o Rupacitus tem valor: caixa de 340 × 500 × 190 em vez da do casco |

| Diferença em relação ao NA | Por quê |
|---|---|
| `collision_bbox_offset` não é lido | no NA (`180110580`) a chave só liga a soma do `bbox_offset`; no 1.69 (`40135870`) o `bbox_offset` diferente de zero já se soma sozinho. As duas variações que usam a chave trazem o mesmo valor nas duas: mesma caixa. Conclusão de leitura, não testada |
| Bombas dos goblins em lista de tamanho fixo (32 goblins, 32 bombas cada) e caixas em lista de 32 monstros | o `CNPC_Goblin` e o monstro do 1.69 não têm o campo; no NA não há limite |
| Registro `MonSelectEnemyLog` da escolha de alvo (`1805ad810`) não é gravado | só diagnóstico; o evento de escolha do próprio 1.69 também não o grava |
| Recontagem de invencível, esquiva e superarmadura pelos efeitos ativos, que cita `bubble_prison` (`1806a68b0`), não existe no 1.69 | só leitura |
| `CNPC_Mimic` responde outro número de classe (`0x7f`; no 1.69, `0x66`) | mesmo caso do Priest |

Com a câmera de lado, valem as teclas de andar, correr, chute, uso e segundo ataque, como no NA; o ataque comum é recusado, e a arma secundária também, menos o gancho. O último jogador da lista nunca é sorteado pelo `AE_HEROES_RANDOM_CHOOSE_PLAYER_ENEMY`: é assim no NA e ficou igual.

Não pedidos por estas batalhas e não trazidos: o dardo de tipo 6 (`nocam`) e as variações `_totalwar` do goblin.

## 4. O que cada batalha do EP6 espera

| Batalha | Mapas | Situação |
|---|---|---|
| Rock | `3_20e`, `3_20g` | pronta |
| Doctor | `3_20f`, `3_20g` | pronta |
| Special Forces | `3_20h`, `3_20c` | pronta (HK3) |
| Captain | `3_20a`, `3_20b`, `3_20c` | pronta (HK3) |
| Spearman | `3_20d`, `3_20i` | pronta (HK3) |
| Cook | `3_20i`, `3_20j` | pronta (HK3) |
| Sixeye | `3_20d`, `3_20j` | pronta (HK3) |
| Furymace | `3_20j`, `3_20k` | pronta (HK3) |
| Raid da Abominação | `3_21` | pronta (HK5, HK6) |

### 4b. Eventos de animação e comandos que o 1.69 não conhece

O preparador retira do roteiro o evento que nenhuma das DLLs do 1.69 tem (`stripped_events` do manifesto). O golpe funciona, o detalhe some. Os que faltam entram em `client-native/include/anim_events.h` (tabela das duas DLLs) com o tratamento em `anim_events.cpp` de cada lado; o preparador lê os nomes dali.

**Feitos (HK4):** `AE_WEAPON_ENABLE_ATTACK_POINTS`, `AE_WEAPON_DISABLE_ATTACK_POINTS` (Glodarmor, Johanus, Icebound) e `AE_WEAPON_PLAY_SEQUENCE` (goblins, Furymace, sacerdotes, Dullahan). HK6: `AE_ROPEDASH_MOVE_SCALE` (puxão do gancho). Os eventos próprios de um monstro nosso (`AE_HABITANT_*`, `AE_COCOONGAUGE_*`, `AE_NPC_ROPE_TARGET_STATE`) ficam no `.cpp` da classe; o preparador também os lê.

**Feitos (HK7):** `AE_SCALE_BONE_*` (tamanho do osso, no desenho e no alcance do golpe), `AE_CL_TEXTURE_TRANSITION`, `AE_CL_ENABLE_EFFECT`, `AE_CL_ENABLE_CAM_REGULAR_DIST` e o par que a desliga, `AE_IGNORE_STUCK_SOLVE_VELOCITY`, `AE_NPC_FIND_TELEPORT_PLAYER_AND_MARK` e `AE_NPC_TELEPORT_TO_MARK_PLAYER`. Os efeitos de estado que os golpes dos chefes aplicam vêm da tabela do NA (`status_effects` em `stage_additions.json`); o tipo que o 1.69 não tem (`freeze_player`, o congelamento do Dullahan) está em `server-native/src/freeze_player.cpp` e, no cliente, em `player_look.cpp`.

**Feito (HK8):** `AE_OGRE_SET_ABSORB_DAMAGE` e `AE_OGRE_ABSORB_DAMAGE_EXPLOSION`, a fase em que o Furymace absorve dano (`server-native/src/furymace.cpp`, no próprio `CNPC_Ogre` do 1.69; a armadura que cresce é o comando `cc_absorb_damage`, `client-native/src/absorb_damage.cpp`).

**Feito (HK9):** `AE_DULLAHAN_*` e `AE_GHOST_MOVE_TO_DULLAHAN`, nas classes próprias do Dullahan e da alma (`server-native/src/dullahan.cpp`) e na bomba de alma (`spirit_bomb.cpp`: quica no corpo, explode na cabeça). O cliente não precisou de nada: a câmera da tempestade usa `cc_camera_to_entity_attachment_on/off`, que o 1.69 já tem.

**Feito (HK10):** `AE_EOCHAID_*`, `AE_WEAKPOINT_EVENT` e `AE_SET_LOSE_DAMAGE_AFTER_SEQUENCE`, na classe própria do Eochaid (`server-native/src/eochaid.cpp`: infecção, gancho, escalada, montaria, agarrão da cauda); as pedras do céu, `eochaid_env_arrow` e `cc_env_ballista_manager_regist_in_eochaid(_end)` (`sky_arrow.cpp`); `cc_set_sub_weapon` e `cc_set_sub_weapon_time` (`sub_weapon_time.cpp`).

**Baús de gancho do `3_19`:** os três gatilhos nascem desligados no mapa e só o roteiro de animação do chefe os liga. No NA atual só o de cima funciona: `trigger_givehook3` liga em `eochaid_pm_climb_attack`, desliga em `eochaid_pm_climb_end` e dá 1 `hookshot_eochaid`. Os dois do chão (`trigger_givehook1`/`2`, 3 `hookshot_eochaid_normal`) ligavam em `eochaid_pm_change_lv2` no 1.69; no NA essas duas linhas estão comentadas e nenhum modo do chefe toca essa sequência (o roteiro tem a nota "19년 시즌4 개편", reforma da Temporada 4 de 2019). O gancho do chão pede três cordas esticadas ao mesmo tempo, e o aviso de corda esticada só renova a primeira de cada jogador (NA `1808a92a0`): são três jogadores.

**Diferença nossa, decisão do operador em 24/12/2026:** os dois baús do chão abrem enquanto o Eochaid está infectado (`AE_SET_ACTIVITY_CHANGE_SET` 1) e fecham quando ele volta ao normal ou morre (`server-native/src/chain_chests.cpp`, chamado por `eochaid.cpp`). Dão 3 `hookshot_eochaid`, o que um jogador puxa sozinho, em vez do normal; o rearme de 10 s é o do mapa. Em `sub_weapon_time.cpp`, o prazo de 120 s do baú de cima não apaga as correntes do chão, e o baú de cima não troca 2 ou 3 correntes por 1. Para voltar ao NA: tirar as duas chamadas de `chain_chests` e o arquivo.

**Escalada do Eochaid, corrigida em 24/12:** (a) a dica de tecla (`cc_pestis_minigame_ui`, a mesma da Abominação, do Morbus e da Arcana) nunca sumia: `minigame_panel.cpp` lia a hora de `0x38c99d40`, que é outra interface do motor, e não das variáveis globais (`0x38c8f09c`, que `CHeroesClient::Init` guarda), e o 0,2 s de saída não passava. Também some ao entrar na cidade, como no NA. No NA a dica do Eochaid é outra (`cl_eochaid_mounting_hint`), mas liga e desliga nos mesmos pontos. (b) Ao terminar a subida e a descida, a animação deixa a entidade para trás e o NA a põe no chão sob o quadril com a **caixa inteira** (`1808a6560`: 340 x 340 x 170, 200 para baixo, `CTraceFilterNav`). Usávamos uma linha: a arena é um terreno fino e inclinado, sem nada sólido embaixo, e as bordas da caixa ficavam cerca de 11 unidades dentro dele (medido no `3_19.bsp`, no ponto calculado da queda). O modelo do chefe tem escala 0,87 no cabeçalho (`SCAL`, `0x184`), que as duas DLLs aplicam às animações incluídas: conte com ela ao medir.

Não há o que trazer: `AE_HEROES_CLEAR_TARGETS`, `AE_REMOVE_UNTHROWN_PROJECTIL` e `AE_MODIFY_HITBOX_ATTACK_GROUP` (sem sufixo) também não existem nas DLLs do NA; `AE_WEAKPOINT_EVENT` e `AE_SET_LOSE_DAMAGE_AFTER_SEQUENCE` só têm tratamento no Eochaid do NA, e o Dullahan os ignora lá também; `AE_LOCK_SEQUENCE_MOVE_AXIS` só vale para jogador; `AE_HEROPATH_BEGIN_GUIDE_TO_ALL` é do tutorial "Hero's Path", fora desta história. `AE_CL_play_EFFECT` funciona: o registro de nomes não diferencia maiúsculas.

**Feito (HK11):** `AE_DEATHFREEZE_*` (arma no ombro do valente) e `AE_PESTIS_PROP_ATTACK`, nas classes próprias do Death Freeze (`server-native/src/death_freeze.cpp`: gelo que se parte, salto só para baixo) e do Morbus (`morbus.cpp`: o gigante que segura o jogador, a tecla de sair, o ganho por chutar os pequenos); a guarda que não abre dos fortes (`strong_guard.cpp`); o Worm (`worm.cpp`: o do lago não é inimigo); `creta_group_wake` e as Cretas de gelo com os feixes e o sono de pedra das outras (`creta.cpp`). O Priest do NA não tem comportamento que a base do 1.69 não tenha. A função do cliente do NA que encolhe as mãos do Johanus não é chamada por ninguém lá: não há o que trazer.

Comandos de mapa sem par: nenhum conhecido.

## 5. Substitutos postos antes desta regra

Nenhum restante, também depois do EP8 e do EP9 (seções 3c a 3f, com as diferenças de implementação): as classes próprias e o `creta_group_wake` entraram no HK11. O Priest e o `npc_mimic` ficam sobre `CNPC_NormalMonster`, o que equivale às classes deles no NA.

Além disso, **todo** setor é reconstrução: o cliente do NA não traz a tabela `Sectors`.
