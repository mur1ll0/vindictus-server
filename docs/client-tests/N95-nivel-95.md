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
- [ ] Lançar o gancho no olho da infecção → anotar o que acontece (quebra do ponto fraco ou nada; a reação de puxar a infecção é da classe nativa, N95-8).
- [ ] Ao sobrar 3 barras (30 %) → segunda animação (uma vez), mensagem "The power of the Infected Creature has gotten stronger…", ataque 25 % maior; ele segue atacando até morrer.
- [ ] Dano "invisível": o cone do olho (`eochaid_attack_big_eye`, 1.650 unidades, não esquivável, envenena até 3 níveis por 15 s; também no fim do salto para trás do modo infectado) → relatar se o veneno aparece no HUD.
Causa do relato: no 1.69 o modo `mode_change_lv1` só saía abaixo de 30 % de vida; quem encerra a infecção é o evento nativo `AE_EOCHAID_FORCE_AI_MODE`, que a classe substituta ignora. Os baús 1 e 2 só eram ligados aos 30 %. Correção: saída pela própria animação (como no NA e no `mode_change_lv2` do 1.69) e baús ligados também no começo da infecção.
Limites conhecidos (N95-8): sem escalada, montaria, quebra do ponto fraco com queda, balistas do céu nem pele infectada (o olho não aparece, `AE_CL_TEXTURE_TRANSITION` não existe no 1.69).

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
Limites conhecidos: as 7 batalhas livres de Donegal existem mas ficam ocultas (`S3EP7` desligada) até terem setores (N95-7); os objetivos `weakpoint_break` e `spirit_separation` não disparam; pergaminhos `underseal` e `truth` fora (o `EnchantInfo` do NA tem outro formato); raid para grupo depende do B5 (solo pelo caminho do B2).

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
- [ ] Combine Craft (o NPC do CC4) com peças `combine_wpart1_lv95_dullahan_5_1` + `combine_wpart2..5_lv95_5_1` (painel ou raid do Dullahan) → a lista mostra as armas e as 5 peças de placas do Dullahan, e a combinação dá o item.
- [ ] Bryn (Rocheste) → aba de craft: depois de completar a raid do Eochaid aparecem os brincos `earring_innocent_cry`/`tear` (já eram do 1.69); com `sealed_power_eochaid`, `combine_apart3_lv90_5_1` ×2, `gathering_orb_lvl2` ×10 e 350.000 de ouro o brinco sai. Os cintos da Abominação (`s3ep6_mountain_rare_belt`, `…_int_…`) aparecem sem missão; os anéis do Dullahan (`s3ep7_ring_rare`, `…_int_…`) depois da raid do Dullahan.
- [ ] Raid do Eochaid → cai a Essência do Eochaid (`sealed_power_eochaid`), além das 4 peças `etc_eochaid_*`.
Limites conhecidos: a raid da Abominação não existe no laboratório (classe nativa `CNPC_Habitant` e cidade de Berbhe fora, N95-0), então as peças `combine_*_lv90_habitant_*` não caem e as armas, escudos e placas da Abominação vêm da loja; avatares do Dullahan e da Abominação só pelo painel (as receitas do NA são do `S4EP12`); pergaminhos `underseal`/`truth` e as variações "rare"/CN do Dullahan continuam fora.
