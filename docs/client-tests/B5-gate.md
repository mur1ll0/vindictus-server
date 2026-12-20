# B5 — sessão de gameplay do bloco (gate de 20/12/2026)

Índice da sessão de cliente do bloco B5 inteiro. Cada sistema tem o próprio roteiro, com pré-condições e entradas; este arquivo define a preparação comum, a ordem entre os roteiros e como relatar. O código do B5 passou no gate completo em 20/12/2026; nenhuma entrada do B5 foi aceita no cliente ainda.

## Preparação comum

1. Docker no ar (`docker compose up -d --wait`; `game`, `server`, `updates` e PostgreSQL saudáveis). As imagens atuais vêm do build de `7bda194`; depois dele o gate só mudou formatação e testes, então não é preciso reconstruir.
2. Cliente pelo launcher (versão publicada mais recente) ou pela cópia de laboratório `.cache/play-client` (`start-lab.bat`). Para dois computadores, seguir a preparação de rede de `B5-social.md` (portas fora do loopback, `nmcogame.dll` nova).
3. Contas: `lab169_a` (personagem A) e uma segunda conta (B) criada pelo painel ou por `scripts/dev/create-account.ps1`; uma terceira (C) só para MP5-7 e MP6. A com nível ≥ 10 para o correio; B com a coleta aprendida na Meve para MP9.
4. Painel aberto (ajustes de PvP, chaves de evento, mercado automático, pets) conforme a preparação de cada roteiro.

## Ordem de gameplay

Cada linha é um roteiro; seguir a ordem interna dele.

1. `B5-multijogador.md` — party, navio, dungeon a dois, loot, saída/reentrada, lista de navios, chat de party e coleta (MP1–MP9).
2. `B5-social.md` — sussurro, bloqueio, guildas e armazém, ranking, títulos, duelo e arena, Messenger e amigos.
3. `B5-correio.md` — cartas, itens, ouro, devolução e inventário cheio (CO1–CO11), entre A e B.
4. `B5-marketplace.md` — registrar com A, comprar com B, cancelar, expirar e mercado automático (MK1–MK12).
5. `B5-eventos.md` — chaves de evento pelo painel, drops, BoostEvent, cupom, meta coletiva, agenda e collabs (EV1–EV15).
6. `B5-pets.md` — criar, invocar na cidade (checkpoint P3), ração, missão (checkpoint P6), painel e Depot (P1–P9).
7. `B5-cosmeticos.md` — peças de avatar equipáveis (AV1).
8. Relogar A e B no fim e conferir nível, EXP, ouro, itens, guilda, amigos, correio e pets.

Depois do B5, o operador pode seguir os roteiros abertos de B1–B4 e das trilhas (Combine Craft em `B3-equipamento.md` CC1–CC6c, N95, launcher), que não fazem parte deste gate.

## Como relatar

Para cada entrada: o ID (por exemplo MP4-2 ou CO3), o que cada cliente fez e mostrou, e o horário, para cruzar com `docker compose logs game` e os logs em `.cache/verification`. Anexar o `Report Error` (`Documents\Vindictus EU GM\Report Error`) se o cliente travar. Falhas relatadas viram correções do B5; o aceite do bloco só é marcado quando o operador confirmar todos os roteiros.

## Fora do gate (pendências conhecidas do B5)

Ficam para depois do aceite, listadas no `MIGRATION.md` (seção "B5 — pendências"): pets do NA (P7) e pet de outro jogador, títulos/achievements restantes, cosméticos restantes (esconder avatar, AvatarSlotBonus), modos de PvP do EU que exigem o `srcds.exe`, cartela de bingo dos collabs, `freetoken` e `droptable` de pesca, e a paridade e o aceite final (M23/M24).
