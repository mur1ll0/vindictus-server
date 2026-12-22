# Migração Vindictus .NET → Rust — roadmap vivo

Atualizado em 09/11/2026. Este arquivo é a memória de trabalho do projeto: o que já foi feito (checklist curto) e o que falta fazer. Os registros detalhados de cada sessão (relatos, causas, comandos, logs, hashes) ficam em `docs/history/session-log.md`, que só recebe acréscimos e não deve ser lido inteiro (ver `AGENTS.md`). A ordem de trabalho e as regras dos blocos estão em `docs/playable-game-roadmap.md`.

## Objetivo e critério de conclusão

Migrar os serviços antigos e as regras de jogo para Rust, executáveis em Docker, compatíveis com o cliente legado 1.69 EN. Conclusão exige login pelo jogo, personagem, inventário, lobby, batalha, recompensa, reconexão e persistência verificados no cliente. Infraestrutura saudável e C# descompilado não significam migração concluída.

Migração completa: **NÃO CONCLUÍDA**.

## Estado atual

- Blocos B0–B5 fechados no código (último gate completo: B5, 20/12/2026 — 720 Rust, 345 PostgreSQL em lotes, 7+64 Python, smoke Docker PASS). Só o B0 tem aceite completo no cliente.
- Bloco atual: nenhum novo; **B5** fechado no código em 20/12, aguardando a sessão de cliente pelo `docs/client-tests/B5-gate.md`. Pets (P1–P6) adiantados a pedido do operador, sem teste no cliente.
- Trilha paralela de classes novas: Delia (classe 10) e Miri (classe 11, conteúdo do NA) jogáveis e criáveis pela grade (`docs/future/miri-class-port.md`).
- Laboratório: `docker compose` (`game`, `server`, PostgreSQL) e cópia do cliente em `.cache/play-client` (`start-lab.bat`, conta `lab169_a`).

## Próxima ação retomável

0. Trilha N95 (nível 95): **parado no operador** — sessão de cliente pelo roteiro `docs/client-tests/N95-nivel-95.md`, N95-2a aprovado em 20/12 (Eochaid nasce e luta); próximos: drops do Eochaid e do Lugh (N95-2a/2b), nível 91 (N95-5a) e raid do Dullahan pelo quadro (checkpoint do `3_23`); camada ligada pelo marcador `.cache/private-content/stage-imports/enabled`. N95-6b (21/12, equipamento da Abominação, do Dullahan e do Eochaid, Combine Craft e receitas) aplicado na cópia e nos perfis (versão 20); o rascunho da versão 8 do cliente foi gerado de novo com ele (linha 0d). Trilha BB (Berbhe, `02-berbhe-cidade-e-historia.md`) aceita pelo operador em 21/12. BB-1 jogado em 21/12: o cliente fechou no `t04.bsp` (lump de objetos estáticos v7 do NA; o motor 1.69 lê entradas de 60 bytes); o preparador agora converte o lump (`static_props_as_169`) e segue os arquivos citados nas entidades; EP5, EP7 e Berbhe preparados de novo e aplicados na cópia. BB-2, primeiro corte, na cópia e no servidor de laboratório: teste `lab-berbhe-town` (bloco `berbe`, `t04.bsp` convertido), `patch_town_routing.py` no `client.dll` da cópia (`cc_enter_berbe_from_colhen`, região 4) o barqueiro de Colhen com a escolha Malina/Berbhe e o NPC de viagem de Berbhe (`TELEPORT_BERBE` em `berbe.totown`, volta a Colhen) em `npc_script_additions.py` (marcador `.cache/private-content/stage-imports/berbhe-town`). BB-2 jogado em 21/12: a viagem e o mapa funcionaram; chão em *wireframe*, estalagem fechando o cliente, quadro de missões sem regiões e sem NPCs. Corrigido em 22/12 (BB-3, primeiro corte): o preparador segue os arquivos embutidos no BSP e converte o estado `t04_inn`; 11 NPCs com roteiro padrão, retratos, mapa da cidade; quadro e cais de Colhen em Berbhe (`patch_town_routing.py`, `client.dll` da cópia `2bf43576…`). **Parado no operador:** jogar o BB-3 de `docs/client-tests/BB-berbhe.md`.
0a. Relato Mirilab (19/12): carga (peso) pela classe e nível da personagem corrigida para todas as classes (B3 PW1, `base_loads` em `npc-scripts.json`); Draker Mastery: rank 9 liberado (decisão D-MP1 do operador, 19/12; ranks 10–12 fechados como `Disable` desde 22/12, depois do relato do ícone "?" no rank 9), cliente C4 MP1; tier (azul/roxo/laranja) e refino das peças nível 90: Combine Craft completo decidido pelo operador em 19/12 (`docs/future/combine-craft.md`), CC1, CC1b (tier no tooltip do painel), CC2 (refino no ferreiro do jogo, partes devolvidas na quebra) e CC3 (partes como itens, `VARIABLESTAT` sorteado) , CC4 (combinação no NPC, mensagens 30/32) , CC5 (troca de parte e extração, 31/64/65), CC6a (habilidades na entrada da fase) e CC6b (bônus de drop por habilidade em prop nomeado, `npc-scripts.json` com `abilities`/`quest_groups`) feitos em 19–20/12; CC6c (coleta `GatheringProcessor` com o bônus na coleta, inclusive de outro jogador da party pelo hub, roteiro B5 MP9) também em 20/12; Combine Craft completo; cliente B3 CC1–CC6c. Perfis republicados e Docker reconstruído em 19/12 (inclui o `d54c48d` da N95, cujo refresh das 22:04 tinha falhado).
0c. Relato MiriLab (20/12): Bracelet Crafting recusava a `bracelet_gold` (pulseira criada sem `GEMSTONEINFO`). BR1 feito: slots sorteados na criação, combinação/troca/rollback de gemas (mensagens 33/34/27), `GS_<slot>` no `Item.Stat`, `item-enhance.json` formato 10; pulseira da MiriLab reparada. BR1b (20/12, decisão do operador): cores dos slots sorteadas por slot e repetíveis (`docs/content-tuning.md`), slots no tooltip do painel, pulseiras existentes resorteadas; BR1c: cada pulseira de um mesmo pedido ("dar 10") sorteia os seus slots. IR1 (20/12, aceito no painel): o painel remove um item pelo ID (itens com atributos ou que expiram; a remoção por classe recusava as pulseiras). **Parado no operador:** B3 BR1 no cliente.
0d. Relato MiriLab 21/12 (raid do Eochaid): GG1 Goddess's Grace na fase (compra direta 252 → uso 251, resultado 253; `minimum_goddess.rs`), N95-2d infecção do Eochaid sai pela animação e baús de gancho ligados com ela (`eochaid_fixes.py`, camada de conteúdo; mecânicas nativas na N95-8), MI46 Dragon Knight sem o estado de armadura quebrada (`patch_class_routing.py`; `server.dll` v3 `c5b976ab…`, v4 `ac80b5eb…`). Aplicado na cópia de laboratório (`server.dll` `ac80b5eb…`, pacotes do Eochaid) e Docker reconstruído em 21/12. Rascunho da versão 8 do cliente gerado de novo em 21/12 depois do N95-6b (texturas no padrão DXT, estas correções e o equipamento dos chefes: `bin/server.dll`, `sql/heroes.db3` e 104 pacotes, ≈ 1.202 MB, 11 pacotes removidos; gerado outra vez em 22/12 com os materiais embutidos dos mapas e os ranks fechados da Draker Mastery, já com os mapas do EP5/EP7 convertidos para o formato de objetos estáticos do 1.69; igual à cópia de laboratório fora os itens de teste e o teste de laboratório de Berbhe). **Parado no operador:** roteiros B3 GG1, N95-2d, N95-6b, C4 MI46 e MT1 na cópia de laboratório; depois painel → Versões do cliente → "Publicar a versão 8" e o LV15.
0b. **Gate do B5 verde (20/12): parado no operador** — sessão de gameplay pelo índice `docs/client-tests/B5-gate.md` (ordem entre os roteiros do B5); falhas relatadas viram correções do B5.
1. Rebuild do Docker (`COMPOSE_PARALLEL_LIMIT=1 docker compose build`, depois `docker compose up -d --wait`) e sessão de cliente do operador pelo roteiro `docs/client-tests/B5-pets.md` (checkpoints P3 e P6).
2. Miri: aceita no cliente em 02/11/2026 (combate, grade e customização MG1–MG4, teclas da Delia regravadas MI45; `docs/future/miri-class-port.md`); branch `feat/miri-class` no `main`. Pendentes no cliente: B4 I3 (modelo substituto pelo painel, MG6), MI1–MI3 e MI30–MI36 sem relato isolado.
   - B2 RL1 (do ramo do `engine.dll`): rodar no cliente (barco sem trava; `engine.dll` do laboratório já com o patch).
3. Launcher: login pelo launcher aceito (LA0, LA2, LA4, LA5); D-L6 feito em 07/11 (só ticket; nome digitado com `typed_login` no perfil privado; entra em vigor no próximo rebuild do Docker). Versões em camadas feitas em 07/11: receita `scripts/client/build_client_version.py` (v1/v2/v3 em `.cache/client-versions/`, hard links somente leitura entre versões), v3 igual à cópia de laboratório menos os itens de teste (`compare_client_version.py`); roteiro LV1–LV3 em `docs/client-tests/L-launcher.md`. L1 feito em 07/11: `crates/client-dist`, `client-dist keygen|publish|verify|serve`, serviço `updates` no compose (porta 8090; sobe no próximo rebuild do Docker), v1–v3 publicadas em `.cache/client-dist` (chave em `.cache/client-dist-keys`), tamanhos reais ≈ 12 % acima do estudo. L2 feito em 07/11 (deltas; v1→v2 5,7 MB, v2→v3 1,9 GB). L3 feito em 07/11 (instalar, atualizar com deltas, verificar e reparar; remoção dos arquivos que saem de uma versão). L4 concluído (D-L6). L5 feito em 07/11: página "Versões do cliente" (mínima, retirada, notícias em PostgreSQL, auditoria), `news.json` assinado e autoatualização do launcher 0.2.0; Docker reconstruído com o `updates` (8090). Rede de casa em 07/11 (decisão do operador): `PUBLISH_ADDRESS=0.0.0.0`, `PUBLIC_HOST=192.168.1.13`, endereços anunciados pelo jogo, launcher 0.3.0 grava no cliente o host do servidor de atualização (pedido de 08/11; versão publicada continua genérica), publicação de conteúdo em versão nova por `scripts/dev/publish-client-version.ps1`, pacote do launcher (`scripts/dev/package-launcher.ps1`) e firewall (`scripts/dev/open-firewall.ps1`, como administrador). Roteiros LV1–LV9 em `docs/client-tests/L-launcher.md` pendentes no cliente. Cliente no servidor em 08/11 (`game-launcher.md` 4.10; decisões do operador: importação por comando, pasta montada como no pw-universal, rascunho + botão, pasta sem estado obrigada): versão N+1 = N + arquivos do rascunho pelo painel (sem montar o cliente), serviço `client-builder` (receita Python no contêiner) e atualização obrigatória no launcher 0.4.0 (commit `8b1a4f8`; Docker reconstruído e no ar com o `client-builder`). Importação única feita em 08/11 (árvore do servidor em `.cache/client-server`). "Gerar a partir do conteúdo" em 08/11: banco em cópia local e comparado por conteúdo, ≈ 4 min em vez de 74, rascunho sem `heroes.db3` espúrio (vazio). **Parado no operador:** roteiro LV11–LV13 (launcher 0.4.0 publicado em 08/11; pacote em `.cache/launcher-package`). Depois, o gate L6. Risco anotado: o servidor ainda não restringe classes pela versão do cliente (v1/v2 com personagens Delia/Miri). Versão 4 em 08/11: `BlackCipher/` volta ao cliente (o `NGClient.aes` exige; instalação limpa recusava abrir o jogo), LV10 pendente. Camada 4 da receita em 20/12 (v3 + conteúdo do nível 95 e os patches `patch_quest_districts.py`/`patch_npc_entities.py`; `--raise-layer`, `game-launcher.md` 4.7 e 4.10): árvore do servidor na camada 4; versão 7 publicada pelo operador em 20/12 (175 arquivos, ≈ 749 MB, igual à cópia de laboratório fora os itens de teste). **Parado no operador:** LV14 (atualizar pelo launcher e jogar).
4. B5 multijogador implementado (MP1–MP7): sessão de cliente do operador pelo roteiro `docs/client-tests/B5-multijogador.md` (duas contas, dois clientes; Docker já reconstruído). Depois, os sistemas restantes do B5.
5. B5 correio implementado em 03/11 (ciclo completo e GiveItem ForceMail): sessão de cliente pelo roteiro `docs/client-tests/B5-correio.md` (duas personagens; Docker reconstruído).
6. B5 mercado implementado em 03/11: sessão de cliente pelo roteiro `docs/client-tests/B5-marketplace.md` (duas contas; Docker reconstruído). Depois, o próximo sistema restante do B5.
7. B5 eventos: drops de chefe, BoostEvent, histórias por período, lojas de cupom, metas coletivas, agenda, descrição no painel e collabs SAO/Fairy Tail feitos em 03/11; em 05/11 roupas dos collabs por corpo, troca no Kirito/Makarov e mercado automático equilibrado com pergaminhos e abas Delia/Miri; sessão de cliente pelos roteiros `docs/client-tests/B5-eventos.md` (EV1–EV13) e `B5-marketplace.md` (MK12). Texturas próprias e ícones (oficiais do NA) das roupas Fairy Tail em 06/11, revistos depois do relato de peças brancas (`fairytail_textures.py`, roteiro EV14 com o diagnóstico; cópia do cliente atualizada). Relato MiriLab 08/11 corrigido só no servidor: `titlescroll_` (AcquireTitle) e caixas-pacote V2 só do NA no `random-item.json`; roteiro EV15.
8. B5 social/PvP (`docs/social-systems.md`): SO1, SO2, G1–G5, RK1–RK3 feitos em 04/11; PV1, G6a–G6f, carruagem, I-S3 e o pré-gate em 05/11. D-S2 confirmada no cliente em 06/11 (Arena hospedada por jogador): PV2a–PV4, chat e registro de party no PvP com trava de party, ajustes de PvP no painel, G7 e G8 feitos em 06/11. D-S1 (Messenger próprio em Rust): MS1–MS5 feitos em 06–07/11. **Gate do B5 social em 07/11: verde** (verify sem avisos, 656 Rust, 7+62 Python, PostgreSQL 334 testes em 5 lotes, smoke Docker). RK4 (categorias restantes do ranking) em 07/11 depois do gate, testes focados; entra no mesmo roteiro (rebuild do Docker antes da sessão). Relato de dois computadores em 08/11 corrigido (entrada CH do roteiro): o canal agora manda a tabela de tipos ao conectar (ninguém se via), chat do canal (`Chat` → `NotifyChat`) e o Messenger autenticado pelo ticket do launcher (`nmcogame.dll` novo; publicar versão do cliente). Relato de 09/11: Add Friend sem efeito — o login do jogo nunca guardava o passaporte para o messenger (lia `accepted_identity()` antes da aceitação das políticas); corrigido, com diagnósticos mantidos. Character Info do menu do jogador (`QueryCharacterViewInfo` 422 → `CharacterViewInfo` 595) implementado; fixture do oráculo C# dessa mensagem pendente. CI aceito no cliente em 09/11. AM2: amizade criada no servidor, mas sem caixa nem lista — o engine com `NGM_disable` não registra a janela de eventos (0x1002); `nmcogame.dll` nova posta na janela do jogo (0x8001). Versão 6 do cliente publicada em 09/11 (só a `nmcogame.dll` nova); com ela, "Character login failed": o servidor agora atende o usuário virtual (LoginVirtual/GetMyVirtualUserList, `messenger-protocol.md` §2.6). AM4 e AM5 aceitos em 09–10/11 (lista, aceite e remoção). Whisper congelava o jogo: deadlock no hub do messenger ao abrir a sessão de chat, corrigido em 10/11. O `game` limpa marcas `is_connected` velhas ao subir (seleção recusada depois de reiniciar com personagens no jogo). WH2 em 11/11: quem pede o Whisper não abria a sessão (o engine não guarda a chave da resposta de 0xa00b); o servidor manda 0xa001 aos dois lados (§2.5). **Parado no operador:** repetir WH. Depois sessão de gameplay pelo roteiro completo `docs/client-tests/B5-social.md` (dois clientes; publicar as portas fora do loopback é decisão de distribuição do operador).
   - Gates: a suíte PostgreSQL só roda em lotes num banco recriado por lote (o tmpfs enche); script local `.cache/b5-final-gate-pg.ps1` (lotes minimum, character, user, fiona e o resto).

## Aguardando o operador

| Roteiro | Situação |
|---|---|
| `docs/client-tests/B1-cidade.md` + `B2-fases.md` | Nenhuma entrada testada formalmente (missões já jogadas em sessões de diagnóstico de 22/10). RL1 (barco repetido sem trava, 31/10; patch `patch_engine_iocp_sign.py` já aplicado). RO (Rochester, 08/11: fala de story sector, cena de chegada uma vez, Gwynn, região no relogin). |
| `docs/client-tests/B3-equipamento.md` | Nenhuma entrada testada (inclui DY1, ampola de tintura, PW1 peso, CC1 tier/refino das peças nível 90, BR1 Bracelet Crafting e GG1 Goddess's Grace na fase). |
| `docs/client-tests/B4-painel.md` | B4.2-L aceito; demais pendentes (inclui I2 editor de itens, I3 modelo substituto, P3 progressão, S1–S3 exclusão de personagem). |
| `docs/client-tests/B5-gate.md` | Índice da sessão do B5 inteiro (gate de 20/12): preparação, ordem entre os roteiros abaixo e como relatar. |
| `docs/client-tests/B5-pets.md` | P1–P9 pendentes (P9: pets no Depot, 30/10). |
| `docs/client-tests/B5-multijogador.md` | MP1–MP7 pendentes (sessão única); requer duas contas e dois clientes (três para MP6). |
| `docs/client-tests/B5-correio.md` | CO1–CO11 pendentes; duas personagens (A nível ≥ 10). |
| `docs/client-tests/B5-marketplace.md` | MK1–MK11 pendentes; duas contas (o ouro é da conta). |
| `docs/client-tests/B5-eventos.md` | EV1–EV13 pendentes (chaves do painel, drops de chefe, BoostEvent, histórias por período, loja de cupom, descrição, meta coletiva, agenda, collabs SAO/Fairy Tail e troca das roupas). |
| `docs/client-tests/B5-social.md` | Roteiro completo no gate de 07/11 (preparação, ordem e relato); todas as entradas pendentes no cliente (dois clientes). |
| `docs/client-tests/C2-delia.md` | Aceito (D0–D23); D6 passou para o C3. |
| `docs/client-tests/C4-miri.md` | Aceito em 02/11 (combate, MG1–MG4, MI44, MI45); sem relato isolado MI1–MI3 e MI30–MI36; MI46 (segunda transformação) pendente. |
| `docs/client-tests/BB-berbhe.md` | BB-1 falhou em 21/12 (corrigido pela conversão do mapa); BB-2 parcial em 21/12 (viagem e mapa ok; quatro defeitos corrigidos em 22/12); BB-3 pendente (chão, prédios, NPCs, estalagem, quadro de missões, volta a Colhen). |
| `docs/client-tests/L-launcher.md` | LA0, LA2, LA4 e LA5 aceitos; LA3 coberto pelo LA4/LA5; LA1 dispensável; LV1–LV15 pendentes (versões montadas; instalar, verificar, "já tenho o cliente", notícias, autoatualização, página "Versões do cliente", outro PC, BlackCipher, atualização obrigatória, versão por arquivo pelo painel, importação única, versão 7 com o nível 95, versão 8 com texturas comprimidas e correções). |
| `docs/client-tests/C3-criacao.md` | Grade, customização, Create → estalagem → cidade aceitos em 30/10; faltam volta à seleção com a personagem criada pela grade, G3 e G5. |

Testes de cliente adiados do B0: aprender skill nova com ouro (B1.2), empilhar pilhas da mesma classe (B1.4 ou B2.6), usar consumível pela barra (B2.5).

Decisões pendentes:
- Launcher (`docs/future/game-launcher.md` §5): D-L5 assinatura do exe (D-L2, D-L3, D-L4 e D-L6 decididos em 03/11).
- Social/PvP (`docs/social-systems.md`, `docs/nexon-services-replacement.md`): D-S1 amigos (Messenger próprio recomendado), D-S2 PvP (host jogador recomendado, ou lançador próprio do DS); I-A4, I-P4 e I-P5 opcionais do operador.
- Customização: poses animadas e rotação dos atores da grade (opcional, comando `cc_create_character_selection_play_sequence` do NA).

## Blocos do roteiro

- [x] **B0** — personagem na cidade: inventário, equipamento, mover/empilhar, quickslots, AP/cápsula, skills. Aceito no cliente em 21/10/2026.
- [x] **B1** — cidade: ouro/GiveItem, LearnNewSkill, NPCs/diálogos, lojas (compra, venda, recompra, reparo), histórias e quests de cidade, usáveis. Gate 21/10/2026. Cliente pendente.
- [x] **B2** — fases e combate: EXP/level up, entrada em missão, relay ProudNet (27005), dungeons/setores, monstros, combate, drops, conclusão/recompensas, desistência/desconexão. Gate 22/10/2026. Cliente pendente (primeira missão completa já jogada em 22/10).
- [x] **B3** — atributos de item, Craft, Enhance, Enchant, slots, reparo completo, armazenamento, SkillEnhance, caixas RandomItem/V2, cash shop (CS1–CS10), VIP/VVIP, Sort, fontes termais. Gate 24/10/2026. Item 5 adiado. Cliente pendente.
- [x] **B4** — painel de administração (contas, personagens, itens, progressão, lojas, cash shop, ajustes ao vivo, conteúdo versionado com manutenção, mapas/canais), login do jogo por login/senha, nome livre, criação das 10 classes, relatório de extensões. Gate 27/10/2026. Cliente parcial.
- [x] **B5** — multijogador e sistemas restantes. Gate 20/12/2026. Cliente pendente (`docs/client-tests/B5-gate.md`); pendências abaixo.

### B2 — pendências conhecidas (recusadas ou ignoradas sem sucesso falso)

- Entrada e grupo: só missão solo. Recusadas: pesca, caça, torre, missões com item obrigatório ou limite de equipamento; moedas e pedras de bênção vazias; ReturnToShip (reiniciar) e CombatRejoinSystem inexistentes.
- Setores: sem AntiSectorSkip e sem diálogos de console de setor.
- Drops: baú do tesouro, mapas do tesouro, WeakPoint, HugeLucky (núcleos de história no B2 e de evento dos chefes no B5).
- Combate: MDRSystem só marcaria rankings (inexistentes); caixas alquímicas na barra recusadas.
- Conclusão: recompensas de troca de item (`slayer_stamp_limit>slayer_stamp`), CharacterRank, bônus de status/cafe/guilda/moedas/pedras, AddMicroPlayTime, contagem diária de quests grátis, OnEnterPhase das histórias; objetivo do sapo com regex não compilável.
- Progressão: AddGrowthLog, efeitos de guilda, títulos de rank; `take_item` de peça vestida recusado.
- Histórias: `select_vocation`, `complete_episode`/`give_title_by_episode`.
- Robustez: itens reservados de quem sai da missão vão para QueuedItem no original (StoreToQueuedItem não migrado; o QueuedItemController processa só linhas sem ItemID, B5 eventos).

### B3 — pendências

- [ ] Item 5: Combine Craft completo (`docs/future/combine-craft.md`; decisões de 19/12: femininas `Disable` liberadas só no painel, bônus máximo editável, habilidade escolhida no painel): CC1 partes pelo painel (19/12), CC1b tier no tooltip e CC2 refino no ferreiro com devolução de partes e CC3 partes como itens e CC4 combinação no NPC, CC5 troca/extração, CC6a habilidades na fase e CC6b bônus de drop por habilidade e CC6c coleta com bônus (20/12) feitos; falta o teste no cliente.
- [ ] Tingir peça com a ampola colorida (`DyeItemCashMessage`).
- [ ] Bracelet Crafting (BR1, 20/12): feito no servidor; falta o teste no cliente (`B3-equipamento.md` BR1).

### B5 — pendências

- [ ] Multijogador (`docs/multiplayer.md`, roteiro `docs/client-tests/B5-multijogador.md`): MP1 party na cidade, MP2 relay, MP3 navio/JoinShip e MP1–MP8 feitos (party, relay, navio, combate/loot por jogador com avisos para todos, saída/migração de host/reentrada inclusive do host, sair com o host, lista e navio de cidade, chat e pedido de professor); sessão de cliente única pendente.
- [ ] Sussurro e bloqueio (SO1/SO2 feitos 04/11), chat em grupo e amigos (SO3–SO4, `docs/social-systems.md`); amigos pelo Messenger próprio (D-S1).
- [ ] Guildas (G1–G5 feitos 04/11; G6 armazém, `docs/social-systems.md`).
- [ ] Ranking (RK1–RK3 feitos 04/11; RK4, categorias restantes da aba RANKINGS, 07/11) e PvP/arena (PV1 feito 05/11; PV2–PV4, `docs/social-systems.md`); modos do EU exigem o `srcds.exe` (D-S2).
- Trade direto não existe no 1.69 (o `TradeService` é o mercado, já feito).
- [x] Correio (03/11/2026): listar, ler, enviar, retirar, apagar, devolver, avisos, chegada/expiração e GiveItem ForceMail nas origens migradas (`docs/mail-reference.md`); cliente pendente. Correio de eventos e amizade depende desses sistemas.
- [ ] Eventos/UserCare: chaves de evento ligáveis no painel (extensão, 03/11; `docs/content-tuning.md`); drops de evento dos chefes (EventDropItemInfo, EV5), recompensas periódicas do BoostEvent (PeriodicEventInfo, EV6), histórias por período (StoryLinePeriodInfo, EV7) e lojas de cupom com limite de compra (CouponShopItemInfo, ShopBuyRestrict, EV8), 03/11; descrição de cada evento no painel (EV9); metas coletivas AllUserGoal com as janelas deslocadas para a publicação da chave (decisão de 03/11), entrega pelo QueuedItem (EV10); agenda de eventos com os 370 modelos EventTemplate, chaves `Chave[valor]` e `droptable mod/reset` (decisão de 03/11, EV11); collabs SAO e Fairy Tail completos para EU (filtros e pacotes no painel, chaves só de NPC, textos em inglês, roupas para todas as classes; EV12; cartela de bingo não migrada). Sem efeito: `freetoken` e `droptable` de pesca.
- [x] Pets P1–P6 (30/10/2026; cliente pendente; detalhes em `docs/future/pet-system.md`).
- [ ] Pets P7 (pets do NA, junto com a importação das classes) e pet de outro jogador (multijogador).
- [ ] Títulos/achievements restantes (títulos adquiridos e por ação de combate já feitos no B2).
- [x] Leilão/mercado (03/11/2026): registrar com taxa, buscar (categoria, nome, filtros, ordem, páginas), comprar parcial, cancelar, expirar e ouro/itens pelo correio; listagens automáticas do servidor no painel (extensão, Ajustes de jogo; sorteio por aba, preço de reserva e pergaminhos em 05/11), abas de armas da Delia e da Miri na cópia do cliente (`docs/marketplace.md`); cliente pendente.
- [ ] Cash shop e cosméticos restantes (Depot já funciona; peças de avatar equipáveis com visual pelo ExtraData em 07/11, sem esconder avatar nem AvatarSlotBonus).
- [ ] Paridade e aceite final (M23/M24).

## Trilhas paralelas

- Classes novas (`docs/future/new-classes.md`, `docs/future/delia-class-port.md`, skill `new-class-port`):
  - [x] Delia C2: classe 10 jogável (corpo, armas, guarda, condições, efeitos, Rose Crush, SP), aceita em 29/10.
  - [ ] Delia C3: criação pela grade do NA — falta volta à seleção, G3 e G5.
  - [ ] Miri: M0–M5 feitos; M7a–M7d no cliente (arma, estados, `_ex`, combate básico); M7e (pulos, descanso) e M7f (corrente) aplicados, MI9/MI10 pendentes; mecânicas aceitas no cliente em 02/11; grade MG1/MG2 jogadas, MG3 e MG4 aplicados (`docs/future/miri-creation-grid.md`), MG3/MG4 do C4 pendentes; falta o aceite; decisões de 30/10 (assets do NA, todas as mecânicas, `weapon_greatsword`, modelos v44).
- Conteúdo do NA que falta no 1.69 (`docs/future/na-content/`, estudo de 09/11, nada implementado):
  - [x] Inventário: 56 conteúdos (S3 EP5 ao S4 EP15, Redeemers, raids semanais, sistemas), um documento cada, gerados por `scripts/reverse/na_content_inventory.py`; método e bloqueios em `00-metodo-e-bloqueios.md`.
  - [ ] Nível 95 (Donegal e Dullahan), **em andamento** desde 19/12/2026: etapas N95-1 a N95-9 em `01-nivel-95-dullahan.md`, roteiro `docs/client-tests/N95-nivel-95.md`.
    - [x] N95-1 ferramentas (19/12): `scripts/client/stage_na_content.py` (arquivos e mapas do NA em `.cache/private-assets/content/<slug>`) e `scripts/content/stage_imports.py` (linhas do NA em `.cache/private-content/stage-imports`, linhas escritas em `scripts/content/stage_additions.json`; servidor por vistas, cliente só na cópia de laboratório).
    - [x] N95-2 Eochaid pelo caminho A (19/12): `scripts/client/patch_npc_entities.py` (seção `.hnpc` no `server.dll` da cópia: 6 entidades do NA sobre `CNPC_NormalMonster`), setor 15100 da raid no `3_19`, drops do Eochaid e do Lugh pelo molde da Regina; checkpoint de cliente N95-2a pendente.
    - [x] Teto 95 (19/12): `MaxLevel` 95 e `LevelUpExpInfo` 90–94 ligadas (`stage_additions.json`); cliente N95-5a pendente.
    - [x] EP7 no laboratório (19/12): arquivos e 15 mapas do NA preparados (1,05 GiB, `.cache/private-assets/content/s3-ep7-donegal-dullahan`) e aplicados na cópia do cliente; raid `quest_s3_ep7_dullahan` (setor 17100 no `3_23`, `QuestSet` 36 revelado, HP escalado pelo Lugh), 18 armas e escudos do Dullahan na loja do Ferghus (350.000), peças e materiais lv95, drops do Dullahan; batalhas livres importadas e ocultas (`S3EP7` desligada). Fora deste corte: armaduras, avatares, `underseal`/`truth`, mecânicas próprias (N95-8), setores das batalhas livres (N95-7), Berbhe, história, Combine Craft.
    - [x] Limite de viagens das raids (20/12): a progressão do painel não conta viagem de fase com `MaxPlayCount`; painel → Ajustes de jogo → Missões (`Event_PlayCount_Unlimited`, `Event_PlayCount_Plus`); cliente N95-2c pendente.
    - [x] N95-6b equipamento dos chefes (21/12, pedido do operador): Abominação (só itens, `s3-ep6-berbhe-abominacao`) com armas, escudos e placas para as 12 classes na loja do Ferghus; placas do Dullahan (`models/armor/devilsine`), armaduras de tecido e avatares dos dois; anéis do Dullahan e cintos da Abominação na Bryn; Combine Craft, receitas e lojas de craft das armas e placas (`stage_imports.py` `crafts`); Essência do Eochaid no drop (brinco da Bryn); cliente N95-6b pendente.
    - [ ] História e fases até o Dullahan (levantamento de 21/12, `01-nivel-95-dullahan.md` 12a): 7 batalhas livres (N95-7a–g), história S3E04–S3E07 (52 linhas, diálogos do `story_replay` do NA); **decisão do operador D-N95-H** (onde a história do EP6/EP7 acontece): o operador pediu em 21/12 a migração fiel com Berbhe; estudo em `docs/future/na-content/02-berbhe-cidade-e-historia.md` (viável: cidade é dado + ≈ 10 pontos de DLL; trilha BB-1…BB-7), falta confirmar o início.
    - Camada N95 ligada pelo marcador `.cache/private-content/stage-imports/enabled` (19/12): o bloqueio dos perfis era um objetivo de fase `_equal` sem `QuestInfo`, corrigido; perfis reexportados e `game` saudável.
    - [x] Padrão de texturas dos assets importados (21/12, decisão do operador depois da queda por memória no `3_19`): `scripts/client/texture_standard.py` (DXT1/DXT5, lado máximo 2048) no preparador de classe e de fase; Miri 3,24 → 0,70 GB em 276 texturas; cliente C4 MT1 pendente; reduzir para 1024² fica como passo seguinte se a memória voltar a apertar.
    - Ambiente: VS 2026 (18) + Windows SDK 10.0.26100 instalado em 19/12; `cargo` roda dentro do `vcvars64.bat` do VS 18.
    - Decisões do operador (19/12/2026, N95-0): copiar para o laboratório os arquivos do NA do EP5, EP6 e EP7 (fora do Git, `.cache/private-assets`); classe substituta primeiro, mecânicas próprias depois; Berbhe fora do primeiro corte (fases no quadro atual); teto 95; EP5 (Eochaid) como teste do método; armas por loja ou painel até o Combine Craft. Nada acima do nível 95.
- Recursos futuros do painel (`docs/playable-game-roadmap.md`, seção "Recursos futuros do painel"):
  - [x] Editor de itens (corte 1 aceito; I2 no cliente pendente; modelo substituto de item existente, I3 pendente).
  - [x] Busca por categoria, editor de refino/scrolls, progressão até um nível (inclui história principal; P3 no cliente pendente).
  - [x] Seleção de personagem: exclusão, cancelamento e ordem dos slots (S1–S3 no cliente pendentes).
  - [ ] Launcher do jogo: L0 feito; plano em `docs/future/game-launcher.md` §4–7 (versões 1 base/2 Delia/3 Miri, Windows 7, status do Docker). L-A: login direto para a seleção por `patch_client_launcher_login.py` (`-launcher_ticket`), LA0/LA2 aceitos. L4 adiantado: sessão do launcher (login e senha até fechar o launcher) e ticket de uso único, `scripts/dev/play.ps1`; LA3 pendente. Armazenamento decidido em 02/11 (`docs/future/client-distribution-storage.md`: v3 ≈ 10,96 GB de download, v2→v3 ≈ 1,82 GB, servidor ≈ 11 GB). Launcher Rust + Win32 (`tools/launcher`, exe win7 32 bits) feito em 03/11 com login, Jogar, Painel e Criar conta; instalar/atualizar pendentes. LA4: login e Jogar aceitos; Go Back e administrador corrigidos em 03/11 (ticket reutilizável pelo mesmo jogo, `RunAsInvoker`), LA5 aceito em 03/11 (sem administrador).
  - [ ] Editor de fases (depois do editor de itens).

## Etapas da migração integral (M01–M24)

Marcar [x] só com evidência fresca da etapa inteira.

- [x] M01 inventário dos binários · M02 descompilação 95/95 · M03 skills e arquitetura · M04 seis backups restaurados · M05 decisão SQL Server→PostgreSQL · M06 gate local · M07 Docker e smoke · M08 framing Devcat · M09 ISAAC · M10 inventário do cliente.
- [ ] M11 protocolo — parcial: framing/cifra, login, mensagens usadas por B0–B4 com fixtures do C#.
- [ ] M12 bootstrap do cliente — parcial: FeatureMatrix/EndPoint e cópia de laboratório funcionam.
- [ ] M13 autenticação — parcial: login por login/senha (B4.2b) e segunda senha; passport legado não.
- [ ] M14 dados legados — parcial: 29 usuários copiados; demais dados SQL Server não migrados.
- [ ] M15 personagens — parcial: criar (10 classes + Delia), listar, selecionar, excluir; transferência não.
- [ ] M16 inventário — parcial: B0/B1/B3; GetItemStat/conversões/rates incompletos.
- [ ] M17 conteúdo — parcial: perfis SQLite exportados para o que B0–B4 usam.
- [ ] M18 lobby/canais — parcial: cidade/movimento solo; grupos e chat não.
- [ ] M19 transporte de batalha — parcial: relay ProudNet solo (B2); trava do barco com memória alta corrigida no `engine.dll` do laboratório (RL1 no cliente pendente).
- [ ] M20 MicroPlay — parcial: missão solo (B2), pendências acima.
- [ ] M21 serviços adicionais — parcial: cash shop, armazenamento, correio e mercado (cliente pendente); trade direto, guild, rank não.
- [ ] M22 ferramentas operacionais — parcial: painel B4.
- [ ] M23 paridade completa.
- [ ] M24 aceite final com cliente.

## Dependências não resolvidas

- Código nativo não recuperável pelo ILSpy: NMLinkW, NMServer e componentes de rede/proteção.
- Regras SQL Server (procedures, tipos, collation) ainda não convertidas além do que os blocos exigiram.
- Classes 11+ exigem código/assets do cliente NA (`F:\Games\vindictus`, só leitura).
- Chefes posteriores ao S3 EP4 exigem classe nativa nova: 73 `CNPC_*` só existem no NA; setores, spawns e pesos de drop dessas fases não vêm no cliente NA.

## Regras de atualização

- Ao fechar um passo verificado: atualizar a linha do checklist correspondente e a "Próxima ação retomável" aqui (curto, sem log), e acrescentar o registro completo em `docs/history/session-log.md`.
- Remover daqui o que deixar de ser pendente; não acumular histórico neste arquivo.
- Estados intermediários: implementado, em verificação, pendente ou dependência não resolvida. Não inferir paridade de quantidade de código portado.
