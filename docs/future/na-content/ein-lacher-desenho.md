# Ein Lacher: desenho da parte nativa (entrega a)

Levantamento só de leitura, 24/12/2026, em duas rodadas (a segunda localizou os ganchos no 1.69, leu o que estava aberto e corrigiu a primeira). Nenhum código foi escrito e nada foi testado no jogo. Complementa a seção 3.1 de [03-meta-ate-o-nivel-95.md](03-meta-ate-o-nivel-95.md) e [sistema-ein-lacher.md](sistema-ein-lacher.md).

**Como ler.** *Fato* = lido no arquivo do NA (endereço ou tabela). *Conclusão* = dedução nossa. *Proposta* = o que sugerimos fazer. Endereços `18…` são do NA (64 bits) e `4…`/`38…` do 1.69. Registradores e bytes são da `server.dll` do laboratório; conferir os bytes de entrada antes de gravar cada desvio.

## 1. Resumo e correções à medição 3.1

| # | Ponto | Tipo |
|---|---|---|
| 1 | O fator do servidor são **três números**, não um: `a` (coeficiente inteiro do dano que o jogador dá), `b` (base do dano que o jogador recebe) e `c` (vida de referência). A posição 0x568, citada na 3.1 como dano do jogador, é `b`: dano **recebido**. | fato |
| 2 | O modo é ligado pela `engine.dll` de quem hospeda a batalha, por um bit da mensagem de início da fase (`GameStartGrantedMessage`). O tratador do 1.69 não tem esse bit nem os três números. | fato |
| 3 | A `engine.dll` do 1.69 já trata `ClientCmdMessage` (executa um comando no cliente). Serve para o modo e os três números, **desde que mandada antes** do início da fase (3.2). Para os painéis, mensagens próprias são melhores (5.1). | fato + proposta |
| 4 | Durabilidade, Evil Core, arma secundária e consumíveis de atalho não estão no modo da `server.dll`: os dois primeiros são colunas do banco, os outros o nosso servidor já sabe limitar. A `server.dll` só barra dois efeitos de estimulante. | fato + conclusão |
| 5 | "10 por dia": o cliente compara o limite 10 com o contador **da própria fase**, e só para fase da lista do dia; fora disso pede o passe. O texto do jogo fala em 10 batalhas sorteadas por dia. São duas coisas diferentes. | fato (ver 6.2) |
| 6 | O `SailingMenuDialog` **não** é o menu do porto: é o menu "Partir" da interface da cidade. No porto, NA e 1.69 abrem o quadro de regiões. | fato (ver 4.4) |

## 2. `server.dll`: o modo igualado

### 2.1 Quem liga

| Passo | NA | 1.69 |
|---|---|---|
| Mensagem de início chega à `engine.dll` do anfitrião | `1803a4ae0` | `423efb90` |
| Convars gravadas | `equal_quest_mod` = bit 4 do byte +0x34; mais uns dez modos irmãos | só `check_game_mode`, `current_combat_difficulty`, `quest_started_player_count` |
| Depois disso | avisa `Heroes001`, inicia o relógio, troca o mapa, `cc_combat_record_reset` | igual, sem os modos |
| Convar na `server.dll` | `DAT_181762a30`, criada em `180005130`, replicada aos clientes | não existe |
| Leitor | `180187650` (na `client.dll`, `180180f20`) | não existe |

Conclusão: o modo vale para a partida inteira e está ligado antes de o mapa carregar. Como as fases são de 1 jogador, anfitrião e jogador são a mesma pessoa.

### 2.2 Dano (o núcleo do modo)

| NA → 1.69 | O que muda | Gancho no 1.69 |
|---|---|---|
| `1801e1c20` → `408a7740` | **Jogador → monstro:** a curva de ataque acima do limiar (`1801e18f0`) não se aplica; a diferença ataque − defesa para em 10.000, ou o coeficiente para em 43,6; soma `(int)a`; se o ataque for menor que 1, o coeficiente é só `(int)a`. **Este é o caso comum**, porque o ataque do modo é só o que os efeitos somam (linha de `180287840`). **Monstro → jogador:** `b + (atributo 2 − defesa) × 0,00506`, em que atributo 2 é a defesa enviada pelo servidor: a diferença é a armadura perdida na luta. Equilíbrio (atributo 0x13) limitado ao máximo; o que falta volta como metade: `falta × coeficiente × 0,005` | entrada (`sub esp,0x58; push esi; push edi`), cdecl, resultado em `st0`. Os dois tetos **já existem** no ramo jogador → monstro. Teto do equilíbrio: `40f79554`/`40f79558`, sorteio `408a1040` em `408a80c7`. Ramo monstro → jogador: `408a1210`, chamada em `408a7c3c` |
| `1801e2bd0` → `408a8940` | não sorteia a variação pelo equilíbrio: a média já entrou no coeficiente | caminho normal em `408a9005`: chama `408a8240` (`408a901a`), soma atributo 0xf ÷ 40, chama `408a83b0` em `408a91e7`. Os sorteios de `408a8c03` e `408a8faf` são dos ramos entre jogadores |
| `1801e5da0` → `408a83b0` | crítico recalculado entre jogador e monstro; dano recebido × `vida máxima ÷ c` (`c` = 0 desliga); dano adicional (atributo 0x1d) ignorado | cdecl. Crítico: `408122d0` chamada em `408a83ec`, guardado em `[esp+0x18]`. Vida: depois de `408a8854` (ramo da vítima jogador, `edi` = jogador, dano em `[esp+0x14]`). O atributo 0x1d não existe no 1.69 |
| `1801e6400` → dentro de `408a8120` e `408a8240` | **Correção:** não é resistência a crítico. É a **defesa do alvo** menos o atributo 0x1c do jogador, depois a penetração; no modo, o 0x1c não desconta | **nada a fazer:** o bloco de atributos do 1.69 tem 0x19 entradas (até 24), então não há 0x1c a ignorar. Defesa = virtual +0x650, penetração `408a0fb0` |
| `180287840` → `4081f260` | **Correção:** o ataque do jogador usa só a parte **dada por efeitos temporários** (lista `m_addedStatList`); o equipamento não entra e, sem efeito ativo, o ataque é 0 | virtual 403 do jogador (+0x64c). No modo, trocar `40532920(n)` por `407594d0(n)` com `ecx` = jogador + 0x21e8. Físico em `4081f348`, mágico em `4081f319`, soma dos dois em `4081f328` (`ecx` = `edi` = jogador). `40532920` = valor do servidor (`40759560`, lista `m_lastStatList`) + efeitos (`407594d0`, lista `m_addedStatList`) + transformação (`40597010`). As duas primeiras estavam trocadas nesta tabela; quem soma os efeitos é `40550710`, que lê `407594d0` e grava por `40759490` |
| `180248930` → `408522e0` | vida do monstro × (1 + (velocidade de ataque − base) × 0,002), entre 1,0 e 1,2 | desvio na saída da função |
| `180645030` → três lugares | cura de poção: vida máxima × valor × 0,00014 (vida de referência ≈ 7.143) | `40520e20` (thiscall, valor float; própria pessoa), `40520c80` (thiscall, valor int), e em linha em `405229a0` (grupo): trocar o valor em `st0` antes da conversão de `40522bc5`. Vida máxima = virtual +0x9a0 |

**Crítico no modo** (fato, `1801e5da0`): com `m` = multiplicador de `408122d0` e `p` = chance de crítico do último teste do atacante, `r = min(p, (1,25m − 1) ÷ 2m)` e o multiplicador final é `m + (0,25 − r) × m`. O NA guarda `p` em campos do **atacante** (+0x39e8 a +0x39f8; a primeira leitura dizia alvo), gravados pelo teste de crítico `1801ec3d0`. O 1.69 tem o teste (`408125c0`; a chance é o retorno de `40812400`, chamada em `408126af`), mas **não tem os campos**: precisa de uma tabela nossa por atacante, preenchida ali. No modo o NA calcula a chance sem a parte dada por efeitos, com mínimo de 0,01.

Conclusões:

- `a` faz o papel do coeficiente que a fórmula normal calcula com o ataque do jogador e a defesa do chefe. No 1.69 essa conta começa em 3,6 e para em 43,6: `a` = 0 deixaria o chefe imune.
- `b` faz o papel do coeficiente que a fórmula normal calcula com o ataque do chefe e uma defesa de referência. `c` faz o jogador perder a mesma **fração** da vida, tenha a vida que tiver.
- O nome "equilíbrio" para 0x13 vem do enum `Stats` do servidor 1.69 (posição 19) e do sorteio que ele alimenta. Os atributos 0x1c e 0x1d ficam fora do enum do 1.69 (vai até 24); pelo texto do jogo, são os que "não valem" no Ein Lacher.

### 2.3 Regras, contagem e reviver

| NA → 1.69 | O que muda | Percebe? | Gancho no 1.69 |
|---|---|---|---|
| `180af1df0` → `404feee0`; `180af2350` → `404ff680`; `180af38e0` → `404ff2a0`; `180af43b0` → `404ff3a0`; `180af3e80` → `404ff4a0` | recusa os efeitos cujo nome começa com `weapon_stim` ou `buff_powerup_comback` (tabela `1816d7888`), ao aplicar e ao trocar de setor | sim | **um só:** todas terminam em `404feee0` (thiscall, `ecx` = lista de efeitos, 4 argumentos, `ret 0x10`; argumento 1 = definição, nome por `408bcca0`; recusa = `eax` −1). Entrada: `sub esp,0x14; push ebp; mov ebp,[esp+0x1c]; push edi; mov edi,ecx`. Os dois efeitos existem no banco do 1.69 (`weapon_stim_lvl1` a `3` são itens de loja) |
| `18053b830` → `40681f90` | cada queda: "death" ao servidor e `practice_mode_set_death %d` ao cliente | sim | thiscall, `ret 4`; contador em `[[ecx+0x24]+0x48]`. O aviso só sai com `[40e3f100]+0x2c` ≠ 0 (treino): aceitar também o nosso modo |
| `18053bf10` → `40681dc0` | cada golpe recebido: `practice_mode_set_hit %d`; no 4º (`EqualQuest_Hit`) "hit"; no 4º (`EqualQuestRankCondition`) "rank" | sim | thiscall, `ecx` = registro; contador `[[esi+0x24]+0x50]` sobe em `40681dec`; mesma condição de treino. Só `40684e10` chama (tipo 3) |
| `18053a0f0` → `406820b0`; `18069bfc0` → `405334f0` | zera o contador de golpes e avisa o cliente | sim | mesma condição de treino |
| `18053c370` → `40684e10` | tipo 3 = "jogador levou um golpe" (dano ≥ 1); 1 = golpe dado, 2 = fim da luta, 5 = jogador caiu | – | nenhum. No NA, Fiona (`1806fb5c0`) e Kalok (`180712700`) testam o atacante antes; no 1.69 todos passam por `40554470`, que sempre registra |
| `180a7b290` → `404e0260` | tocha de reviver nasce, mas não agenda o pensamento `180a7abf0`: não revive | sim | desvio |
| `18063c2a0` (e as cópias em linha `180556fe0`, `18055e200`) → `4051bf80` | reviver por item não dá o bônus de 500, salvo item cujo nome começa com `cash_revive_equal_quest` | sim | o 1.69 só tem esta (cdecl, **3 argumentos**; chamada de `4034e885`, `4034eb59`, `4035e743`). A virtual +0x97c com 500,0 é `40532710`: pulada só durante `4051bf80`. O item não existe no banco do 1.69 |
| `18069e450` → `40560180`; `18069d210` → `40558340` | ao morrer e renascer, os contadores do registro de combate não são guardados nem devolvidos | não | guardar `40684970`, devolver `40684350` (bloco de 0x74 bytes em jogador + 0x360c) |
| `1806bb860` → `405573d0`; `1806bbc60` → `405540e0` | não guarda vida, vigor, armas, efeitos, transformação e contadores para o próximo setor (a segunda guarda com a vida cheia) | sim, se a fase tiver mais de um setor | sair na entrada |
| `18020bf00` → `407409d0` | responde "não", como no treino: Paladino e Cavaleiro das Trevas não se transformam (chamadores `4059a6e0`, `40599e20`, `40529c10`, `40866d60`) | sim | desvio |
| `180a210d0` → `406d6ae0` | sem mascote (`npc_pet`). **Correção:** a fogueira comum **não** é barrada no NA: `180633840` só consulta `180a210d0` para o kit do tipo 2, que não existe no 1.69 | sim | responder "não" em `406d6ae0`; nada em `405129e0` |
| `180b34aa0` → `4068f170` | não aplica o modo de combate que segura os portais (`set_combat_mode`, `trigger_sector_move`) | pouco | desvio |
| `1804fa890` → `40711990`; `1804fad20` | habilidade com `restriction { target equal_quest }` não se aplica | não | nenhum: só 4 habilidades a usam, todas do esquadrão suicida; nenhuma habilidade do laboratório tem `restriction` |
| `180557d80`, `180557f00`, `18055f630` | aviso do servidor vira `cc_eqaulquest_rank_notify %d` | sim | entrega (c). Não existe no 1.69: o aviso e a mensagem nasceram com o sistema; o Rust avisa o painel por 5.1 |

**Não existem no 1.69, e o modo não precisa deles:** `1807ab5d0` (companheiro `npc_mate`) e `18076de40` (habilidades de relacionamento). Evidência: os textos dessas classes não aparecem na `server.dll` do 1.69. Se um dia os dois sistemas forem portados, o bloqueio vai junto.

### 2.4 Chefes com desvio próprio

| NA → 1.69 | O que muda | Está nas 28 fases? |
|---|---|---|
| `1805783f0` → `403d7a90` (base de todos), `1809f4410` → `404cbf80` | ignora os eventos de animação que ligam o grupo de ataque (`AE_ENABLE_HITBOX_ATTACK_GROUP` e `AE_ENABLE_EXACT_HITBOX_ATTACK_GROUP`: 0x54/0x55 no NA, **0x4b/0x4c no 1.69**) enquanto o monstro anda ou corre. O campo é `m_IdealActivity` (+0x3b9c no NA, **+0xd34 no 1.69**), 7 = andar, 11 = correr: encostar no chefe em movimento não fere | possível: é a base |
| `180831920` → `40400380` (urso polar), `1808cf890` → `404573c0` e `1808cf8d0` → `40457470` (golem) | começam a luta direto, como no modo de jogo 4 | não (Temporadas 1 e 2) |
| `18085ac50` → `40415520` (Cromcruach), `180964b80` → `4048ef40` (Shakal), `180a15cf0` → `404d8860` (Yulkes) | desligam uma mecânica do chefe | não (Temporadas 1 e 2) |

O `CNPC_Ogre` do NA (Shakal) também lê o modo em mais um ponto, fora das 28 fases. `404cbf80` só repassa a `403d7a90`.

Conclusão: para as 28 fases só a base (`403d7a90`) importa; o desvio ficou no último passo dela, `4003e920`. Os demais ficam registrados para quando entrarem as fases antigas.

## 3. `engine.dll`: o fator

| Item | Fato |
|---|---|
| Mensagem | 12 bytes: `{float a, float b, int c}`. Leitor `1803617a0`; tratadores `180361e10`, `180361ea0`, `180370800` |
| Onde fica | objeto `Heroes001` (`181082250`): `a` em +0x1c0, `b` em +0x1c4, `c` em +0x1c8 |
| Leitura | 0x560 (`a`), 0x568 (`b`), 0x570 (`c`) |
| Depois de gravar | `cc_combat_record_reset` no cliente |
| Nome da mensagem | não recuperável: o registro só traz um GUID, e ele muda entre versões |
| 1.69 | a tabela do mesmo objeto (`42732fac`) tem só 160 posições (no NA os três números ficam nas 172 a 174); as últimas leem e gravam bytes e listas. **Não há lugar para o fator** |

### 3.1 O que o nosso servidor já manda

| Caminho | Cabe? |
|---|---|
| `GameStartGranted` (`src/protocol/mission.rs`) | não: todos os campos têm dono e o 1.69 não lê bit extra |
| Atributos do jogador (`JoinMember.stats`) | cabe, mas mistura fator com atributo e aparece em contas de outros sistemas |
| Dificuldade 999 (`current_combat_difficulty`) | já chega. Serve de conferência, não de chave: não traz os três números |
| `ClientCmdMessage {Command}` (categoria 406, tratador `422f27c0`) | **sim** |
| `ServerCmdMessage {Command, Reliable}` (categoria 568, tratador `422f2720`) | não para isto: vira comando do jogador para um mapa que ainda não carregou |

### 3.2 Proposta

1. Na `server.dll`, criar as convars `equal_quest_mod` (nome do NA) e `equal_quest_factor "a b c"` (nome nosso), com o leitor de 2.1. Modelo: a criação de `check_game_mode` em `40a166c0`, construtor `408bc4e0` (nome, padrão, marcas); com texto de ajuda, `408bc560`. **Marcas = 0**, e não 0x2000 (replicada) como nesse modelo.
2. O Rust manda `ClientCmdMessage` em resposta a `RegisterServer` (`register_server` em `src/infrastructure/minimum_mission.rs`), e **não** junto de `GameStartGranted`: `equal_quest_factor <a> <b> <c>` e `equal_quest_mod 1`. Em **toda** fase comum manda `equal_quest_mod 0`, para o modo não vazar para a partida seguinte. Também quando o anfitrião se registra de novo (`host_restarted`).
3. O registro de golpes e quedas já é zerado pelo `cc_combat_record_reset` da entrada.

**As três condições, lidas na `engine.dll` do 1.69:**

| Condição | Resposta | Evidência |
|---|---|---|
| `server.dll` já carregada | **sim** | carregada na partida do programa, logo depois da `client.dll` (`421cd8c0` → `421bc3e0` → `421ca130`), antes do menu e do login |
| A convar aceita a mudança | **sim, com marcas 0** | `ClientCmdMessage` (`422f27c0`) põe o texto na fila do console (`4201d0c0` → `4204c290`) sem filtro. A troca de convar (`42073410` → `420731f0`) só recusa por marca: 0x4000 (trapaça), 0x2000 (replicada, fora do anfitrião), 0x40 e 0x400000 (só fora de partida). Sem marca, nada barra |
| Ordem dos pacotes | **não garantida como estava** | a fila do console só roda no quadro seguinte (`4204ccc0`), mas `GameStartGranted` (`423efb90`) executa os seus comandos na hora (`4204ce50`), inclusive a troca de mapa. No mesmo quadro, o mapa começaria antes do modo. Por isso o passo 2 manda antes: entre `RegisterServer` e `GameStartGranted` o cliente ainda manda `StartGame` |

Cuidados:

- **Convar, não comando.** Um comando com a marca 4 (os da `server.dll`) digitado antes de o mapa existir é descartado em silêncio (`4204c9ad`–`4204ca8a`). Convar não passa por esse teste.
- A fila aceita 8.192 bytes no total e **descarta o excesso sem aviso**; cada linha, 1.024.
- Uma parte de `4204c290` e de `4204c4d0` está em código protegido e não foi lida; o teste abaixo cobre.

**Teste curto no cliente** (passo 3 da seção 7): a `server.dll` escreve no registro o valor das duas convars quando mudam e quando o mapa nasce. Entrar numa fase com o modo e, em seguida, numa fase comum. Esperado: ligado na mudança, ligado no mapa, desligado no mapa seguinte.

### 3.3 Valor provisório (escolha nossa)

| Número | Ponto de partida proposto |
|---|---|
| `a` | por fase, classe e arma: o coeficiente **inteiro** do dano, que vence a vida do chefe em 180 s (critério da 3.1). Só a parte inteira conta. Ponto de partida: o coeficiente da fórmula normal do 1.69 com o ataque de referência do nível 90/95 e a defesa do chefe (entre 3,6 e 43,6). Nunca 0 |
| `b` | por fase: resultado da fórmula normal do 1.69 com o ataque do chefe e uma defesa de referência de nível 90/95 |
| `c` | por fase: vida máxima de referência de um personagem 90/95 bem equipado |

**Valores aceitos pela `server.dll`:** `a` ≥ 1, `b` > 0 e `c` ≥ 0 (0 desliga a escala de vida), separados por espaço, sem notação exponencial. Se um faltar ou não servir, o dano fica o normal do 1.69, as regras do modo continuam e sai uma linha no registro.

Tabela no Rust com chave (fase, classe, arma), editável no painel. As estrelas de `EqualQuestDifficulty` (1 a 5 por fase, classe e arma) existem e podem servir de conferência, não de fonte.

## 4. `client.dll`: os painéis

### 4.1 Quem abre

Fato: um **menu**, não NPC nem item. O botão `OnEqualQuest` do `SailingMenuDialog` (`1809f3bc0`) escolhe o conjunto de fases 4000 (`SelectQuestSet`, `180d3d620` → `3827b710`) e abre `EqualQuestDialog_List` ao lado da criação do barco (`180cf23e0` → `38278400`). `UIOpenCondition` libera no nível 90. O menu está detalhado em 4.4.

Segundo caminho do NA: `cc_quest_ui` (`180cdb0f0`) abre `EqualQuestDialog_List` no lugar da lista de fases quando o conjunto atual é 4000 ou o modo está ligado. O 1.69 já tem o comando `cc_quest_ui`.

`do_equalquest` e os comandos `equal_quest_*` são ferramentas de GM, fora do caminho do jogador.

### 4.2 Os quatro painéis

Todos são Scaleform em ActionScript 2 (exportador 4.01, o mesmo de filmes do NA que já rodam no laboratório).

| Painel (tamanho) | Classe NA | Cliente → filme | Filme → cliente | Dados |
|---|---|---|---|---|
| `EqualQuestDialog_List` (360×538) | `1812b56e0`, preenche `1812b7cb0` | `SetDisplayName`, `ClearEqualQuestList`, `AddEqualQuestList(nível, fase, nome, disponível, medalha, vencida sem poção, ainda dá prêmio, posição caiu, estrelas)`, `RefreshScrollPane`, `InitShipLaunchState`, `MarkQuestRankDownIcon` | `OnShow`, `OnHide`, `ShowCreateSingle(fase)`, `ShowQuestDetail(fase)`, `ResetFilter` | lista do dia, medalhas, contador da fase, passes, `EqualQuestDifficulty`. "Disponível" = é do dia **e** (tem `ticket_equalquest` ou jogou menos que `EqualQuest_PlayCountLimit`); "ainda dá prêmio" = jogadas de hoje abaixo do limite da fase, ou sem limite |
| `EqualQuestDialog_Achievement` (542×538) | `1812b5350`, `1812b6ef0` | `SetMedalAchievement` (ouro, prata, bronze e totais), `SetStatGauge(tipo, atual, máximo)`, `SetAchieveMission_Gold`, `InitTotalRankState` | `OnShow`, `ShowAchievementDialog`, `ShowRankingDialog` | medalhas, progresso dos títulos |
| `EqualQuestDialog_LevelRank` (310×350) | `1812b54c0`, `1812b8730` | `SetCharacterInfo`, `SetMyRecord(tempo, nota)`, `SetDisplayWeaponType`, `AddLevelRankList(posição, nome, tempo, nota)`, limpar, bloquear, liberar | `OnShow`, `ShowRankByWeaponType` | classificação da fase |
| `EqualQuestTotalRankDialog` (450×710) | `1808f9f30`, `1808f9a80` | `SetMyCharacterInfo`, listas de categoria, histórico e tempo real | `OnShow`, `QeuryHistoryRank`, `QeuryRealtimeRank`, `QeuryRankByName`, `ShowInventory`, `ShowMessageBoxNotFound` | classificação total |

Avisos: `cc_eqaulquest_rank_notify` (`180488ab0`) mostra o tempo da vitória e a condição do recorde. Textos de medalha e prêmio: `GameUI_Heroes_EqualQuest_Medal_1..3` e `_ItemReward_0..3`, `_999`.

### 4.3 O que o 1.69 já tem e o que portar

| Peça | Situação no 1.69 |
|---|---|
| Gerente de filmes (`385f7ef0`: chamar função, mostrar, saber se está aberto) | tem; já usado em `client-native/src/habitant.cpp` e `rupacitus.cpp` |
| Registro de tratador por nome (`3858b630`, inserção `38588ff0`) | tem; precedente em `scripts/client/patch_class_routing.py` |
| Contadores `practice_mode_set_hit`, `_death`, `_ui` | tem: o placar de golpes e quedas não precisa de peça nova |
| Criação do barco e partida | tem; a partida solo usa esse caminho |
| Item com ícone, títulos | tem |
| `HeroesQuestFacade` (`180fb4a10` → `382e2d90`) | tem, sem as partes do Ein Lacher (+0x18 lista do dia, +0x28 medalhas, +0x38 títulos) |

Proposta: uma classe nossa por painel, que guarda as linhas recebidas e chama o filme do NA. A entrega (a) porta só `EqualQuestDialog_List`; (b) o `_Achievement`; (c) os dois de classificação. Em (a), os botões que levam a painéis ainda não portados precisam ficar desligados; confirmar no filme se há estado para isso.

### 4.4 `SailingMenuDialog`

Fato: é o menu "Partir" da interface da cidade ("sem precisar correr até o cais"), aberto pelo comando `cc_sailingmenu_ui` (`1809f54e0`). Quem o dispara são os filmes da barra e do menu inicial (`BottomPanel_V2`, `StartMenuPanel_V2`, `TopPanel_V2_QuickSlot`, `QuestRelayDialog_Open`/`_Close`, `MagmellBattleStartDialog`) e o atalho de interface `1806e6ec0`.

**No porto, os dois jogos fazem o mesmo.** O gatilho do mapa da cidade manda `recommend_ship <n>` ao encostar e `recommend_ship_finish` ao sair:

| Jogo | Caminho | Abre |
|---|---|---|
| NA | `180c60a60` → `180c5f390` → `180c5a750` | `SailingMapDialog` |
| 1.69 | `38274570` → `38274350` → `38275ba0` | `QuestDistrictSelection` |

Conclusão: portar o menu não mexe no quadro do porto.

| Peça | Fato |
|---|---|
| Arquivos | `SailingMenuDialog.gfx` (81.317 bytes, 920×596, ActionScript 2) e `SailingMenuDialog_I16.dds` (1.048.704 bytes); usa a `gfxfontlib` |
| Tratadores | clique `1809f3bc0`, exibição `1809f4a60`, condição para abrir `1809f3810` |
| Condição para abrir | sem espera de PvP, conversa com NPC, cena, outra atividade da cidade ou tela independente; senão, o texto `GameUI_Heroes_SailingMenuDailog_Open_Fail` |
| Ao abrir | fecha os outros painéis de partida (`SailingMapDialog`, `EqualQuestDialog_List`, `RewardManagementDialog`, `QuickQuestDialog` e os de PvP e de raide) |
| Cliente → filme | `SetButtonState(botão, ligado)`, `SetBetaOperation(botão, ligado)`, `UpdateBonusRewardIcon(sim/não)` |
| Filme → cliente | `OnShow`, `OnClick.<comando>` (e se esconde), `OnMenuOpenFailMessage.<comando>`, fechar |

**Esconder ou desligar, como o NA faz:**

- *Esconder:* o próprio filme pergunta `BaseUI.feature_isEnable(<feature>)` e, se não houver, some com o botão e fecha o espaço.
- *Desligar:* `SetButtonState(botão, falso)` deixa o botão apagado; o clique só mostra o texto de recusa. O NA liga quando o jogador tem alguma fase do conjunto e o nível mínimo dela (`180fb5ed0`).

| Botão | Abre no NA | Feature que esconde | No 1.69 |
|---|---|---|---|
| `Menu_Quest` (`OnQuest`) | `recommend_ship 1` | – | **funciona**: `QuestDistrictSelection` |
| `Menu_EqualQuest` (`OnEqualQuest`) | conjunto 4000 e `EqualQuestDialog_List` | – | **é o que portamos** |
| `Menu_Fish` | `recommend_ship 0`, conjunto 1000 | – | **tem destino**: 4 fases |
| `Menu_DS` (Exército Real) | `recommend_ship 1`, conjunto 2000 | – | **tem destino parcial**: 5 fases do conjunto 2000 |
| `Menu_StruggleTower` | conjunto 5000 | – | apagado: sem fases |
| `Menu_SuicideSquad` | `select_squad_quest_set` (9000 a 9002) | – | apagado: sem fases |
| `Menu_Minigame` | conjunto 6000 | – | apagado: sem fases |
| `Menu_TrainingGround` | conjunto 5020 | – | apagado: sem fases |
| `Menu_FarmingDungeon` | conjunto 10000 | `S4EP1` | some: feature ausente |
| `Menu_MirageTower` | conjunto 5010 | `MirageTower` | some |
| `Menu_WeeklyRaid` | `select_weekly_raid_quest_set` (9900) | `WeeklyRaid` | some |
| `Menu_ChainingQuest` | `ChainingQuestDialog` | `ChainingQuestSystem` | some |
| `Menu_ShadowRaid` | conjunto 11000 | `ShadowRaid` | some |

A `client.dll` do NA ainda trata cliques de Fruta, PvP e Competição, mas esta versão do filme não tem botão para eles. Nível em `UIOpenCondition`: Ein Lacher 90; `MirageTower` e `FarmingDungeon` 100.

**Portado em 24/12:** os dois arquivos, o comando, os tratadores e o botão que abre, no menu inicial e na barra (seção 5.2).

## 5. Mensagens de rede

Os nomes não estão nos arquivos: só o GUID, os campos lidos e quem trata.

| Direção | GUID | Trata / envia | Campos | Entrega |
|---|---|---|---|---|
| S→C medalhas | `6bbc5cd3-776e-3776-a19d-86d774dc0dfb` | `180fa35e0` | lista de {int EqualQuestID, int medalha (3 = ouro), byte "vencida sem poção" (`isNoPotionClear`)}; cada elemento é um objeto anulável, com um byte de presença na frente | a |
| S→C lista do dia | `078e7ee3-914f-3f88-8cd6-8a8186e72cdf` | `180fa4880` | dicionário int fase → objeto anulável (byte de presença) de **dois bytes sim/não** (leitor `180fa5880`). O segundo = "é do dia"; o primeiro não tem leitor achado no painel | a |
| S→C títulos | `e3844a8c-d77b-34c6-bd7a-9cc3153e66e4` | `180fa4500` | lista de {int id, int, int} | b |
| S→C fases com posição perdida | `99ab3c76-b8b3-3127-a28c-111bc68d1091` | `180fa41e0` | int classe, string arma, conjunto de fases | c |
| S→C classificação da fase | `40c7404d-ecef-3a92-8438-7949d3967d3a` | `180fa3b50` | int fase, int classe, string arma, lista de linhas, linha própria | c |
| S→C total, histórico | `ab757ab9-5db5-32d2-8788-d7096caf8bed` | `180fa3d40` | lista de linhas, lista de {string classe, int, int} | c |
| S→C total, tempo real | `8cdbb305-d307-306b-8fab-0140a06d499e` | `180fa4330` | int página, int total de linhas (corrigido, ver 5.4), lista de linhas | c |
| S→C erro | `014e0aba-6377-3e0c-a41e-ce735f978b03` | `180fa3f20` | string (chave do texto) | c |
| S→C não identificada | `fa29de15-acb6-3d32-a3c5-766ef08d7de8` | `180fa4900` | lista de strings; pode não ser do Ein Lacher | – |
| C→S classificação da fase | `25177b49-9e5e-3dfc-9289-c9257f878725` | `180483680` | int fase, int classe, string arma, int quantidade (15) | c |
| C→S posições perdidas | `9eb0074b-86e4-3d51-9e9b-0ec95649b00b` | `1804865d0` | int classe, string arma | c |
| C→S total | `91642a56-f91e-30eb-8e29-81738ed29697` | `180483810` | int classe, string arma, int página, int tamanho | c |
| C→S busca por nome | `2481c637-2687-3403-aa1b-4eca2d961d9c` | `1804867c0` | int classe, string arma, string nome, int tamanho | c |
| Batalha → servidor | `deb30835-3b79-3a2d-a09b-9b0f886a4a7b` | `18053b830`, `18053bf10` | string "death", "hit" ou "rank" | a (dispensável, ver 5.1) |

Linha de classificação: {int, int categoria, string, int posição, int, int nota, string nome, int tempo}.

### 5.1 Transporte proposto

Fato: o protocolo do 1.69 aceita mensagem **sem número de categoria**: categoria 0 e o GUID na frente do corpo. Vale nos dois sentidos, então as mensagens do NA cabem com os GUIDs e campos da tabela acima.

| Peça | Onde |
|---|---|
| Rede vista pela `client.dll` | `CreateInterface("EndPointNetwork")` da `engine.dll`; exemplo pronto em `3852ef40` |
| Enviar | virtual +0x44 com o pacote. Montagem: `381e6e80` (aloca; categoria 0 reserva mais 16 bytes), `381e4f70` (grava o GUID), byte 1 (objeto presente), campos: `381e6c70` texto, `3895ac7c` inteiro na ordem da rede |
| Receber | virtual +0x4c, depois `3895dacf` (GUID, tratador). Exemplo em `383aa130`. A `engine.dll` procura pelo GUID quando a categoria é 0 (`4247023f`) |
| Rust | `matches` (`src/infrastructure/lab_frontend.rs`) já compara categoria 0 pelo GUID; `registered_category` (`channel_server.rs`) só conhece as classes do 1.69 e devolve vazio para GUID novo. Falta o formato e o tratador de cada mensagem |

| Sentido | Como | Por quê |
|---|---|---|
| Servidor → painel | mensagens do NA (medalhas e lista do dia na (a)), categoria 0 | sem o limite de 8 KB da fila do console e sem texto passando por comando. Mandar só **depois** do login e a quem anunciou que tem o tratador (13.5): GUID desconhecido lança exceção na `engine.dll` (`42470397`–`424703d4`) |
| Batalha → servidor | nada novo: `CombatRecord` já traz `death` e `hit_take`. Para as quedas, somar também os `PlayerKilled`, porque no modo os contadores não sobrevivem ao renascer (2.3) | `src/protocol/mission.rs` |
| Painel → servidor na (a) | não é preciso: a lista vai no login, depois de cada fase e na troca do dia; a partida usa a criação de barco | – |
| Painel → servidor na (c) | as quatro consultas do NA (`25177b49…`, `9eb0074b…`, `91642a56…`, `2481c637…`), categoria 0 | recurso do NA portado como é |

Mensagem que o 1.69 já tem e mais se aproxima, se for preciso: `QueryRankInfoMessage` (categoria 387, `9a9b066c-03e8-3ebf-a2ab-e171a2b6665d`, campos texto `rank_id` e inteiro `period_type`; montada em `383a1470`, enviada por `383a2fa0`; no Rust, `Message::QueryRank` em `src/protocol/rank.rs`). Não serve bem: não leva classe, arma e página, e teria de dividir o tratador com a classificação comum.

`ClientCmdMessage` (categoria 406) tem número em `src/protocol/server_profile.rs`, mas o Rust ainda não a codifica. Fica só para as duas convars de 3.2.

### 5.2 Formato combinado das três mensagens da (a)

Escreve: `src/protocol/equal_quest.rs`. Lê: `client-native/src/equal_quest.cpp`. Os testes dos dois lados usam os mesmos formatos de bytes.

| Parte | Bytes |
|---|---|
| Envelope | cabeçalho de 8 bytes, categoria 0, tamanho |
| GUID | 16 bytes na ordem do texto: `6b bc 5c d3 77 6e 37 76 a1 9d…` e `07 8e 7e e3 91 4f 3f 88 8c d6…`. Na memória do cliente os três primeiros campos ficam invertidos |
| Objeto | `01` = presente |
| Contagem | linhas + 1; lista vazia = `01`. Acima de 127 usa mais de um byte, no formato do UTF-8 |
| Linha de medalha | `01`, int fase, int medalha (1 bronze, 2 prata, 3 ouro), byte sem poção |
| Linha do dia | int fase, `01`, byte sem uso conhecido (vai 0), byte "é do dia" |

Inteiros de 4 bytes, o mais significativo primeiro. Exemplo de medalhas {28, ouro, sem poção}: GUID `01 02 01 0000001c 00000003 01`. Exemplo do dia {28, sim}: GUID `01 02 0000001c 01 00 01`.

- As duas listas vão sempre inteiras: cada uma substitui a anterior, vazia inclusive. No NA as medalhas só acumulam; aqui isso deixaria na tela as do personagem anterior.
- A ordem entre as duas não importa: qualquer uma redesenha o painel aberto.
- Mensagem cortada, malformada ou com mais de 255 linhas é ignorada e nada muda.
- Os três GUIDs são registrados no construtor `383aaae0`, junto dos outros do personagem.
- **Aviso de prêmio**, `9dc0a58f-17d8-3585-bd53-4bbe0e2db29f` (tratador `180fa39d0`, mostrado por `180fae710`), no mesmo nível anunciado das outras duas (13.5). Corpo: byte 1 (objeto presente), i32 com o tipo e um dicionário item → quantidade: contagem (n + 1) e, em cada par, texto (tamanho + 1 e UTF-8) e i32. Exemplo, tipo 0 e `{"a_b": 260}`: `01 | 00 00 00 00 | 02 | 04 61 5f 62 | 00 00 01 04`. O nosso leitor aceita até 16 itens e nomes de até 127 bytes; o que não couber ou não estiver inteiro não mostra nada.
  - Tipo 0 (batalha concluída): o mesmo aviso de um item entregue por NPC, com linha no chat, som e figura do item (`383c7260` do 1.69). O texto `_ItemReward_0` existe no NA, mas este caminho não o usa.
  - Outro tipo (1 a 3 e 999): uma linha no chat com `GameUI_Heroes_EqualQuest_ItemReward_<tipo>`, o item e a quantidade.
  - Quem a envia não envia também a linha por mensagem de sistema, ou o aviso sai duas vezes. Diferença: no NA o nome do item na linha é também um atalho para a sua dica; no 1.69 nenhuma linha do chat montada assim o usa.
- **Botão de partida** (`cc_sailingmenu_ui`): é um botão novo do NA, no menu inicial e na barra; os existentes não mudaram. Os filmes do 1.69 o recebem por `gfx_patch.with_sailing_menu_button` e `with_sailing_bar_button`, só quando o conteúdo `ein-lacher` traz `scaleform/sailingmenu_button.dds`; sem ele, os dois filmes ficam os do 1.69. O botão da sede da guilda passa para a última posição do menu, porque o fundo do 1.69 tem 8 linhas e o do NA 9. A marca de prêmio de bônus sobre o botão não aparece: depende de outro sistema do NA.
- **Variável `1822eb110`** do NA: é `town_interaction_camera_move` (padrão 0), que impede o menu durante a câmera da interação na cidade. Esse sistema não existe no 1.69 (nenhuma das três DLLs tem o nome), então a condição seria sempre falsa e não foi portada. Se a interação na cidade for portada, a condição entra em `sailing_menu_ui`.

### 5.3 Formato da mensagem da (b): progresso dos títulos

GUID `e3844a8c-d77b-34c6-bd7a-9cc3153e66e4`, servidor → cliente. É a única mensagem da (b): o cliente não pede, só recebe. Corrige a linha "títulos" da tabela 5, que tinha três campos. Tratador do NA `180fa4500`, leitor `180f964e0`, linhas `180fa5500`.

Envelope, objeto e contagem como em 5.2 (`01`, depois linhas + 1). Cada linha tem 18 bytes:

| Campo | Bytes | Conteúdo |
|---|---|---|
| presença | 1 | `01` |
| título | i32 | `EqualQuestTitleReward.TitleID` |
| progresso | i32 | fases, ou pontos nas linhas de pontuação. Pode passar da meta: o cliente corta |
| meta | i32 | `MatchValue`, a meta cheia, **sempre** |
| meta da conta | i32 | `AccountBonusMatchValue`; 0 se a tabela não tem |
| bônus da conta | byte | 1 se outro personagem da conta já tem o título **e** a meta da conta não é 0: o `180fb3270` compara com ela sem olhar se é 0 |

Exemplo, título 420726, 30 de 50, meta da conta 25, com bônus: GUID `01 02 | 01 | 00066b76 | 0000001e | 00000032 | 00000019 | 01`.

**O que o servidor calcula.** O título está cumprido se progresso ≥ meta, ou se o bônus está ligado e progresso ≥ meta da conta (`180fb3270`). O nosso `TitleProgress.goal` já vem com a meta trocada pela da conta: para a mensagem são precisas as duas metas e o sinal, separados. A regra de contagem é a que já está em `title_progress`.

**Quais títulos.** Só os que o conteúdo tem em `TitleInfo`: hoje 39 dos 160 (12 de ouro, 15 de prata, 12 de bronze). O NA conta no total todo título recebido, então mandar os outros 121 mostraria metas que as 28 fases não alcançam e linhas sem nome. Título que o cliente não conhece é ignorado.

**Quando mandar.** Sempre a lista inteira, que substitui a anterior (no NA só acumula; o motivo é o de 5.2): na entrada do personagem e depois de cada fase vencida e na troca do dia, nesta ordem: dia, medalhas, títulos. Só para quem anunciou o nível 2 ou mais (13.5), porque a `client.dll` da (a) lança exceção neste GUID. Sem ela o painel abre vazio.

**O que fica na DLL.** Grupo e grau de cada título (`EqualQuestTitleReward.ID` e `Grade`), porque a mensagem não os traz e a `engine.dll` do 1.69 não lê essa tabela. Nome, textos e atributos vêm de `TitleInfo` e `TitleStatInfo`, que o 1.69 já lê.

**Contas do cliente** (`180fad5d0`, `180fb3270`, `1812b6ef0`):

- Medalhas: por grau, títulos cumpridos e títulos recebidos com meta > 0. `SetMedalAchievement(ouro, prata, bronze, total ouro, total prata, total bronze)`.
- Atributos: por grupo, "máximo" = os do maior grau que tem atributos; "atual" = os do maior grau cumprido, ou não cumprido mas já ganho pelo personagem. Os graus não se somam. `SetStatGauge(tipo, atual, máximo)`, tipos: 0 STR, 1 DEX, 2 INT, 3 WILL, 4 HP, 5 ATK, 6 MATK, 7 ATK_Speed, 8 Balance, 9 Critical.
- `SetAchieveMission_Gold(4)`: valor da convar `EqualQuest_Hit`; o filme mostra um a menos.

**Quem abre.** Não há botão na lista: o `OnShow` da lista (`1812b56e0`) e o seu preenchimento (`1812b7cb0`) mostram o painel, e o `OnHide` da lista o esconde. No painel, "Achievement" abre o `AchievementDialog` (a relação dos títulos, alimentada pela mesma mensagem: `180fb96c0`, `180fad940`) e "Ranking" abre `EqualQuestTotalRankDialog`, da (c). `InitTotalRankState(false)` deixa esse botão apagado; o estado apagado é do próprio filme.

**Como ficou na DLL** (`client-native/src/equal_quest_achievement.cpp`; tabela dos títulos em `include/equal_quest_data.h`; leitor comum das mensagens em `include/message169.h`):

- Os dois painéis do NA: `EqualQuestDialog_Achievement`, aberto e fechado pela lista, e `AchievementDialog`, com as duas ordenações do filme. O filme deste vem do NA. O 1.69 tem um solto de mesmo nome, que nenhuma `client.dll` dele cita e nenhum filme lido por ele abre; o do NA entra no lugar do solto, nunca em pacote, e só quando a `client.dll` da cópia já o usa (`apply_titles_film`, em `scripts/client/apply_lab_content_additions.py`; o original fica ao lado, em `.pre-ein-lacher.bak`).
- `PreviewDescription` não é lido pelo 1.69: o texto é procurado pela chave `HEROES_TITLE_PREVIEW_` + o resto do nome do título, regra que vale para os 160.
- "Já ganho pelo personagem" (virtual 62 do gerente do NA) lê a lista de títulos do 1.69, a mesma da janela de títulos (`385e82f0`), com estado 2.
- Diferenças do NA: a lista substitui a anterior em vez de acumular; até 255 linhas, e mensagem cortada não muda nada; o grupo sem nenhum título recebido não aparece (no NA seria uma linha vazia); os atributos sem título voltam a zero, para não ficar o do personagem anterior.
- O botão "View battle" de cada título envia `QuestList.<grupo>`, que o NA também não trata: não faz nada nos dois.
- Os painéis ficam lado a lado pela forma que o 1.69 usa em `QuestList` e `MyQuestDetailDialog` (`friend` e `align` em `UIElements.xml`, lidos pelo `BaseUI.swf`).

### 5.4 Mensagens da (c), só leitura

Lidas para o servidor ser desenhado uma vez; conferidas e corrigidas em 2026-12-24, ao portar as janelas (seção 13). Mesmo envelope. `texto` = tamanho + 1 e UTF-8; `lista` = contagem + 1.

**Linha de classificação** (`180fa5300`), objeto com byte de presença: i32 sem leitor achado, i32 **classe**, texto **arma** (o histórico descarta a linha cuja arma não é a da aba, `180485b20`), i32 posição, i32 posição anterior (0 ou menos aparece como "novo"), i32 nota (inteira, o filme a mostra como chega), texto nome, i32 tempo em centésimos de segundo. Os filmes usam a posição como chave: duas linhas da mesma lista não podem ter a mesma.

**Linha própria** (`180fa5c70`; em lista, `180fa5180`), objeto com byte de presença: i32, texto arma, i32 posição, i32 nota, i32 tempo.

| Mensagem | Corpo depois do `01` |
|---|---|
| S→C fase, `40c7404d…` (`180f95d80`, tratador `180fa3b50`) | i32 fase, i32 classe, texto arma, i32 lido e sem uso no tratador, lista de linhas de classificação, linha própria |
| S→C total histórico, `ab757ab9…` (`180f95f80`, `180fa3d40`) | lista de linhas de classificação, lista de linhas próprias (uma por arma) |
| S→C total em tempo real, `8cdbb305…` (`180f96360`, `180fa4330`) | i32 página (a primeira é 1), i32 **total de linhas** da classificação, não de páginas: o filme divide por 7 (`ArrangeRealtimeRankItem` → `initPage`), lista de linhas de classificação |
| S→C posição perdida, `99ab3c76…` (`180f96160`, `180fa41e0`) | i32 classe, texto arma, dicionário i32 fase → i32; valor negativo = perdeu posição (`180485210`) |
| S→C erro, `014e0aba…` (`180fa3f20`) | texto: fim da chave `GameUI_Heroes_EqaulQuestRank_<texto>`; existem `NotExistsName`, `NotExistsRank`, `QueryFailed` e `QueryHistoryFailed` |
| C→S fase, `25177b49…` (`180483680`) | i32 fase, i32 classe, texto arma, i32 quantidade (15) |
| C→S posição perdida, `9eb0074b…` (`1804865d0`) | i32 classe, texto arma |
| C→S total, `91642a56…` (`180483810`) | i32 classe, texto arma, i32 página (a primeira é 1), i32 linhas por página |
| C→S por nome, `2481c637…` (`1804867c0`) | i32 classe, texto arma, texto nome, i32 linhas por página |

- `EqualQuestDialog_LevelRank` (`1812b54c0`, `1812b8730`): pede ao abrir e ao trocar a arma; guarda a resposta por `EqualQuest_CacheInterval` segundos (padrão 10). `AddLevelRankList(posição, nome, tempo, nota)` e `SetMyRecord(tempo, nota)` com a linha própria.
- `EqualQuestTotalRankDialog` (`1808f9f30`): `QeuryHistoryRank`, `QeuryRealtimeRank` e `QeuryRankByName`. O histórico não tem pedido: o servidor o manda sozinho, e ao chegar ele apaga as respostas guardadas de fase e de posição perdida (`180485320`). Quem bloqueia a lista é o filme, ao trocar de aba ou de categoria; a troca de página e a busca não bloqueiam. Só a resposta ou o erro libera, então **todo pedido tem de ser respondido**, mesmo vazio.
- "Arma" é o nome do tipo de arma na `client.dll` (`180485c90` monta a tabela a partir do gerenciador de conteúdo, virtual 59, texto em +0xf0, mais o índice 1 ou 2 da arma na classe). O índice sai de `EquipItemInfo.CostumeType` (`18026bdf0`: 10000–19999 é a primeira, 20000–29999 a segunda). Os nomes são os de `EquipItemInfo.EquipClass`, os mesmos de `WEAPONS` em `scripts/content/export_equal_quest.py` (`LONGSWORD`, `HAMMER`…).

## 6. Dados

### 6.1 Tabelas

"Cliente lê" = a `engine.dll` do NA tem a consulta SQL.

| Tabela | Linhas | Colunas | Cliente lê |
|---|---|---|---|
| `EqualQuestInfo` | 126 | EqualQuestID, Group, QuestID, Probability, Feature, IsRaid | sim (menos Probability) |
| `EqualQuestGroupInfo` | 4 | GroupName, GroupType | sim |
| `EqualQuestDifficulty` | 3.700 | EqualQuestID (nome da fase), ClassRestriction, IsFirstWeapon, IsSecondWeapon, Difficulty | sim |
| `EqualQuestTitleReward` | 160 | ID, TitleID, GoalCondition, MatchType, MatchValue, AccountBonusMatchValue, Grade, IsScoreCondition | sim (ID, TitleID, GoalCondition, MatchType, Grade) |
| `EqualQuestItemReward` | 6 | RewardType, ItemClass, ItemCount, Feature | sim |
| `EqualQuestSettingClient` | 126 | EqualQuestID, TitleCheckID (lista com `;`) | sim |
| `SimulationEqualQuestTitleInfo` | 7 | TitleID, Order, Text, Feature | sim (simulador de item, fora do escopo) |

O 1.69 só tem versões antigas e vazias de três tabelas. Proposta: o painel (a) recebe do servidor tudo que é por jogador e lê `EqualQuestInfo` e `EqualQuestDifficulty` de um arquivo gerado do banco do NA, porque a `engine.dll` do 1.69 não tem essas consultas.

### 6.2 Regras que já vêm como dado

| Regra | Onde está no NA |
|---|---|
| Sem desgaste | `QuestInfo.DurabilityRatio` = 0 nas 28 |
| Sem Evil Core | `QuestDifficultyInfo.EvilCoreCount` = 0 nas 28 |
| Limite por fase | `EqualQuest_PlayCountLimit` = 10 em EN-US. `180574090` e `1812b7cb0`: fase do dia com menos de 10 partidas sai de graça; senão gasta `ticket_equalquest` |
| Tamanho da lista do dia | texto: 10 sorteadas, troca às 7h UTC. `EqualQuestCount` = 0 em EN-US e 10 em JA-JP; o nome não aparece em nenhuma DLL do cliente do NA, só o servidor da Nexon a lia, então o sentido do 0 **não é recuperável**. Usar 10, que é o que o texto diz. `MaxPlayCount` = 1 em 3 das 28, vazio nas outras |
| Chance no sorteio | `Probability`: 101 fases com 1 e 25 com 0. **As 28 têm 1** |
| Medalhas | `EqualQuest_OverDeathCount` 4, `EqualQuestRankCondition` 4, pontos 1/2/3; ganhar a maior dá também as menores |
| Selos | tipos 0 a 3 de `EqualQuestItemReward`; o tipo 0 usa `equalquest_stamp_limit>equalquest_stamp` |

### 6.3 Achado fora da medição 3.1

O NA apresenta o sistema por uma história, `ADD_EqualQuest` (Marrec, depois Tieve, depois voltar com um `equalquest_stamp`), e tem três linhas `EqualQuest_gold`, `_silver` e `_bronze`. Os selos se gastam na loja `MINISHOP_EQUALQUEST_Shop` (23 linhas; o passe custa 10 selos). Sem a loja, os selos não têm uso.

## 7. Passos de código da entrega (a)

| Ordem | Passo | Onde | Depende de |
|---|---|---|---|
| 1 (escrito, seção 10) | Codificar `ClientCmdMessage` e as duas mensagens da (a) de categoria 0 no Rust, com teste de formato | `src/protocol` | – |
| 2 (escrito, seção 11) | Convars `equal_quest_mod` e `equal_quest_factor` + leitor na `server.dll` | nativo servidor | – |
| 3 (escrito, falta o teste no cliente) | Mandar modo e fator em resposta a `RegisterServer`; `0` nas fases comuns. **Parada para teste no cliente** (roteiro em 3.2) | Rust | 1, 2 |
| 4 | ~~Localizar no 1.69 os pontos "sem par"~~ feito: endereços em 2.2 e 2.3 | leitura | – |
| 5 (escrito, seção 11) | Fórmula de dano: `408a7740`, `408a8940`, `408a83b0`, com a tabela de chance por atacante (`40812400`); ataque base (`4081f260`); depois vida do monstro (`408522e0`) e cura (três lugares) | nativo servidor | 2 |
| 6 (escrito, falta ver no jogo) | Contadores de golpe e queda no placar de treino: `40681dc0`, `40681f90`, `406820b0` | nativo servidor | 2 |
| 7 (escrito, seção 11) | Regras: estimulantes, tocha, reviver, transformação, mascote, portais, estado entre setores, eventos 0x4b/0x4c | nativo servidor | 2 |
| 8 | Dados das 28 fases: `QuestInfo`, dificuldade 999, objetivos, setores, textos, itens, limites de arma secundária e atalho | conteúdo | fases normais do EP8 e EP9 |
| 9 (escrito, valores provisórios) | Tabela provisória `a`, `b`, `c` e edição no painel | Rust, painel | 3, 5 |
| 10 (escrito) | Persistência: medalhas por personagem e fase, jogadas do dia, lista do dia, primeira medalha de cada tipo | migração PostgreSQL, Rust | – |
| 11 (escrito) | Regra de partida: fase já vencida, lista do dia, limite, passe; sem volta para quem sai | Rust | 8, 10 |
| 12 (escrito) | Fim da fase: medalha por `death` e `hit_take`, selos, pontos e títulos | Rust | 6, 10 |
| 13 | Painel `EqualQuestDialog_List`: classe nossa, filme do NA, tratadores das duas mensagens | nativo cliente | 1, 10 |
| 14 | **Feito (24/12), sem teste no jogo.** `SailingMenuDialog`: dois arquivos, comando `cc_sailingmenu_ui`, três tratadores, estado dos botões e o botão de abrir na barra (4.4); `cc_quest_ui` no conjunto 4000 | nativo cliente, conteúdo | 13 |
| 15 | História `ADD_EqualQuest` e loja dos selos | conteúdo | 12 |
| 16 | Roteiro do cliente e calibração dos três números | documentação, jogo | todos |

Os passos 1 a 3 vêm primeiro porque provam o transporte: se falharem, o plano B é estender a `engine.dll`, mais caro. O 5 é o maior risco: são trechos no meio de funções longas, e fora do modo o resultado tem de ser idêntico ao de hoje.

## 8. Perguntas para o operador

**Encaminhamento (24/12, sessão de execução):** 1 a 3 seguem o NA, pela regra do operador de 23/12 (recurso do NA que falta é implementado, não contornado): os dois limites; o `SailingMenuDialog` portado, não uma região a mais no quadro; história e loja na entrega (a). A 4 fica provisória, para o operador confirmar depois de jogar.

1. **Limite diário.** O texto do NA fala em 10 fases sorteadas por dia; o código deixa cada uma sair até 10 vezes. Seguimos os dois (recomendado, é o que o NA faz) ou 10 partidas no total, como estava na 3.1?
2. **Entrada no porto.** O 1.69 não tem o menu do NA com o botão. Recomendado agora: o Ein Lacher como mais uma região do quadro do barco. A alternativa é portar o `SailingMenuDialog` inteiro, mais fiel e bem maior.
3. **História e loja dos selos** entram na entrega (a)? Recomendado: sim.
4. **Os três números**: aceita o ponto de partida de 3.3 até a calibração no jogo? A pergunta sobre o fator já estava aberta; agora são três valores.

## 9. O que continua sem resposta

| Ponto | Por quê | O que decide |
|---|---|---|
| Como a Nexon calculava `a`, `b` e `c` | só no servidor dela | calibração no jogo (3.3) |
| Sentido de `EqualQuestCount` = 0 | idem | nada; seguimos o texto (10) |
| Primeiro byte da lista do dia | nenhum leitor achado no painel da lista | mandar 0 e observar; reler ao portar os painéis de (b) e (c) |
| Nome das mensagens do NA | o arquivo só traz o GUID | não é necessário |
| Convars chegam ligadas ao mapa | parte da `engine.dll` está em código protegido | teste curto de 3.2 |
| Placar de golpes e quedas aparece fora do treino | não lido na `client.dll` | teste no jogo, no passo 6 |
| Mensagem nova de categoria 0 de ponta a ponta; se a exceção por GUID desconhecido é tratada | só lido, nunca exercitado | teste no jogo, no passo 13 |
| Filmes do NA (`SailingMenuDialog`, `EqualQuestDialog_List`) abrem no 1.69 | só lido | teste no jogo, nos passos 13 e 14 |

## 10. Escrito no servidor Rust

Passos 1, 3, 9, 10, 11 e 12. Sem a chave `equal_quest` no perfil privado nada disto roda e o servidor manda o mesmo de antes.

| Peça | Onde |
|---|---|
| Formato das cinco mensagens | `src/protocol/equal_quest.rs` |
| Regras: dia, sorteio, medalha, títulos, três números | `src/domain/equal_quest.rs` |
| Perfil, partida, fim, envio | `src/infrastructure/equal_quest.rs` |
| Tabelas `equal_quest_days`, `equal_quest_runs`, `equal_quest_medals` e edição `equal_factor` | `migrations/0072_equal_quest.sql` |
| Exportador do perfil `equal-quest.json` | `scripts/content/export_equal_quest.py`; entra em `refresh_item_content.py` quando existe `stage-imports/ein-lacher.db3` |
| Painel | Ajustes de jogo → Ein Lacher (provisório); `docs/content-tuning.md` |

**Chaves do perfil privado:** `equal_quest` (caminho do `equal-quest.json`) liga o sistema. `equal_quest_panel_messages` diz quem recebe as mensagens das janelas: `"off"` (padrão), `"announced"` (cada cliente até o nível que ele anuncia, 10.3) ou `"all"` (igual, mas quem não se anunciou recebe o nível 1; só para diagnóstico). Um cliente sem o tratador lança exceção no GUID desconhecido.

**Escolhas nossas** (o NA não mostra a regra do servidor):

| Ponto | Escolha |
|---|---|
| `a` (**provisório**) | vida do chefe ÷ (180 s × 60), entre 1 e 100: 39 nas 28 fases, **o mesmo para todas as classes e armas**, também provisório, à espera do operador. O rendimento 60 é estimativa de um caso só, sem medida por classe ou arma. Difere da proposta de 3.3, que usava ataque de referência e defesa do chefe: a defesa não conta no modo |
| `b` (**provisório**) | `((nível ÷ 8)^1,6 + 0,023 × (ataque − 12.000)) × 0,22 + 3,5` |
| `c` (**provisório**) | 7.143, a vida em que a poção do modo cura o mesmo que fora dele |
| Arma trocada no barco | manda os números de novo; arma desconhecida usa os da fase |
| Jogada e passe | gastos em `StartGame`, juntos; sair não devolve |
| Recusas | fase normal não vencida `EqualQuestNotCleard`; sem jogada nem passe `MaxPlayCountFail`; treino `InvalidQuest` |
| Quedas | o maior entre `CombatRecord.death` e os `PlayerKilled` do próprio jogador, não a soma: contam as mesmas quedas |
| Sem `CombatRecord` | no máximo prata, porque os golpes são desconhecidos |
| "Sem poção" | qualquer consumível da categoria `POTION` tira a marca; pena de fênix não |
| Selo do tipo 0 | um por fase vencida, até 20 por dia, contado no nosso banco em vez do item `equalquest_stamp_limit` |
| Selos 1 a 3 | uma vez por fase e por medalha. Não é escolha: o texto do NA diz "for earning your first Gold Medal in this battle" (`GameUI_Heroes_EqualQuest_ItemReward_1` a `_3`) |
| Avisos na janela de conversa | mensagem de sistema com a chave do NA: `GameUI_Heroes_EqualQuest_Medal_1` a `_3` (só a medalha da partida; a de ouro leva o número 3) e `_ItemReward_0` a `_3` (1 a 3 levam item e quantidade). No NA quem escreve os de selo é o cliente (`180fae710`), ao receber uma terceira mensagem (GUID `9dc0a58f-17d8-3585-bd53-4bbe0e2db29f`, tratador `180fa39d0`: int tipo e dicionário item → quantidade). Para o cliente de nível 1 ou mais o servidor manda essa mensagem no lugar do `_ItemReward_`; para os outros, só o texto, para o aviso não sair em dobro. As chaves vêm no texto do conteúdo `ein-lacher`; o 1.69 não conhece `{0:rarityitem}`, então o preparador troca por `{0:item}` e o nome sai sem a cor da raridade |
| Selo fora do catálogo | fica devendo e sai na próxima vitória da fase |

**Falta ver no jogo:** a ordem dos comandos no cliente (3.2), se `death` e `hit_take` chegam certos no modo, os textos de recusa e a calibração dos três números.

### 10.1 Entrega (b): progresso dos títulos

- A mensagem de 5.3 sai na entrada do personagem, na troca do dia e no fim de cada fase vencida, só com os títulos que o conteúdo tem ligados em `TitleInfo`.
- Sai só para o cliente que anunciou o nível 2 ou mais (10.3): a `client.dll` da (a) lança exceção neste GUID.
- O byte do bônus só vai ligado quando o título tem meta da conta: o cliente (`180fb3270`) compara com a meta da conta sem olhar se ela é 0, e daria o título por cumprido.
- **Atributos dos títulos:** 22 títulos dão ATK, MATK, Balance ou Critical, que não têm coluna no personagem. Como no original (`StatManager.CalculateBaseStat` soma `TitleManager.GetTitleStats` inteiro), entram no atributo base e são recalculados a cada entrada; os de outro personagem da conta passam por `AccountTitleStatRatio`, com truncamento (`src/domain/character_base_stats.rs`, `src/domain/progression.rs`).
- Medalhas por tipo, totais, pontos e "sem poção" não pedem coluna nova: saem de `equal_quest_medals` e do perfil.

### 10.2 O que já fica gravado para a (c)

`migrations/0073_equal_quest_scores.sql` acrescenta a `equal_quest_runs`:

| Coluna | Conteúdo |
|---|---|
| `class`, `weapon` | classe e arma (1 ou 2) em `StartGame`; arma vazia se não for reconhecida |
| `clear_centis` | centésimos de segundo do início até cumprir o objetivo. `seconds`, da (a), vai até a entrega do prêmio e inclui a cena final |
| `score` | centésimos de ponto: 300 menos os segundos (`GAMEUI_HEROES_EQUALQUESTDIALOG_RANK_TOOLTIP`). Acima de 300 s fica 0, **escolha nossa** |

Partida sem arma ou sem tempo não entra na classificação. Só entram as de ouro. Consultas testadas com 200 mil partidas inventadas, 0,1 ms e 1,4 ms com o índice abaixo, que entra junto com elas na (c):

```sql
CREATE INDEX equal_quest_runs_rank ON equal_quest_runs(class,weapon,equal_id,cid,clear_centis,finished_at)
 INCLUDE(score) WHERE medal=3 AND clear_centis IS NOT NULL;
-- Fase: o melhor de cada personagem; empate para quem venceu primeiro.
SELECT cid,score,clear_centis,row_number() OVER (ORDER BY clear_centis,finished_at,cid) AS position
FROM (SELECT DISTINCT ON(cid) cid,score,clear_centis,finished_at FROM equal_quest_runs
      WHERE class=$1 AND weapon=$2 AND equal_id=$3 AND medal=3 AND clear_centis IS NOT NULL
      ORDER BY cid,clear_centis,finished_at) b ORDER BY position LIMIT 15;
-- Total: a soma dos melhores de todas as fases.
SELECT cid,sum(score),row_number() OVER (ORDER BY sum(score) DESC,max(finished_at),cid) AS position
FROM (SELECT DISTINCT ON(equal_id,cid) equal_id,cid,score,finished_at FROM equal_quest_runs
      WHERE class=$1 AND weapon=$2 AND medal=3 AND clear_centis IS NOT NULL
      ORDER BY equal_id,cid,clear_centis,finished_at) b GROUP BY cid ORDER BY position LIMIT 30;
```

O retrato diário e a data da última entrada, que faltavam, estão em 10.3.

### 10.3 Entrega (c): classificação por fase e total

Nada disto foi visto em jogo.

| Peça | Onde |
|---|---|
| Formato dos quatro pedidos e das cinco respostas | `src/protocol/equal_quest_rank.rs` |
| Limites, páginas, 30 dias, pontos | `src/domain/equal_quest.rs` |
| Consultas, retrato do dia, respostas | `src/infrastructure/equal_quest_rank.rs` |
| Índice `equal_quest_runs_rank`, tabelas `equal_quest_rank_days` e `equal_quest_ranks` | `migrations/0074_equal_quest_ranks.sql` |
| Última entrada | `record_connection` em `src/infrastructure/characters.rs`, chamada só na entrada do personagem |

**Anúncio do cliente** (mensagem **nossa**, não do NA): o servidor não tem como saber qual `client.dll` está do outro lado, e todos entram pelo launcher. Por isso a DLL diz o que trata.

| | |
|---|---|
| Sentido e envelope | cliente → servidor, categoria 0, GUID `5b0c6a1e-3d7f-4c52-9a64-e1f0b7c2d893` |
| Corpo | `01` e i32 na ordem da rede: 1 = lista do dia, medalhas e aviso de selo; 2 = também o progresso dos títulos; 3 = também a classificação |
| Valor | abaixo de 1 é ignorado; acima de 3 vale 3. Corpo cortado ou com sobra é ignorado, sem derrubar a conexão |
| Quando | a qualquer momento da conexão, até antes do login. As listas saem uma vez quando há personagem **e** anúncio |
| Repetido | nível maior que o já enviado sai na hora; igual ou menor espera 30 s desde o último envio, e vários pedidos no intervalo dão um envio só |
| Alcance | a **conexão**. Este servidor não troca de personagem dentro dela: a volta à lista abre outra, e o cliente tem de anunciar de novo em **cada** conexão |

Com `equal_quest_panel_messages` em `"off"` ou sem anúncio, nada da classificação é enviado, os pedidos são ignorados e nenhum retrato é gravado. As chaves `equal_quest_title_messages` e `equal_quest_rank_messages` e o valor `"typed_login"` deixaram de existir: um perfil privado com elas não carrega.

**Do NA** (textos e `client.dll`):

| Regra | Fonte |
|---|---|
| Fase: 15 primeiros, só ouro, 300 menos os segundos, duas casas guardadas e não mostradas, empate para quem venceu primeiro | texto de ajuda |
| Total: soma das notas de todas as fases, em tempo real, 30 primeiros por arma de cada personagem | texto de ajuda |
| Histórico: a total às 7h UTC, 10 primeiros por arma de cada personagem; o cliente não o pede | texto de ajuda e `client.dll` |
| Só aparece quem entrou nos últimos 30 dias | aviso da janela da total |
| Linha própria sempre presente, total de linhas (não de páginas) no tempo real, posição anterior 0 = "novo", valor negativo = perdeu posição, textos de erro | `client.dll` e filmes |

**Do original recuperado:** `DailyItemController.OnLogIn` chama `UpdateLastConnectInfo(utcNow)` com as outras datas vazias; fora a criação do personagem, é o único lugar que grava `LastConnectDate`. O servidor grava no mesmo momento, depois dos efeitos de entrada e antes dos processos diários; linha que não existe nasce com as outras datas em 2000-01-01. A mesma data aparece na lista de membros da guilda e nos efeitos de conta inativa, que antes viam a da criação. Quem não entrou desde esta mudança conta pela data antiga até entrar.

**Escolhas nossas** (o NA não mostra a regra do servidor):

| Ponto | Escolha |
|---|---|
| Momento do retrato | na primeira necessidade depois das 7h UTC, uma vez, só com as partidas terminadas antes das 7h. Difere de um tirado às 7h em ponto só em quem mudou de estado no intervalo (entrou depois de 30 dias fora, foi apagado) |
| O que se guarda | a classificação inteira, por fase e total, dos dois últimos retratos |
| "Retrato anterior" | na fase e na total em tempo real, o das 7h de hoje; no histórico, o último antes dele, mesmo com dias sem ninguém |
| Posição perdida | posição no retrato menos a de agora, por fase; sai só para quem está nos dois |
| 30 dias e personagem apagado | valem também na classificação por fase; o aviso do NA está só na janela da total |
| Empate na total | quem completou primeiro a soma; depois, o menor `cid`. A posição nunca se repete |
| Tempo na total | soma dos melhores tempos; não achamos a janela da total mostrando esse campo |
| Envio do histórico | na entrada do personagem (ou no anúncio, se vier depois) e na troca do dia, mesmo vazio: é ele que abre a classificação no cliente. Se a leitura falhar, tenta de novo em 60 s. O NA tem o texto `EQUALQUESTRANK_DAILYHISTORYUPDATED`, sem evidência de quem o mostra: não é enviado |
| Pedido fora do limite | quantidade e página são trazidas para dentro do limite; fase, classe ou arma fora do perfil: fase, total e busca com `QueryFailed`, porque a janela espera; posição perdida sem resposta |
| Busca por nome | entre os 30 mostrados, sem diferenciar maiúsculas; personagem que existe fora deles é `NotExistsRank`, nome que não existe é `NotExistsName` |
| Campos sem leitor | 0; na resposta da fase, o número de linhas |
| Classificação vazia | resposta com lista vazia, página 1 e total 0 |

**Falta:** ver em jogo, com a `client.dll` da (c) que envie o anúncio.

## 11. Escrito na `server.dll`

Passos 2, 5, 6 e 7. Fontes em `server-native/src/equal_quest*.cpp`, `server-native/include/equal_quest.h`; testes em `server-native/tests/equal_quest.h`; uma linha em `polymorph.cpp`, que já era dono de `40532920`.

| Passo | O que ficou |
|---|---|
| 2 | As duas convars, marcas 0. No registro: `equal_quest (changed): mode …, factor "…"` a cada mudança e `equal_quest (map): …` quando o mapa nasce (`40191da0`) |
| 5 | `408a7740`, `408a83b0`, `408122d0`, `40812400`, `4081f260`, `408522e0`, `40520e20`, `40520c80`, `405229a0` |
| 6 | `40681f90`, `40681dc0`, `406820b0` (e `405334f0`, que só salta para esta) |
| 7 | `404feee0`, `404e0260`, `4051bf80` + `40532710`, `40684970`, `40684350`, `405573d0`, `405540e0`, `407409d0`, `406d6ae0`, `4068f170`, `4003e920` |

**Modo desligado.** Nas funções de dano, crítico, ataque base e poção, a entrada testa uma marca e salta para o corpo original com os mesmos registradores e pilha. O teste compara 136.000 resultados com a função original (dano, crítico e chance nos 80 bits do `st0`; poção pela vida que fica): nenhum diferente.

**Fator ausente ou inválido com o modo ligado.** Dano, crítico e ataque base ficam os do 1.69; as regras, a cura e a vida do monstro seguem o modo, porque não usam o fator. Aceito: três números sem sinal nem expoente, `a` de 1 a 1.000.000, `b` acima de 0 até 1.000.000, `c` de 0 a 1.000.000.000. `a` e `c` valem pela parte inteira, como no NA.

**Diferenças do NA:**

| Ponto | Efeito |
|---|---|
| O NA guarda a chance de crítico no próprio atacante; aqui há uma tabela de 64 atacantes | depois de 64 atacantes novos, o registro mais antigo é reaproveitado; se um crítico viesse antes do teste seguinte daquele atacante, sairia um pouco maior |
| Crítico com multiplicador 0 ou negativo: o NA divide por zero; aqui o multiplicador fica como está | nenhum em jogo normal |
| Atributos 0x1c e 0x1d e a curva `1801e18f0` não existem no 1.69 | nenhum: no modo o NA também não os usa |
| Os três números vêm por convar, não pela mensagem do NA | nenhum, se a ordem de 3.2 se confirmar |
| "death", "hit" e "rank" ao servidor não são enviados | ficam para a entrega (c); o Rust decide a medalha no fim da fase |

A `client.dll` não pode registrar convars com esses dois nomes.

**Só o jogo mostra:** as convars chegarem antes do mapa (3.2); o placar de golpes e quedas aparecer fora do treino; os valores de `a`, `b` e `c`.

## 12. Diferenças conhecidas do conteúdo

Registradas em 2026-12-24 e deixadas de fora desta entrega. O conteúdo está em [sistema-ein-lacher.md](sistema-ein-lacher.md), seção 12.

| Ponto | NA | Aqui | Evidência |
|---|---|---|---|
| Usar comida ou poção de efeito (`FoodInfo`) | dá o efeito da linha (`StatusEffect`, nível, duração) | o servidor só lê `FoodInfo` para transformações (`npc_polymorph`); as demais não têm uso | `src/infrastructure/item_economy.rs` (`Polymorph`), `src/infrastructure/minimum_use.rs` |
| Multiplicadores de AP e de EXP do modo | `FoodInfo`: `potion_quest_bonus_ap_10` → `equalquest_10_ap_multiplier` e `potion_quest_bonus_exp_10` → `equalquest_10_quest_exp_multiplier`, 86.400 s, dez níveis. É efeito de servidor (`ServerEffect1`) | nada em `src/` lê esses dois efeitos. As linhas já existem no 1.69, com valores menores nos níveis altos | `StatusEffectGroupInfo` dos dois bancos |
| Consequência hoje | o NA aposentou a poção de AP (o texto dela manda trocar por "AP 1000 Capsule (Gift)") e tirou a de EXP da loja com `Stamp_Renewal` | a de AP é trocada pela cápsula; a de EXP não é vendida | `HEROES_ITEM_DESC_POTION_QUEST_BONUS_AP_10`; `ShopInfo`, ordem 6 |
| Itens de atalho | sem limite próprio encontrado | sem limite; só a arma secundária é barrada | `QuestSettingsInfo`, dificuldade 999 |

## 13. Classificação na `client.dll` (entrega c)

Escrita e empacotada em 2026-12-24 (servidor em `announced`), sem teste no jogo. Fonte: `client-native/src/equal_quest_rank.cpp`; ligações em `equal_quest.cpp` e `equal_quest_achievement.cpp`; leitura de texto e envio em `include/message169.h`; testes em `client-native/tests/equal_quest_rank.h`. Formatos em 5.4, já corrigidos.

### 13.1 Lido no NA e portado

| Peça | Regra |
|---|---|
| Abrir a da fase | `ShowQuestDetail` da lista escolhe {fase, classe, arma do jogador}, pede 15 linhas, marca a fase como vista (`MarkQuestRankDownIcon`) e mostra o filme, só com o estado "em jogo" (`1812b5da0`, `1812b8be0`) |
| Fechar a da fase | sai com o detalhe, com o filtro, com a lista e quando o painel de medalhas abre. Ao fechar o detalhe as medalhas voltam (`1812b8c60`), menos com o painel de barco aberto |
| Troca de arma na da fase | resposta com menos de 10 s é reusada; senão pede e bloqueia a lista (`180486d70`) |
| Total | categorias por classe e arma, dados próprios, histórico (abre nele), tempo real por página, busca por nome (`1808f9a80`, `1808fa600`, `1808fa4b0`, `1808fa7d0`) |
| Página | o filme conta de 0; o pedido e a resposta, de 1 |
| Medalha do histórico | `RankerIconInfo`, `EqualQuestRank`: 1–2 ouro, 3–5 prata, 6–10 bronze |
| Posição perdida | pedida ao abrir a lista e no filtro enquanto não há resposta; o ícone some depois de a fase ser vista e volta com um histórico novo |
| Histórico novo | apaga respostas de fase, posições perdidas e marcas de "vista" (`180485320`) |
| Troca de arma do jogador | refaz a lista e os dados próprios do total (`180add070`; no 1.69, o proxy da propriedade em `38e82938`) |
| Erro | libera a lista e mostra `GameUI_Heroes_EqaulQuestRank_<texto>` |

### 13.2 Reconstrução nossa

- **Disponível** = chegou inteira qualquer mensagem de classificação. Antes disso o botão fica apagado, a janela da fase não abre com o detalhe e **nenhum pedido sai**. Com um servidor sem a (c), a única mudança visível é a volta das medalhas ao fechar o detalhe.
- Tipo 3 em `(3, posição, classe)` = `EqualQuestRank`: deduzido da ordem dos tipos na tabela, não lido no código.
- Envio como `383a2fa0`: `381e6e80`, `381e4f70`, corpo, virtual 17 da rede recebida em `383aaae0`, `381e6b10` para liberar. Só com conexão (13.5).
- Nome do personagem pela cadeia de `38340e30`; relógio em `38c8f09c`.

### 13.3 Diferenças do NA mantidas

| Ponto | Efeito |
|---|---|
| Guardam-se 8 respostas de fase, não todas | a mais antiga é pedida de novo |
| Limites: 15 linhas por fase, 32 por página, 512 no histórico, 64 linhas próprias, nome de até 63 bytes | mensagem maior é ignorada inteira |
| Relógio que voltou (mapa novo) vence a resposta guardada | o NA usaria uma resposta velha |
| O erro também libera a janela da fase | no NA ela fica esperando |
| Comando que não vira pedido libera a lista do total | no NA os botões ficariam presos |
| Só entram nas categorias as classes que a DLL nomeia e cuja arma está em `equal_quest_data.h` | nenhuma das classes daqui fica fora |
| `ShowInventory` não faz nada | igual ao NA: o tratador exige três partes e o filme manda duas (`1808f9f30`) |
| Uma linha só em `MoveableDialogs` para a da fase (vizinha do detalhe); o NA tem outra para a lista | posição a conferir no jogo |

### 13.4 Obrigações do servidor

- Mandar o histórico, mesmo vazio, assim que o personagem estiver dentro e o nível 3 anunciado: é o que liga o resto.
- Responder **todo** pedido, com lista vazia ou erro: a janela não tem prazo de espera.
- O segundo inteiro do tempo real é o total de **linhas** (5.4).
- Nenhuma posição repetida na mesma lista.

### 13.5 Anúncio do cliente

Mensagem **nossa**, não do NA: a DLL diz o que entende e só então o servidor manda. Fonte: `equal_quest.cpp`, `announce`.

| Campo | Valor |
|---|---|
| Sentido, categoria, GUID | cliente → servidor, 0, `5b0c6a1e-3d7f-4c52-9a64-e1f0b7c2d893` |
| Corpo | `01`, i32 nível. Esta DLL manda 3: `01 00000003` |
| Nível 1 | lista do dia, medalhas e aviso de selo |
| Nível 2 | + progresso dos títulos (5.3) |
| Nível 3 | + classificação (5.4) |

Quem recebe é decidido por `equal_quest_panel_messages`: `"off"`, `"announced"` ou `"all"`.

**Quando sai:** no fim das duas ações do evento `EnterGameSent_OK` na tabela de estados do cliente (`38ca5cc8`): `38522140` (personagem escolhido, estados 6 e 0x2a) e `38522040` (personagem recém-criado, estado 0xd). Uma vez por entrada de personagem, logo também uma vez em cada conexão nova.

**Por que é seguro** (lido no 1.69):

- **Não é no meio da seleção.** O evento sai do tratador da LoginOk (`e301ee14…`: `3851e470` → `3851e190` → `3851cf50`), e só os três estados de "entrada enviada" o aceitam. Quando a batalha pendente ou o `UserCare` pedem confirmação antes, ele sai depois dela.
- **A conexão existe.** A LoginOk acabou de chegar por ela. Além disso, todo envio nosso pergunta antes ao virtual 11 da `EndPointNetwork` (`423249c0` na `engine.dll`: ponteiro da conexão e estado ativo). O virtual 17, que envia, é protegido e não pôde ser lido: por isso a guarda é nossa.
- **Os tratadores já estão registrados.** As duas ações começam por `38224cd0`, que cria a fachada, e o construtor dela chama `383aaae0`. O envio vem depois e só com a rede guardada no fim do registro.

**Não sai no registro** (`383aaae0`): a fachada é criada no primeiro uso, uma só vez por processo, e pode ser antes de haver conexão. Por isso os tratadores não são registrados de novo ao trocar de personagem ou voltar à cidade. A troca de personagem anuncia de novo, pela LoginOk; a volta à cidade não passa por esse evento nem anuncia de novo, então o servidor guarda o nível enquanto a conexão durar.

**Sem conexão:** nada sai e nada trava. O próximo ponto é a próxima LoginOk, por onde toda conexão nova passa.

### 13.6 Ordem para ligar

1. Servidor com o anúncio e `equal_quest_panel_messages` em `"announced"`. Pode vir antes da DLL: quem não anuncia não recebe nada.
2. Empacotar a `client.dll` com a (b), a (c) e o anúncio. Quem empacota aplica também o conteúdo com `apply_lab_content_additions.py`, que declara os dois filmes no `UIElements.xml`; com uma DLL sem a (c) nada os abre.
3. Entrar pelo launcher, o único login.

`"all"` manda o nível 1 também a quem não anunciou. A DLL anterior à (a) lança exceção no GUID sem tratador: só para diagnóstico, com clientes conhecidos.

**Só o jogo mostra:** o anúncio chegar, a exceção não acontecer, o servidor receber os quatro pedidos, os dois filmes abrirem no 1.69 e no lugar certo, os textos, o bloqueio da lista e a volta das medalhas.
