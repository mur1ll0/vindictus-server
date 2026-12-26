# Roteiro de testes no cliente — N95 (conteúdo do NA até o nível 95)

Trilha paralela `docs/future/na-content/01-nivel-95-dullahan.md` (etapas N95-1 a N95-9). Primeiro corte pelo caminho A: os chefes que o 1.69 não tem nascem sobre a classe nativa `CNPC_NormalMonster` (`scripts/client/patch_npc_entities.py`), com os golpes do `npc_variations.txt` e da tabela de ações, **sem** as mecânicas próprias do NA. Tudo neste roteiro é **hipótese** até o operador confirmar.

> Camada N95 ligada no laboratório pelo marcador `.cache/private-content/stage-imports/enabled` (sem ele, servidor e cliente voltam ao conteúdo de antes do N95).

## Preparação
0. A camada já está ligada (marcador acima); as vendas do Ferghus vêm de `shops` em `scripts/content/stage_additions.json`.
1. Jogo fechado. A cópia `.cache/play-client` já está pronta (19/12/2026): `bin/server.dll` com o patch de entidades (`3873faf6…`; desde 21/12 `ac80b5eb…`, com o MI46 da Miri), `sql/heroes.db3` e pacotes com o conteúdo do EP5/EP7 (`scripts/client/apply_lab_content_additions.py --apply`). Para refazer do zero: `py -3.13 scripts/client/stage_na_content.py --content s3-ep7-donegal-dullahan`, depois o `apply` acima.
2. Servidor: perfis reexportados e `game` reiniciado por `py -3.13 scripts/content/refresh_item_content.py --force` (sem rebuild do Docker: o código do servidor não mudou). `docker compose ps` deve mostrar `game` saudável.
3. Abrir pelo launcher da própria cópia, `.cache/play-client/vindictus-launcher.exe`, com login e senha da conta: o servidor só aceita o ticket do launcher (`typed_login` desligado), então o `start-lab.bat` não loga mais. Não usar "Atualizar" nem "Verificar arquivos" nesta pasta: trocariam o conteúdo de laboratório pelo publicado. Personagens: uma de nível 80+ para o EP5 e o Lugh; uma de nível 90 para o teto; uma de nível 95 para Donegal (painel → Personagens → progressão até o nível; ouro pelo painel para a loja).
4. Relatórios de queda: `Documents\Vindictus EU GM\Report Error`.
5. Pelo launcher (outro PC ou pasta instalada): o conteúdo deste roteiro vai na camada 4 do cliente (`docs/future/game-launcher.md` 4.7), publicada como versão nova no painel → Versões do cliente; o roteiro do launcher é o LV14 de `docs/client-tests/L-launcher.md`.

## Ordem de jogo (uma sessão)
0. **N95-18 e N95-19 (checkpoint das DLLs de 24/12, quarta correção):** no Eochaid, os baús do chão durante a infecção, a tecla E depois de montar e o pouso do chefe. O N95-17 passo 1 (vermes) passou em 24/12; os passos 3 a 6 dele seguem abertos.
1. **N95-2a (checkpoint):** raid do Eochaid. Se o cliente fechar quando o chefe nascer, pare aqui e relate: tudo o mais usa a mesma classe substituta.
2. **N95-2b:** raid do Lugh e drops.
3. **N95-5a:** personagem de nível 90 → missão qualquer → nível 91.
4. **N95-3/4/5:** personagem de nível 95 → Donegal → raid do Dullahan (checkpoint do mapa `3_23` do NA: se não carregar, pare e relate).
5. **N95-6:** loja do Ferghus, armas do Dullahan por classe.
6. **N95-7a a N95-7g:** as sete batalhas livres de Donegal, na ordem das entradas (a do Eviscerator primeiro).
7. **N95-9b e N95-9c (checkpoints):** as raids do Aes Sidhe e da Arcana. Se o cliente fechar no mapa ou quando o chefe nascer, pare e relate.
8. **N95-9e**, depois **N95-9d** (a história, que passa por **N95-9a**).
9. **N95-10a e N95-10h (checkpoints):** a primeira batalha livre de Aidan e a raid do Rupacitus; depois **N95-10b a N95-10g**.
10. **N95-10j** (a história, que passa por **N95-10i**).
11. **N95-11a**, depois **N95-11b** (a fenda de Berbhe; na ordem da história vem logo depois do EP6, antes do interlúdio da Ceara).
12. **N95-12c, passos 1 a 5 (checkpoint do Ein Lacher)**; depois **N95-12a**, **N95-12b** e o restante do **N95-12c**; por fim **N95-12d** e **N95-12e**. O **N95-13** é visto junto com qualquer batalha.

## Como relatar
Para cada linha: ID da entrada e número da linha (ex.: `N95-2a-3`), o que apareceu na tela (captura se possível), se o cliente fechou ou travou, o horário aproximado e o nome do relatório de queda. Num checkpoint que falhar, pare e relate.

## Entradas

### N95-2a — Eochaid nasce e luta no `3_19` (checkpoint do método)
Pré-condição: `server.dll` da cópia com o patch de entidades (`3873faf6…`; *backup* `server.dll.5f0429365ee0ccd1.pre-npc.bak`); perfil `npc-scripts.json` reexportado com o setor 15100 e o `game` reiniciado; personagem de nível ≥ 80 (painel → Personagens → progressão).
- [x] Quadro do barco, região "Rohorran Prairie" (`QuestSet` 34) → a fase "Agony and Despair" (`quest_s3_ep5_eochaid`) aparece e entra (20/12, MiriLab, com o ajuste de raids ligado).
- [ ] O mapa `3_19` carrega (a cena de abertura do próprio mapa pode tocar; o Eochaid da cena é a mesma entidade nova).
- [x] Ao chegar à arena, o Eochaid nasce com o modelo dele, barra de vida e nome "Infected Eochaid" (20/12, MiriLab: "Nasceu e lutou").
- [x] Ele anda, ataca (investida, golpe frontal, combo, salto para trás) e recebe dano; não fica em pose T (20/12).
- [ ] Ao morrer, a fase termina com a tela de recompensa; caem materiais `etc_eochaid_*` (presa, crina, garra, cauda).
- [ ] Relogar → os materiais continuam no inventário.
Relato 19/12 (MiriLab, nível 90): "Rohorrain Plains" aparecia sem clique. Causa: o quadro só conta fases cuja `Feature` está ligada no banco do cliente, e o cliente só liga *features* **abaixo** do `CurrentVer` (3.09.00); a raid usava `S3EP5_X1` = 3.09.00. Corrigido: `S3EP5_X1` e `S3EP7_X1` = 3.04.01 (valor da raid do Lugh). As batalhas livres do EP5 (`S3EP5`) continuam fechadas de propósito (sem setor).
Relato 20/12 (depois da correção acima, ainda sem clique): a causa real era o `client.dll`, que só ativa as regiões de uma lista fixa da Temporada 3 ({30–33}); `scripts/client/patch_quest_districts.py` inclui a 34 (`client.dll` `b3c0a6e9…`). A mudança de *feature* anterior foi inócua (o cliente compara `CurrentVer >= valor`).
Relato 20/12 (região abre, fase não parte): "Daily trip count exceeded" em todas as raids. Causa: a progressão pelo painel contava uma viagem de cada raid concluída (`PlayCount` 1), e o Lugh e o Eochaid têm `MaxPlayCount` 1 sem linha de `QuestPeriodInfo`, então a contagem não zera nunca (o Regina zera a cada 24 h). Corrigido: a progressão do painel não conta viagem das fases com limite, e o painel ganhou **Ajustes de jogo → Missões** (`Event_PlayCount_Unlimited` liga raids sem limite; `Event_PlayCount_Plus` soma viagens). Para a MiriLab, que já tem as viagens contadas: ligar "Raids sem limite diário" = 1 e salvar.
Limites conhecidos: sem montaria, escalada, balistas e ponto fraco (classe substituta); os objetivos de bônus `weakpoint_break` e `armorbroken` podem não disparar. Se o cliente fechar ao nascer o chefe, guardar o relatório de `Documents\Vindictus EU GM\Report Error` e parar aqui.

### N95-2d — Eochaid com a classe do NA: infecção, gancho, escalada, montaria e pedras do céu (HK10)
Pré-condição: DLLs da cópia com o HK10 (`server.dll` da receita `a3f763df7992769e`, com o HK11) **e** o conteúdo do EP5 preparado em 23/12, aplicados juntos (cliente e servidor da mesma cópia); personagem de nível ≥ 80; raids sem limite diário ligadas no painel. Substitui os passos N95-2d, 2e (lança) e 2g de 21 e 22/12: o contorno por lança saiu.
- [ ] Bater até abaixo de 70 % de vida → ele se infecta: as animações de andar, virar e apanhar mudam, a pele muda e aparece o parasita no pescoço. Ele não fica parado tomando dano.
- [ ] Infectado, ele corre até o ponto do salto, pula e se pendura no penhasco. Passar pela área da escalada entrega **1 gancho pesado** (`hookshot_eochaid`), que some depois de 120 s.
- [ ] Com ele pendurado, ir às costas dele → tecla E na tela; apertar → o personagem se segura nas costas (até 9 jogadores) e a câmera muda. Apertar de novo → solta e cai num ponto seguro.
- [ ] Lançar o gancho pesado no parasita e **manter a corda esticada** → o parasita sai do pescoço e voa como objeto, ele cai do penhasco e fica no chão um tempo. Soltar a corda antes não vale. Anotar quantos ganchos foram precisos.
- [ ] Quem está nas costas quando ele se sacode → é jogado longe, sem travar o personagem.
- [ ] Enquanto ele está no penhasco → caem pedaços de prédio do céu, um a cada 1,5 s, com sombra no chão antes. A primeira rodada passa pelos 11 pontos sem repetir. No chão explodem, tremem a tela e soltam uma onda; no jogador, só a explosão.
- [ ] Golpe da cauda que agarra → o jogador preso é atirado para cima e explode ao cair, ferindo quem está perto; se os outros o soltarem antes, não explode.
- [ ] Vida baixa → ele se infecta de novo; repetir a retirada. Ao morrer, as pedras param e ninguém fica preso nas costas.
- [ ] Dano "invisível" do cone do olho (`eochaid_attack_big_eye`, 1.650 unidades, envenena até 3 níveis por 15 s) → relatar se o veneno aparece no HUD.
- **Pare e relate** se o cliente fechar ao nascer o chefe, ao pular, ao montar ou ao cair a primeira pedra; guardar o relatório de queda.
Diferença mantida do mapa do 1.69: o gancho pesado dura 120 s (180 s no mapa do NA).
Voltar atrás: `git revert` do HK10, preparar o EP5 de novo e reaplicar as DLLs.

### N95-2f — Eochaid: monstrinhos de infecção (relato de 22/12)
Pré-condição: `server.dll` da cópia `8fc201fc…` (entidade `npc_worm`); fechar o jogo antes de aplicar.
- [ ] Esperar o golpe das bolhas (`eochaid_attack_range_bubble`; também no modo infectado) → onde as bolhas batem no cenário nascem vermes vermelhos, no máximo 5 vivos, que correm até o jogador.
- [ ] Perto do jogador, ou depois de uns 8 s, o verme explode, com efeito e dano, e some.
- [ ] Três usos seguidos do golpe → o cliente não fecha e os vermes não se acumulam.
- [ ] Se o cliente fechar quando o verme nascer: guardar o relatório de queda e parar.
Causa: o 1.69 já tinha projétil, roteiro, golpe, modelo e linha de monstro (`MonsterInfo` 825); faltava só a entidade `npc_worm`.

### N95-2c — Limite de viagens das raids no painel
Pré-condição: servidor e painel com a aba **Ajustes de jogo → Missões** (Docker reconstruído); personagem com a raid do Lugh já feita hoje (ou a MiriLab, com as viagens contadas pela progressão antiga).
- [ ] Com "Raids sem limite diário" = 0, o quadro recusa a raid com "Daily trip count exceeded".
- [x] Ligar = 1 e salvar (sem reiniciar) → a mesma raid parte (20/12, MiriLab, Eochaid); repetir a raid → parte de novo (pendente).
- [ ] Voltar a 0 e pôr "Viagens extras por período" = 2 → a raid parte até completar as viagens (1 + 2) e depois recusa.
- [ ] Progressão pelo painel numa personagem nova até o nível 90 → as raids concluídas partem sem mexer no ajuste.

### N95-2b — Drops do Lugh (`quest_s3_ep4_lughlamhfada`)
Pré-condição: a mesma do N95-2a (perfil reexportado), personagem de nível ≥ 80.
- [ ] Completar a raid do Lugh → caem peças de combinação `combine_*_lv90_lughlamhfada_*` e materiais `etc_lughlamhfada_*` (antes não caía nada).
- [ ] Relogar → os itens continuam.
Limites conhecidos: pesos copiados da Regina (molde do 1.69); o Combine Craft (B3 item 5) ainda não transforma as peças em arma.

### N95-5a — Teto de nível 95
Pré-condição: perfil reexportado (`MaxLevel` 95, `LevelUpExpInfo` 90–94 ligadas pelo `stage_additions.json`), `game` reiniciado; cópia do cliente com o `heroes.db3` aplicado (`apply_lab_content_additions.py --apply`); personagem de nível 90 (painel → progressão).
- [ ] A barra de experiência no nível 90 deixa de estar travada; completar uma missão → sobe para 91 (EXP exigida 15.603.870 no 90).
- [ ] Relogar → nível 91 e EXP preservados.
- [ ] (Opcional) Painel → progressão até 95 → o nível 95 fica sem barra de EXP (teto).
Limites conhecidos: 23 ranks de habilidade com `LevelConstraint` entre 91 e 95 passam a ser aprendíveis no nível correspondente (dados do próprio 1.69).

### N95-3/N95-4/N95-5 — Raid do Dullahan pelo quadro (`quest_s3_ep7_dullahan`, mapa `3_23`)
Pré-condição: N95-2a passou (a classe substituta funciona); cópia do cliente com o conteúdo do EP7 aplicado (pacotes novos do `3_23`, modelos do Dullahan, textos de Donegal); perfil reexportado e `game` reiniciado; personagem de nível 95 (painel → progressão).
- [ ] **Desbloqueado (20/12, decisão do operador):** o quadro da cópia agora é o `QuestDistrictSelection.gfx` do NA (com a área de Donegal) e o `client.dll` lista as regiões {30–34, 36} (`2e524d6d…`). Antes desta mudança: o filme do 1.69 só tinha áreas `questSet_30` a `_34`; Donegal (36) não tinha área. Medido no NA (20/12): o Donegal (36) aparece **no mesmo quadro** da Temporada 3, o `QuestDistrictSelection.gfx` do NA (85 KB, áreas `MC_Area35`/`MC_Area36` a mais; também no `SailingMapDialog.gfx` de Berbhe, fora). O filme do NA tem as funções que o `client.dll` 1.69 chama (`activateMapArea` com os mesmos 5 parâmetros e um opcional, `hideAllMapArea`, `showMapArea`, `setBGS3`, `setCombatDistrict`) e os mesmos `FSCommand`; traz 7 texturas `QuestDistrictSelection_I*.dds` próprias. Feito: filme do NA na cópia (`replace` do `stage_na_content.py`) e 36 na lista do `patch_quest_districts.py`. Conferir também que as regiões 30–34 continuam iguais com o filme novo. O quadro do barco mostra a região **Donegal** ("Lv. 95 - 100", `QuestSet` 36) com a fase "The Missing Soul". **Hipótese:** o quadro da Temporada 3 desenha um conjunto novo sem arte própria; se a região não aparecer, relatar com captura.
- [ ] Entrar (dificuldade disponível: a 2, nível mínimo 95) → o mapa `3_23` do NA carrega (checkpoint do BSP do NA no motor 1.69). Texturas roxas ou modelos de erro em objetos do cenário: relatar onde.
- [ ] A cena de abertura do mapa pode tocar com o ator do Dullahan; depois o Dullahan nasce em `boss_spawn`, com modelo, nome e barra de vida.
- [ ] Ele anda, ataca e morre (HP 4.387.500, escalado pela proporção do Lugh 1.69/NA). Sem separação da alma, selo, escudo e raio (N95-8).
- [ ] Recompensa: 2.400.000 de EXP no objetivo principal; caem peças `combine_*_lv95_dullahan_*`, `combine_*_lv95_5_1`, `sealed_power_dullahan`, pergaminhos de encantamento.
- [ ] Relogar → itens e nível preservados.
Limites conhecidos: as 7 batalhas livres de Donegal têm roteiro próprio (N95-7a a N95-7g, desde 22/12); `weakpoint_break` a confirmar no cliente (`spirit_separation` dispara desde o HK9); pergaminhos `underseal` e `truth` fora (o `EnchantInfo` do NA tem outro formato); raid para grupo depende do B5 (solo pelo caminho do B2).

> Relato de 22/12 (raid do Dullahan): o cliente fechou em "Loading map 3_23" (`engine`, `0x4258ae57`). Causa: 55 MB de iluminação do mapa contra 48 MB que o motor reservava; corrigido no `engine.dll` da cópia (`patch_engine_hunk_size.py`, `3c230b31…`). Repetir a entrada N95-3/N95-4/N95-5 acima.
> Segundo relato de 22/12: o mapa carregou; a câmera da cena de abertura ficou parada, sem a alma nem o gelo, e o cliente fechou quando o chefe nasceu (`client`, `0x38827fd6`). Causas: a câmera não tinha a animação da cena (lista de inclusão do `cutscene_cam.mdl`), os 34 efeitos da cena não tinham sido copiados (citados com barra invertida no script de eventos) e a espada do Dullahan pede 18 posições de rastro contra 12 do cliente. Corrigido nos arquivos da cópia (espada com 2 rastros; os dois golpes que usavam o terceiro usam o segundo). Conferir: a câmera se move durante a cena, a alma azul e o gelo aparecem, o Dullahan nasce e luta, e os rastros da espada aparecem nos golpes.

### N95-3r — Espada original do Dullahan com 18 posições de rastro (22/12, teste a pedido do operador)
Pré-condição: cópia de laboratório com `client.dll` `3cd9d395…` (`patch_trail_slots.py`) e a espada do Dullahan como no NA (3 rastros × 6 pontos, sem eventos redirecionados). Abrir pelo atalho de costume. Não usar "Verificar arquivos" no launcher durante o teste. Marque [x] e anote o que viu.
> Resultado (22/12): o operador testou e respondeu "Funcionou", sem detalhar os passos. O ajuste fica. Os passos 4 a 7 continuam úteis como conferência das outras armas ao longo do jogo.

- [x] **1. Dullahan:** entrar na raid → depois da cena ele nasce e o cliente **não fecha** (antes: `client`, `0x38827fd6`).
- [ ] **2. Rastros dele:** lutar até ver vários golpes → a espada deixa rastro; dois golpes usam o terceiro, **vermelho**. Rastro preso no ar, reto até longe ou que não some: relatar o golpe, se possível com imagem.
- [ ] **3. Fim e repetição:** matar o Dullahan ou sair, voltar à cidade e entrar de novo, 3 vezes → sem fechar.
- [ ] **4. Suas armas:** com pelo menos dois personagens de classes diferentes, golpes normais e *smash* → rastros iguais aos de antes.
- [ ] **5. Classes com código próprio, se tiver:** lâminas duplas, adagas, arco, besta, espada longa de lâmina (rastro que fica parado) e battle glaive → sem fechar, rastros normais.
- [ ] **6. Objetos:** pegar um objeto do cenário e arremessar → sem fechar.
- [ ] **7. Troca:** trocar de arma e passar cidade ↔ masmorra 5 vezes → sem fechar. Uma queda em outro endereço também interessa: anotar a hora.
Critério: passos 1 a 4 e 7 sem queda → o ajuste fica. Se fechar, mandar a hora; o relatório fica em `Documents`.
Voltar atrás: `client.dll.2bf43576a380745d.pre-trailslots.bak` na pasta `bin` da cópia **e** o corte de rastros no conteúdo (os dois juntos: a espada original sem o ajuste fecha o cliente).

### N95-3s — Dullahan com a classe do NA: bomba, alma, escudo, selo e tempestade (HK9)
Pré-condição: DLLs da cópia com o HK9 (`server.dll` da receita `0ac48470814c0ab7`) **e** o conteúdo do EP7 preparado em 23/12, aplicados juntos; perfis com o item `spiritbomb` ("Soul Splitter"). Cliente e servidor da mesma cópia.
- [ ] Bater nele → ele troca de fase por vida (90 %, 80 %, 70 %, 30 % e 10 %), no máximo uma por segundo, e se levanta se estava caído.
- [ ] Abaixo de 70 % (fase de gelo) → aparece a barra do escudo, que é uma parte da vida dele; as quatro placas acendem uns 10 s depois.
- [ ] Pisar numa placa → som **e** a "Soul Splitter" na subarma (a placa volta em 10 s), com ícone e modelo do NA.
- [ ] Arremessar no corpo ou na parede → a bomba **quica** uma vez. Arremessar na cabeça → explode, com a mensagem de contagem "You successfully hit Dullahan with a Soul Splitter. (1/1)". Anotar os números.
- [ ] Depois do acerto → animação da alma saindo; uns 5 s depois a alma (`npc_ghost`) nasce num dos dois pontos do mapa e persegue quem mais bate nela.
- [ ] A alma volta para a armadura → os dois fazem a fusão, a alma some, o escudo volta e a mira dos jogadores volta para ele. Repetir uma vez.
- [ ] Selo de gelo (a cabeça de gelo no mapa) → quando ele vai até o selo, só ataca o selo; quebrado o selo, ele pega o escudo e volta aos jogadores.
- [ ] Tempestade no meio da sala → ele atravessa os jogadores para chegar lá; almas saem da borda contra cada jogador; a câmera acompanha e depois volta.
- [ ] Matar → a barra do escudo some; o objetivo bônus da separação da alma conta.
Voltar atrás: `git revert` do HK9, preparar o EP7 de novo e reaplicar as DLLs (a bomba antiga e a classe nova não funcionam juntas).

### N95-3t — Infectados, soldados de gelo e Cretas com as classes do NA (HK11)
Pré-condição: DLLs da cópia com o HK11 (`server.dll` da receita `a3f763df7992769e`, `client.dll` `f9015fad48a3f4f3`) **e** o conteúdo do EP5 ao EP7 preparado em 23/12, aplicados juntos; perfis republicados (as Cretas têm grupo).
- [ ] Batalha do Morbus do EP5, último mapa (`3_18`): o gigante segura o jogador → a câmera vai para ele, aparece a tecla de sair e a vida cai a cada segundo.
- [ ] Apertar a tecla dez vezes em três segundos → o jogador escapa, com um enfraquecimento curto. Não apertar → é jogado no chão, de costas para o gigante, com dano. Nunca morre no agarrão: fica com 1 de vida.
- [ ] Gigante com o pilar: bate de perto e, a mais de 450 de distância, usa o golpe de longe.
- [ ] Chutar um infectado pequeno → ele voa e quebra, e quem está perto ganha o efeito de proteção.
- [ ] Vermes do lago (`3_18`) → não atacam, e a mira não vai para eles.
- [ ] Donegal (N95-7a a N95-7g): soldado de gelo comum morto → um segundo depois o corpo se parte em pedaços de gelo. Chefes não se partem.
- [ ] Death Freeze valente → ao trocar entre arco e espada, a outra arma fica no ombro.
- [ ] Death Freeze guerreiro e Morbus forte: bater na guarda → ele continua em guarda; pelas costas o golpe entra.
- [ ] Cretas de gelo (`3_22d`, `3_22e`, `3_22f` e as noturnas) e de pedra (`3_13`, `3_14`) → começam paradas como estátua; acordam ao passar pelo gatilho do mapa ou ao levar um golpe. A de gelo usa o feixe.
- **Pare e relate** se o cliente ou a fase fechar, com o mapa, a sala e o monstro.
Voltar atrás: `git revert` do HK11, preparar EP5 a EP7 de novo e reaplicar as DLLs.

### N95-7 — Batalhas livres de Donegal (comum às entradas N95-7a a N95-7g)
Pré-condição: cópia do cliente aplicada com o conteúdo de 22/12 (`apply_lab_content_additions.py --apply`: modelos e armas dos kobolds do exército, dos sacerdotes e da Creta de gelo, arqueiros, golpes do Eviscerator e as cenas `maps/vcd/s3_ch2_ep3_*_start.vcd`); perfis republicados e `game` reiniciado (setores 17011–17071); personagem de nível 95 (painel → progressão).
- [ ] Quadro do barco → **Donegal** → além de "The Missing Soul" aparecem as sete batalhas: A Long, Dark Path; Frozen Land; Nothing to Lose; You Only Live Once; Impermanence; A Clue; What to Believe In (1 a 4 jogadores, uma dificuldade, nível 95).
- [ ] Battle Info de cada batalha (relato de 22/12 corrigido): o banner do chefe no título, o retrato de quem pede a missão, a descrição da batalha e os objetivos em texto ("Defeat Eviscerator"…), sem `HEROES_QUEST_GOAL_<n>`. Sem a história importada, as batalhas aparecem sozinhas a partir do nível 90 (não há NPC para liberar); partir exige nível 95.
- **O que é reconstrução (comparar com o que o operador lembra do NA):** qual mapa cada fase usa, a ordem dos mapas, quais monstros nascem em cada ponto e quantos, o prêmio dos monstros. **O que é dado do NA:** nome, nível, objetivos e EXP da fase, chefe, atributos dos monstros (HP escalado pela proporção do Lugh, 0,42), pontos de nascimento, portas e travas dos mapas.
- Regra das salas: a trava ou a porta abre quando morrem os monstros **contados** da sala. Os de emboscada (que pulam de cima) e os de cantos fora do caminho não contam. Metade dos pontos traz um segundo monstro depois que o primeiro morre.
- Em cada mapa, anotar: monstro sem modelo, em pose T ou sem arma na mão; monstro parado em cima de uma pedra; porta ou trava que não abre com a sala vazia (dizer a sala); lugar sem saída; textura roxa.
- **Pare e relate** se o cliente fechar: Morbus, Death Freeze (classes do HK11) e sacerdotes nunca lutaram no 1.69.
- Drops: chefes com a lista do Akadus (chefe da batalha livre de nível 80 do 1.69) com as peças de combinação de nível 95 (`combine_*_lv95_5_1`, `_4_1`, `_3_1`); comuns com a lista do guerreiro elfo do EP1 (pedra de melhoria, couro e tecido de nível 5).
Limites conhecidos: objetivos de bônus `armorbroken` e os de golpe normal podem não disparar. O portal do último mapa de cada fase fica fechado de propósito: a fase acaba com o chefe.

### N95-7a — A Long, Dark Path (`quest_s3_ep7_saw_free_battle`): `3_22a` → `3_22b`
Pré-condição: a comum acima. Primeira a testar: o chefe usa a classe Kobold do próprio 1.69.
- [ ] Entrar → noite de tempestade; quebrar a porta de madeira do começo → infectados de gelo (Morbus) na sala 1.
- [ ] Sala 1 vazia → a porta seguinte passa a quebrar com golpes; o mesmo depois da sala 2 (infectados e kobolds do exército) e da sala 3.
- [ ] Portal no fim do `3_22a` → contagem e troca para o `3_22b` (neblina).
- [ ] `3_22b`: kobolds pulam das bordas na primeira sala; a porta do fundo quebra sem esperar a sala limpar. Sala 3 vazia (depois da segunda porta) → a grade de ferro sobe.
- [ ] Ao entrar na arena de baixo a trava fecha atrás, a música toca e o **Eviscerator** luta (HP 500.000), com kobolds arqueiros pulando da borda.
- [ ] Ele morre → fase completa, 1.900.000 de EXP no objetivo principal, drops; relogar → itens preservados.

### N95-7b — Frozen Land (`quest_s3_ep7_dubanak_free_battle`): `3_22d` → `3_22c`
Pré-condição: a comum. Primeiro combate contra a classe nova `npc_deathfreeze`.
- [ ] `3_22d` (pôr do sol): guerreiros, assassinos, xamãs e arqueiros (Valiant) do Death Freeze; três travas, cada uma abre com a sala vazia; na terceira há uma Creta de gelo e quatro assassinos pulam do paredão.
- [ ] Trava 3 aberta → portal → `3_22c` (ruínas geladas).
- [ ] Sala 2 vazia → a porta de pedra sobe; sala 3 vazia → a trava da escada abre.
- [ ] No alto da escada, **Duvanak** (HP 250.000) com quatro soldados. Ele pode erguer pilares de gelo (`npc_sandpillar icepillar`): relatar se aparecem e se o cliente aguenta.
- [ ] Chefe morto → recompensa e drops; relogar.

### N95-7c — Nothing to Lose (`quest_s3_ep7_creta_ice_free_battle`): `3_22e` → `3_22f`
Pré-condição: a comum.
- [ ] `3_22e` (o mapa mais longo): quatro salas com trava; infectados e Death Freeze, uma Creta de gelo por sala a partir da segunda.
- [ ] Trava 4 aberta → portal → `3_22f`.
- [ ] `3_22f`: duas salas com trava; na última arena, **Conall Cernach** (Creta, HP 250.000) no centro. Sem música de chefe (o mapa não tem).
- [ ] Chefe morto → recompensa e drops; relogar.

### N95-7d — You Only Live Once (`quest_s3_ep7_cannon_free_battle`): `3_22g`
Pré-condição: a comum.
- [ ] Kobolds do exército e infectados; a primeira trava abre com a sala do começo e a do alto da escada vazias.
- [ ] Atravessar a **ponte de madeira**. Se os quatro pilares dela forem quebrados a ponte cai: ver se dá para subir de volta do fosso (o NA dava uma corda de gancho, `linkrope`, que o 1.69 não tem). Se não der, relatar: é o ponto mais provável de fase sem saída.
- [ ] Segunda trava aberta → arena de **Abadok** (HP 250.000): a trava fecha atrás, a música toca e até 4 kobolds por vez (12 no total) entram pelas bordas.
- [ ] Bônus: matar 3 kobolds com lança de arremesso (`kill npc_kobold.* javelin`) → conta no placar.
- [ ] Chefe morto → recompensa e drops; relogar.

### N95-7e — Impermanence (`quest_s3_ep7_arcbard_free_battle`): `3_22d_night` → `3_22e_night` → `3_22g_night`
Pré-condição: N95-7b e N95-7c passaram (os mesmos mapas, de dia).
- [ ] Os três mapas carregam em sequência, de noite, com os soldados do Death Freeze.
- [ ] Arena do `3_22g_night`: **Erkanbald** (HP 250.000) com dois guerreiros e dois arqueiros.
- [ ] Chefe morto → recompensa e drops; relogar.

### N95-7f — A Clue (`quest_s3_ep7_ice_spell_free_battle`): `3_22c_return` → `3_22h`
Pré-condição: a comum. Primeiro combate contra a classe nova `npc_priest`.
- [ ] `3_22c_return`: o caminho do `3_22c` ao contrário, do alto para baixo; infectados com sacerdotes (Premo e Encanto). Sala 1 vazia → trava da escada abre; sala 2 vazia → porta de pedra sobe.
- [ ] Portal no fim → `3_22h` (caverna de gelo, noite): duas salas com trava.
- [ ] Arena: a trava fecha atrás e **Cardante** (HP 500.000) luta com o livro na mão, com dois sacerdotes.
- [ ] Chefe morto → recompensa e drops; relogar.

### N95-7g — What to Believe In (`quest_s3_ep7_johanus_free_battle`): `3_22h_mboss`
Pré-condição: N95-7f passou (o mesmo começo de mapa).
- [ ] Duas salas com trava, agora com Death Freeze e sacerdotes; na primeira arena, o sacerdote nomeado (Manes, HP 88.000) com quatro soldados.
- [ ] Arena vazia → a trava some e o **portão de ferro** abre (leva uns 7 s); sala seguinte com trava.
- [ ] Mais adiante toca a cena de abertura do Johanus (27 s; dá para pular) e ele nasce (HP 250.000). Anotar se a cena tocou, se foi pulada, e quanto tempo o chefe levou para nascer (se a cena falhar, ele nasce 45 s depois).
- [ ] Chefe morto → recompensa e drops; relogar.

### N95-6 — Armas de nível 95 do Dullahan
Pré-condição: a mesma do N95-4; ouro suficiente (350.000 por arma; painel → Dar ouro); personagens das classes a conferir.
- [ ] Loja do Ferghus → as armas e os escudos `*_dullahan` aparecem no fim da lista com ícone e nome.
- [ ] Comprar e equipar a arma de cada classe disponível (Lann: espadas duplas/lanças; Fiona: espada longa, martelo, escudos; Evie: cajado/foice; Karok: pilar/manopla; Kai: arco/besta; Vella: lâminas; Hurk: espada grande; Lynn: glaive; Arisha: espada mágica; Sylas: adaga fantasma; Delia: espada bastarda; Miri: Dragonspine) → o modelo `*_s3_chapter2_ep3` aparece na mão e no inventário; a dica mostra nível 95 e a maestria (mesmo rank da arma do Lugh).
- [ ] Relogar → arma equipada preservada.
Limites conhecidos: armaduras e avatares do Dullahan fora deste corte (modelos e entradas de roupa por corpo); sem Combine Craft, as peças que caem na raid não viram arma. **Atualizado pelo N95-6b abaixo.**

### N95-6b — Equipamento dos chefes: Abominação para todas as classes, armaduras, acessórios e Combine Craft (pedido de 21/12)
Pré-condição: camada N95 com o conteúdo de itens da Abominação (`s3-ep6-berbhe-abominacao` em `scripts/content/stage_additions.json`, arquivos por `stage_na_content.py`) e o EP7 preparado de novo (armaduras `models/armor/devilsine` e `models/armor/dullahan`); cópia do cliente aplicada (`apply_lab_content_additions.py --apply`); perfis republicados (`refresh_item_content.py --force`); ouro e personagens das classes a conferir (painel).
- [ ] Loja do Ferghus → depois das armas do Dullahan aparecem as 18 armas e escudos da Abominação (`*_habitant`, nível 90) e as 5 peças da armadura de placas da Abominação, com ícone e nome ("Abomination Greatsword"…).
- [ ] Comprar e equipar a arma da Abominação de cada classe disponível → o modelo `*_s3_ep6` aparece na mão; a dica mostra nível 90 e a maestria (mesmo rank da arma do Lugh). A Miri já tinha a `draker_habitant`.
- [ ] Armadura de placas da Abominação (`head/upper/lower/hand/foot_habitant_male`, modelos `models/armor/eochaid`) em um corpo de cada tipo (Lann/Karok/Fiona/Evie, e Delia ou Miri) → as 5 peças aparecem, sem buraco nem pele atravessando; quebrar a armadura numa missão → modelo quebrado.
- [ ] Painel → dar `upper_dullahan_male` (placas do Dullahan, `models/armor/devilsine`) e `dullahan_female_upper_craft`/`dullahan_male_upper_craft` (tecido, `models/armor/dullahan`) → equipar no corpo certo; o modelo aparece.
- [ ] (22/12) Painel → progressão até o nível 95 (antes recusava com "fora do perfil") → buscar "Dullahan": aparecem as 18 armas e escudos, as 5 placas (Dullahan Helm, Mail, Greaves, Gauntlets, Boots; nível 95, Plate Armor Mastery rank 11, todas as classes), as peças de tecido "(Basic) [C]" e as de visual "[C]". Dar as 5 placas e a `draker_dullahan` à Miri → equipar: a dica mostra o conjunto do Dullahan e o bônus cresce com o número de peças (arma conta como uma).
- [ ] (22/12, segunda correção) Painel → "Item a dar" → Plate Armor, classe Miri, nível ≥ 95: aparecem as 5 placas do Dullahan com ícone; a busca "Dullahan" não lista mais itens que o servidor não tem (Dullahan Arc, Battle Axe…). Dar a peça e abrir "partes, refino e scrolls": escolher o tier (as três partes), o refino e os pergaminhos, como nas peças da Regina; a dica mostra DEF e stats das partes (sem os 2.012 de DEF fixos do NA), o peso e o conjunto.
- [ ] (22/12, terceira correção) Painel → peça do Dullahan → "partes, refino e scrolls": as três listas de partes têm as partes azul, roxa e laranja ("Dullahan's Essence: Chest Armor", "Solid/Smooth Legendary Chunk") com o bônus sorteado ajustável; escolher o tier laranja → a dica mostra DEF (997 + 714 + bônus na couraça) e os stats da segunda parte, o refino vai até +15 e o pergaminho até o rank da parte principal. As partes dadas como item não empilham.
- [ ] Combine Craft (o NPC do CC4) com peças `combine_wpart1_lv95_dullahan_5_1` + `combine_wpart2..5_lv95_5_1` (painel ou raid do Dullahan) → a lista mostra as armas e as 5 peças de placas do Dullahan, e a combinação dá o item.
- [ ] Bryn (Rocheste) → aba de craft: depois de completar a raid do Eochaid aparecem os brincos `earring_innocent_cry`/`tear` (já eram do 1.69); com `sealed_power_eochaid`, `combine_apart3_lv90_5_1` ×2, `gathering_orb_lvl2` ×10 e 350.000 de ouro o brinco sai. Os cintos da Abominação (`s3ep6_mountain_rare_belt`, `…_int_…`) aparecem sem missão; os anéis do Dullahan (`s3ep7_ring_rare`, `…_int_…`) depois da raid do Dullahan.
- [ ] Raid do Eochaid → cai a Essência do Eochaid (`sealed_power_eochaid`), além das 4 peças `etc_eochaid_*`.
Limites conhecidos: a raid da Abominação não existe no laboratório (classe nativa `CNPC_Habitant` e cidade de Berbhe fora, N95-0), então as peças `combine_*_lv90_habitant_*` não caem e as armas, escudos e placas da Abominação vêm da loja; avatares do Dullahan e da Abominação só pelo painel (as receitas do NA são do `S4EP12`); pergaminhos `underseal`/`truth` e as variações "rare"/CN do Dullahan continuam fora.

### N95-9 — EP8: Aes Sidhe, Arcana, Hidden Path e a história S3E08 (comum às entradas N95-9a a N95-9e)
Pré-condição: DLLs da cópia com as classes `npc_aessidhe`, `npc_aessidhe_summon` e `npc_arcana`, e o `client.dll` com a região 37 na lista (`patch_quest_districts.py`); os conteúdos `s3-ep8-aes-sidhe`, `s3-ep8-arcana`, `s3-ep7-donegal-dullahan` (o quadro), `s3-linkrope` (o chute da Fiona) e `s3-story` preparados **depois** dessas DLLs (o preparador retira dos roteiros os eventos que as DLLs não conhecem) e aplicados na cópia; perfis republicados e `game` reiniciado (setores 18011–18209 e os de história 16039, 17059, 17069, 17109); personagem de nível 95 (painel → progressão).
- **Dado do NA:** nome, nível, objetivos e EXP das fases; atributos dos chefes (HP escalado pela proporção do Lugh, 0,42: 5.462.185 para os dois); pontos de nascimento dos chefes e das invocações; cenas de abertura; itens que caem; falas da história.
- **Reconstrução (comparar com o que o operador lembra do NA):** os pesos dos drops (os do Dullahan); as raids para 8 jogadores e já reveladas no quadro (como a do Dullahan; o NA diz 4); os mapas e as salas de Hidden Path; em qual mapa cada conversa da história acontece; em cada par de portais, qual Braha é o jovem e qual é o velho; o lugar e o desenho de Jardin no quadro.
- **Classes nativas (HK13 e HK14), diferenças conhecidas em relação ao NA:** nenhuma que se espere ver nesta batalha; o que ficou de fora por não existir no 1.69 está em `05-recursos-nativos.md`, seções 3c e 3d, para o operador decidir. DLLs da cópia: `client.dll` `9ef4b3f06a5f4729`, `server.dll` `74f1e8f629afc850` (a `b73dbe6e…` fechava o jogo quando o golpe forte do "infighter" acertava a Arcana; a `3eac8d85…` fechava o jogo quando um monstro do NA procurava inimigo; as de 24/12 com `80ea2458…` tinham um defeito que podia derrubar a batalha, as `63603dec…`/`106ea83d…` fechavam o jogo ao entrar na cidade com Delia ou Miri, e as `71cd3568…`/`0715aa0e…` deixavam a Miri andando só para a frente: não testar com elas).
- **Pare e relate** se o cliente fechar ao carregar um mapa ou quando um dos chefes nascer, com o mapa e o momento.
Limites conhecidos: as variantes `_equal` (Ein Lacher) ficam fora; os pergaminhos `underseal` e `truth` também (o `EnchantInfo` do NA tem outro formato), e a caixa do modo herói.

### N95-9a — Hidden Path (`quest_s3_ep8_ex_story01`): `3_22e` → `3_22f`
Pré-condição: a comum, com a história em `S3E08_EX_M03_Roundabout`. A fase **não** aparece no quadro antes disso: quem dá é a conversa com a Bryn, em Berbhe.
- [ ] Falar com a Bryn (fase D da história) → "Hidden Path" aparece em Donegal, com banner, retrato da Machina, descrição e o objetivo "Defeat Conall Cernach".
- [ ] `3_22e` e `3_22f` se jogam como na N95-7c (mesmas salas e travas).
- [ ] **Conall Cernach** morto → fase completa → a tela escurece e abre no `3_25_ending`, com a conversa da Bryn sobre a área nova; no fim dela, volta à cidade.

### N95-9b — The Price of Failure (`quest_s3_ep8_aessidhe`, mapa `3_24`)
Pré-condição: a comum. Checkpoint do mapa `3_24` e da classe `npc_aessidhe`.
- [ ] Quadro → **Donegal** → "The Price of Failure" (nível 95, até 8 jogadores) com três objetivos: "Defeat Aes Sidhe", "Break Off Part of Aes Sidhe" e "Lure Aes Sidhe to Dimensional Gate (P)".
- [ ] Entrar → o mapa carrega; a cena de abertura toca. No fim dela, ou ao pular, o Aes Sidhe nasce no meio da arena, com nome, barra de vida e música.
- [ ] Ele anda, ataca com as lanças e abre os portais.
- [ ] Dos quatro portais da borda saem os Brahas (jovem e velho); dos quatro portais mais altos, os tentáculos; depois, o Aes Sidhe gigante no portal A. Anotar qual saiu de qual portal, se algum não saiu, ou se ficou parado depois do golpe.
- [ ] Aviso "The ripple of power opened up a dimensional gate!…" → atraí-lo ao portal conta o terceiro objetivo.
- [ ] Cair da arena → o jogador volta para ela. Morrer e renascer → renasce na arena, sem ficar preso.
- [ ] Ele morre → a música para, a fase completa, 21 itens possíveis: peças `combine_wpart2` a `5` e `combine_apart2`/`3` de nível 95, "Aes Sidhe's Essence", o material de livro e pergaminhos.
- [ ] Relogar → itens e nível preservados.

### N95-9c — Iron Fist (`quest_s3_ep8_extra_arcana`, mapa `3_25`)
Pré-condição: a comum. Checkpoint do mapa `3_25`, da classe `npc_arcana` e da região nova do quadro.
- [ ] Quadro da Temporada 3 → uma região a mais, **Jardin** ("Lv. 95 - 100"), à direita e abaixo de Donegal, acesa; o ícone é o do NA (um portão na montanha) e passar o mouse mostra o nome e a imagem dela, a Arcana (cabelo roxo), não a do chefe de Donegal.
- [ ] Jardin → "Iron Fist" (nível 95, até 8 jogadores), com "Defeat Arcana", "Break Off Part of Arcana" e "Escape Arcana's Slaughter Box (P)".
- [ ] Entrar → cena de abertura → a Arcana nasce no meio da arena, com nome, barra de vida e música.
- [ ] Avisos na hora certa: "Arcana has corrupted the Hot Springs.", "Take cover immediately!", "Arcana has restricted all of your attacks and skills. Kick to free yourself.", "Arcana's defense is weakened.".
- [ ] Tiro de longe → o jogador fica com "Bound" (só anda, esquiva e chuta); chutar a Arcana o bastante para o tiro e a câmera volta ao normal. Repetir com a Fiona segurando a tecla de chute com o escudo na mão: ela também chuta.
- [ ] Ainda preso no "Bound": atalhos de habilidade, itens, pulo e mira não respondem, e a tecla de ataque chuta. Se a conexão cair ou a fase acabar com o jogador preso, ele volta com as teclas normais.
- [ ] A câmera do tiro vai e volta suave, sem tremer e sem girar com o mouse.
- [ ] Captura → a Arcana puxa um jogador para trás da parede "Arcana Torture Chamber"; aparece a tecla para apertar. Apertar várias vezes, ou os outros baterem na parede, solta o jogador, que cai com animação própria, e conta o terceiro objetivo.
- [ ] Com o calor ("Rupture Heat Level 1" a 3) → bater forte quando ela abre a guarda quebra a defesa dela.
- [ ] Efeitos com ícone e nome na barra: o de combate de perto no jogador e a defesa reduzida nela.
- [ ] Ela morre → fase completa e drops (a lista do Aes Sidhe, sem a essência). Relogar → itens preservados.

### N95-9d — História S3E08 (8 principais) e S3E08_EX (5)
Pré-condição: a comum; imagem do servidor `game` e perfis publicados juntos (o perfil tem um campo novo, `after`, que o servidor antigo recusa). Serve um personagem que já terminou o EP7, ou um que está no fim dele. A progressão do painel até o nível 95 **não** serve: agora todas as batalhas existem, e ela conclui a história principal até o fim do EP8.
- [ ] Personagem que **já tinha terminado** `S3E07_M09_End` antes desta versão → ao entrar, a primeira história do EP8 está aberta na lista. Sair e entrar de novo → continua uma só, na mesma fase.
- [ ] Personagem que **não terminou** o EP7 → ao entrar, nada do EP8 aparece.
- [ ] Fim do EP7 → começa "S3E08_M01": falar com a Bryn em Berbhe → raid do Dullahan de novo → cai "Dullahan Armor Shard" → devolver à Bryn (a peça sai da bolsa).
- [ ] As oito principais seguem sozinhas: Ronaun, Enok, Ruderek, Caithleann, Meer e Romu. Retratos em cinza nas lembranças; a Claire e o cavaleiro do templo com retrato próprio.
- [ ] Depois da batalha, a conversa acontece **dentro da missão** (tela escurece e abre no lugar da conversa): "A Clue" com a Claire, "Impermanence" com a Bryn, a raid do Dullahan com a Bryn, a raid do Aes Sidhe com a Morrighan. Anotar tela preta que não sai, NPC sem modelo ou conversa que não abre.
- [ ] Cena no lugar do Dullahan (`S3E08_M06`, com a Bryn): a câmera mostra o lugar do alto; em "...Look at this." passa para a pena da deusa no chão; em "The sky..." olha para cima. Entre uma e outra a tela escurece um segundo.
- [ ] Cena da Morrighan (`S3E08_M07`, depois do Aes Sidhe): depois de "What was that just now?" a tela escurece e a câmera abre nela; em "I bestow a blessing to awaken Fragarach." a câmera desce devagar e a espada aparece; antes de "May you accept your fated path..." a espada some, com a tela escurecendo; em "Your vision goes completely dark…" a câmera volta ao jogador. Anotar câmera que não muda, não volta, ou espada fora do lugar.
- [ ] Sair da missão antes da conversa → falar com a Caithleann em Berbhe: ela conta a cena (fundo preto) ou, no caso do Dullahan e do Aes Sidhe, tem fala própria, e a história segue.
- [ ] `S3E08_M05` dá o título "Karma"; `S3E08_M08`, o título "The Enlightened".
- [ ] Extra: Caithleann, Remu → batalha das forças especiais do EP6 (conversa do Marrec no fim) → … → Hidden Path (N95-9a) → Iron Fist (N95-9c), com a conversa da Bryn no fim → "Arcana's Erg Fragment" na bolsa.
- [ ] Última (`S3E08_EX_S01`): entregar o fragmento à Bryn, refazer a raid da Arcana até juntar 5 "Arcana Experiment Log" e voltar a ela.
- [ ] Relogar no meio de uma delas → a fase da história continua onde estava.

### N95-9e — Equipamento do EP8
Pré-condição: a comum; `sealed_power_s3ep8` ("Aes Sidhe's Essence"), 2 `combine_apart3_lv95_5_1`, 10 `gathering_orb_lvl2`, 5 `iron_ore_lvl5` e 350.000 de ouro (raid ou painel).
- [ ] Bryn → aba de craft, depois de completar a raid do Aes Sidhe → aparecem os anéis "Frozen Dagger" (força) e "Frozen Desire" (inteligência), nível 90, com ícone; o craft gasta os materiais e entrega o anel.
- [ ] Equipar o anel → os atributos mudam (STR 140 ou INT 180, DEX 70, WILL 80, HP 125) e continuam depois de relogar.
- [ ] Peças de combinação das duas raids no Combine Craft → servem para as armas e armaduras do Dullahan (N95-6b).
Limites conhecidos: o NA **não tem** arma, armadura nem conjunto próprios do Aes Sidhe ou da Arcana; as roupas, o pet e a companheira da Arcana são itens de loja paga e ficam de fora.

### N95-10 — EP9: Aidan, Rupacitus e a história S3E09 (comum às entradas N95-10a a N95-10k)
Pré-condição: DLLs da cópia com a classe `npc_rupacitus` (HK15), as faltas do HK16 (bolha que prende, lança-bomba, bombas dos goblins, câmera das pontes) e a região 38 na lista (`patch_quest_districts.py`); os conteúdos `s3-ep9-rupacitus`, `s3-ep7-donegal-dullahan` (o quadro) e `s3-story` preparados **depois** dessas DLLs, com `stripped_events` só com `AE_REMOVE_UNTHROWN_PROJECTIL`, e aplicados na cópia; perfis republicados e `game` reiniciado (setores 19011–19109 e 60911–60939); personagem de nível 95 (painel → progressão).
- **Dado do NA:** nome, nível, objetivos, EXP e quem pede cada fase; atributos dos monstros (HP escalado pela proporção do Lugh, 0,42); nos mapas, os pontos de nascimento, as travas, as pontes, o elevador, as câmeras e as cenas de abertura; falas da história e títulos.
- **Reconstrução (comparar com o que o operador lembra do NA):** quais monstros há em cada sala e quantos; qual mapa é de qual batalha, menos os do Lubash (`3_26k`), do Ergash (`3_26e`), do Ruffman (`3_26g_02`) e do Rupacitus (`3_26l`), que o próprio mapa indica; pesos dos drops; raid para 8 jogadores e fases já reveladas no quadro; em qual mapa cada conversa acontece e em que fala cada gatilho toca; o lugar e o desenho de Aidan no quadro.
- **Pare e relate** se o cliente fechar ao carregar um mapa ou quando um chefe nascer, com o mapa e o momento.
Limites conhecidos: as variantes `_equal` (Ein Lacher) e o Ancient Rupacitus ficam fora; os pergaminhos `underseal` e `truth` e a caixa do modo herói também.
Em toda batalha livre, conferir: banner e retrato de quem pede, objetivos em inglês, portas que abrem quando a sala fica limpa, nenhum monstro invisível, parado ou em pose T, golpes com dano e som, chefe com nome e barra de vida, drops, e relogar com os itens na bolsa.

### N95-10a — Fort of Oblivion (`quest_s3_ep9_strong_free_battle`): `3_26a` → `3_26b`
Pré-condição: a comum. Checkpoint dos mapas de Aidan e dos goblins novos.
- [ ] Quadro da Temporada 3 → uma região a mais, **Aidan** ("Lv. 95 - 100"), abaixo de Berbhe e Jardin, acesa; o ícone é o do NA (uma fortaleza de gelo) e passar o mouse mostra o nome e a imagem dela, o gigante de coroa, não a do chefe de Donegal.
- [ ] Aidan → sete batalhas livres e a raid, nível 95.
- [ ] `3_26a`: goblins de Aidan (normal, arqueiro, bombardeiro, berserker) nas salas; os de cima dos muros pulam para baixo.
- [ ] `3_26b`: os portões laterais soltam um berserker cada; no fim, o **Striker Antinoff**.
- [ ] Quebrar 5 armaduras conta o objetivo extra.

### N95-10b — Supply Lines (`quest_s3_ep9_magic_free_battle`): `3_26h` → `3_26e`
- [ ] `3_26h` se joga até o fim; `3_26e` tem a estátua de Cichol inteira e o ponto de gancho antes da última trava.
- [ ] **Quartermaster Ergash**: magias com efeito, dano e som.

### N95-10c — Cold Comfort (`quest_s3_ep9_icebound_free_battle`): `3_26c` → `3_26g_01`
- [ ] `3_26c`: limpar a terceira sala quebra o gelo e desce as escadas; só depois se chega ao gancho.
- [ ] `3_26g_01`: a ponte do segundo caminho (alavancas A e B) se passa com a câmera de lado, que volta no fim. Com ela não se ataca nem se usa arma secundária (como no NA), e não há monstro nesse trecho. Um Conall de gelo guarda o salão antes do chefe.
- [ ] **Cold Shaban**: golpes de gelo e pisão. Matar 7 soldados de gelo com ataque normal conta o objetivo extra.

### N95-10d — Repeated Alert (`quest_s3_ep9_breeder_free_battle`): `3_26d` → `3_26g_02`
- [ ] A terceira sala de `3_26d` acorda com a porta da segunda.
- [ ] **Trainer Ruffman** chama os lobos, que atacam e morrem.
- [ ] Matar 3 goblins com lança e pegar "magic_powder" contam os objetivos extras.

### N95-10e — Light's Warning (`quest_s3_ep9_guardian_free_battle`): `3_26f` → `3_26g_03`
- [ ] Baús entre os soldados de gelo: o que é mímico acorda quando se chega perto ou se bate, com nome próprio; o monte de ouro também se mexe.
- [ ] **Holy Warrior Amos** chama as pedras de gelo e arremessa o escudo.

### N95-10f — Broken Interdiction (`quest_s3_ep9_glodarmor_free_battle`): `3_26j` → `3_26g_04`
- [ ] `3_26j`: salas do tesouro, com moedas, mímicos e ouro na última. Nenhuma porta espera por eles.
- [ ] `3_26g_04`: ponte giratória, gancho e cano funcionam. **Guardian Rashanad** luta com o martelo.

### N95-10g — Greed's End (`quest_s3_ep9_greed_free_battle`): `3_26i` → `3_26k`
Checkpoint do elevador.
- [ ] `3_26i`: ao entrar, o elevador leva o grupo; vêm cinco ondas, umas a cada 30 segundos, e goblins que pulam das bordas. Depois da quinta onda ele chega ao salão de baixo. Se ele não parar, esperar 90 segundos e relatar.
- [ ] `3_26k`: a cena de abertura do Lubash toca; no fim dela, ou ao pular, nasce o **Lubash the Usurper**, com a coroa.
- [ ] Quebrar o ponto fraco conta o objetivo extra.

### N95-10h — Distorted Truth (`quest_s3_ep9_rupacitus`, mapa `3_26l`)
Pré-condição: a comum. Checkpoint do mapa `3_26l` e da classe `npc_rupacitus`.
- [ ] Cena de abertura → no fim dela, ou ao pular, o Rupacitus nasce, com nome, barra de vida e música.
- [ ] Ele entra na água → aviso "Attack the swimming Rupacitus with spears to force it out of water."; nada pelas trilhas do mapa; acertar lanças o tira da água e conta o objetivo "Force Rupacitus Out of Water (P)".
- [ ] Lança-bomba ("Spear Bomb") do mapa: aparece na mão com ícone, é arremessada, gruda e explode.
- [ ] Bolhas → o jogador atingido sobe preso na bolha; uma lança a estoura e o solta. Aviso "You can pop the bubbles using spears…".
- [ ] Ele come ouro → aviso e contador "Greed block count" na tela; bater na boca ou na cabeça com lança interrompe. Sem interromper, ele fica mais violento.
- [ ] Morrer e renascer → volta para a arena com as lanças e a música, sem ficar preso.
- [ ] Ele morre → fase completa, "Break Off Part of Rupacitus" se a parte quebrou, drops (a lista da Arcana e "Rupacitus Scale"). Relogar → itens preservados.

### N95-10i — The Birch Forest, Forest Edge e Back to the Forest (`quest_s3_ep9_story01` a `03`)
Pré-condição: a comum, com a história na fase que dá cada uma. **Não** aparecem no quadro antes disso. As três ficam sem banner: o NA também não tem.
- [ ] `story01` (`3_26a`) e `story02` (`3_26a_1`): o objetivo é o **Conall Ancient**; `story03` passa pelos dois mapas.
- [ ] No fim, a tela escurece e abre na conversa, dentro da missão.

### N95-10j — História S3E09 (12 principais) e as três primeiras do arco seguinte
Pré-condição: a comum; servidor e perfis publicados juntos.
- [ ] Personagem que **já tinha terminado** `S3E08_EX_M04` (Hidden Path e a raid da Arcana) antes desta versão → ao entrar, a primeira do EP9 está aberta. Sair e entrar → continua uma só.
- [ ] Personagem que não terminou o episódio extra → ao entrar, nada do EP9 aparece.
- [ ] As doze seguem sozinhas, na ordem: The Birch Forest, Forest Edge, Antinoff, Ergash, Shaban, Ruffman, Amos, Rashanad, Ergash de novo, Lubash, Rupacitus, Rashanad de novo. Cada batalha termina numa conversa **dentro da missão**. Anotar tela preta que não sai, NPC sem modelo ou conversa que não abre.
- [ ] Ergash (1ª vez): a estátua de Cichol inteira; ele aparece no meio da conversa e some. (2ª vez): a estátua quebrada e as sombras dele e da Morrighan.
- [ ] Ruffman e Lubash: as sombras de Cichol e da Morrighan aparecem e somem durante a conversa.
- [ ] Rupacitus: Cichol aparece, entrega a pena da deusa (ela aparece no chão) e some.
- [ ] Última (`S3E09_M11`): a lua branca atrás da conversa fica vermelha em "The moon slowly turns red."; título do fim do episódio e uma cápsula de AP na bolsa.
- [ ] Sair da missão antes da conversa → a Caithleann, em Berbhe, conta a cena ou tem fala própria, e a história segue.
- [ ] Depois do EP9: três conversas novas, com a Bryn, o Meer e a Sereuha; a terceira dá "Back to the Forest" e termina com o aviso de que se pode seguir a história. O arco **para aí** (a próxima pede a raid do Balor).

### N95-10k — Equipamento do EP9
Não há o que testar: o NA **não tem** arma, armadura, conjunto, anel, receita nem peça de Combine Craft do Rupacitus ou do EP9. As peças de nível 95 que a raid derruba servem ao equipamento do Dullahan (N95-6b).

### N95-11 — A fenda de Berbhe: Peer into the Rift e a história SuicideSquad (comum às entradas N95-11a e N95-11b)
Pré-condição: conteúdos `s3-ep6-fenda`, `s3-story` e `s3-berbhe-town` (antes `lab-berbhe-town`) preparados e aplicados na cópia; perfis republicados e `game` reiniciado (setores 16091, 16092 e 16099; `Feature` `SuicideSquad` ligada no banco do cliente e no do servidor); personagem de nível 80 ou mais que terminou `S3E06_M11_End`.
- **Dado do NA:** nome, texto, nível 80, um jogador só, 60 minutos, objetivo, EXP e AP; Mad Morbus de nível 83, com os atributos do NA já escalados pela regra dos conteúdos importados (HP 430.252 no laboratório; 1.024.000 no NA); as falas; a ordem (EP6 → estas três → interlúdio) e a hora em que a batalha é dada; a figura da praça, o gatilho e a placa, que já estavam no `t04`.
- **Reconstrução:** os mapas do caminho e os monstros de cada sala (os mesmos da batalha livre "Deep Corruption"); drops (a lista dos chefes do EP6); o botão "Story" da figura; quem fala as linhas sem nome da cena final; o fundo da cena (a sala do chefe).
Limites conhecidos: a batalha fica sem banner, porque o NA também não tem. A figura **não** mostra "Redeemers Departure" nem "Redeemers Shop": o modo Redeemers não existe no laboratório, mas a placa da praça usa esse nome. A história "Pulldown" (`SuicideSquad_M04`) fica fora, porque pede a raid da Neamhain desse modo.

### N95-11a — A figura da praça e as três histórias
Pré-condição: a comum.
- [ ] Personagem que **já tinha terminado** o EP6 antes desta versão → ao entrar, "SuicideSquad_M01" está aberta (pede para falar com Tuathal). Sair e entrar → continua uma só. Quem já estava no interlúdio, em Donegal ou em Aidan mantém a outra história também aberta.
- [ ] Personagem que não terminou o EP6 → ao entrar, nada disso aparece.
- [ ] Praça de Berbhe → a figura encapuzada está lá, com a placa; chegar perto abre a conversa com **Tuathal** ("..."), com "Story" e "End Conversation".
- [ ] 1ª história: Tuathal → Jornin → Romu → Caithleann → Tuathal outra vez, com duas respostas à escolha ("...What are you?" e "Did Cichol send you?"); as duas levam à mesma fala e à história seguinte.
- [ ] 2ª: Machina → Tuathal → Lechaud (no templo; na loja geral, para quem já passou do EP7) → Machina.
- [ ] 3ª: Jornin → Caithleann → Machina → Tuathal, que dá a batalha "Peer into the Rift".
- [ ] Depois da batalha, falar com a Caithleann: "Proceeding with the Main Stream." → a história se completa e o interlúdio da Ceara abre (para quem já o fez, nada muda).
- Se a figura ou o gatilho não aparecerem, relate e siga com N95-11b só se a história já tiver dado a batalha.

### N95-11b — Peer into the Rift (`quest_suicidesquad_rock`): `3_20e` → `3_20g`
Pré-condição: a 3ª história na fase da batalha. Antes disso ela **não** aparece no quadro.
- [ ] Quadro da Temporada 3 → Berbhe → "Peer into the Rift", nível 80, partida para um jogador só; objetivo "Defeat Mad Morbus".
- [ ] As salas do `3_20e` e do `3_20g` como em "Deep Corruption"; na última, o **Mad Morbus**, com nome, barra de vida e os golpes dele (rolar, pular, dois braços).
- [ ] Ele morre → fase completa, EXP, drops; a tela escurece e abre na sala do chefe, **dentro da missão**, com a conversa: Voice, "...?", Voice, Neamhain, "And you?", Neamhain. Voltar à cidade no fim.
- [ ] Sair antes da conversa → a Caithleann, na estalagem, mostra a fala da Neamhain, e a história segue.
- [ ] Relogar → história e itens preservados; a batalha pode ser repetida pelo quadro.

### N95-12 — Ein Lacher: loja, história e as 28 batalhas igualadas (comum às entradas N95-12a a N95-12e)
Pré-condição: conteúdos `ein-lacher` e `s3-story` preparados e aplicados na cópia; perfis republicados e `game` reiniciado; `Feature` `EqualQuest` ligada no banco do cliente e no do servidor; personagem de nível 90 ou mais. Para a loja, os selos ("Honor Medal", `equalquest_stamp`) podem ser dados pelo painel de administração.
- **Dado do NA:** as 28 batalhas até o nível 95, um jogador, 30 minutos, e o objetivo de cada uma; o chefe na dificuldade 999 (HP 423.000 e defesa 4.000, **sem** a escala do laboratório); a arma secundária barrada; as falas; os preços e a ordem da loja; o gatilho que leva o jogador direto ao chefe.
- **Reconstrução:** os setores (o último mapa da batalha comum, só com o chefe); o que as quatro histórias dão (o título "Enter the Fog" na primeira, o emblema da medalha em cada cerimônia); a ordem de algumas falas; a frase do vendedor, que o NA só tem em coreano.
Limites conhecidos: os efeitos de comida não existem no servidor, por isso as duas poções de bônus do modo não funcionariam (a de EXP não é vendida; a de AP, como no NA, é trocada por uma cápsula de AP). Só 39 dos 160 títulos do modo podem ser alcançados com estas 28 batalhas.
Personagem de teste: cada fase só parte com a batalha comum já vencida (`clear_count` > 0). Uma personagem levada ao nível pelo painel **antes de 23/12** precisa da progressão refeita (painel → Personagens → alcançar o nível 95, fora do jogo). Medido na MiriLab em 24/12: história principal parada em `S2E01_M01_Milled`, 33 batalhas da Temporada 3 e da fenda sem vencer e 15 das 28 fases recusadas. Refazer conclui a história principal até o EP9: para jogar as histórias (N95-9d, N95-10j, N95-11b), usar outra personagem, com o alvo em 90 (a história para em `S3E07_M03_GoOut`) ou em 85 (para em `S3E06_M03_Vanish`); os dois pontos são estimativa lida do perfil, a prévia do painel mostra a lista exata.

### N95-12a — Loja do Ein Lacher
Pré-condição: a comum; 300 selos na mochila.
- [ ] Colhen, vendedor de selos: botão "Ein Lacher Shop" logo depois da loja dele → "These are all goods from Ein Lacher." e a loja abre. O mesmo no vendedor de Rocheste.
- [ ] 16 linhas, todas com ícone, nome e texto em inglês: dois Seal of Bravery (1 e 2 selos), "Extra AP Potion" (10), **"Ein Lacher Special Pass" (10)**, nove emblemas "Emblem: ..." (200) e três pergaminhos de cerimônia (1).
- [ ] Comprar o passe → 10 selos a menos; sem selos bastantes a compra é recusada.
- [ ] "Extra AP Potion", botão direito → vira "AP 1000 Capsule".
- [ ] Um emblema, botão direito → abre e dá o emblema correspondente. Tentar usar o emblema e relatar o que acontece (não verificado no servidor).
- [ ] Relogar → itens e selos preservados.

### N95-12b — Histórias "Abandoned Training Site" e as três cerimônias
Pré-condição: a comum; nenhum selo na mochila.
- [ ] Ao entrar com nível 90 ou mais, a história "Abandoned Training Site" está aberta. Abaixo do 90, não aparece.
- [ ] Marrec → a conversa, com Aidan entrando no meio → falar com **Tieve**, no templo.
- [ ] Tieve → a conversa → volte com um selo. Falar outra vez sem selo: ela diz que ainda não, e a história fica.
- [ ] Com um selo → a conversa final, a história se completa e vem o título "Enter the Fog". O selo **não** é tirado.
- [ ] Comprar e usar "Story: Gold Medal Ceremony" → a história abre com Aidan. Na segunda conversa, sem o título de medalha de ouro, ele recusa e a história fica; com o título (pelo painel), vem o emblema de ouro e ela se completa. O mesmo com prata e bronze.
- [ ] Relogar → histórias e título preservados.

### N95-12c — As 28 batalhas
Pré-condição: a comum; a batalha **comum** de mesmo nome já vencida pelo personagem; entrar pelo launcher da cópia de laboratório (Preparação, passo 3). Um cliente publicado (versão 7 ou anterior) pode entrar, mas não recebe nada do modo: só a DLL nova se anuncia ao servidor. Só um conjunto sorteado aceita entrada gratuita a cada dia, que vira às 7:00 UTC; nas outras, é preciso o "Ein Lacher Special Pass" (N95-12a).
**Checkpoint, antes de tudo (uma batalha só):**
- [ ] 1. Menu inicial ou barra de baixo → botão novo "Depart" → a janela abre com "Quest", os barcos e **"Ein Lacher"** aceso. "Quest" ainda abre o mapa de missões, e os botões antigos de missões e barcos continuam iguais.
- [ ] 2. "Ein Lacher" → a lista com as batalhas, os níveis, as estrelas por classe, as liberadas hoje e as medalhas (vazias).
- [ ] 3. Criar o barco de uma batalha liberada (a nº 73, se estiver no dia; senão, com o passe) e começar → o personagem aparece junto do chefe. Anotar o dano de um golpe comum e o de um golpe do chefe.
- [ ] 4. Terminar, voltar à cidade e fazer a batalha **comum** do mesmo chefe → o dano volta ao normal do personagem. Se continuar igual ao do passo 3, **pare e relate**: o modo não desligou.
- [ ] 5. Se no passo 3 o dano já for o normal do personagem, **pare e relate**: o modo não chegou a ligar.
**Regras (depois do checkpoint):**
- [ ] Vencer sem cair e com poucos golpes levados → medalha e selo no aviso; a lista mostra a medalha; relogar → continua lá.
- [ ] Título do modo com ataque, ataque mágico, equilíbrio ou crítico (pelo painel, por exemplo o 420710: +6 de ataque e de ataque mágico) → a janela do personagem mostra o aumento; relogar → continua.
- [ ] Entrar de novo na mesma batalha no mesmo dia, sem passe → recusa. Com passe → entra e o passe é gasto. Sair no meio → a jogada não volta.
- [ ] Batalha cuja versão comum nunca foi vencida → recusa com o texto próprio.
- [ ] Usar poção → recupera vida, e a marca "sem poção" não aparece na lista.
- [ ] **Calibração (provisória):** anotar, por batalha, a classe, a arma, o tempo até vencer e se o dano do chefe pareceu justo. O tempo de referência é de 3 minutos. Os três números de cada fase mudam no painel → Ajustes de jogo.
**Diferenças conhecidas do NA:** o barco usa a janela do 1.69; a guilda vai para a última posição do menu inicial; o nome do item no aviso não abre a dica.
Em todas: aparecer já junto do chefe, sem inimigos comuns no caminho; vida e dano iguais para qualquer equipamento; arma secundária de arremesso barrada; sem drops; voltar à cidade no fim. Primeiro uma só (nº 73); as outras depois que ela passar.

| | Nº | Batalha | Fase (`quest_…_equal`) | Chefe | Mapa | Diferença |
|---|---|---|---|---|---|---|
| [ ] | 28 | Garden of Tears | `s3_ep1_regina` | Regina | `3_05_equal` |  |
| [ ] | 29 | Temple of the Fallen Moon | `s3_ep3_ancient_glasgavelen` | Lord Glas Ghaibhleann | `3_11` | começo da raid, sem gatilho do modo |
| [ ] | 30 | Radiance | `s3_ep4_lughlamhfada` | Lugh Lamhfada | `3_15_equal` |  |
| [ ] | 73 | Ben Chenner Entrance: Callidus | `s3_ep1_woodenelf_free_battle` | Callidus | `3_04_equal` |  |
| [ ] | 74 | Ben Chenner Trailhead: Akadus | `s3_ep2_woodenelf_free_battle` | Akadus | `3_09_equal` |  |
| [ ] | 75 | Ben Chenner Summit: Valus | `s3_ep4_woodenelf_free_battle` | Valus | `3_14_equal` |  |
| [ ] | 80 | World of Pain | `s3_ep6_captain_free_battle` | Judge Jamiroff | `3_20c` |  |
| [ ] | 81 | The Devil's Cook | `s3_ep6_cook_free_battle` | Orlaith | `3_20j` |  |
| [ ] | 82 | The Operating Room | `s3_ep6_doctor_free_battle` | Odhran the Maniac | `3_20g` |  |
| [ ] | 83 | Rescue Mission | `s3_ep6_special_forces_free_battle` | Captain Baethan | `3_20c` |  |
| [ ] | 84 | A Moment's Notice | `s3_ep6_sixeye_free_battle` | Hexad | `3_20j` |  |
| [ ] | 85 | A Long, Dark Path | `s3_ep7_saw_free_battle` | Eviscerator | `3_22b` |  |
| [ ] | 86 | Frozen Land | `s3_ep7_dubanak_free_battle` | Duvanak | `3_22c` |  |
| [ ] | 87 | You Only Live Once | `s3_ep7_cannon_free_battle` | Abadok | `3_22g` |  |
| [ ] | 88 | Impermanence | `s3_ep7_arcbard_free_battle` | Erkanbald | `3_22g_night` |  |
| [ ] | 89 | What to Believe In | `s3_ep7_johanus_free_battle` | Johanus | `3_22h_mboss` | segundo gatilho do mapa (sala do Johanus) |
| [ ] | 115 | En Route | `s3_ep4_01` | Ancient Werewolf | `3_12_equal` | a loba espera na sala 5, não no fim do mapa |
| [ ] | 116 | The Price of Failure | `s3_ep8_aessidhe` | Aes Sidhe | `3_24` |  |
| [ ] | 117 | The Missing Soul | `s3_ep7_dullahan` | Dullahan | `3_23` |  |
| [ ] | 118 | Iron Fist | `s3_ep8_extra_arcana` | Arcana | `3_25` |  |
| [ ] | 119 | Distorted Truth | `s3_ep9_rupacitus` | Rupacitus | `3_26l` |  |
| [ ] | 120 | Fort of Oblivion | `s3_ep9_strong_free_battle` | Striker Antinoff | `3_26b` |  |
| [ ] | 121 | Supply Lines | `s3_ep9_magic_free_battle` | Quartermaster Ergash | `3_26e` |  |
| [ ] | 122 | Light's Warning | `s3_ep9_guardian_free_battle` | Holy Warrior Amos | `3_26g_03` | o começo também dispara o gatilho do chefe |
| [ ] | 123 | Repeated Alert | `s3_ep9_breeder_free_battle` | Trainer Ruffman | `3_26g_02` |  |
| [ ] | 124 | Cold Comfort | `s3_ep9_icebound_free_battle` | Cold Shaban | `3_26g_01` |  |
| [ ] | 125 | Broken Interdiction | `s3_ep9_glodarmor_free_battle` | Guardian Rashanad | `3_26g_04` |  |
| [ ] | 126 | Greed's End | `s3_ep9_greed_free_battle` | Lubash the Usurper | `3_26k` |  |

Os mapas com final `_equal` são os do NA ao lado dos do 1.69: conferir que a batalha **comum** de cada um (por exemplo "Ben Chenner Entrance: Callidus") continua igual.

### N95-12d — Painel de conquistas e relação de títulos
Pré-condição: N95-12c, passos 1 a 5, aprovado; pelo menos uma batalha vencida com medalha. As medalhas já ganhas contam.
- [ ] 1. Abrir a lista do Ein Lacher → ao lado dela aparece o painel das medalhas, com o total de ouro, prata e bronze igual ao que a lista mostra. **Pare e relate** se o cliente fechar ao entrar na cidade ou ao abrir a lista.
- [ ] 2. Escolher uma batalha → o detalhe toma o lugar das medalhas; fechar o detalhe → as medalhas voltam.
- [ ] 3. Botão "Achievement" → a relação dos títulos, com progresso e meta; as duas ordenações mudam a ordem. Só aparecem os 39 títulos que estas batalhas alcançam.
- [ ] 4. Os atributos ganhos sobre o máximo batem com a janela do personagem depois de um título novo.
- [ ] 5. Vencer mais uma batalha → painel e títulos atualizados sem relogar. Relogar → iguais.
**Diferenças conhecidas do NA:** grupo sem nenhum título recebido não aparece; "View battle" não faz nada, como no NA.

### N95-12e — Classificação por batalha e total
Pré-condição: N95-12d, passo 1. Só entram vitórias de **ouro** jogadas com o servidor de 24/12 em diante, separadas por classe e arma. Nota = 300 menos os segundos. Para ver outras linhas é preciso mais de um personagem com ouro.
- [ ] 1. Escolher uma batalha → à direita do detalhe abre a classificação dela: até 15 linhas, a própria nota e o tempo. Sem ninguém, a janela abre vazia. **Pare e relate** se a lista ficar travada, sem aceitar clique.
- [ ] 2. Trocar a arma no filtro dessa janela → a lista da outra arma, ou vazia.
- [ ] 3. Botão da classificação total, no painel das medalhas → abre no histórico do dia (a posição às 7:00 UTC, vazio no primeiro dia).
- [ ] 4. Tempo real → até 30 linhas por classe e arma; trocar de página e de classe.
- [ ] 5. Buscar um nome que está na lista → a página dele; um nome que não está → aviso, e a janela continua respondendo.
- [ ] 6. Depois das 7:00 UTC do dia seguinte → o histórico mostra o resultado da véspera, com a medalha da posição (1–2 ouro, 3–5 prata, 6–10 bronze).
- [ ] 7. Posição das duas janelas na tela e textos: relatar o que ficar fora do lugar ou sem texto.
**Escolhas nossas, a confirmar:** tempo acima de 300 s vale 0; o prazo de 30 dias sem entrar vale também na classificação por batalha; empate na total fica com quem completou a soma primeiro.

### N95-13 — Figura de carregamento e minimapa dos mapas do NA (EP5 a EP9, a fenda e Berbhe)
Pré-condição: conteúdos aplicados de novo na cópia depois de 2026-12-24. Pode ser visto junto com qualquer entrada acima.
- [ ] Partir para uma batalha de cada episódio e entrar em Berbhe → a tela de carregamento mostra a figura do mapa, não a genérica. Sem figura no próprio NA: `3_19_ex` (raid do EP5), `3_26l_ds` e os mapas de cena com final `_ending`.
- [ ] Dentro da batalha → o minimapa mostra o desenho do mapa e a posição do personagem confere. Sem minimapa no próprio NA: `3_22g_night` ("Impermanence") e os mapas `_ending`.
- [ ] `3_20a`, `3_20h` e `3_26i` (vários andares) → o desenho muda ao trocar de andar.

### N95-14 — Materiais de metal do NA e modelos de nome longo (CS4)
Pré-condição: cópia de laboratório aplicada em 2026-12-25 (`stdshader_dx9.dll` `381fadbd…`; a `5bcce325…` de 24/12 fechava o jogo no primeiro material `heroes_pbs`, `datacache.dll` `d419197e…`), jogo aberto pelo `vindictus-launcher.exe` da cópia. Faça o passo 1 antes de qualquer outra entrada: as duas DLLs valem para o jogo inteiro.
- [ ] 1. Entrar com uma personagem antiga e andar pela cidade → tudo igual a antes. **Pare e relate** se o cliente fechar ao abrir, ou se algo aparecer branco em linhas (*wireframe*), preto ou em xadrez roxo.
- [ ] 2. Vestir a armadura e uma arma do Dullahan (pelo painel) e girar a personagem sob a luz → o metal reflete o ambiente e muda com o ângulo; antes era mais fosco. Mandar uma captura.
- [ ] 3. Miri: transformar em Dragon Knight → a armadura aparece direto no aspecto final, com brilho de metal. A Draker também.
- [ ] 4. Aes Sidhe e Arcana (o cavaleiro da morte que a acompanha) → as partes de metal com brilho, sem parte branca ou preta.
- [ ] 5. Distorted Truth (`3_26l`) → a armadura dos goblins e as peças de metal do cenário com brilho.
- [ ] 6. Batalhas de Donegal com o Deathfreeze → os monstros andam e atacam (animações com nome longo). **Relate** se um ficar parado de braços abertos.
- [ ] 7. A mesma sala com vários jogadores ou monstros de metal → anotar se o jogo ficou mais lento que antes.
**Para voltar atrás:** pedir ao Claude; as DLLs saem com `patch_native.undo` e os materiais anteriores estão guardados.

### N95-15 — Entrar na cidade com Delia ou Miri (relato de 24/12)
Relato: com as DLLs `63603dec…`/`106ea83d…` o cliente fechava uns 2 s depois de carregar Colhen com a MiriLab (`client.dll` `0x387da6b0`). Causa: a cópia "original" de funções que o nosso C++ substitui perdia o remendo das classes novas. Não tinha relação com a progressão refeita.
Pré-condição: cópia de laboratório com `client.dll` `557a33b0…` e `server.dll` `3eac8d85…`, jogo aberto pelo `vindictus-launcher.exe` da cópia.
- [x] 1. Entrar com a MiriLab → Colhen carrega sem o cliente fechar (operador, 24/12, com as DLLs `71cd3568…`/`0715aa0e…`). Andar ficou para o N95-16.
- [ ] 2. Entrar numa batalha qualquer com ela e usar as habilidades da Miri → combate normal, sem fechar. **Relate** se a personagem ficar com o modelo, as armas ou os golpes de outra classe.
- [ ] 3. Se houver uma Delia: os mesmos dois passos.
- [ ] 4. Uma personagem de classe antiga (Lann a Hagie) entra na cidade e numa batalha → tudo igual a antes.

### N95-16 — Andar com a Miri e com a Delia (relato de 24/12)
Relato: com as DLLs `71cd3568…`/`0715aa0e…` a MiriLab entrou em Colhen, mas qualquer tecla de andar levava para a frente e a direção não seguia o mouse. Causa: as cinco condições de animação que o gancho e o Arcana do NA usam tinham recebido os números 122 a 126, que já eram da Delia e da Miri; a 126 da Miri ("pode virar Dragon Knight") valia também como "manter a direção da caminhada" da câmera do Arcana. As do NA passaram para 128 a 132, fora do conjunto de 128 do 1.69.
Pré-condição: jogo fechado e aberto de novo pelo `vindictus-launcher.exe` da cópia, com `client.dll` `557a33b0…` e `server.dll` `3eac8d85…`.
- [x] 1. MiriLab em Colhen: W, A, S e D → cada tecla leva para o seu lado em relação à câmera; girar o mouse andando muda a direção (operador, 24/12).
- [ ] 2. Numa batalha com ela: andar, correr, esquivar e atacar → como antes das DLLs de 23/12. **Relate** se o ataque comum virar chute ou se alguma tecla de habilidade não responder (a condição 125 dela também colidia, com "só chuta").
- [ ] 3. Com a Miri: Fiery Evasion (Tab) e Flamebreath com a barra cheia, e a transformação em Dragon Knight (SP4) → funcionam como antes.
- [ ] 4. Com uma Delia, se houver: guarda, golpe na guarda e SP3 → como antes (as condições 122 a 124 dela colidiam com as do gancho).
- [ ] 5. O gancho de corda numa batalha que o tem (Eochaid): disparar, emendar numa segunda âncora e soltar → como no teste de 23/12.
- [ ] 6. Arcana (`s3_ep8_arcana`), se chegar lá: no trecho de tiro a personagem só anda e chuta, e na câmera fixa a caminhada mantém a direção enquanto as mesmas teclas ficam apertadas.

### N95-17 — Eochaid invoca os vermes, Tab da Miri, capas das regiões e stamina (relato de 24/12)
Relato: (a) o jogo fechou (`server.dll` `0x400f366e`) quando o Eochaid invocou os monstros que explodem; (b) o Tab da Miri não esquivava; (c) Aidan, Jardin e Donegal mostravam a mesma capa no quadro; (d) a stamina da Miri acabava rápido mesmo com Battle Respiration no máximo.
Causas: (a) os monstros do NA respondem números de classe de IA de 108 a 126 e a tabela de relações do 1.69 só tinha 108 classes; (b) a tela Opções > Teclas, ao aplicar, apaga todas as teclas e religa só as da lista dela, e a linha do Tab da Miri estava estragada e sem a variável que a escolhe (o arquivo `config_miri_ex.cfg` foi regravado às 14:55 sem cinco teclas); (c) Jardin e Aidan usavam de propósito a arte de Donegal; (d) Battle Respiration está valendo (rank 13, recuperação no teto de 32/s), mas o Spineslash (`skill_miri_dragon_mark`), que no NA devolve stamina ao aparar, não tinha sido portado. Os custos dela são os do NA (12 por smash, 15 na esquiva), maiores que os das classes antigas no ExtremeMode (5 a 8): baixar é decisão do operador.
Pré-condição: jogo aberto pelo `vindictus-launcher.exe` da cópia, com `client.dll` `d957abbb…` e `server.dll` `b73dbe6e…`, conteúdo aplicado em 24/12 e `config_miri_ex.cfg` restaurado (2.883 bytes).
- [x] 1. Eochaid até ele invocar os vermes → eles nascem, correm para o jogador e explodem; o jogo não fecha (operador, 24/12: combate funcionando). **Relate** se os vermes ficarem parados ou atacarem o Eochaid.
- [ ] 2. As batalhas com Morbus, Deathfreeze, Aes Sidhe, Arcana e Rupacitus, quando chegar nelas → os monstros atacam o jogador e não uns aos outros.
- [ ] 3. Tab com a Miri (com nível de Flamebreath acima de zero) → Fiery Evasion.
- [ ] 4. Teclas: roteiro MI48 em `docs/client-tests/C4-miri.md` (aplicar Opções > Teclas com a Miri e conferir que Tab, Enter, `\` e T continuam).
- [ ] 5. Quadro de batalhas da Temporada 3, passar o mouse em Donegal, Jardin e Aidan → cada região com a sua capa (Dullahan; a mulher de cabelo roxo; o gigante de coroa) e o seu ícone (floresta nevada; portão na montanha; fortaleza de gelo). **Relate** capa ou ícone desalinhado ou em branco.
- [ ] 6. Spineslash: roteiro MI47 em `docs/client-tests/C4-miri.md` (golpes Fiery marcam até 3; aparar solta as marcas em explosões e devolve stamina).

### N95-18 — Eochaid: baús de corrente do chão reabertos (relato e decisão de 24/12)
Relato: só o baú da plataforma de cima deu corrente. Causa: os arquivos do NA atual (HK10) deixam os dois baús do chão sempre fechados. Decisão do operador em 24/12: reabrir. É regra nossa, diferente do NA (`server-native/src/chain_chests.cpp`).
Pré-condição: `server.dll` da cópia religada com `chain_chests.cpp`. O conteúdo não muda.
- [ ] 1. Antes da infecção (vida acima de 70 %) → os dois baús do chão não dão nada.
- [ ] 2. Quando ele se infecta → os dois baús do chão acendem; encostar em um → **3 correntes** (`hookshot_eochaid`), sem prazo. O baú apaga e reabre em 10 s; o outro continua aberto.
- [ ] 3. Lançar no parasita → cada lançamento gasta uma, acertando ou não; dá para lançar três vezes. Uma só corrente com a corda esticada arranca o parasita. **Relate** se sumirem todas no primeiro lançamento.
- [ ] 4. Com correntes sobrando, encostar de novo num baú do chão → volta a 3 (não soma).
- [ ] 5. O baú de cima continua como era: 1 corrente por 120 s, só com ele pendurado. Com 2 ou 3 correntes na mão, encostar nele não muda nada.
- [ ] 6. Quando ele volta ao normal (abaixo de 20 % de vida) ou morre → os baús do chão fecham e não reabrem.
- [ ] 7. **Relate** se ficou fácil demais (derrubar o chefe várias vezes seguidas) ou se a luz do baú não acompanhar o abrir e fechar.

### N95-19 — Eochaid: a tecla E que não sumia e o chefe afundando ao descer (relato de 24/12)
Pré-condição: `client.dll` e `server.dll` da cópia religadas com a correção (`minigame_panel.cpp` e `eochaid.cpp`). O conteúdo não muda.
- [ ] 1. Com o chefe na escalada, chegar às costas dele → a mão com "EClick" aparece e os dois desenhos se alternam; apertar E → some em 0,2 s.
- [ ] 2. Nas costas, a tecla volta a aparecer; apertar E → solta e a tecla some. Em outra subida, não apertar → some sozinha antes de ele sacudir, e não volta depois de cair na plataforma.
- [ ] 3. Chegar perto e se afastar sem apertar → some. Sair da batalha com a tecla na tela → a cidade abre sem ela.
- [ ] 4. Depois das pedras, ele salta da plataforma → cai sobre o chão da arena e fica nele. **Relate** se ainda afundar: onde ele caiu e por quantos segundos.
- [ ] 5. A mesma tecla some também na Abominação, no Morbus e na Arcana, quando chegar nelas.

### N95-20 — Arcana: o jogo fechava no golpe forte do "infighter" (relato de 25/12)
Relato: na Arcana, depois de tirar uma barra, ela criou um efeito azul e o jogo fechou (`server.dll` `0x404f806f`). Causa: o efeito de estado `arcana_infighter` se retira quando o golpe forte do jogador acerta a Arcana (é o que dispara o efeito azul), de dentro da própria chamada; o laço do 1.69 que avisa os efeitos de um grupo relia o grupo já liberado. No NA o mesmo código passa porque o laço de lá guarda o fim antes. Os três laços desse formato agora param quando o grupo some.
Pré-condição: `server.dll` `26daab4f…` na cópia, jogo aberto pelo `vindictus-launcher.exe`.
- [ ] 1. Arcana (`s3_ep8_arcana`) até a fase em que o jogador recebe o "infighter": acertar o golpe forte nela → o efeito azul aparece, ela leva a quebra e o jogo continua.
- [ ] 2. Repetir até a segunda quebra ("arcana_broken_success") → a luta segue até o fim. **Relate** se o efeito de "infighter" ficar no jogador depois do golpe.

### N95-21 — Roda de missões, chat e scrolls novas (relatos de 25/12)
Pré-condição: conteúdo aplicado na cópia com o jogo fechado, `server.dll` `26daab4f…`, jogo aberto pelo `vindictus-launcher.exe`.
Nem o 1.69 nem o NA rolam a roda ou clicam nos pontos: os dois só trocam de página pelas setas pequenas do anel. A rolagem, os pontos clicáveis e o Enter que esconde o chat são nossos.
- [ ] 1. Shayla com a MiriLab, mais de 8 missões → girar a roda do mouse sobre a roda de missões passa de página; clicar num ponto abre a página dele; as setas do anel continuam.
- [ ] 2. Com 8 ou menos → a roda fica como era.
- [ ] 3. Na cidade, Enter e Enter de novo sem escrever → o chat some da tela. Enter outra vez → ele volta com a caixa aberta.
- [ ] 4. Escrever e mandar uma mensagem → o chat continua na tela. Com ele escondido, a mensagem que chega só aparece ao reabrir. **Relate** se o Enter deixar de abrir o chat ou se ele não voltar.
- [ ] 5. `+` do teclado numérico (tecla do chat nas Opções) → também esconde e mostra, como no original.
- [ ] 6. Pelo painel, pôr uma scroll nova numa arma (ex.: `chaos`, rank 6) → no jogo o item mostra nome, rank 6, efeitos em inglês e ATT maior.
- [ ] 7. Pôr uma scroll de efeito (ex.: `winds_coat_100`) e entrar numa batalha → o ícone do efeito aparece ao atacar. Antes deste passo **nenhum** efeito de scroll chegava à batalha. **Relate** o jogo fechar ao entrar na batalha.
- [ ] 8. Pôr uma scroll de artefato (ex.: `amplified`) no artefato, entrar na batalha e usar o artefato → o efeito dura 20 s. **Relate** se nada aparecer.

### N95-22 — Marketplace: falta de memória ao entrar na batalha (relato de 25/12)
Relato: "Global memory allocation failure" ao entrar numa fase depois de usar o marketplace. Causa: na primeira abertura da janela o 1.69 copiava o registro de todos os itens, cada um com a tabela `DyeableParts` inteira (586 linhas), e guardava as cópias até fechar o jogo. Agora os registros da janela apontam para a lista que já existe.
Pré-condição: `client.dll` da cópia religada com `market_items.cpp`, jogo aberto pelo `vindictus-launcher.exe`. Gerenciador de Tarefas aberto na linha do `Vindictus.exe`.
- [ ] 1. Na cidade, com a Miri, anotar a memória do jogo. Abrir o marketplace pela primeira vez → a memória sobe dezenas de MB (antes: perto de 1 GB) e a janela abre como antes.
- [ ] 2. Fazer 4 buscas (por nome, por categoria, por nível, uma bem ampla) → os resultados são os de sempre e a memória quase não muda.
- [ ] 3. Fechar, abrir de novo e buscar outra vez → a memória não sobe de novo e a janela funciona.
- [ ] 4. Entrar numa batalha, voltar à cidade e entrar em outra → sem "Engine Error". **Relate** a memória antes de abrir o marketplace, depois de abrir e dentro da batalha.
- [ ] 5. No tingimento, conferir um `inner` da Miri → continua tingível.

Segunda parte, `engine.dll`: o banco de itens também punha a tabela inteira em cada item, em toda sessão, com ou sem marketplace (medido fora do jogo: 1.005 MB para ler os itens, 80 MB com a correção).
Pré-condição: `engine.dll` `ab6fd919…` na cópia. Antes de trocar a DLL, anotar a memória de uma sessão nova parada na cidade.
- [ ] 6. Abrir o jogo com a mesma personagem e ir à cidade → perto de 900 MB a menos do que a anotação. **Relate** os dois números.
- [ ] 7. Inventário, dicas dos itens, loja, criação e tingimento → iguais a antes.
- [ ] 8. Batalha, voltar à cidade, marketplace, outra batalha e fechar o jogo → sem erro, inclusive ao fechar.

### N95-23 — Aes Sidhe: o jogo fechava ao carregar a fase; aviso do Messenger (relato de 25/12)
Relato: (a) ao entrar na fase do Aes Sidhe, erro em `materialsystem` (`0x39a5795`); (b) de vez em quando aparece "Connection to Nexon Messenger lost. Disconnected by server." e o jogo segue normal depois do OK.
Causas: (a) no shader `heroes_pbs` do NA, a função que diz para qual shader trocar não tirava da pilha o argumento que o motor passa; o primeiro material desse shader deixava a pilha 4 bytes fora do lugar. O Aes Sidhe foi a primeira fase com materiais desse shader desde que ele entrou (24/12); Dullahan, Arcana e Rupacitus também os têm. (b) o servidor fechava a conexão do Messenger depois de 10 minutos sem mensagem, e o cliente não manda nada enquanto o jogador não mexe no Messenger; o prazo passou a 12 horas. O servidor estava saudável e com memória de sobra.
Pré-condição: `stdshader_dx9.dll` `381fadbd…` na cópia; imagem do servidor de 25/12 com o prazo novo do Messenger; jogo aberto pelo `vindictus-launcher.exe`.
- [ ] 1. Entrar na fase do Aes Sidhe (`s3_ep8`) → carrega e a chefe aparece com as partes de metal com brilho. **Relate** metal branco, preto ou sem textura.
- [ ] 2. As fases do Dullahan, da Arcana e do Rupacitus carregam do mesmo jeito (é também o passo 4 do N95-14).
- [ ] 3. Jogar mais de 10 minutos seguidos sem abrir o Messenger → o aviso "Connection to Nexon Messenger lost" não aparece.
