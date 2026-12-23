# Mapa do que falta no 1.69: gancho, Abominação e transformação

Feito em 23/12/2026 sobre o fonte recuperado das duas `server.dll` e das duas `client.dll` (`docs/client-source.md`). Diz o que cada recurso de [05-recursos-nativos.md](05-recursos-nativos.md) é no NA, o que já existe no 1.69 e o que tem de ser escrito. **Nada daqui está implementado.**

Como ler:

- Endereços **com a base** (os do documento 05 são sem base): NA servidor e cliente `0x180000000`; 1.69 servidor `0x40000000`, cliente `0x38000000`. Os prefixos `S` e `C` dizem a DLL: `S 180d3dd10`, `C 181593370`.
- "Par" é a função do 1.69 que faz o mesmo papel. "—" é "não existe no 1.69".
- **Provado** = lido no código das DLLs ou nos arquivos do NA. **Hipótese** está escrito como hipótese. O que não tem marca é provado.
- Os deslocamentos de campo do NA (`+0x…`) servem para entender a regra. **Não valem no 1.69**: lá os ponteiros têm 4 bytes. O campo do 1.69 sai da função par.
- Consultar: `py -3.13 scripts/reverse/client_source/compare.py --server <endereço ou nome>`; a classe inteira com `refs.py na CWeaponLinkrope --class --server`.

## 1. Tamanho do que falta

Funções do NA sem par no 1.69 alcançadas a partir das raízes de cada recurso (até 3 chamadas de distância). O número inclui algumas auxiliares curtas e comuns que o pareamento não casou, então é um teto.

| Recurso (servidor) | Funções sem par | Bytes no NA | Funções chamadas que já existem no 1.69 |
|---|---|---|---|
| Gancho | 100 | 39.762 | 112 |
| Abominação | 65 | 22.701 | 107 |
| `func_move_shuttle` e `trigger_aggro` | 14 | 2.925 | 27 |
| Transformação | 53 | 17.453 | 84 |

## 2. O que vale para todos

**Registro.** Entidade, comando e tabela de rede novos entram pela tabela de construtores globais da DLL (`SLOT` em `server169.h`; exemplo que roda em `server-native/tests/registration.cpp`).

**Entidades** (o tamanho é o do objeto no NA):

| Nome no mapa | Registro (S) | Fábrica | Cria o objeto | Tamanho | Base mais próxima no 1.69 (tamanho) |
|---|---|---|---|---|---|
| `weapon_linkrope` | `1800b3240` | `18170e540` | `180d3c3a0` | `0x33a8` | `CWeaponHookshot` (`0x8e4`) |
| `trigger_usable_hook` | `1800af6f0` | `181703e18` | `180cf37d0` | `0x810` | `CTriggerMultiple` (`0x60c`) |
| `hook_anchor_prop` | `1800b2d10` | `18170e110` | `180d3abe0` | `0x30f8` | `CBaseProp` |
| `npc_habitant` | `1800b2900` | `18170e080` | `180d34f80` | `0x5880` | `CNPC_NormalMonster` (`0x2270`) |
| `func_move_shuttle` | `180034eb0` | `1816b3648` | `1804e0620` | `0x600` | `CFuncMoveLinear` (não é a base no NA, mas é quase igual) |
| `trigger_aggro` | `1800aefa0` | `181703e20` | `180cf3930` | `0x678` | `CBaseTrigger` |

Função que registra uma fábrica: S `180d10bf0` ↔ `402ff040`. Construtor de comando: S `180d72330` (par não encontrado; um comando do 1.69 mostra o dele).

**As condições cabem sem aumentar objeto nenhum** (servidor):

| Lista | NA | 1.69 | Espaço no 1.69 |
|---|---|---|---|
| `As_Cond_*` (nomes em S `1801a26a0` ↔ `407f5480`) | até `0xe5` | 121 usadas (`Num_AS_Conds` = `0x79`) | bits em `+0xa0`, 4 palavras de 32 = 128; livres `0x79` a `0x7f` |
| `COND_*` do jogador (nomes em S `18025bd60` ↔ `4083c6a0`) | — | 72 usadas (última `COND_EVY_REVIVABLE`, `0x47`) | 3 palavras de 32 = 96; livres `0x48` a `0x5f` |

A função que marca uma `COND_*` no 1.69 é a `40838440`. Os números do NA **não** servem: as condições novas entram no fim da lista, com o mesmo número nas duas DLLs. Falta conferir no cliente do 1.69 se o espaço é igual (hipótese: é).

**Campos novos do jogador não cabem na classe.** `CHeroesPlayer` tem `0x3bd0` bytes no 1.69 e cada personagem deriva dela (Fiona `0x3c20`, Evy `0x4448`…), então aumentar a base desloca tudo. Proposta: guardar os campos novos numa tabela à parte, por jogador, e enviar por funções próprias de leitura e gravação da tabela de rede. É proposta de implementação, não foi testada.

**O que já está escrito (23/12):** `hook_anchor_prop` nas duas DLLs e `func_move_shuttle` no servidor (`server-native/src`, `client-native/src`; o molde de entidade é `server-native/include/entity169.h` e o de classe de rede é `client-native/include/network169.h`). O teste `ReleaseTest` carrega cada DLL com as dependências reais, deixa os construtores globais rodarem, confere a lista de classes de rede e cria as entidades pela fábrica. Falta ver o cliente conectar.

**Tabela de rede.** `DT_*` tem de existir com o mesmo nome, os mesmos campos e a mesma ordem nas duas DLLs. Uma classe de rede nova no servidor obriga a classe correspondente no cliente, mesmo que ela não tenha campo próprio.

## 3. Gancho (`linkrope`)

**Feito (HK2, 23/12/2026):** arma, gatilho, condições, movimento, munição e comandos em `server-native/src/{linkrope,usable_hook,rope_conditions,rope_movement}.cpp` e `client-native/src/{linkrope,rope_conditions,rope_movement}.cpp`; animações, tabelas de ação, som, item e textos no pacote `s3-linkrope` (`scripts/client/stage_linkrope.py`). Onde o 1.69 não tem espaço no objeto do jogador, os campos ficam numa tabela ao lado (`rope_movement.h`). Falta, só para a raid da Abominação: puxar direto para um membro do chefe (`target_class`, `RopeDashToTarget`, `AE_ROPEDASH_MOVE_SCALE`).

### 3.1 Como funciona no NA

1. O jogador recebe a subarma `linkrope`. Dentro de um `trigger_usable_hook`, o gatilho escolhe a cada instante o alvo: uma âncora do mapa (`hook_anchor_prop`) ou, no modo direto, um NPC vivo do grupo `target_class`. Achou: liga `COND_LINKROPE_ACTIVATED` (mirar) ou `COND_LINKROPE_DIRECT_ACTIVATED` (sem mirar).
2. A tabela de ações (`common_state_rope.txt`) reage à condição: mirar, lançar, puxar, cancelar. O disparo vem de um evento da animação (`fire_rope`).
3. O gancho (projétil) toca. Âncora: ação `S3RopeActionBegin`, animação `chain_move_begin`. Membro do chefe: ação `RopeDashToTarget`.
4. O jogador é levado pela animação mais uma velocidade vertical calculada; cliente e servidor fazem a mesma conta.
5. Se há âncora seguinte, a animação pode emendar (`As_Cond_Subweapon_Use_Continue`) ou soltar (`As_Cond_Subweapon_Use_Cancel`).
6. Caiu: a arma devolve o jogador ao último ponto seguro (`falling_rope_reset`).

### 3.2 Servidor: a arma `CWeaponLinkrope`

Deriva de `CWeaponHookshot`, que **existe** no 1.69. Tabela virtual S `181403938` (569 posições); a do `CWeaponHookshot` do 1.69 é `40c1692c` (502). Posições próprias:

| Posição NA | Função | Posição 1.69 | Função do `CWeaponHookshot` no 1.69 | O que faz |
|---|---|---|---|---|
| 334 | `180d3e300` | 293 | `40868f60` | anota quando a animação é `chain_move_begin_b` |
| 508 | `180d3e920` | ~451 (hipótese) | `408694b0` (hipótese) | limpa o movimento do jogador |
| 525 | `180d3dd10` | 466 | `4086f100` | eventos da animação: `charge_hook`, `cancel`, `fallen`, `fire_rope`, `invisible`, `reset_rope` |
| 542 | `180d3d360` | 481 | `4086f3c0` | estado do gancho: 0 = preso no membro do chefe; 5 = preso na âncora |
| 543, 544 | — | 482, 483 | `4086a4f0`, `4086a510` | leituras curtas |
| 545 | `180d3c820` | 484 | `4086ca70` | cria o projétil a partir da mão (`anim_attachment_LH`/`RH`) |
| 550 | — | 489 | `4086ca00` | leitura curta |
| 551 | `180d3cf70` | 490 | `4086e960` | o projétil tocou: âncora vai ao estado 5, modelo animado ao 0 |
| 564 a 568 | `180d3d0e0`, `180d3e7a0`, `180d3d0b0`, `180d3e370`, `180d3e730` | — | — | utilizável; marcar utilizável; mirando; **desfazer a corda**; distância máxima (padrão 500) |

Auxiliares próprias, todas sem par:

| Função (S) | O que faz |
|---|---|
| `180d3d110` | guarda o ponto seguro e devolve quem caiu |
| `180d3e520` | zera a arma |
| `180d3b9c0`, `180d3bc40`, `180d3b540` | escolhem a âncora por direção e distância na lista global `181a4a228` |
| `180d3cd60` | ponto preso mais próximo no corpo do chefe |
| `180d3e860` | manda ao cliente `cc_show_rope_hitbox_effect` / `cc_clear_rope_hitbox_effect` |

**Tabela de rede `DT_WeaponLinkrope`** (montada em S `1800b2f10`), cinco campos além dos da base: `m_hasNextAnchor`, `m_isUseable`, `m_isCancelEnable`, `m_isDirect`, `m_isAimDuring`.

### 3.3 Servidor: as entidades do mapa

**`trigger_usable_hook`** (`CTriggerUsableHook`, base `CTriggerMultiple`), tabela `1813eb040`. Chaves: `max_rope_distance`, `direct`, `cancel_enable`, `target_class`, `action_by_aming` (escrito assim no NA).

| Posição NA → 1.69 | Função NA | Função base no 1.69 | O que faz |
|---|---|---|---|
| 28 → 26 | `180d0ad90` | `402e69d0` | nascer |
| 129 → 117 | `180d0be40` | `402e6d10` | entrou |
| 131 → 119 | `180d019f0` | `402ec840` | saiu: apaga a marca visual e zera a arma, menos com a corda em movimento ou `As_Cond_Rope_Fire` |
| 299 → 259 | `180d06fa0` | `402ec7f0` | dentro: escolhe o alvo e liga ou desliga as condições; sem alvo e mirando, força a ação `RopeCancel` |

**`hook_anchor_prop`** (`CHookAnchorProp`, base `CBaseProp`), tabela `181402bb0`; nascer é a posição 28 (`180d3c1d0`) → 26 (`40275270`) e põe a âncora na lista global.

- Chaves: `anchor_active`, `target_ladder`, `force_height`, `move_distance` (padrão 160), `extra_rope_velocity`.
- Entradas: `Active` `180d3c090`, `Inactive` `180d3c0a0`, `Visible` `180d3c0c0`, `Invisible` `180d3c0b0`. Saída: `OnActive` (disparada em `180d3c140`).
- Rede: `DT_CHookAnchorProp`, sem campo próprio.

### 3.4 Movimento do jogador (as duas DLLs)

Cinco campos novos na tabela de rede do jogador (S `18068d950` ↔ `40536780`; C `180ab9870` ↔ `386ffd90`): `m_isRopeMoving`, `m_ropeMoveSeqIndex`, `m_isRopeMoveContinueState`, `m_ropeMovingZVelcity` (escrito assim), `m_ropeTargetHeight`.

A conta entra **num ponto só** de cada DLL:

| | NA | 1.69 |
|---|---|---|
| Servidor | S `1802a8570` (`CHeroesPlayerMove`, posição 2) | `407470f0` |
| Cliente | C `18027cca0` (`CHeroesPrediction`, posição 20) | `38793020` |

Regra: só com velocidade vertical diferente de zero e enquanto a animação atual é a da corda. Ao trocar de animação, a sobra é `velocidade × ciclo` se a ação é de continuação e zero se não é. Somam-se à altura do movimento: a velocidade, a sobra e, havendo altura de destino, `altura de destino × ciclo`.

O que já existe no 1.69 e a corda usa: ligar a escala de movimento (S `1806be840` ↔ `40552570`), o valor da escala (S `1806be870` ↔ `405525a0`), o alvo (S `1806bd390` ↔ `405551e0`) e a inicialização do jogador (S `180692630` ↔ `4055c5d0`; C `180abeb50` ↔ `38704200`). As funções que gravam os campos novos (S `1806be4d0` a `1806be640`, `1806bd4c0`, `1806bd290`) não existem. Limpeza de segurança: S `18069bca0`, quando o jogador volta a parado ou correndo.

### 3.5 Condições, eventos de animação e comandos

| Nome | NA | 1.69 |
|---|---|---|
| `COND_LINKROPE_ACTIVATED`, `COND_LINKROPE_DIRECT_ACTIVATED` | `0x23`, `0x24`; escolha pela subarma em S `180259a60` ↔ `40830690`, C `180227be0` ↔ `38894fe0` | faltam |
| `As_Cond_Subweapon_Use_Continue`, `_Cancel`, `As_Cond_Rope_Fire` | `0x96`, `0x97`, `0x98` | **faltam as três** (o documento 05 só citava a última) |
| `AE_ROPEDASH_MOVE_SCALE` | `0x12e`; tratado em `CHeroesPlayer`, S `1806a3db0` ↔ `40560e10`: só liga ou desliga a escala | feito (HK6), id `0x133`; `AE_SEQUENCE_MOVE_SCALE`, que liga e define o valor, já existe |
| `AE_ATTACH_ROPE`, `AE_REMOVE_ROPE` | `0x184`, `0x185`; tratados em `CBaseCombatCharacter`, S `18045ad10` ↔ `400fb180` | faltam |

`AE_ATTACH_ROPE` **não é o gancho do jogador**: estica uma corda visual entre dois pontos do modelo de qualquer combatente, com nome, largura e material (padrão `cable/heroes_metalchain_01.vmt`). A função que cria a corda existe (S `180775be0` ↔ `40700a10`). A arma não depende dele.

| Comando | Registro → função (S) | O que faz | 1.69 |
|---|---|---|---|
| `ammo_linkrope_change_infinite` | `18000b6e0` → `18020d070` | munição sem limite | falta |
| `ammo_linkrope_change_original` | `18000b720` → `18020d0b0` | volta a 1 | falta |
| `falling_rope_reset` | `1800b2e10` → `180d3e9c0` | recupera quem caiu (o cliente manda) | falta |
| `rope_falling_invincible` | `18004bb90` → `1806cf590` | estado `revive_invincible_habitant_raid` por 1 s | falta |
| `set_linkrope_thresoldangle` | `18004bf50` → `1806d03b0` | ângulo da mira | falta |
| `update_battle_subweapon_sync` | `18004db80` → `1806d1040` | reaplica a subarma da batalha (`1806a9500`, sem par) | falta |
| `rope_air_speed` | variável, S `1800b3080` e C `18009af30` | velocidade no ar | falta |
| `rope_continue_move_scale` (0.1), `default_rope_moving_length` (400), `rope_moving_z_velocity` (100), `rope_destination_height_diff` (500), `rope_move_target_debug` | variáveis | ajuste do movimento | faltam |
| `fire_rope` | **não é comando**: texto do evento de animação lido na posição 525 da arma | dispara o gancho | — |
| `battle_rope_move` | **não é comando**: contador de título e missão, enviado por S `180561d70` ↔ `4035faa0` | conta o uso | a função existe |

Durante a corda a arma também muda `plr_falling_height_check_hull_mode` (1 e depois 0) e `plr_falling_motion_minimum_height` (10 e depois 120); as duas existem no 1.69.

Outras tabelas que recebem uma linha: munição (`AMMO_TYPE_LINKROPE`, S `18020c0e0` ↔ `40740320`), tipos de arma (S `18028eb80` ↔ `40826210`) e nomes de subarma (S `1806bc320` ↔ `40553f30`). `cc_set_sub_weapon` existe no servidor do 1.69 (`40a03c50`).

### 3.6 Cliente

`C_WeaponLinkrope`, base `C_WeaponHookshot` (existe; tabela `38bf87fc`, 457 posições). NA: construtor C `181592f20`, tabela `181c57938`, registro `18009ad50`, tabela de rede `181592dc0`. O desenho da corda é **herdado** do gancho antigo.

| Posição NA → 1.69 | Função (C) | O que faz |
|---|---|---|
| 286 | `181593370` | anota `chain_move_begin_b` |
| 475 → 429 | `1815931d0` | eventos: `setcond_continue`, `setcond_cancel`, `fire_rope`, `fallen` (manda `falling_rope_reset`) |
| 502 → 447 | — | herdado com ajuste curto |
| 504, 505 → ~449, ~450 (hipótese) | — | desfazer |
| 512 a 514 | — | utilizável e mirando (novas) |

Também no cliente: `C_HookAnchorProp` (C `180eea4e0`, sem campo) e os comandos `cc_show_rope_hitbox_effect` (`18004f150`) e `cc_clear_rope_hitbox_effect` (`18004ec10`).

### 3.7 Dados

`weapon_linkrope.txt`, `common_state_rope.txt` (incluído por cada `player_action_state_*.txt`) e as ações `S3RopeAction*` de `common_state_etc.txt` estão em texto aberto na extração do NA. Todas as palavras-chave que esses arquivos usam existem no 1.69; só faltam as condições novas. As animações (`chain_move_begin`, `_during`, `_end`, `rope_*`) têm de existir para cada personagem: não conferi isso.

## 4. Abominação (`npc_habitant`)

**Servidor (HK5) e cliente (HK6) escritos:** cliente em `client-native/src/habitant.cpp`, `minigame_panel.cpp`, `entity_camera.cpp`; servidor em `server-native/src/habitant.cpp`, `trigger_aggro.cpp` e `event_queue.cpp`, sobre a base comum `include/npc169.h` (monstro novo com agendas, tarefas e condições próprias, para reusar nos outros chefes). Ficaram de fora o tipo `0x6e` e a gravação em `+0x550` ao nascer, de sentido não provado.

### 4.1 Servidor: `CNPC_Habitant`

Base `CHeroes_AI_BaseActor` (existe; tabela `40b20b74`, 856 posições no 1.69 contra 962 no NA). Tabela principal S `1813fdf68`. Registro da IA: S `180d377a0`.

| Posição NA → 1.69 | Função NA | Função base no 1.69 | O que faz |
|---|---|---|---|
| 28 → 26 | `180d39600` | `403e1db0` | nascer |
| 61 → 58 | `180d365f0` | `400ffb80` | tipo (`0x6e`) |
| 70 → 67 | `180d38730` | `400f8740` | dano; no casulo, escala pela fase |
| 304 → 264 | `180d37150` | `403d7a90` | eventos da animação |
| 489 a 491 | `180d38720`, `180d386c0`, `180d386e0` | par da base só em 490: `403b9d80` | curtas; posição não provada |
| 519 → 461 | `180d38400` | `403c1040` | ciclo: troca de alvo, pendura e move jogadores, traz de volta quem caiu |
| 526 → 468 | `180d39420` | `403da840` | condição `0x98`–`0x9d` → agenda `0xb3`–`0xb8` |
| 530 → 472 | `180d39850` | `403cc780` | começar tarefa |
| 532 → 474 | `180d392d0` | `403d43c0` | executar tarefa |
| 545 → 486 | `180d39cf0` | `403ac650` | tradução de atividade ou agenda (hipótese) |
| 548 → 489, 549 → 490, 551 → 492, 710 → 649, 763 → 702 | curtas | `400467c0`, `403a74b0`, `403a74c0`, `403a74d0`, `400467b0` | iguais em papel às do `CNPC_NormalMonster` |
| 550 → 491 | `180d35d90` | `403a4f10` | não identificada |

| Tipo | Nomes e números no NA |
|---|---|
| Condições | `CLIMB_MODE` 152, `INTERRUPT_ATTACK` 153, `APPROCH_ATTACK` 154, `PROJECTILE_ATTACK` 155, `ROUTE_BLOCKED_ATTACK` 156, `COCOON_CHANGE` 157 (prefixo `COND_HABITANT_`) |
| Agendas | `CLIMB_MODE` 179, `INTERRUPT_ATTACK` 180, `APPROCH_ATTACK` 181, `PROJECTILE_ATTACK` 182, `ROUTE_BLOCKED_ATTACK` 183, `COCOON_CHANGE` 184 (`SCHED_HABITANT_`) |
| Tarefas | `CLIMB_MOVE_POSITION` 258, `SET_INTERRUPT` 259, `PROJECTILE_ATTACK` 261, `FACING` 263, `CLIMB_BEGIN` 264, `CLIMB_DURING` 265, `CLIMB_END` 266, `ROUTE_BLOCKED_ATTACK` 267, `COCOON_CHANGE` 268 (`TASK_HABITANT_`); 260 e 262 não têm nome identificado |
| Atividades | `ACT_HABITANT_CLIMB_BEGIN`, `_DURING`, `_SUCCESS`, `_FAIL`, `ACT_HABITANT_TRACE_ATTACK_2`, `_PROJECTILE`, `ACT_HABITANT_ATTACK_NORMAL_B`, `_RIGHT`, `_LEFT`, `ACT_COCOON_CREATE`, `ACT_COCOON_BREAK` |
| Eventos de animação | `AE_COCOONGAUGE_DAMAGE_PERCENT`, `_ADD_ACTIVE_LINE`, `_CLEAR`; `AE_HABITANT_HANG_FACTOR`, `_CLIMB_MODE`, `_INTERRUPT_ATTACK`, `_MINIGAME_START`, `_MINIGAME_END`, `_MINIGAME_INPUT_DISABLE`, `_KEYINPUT_COUNT`, `_SET_ATTACK_HEIGHT`, `_CLIMB_POSITION_TELEPORT` |

Os números de condição, agenda e tarefa seguem a contagem do NA; no 1.69 começam depois da última da classe base.

`DT_NPC_HABITANT` não tem campo próprio: existe só para o cliente criar a classe certa.

**Fluxo da luta:**

- **Casulo**: contador começa em 3; `habitant_cocoon_break` tira 1 e avisa. O medidor vai ao cliente por `cocoon_gauge_visible %d`, `cocoon_gauge_alpha %d %d` e `cocoon_gauge_update` (S `180d388b0`, `180d36830`, `180d395a0`). Trocar o casulo muda o modo da IA (`mode_attack_normal`, `mode_attack_cocoon`); com 30% de vida entra `mode_attack_phase` e o gatilho `trig_fall_bell` do mapa é acionado (S `180d36620`).
- **Pendurar**: S `180d35eb0` pega quem está perto dos pontos `Attachment_Hang_00` a `_03`, entrega ao controle de agarrão e abre o minijogo.
- **Minijogo**: `habitant_key_input` (S `180d3a260`) conta as teclas e força a ação `HangAttack`. Sucesso com teclas ≥ jogadores × 3. S `180d391b0` encerra.
- **Queda**: S `180d38cf0`, `180d39eb0`, `180d38ab0` escurecem a tela e levam o jogador a `teleport_assist_01` a `_04`.

### 4.2 `SnatchControllerHabitant`

Base `SnatchControllerNPC` (existe: construtor `4065d8e0`, tabela `40bd92ac`, 26 posições). NA: `0x100` bytes, tabela S `181400808` (29).

| Posição NA → função no 1.69 | Função NA | O que faz |
|---|---|---|
| 1 → `4065dc50`, 16 → `4065dae0`, 17 → `4065c6f0`, 18 → `4065c400` | curtas (18 = `180d37140`, ação `HangIdle`) | identidade e nomes das ações |
| 6 → `4065dc90` | `180d37580` | fim pelo evento `finish` |
| 21 → `4065d740` | `180d38fa0` | soltar: desliga câmera e interface, lança com `DamageLaunchBegin` ou `FallingDuring`/`FallingEnd` |

As ações `HangIdle` e `HangAttack` são dados (`common_state_etc.txt`) e faltam no 1.69; as de lançamento e queda existem.

### 4.3 Comandos do servidor

| Comando | Registro → função (S) | O que faz |
|---|---|---|
| `habitant_battle_prepare` | `1800b2790` → `180d3a0e0` | prepara a interface (`cc_pestis_minigame_ui`) |
| `habitant_cocoon_break` | `1800b27d0` → `180d3a150` | tira 1 do casulo |
| `habitant_key_input` | `1800b2810` → `180d3a260` | tecla do minijogo |
| `habitant_process_teleport` | `1800b2850` → `180d3a350` | traz quem caiu |
| `habitant_rope_motion_load` | `1800b2890` → `180d3a3e0` | entrega o gancho a todos, com munição sem limite |
| `title_habitant_rope_bell`, `title_habitant_rope_move` | `1800b2930` → `180d3a400`, `1800b2970` → `180d3a450` | contam `habitant_rope_bell` e `habitant_rope_move` para título |
| `eventqueue_clear` | `180042100` → `180602490` | esvazia a fila de eventos do mapa (`180493b50`) |

Nenhum existe no 1.69. Os três últimos são os mais simples. Para `eventqueue_clear`, o 1.69 só esvazia a fila ao carregar um jogo salvo (começo de `40130c10`); o nosso repete esse laço (fila `40cadc90`, primeiro evento em `+0x30`, memória `40d24cb0`).

### 4.4 `func_move_shuttle` e `trigger_aggro`

**`func_move_shuttle`** (`CFuncMoveShuttle`, base `CBaseToggle`), tabela S `181054328`. É um `func_movelinear` que volta sozinho depois de `KeepTime`. O `CFuncMoveLinear` do 1.69 (tabela `40a93324`, 244 posições) já faz quase tudo e é o melhor ponto de partida: nascer `40183960`, sons `401836e0`, chegada `40184380`, que já dispara as duas saídas. Faltam a volta programada, a entrada `Shuttle` e as chaves próprias.

| Posição NA → 1.69 | Função NA | Função base no 1.69 | O que faz |
|---|---|---|---|
| 28 → 26 | `1804e2230` | `40102f30` | nascer: velocidade padrão 100; sem `MoveDistance`, usa o tamanho do objeto |
| 29 → 27 | `1804e1bd0` | `40050df0` | carregar os sons |
| 44 → 42 | `1804e1000` | `40101f70` | texto de depuração (dispensável) |
| 49 → 46 | — | `400ffe20` | curta |
| 54 → 51 | `1804e1660` | `402c7790` | chegou: dispara `OnFullyOpen` ou `OnFullyClosed` e agenda a volta (`1804e0f90`) |
| 190 → 173 | `1804e0f70` | `40183cc0` | criar o corpo físico (o do `CFuncMoveLinear` serve) |

Chaves: `movedir`, `StartSound`, `StopSound`, `MoveDistance`, `KeepTime`. Entrada: `Shuttle` (`1804e1590` → `1804e19b0`). O movimento em si existe (S `180ccaad0` ↔ `402c7aa0`).

**`trigger_aggro`** (`CTriggerAggro`, base `CBaseTrigger`), tabela S `1813eb9b8`. Quem entra vira alvo obrigatório do NPC `target_class` por `aggro_time` segundos.

| Posição NA → 1.69 | Função NA | Função base no 1.69 |
|---|---|---|
| 28 → 26 | `180d0a330` | `402e6300` |
| 129 → 117 | `180d0ae60` | `402e6430` |

A regra está em S `1805aeeb0`, **sem par**: não troca se o alvo obrigatório atual ainda vale e está vivo; senão define o inimigo, o prazo e agenda a retirada. Exige guardar alvo e prazo por NPC.

### 4.5 Cliente

| Peça | NA (C) | 1.69 |
|---|---|---|
| `C_NPC_Habitant` (`DT_NPC_HABITANT`) | tabela `181c56838`; própria só a inicialização do medidor (posição 29) | falta |
| `cc_habitant_minigame_start` / `_end` | `181592180` / `181592170`: ligam e desligam a leitura de tecla (`180e8da50` / `180e8ddb0`); a tecla 5 manda `habitant_key_input` (`181591f60`) | falta |
| `cl_habitant_cam_on` / `_off` | `1815921f0` / `181592190`: câmera em `<ponto>_Cam` olhando `<ponto>_Target` | falta |
| Câmera presa a um ponto do modelo | `180a57170` | **sem par**; a câmera comum tem (`180a56800` ↔ `385546c0`, `180a4d3b0` ↔ `38557fa0`) |
| Medidor do casulo (`CocoonGauge`) | `cocoon_gauge_alpha` `181592650`, `_update` `1815926d0`, `_visible` `181592870` | falta, com o arquivo da interface; o Dullahan usa o mesmo |
| `cc_pestis_minigame_ui` | interface do minijogo | falta, com o arquivo da interface |

O gerente de janelas existe (C `180be9970` ↔ `385f7ef0`). Os arquivos de interface e o modelo da Abominação não foram conferidos na extração do NA nem no cliente do laboratório.

## 5. Transformação (`polymorph_csf`)

### 5.1 Como funciona no NA

O estado `npc_polymorph` (`status_effect.txt`) tem o tipo `polymorph_csf` e um nome de ficha. Ao começar, o servidor lê a ficha em `scripts/change_csf_info.txt` e troca nome, nível, atributos, visual, ações, habilidades e atalhos do jogador; ao acabar, desfaz. A ficha da Ceara (`npc_ceara`): visual `csf/npc_ceara.csf`, classe `fiona`, nível 90, vida 9.000, ataque 26.000, defesa 18.000, escudo.

### 5.2 Servidor

| Peça | NA (S) | 1.69 |
|---|---|---|
| Tipo de estado `polymorph_csf` | criador `180ad6450` (`0xe0` bytes), tabela `1812e0bf8`, começo `180ad61c0`, fim `180ad6330` | falta; `status_effect.txt` é lido em `404fd2b0` |
| Objeto global e consulta "está transformado?" | `1801f6b00`, `1801f6c40` | falta |
| Aplicar a ficha | `1801f6ce0` (3.464 bytes) | falta |
| Ler a ficha | `1801f8600` | falta |
| Desfazer | `1801f8a20` | falta |
| `cl_polymorph_playerclass` | variável lida do cliente | falta; `cl_playerclass` é lida em `403712c0` e `4055a270` |

Quem consulta a transformação, já com par (é onde entra o desvio):

| NA (S) | 1.69 | Papel |
|---|---|---|
| `1805d0e50` | `403712c0` | escolhe o personagem criado |
| `1806afdf0` | `40539060` | classe do jogador |
| `1806a2d80` | `40532920` | atributos |
| `1806c0da0` | `4055b480` | nascer |
| `1806ddd60`, `1806ddf00` | `4056a140`, `40568c30` | carregar o visual |
| `18079a510` | `40702320` | águas termais |
| `1806c32d0`, `18069c9c0`, `1806a7a90`, `1806b1f20`, `1806c4760`, `1806c4b30`, `1806c6090` | `4055a270`, `405558c0`, `4055f720`, `4054dfa0`, `40540170`, `40531280`, `4055b910` | outros usos no jogador, papel não identificado um a um |

Sem par: `1806c4d50`, `1806c4e50`, `1806c4f20`, `1806c5d80`, `1806c6300`, `1806a6c20`, `180b3c450`, `180b3ef40`, `180b41970`.

### 5.3 Cliente

| Peça | NA (C) | 1.69 |
|---|---|---|
| Variável `cl_polymorph_playerclass` (padrão `lethita`, enviada ao servidor) | `18004f4d0` | falta |
| Objeto global e consulta | `1801f4830`, `1801f49a0` | falta |
| Aplicar e ler a ficha | `1801f4a40` (3.149 bytes), `1801f5740` | falta |
| Onde é chamado: mudança de estado do jogador | `180ae25e0` | `387033b0` |
| Quem consulta, com par | `180acf030`, `180adb030`, `180ddbb20`, `181138f50`, `18116df80`, `181170c10`, `1813ff370` | `386f3e60`, `386f1b70`, `3860abd0`, `385eadf0`, `385d9860`, `385da330`, `383d98a0` |
| Quem consulta, sem par | `180ae2560`, `180d6c250`, `180dd75d0`, `180ee6b30`, `180f66350`, `18072ef50` | — |
| Usar o item (`polymorph_*`) e desfazer | `180f78810`, `1814db7c0` | `3834df40`, `38317060` |
| Recusas (dentro de prédio, conversa, exército real, objeto) | `180d6c250`, `180ee6b30`, `18072ef50` | faltam |

**Escrita em 23/12/2026 (HK12)**: `client-native/include/polymorph.h` (leitor da ficha, igual nas duas DLLs), `server-native/src/polymorph.cpp` e `client-native/src/polymorph.cpp`. Diferenças de forma, com o mesmo resultado:

- O NA avisa o cliente pela variável `cl_polymorph_playerclass` e por uma mensagem. Aqui o número da ficha é um campo de rede do jogador (`m_polymorphSheet`, junto dos cinco da corda); a variável não é necessária, porque o estado vive na DLL.
- O retrato da janela do personagem do 1.69 é o modelo desenhado ao vivo (`img://_rt_CharacterDialog`): mostra a Ceara sem retrato próprio (`c_info_ceara.tga` não entra).
- O estado tem `ServerSide` 2: acaba quando o personagem sai do jogo.
- Ficam de fora só as recusas de coisas que o 1.69 não tem: exército real, encantamento público, registro de bilhete e objeto interativo.
- O 1.69 `408b7df0` procura um texto **dentro** de outro; a comparação sem diferenciar maiúsculas é `40994755` (cliente `38a5dfc6`). O HK2 usava a primeira para reconhecer as animações de batalha; corrigido junto.

O arquivo da ficha tem de estar igual no cliente e no servidor. Exigir a forma para zarpar é regra do nosso servidor de jogo, não da DLL (os textos de recusa não têm quem os use no cliente do NA).

## 6. Chefes que hoje usam `CNPC_NormalMonster`

Todos derivam de `CHeroes_AI_BaseActor`. "Além do comum" é o código próprio descontando as dez funções curtas que o `CNPC_NormalMonster` também tem; não inclui o registro da IA nem auxiliares.

| Chefe | Registro (S) | Tamanho NA | Funções próprias | Além do comum | Rede | Classe no cliente |
|---|---|---|---|---|---|---|
| Priest | `1800b2aa0` | `0x57b0` | 10 | **0** | — | não tem |
| Worm | `180063fc0` | `0x57b0` | 10 | 102 bytes | — | não tem |
| Death Freeze | `1800b4190` | `0x57c8` | 20 | 1.383 | `DT_NPC_DeathFreeze` | `C_NPC_DeathFreeze` |
| Ghost | `180065c60` | `0x5800` | 19 | 2.001 | — | não tem |
| Morbus | `18006dd30` | `0x57c8` | 20 | 3.591 | `DT_NPC_Morbus` | `C_NPC_Morbus` |
| Dullahan | `1800b4470` | `0x5848` | 23 | 4.032 | `DT_NPC_DULLAHAN`, campo `m_isActiveShield` | `C_NPC_Dullahan` |
| Eochaid | `180063f00` | `0x59b8` | 34 | 7.530 | `DT_NPC_Eochaid` (no cliente o texto é `DT_NPC_EOCHAID`) | `C_NPC_Eochaid` |

- **Priest**: o substituto só erra o tipo (`0x70` em vez de `0x66`), que o 1.69 não conhece (o maior dele é `0x6b`): nada a escrever.
- **Worm**: tipo `0x6f` (idem) e, ao nascer (`1808aa760`), dois efeitos visuais: sem sombra (`0x50`).
- **Ghost**: uma condição e uma agenda de fusão (`COND_GHOST_FUSION`, `SCHED_GHOST_FUSION`).
- **Dullahan**: agendas de espírito, selo, escudo e volta ao centro; usa o medidor `CocoonGauge` da Abominação.
- **Eochaid**: agendas de escalada e quebra do ponto fraco, controle de agarrão próprio (`SnatchControllerEochaid`), flecha de cenário (`CEochaidEnvArrow`) e câmera (`cl_eochaid_cam_on`). Escrita no 1.69 em `server-native/src/eochaid.cpp` e `sky_arrow.cpp` (HK10).
- **Morbus, Death Freeze e Worm**: escritos em `server-native/src/morbus.cpp`, `death_freeze.cpp`, `worm.cpp` e `strong_guard.cpp`; a tecla de sair do agarrão em `client-native/src/habitant.cpp` (HK11).

## 7. O que escrever, e em que ordem

| # | Peça | Onde | Depende de | Tamanho relativo |
|---|---|---|---|---|
| 1 | Sombra do Worm | servidor | nada | muito pequeno |
| 2 | `func_move_shuttle` (**feito**); `trigger_aggro`, `eventqueue_clear` e contadores de título só existem no mapa da raid (`3_21`) e vão com o item 9 | servidor | nada | pequeno |
| 3 | Condições, eventos `AE_*`, munição, tipo de arma, nome da subarma | as duas | nada | pequeno, muitos pontos |
| 4 | Cinco campos do jogador e a conta do movimento | as duas | 3 | médio; é o maior risco |
| 5 | `CWeaponLinkrope` e `C_WeaponLinkrope`, com `DT_WeaponLinkrope` | as duas | 3 e 4 | grande (cerca de 10 KB de código no NA) |
| 6 | `hook_anchor_prop` e `trigger_usable_hook` | as duas | 5 | médio |
| 7 | Comandos da corda, dados e animações | as duas | 5 e 6 | pequeno em código |
| | **Libera** as seis batalhas do EP6 que esperam o gancho e a travessia do EP7 | | | |
| 8 | Câmera presa ao modelo, leitura de tecla, interfaces do casulo e do minijogo | cliente | arquivos de interface | médio |
| 9 | `SnatchControllerHabitant`, `CNPC_Habitant` e `C_NPC_Habitant` | as duas | 2, 7 e 8 | grande (cerca de 13 KB) |
| | **Libera** a raid da Abominação | | | |
| 10 | Ficha, objeto global e tipo de estado `polymorph_csf` (10 a 12 **feitos**, HK12) | servidor | nada | médio |
| 11 | Desvios de classe, visual, atributos e nascimento | servidor | 10 | médio, muitos pontos |
| 12 | Aplicar no cliente, usar o item, recusas | cliente | 10 | médio |
| | **Libera** o interlúdio da Ceara (falta ainda o conteúdo da seção 3b do documento 05) | | | |
| 13 | Death Freeze, Ghost, Morbus, Dullahan, Eochaid | as duas | Dullahan: 8 | um de cada vez |

A transformação (10 a 12) não depende do gancho e pode andar em paralelo.

**Provar primeiro:** criar **uma** classe de rede nova nas duas DLLs e ver o cliente conectar. Tudo que é grande (5, 6, 9, 13) depende disso. `hook_anchor_prop` é o melhor teste, porque não tem campo próprio.

## 8. O que ficou em aberto

- Registro de classe de rede nova no 1.69: o caminho existe pela tabela de construtores, mas ninguém exercitou no jogo.
- Posições virtuais marcadas "~", "não provada" ou "hipótese".
- Espaço para as condições novas no **cliente** do 1.69.
- Função de esvaziar a fila de eventos no 1.69.
- Animações da corda por personagem, modelo da Abominação e arquivos das duas interfaces.
- O pareamento erra por falta, não por troca: de 54 comandos presentes nas duas DLLs, 17 foram pareados, todos certos. "Sem par" numa função curta não prova que ela não existe; nas funções próprias das classes novas, prova.
