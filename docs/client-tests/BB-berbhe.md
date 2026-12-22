# Roteiro de testes no cliente — BB (cidade de Berbhe, história e fases)

Trilha do estudo `docs/future/na-content/02-berbhe-cidade-e-historia.md` (etapas BB-1 a BB-7). Tudo aqui é **hipótese** até o operador confirmar no cliente.

> Os testes desta trilha que ainda não são conteúdo do jogo entram na cópia de laboratório como **teste de laboratório** (`scripts/client/lab_tests.py`): conteúdo preparado numa pasta `lab-<nome>`, aplicado só na cópia que o pediu (`lab-backup/lab-tests.json`). A árvore do cliente do servidor nunca o aplica, então ele não entra em versão distribuída. O desvio do `client.dll` desta trilha (`scripts/client/patch_town_routing.py`) também está só na cópia de laboratório.

## BB-1 — O mapa de Berbhe carrega no motor 1.69

Resultado (21/12/2026, 18:25): **falhou** — o cliente fechou ao carregar `maps/t04.bsp` (`EXCEPTION_ACCESS_VIOLATION` em `engine.dll` `0x4210ff54`, leitura de modelo nulo no carregador de objetos estáticos).

Causa: o lump de objetos estáticos (`sprp`) do NA é versão 7, com entradas de 64 bytes; o motor 1.69 lê 60 bytes por entrada em qualquer versão (`engine.dll` `0x421b22b5`) e sai do passo a partir do segundo objeto. Correção: o preparador converte o lump para o formato do 1.69 (`stage_na_content.static_props_as_169`), validado nos mapas `3_15` e `3_19`, que existem nos dois clientes. Os 15 mapas de Donegal/Dullahan tinham o mesmo defeito e foram preparados de novo. O teste por troca do mapa de Malina foi retirado; o carregamento do mapa passa a ser conferido no BB-2.

## BB-2 — Berbhe como cidade própria, pelo barqueiro de Colhen

**O que mudou na cópia de laboratório:** Malina voltou ao normal. Berbhe é uma quarta cidade: bloco `berbe` em `scripts/section_data2.txt`, mapa `t04.bsp` convertido, comando de cliente `cc_enter_berbe_from_colhen` e código de região 4. **No servidor**, o barqueiro do cais de Colhen pergunta o destino ("Malina" ou "Berbhe"), com as falas do NA; a viagem a Berbhe tem os mesmos dois modos da de Malina (barco gratuito depois da espera, ou 2.000 de ouro para ir agora).

Pré-condição: jogo fechado antes de abrir; servidor no ar (`docker compose ps`, `game` saudável); personagem de nível 20 ou mais (o barqueiro já exigia) e 2.000 de ouro para o modo expresso.

1. Abrir pelo `.cache/play-client/start-lab.bat` e entrar com a personagem.
2. Em Colhen, ir ao cais e falar com o barqueiro → "Board Boat".
3. Escolher "Malina" → "End" (não viajar): só para ver que o ramo antigo continua igual.
4. Falar de novo → "Board Boat" → "Berbhe" → "Express" (2.000 de ouro) e aguardar os 3 segundos.
5. Em Berbhe, andar 2 ou 3 minutos (praça, cais, porta da estalagem). Fechar o jogo, abrir de novo e entrar com a mesma personagem.
6. Voltar a Colhen pelo NPC de viagem de Berbhe (no NA ele se chama "Shop"; fica no ponto de saída da cidade, a leste da torre do sino pela posição no mapa): entrar no ponto, "Go to Colhen" → "Express" (2.000 de ouro) e aguardar os 3 segundos.

- [ ] O barqueiro mostra a pergunta de destino com os botões "Malina", "Berbhe" e "Cancel", com texto (não o nome da chave).
- [ ] "Malina" leva às opções de sempre (barco gratuito, expresso, fim).
- [ ] "Berbhe" → "Express": o ouro é cobrado, a contagem aparece e o jogo carrega **Berbhe** (tela de carregamento e depois a cidade). Se o cliente fechar, **pare e relate** (hora; relatório em `Documents\Vindictus EU GM\Report Error`). Se nada acontecer depois da contagem, relatar também: significa que o comando novo não foi reconhecido.
- [ ] Os objetos do cenário aparecem no lugar (casas, barris, correntes, engrenagens, estátua). Relatar: objetos faltando em massa, modelos "ERROR" vermelhos, objetos fora do lugar ou girados.
- [ ] Texturas: relatar áreas roxas/xadrez ou pretas e onde ficam. Iluminação, céu, água e efeitos (tochas, velas, cordas) normais.
- [ ] Andar não trava nem atravessa o chão. Portas e prédios podem não fazer nada (esperado).
- [ ] Depois de fechar e abrir: a personagem entra em Berbhe (esperado), em Colhen ou em outro lugar; relatar qual.
- [ ] O NPC de viagem abre a conversa com texto (não o nome da chave) e os botões "Go to Colhen" e "End Conversation"; "Express" cobra o ouro e leva a **Colhen**. Relatar se o ponto não abrir conversa nenhuma (o prédio não foi reconhecido) ou se nada acontecer depois da contagem.
- [ ] Viagem a Malina de verdade (opcional): "Board Boat" → "Malina" → "Express" entra em Malina, como antes.

Limites conhecidos (não são defeito deste teste): minimapa vazio; sem música e som ambiente; outros jogadores não aparecem em Berbhe. Se o NPC de viagem não funcionar, o comando abaixo põe em Colhen toda personagem que está em Berbhe.

Relato: para cada item, "ok" ou o que apareceu, com captura de tela da praça e do cais; a memória do jogo se der (Gerenciador de Tarefas → `Vindictus.exe`).

**Voltar a Colhen sem o NPC (jogo fechado):**

```powershell
docker compose exec -T postgres sh -c 'psql -U "$POSTGRES_USER" -d "$POSTGRES_DB" -c "UPDATE game_character_info SET region_code=0 WHERE region_code=4"'
```

**Desligar a trilha na cópia de laboratório e no servidor:**

```powershell
py -3.13 scripts/client/apply_lab_content_additions.py --client-copy .cache/play-client --apply --edits .cache/content-state/content-edits.json --no-lab-tests
```

```powershell
Remove-Item .cache/private-content/stage-imports/berbhe-town
```

```powershell
py -3.13 scripts/content/refresh_item_content.py --force
```

O primeiro comando tira a cidade da cópia; os outros dois devolvem ao barqueiro o diálogo antigo. O `client.dll` da cópia volta pelo backup `bin/client.dll.<hash>.pre-towns.bak`.

Resultado (21/12/2026, 23:28): **parcial** — o barqueiro levou a Berbhe e o mapa carregou (os objetos do cenário no lugar). Defeitos relatados, com a causa e a correção de cada um (aplicadas em 22/12; repetir pelo BB-3 abaixo):

| Relato | Causa | Correção |
|---|---|---|
| Chão e paredes em *wireframe* | O mapa cita materiais que ficam dentro do próprio BSP (lump de arquivos embutidos): cópias com o reflexo do lugar, que incluem um material-base. 45 materiais-base e texturas só do NA não tinham sido trazidos; material sem base é desenhado em *wireframe* | O preparador abre o lump embutido e segue as dependências (`bsp_embedded`); os mapas do EP5 e do EP7 ganharam o mesmo (62 arquivos no EP7) |
| Quadro de missões sem região para clicar | O `client.dll` escolhe as listas de regiões do quadro pelo código da cidade e só conhece 0, 2 e 3 (Colhen, Rocheste, Malina); Berbhe é a 4 | `patch_town_routing.py`: no quadro, Berbhe usa as listas de Colhen; `scripts/lobby_data.txt` ganhou o bloco `berbe` com os cais de Colhen |
| Cliente fechou ao entrar na estalagem (`EXCEPTION_BREAKPOINT`, `client.dll` `0x380f99c0`) | O mapa manda `cc_change_town_state t04_inn`; o 1.69 procura o nome numa tabela fixa de 14 nomes e, sem achar, cai na parada do CRT | O preparador troca o nome pelo estado de estalagem do 1.69 (`t01_inn`) no mapa (`town_states_as_169`) e recusa nome desconhecido |
| Sem NPCs e sem o barqueiro de volta | Só o NPC de viagem tinha roteiro; o servidor não registrou nenhuma conversa em Berbhe (o ponto de saída fica no cais, a leste) | BB-3: os 11 NPCs que o NA põe nos prédios de Berbhe, com retratos e falas |

## BB-3 — NPCs, prédios, mapa da cidade e quadro de missões (primeiro corte)

**O que mudou (22/12/2026):** na cópia de laboratório, o mapa preparado de novo (materiais do piso, estado da estalagem), os blocos dos NPCs de Berbhe (`scripts/npc_talk_menu.txt`), 28 retratos, o mapa da cidade (`maps/townmap`), os cais (`scripts/lobby_data.txt`) e o `client.dll` com o quadro de missões. **No servidor**, roteiro padrão para 11 NPCs (`scripts/content/npc_script_additions.py`): Jornin e Machina (forja), Caithleann (estalagem), Romu e Remu (loja), a Torre do Sino, e Ruderek, Ceara, Meer, Brynn e Ronaun. As falas são as do NA.

Escolhas nossas (o NA não traz o roteiro de servidor): a forja vende e conserta como a de Malina (`TUREN_SHOP`), a loja vende como a de Rocheste (`ARTHYEN_SHOP`), a "Traveler's Shop" da estalagem é a loja de viagem de Malina (`EMMA_ADV_SHOP`); Ruderek, Ceara, Meer, Brynn e Ronaun ficam em Berbhe desde o começo (no NA aparecem conforme a história); o quadro de missões e os cais são os de Colhen.

Pré-condição: jogo fechado antes de abrir; `game` saudável; a `MiriLab` está em Berbhe (entra direto na cidade).

1. Abrir pelo `start-lab.bat` e entrar. Olhar o chão e as paredes da praça.
2. Abrir o mapa da cidade (tecla do mapa).
3. Ir a cada prédio e entrar no gatilho da porta: forja, loja, torre do sino, estalagem (por último).
4. Na forja: falar com a Jornin → "Trade" (fechar a loja), "Repair" → "Repair All", "Chitchat", "Story", "End Conversation". Falar com outro NPC da forja.
5. Na estalagem: entrar, falar com o Caithleann → "Traveler's Shop", sair pelo botão de saída.
6. Quadro de missões da cidade: abrir e olhar as abas das temporadas.
7. Ponto de saída (cais, a leste): NPC de viagem → "Go to Colhen" → "Express".

- [ ] Chão, paredes e placas com textura (sem *wireframe* branco). Relatar onde sobrar.
- [ ] O mapa da cidade mostra Berbhe.
- [ ] Cada prédio mostra a lista dos seus NPCs com nome e retrato: forja (Jornin, Machina, Meer, Brynn), loja (Romu, Remu, Ceara), torre do sino, estalagem (Caithleann, Ruderek, Ronaun).
- [ ] A conversa abre com texto (não o nome da chave) e os botões respondem: "Chitchat" troca a fala, "Story" abre a lista (vazia é esperado), "End Conversation" fecha.
- [ ] Jornin: "Trade" abre a loja; "Repair" pergunta o preço e conserta.
- [ ] Entrar na estalagem **não fecha o cliente**; a câmera e a saída funcionam. Se fechar, parar e relatar a hora.
- [ ] O quadro de missões tem regiões clicáveis (as mesmas de Colhen). Partir para uma missão por ele é opcional; se partir, relatar se o cais carregou e para onde a personagem voltou depois.
- [ ] O NPC de viagem leva a Colhen.

Limites conhecidos: os NPCs de história aparecem sempre e sem as conversas de história (BB-4); lojas e quadro são os escolhidos acima; minimapa vazio; sem música; a placa "Redeemers" e o NPC dela não existem no 1.69.

Relato: para cada item, "ok" ou o que apareceu, com captura de tela da praça e de uma lista de prédio.

Resultado: pendente.

## BB-3b — Textos em coreano ou em quadradinhos

**O que mudou (22/12/2026):** os arquivos de texto do cliente 1.69 já tinham várias linhas em coreano (conteúdo que a versão europeia de 2016 não traduziu), e o preparador só acrescentava o texto do NA onde não havia linha. Agora o inglês do NA também substitui a linha que ainda está em coreano: em Berbhe (nomes dos NPCs e placas dos prédios) e no resto do jogo (7.049 textos: itens, títulos, missões, avisos). Linhas já traduzidas no 1.69 não mudam.

Pré-condição: jogo fechado durante a aplicação; conteúdos `na-text-repair` e `lab-berbhe-town` preparados e aplicados na cópia de laboratório; `MiriLab` em Berbhe.

1. Entrar em Berbhe e olhar as placas dos prédios na praça e o mapa da cidade.
2. Entrar na forja, na loja, na torre do sino e na estalagem; em cada uma, ler a lista de NPCs e abrir uma conversa.
3. Abrir a janela de títulos da personagem e percorrer a lista.
4. Voltar a Colhen e abrir a loja de um NPC e o inventário, passando o cursor em alguns itens.

- [ ] As placas mostram "Inn" (estalagem) e "Forge" (forja), sem quadradinhos.
- [ ] Os nomes nas listas e acima dos retratos estão em inglês: Jornin, Macklin, Culann, Roma, Rema, Bell Tower, Riordan, Ceara e os demais.
- [ ] As falas e os botões dos NPCs de Berbhe estão em inglês.
- [ ] Títulos e itens que já estavam em inglês continuam iguais.

Limites conhecidos: cerca de 34 mil linhas estão em coreano também no NA (conteúdo que nunca saiu no ocidente) e continuam assim; 33 linhas ficaram de fora porque o NA mudou os campos que o jogo preenche; parte das descrições de itens antigos é só "0", como está no texto oficial do NA; alguns números das descrições são os do NA e podem diferir do efeito no 1.69.

Relato: para cada item, "ok" ou captura de tela do texto errado, dizendo em que janela apareceu.

Resultado: pendente.
