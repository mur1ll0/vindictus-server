# Meta do operador: tudo até o nível 95 (e o registro do nível 100 em diante)

Decisão do operador em 22/12/2026: **importar agora todas as batalhas do NA até o nível 95**; o nível 100 e o 105, até a Temporada 4, e a Unjust Cathedral (nível 120) ficam registrados para depois (seção 4). As listas de conferência indicadas por ele são as da wiki oficial:

- Temporada 3: <https://vindictus.fandom.com/wiki/List:Battles_S3>
- Temporada 4: <https://vindictus.fandom.com/wiki/List:Battles_S4>

A wiki dá só o nome, a região, o nível e a recompensa de cada batalha (as páginas das batalhas de Donegal não trazem mapas nem monstros comuns). A fonte dos dados continua sendo o cliente NA (`00-metodo-e-bloqueios.md`); a wiki serve para conferir se nada ficou de fora.

## 0. Situação em 23/12/2026 (conferência pedida pelo operador)

Medido de novo no `QuestInfo` do NA contra as vistas do servidor de laboratório: das 100 batalhas da Temporada 3 e do Ein Lacher com nível ≤ 95, **57 estão no laboratório com setores e `Feature` ligada e 43 faltam**. A tabela da seção 1 é a de 22/12 e ficou histórica: Ben Chenner Summit, Lochlann Plains, Downtown Berbhe (com a raid da Abominação), Donegal e a história extra entraram em 22–23/12, com a história do EP3 ao EP7, o interlúdio e as classes próprias dos chefes (`05-recursos-nativos.md`).

| O que falta (nível ≤ 95) | Batalhas | Também pede | Documento |
|---|---|---|---|
| **Feito em 24/12, falta jogar** — EP8: The Price of Failure (raid do Aes Sidhe, 95), Hidden Path (90) | 2 | classe `npc_aessidhe`; história S3E08 (8 linhas) e S3E08_EX (5) | [s3-ep8-aes-sidhe.md](s3-ep8-aes-sidhe.md) |
| **Feito em 24/12, falta jogar** — EP8 extra: Iron Fist (raid da Arcana, 95) | 1 | classe `npc_arcana`; região Jardin (37) no quadro | [s3-ep8-arcana.md](s3-ep8-arcana.md) |
| **Feito em 24/12, falta jogar** — EP9, Aidan: raid do Rupacitus, 7 batalhas livres, 3 de história (95) | 11 | classe `npc_rupacitus`; região Aidan (38) no quadro; história S3E09 (12 linhas) | [s3-ep9-rupacitus.md](s3-ep9-rupacitus.md) |
| **Feito em 24/12, falta jogar** (menos `SuicideSquad_M04_Pulldown`, que pede a raid da Neamhain) — Peer into the Rift (`quest_suicidesquad_rock`, 80) | 1 | `Feature` `SuicideSquad` e as linhas de história dela | [s3-ep6-berbhe-abominacao.md](s3-ep6-berbhe-abominacao.md) |
| **Feito em 24/12, falta jogar** — Ein Lacher: variações `_equal` das batalhas da Temporada 3 (90–95) | 28 | o sistema inteiro (tabelas `EqualQuest*`, regras de grupo e recompensa) | [sistema-ein-lacher.md](sistema-ein-lacher.md) |

Fora da Temporada 3, o NA tem outras 109 batalhas de nível ≤ 95 que o laboratório não tem, todas de sistemas com documento próprio e nenhuma ligada ao teto 95: missões de relacionamento (24), Temporada 2 refeita (28, níveis 65–77), Gathering Dungeon diária (7), raids de nível 30 do conjunto 2100 (6), Sea of Reflection e Dark Side of the Moon (8, nível 90), Hero's Path (3), treino e minijogos (4) e eventos. Entram só se o operador pedir.

Equipamento: para as classes do laboratório não falta item de nível 90–95 dos chefes já importados. Os 160 itens do NA nessa faixa que o laboratório não tem são de tipos de arma de classes que ele não tem (`teide_*`, `battleaxe_*`, `arc_*`…) e de eventos.

O que o fonte das DLLs (`docs/client-source.md`) muda e o que não muda:

- **Muda:** classes de chefe, comandos, eventos e armas saem como no NA, em C++ (`client-native/`, `server-native/`). Não há mais substituto no ar.
- **Não muda:** `Sectors`, `Entity`, drops e os XML de história ficavam no servidor da Nexon. O `server.dll` do cliente é o servidor de combate local, não esse serviço. Mapa de cada batalha, salas, monstros comuns, prêmios e a faixa de bônus das partes de Combine Craft continuam reconstrução.
- **Pequenos, agora possíveis:** as 33 linhas de texto puladas por usarem marcadores só do NA (`{0:rarityitem}`); os objetivos de bônus que podem não contar (`armorbroken`, golpe normal); as colunas do `QuestInfo` só do NA (`PrecedingQuest`, `MinMemberCount`…).

## 1. O que a lista da wiki tem e o 1.69 não joga (nível ≤ 95) — levantamento de 22/12, histórico

Medido em 22/12/2026 no `QuestInfo` do NA contra o `heroesContents.db3` do 1.69. "Sem setor" = o 1.69 tem a linha da batalha, mas não tem `Sectors` (não dá para partir).

| Região (`QuestSet`) | Batalhas que faltam | Nível | Situação | Documento |
|---|---|---|---|---|
| Ben Chenner Summit (33) | Ben Chenner Summit (batalha livre), En Route, A Place of Loss, Statue at the Summit, Shining Lugh | 90 | linhas no 1.69, sem setor | (EP4; a raid Radiance já existe) |
| Lochlann Plains (34) | Lochlann Plains (batalha livre), Lochlann Plains Entrance, Abandoned Ruins, Facing the Inevitable, Under the Surface | 90 | linhas no 1.69, sem setor; a raid Agony and Despair (Eochaid) está no laboratório | [s3-ep5-ben-chenner-eochaid.md](s3-ep5-ben-chenner-eochaid.md) |
| Downtown Berbhe (35) | World of Pain, Burning Vice, The Operating Room, Rescue Mission, The Devil's Cook, Deep Corruption, A Moment's Notice, Shattered Will, Denizen of the Deep (raid da Abominação), Peer into the Rift | 80–90 | falta tudo (só os itens da Abominação estão no laboratório); a região não aparece no quadro | [s3-ep6-berbhe-abominacao.md](s3-ep6-berbhe-abominacao.md) |
| Donegal (36) | A Long, Dark Path, Frozen Land, Nothing to Lose, You Only Live Once, Impermanence, A Clue, What to Believe In | 95 | **em andamento** (N95-7a–g, 22/12); a raid The Missing Soul está no laboratório | [s3-ep7-donegal-dullahan.md](s3-ep7-donegal-dullahan.md) |
| Donegal (36) | The Price of Failure (raid do Aes Sidhe), Hidden Path | 90–95 | falta | [s3-ep8-aes-sidhe.md](s3-ep8-aes-sidhe.md) |
| Jardin (37) | Iron Fist (raid da Arcana) | 95 | falta; região nova no quadro | [s3-ep8-arcana.md](s3-ep8-arcana.md) |
| Aidan (38) | Distorted Truth (raid do Rupacitus), Fort of Oblivion, Supply Lines, Light's Warning, Repeated Alert, Cold Comfort, Broken Interdiction, Greed's End, The Birch Forest, Forest Edge, Back to the Forest | 95 | falta; região nova no quadro | [s3-ep9-rupacitus.md](s3-ep9-rupacitus.md) |
| Entrance, Trailhead, Summit, Lochlann (30, 31, 33, 34) | Over the Edge, Far Off Still, Refuge, The Trial, Drifting | 80 | falta (história extra) | [s3-ex-historia-extra.md](s3-ex-historia-extra.md) |

Total: 46 batalhas até o nível 95 (7 em andamento). A lista da wiki da Temporada 3 termina em Jardin; Aidan vem do `QuestInfo` do NA.

## 2. Ordem de trabalho

Cada linha é um grupo de etapas com roteiro de cliente próprio. A primeira valida o método (setores reconstruídos sobre mapas do NA); as outras só começam depois dela jogada no cliente.

1. **Donegal, batalhas livres (N95-7a–g)** — em andamento.
2. **Lochlann Plains (EP5):** batalha livre e as quatro de história, nos mapas do EP5 já preparados.
3. **Ben Chenner Summit (EP4):** batalha livre e as quatro de história.
4. **Downtown Berbhe (EP6):** as oito batalhas livres, a raid da Abominação (`npc_habitant`) e Peer into the Rift; a região 35 entra no quadro (`patch_quest_districts.py`), e é ela que faz o quadro de Berbhe ter conteúdo próprio.
5. **EP8:** raid do Aes Sidhe, Hidden Path e a raid da Arcana (região Jardin).
6. **Aidan (EP9):** as 11 batalhas e a raid do Rupacitus (região nova).
7. **História extra (S3EX1):** as cinco batalhas de nível 80.
8. **História** S3E04–S3E09 com Berbhe (trilha BB-4 em diante, `02-berbhe-cidade-e-historia.md`) e as mecânicas próprias dos chefes (N95-8).

A ordem segue o custo: primeiro o que já tem mapas e classes no laboratório, depois o que pede classe nativa nova (`npc_habitant`, `npc_aessidhe`, `npc_arcana`, `npc_rupacitus`).

## 3. O que vale para todas

- Qual mapa cada batalha usa, a ordem das salas e os monstros comuns ficavam no servidor da Nexon: o cliente NA não tem `Sectors` nem `Entity`. Tudo isso é **reconstrução** pelas pistas dos mapas, marcada como tal no documento de cada conteúdo e no roteiro de cliente.
- Regiões novas no quadro (35, 37, 38) dependem do filme do quadro ter a área (`MC_Area<N>`) e da lista do `client.dll` (`patch_quest_districts.py`); conferir antes de prometer.
- Textos: as linhas que o 1.69 traz em coreano recebem o inglês do NA pelo conteúdo `na-text-repair` (22/12).

## 3.1 Ein Lacher: o que o sistema pede (medido em 24/12/2026, antes de qualquer código)

Medição nas fontes das DLLs (`.cache/client-source/na`, `.cache/server-source/na`), na `engine.dll` do NA, no banco e nos textos do NA. **Nada foi escrito ainda.**

**Desenho e correções (24/12):** [ein-lacher-desenho.md](ein-lacher-desenho.md), leitura do NA função por função. Onde os dois divergem, vale o desenho: (1) o fator são três números, `a` (dano que o jogador dá), `b` (dano que recebe) e `c` (vida de referência); (2) as 10 partidas são **por fase** da lista do dia, e a lista do dia tem 10 fases; (3) quem abre a lista é o menu do porto (`SailingMenuDialog`); (4) há história própria (`ADD_EqualQuest`) e loja dos selos, que entram na entrega (a). Pela regra de 23/12 (fazer como no NA), seguimos o NA nos quatro.

**Como é no NA.** Não é batalha de grupo: `QuestInfo` traz as fases como `single`, 1 jogador, `QuestSet` 4000. "Grupo" em `EqualQuestGroupInfo` é a categoria da lista (`raid`, `general`, `GuildDungeon`). Regras, pelos textos e pela `FeatureMatrix`:

- 10 partidas por dia (`EqualQuest_PlayCountLimit`) numa lista sorteada que troca às 7h UTC; acima disso, passe `ticket_equalquest`. Só se parte para fase já vencida; quem sai não volta; o equipamento não gasta; sem Evil Core; sem estimulante e arma secundária.
- Medalhas: bronze (até 3 quedas), prata (nenhuma queda), ouro (nenhuma queda e até 3 golpes recebidos). Valem 1, 2 e 3 pontos. A primeira de cada tipo por fase dá 1, 2 ou 3 `equalquest_stamp`.
- 160 linhas em `EqualQuestTitleReward` transformam pontos e medalhas em títulos com atributos permanentes; se um personagem da conta já tem, os outros precisam da metade.
- Classificação: nota = 300 − tempo em segundos, só com ouro; por fase, total em tempo real e quadro diário.
- `EqualQuestDifficulty`: estrelas de 1 a 5 por fase, classe e arma (3.700 linhas).

**O que falta em cada lado.**

| Lado | O que o NA tem | O que o 1.69 tem |
|---|---|---|
| Banco | 7 tabelas próprias, 12 itens (`equalquest_stamp`, `ticket_equalquest`, moldes, pergaminhos), fases com dificuldade 999 | três tabelas de uma versão anterior, vazias; nenhum item |
| `client.dll` | quatro painéis (`EqualQuestDialog_List`, `_Achievement`, `_LevelRank`, `EqualQuestTotalRankDialog`), avisos de medalha e tempo, comando `do_equalquest` | nada |
| `server.dll` | modo `equal_quest_mod`, consultado em cerca de 45 funções: fórmula de dano, itens proibidos, contagem de golpes e quedas, tocha de renascer, tetos | nada |
| Servidor de jogo | sorteio diário, limite, medalhas, selos, títulos, notas, quadro de honra e o fator de dano | nada (nem nos serviços 1.69 decompilados, nem no Rust) |

**A lacuna que não se copia.** No modo igualado o dano do jogador não usa o ataque do equipamento: a `server.dll` pega um fator pronto na `engine.dll` (interface `Heroes001`, posição 0x568) e soma `(atributo 2 − defesa) × 0,00506`. A `engine.dll` só guarda o fator que chegou numa mensagem do servidor da Nexon (`180361e10` lê a mensagem e grava em +0x1c4). O número não está em nenhum arquivo do cliente. Também não estão as mensagens de rede dos painéis no 1.69 nem os pesos do sorteio além de `Probability`. O valor do fator será **escolha nossa**.

**Alcance.** São 28 fases da Temporada 3 até o nível 95 (as 91 do NA incluem as das temporadas 1 e 2 e as de nível 100). Dessas 28, as do EP8 e do EP9 dependem das etapas 1 e 2 desta seção.

**Decisão do operador (24/12/2026, recebida pela sessão de análise): opção 1, "Sistema inteiro".** As três entregas, uma por vez, cada uma com commit, testes focados e entrada no roteiro do cliente. Só começa depois das etapas 1 a 3 (EP8, EP9 e Peer into the Rift).

**Opções apresentadas.**

1. **Sistema inteiro, em três entregas (recomendada).** (a) Modo igualado na `server.dll`, as 28 fases, limite diário, medalhas, selos e títulos no servidor Rust, com a lista no painel do NA; (b) painel de conquistas e recompensas; (c) classificação por fase e total. É o que a regra "recurso do NA que falta é para implementar" pede, e cada entrega pode ser jogada sozinha.
2. **Só a entrega (a).** As 28 fases passam a ser jogáveis com medalhas e selos; conquistas e classificação ficam registradas como falta.
3. **Adiar.** Fecha a meta do nível 95 sem o Ein Lacher.

**Fator de dano: critério PROVISÓRIO, à espera de confirmação do operador depois do teste no jogo.** O operador ainda não respondeu sobre ele; vale por enquanto a nossa proposta: calcular por classe e arma a partir da vida do chefe para um tempo de referência de 180 s (nota 120 na regra do NA), guardar em tabela editável no painel e ajustar depois do teste no jogo.

## 4. Registrado para depois: nível 100, nível 105 e Unjust Cathedral (até a Temporada 4)

Não começar antes de a meta do nível 95 estar jogada no cliente. O teto de nível (`MaxLevel`, `LevelUpExpInfo`) sobe junto.

| Nível | Região | Batalhas | Documentos |
|---|---|---|---|
| 100 | Astera (39) | Surprise Attack (Claire), Devil's Tower (Elchulus), Red Stigma (Macha), Grave of Madness (Agares), Brilliant Lugh | `s3-ep10-claire.md`, `s3-ep10-elchulus.md`, `s3-ep10-macha.md`, `s3-ep11-agares.md`, `s3-ep12-lugh-lamhfada-2.md` |
| 100 | Rocheste Outskirts (40) | Eweca's Nightmare (Selren), Dungeon Laboratory (Marject), Remembrance (Aodhan) | `s3-ep13-selren.md`, `s3-ep14-marject.md`, `s4-ep0-aodhan.md` |
| 105 | Fort Cessair | Battle of Rocheste | `s4-ep1-vanguarda.md` e os `s4-ep*` |
| 105 | Mount Celsina | Clan of Darkness, Spearhead of the Paradise Lost, Under the Pale Moon | `s4-ep*` |
| 105 | Taratha Royal Castle | Ladaton Bridge, Undying Knight, Paradise Crossed, Royal Castle Dungeon, Royal Castle Topaz Hall | `s4-ep*` |
| 105 | Dimensional Fissure | Forgotten Altar | `s4-ep*` |
| 120 | Taratha Royal Castle | Unjust Cathedral | `s4-ep*` |

Unjust Cathedral (nível 120) entra neste plano futuro a pedido do operador (22/12/2026), junto com o que vem a partir do nível 100; é a única batalha acima do nível 105 da lista da Temporada 4 da wiki. A correspondência entre os nomes da wiki da Temporada 4 e os documentos `s4-ep*` fica para o levantamento dessa etapa (os conjuntos 41–47 do `QuestInfo` do NA).
