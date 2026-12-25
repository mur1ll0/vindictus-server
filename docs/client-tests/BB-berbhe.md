# Roteiro de testes no cliente — BB (cidade de Berbhe, história e fases)

Trilha do estudo `docs/future/na-content/02-berbhe-cidade-e-historia.md` (etapas BB-1 a BB-7). Tudo aqui é **hipótese** até o operador confirmar no cliente.

> Os testes desta trilha que ainda não são conteúdo do jogo entram na cópia de laboratório como **teste de laboratório** (`scripts/client/lab_tests.py`): conteúdo preparado numa pasta `lab-<nome>`, aplicado só na cópia que o pediu (`lab-backup/lab-tests.json`). A árvore do cliente do servidor nunca o aplica, então ele não entra em versão distribuída. O desvio do `client.dll` desta trilha (`scripts/client/patch_town_routing.py`) também está só na cópia de laboratório.
> **Desde 25/12/2026** Berbhe deixou de ser teste de laboratório por decisão do operador: é o conteúdo `s3-berbhe-town` da versão 4 do cliente, com o `patch_town_routing.py` na cadeia do `client.dll`, e entra no rascunho da versão distribuída. Onde este roteiro diz `lab-berbhe-town` ou "só na cópia de laboratório", leia o conteúdo novo; a opção `--no-lab-tests` não desliga mais a cidade.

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

Escolhas nossas (o NA não traz o roteiro de servidor): a forja vende e conserta como a de Malina (`TUREN_SHOP`), a loja vende como a de Rocheste (`ARTHYEN_SHOP`), a "Traveler's Shop" da estalagem é a loja de viagem de Malina (`EMMA_ADV_SHOP`); Ruderek, Ceara, Meer, Brynn e Ronaun ficavam em Berbhe desde o começo (**mudou em 22/12 com o BB-4: agora chegam com a história, no EP7**); o quadro de missões e os cais são os de Colhen.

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
- [ ] Cada prédio mostra a lista dos seus NPCs com nome e retrato: forja (Jornin, Machina), loja (Romu, Remu), torre do sino, estalagem (Caithleann), templo (Lechaud). Os da Ordem e a Gertrude só depois, pela história (BB-4).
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

## BB-4 — História da Temporada 3, do EP3 ao EP7 (Colhen, Rocheste e Berbhe)

**O que mudou (22/12/2026):** 54 histórias do NA com as falas em inglês do NA (`scripts/content/story_lines.py`): EP3 (o roteiro do 1.69 parava no primeiro capítulo), EP4 e EP5 em Colhen e Rocheste, EP6 e EP7 em Berbhe. As batalhas do EP4 e do EP5 e duas do EP6 chegaram em 23/12 (BB-5); as que faltam no EP6 a história pula, e a cena seguinte aparece na cidade, em fundo preto. As do EP7 (as sete de Donegal e a raid do Dullahan) são pedidas de verdade. O teste do servidor joga tudo até o fim; **no cliente nada foi visto ainda**.

Pré-condição: jogo fechado durante a aplicação; `game` saudável; personagem deslogada para a progressão.

1. Painel → Personagens → MiriLab → progressão → **"até o nível 95" outra vez** (mesmo nível é aceito). Ela conclui a história até o fim do EP3 e abre o `S3E04_M01`.
2. Entrar com a personagem e abrir a lista de histórias.
3. Colhen, laboratório de magia: falar com a Brynn (história "S3E04", primeira conversa). Seguir os objetivos do EP4: posto dos mercenários, mendigo e catedral em Rocheste, estalagem.
4. EP5: posto, catedral, dormitório de Rocheste (Blawynn), estalagem (Seanna).
5. EP6: barqueiro de Colhen → Berbhe → **loja geral** → estalagem, e seguir (forja, templo, loja).
6. EP7: estalagem → forja → loja → templo. No `S3E07_M03` a história pede a batalha do Eviscerator; depois Duvanak, Conall Cernach, Erkanbald, Cardante, Johanus e o Dullahan, cada uma seguida de uma conversa em Berbhe.

- [ ] A lista de histórias mostra a história do EP4 com nome e objetivo em inglês; no EP6, a de Berbhe também aparece. Em "por local", há um grupo **Berbhe** (23/12: entrada do NA posta no `StoryLineList.gfx` do 1.69).
- [ ] O NPC da vez tem o marcador de história e a opção "Story" lista a história certa.
- [ ] As falas trocam de nome e retrato com quem fala (Brynn, Muir, Ceara, Gertrude, Lechaud…). Quem não tem retrato no NA (Lugh, cavaleiros) fala só com o nome.
- [ ] Nenhuma fala aparece como nome de chave (`HEROES_STORYLINE_…`) nem em coreano.
- [ ] No fim de cada história chega a recompensa e a seguinte aparece.
- [ ] **Berbhe vazia antes do EP6** (23/12): forja, estalagem, loja e templo sem moradores; o prédio responde ("No one seems to be here…"), vende e conserta. A Culann aparece na estalagem no meio do `S3E06_M01`; no fim dele chegam todos. No fim do `S3E07_M01` o Lechaud sai do templo para a loja.
- [ ] `S3E05_S01` (Brynn): no primeiro mapa da batalha `quest_s3_ep5_02` há um brilho no chão; ao pisar, abre a conversa do olho estranho e a história entrega a amostra, que a Brynn recolhe na volta. Ao sair do brilho a conversa fecha.
- [ ] Títulos ao concluir: `S3E06_S06` Eternally Lost, `S3E06_M07` Silent But Deadly, `S3E06_M11` Forgotten, `S3E06_S08` Miracle Maker, `S3E07_M09` Falling Apart; aparecem na lista de títulos com nome em inglês.
- [ ] Berbhe, antes do EP7: Gertrude, Ruderek, Ronaun, Ceara, Meer, Brynn e Enok **não** estão nos prédios; o templo tem o Lechaud (depois do `S3E06_M01`).
- [ ] Gertrude aparece na loja no `S3E06_M04`; Ruderek e Ronaun na estalagem no `S3E07_M03`; Meer, Brynn (forja) e Enok (templo) no `M04`; Ceara (loja) no `M06`.
- [ ] Vencer a batalha pedida avança a história ao voltar a Berbhe.
- [ ] Paralelas: "20 pedaços" dos Deathfrost caem nas batalhas de Donegal (`S3E07_S02`); no fim do `S3E06_S06` a conversa com o Lechaud só fecha depois de falar com os outros cinco.
- [ ] Relogar no meio de uma história → continua na mesma fase.

Limites conhecidos: em algumas fases do EP5 e do EP6 o objetivo cita um item ou uma batalha que ainda não existe (basta falar com o NPC); a Seanna segue também na estalagem de Colhen; sem as falas de fundo por classe do EP4 (o NA as retirou).

Relato: nome da história e objetivo que estava na tela, o que apareceu, captura se possível e a hora.

Resultado: pendente.

## BB-5 — Batalhas do EP4, do EP5 e as duas primeiras do EP6

**O que mudou (23/12/2026):** as batalhas do EP4 (Wooden Elf e as quatro da história), do EP5 (Morbus e as quatro da história) e, do EP6, as do Rock e do Doctor passam a existir, com os mapas do NA. Salas, monstros e quantidades são **reconstrução** (o NA não traz essa tabela). As outras seis do EP6 estão no BB-7; a raid da Abominação ainda não existe e a história passa por cima dela.

Pré-condição: conteúdo aplicado com o jogo fechado; `game` saudável; personagem com a história a partir do EP3 concluído (preparo do BB-4).

1. Barco → quadro da Temporada 3 → região do EP4: entrar na batalha do Wooden Elf (três mapas).
2. Região do EP5: batalha do Morbus (três mapas).
3. História do EP4 e do EP5: aceitar e concluir as batalhas pedidas.
4. Região de Berbhe (35): batalhas do Rock (`3_20e` → `3_20g`) e do Doctor (`3_20f` → `3_20g`).

- [ ] A região 35 aparece acesa no quadro, com as duas batalhas, nome e imagem.
- [ ] Cada mapa carrega; ao limpar uma sala, a saída abre; a passagem leva ao mapa seguinte.
- [ ] `3_20e`, `3_20f`, `3_20g`: só **uma** das três salas sorteadas abre, também depois de acabar a luta.
- [ ] O chefe nasce no último mapa, usa os golpes, e a missão termina quando ele morre.
- [ ] Os itens caem de monstros e do chefe.
- [ ] A história avança depois de cada batalha pedida.

Relato: nome da batalha, mapa (ou captura), sala em que parou e a hora.

Resultado: pendente.

## BB-6 — Gancho de travessia (Traversal Chain Hook)

**O que mudou (HK2, 23/12/2026):** o 1.69 ganhou, em C++ nas duas DLLs, a arma secundária que o EP6 do NA usa para atravessar vãos. O mapa a entrega; não vai para o inventário.

Pré-condição: conteúdo e DLLs aplicados com o jogo fechado; as batalhas do BB-7 publicadas.

1. **Primeiro, uma batalha comum** (qualquer uma do EP4). O cliente e o servidor conferem a lista de classes ao conectar: se a batalha carrega, as classes novas foram aceitas.
2. Entrar numa batalha com vão e ganchos no alto (`3_20a`).
3. Chegar à beira olhando para o gancho e usar a tecla da arma secundária.

- [ ] A batalha comum do passo 1 carrega e termina como antes.
- [ ] Ao entrar na área do vão, a arma secundária passa a ser a corrente, com o ícone dela.
- [ ] Olhando para o gancho, um brilho aparece nele; de costas, some.
- [ ] A corrente é lançada, prende, e a personagem é levada até o outro lado, sem atravessar o chão.
- [ ] Com um segundo gancho à frente, usar de novo no ar emenda o balanço.
- [ ] Quem cai volta para antes do vão, sem morrer.
- [ ] As outras armas secundárias (lança, bomba, gancho comum) seguem iguais.
- [ ] Repetir com outra classe (cada uma tem a sua animação) e com a Miri.

Relato: classe, mapa, em que ponto (brilho, lançamento, balanço, chegada) e a hora. Se o jogo cair ou a batalha do passo 1 não carregar, pare e diga só isso.

Resultado: pendente.

## BB-7 — As seis batalhas do EP6 com o gancho, e os golpes dos monstros do NA

**O que mudou (HK3, 23/12/2026):**

- Captain, Spearman, Special Forces, Cook, Sixeye e Furymace existem, com os mapas do NA. Salas e quantidades são **reconstrução**.
- A história do EP6 e as paralelas pedem essas batalhas e os itens delas; antes passavam por cima.
- **Correção em fases já publicadas:** kobolds, sacerdotes, ogros, fantasmas e a Creta de gelo (EP7) animavam os golpes sem dano, projétil nem som; o Rock (EP6) não tinha golpes. Os roteiros e as animações do NA agora vêm juntos. **Essas fases ficam mais difíceis do que nos testes anteriores.**

Pré-condição: a do BB-6, já aprovado no passo 1 dele.

1. Região 35 do quadro: uma batalha por vez, na ordem Special Forces, Captain, Spearman, Cook, Sixeye, Furymace.
2. História: a partir do `S3E06_M02` (Blighted Shade na batalha do Captain) até o `S3E06_M11`.
3. Repetir a batalha do Rock e uma do EP7 com kobolds (Saw) e uma com a Creta de gelo.

- [ ] A região 35 mostra as oito batalhas, com nome, imagem e retrato de quem pede.
- [ ] Os vãos se atravessam com o gancho (BB-6).
- [ ] Goblins, kobolds e sacerdotes aparecem com arma, acertam, disparam e fazem som.
- [ ] Cada chefe usa golpes variados e a missão termina quando ele morre.
- [ ] Itens da história: Blighted Shade e Small Light Shade (monstros do Captain), Murky Antidote e Large Ale Cask (Cook), Cult Leader's Cloth (sacerdote Manus ou Captain), as três partes do artefato (Captain, Special Forces, Sixeye). A conversa os recolhe.
- [ ] Armas dos goblins, do Furymace e dos sacerdotes se mexem com o golpe; no EP7, os golpes de arma do Johanus, do Glodarmor e do Icebound ferem (HK4).
- [ ] Rock rola, salta e golpeia; a Creta de gelo dispara; os kobolds ferem.

- [ ] Efeitos do NA nos golpes (HK7): a segunda textura se espalha no corpo do Furymace e do Sixeye; braços e punhos crescem no golpe do Rock, do Morbus e dos sacerdotes; no EP7, o fantasma marca uma pessoa e reaparece atrás dela.
- [ ] Furymace (HK8): numa fase ele para, os golpes viram vida dele e a armadura cresce com o dano. Muito dano quebra a fase e ele cai; sem isso, termina numa explosão mais forte quanto mais ele absorveu.
- [ ] Dullahan (HK7): o golpe de gelo congela (personagem com aparência de gelo) e andar solta; no golpe em que ele carrega, a câmera se afasta e volta.
- [ ] Os estados dos golpes (veneno do Morbus, chamas, gelo, sino dos sacerdotes) mostram ícone e texto e fazem efeito.

Limites conhecidos: os golpes próprios do Dullahan ainda não existem (`05-recursos-nativos.md`, 4b).

Relato: batalha, mapa, sala, monstro e golpe, e a hora.

Resultado: pendente.

## BB-8 — Raid da Abominação

**O que mudou (HK5 e HK6, 23/12/2026):** a raid do EP6 existe, com a classe do NA escrita em C++ nas duas DLLs, o mapa `3_21`, os itens, as peças da Forja e os cinco títulos dela. A missão paralela `S3E06_S08` a pede.

Pré-condição: BB-6 aprovado (a luta usa o gancho). Serve um personagem só; o agarrão foi feito para até quatro.

1. Região 35 do quadro: batalha da Abominação. Assistir à cena de entrada.
2. Lutar até ela tecer o casulo e subir. Usar o gancho nos pontos do mapa (o sino) e, quando ela brilhar, no próprio chefe.
3. Deixar-se agarrar uma vez e apertar a tecla que aparecer na tela.
4. Ganhar, recolher os itens e conversar em Berbhe para fechar a missão paralela.

- [ ] A raid aparece no quadro com nome, imagem e retrato; o mapa carrega e a cena toca.
- [ ] O chefe tem modelo, golpes, sons e dano.
- [ ] No casulo, um medidor aparece acima da vida do chefe e some quando o casulo quebra.
- [ ] O gancho leva ao sino e também até o chefe; pendurada, a personagem fica presa nele e consegue bater.
- [ ] Agarrado: a câmera se afasta, a dica de tecla aparece, e apertar a tecla solta.
- [ ] Quem cai volta para a arena.
- [ ] A missão termina quando ele morre; caem peças `Abomination` e materiais; os títulos avançam.

Limite conhecido: sem música própria (o arquivo não está na nossa extração do NA).

Relato: em que momento (cena, casulo, gancho, agarrão, fim), captura e a hora. Se o jogo cair, diga só o último momento visto.

Resultado: pendente.

## BB-9 — Transformação na Ceara

**O que mudou (HK12, 23/12/2026):** o item `Transformation: Ceara` existe e troca o personagem pela Ceara, como no NA: visual, nome, guilda, nível 90, atributos, habilidades e atalhos dela. É o que a história entre o EP6 e o EP7 pede.

Pré-condição: nenhuma batalha em andamento. O item vem da história (BB-10); para testar só isto, entregue `polymorph_ceara_s3ex01` pelo painel.

1. Na rua de Colhen, abrir a aba dos itens de história e usar o item.
2. Abrir a janela do personagem, a de habilidades e olhar a barra de atalhos.
3. Entrar num prédio e tentar usar o item; depois conversar com um NPC e tentar de novo.
4. Usar o item outra vez na rua e responder à pergunta.
5. Transformar de novo, sair para a tela de personagens e voltar.

- [ ] Vira a Ceara (rosto, cabelo, armadura, espada e escudo) e aparece o ícone do estado.
- [ ] Sobre a cabeça e na janela: `Ceara`, `Crimson Blades`, nível 90; a imagem da janela é a dela.
- [ ] Atalhos: três golpes da Fiona e a poção; na cidade, o menu de um prédio só deixa sair.
- [ ] Dentro do prédio e na conversa, o item é recusado com aviso.
- [ ] A segunda vez pergunta se quer desfazer; o personagem volta inteiro (visual, atalhos, habilidades) e o item continua lá.
- [ ] Depois de trocar de personagem, volta sem a forma.

Relato: o passo, uma captura e a hora. Se algo ficar da Ceara depois de desfazer, diga o quê.

Resultado: pendente.

## BB-10 — O interlúdio entre o EP6 e o EP7, vivido pela Ceara

**O que mudou (23/12/2026):** as nove histórias `Interlude` do NA existem, com as escolhas de resposta, nove batalhas e três títulos. Antes, o fim do EP6 pulava direto para o EP7.

Pré-condição: BB-9 aprovado e a história do EP6 terminada (`S3E06_M11`). Quem já passou para o EP7 não recebe o interlúdio de volta.

1. Falar com a Ceara (história do interlúdio). Responder **No** e depois **Do not skip**; por fim, **Yes**.
2. Sem se transformar, olhar a lista de histórias e procurar o Marrec: a história da Ceara não aparece nele.
3. Na rua, usar `Transformation: Ceara`. Falar com três NPCs de Colhen sem história aberta e escolher `Chitchat`.
4. Transformado, tentar zarpar para uma batalha comum. Desfazer e tentar a `Continued Training`.
5. Transformado outra vez, seguir a história até o fim: `Continued Training`, `Malice`, `An Accidental Meeting`, `A Revisit`, `Over the Edge`, `Far Off Still`, `Refuge` e `The Trial`.
6. Na conversa com o Marrec antes de `Over the Edge`, escolher uma das duas respostas até o fim.
7. Depois de `The Trial`, desfazer a transformação e falar com a Machina; jogar `Drifting` e voltar a ela.

- [ ] Recebe o item no passo 1, e a história seguinte abre.
- [ ] Os NPCs falam com a Ceara (chamam pelo nome dela), não com o mercenário.
- [ ] Batalha comum transformado: recusa com o aviso do NA. Batalha do interlúdio sem a forma: também recusa.
- [ ] As nove batalhas abrem, os monstros aparecem e a fase termina quando o último cai.
- [ ] `The Trial`: a inimiga é uma guerreira de espada e escudo com o nome `Ceara`, e ela usa os golpes da Fiona.
- [ ] Depois de cada batalha, a cena com o texto aparece.
- [ ] Título `Obvious Liar` ou `Honest to a Fault`, conforme a resposta; no fim, o título do interlúdio e a história do EP7.

Com outro personagem no mesmo ponto, vale testar o atalho: **No** → **Instant Skip** → **Yes** leva direto ao EP7.

Relato: a história e a batalha, uma captura e a hora. Se uma batalha não terminar, diga quais monstros sobraram.

Resultado: pendente.
