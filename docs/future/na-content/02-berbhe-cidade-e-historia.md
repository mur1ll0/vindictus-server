# Berbhe no 1.69: cidade, história e fases (estudo de viabilidade e custo)

Status: estudo (21/12/2026), pedido do operador ("trazer para o 1.69 toda essa storyline, mapa e fases novas da forma como funciona no jogo, adaptado ao que o 1.69 precisa"). Nada implementado, nada copiado. Substitui a recomendação "Berbhe fora" de [01-nivel-95-dullahan.md](01-nivel-95-dullahan.md) (seções 4 e 12a) e corrige a frase "a cidade exige código de cliente novo, custo alto": a medição abaixo mostra que a cidade é quase toda dado. **Hipótese** marca o que não foi testado no cliente.

Evidência bruta (fora do Git): `.cache/verification/berbhe/` (`na-survey.md`, `server-survey.md`, listagens de *strings* e trechos dos DLLs). Os DLLs foram lidos só por *strings* e por trechos em volta de cada referência (nenhuma análise de binário inteiro).

## 1. Veredito

**É viável**, e mais barato do que se supunha para a cidade em si. O custo grande não está na cidade: está na história (volume de roteiros) e nas fases (spawns e chefes reconstruídos).

| Parte | Viável? | De onde vem | Tamanho do trabalho | Fidelidade ao NA |
|---|---|---|---|---|
| Cidade de Berbhe (mapa, cais, áreas, viagem) | sim (**hipótese** até o teste do mapa) | arquivos e blocos de dados do NA + ≈ 10 pontos de DLL | médio | alta |
| NPCs da cidade (conversa padrão, lojas) | sim | textos do NA; roteiros escritos por nós | médio | falas iguais; lojas e condições reconstruídas |
| História S3E04–S3E07 (53 linhas) | sim | 2.323 textos do NA com a estrutura no nome da chave | grande (volume) | falas e ordem iguais; recompensas e condições reconstruídas |
| Fases do EP6 (9) e batalhas do EP7 (7) | sim | mapas e monstros do NA; spawns escritos por nós | grande | cenário e monstros iguais; posições e drops reconstruídos |
| Mecânicas próprias dos chefes (Abominação, Dullahan, Eochaid) | sim, uma a uma | código nativo do NA, lido e refeito | muito grande (por chefe) | só com a etapa N95-8 |
| Sistemas só do NA em volta da cidade | não, sem o sistema | — | fora | ver seção 6 |

## 2. O que Berbhe é no NA (medido)

- **Mapas:** `t04.bsp` (42,2 MiB, 1.027 entidades) com as variantes `t04_halloween` e `t04_winter`; cais `lobby_multiplayer_berbe` e `_hall`. Formato VBSP 20 igual ao do 1.69, **menos** o lump de objetos estáticos: `sprp` versão 7 (80 bytes por objeto) contra versão 5/6 no 1.69 (76 bytes). O `3_23` do Dullahan, já importado, também é versão 7.
- **A cidade não tem NPCs no mapa.** Os prédios são gatilhos que disparam `enter_building berbe.{inn,bs,store,temple,bell,totown,squad}` e `cc_change_town_state`, o mesmo mecanismo que o `t03` (Malina) do 1.69 usa com `morvan.*`. Os NPCs são retratos: lista e lugar vêm de `scripts/npc_talk_menu.txt` (22 blocos de Berbhe).
- **Arquivos de dados com o bloco `berbe`**, todos com a estrutura que o 1.69 já lê para Malina: `scripts/section_data2.txt` (mapa por estação, 19 áreas com teleportes), `maps/townmap/town_map.txt`, `scripts/building_signboards.txt`, `scripts/page_menu.txt`, `scripts/npc_talk_menu.txt`. Exceção: `scripts/lobby_data.txt` tem raízes diferentes (NA `season3`…, 1.69 `combat`/`expedition`) e precisa de adaptação.
- **Tamanho da cidade:** 266 arquivos, 277,9 MiB que o 1.69 original não tem (5 BSPs = 199,6 MiB; dependências dos mapas 190 arquivos, 51,3 MiB; 26 retratos; 8 imagens de carregamento; 18 ícones; 5 sons soltos de 17,3 MiB que hoje só estão em `C:\Windictus 2023\sound`). 11 modelos, todos v44; só 3 materiais `heroes_pbs`.
- **Peso na história:** `StoryLineInfo.Stage` = Berbe em 109 das 1.724 linhas do NA: 100 da história principal, do **S3E06 ao S4E02**, mais os Redeemers. S3E04 e S3E05 passam em Colhen; do S4E02 em diante, em Rocheste. Sem Berbhe, todo o trecho S3E06–S4E02 fica sem lugar.

## 3. Como o 1.69 trata uma cidade

### Cliente

- **Dados:** cada cidade é um bloco de `scripts/section_data2.txt` (`colhen`, `field1`, `rochest`, `morvan`; o NA acrescenta `berbe` e `guildhouse`). O bloco dá o BSP por estação e as áreas. O `client.dll` só tem a *string* `t01.bsp`; `t02` e `t03` vêm desse arquivo.
- **Código fixo por cidade:** pouco. O `client.dll` 1.69 tem 14 referências a `morvan`, 8 a `rochest`, 11 a `colhen`. O NA tem 5 referências a `berbe`, 1 a `Berbe` (diálogo `SailingMapDialog`, que o 1.69 não tem), os eventos `EnterBerbeFromColhen`/`EnterBerbeFromRochest` e os comandos `cc_enter_berbe_from_colhen`/`_rochest`.
- **A viagem para Malina** é um estado mínimo: o comando `cc_enter_morvan_from_colhen` posta o evento `EnterMorvanFromColhen`; o estado de transição chama "definir cidade atual" com `"morvan"` e devolve o estado comum de cidade (`0x11`), que carrega o mapa do bloco de dados. Não existe classe de estado própria de Malina nem de Rocheste (só Colhen e o campo de Rocheste têm classes).

Pontos que Berbhe tocaria (leitura por trechos; cada um pede leitura completa antes da correção):

| Onde (1.69) | O que faz | Para Berbhe |
|---|---|---|
| `client.dll` `0x3852ef80` | estado de transição: cidade atual = `"morvan"` | destino novo (desvio que lê o nome de uma variável, ou estado copiado) |
| `client.dll` `0x3852eff0`–`0x3852f030`, registro em `0x38aa5fff`… | eventos e comandos `cc_enter_*morvan*` | comandos `cc_enter_berbe_from_colhen`/`_rochest` e a volta |
| `client.dll` `0x3840d060` | monta `cc_enter_%s_from_colhen/rochest` comparando o destino com `rochest`, `rochest_field`, `morvan` | aceitar `berbe` |
| `client.dll` `0x388a2bc0` | tabela de nomes de cidade (no NA: + `berbe`) | entrada nova |
| `client.dll` `0x382cc730` | escolhe o mapa do cais (`lobby_multiplayer_morvan`) | `lobby_multiplayer_berbe` |
| `client.dll` lista de barcos e câmera (2 pontos com `berbe` no NA) | consulta de barcos e ajuste ao entrar na cidade | avaliar |
| `client.dll` demais referências a `morvan` (7, em diálogos do barco: `ShipListDialog.isSeason2`, `CreateShipDialog.arrangeDifficultyS2`…) | Malina = Temporada 2 | nada: Berbhe cai no ramo da Temporada 3 (**hipótese**) |
| `engine.dll` `0x420e68e0`, `0x420ec180` | lista de mapas de cais conhecidos | entrada nova (mudança no `engine.dll` pede remontar a árvore do servidor) |
| `server.dll` | só `colhen` e `rochest` (1 referência cada) | provavelmente nada |

É o mesmo tipo de trabalho do roteamento de classe da Delia e da Miri (`patch_class_routing.py`: seção nova, desvios, despacho), em escala menor.

### Servidor

- **Não existe tabela de cidade nem de NPC.** Um prédio existe quando um roteiro padrão (`Data/XML`, lista em `NpcTalkInfo.xml`) põe um NPC nele (`morvan.pub`, `rochest.castle`). Contagens 1.69 (Colhen / Rocheste / Malina): prédios 13 / 17 / 34, NPCs com roteiro padrão 46 / 26 / 39, lojas abertas 85 / 37 / 36.
- **Quem escolhe o mapa é o cliente.** O servidor recebe `EnterRegion(código)` e devolve o código no login; o Rust já grava qualquer código diferente de 1. `StoryLineInfo.Stage` não é lido pelo servidor.
- **Canal da cidade:** `Data/MapPartition/<bsp>_partition.dat`. O cliente NA traz `maps/partition/t04_partition.dat` no formato do servidor (7 dos 8 arquivos do servidor 1.69 são idênticos byte a byte aos do NA), então o de Berbhe é cópia.
- **Rust:** mudanças pequenas — `minimum_assets.rs:401` exige exatamente 8 arquivos de partição; listas de lugar do painel (`export_panel_catalog.py:59`, `Shops.tsx:202`); `npc_script.rs:320` só se existir um `endtalk_berbe`.
- **A lacuna real é de ferramenta:** `export_npc_scripts.py` só lê roteiros da pasta original do servidor, e `stage_imports.py` não leva `StoryLineInfo`/`StoryGoalInfo` nem XML. Falta uma camada de adição para roteiros padrão, roteiros de história e linhas de história (Python, sem Rust).

## 4. História: o que dá para gerar e o que precisa ser escrito

- O NA tem **2.323 textos** de S3E04–S3E07 com a estrutura no nome da chave: `HEROES_STORYLINE_<linha>_XML_PHASE_<fase>_TALK_<npc>_<n>[_<quem fala>|_BTN]` e `_GOAL_<n>`. Mais 614 linhas de `StoryGoalInfo` (`talk_to` 165, `QuestClear` 31, `has_item` 12…).
- Nos 21 roteiros da Temporada 3 do 1.69 que usam chaves, todo conjunto de botões tem um botão só (112 de 112) e o `StoryGoalInfo` bate com o XML. Logo a ordem das chaves dá a árvore do diálogo: **o esqueleto pode ser gerado por programa** (fases, objetivos, falas, troca de NPC, botões, conclusão, revelação da linha seguinte, evento de fase concluída).
- **O que não vem no cliente e tem de ser escrito ou inferido:** cadeia `start_storyline`, `give_quest`, dar/tirar item, fundos de tela, `story_sector`, ramos `If`/`Switch`, presença de NPC, recompensas. Estimativa: ≈ 7.200 elementos de XML no total, dos quais ≈ 470 comandos de autoria (≈ 120 nas 20 linhas de Colhen, ≈ 350 nas 33 de Berbhe).
- **Conversa padrão dos NPCs de Berbhe:** 384 textos de 23 NPCs no NA → ≈ 22 roteiros padrão (≈ 1.700 linhas). Qual texto é saudação, conversa ou loja não está codificado; segue o molde dos NPCs de Malina.
- **Lojas:** o banco do NA não tem loja com nome de NPC de Berbhe (só `SUICIDESQUAD_Shop`). Qual loja cada NPC abre era roteiro do servidor do NA: escolha nossa (Ceara e Brynn com as lojas que já têm; ferreiro e loja geral pelos moldes de Rocheste).
- **NPCs:** Ceara, Marrec, Brynn, Meer, Ruderek e Ronaun existem no 1.69; Caithleann, Machina, Gertrud, Reshau, Romu, Remu, Jornin e Enok não (retratos e textos vêm do NA; não há modelo a trazer).

### Como ficou (22/12/2026)

- **Correção do estudo:** a cadeia das histórias, a entrega de missões e a presença dos NPCs **vêm** no cliente NA, na tabela `StoryLineSkipGroupInfo` (227 linhas do EP3 ao EP7). Só foi preciso deduzir: a ordem das falas revisadas (pela releitura), itens dados e tirados no meio da conversa, e quando começam as três histórias paralelas `S3E07_S01`, `S02` e `S04`.
- **54 histórias:** EP3 (4, roteiros refeitos), EP4 (8), EP5 (8), EP6 (11 principais e 7 paralelas), EP7 (9 e 5), e duas ocultas de presença: Gertrud aparece no `S3E06_M04`; Ruderek, Ronaun, Ceara, Meer, Brynn e Enok chegam entre o `S3E07_M02` e o `M06`, como no NA. Antes apareciam desde o começo.
- **Batalhas puladas por ainda não terem setores:** 4 do EP4, 4 do EP5 e 9 do EP6. A história segue sem elas; quando cada uma ganhar setores, rodar o gerador as devolve ao lugar.
- **Diferenças do NA:** a ligação do fim do EP6 com o EP7 é direta (o interlúdio `S3EX01` não tem batalhas aqui); as cenas depois das batalhas passam na cidade, em fundo preto, como o 1.69 faz para quem perdeu a cena; Cichol, os prédios vazios de Berbhe e o roubo do livro falam por um NPC do mesmo prédio; os títulos 420991–420994 e 421065 não existem no 1.69 e não são dados; a loja/quadro continuam os do BB-3. Fora: `S3E05_S01_Bryn_Support`, `S3E06_Goodbye_Berbhe` (os moradores ficam sempre) e `S3E06_S07_Want_Inn` (desligada no próprio NA).

## 5. Fases e chefes

Inventário completo em [s3-ep6-berbhe-abominacao.md](s3-ep6-berbhe-abominacao.md) e [s3-ep7-donegal-dullahan.md](s3-ep7-donegal-dullahan.md). O que muda com Berbhe é só o lugar de onde se embarca; o resto continua como já descrito:

- EP6: 9 fases em 12 mapas (`3_20a`–`3_20k`, `3_21`); EP7: 7 batalhas livres já importadas e ocultas. **Setores, spawns e drops não vêm no cliente NA**: são reconstruídos pelos pontos dos BSPs, uma fase por etapa (N95-7).
- Classes nativas que o 1.69 não tem (`npc_habitant`, `npc_morbus`, `npc_deathfreeze`, `npc_priest`, `npc_dullahan`): classe substituta primeiro (já feito para o EP7), mecânicas próprias na N95-8, lendo o código do NA. Os DLLs de 32 bits do NA não estão mais em `F:\Games\vindictus` (a pasta `appdata` saiu); restam os de 64 bits em `.cache/bin_x64`, que servem para ler a lógica.

## 6. Limites de fidelidade

- **Não recuperável do cliente:** roteiros de servidor do NA (condições exatas, recompensas, lojas dos NPCs), posições de spawn, pesos de drop. Tudo isso é reconstrução pelo molde do 1.69 e pelos textos.
- **Sistemas só do NA que ficam fora** (o cliente 1.69 não os lê): esquadrão suicida/Redeemers (de `berbe.squad` só a figura e as três histórias dela entraram, N95-11), pergaminho de teleporte, repetição e pulo de história, caminhada automática até o prédio (`BuildingNodeInfo`), mapa de navegação (`SailingMapDialog`), prévia de cidade. A viagem usa o mecanismo do 1.69 (ícone de balsa no mapa da cidade, como Malina).
- **Interface:** a lista de histórias do 1.69 (`StoryLineList.gfx`) só tem as abas Colhen/Rocheste/Malina, e os ícones `berbe_bell`/`berbe_squad` não existem no `MapAreaDialog.gfx`/`Minimap.gfx`. Ou se troca o GFX pelo do NA (**hipótese**: compatível), ou as linhas de Berbhe aparecem numa aba existente e os ícones usam os que o 1.69 tem.

## 7. Riscos e os testes baratos que decidem

| # | Dúvida | Teste | Custo |
|---|---|---|---|
| T1 | O motor 1.69 carrega um BSP do NA com `sprp` v7 e as classes `object_clip`/`town_interaction`? | **Respondido em 21/12/2026: não.** O cliente fechou em `maps/t04.bsp` (modelo nulo no carregador de objetos estáticos): o motor lê 60 bytes por entrada e o v7 tem 64 | feito |
| T1b | Converter o lump | **Feito em 21/12/2026:** `static_props_as_169` no preparador (corta os bytes a mais de cada entrada, versão 6); os mapas do EP5/EP7 foram preparados de novo. Falta o cliente confirmar (BB-2) | feito |
| T2 | O cliente aceita uma quarta cidade por dados + desvio? Que código de região ele manda? | bloco `berbe` + desvio no estado de transição; entrar, sair, relogar | médio |
| T3 | A lista de histórias aceita `Stage` = Berbe? Prédio `berbe.*` desconhecido abre conversa? | uma linha de história e um NPC padrão de teste | pequeno |
| T4 | Mapa do cais novo no `engine.dll` | entrada nova na lista, ou embarque provisório pelo cais de Rocheste | pequeno |
| T5 | Memória do cliente de 32 bits | medir o processo em Berbhe (o `t04` tem o tamanho do `t03`) | pequeno |

## 8. Plano em etapas (trilha BB) e custo

Cada etapa termina num teste de cliente; a seguinte só começa com a anterior aceita.

| Etapa | Entrega | Tamanho | Depende de |
|---|---|---|---|
| BB-1 | T1: `t04` carrega no 1.69. **Jogado em 21/12/2026: falhou** (lump de objetos estáticos v7); conversor feito | pequeno | — |
| BB-2 | **Primeiro corte preparado em 21/12/2026** ([BB-berbhe.md](../../client-tests/BB-berbhe.md)); **no cliente distribuído (v4) desde 25/12/2026**, por decisão do operador: conteúdo `s3-berbhe-town` (até então o teste de laboratório `lab-berbhe-town`: mapa convertido, bloco `berbe`, falas), `patch_town_routing.py` na cadeia da v4 (comando `cc_enter_berbe_from_colhen` pelo caminho de Malina, região 4) o barqueiro de Colhen com a escolha Malina/Berbhe e o NPC de viagem de Berbhe, que volta a Colhen (`scripts/content/npc_script_additions.py`). Falta para fechar a etapa: cidade jogável: arquivos (≈ 278 MiB), blocos de dados, roteamento nos DLLs, partição no servidor; entrar por Colhen e Rocheste, andar, prédios, sair, relogar em Berbhe | médio (comparável ao roteamento de uma classe) | BB-1 |
| BB-3 | **Primeiro corte preparado em 22/12/2026** (depois do relato do BB-2: chão em *wireframe*, estalagem fechando o cliente, quadro sem regiões, sem NPCs; causas em [BB-berbhe.md](../../client-tests/BB-berbhe.md)): roteiro padrão de 11 NPCs com as falas do NA (`npc_script_additions.py`, `BERBHE_NPCS`), 28 retratos, mapa da cidade, cais e quadro de missões pelos de Colhen (`patch_town_routing.py`, `lobby_data.txt`). Lojas escolhidas por nós (forja de Malina, loja de Rocheste, loja de viagem de Malina). Falta: NPCs de história por progresso, Gertrud/Reshau/Enok, Redeemers, lojas próprias | médio | BB-2 |
| BB-4 | **Feito em 22/12/2026**, cliente pendente: gerador (`scripts/content/story_lines.py`) + S3E04 e S3E05, e o S3E03 do 1.69, que estava quebrado (`S3E03_M01` ia para uma fase inexistente; os outros três em coreano) | médio | — |
| BB-5 | **História feita em 22/12/2026** (18 linhas em Berbhe), cliente pendente. Faltam as 9 fases do EP6, uma por etapa, e a Abominação em classe substituta; até lá a história passa por cima das batalhas do EP4, EP5 e EP6 | grande | BB-3, BB-4 |
| BB-6 | **História feita em 22/12/2026** (14 linhas), cliente pendente; pede as 7 batalhas de Donegal (N95-7) e a raid do Dullahan | grande | BB-5 |
| BB-7 | Mecânicas próprias (N95-8), um chefe por vez | muito grande | cada chefe jogável |
| depois | S3E08–S4E02 (67 linhas que também passam em Berbhe) reusam a cidade e o gerador | — | BB-6 |

- **Ordem de grandeza:** BB-1 a BB-3 são poucas etapas com um ponto de risco (T1/T2). BB-4 a BB-6 são volume: 53 roteiros gerados e revisados, 16 fases com spawns escritos. BB-7 é o item mais caro e independente da cidade.
- **Download para os jogadores:** ≈ 278 MiB da cidade mais o EP6 (≈ 640 MiB de mapas, monstros e itens), antes da compressão de texturas no padrão do projeto.
- **Multijogador:** ver outros jogadores em Berbhe usa o canal de cidade do B5, ainda sem aceite no cliente; sozinho já funciona (partição desconhecida entra com o jogador só).

## 9. Decisões do operador

1. **D-N95-H:** com este estudo a opção (b), Berbhe como cidade, passa a ser a recomendada no lugar de "NPCs do 1.69". Confirmar para registrar.
2. **Cópia:** a autorização de 19/12 cobre os arquivos do EP5 ao EP7; a cidade (`t04*`, cais, retratos, sons de `C:\Windictus 2023`) precisa ser incluída nela.
3. **Por onde começar:** BB-1 (teste do mapa, decide o risco maior) e BB-4 (história de Colhen, sem dependência) podem andar em paralelo.
