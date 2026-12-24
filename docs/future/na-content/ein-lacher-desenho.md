# Ein Lacher: desenho da parte nativa (entrega a)

Levantamento só de leitura, 24/12/2026, em duas rodadas (a segunda localizou os ganchos no 1.69, leu o que estava aberto e corrigiu a primeira). Nenhum código foi escrito e nada foi testado no jogo. Complementa a seção 3.1 de [03-meta-ate-o-nivel-95.md](03-meta-ate-o-nivel-95.md) e [sistema-ein-lacher.md](sistema-ein-lacher.md).

**Como ler.** *Fato* = lido no arquivo do NA (endereço ou tabela). *Conclusão* = dedução nossa. *Proposta* = o que sugerimos fazer. Endereços `18…` são do NA (64 bits) e `4…`/`38…` do 1.69. Registradores e bytes são da `server.dll` do laboratório; conferir os bytes de entrada antes de gravar cada desvio.

## 1. Resumo e correções à medição 3.1

| # | Ponto | Tipo |
|---|---|---|
| 1 | O fator do servidor são **três números**, não um: `a` (dano que o jogador dá), `b` (base do dano que o jogador recebe) e `c` (vida de referência). A posição 0x568, citada na 3.1 como dano do jogador, é `b`: dano **recebido**. | fato |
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
| `1801e1c20` → `408a7740` | **Jogador → monstro:** a curva de ataque acima do limiar (`1801e18f0`) não se aplica; a diferença ataque − defesa para em 10.000, ou o coeficiente para em 43,6; soma `(int)a`; se o ataque for menor que 1, o coeficiente é `a`. **Monstro → jogador:** `b + (atributo 2 − defesa) × 0,00506`. Equilíbrio (atributo 0x13) limitado ao máximo; o que falta volta como metade: `falta × coeficiente × 0,005` | entrada (`sub esp,0x58; push esi; push edi`), cdecl, resultado em `st0`. Os dois tetos **já existem** no ramo jogador → monstro. Teto do equilíbrio: `40f79554`/`40f79558`, sorteio `408a1040` em `408a80c7`. Ramo monstro → jogador: `408a1210`, chamada em `408a7c3c` |
| `1801e2bd0` → `408a8940` | não sorteia a variação pelo equilíbrio: a média já entrou no coeficiente | caminho normal em `408a9005`: chama `408a8240` (`408a901a`), soma atributo 0xf ÷ 40, chama `408a83b0` em `408a91e7`. Os sorteios de `408a8c03` e `408a8faf` são dos ramos entre jogadores |
| `1801e5da0` → `408a83b0` | crítico recalculado entre jogador e monstro; dano recebido × `vida máxima ÷ c` (`c` = 0 desliga); dano adicional (atributo 0x1d) ignorado | cdecl. Crítico: `408122d0` chamada em `408a83ec`, guardado em `[esp+0x18]`. Vida: depois de `408a8854` (ramo da vítima jogador, `edi` = jogador, dano em `[esp+0x14]`). O atributo 0x1d não existe no 1.69 |
| `1801e6400` → dentro de `408a8120` e `408a8240` | **Correção:** não é resistência a crítico. É a **defesa do alvo** menos o atributo 0x1c do jogador, depois a penetração; no modo, o 0x1c não desconta | **nada a fazer:** o bloco de atributos do 1.69 tem 0x19 entradas (até 24), então não há 0x1c a ignorar. Defesa = virtual +0x650, penetração `408a0fb0` |
| `180287840` → `4081f260` | o ataque do jogador usa só o atributo **base**, sem efeitos temporários | virtual 403 do jogador (+0x64c). No modo, trocar `40532920(n)` por `407594d0(n)` com `ecx` = jogador + 0x21e8. Físico em `4081f348`, mágico em `4081f319`, soma dos dois em `4081f328` (`ecx` = `edi` = jogador). `40532920` = base + efeitos (`40759560`) + transformação (`40597010`) |
| `180248930` → `408522e0` | vida do monstro × (1 + (velocidade de ataque − base) × 0,002), entre 1,0 e 1,2 | desvio na saída da função |
| `180645030` → três lugares | cura de poção: vida máxima × valor × 0,00014 (vida de referência ≈ 7.143) | `40520e20` (thiscall, valor float; própria pessoa), `40520c80` (thiscall, valor int), e em linha em `405229a0` (grupo): trocar o valor em `st0` antes da conversão de `40522bc5`. Vida máxima = virtual +0x9a0 |

**Crítico no modo** (fato, `1801e5da0`): com `m` = multiplicador de `408122d0` e `p` = chance de crítico guardada no alvo, `r = min(p, (1,25m − 1) ÷ 2m)` e o multiplicador final é `m + (0,25 − r) × m`. O NA guarda `p` em campos do alvo (+0x39e8 a +0x39f8), gravados pelo teste de crítico `1801ec3d0`. O 1.69 tem o teste (`408125c0`; a chance é o retorno de `40812400`, chamada em `408126af`), mas **não tem os campos**: precisa de uma tabela nossa por alvo, preenchida ali. No modo o NA calcula a chance sem a parte dada por efeitos, com mínimo de 0,01.

Conclusões:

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
| `18063c2a0` (e as cópias em linha `180556fe0`, `18055e200`) → `4051bf80` | reviver por item não dá o bônus de 500, salvo item cujo nome começa com `cash_revive_equal_quest` | sim | o 1.69 só tem esta (cdecl; chamada de `4034e885`, `4034eb59`, `4035e743`). Pular a virtual +0x97c com 500,0, logo antes da chamada a `4051b290`. O item não existe no banco do 1.69 |
| `18069e450` → `40560180`; `18069d210` → `40558340` | ao morrer e renascer, os contadores do registro de combate não são guardados nem devolvidos | não | guardar `40684970`, devolver `40684350` (bloco de 0x74 bytes em jogador + 0x360c) |
| `1806bb860` → `405573d0`; `1806bbc60` → `405540e0` | não guarda vida, vigor, armas, efeitos, transformação e contadores para o próximo setor (a segunda guarda com a vida cheia) | sim, se a fase tiver mais de um setor | sair na entrada |
| `18020bf00` → `407409d0` | responde "não", como no treino: Paladino e Cavaleiro das Trevas não se transformam (chamadores `4059a6e0`, `40599e20`, `40529c10`, `40866d60`) | sim | desvio |
| `180a210d0` → `405129e0`; `180a21520` → `406d6bc0` | sem fogueira (`campfire_kit`) e sem mascote (`npc_pet`) | sim | sair na entrada das duas. A mascote só é criada por `406d66f0`, chamada em `406d6bfe` |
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

Conclusão: para as 28 fases só a base (`403d7a90`) importa. Os demais ficam registrados para quando entrarem as fases antigas.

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
| `a` | por fase, classe e arma: o que falta para vencer a vida do chefe em 180 s (critério da 3.1). Começar em 0 e medir |
| `b` | por fase: resultado da fórmula normal do 1.69 com o ataque do chefe e uma defesa de referência de nível 90/95 |
| `c` | por fase: vida máxima de referência de um personagem 90/95 bem equipado |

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

**O que falta portar:** os dois arquivos; na `client-native`, o comando `cc_sailingmenu_ui` e os três tratadores; e o **botão que abre**. O 1.69 tem `BottomPanel_V2.gfx` e `StartMenuPanel_V2.gfx`, mas sem a chamada `ToggleSailingMenu`: é preciso acrescentar o botão a um deles, como está no filme do NA.

## 5. Mensagens de rede

Os nomes não estão nos arquivos: só o GUID, os campos lidos e quem trata.

| Direção | GUID | Trata / envia | Campos | Entrega |
|---|---|---|---|---|
| S→C medalhas | `6bbc5cd3-776e-3776-a19d-86d774dc0dfb` | `180fa35e0` | lista de {int EqualQuestID, int medalha (3 = ouro), byte "vencida sem poção" (`isNoPotionClear`)} | a |
| S→C lista do dia | `078e7ee3-914f-3f88-8cd6-8a8186e72cdf` | `180fa4880` | dicionário int fase → objeto de **dois bytes sim/não** (leitor `180fa5880`). O segundo = "é do dia"; o primeiro não tem leitor achado no painel | a |
| S→C títulos | `e3844a8c-d77b-34c6-bd7a-9cc3153e66e4` | `180fa4500` | lista de {int id, int, int} | b |
| S→C fases com posição perdida | `99ab3c76-b8b3-3127-a28c-111bc68d1091` | `180fa41e0` | int classe, string arma, conjunto de fases | c |
| S→C classificação da fase | `40c7404d-ecef-3a92-8438-7949d3967d3a` | `180fa3b50` | int fase, int classe, string arma, lista de linhas, linha própria | c |
| S→C total, histórico | `ab757ab9-5db5-32d2-8788-d7096caf8bed` | `180fa3d40` | lista de linhas, lista de {string classe, int, int} | c |
| S→C total, tempo real | `8cdbb305-d307-306b-8fab-0140a06d499e` | `180fa4330` | int página, int páginas, lista de linhas | c |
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
| Servidor → painel | mensagens do NA (medalhas e lista do dia na (a)), categoria 0 | sem o limite de 8 KB da fila do console e sem texto passando por comando. Mandar só **depois** do login e com o tratador registrado na carga da `client-native`: GUID desconhecido lança exceção na `engine.dll` (`42470397`–`424703d4`) |
| Batalha → servidor | nada novo: `CombatRecord` já traz `death` e `hit_take`. Para as quedas, somar também os `PlayerKilled`, porque no modo os contadores não sobrevivem ao renascer (2.3) | `src/protocol/mission.rs` |
| Painel → servidor na (a) | não é preciso: a lista vai no login, depois de cada fase e na troca do dia; a partida usa a criação de barco | – |
| Painel → servidor na (c) | as quatro consultas do NA (`25177b49…`, `9eb0074b…`, `91642a56…`, `2481c637…`), categoria 0 | recurso do NA portado como é |

Mensagem que o 1.69 já tem e mais se aproxima, se for preciso: `QueryRankInfoMessage` (categoria 387, `9a9b066c-03e8-3ebf-a2ab-e171a2b6665d`, campos texto `rank_id` e inteiro `period_type`; montada em `383a1470`, enviada por `383a2fa0`; no Rust, `Message::QueryRank` em `src/protocol/rank.rs`). Não serve bem: não leva classe, arma e página, e teria de dividir o tratador com a classificação comum.

`ClientCmdMessage` (categoria 406) tem número em `src/protocol/server_profile.rs`, mas o Rust ainda não a codifica. Fica só para as duas convars de 3.2.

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
| 1 | Codificar `ClientCmdMessage` e as duas mensagens da (a) de categoria 0 no Rust, com teste de formato | `src/protocol` | – |
| 2 | Convars `equal_quest_mod` e `equal_quest_factor` + leitor na `server.dll` | nativo servidor | – |
| 3 | Mandar modo e fator em resposta a `RegisterServer`; `0` nas fases comuns. **Parada para teste no cliente** (roteiro em 3.2) | Rust | 1, 2 |
| 4 | ~~Localizar no 1.69 os pontos "sem par"~~ feito: endereços em 2.2 e 2.3 | leitura | – |
| 5 | Fórmula de dano: `408a7740`, `408a8940`, `408a83b0`, com a tabela de chance por alvo (`408126af`); ataque base (`4081f260`); depois vida do monstro (`408522e0`) e cura (três lugares) | nativo servidor | 2 |
| 6 | Contadores de golpe e queda no placar de treino: `40681dc0`, `40681f90`, `406820b0` | nativo servidor | 2 |
| 7 | Regras: estimulantes, tocha, reviver, transformação, fogueira, mascote, portais, estado entre setores, eventos 0x4b/0x4c | nativo servidor | 2 |
| 8 | Dados das 28 fases: `QuestInfo`, dificuldade 999, objetivos, setores, textos, itens, limites de arma secundária e atalho | conteúdo | fases normais do EP8 e EP9 |
| 9 | Tabela provisória `a`, `b`, `c` e edição no painel | Rust, painel | 3, 5 |
| 10 | Persistência: medalhas por personagem e fase, jogadas do dia, lista do dia, primeira medalha de cada tipo | migração PostgreSQL, Rust | – |
| 11 | Regra de partida: fase já vencida, lista do dia, limite, passe; sem volta para quem sai | Rust | 8, 10 |
| 12 | Fim da fase: medalha por `death` e `hit_take`, selos, pontos e títulos | Rust | 6, 10 |
| 13 | Painel `EqualQuestDialog_List`: classe nossa, filme do NA, tratadores das duas mensagens | nativo cliente | 1, 10 |
| 14 | `SailingMenuDialog`: dois arquivos, comando `cc_sailingmenu_ui`, três tratadores, estado dos botões e o botão de abrir na barra (4.4); `cc_quest_ui` no conjunto 4000 | nativo cliente, conteúdo | 13 |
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
