# Roteiro de testes no cliente — N95 (conteúdo do NA até o nível 95)

Trilha paralela `docs/future/na-content/01-nivel-95-dullahan.md` (etapas N95-1 a N95-9). Primeiro corte pelo caminho A: os chefes que o 1.69 não tem nascem sobre a classe nativa `CNPC_NormalMonster` (`scripts/client/patch_npc_entities.py`), com os golpes do `npc_variations.txt` e da tabela de ações, **sem** as mecânicas próprias do NA. Tudo neste roteiro é **hipótese** até o operador confirmar.

> Camada N95 ligada no laboratório pelo marcador `.cache/private-content/stage-imports/enabled` (sem ele, servidor e cliente voltam ao conteúdo de antes do N95).

## Preparação
0. A camada já está ligada (marcador acima); as vendas do Ferghus vêm de `shops` em `scripts/content/stage_additions.json`.
1. Jogo fechado. A cópia `.cache/play-client` já está pronta (19/12/2026): `bin/server.dll` com o patch de entidades (`3873faf6…`; desde 21/12 `ac80b5eb…`, com o MI46 da Miri), `sql/heroes.db3` e pacotes com o conteúdo do EP5/EP7 (`scripts/client/apply_lab_content_additions.py --apply`). Para refazer do zero: `py -3.13 scripts/client/stage_na_content.py --content s3-ep7-donegal-dullahan`, depois o `apply` acima.
2. Servidor: perfis reexportados e `game` reiniciado por `py -3.13 scripts/content/refresh_item_content.py --force` (sem rebuild do Docker: o código do servidor não mudou). `docker compose ps` deve mostrar `game` saudável.
3. Abrir pelo `.cache/play-client/start-lab.bat` (conta `lab169_a`). Personagens: uma de nível 80+ para o EP5 e o Lugh; uma de nível 90 para o teto; uma de nível 95 para Donegal (painel → Personagens → progressão até o nível; ouro pelo painel para a loja).
4. Relatórios de queda: `Documents\Vindictus EU GM\Report Error`.
5. Pelo launcher (outro PC ou pasta instalada): o conteúdo deste roteiro vai na camada 4 do cliente (`docs/future/game-launcher.md` 4.7), publicada como versão nova no painel → Versões do cliente; o roteiro do launcher é o LV14 de `docs/client-tests/L-launcher.md`.

## Ordem de jogo (uma sessão)
1. **N95-2a (checkpoint):** raid do Eochaid. Se o cliente fechar quando o chefe nascer, pare aqui e relate: tudo o mais usa a mesma classe substituta.
2. **N95-2b:** raid do Lugh e drops.
3. **N95-5a:** personagem de nível 90 → missão qualquer → nível 91.
4. **N95-3/4/5:** personagem de nível 95 → Donegal → raid do Dullahan (checkpoint do mapa `3_23` do NA: se não carregar, pare e relate).
5. **N95-6:** loja do Ferghus, armas do Dullahan por classe.
6. **N95-7a a N95-7g:** as sete batalhas livres de Donegal, na ordem das entradas (a do Eviscerator primeiro).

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

### N95-2d — Eochaid: fase de infecção, ganchos e dano da terceira barra (relato de 21/12)
Pré-condição: cópia do cliente com as correções da camada de conteúdo (`scripts/client/eochaid_fixes.py`; aplicadas na cópia de laboratório em 21/12 por `apply_lab_content_additions.py --apply`; pelo launcher, a versão do cliente seguinte à 7); personagem de nível ≥ 80; raids sem limite diário ligadas no painel.
- [ ] Bater até ele perder 2 barras (abaixo de 80 % de vida) → a animação de infecção toca **uma vez**, a mensagem "Infected Creature takes over Yohaad…" e "Chain Hooks have been supplied…" aparecem e ele volta a atacar (golpes do modo infectado); nunca fica parado tomando dano.
- [ ] Ir a um dos dois baús rachados com luz (perto de (-923, 195) e (890, -2159) no mapa) → pega 3 Chain Hooks (`hookshot_eochaid_normal`) no subarma; o baú volta a dar ganchos 10 s depois.
- [x] Lançar o gancho no olho da infecção → nada (relato de 22/12). Não era erro do jogador: ver N95-2e, que troca o gancho por lança.
- [ ] Ao sobrar 3 barras (30 %) → segunda animação (uma vez), mensagem "The power of the Infected Creature has gotten stronger…", ataque 25 % maior; ele segue atacando até morrer.
- [ ] Dano "invisível": o cone do olho (`eochaid_attack_big_eye`, 1.650 unidades, não esquivável, envenena até 3 níveis por 15 s; também no fim do salto para trás do modo infectado) → relatar se o veneno aparece no HUD.
Causa do relato: no 1.69 o modo `mode_change_lv1` só saía abaixo de 30 % de vida; quem encerra a infecção é o evento nativo `AE_EOCHAID_FORCE_AI_MODE`, que a classe substituta ignora. Os baús 1 e 2 só eram ligados aos 30 %. Correção: saída pela própria animação (como no NA e no `mode_change_lv2` do 1.69) e baús ligados também no começo da infecção.
Limites conhecidos (N95-8): sem escalada, montaria, quebra do ponto fraco com queda, balistas do céu nem pele infectada (o olho não aparece, `AE_CL_TEXTURE_TRANSITION` não existe no 1.69). A quebra do ponto fraco com queda passou a existir por dados em 22/12 (N95-2e).

### N95-2e — Eochaid: arrancar a infecção com a lança (relato de 22/12)
Pré-condição: cópia com `eochaid_fixes.py` de 22/12 (mapa `3_19`, `npc_variations.txt` e os dois scripts de animação do Eochaid); personagem de nível ≥ 80; raids sem limite diário ligadas.
- [ ] Bater até a infecção (abaixo de 80 % de vida) → os dois baús com luz ligam. Pegar um baú → a subarma é a **lança** "Judgment of the Goddess" (`javelin_piercing_catacomb`), não o gancho. A mensagem do jogo continua falando em Chain Hook.
- [ ] Mirar o olho da infecção (no pescoço dele) e arremessar → a infecção quebra: ele cai (animação de uns 12 s) e volta aos golpes de antes da infecção. Anotar **quantas lanças** foram precisas.
- [ ] Depois de levantar, os baús ficam desligados; uns 90 s depois ele se infecta de novo e os baús voltam. Repetir a quebra.
- [ ] Abaixo de 30 % → segunda infecção; a lança também quebra.
- [ ] Efeito colateral a observar: infectado, ele agora pode ser derrubado por dano de queda (antes era imune). Relatar se cair com frequência demais.
Causa (lida no `server.dll`): o gancho entrega o acerto ao chefe por uma função da classe dele (posição `0x6b4` da tabela); só `CNPC_Glasgavelen`, `CNPC_Lavasat` e `CNPC_Zecallion` a têm, e na classe substituta ela é vazia. A lança usa o caminho genérico das algemas do `npc_ancient_glasgavelen` (`3_11`).
Limite conhecido: a infecção não se solta como objeto (`AE_WEAKPOINT_EVENT`) nem some do modelo.

### N95-2f — Eochaid: monstrinhos de infecção (relato de 22/12)
Pré-condição: `server.dll` da cópia `8fc201fc…` (entidade `npc_worm`); fechar o jogo antes de aplicar.
- [ ] Esperar o golpe das bolhas (`eochaid_attack_range_bubble`; também no modo infectado) → onde as bolhas batem no cenário nascem vermes vermelhos, no máximo 5 vivos, que correm até o jogador.
- [ ] Perto do jogador, ou depois de uns 8 s, o verme explode, com efeito e dano, e some.
- [ ] Três usos seguidos do golpe → o cliente não fecha e os vermes não se acumulam.
- [ ] Se o cliente fechar quando o verme nascer: guardar o relatório de queda e parar.
Causa: o 1.69 já tinha projétil, roteiro, golpe, modelo e linha de monstro (`MonsterInfo` 825); faltava só a entidade `npc_worm`.

### N95-2g — Eochaid: escalada e montaria (relato de 22/12, **não disponível**)
- [ ] Só observar: infectado, ele pode tocar a animação do pulo (`eochaid_pm_attack_climb_start`) → cai de volta e segue lutando. Não se pendura na parede, não derruba pedras e a tecla E nas costas dele não faz nada.
No NA: ele salta para a parede, a mensagem "Approach Eochaid to get on its back." aparece, quem está nas costas monta (E) e a câmera muda; depois ele cai e joga os jogadores fora. O salto, a pendura, a montaria e a câmera são código das classes nativas do chefe, do jogador e do cliente; não há correção por dados.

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

### N95-7 — Batalhas livres de Donegal (comum às entradas N95-7a a N95-7g)
Pré-condição: cópia do cliente aplicada com o conteúdo de 22/12 (`apply_lab_content_additions.py --apply`: modelos e armas dos kobolds do exército, dos sacerdotes e da Creta de gelo, arqueiros, golpes do Eviscerator e as cenas `maps/vcd/s3_ch2_ep3_*_start.vcd`); perfis republicados e `game` reiniciado (setores 17011–17071); personagem de nível 95 (painel → progressão).
- [ ] Quadro do barco → **Donegal** → além de "The Missing Soul" aparecem as sete batalhas: A Long, Dark Path; Frozen Land; Nothing to Lose; You Only Live Once; Impermanence; A Clue; What to Believe In (1 a 4 jogadores, uma dificuldade, nível 95).
- [ ] Battle Info de cada batalha (relato de 22/12 corrigido): o banner do chefe no título, o retrato de quem pede a missão, a descrição da batalha e os objetivos em texto ("Defeat Eviscerator"…), sem `HEROES_QUEST_GOAL_<n>`. Sem a história importada, as batalhas aparecem sozinhas a partir do nível 90 (não há NPC para liberar); partir exige nível 95.
- **O que é reconstrução (comparar com o que o operador lembra do NA):** qual mapa cada fase usa, a ordem dos mapas, quais monstros nascem em cada ponto e quantos, o prêmio dos monstros. **O que é dado do NA:** nome, nível, objetivos e EXP da fase, chefe, atributos dos monstros (HP escalado pela proporção do Lugh, 0,42), pontos de nascimento, portas e travas dos mapas.
- Regra das salas: a trava ou a porta abre quando morrem os monstros **contados** da sala. Os de emboscada (que pulam de cima) e os de cantos fora do caminho não contam. Metade dos pontos traz um segundo monstro depois que o primeiro morre.
- Em cada mapa, anotar: monstro sem modelo, em pose T ou sem arma na mão; monstro parado em cima de uma pedra; porta ou trava que não abre com a sala vazia (dizer a sala); lugar sem saída; textura roxa.
- **Pare e relate** se o cliente fechar: a classe substituta só foi testada em combate com o Eochaid; Morbus, Death Freeze e sacerdotes nunca lutaram no 1.69.
- Drops: chefes com a lista do Akadus (chefe da batalha livre de nível 80 do 1.69) com as peças de combinação de nível 95 (`combine_*_lv95_5_1`, `_4_1`, `_3_1`); comuns com a lista do guerreiro elfo do EP1 (pedra de melhoria, couro e tecido de nível 5).
Limites conhecidos: sem mecânicas próprias dos chefes (N95-8) e sem história; objetivos de bônus `armorbroken` e os de golpe normal podem não disparar. O portal do último mapa de cada fase fica fechado de propósito: a fase acaba com o chefe.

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
