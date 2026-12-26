# Guia de migração de conteúdo do NA por faixa de nível

Escrito em 22/12/2026 a pedido do operador, a partir do trabalho do nível 95 (trilhas N95 e BB, 19–22/12/2026). Serve de base para a próxima faixa (nível 100, depois 105) e deve virar uma skill do projeto. Regra de manutenção: **cada defeito novo que o cliente mostrar entra na seção 7** (sintoma, causa, correção, onde), no mesmo commit da correção.

O que este guia não repete: o método e os formatos estão em [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md); a meta e a ordem das regiões em [03-meta-ate-o-nivel-95.md](03-meta-ate-o-nivel-95.md); cada conteúdo tem o seu documento gerado (`s3-ep*.md`, `s4-ep*.md`); a cidade de Berbhe em [02-berbhe-cidade-e-historia.md](02-berbhe-cidade-e-historia.md); o histórico de cada etapa em `docs/history/session-log.md` (buscar pelo id da etapa, nunca ler inteiro).

## 1. Antes de começar

**Fontes (só leitura):**

| O quê | Onde |
|---|---|
| Arquivos do cliente NA | `F:\Games\vindictus\hfsExtracted` (o jogo foi removido; o operador pode baixar de novo se faltar algo) |
| DLLs do NA (x64) | `.cache\bin_x64` (`client.dll`, `server.dll`) |
| Banco de conteúdo do NA, legível | `.cache/na-db/heroes-plain.db3` |
| Banco de conteúdo do servidor 1.69 | `..\ServidorVindictus\Server\zh-tw-x-gm\Bin\heroesContents.db3` (abrir por `content_additions.connect(content_additions.SERVER_DATABASE)`, que já mostra as linhas da camada) |
| Cliente 1.69 original | `Vindictus1.69EN/` |
| Código original do servidor | `legacy/decompiled/` (C# descompilado; é a referência do comportamento) |
| Lista de conferência das batalhas | wiki oficial: `List:Battles_S3`, `List:Battles_S4` (só nome, região, nível e recompensa; abrir pelo navegador, a busca automática recebe 402) |

**Decisões que são do operador, pedir antes:** copiar arquivos do NA de um conteúdo novo para o laboratório; o teto de nível; se uma cidade ou região nova entra; a ordem das regiões. As do nível 95 estão em `01-nivel-95-dullahan.md` (seção 11) e em `03-meta-ate-o-nivel-95.md`.

**O que o cliente NA não tem** (ficava no servidor da Nexon) e por isso é sempre reconstrução: `Sectors`, `SectorGroupInfo`, `Entity`, `EntityAttribute` (qual mapa cada batalha usa, a ordem, o que nasce em cada sala), `MonsterDropItemInfo`, os XML de diálogo dos NPCs e da história, e o código de cada chefe para o `server.dll` 1.69.

## 2. Levantamento da faixa

1. Listar as batalhas da faixa no `QuestInfo` do NA por `QuestSet`, com nível, `Feature` e título (o texto `heroes_quest_title_<id>`), e comparar com o banco do servidor 1.69: **falta**, **tem a linha mas não tem `Sectors`** (aconteceu com o EP4 e o EP5) ou **já joga**. O levantamento do nível 95 está em `03-meta-ate-o-nivel-95.md` seção 1; refazer do mesmo jeito para a faixa nova.
2. Conferir com a lista da wiki se nenhuma batalha ficou de fora.
3. Para cada conteúdo, ler o documento gerado (`scripts/reverse/na_content_inventory.py`): classes nativas que faltam no `server.dll` 1.69, mapas, quantidade de arquivos, itens.
4. Ordenar pelo custo: primeiro o que usa classes e mapas que o laboratório já tem; depois o que pede classe nova.

## 3. As peças, na ordem em que se monta

Cada peça diz o que é dado do NA, o que é escrito à mão e onde fica.

### 3.1 Teto de nível

- `scripts/content/stage_additions.json`: `feature_values.MaxLevel` e `level_exp` (linhas do `LevelUpExpInfo` do 1.69 que estão `Disable` e são ligadas com uma `Feature` ativa).
- O 1.69 já traz os valores de EXP até o nível 200; o NA tem valores **diferentes** a partir do 95 (95 → 19.708.817 no NA, 16.692.161 no 1.69). Decidir com o operador qual usar ao subir para o 100.
- **A linha do nível-teto fica desligada** (no nível 95: linhas 90–94 ligadas). O jogo original aceita: `CharacterContents.GetLevelUpExp` devolve 0 para um nível sem linha. O servidor Rust recusava a ficha do personagem (seção 7, "progressão recusada"); corrigido em 22/12.
- Conferir depois de subir o teto: painel → progressão até o teto novo, relogar, ganhar EXP no teto (não sobe, EXP fica 0).

### 3.2 Linhas do banco (missões, monstros, itens)

- Um conteúdo é uma entrada em `contents[]` de `stage_additions.json`: `slug`, `quests` (regex dos IDs), `feature` (nome que o servidor passa a conhecer), `monsters` (regex de classes), `scale_from` (monstro que os dois lados têm, para escalar HP/ATK/DEF; no nível 95 foi o Lugh, 0,42 do HP do NA), `items`, `crafts`, `set` (valores trocados à mão, por exemplo `AutoReveal`).
- `py -3.13 scripts/content/stage_imports.py --content <slug>` grava `.cache/private-content/stage-imports/<slug>.db3` (fora do Git). A camada só vale com o marcador `.cache/private-content/stage-imports/enabled`.
- O NA repete linhas por `Feature` (`X&&!S4EP4`, `X&&S4EP4`): a linha escolhida é a da época do conteúdo (`era` do arquivo). Só as colunas que o 1.69 tem são copiadas.
- **Variações `_equal` (Ein Lacher) ficam de fora**: um objetivo `_equal` sem `QuestInfo` fez o servidor recusar todos os perfis (19/12).
- `Feature` nova precisa de linha em `feature_rows` (copiada de uma `Feature` que o 1.69 tem). Fase importada com a `Feature` desligada fica oculta; ligar só quando tiver setores.
- `AutoGiveLevel` e `AutoReveal`: sem a história, a batalha só aparece se `AutoReveal` for `True`. **Ligar `AutoReveal` antes de qualquer personagem receber a missão** (seção 7, "conteúdo oculto").

### 3.3 Arquivos do cliente

- `scripts/client/stage_na_content.py`, entrada em `CONTENTS`: `keywords`/`needles`/`globs` (o que procurar pelo nome), `files` (caminhos explícitos), `maps`, `scripts`/`script_needles`/`shared` (mescla de scripts de texto), `text` (palavras das chaves de texto), `replace` (arquivo do 1.69 trocado pelo do NA). Saída em `.cache/private-assets/content/<slug>/` com `content-assets.json` (conferir `missing`) e `content-text.json`.
- O preparador já faz sozinho, e não precisa ser repetido à mão:
  - modelos dos monstros pelas variações de `scripts/npc_variations.txt`, materiais e texturas de cada modelo;
  - conversão `.mdl` v45 → v44 quando o nome cabe; materiais `heroes_pbs` vão como são, com o `$pbrmap` (CS4: exigem a nossa `stdshader_dx9.dll`, que a cópia e a receita já têm);
  - **padrão de texturas** (`texture_standard.py`: DXT1/DXT5, lado máximo 2048) — sem ele o cliente 32 bits fica sem espaço de endereços e fecha com "Global memory allocation failure";
  - mapas: lump de objetos estáticos no formato do 1.69 (60 bytes por entrada), arquivos citados no lump de entidades, arquivos embutidos no BSP (lump 40) e as bases dos materiais embutidos, estados de cidade desconhecidos (`cc_change_town_state`);
  - eventos de animação que o 1.69 não conhece são retirados (`stripped_events` no manifesto);
  - **das linhas importadas do conteúdo:** as chaves de texto que elas citam (`HEROES_QUEST_GOAL_<id>`), o banner do chefe (`scaleform/target_monster/<fase>_target.tga`) e o retrato de quem pede a missão (`scaleform/client_portrait/quest_client_<npc>.tga`).
- **Tamanho do mapa:** medir o lump de iluminação (8) e o arquivo de cada BSP novo. Com o ajuste do motor (`patch_engine_hunk_size.py`) o limite dos dados do mapa é 128 MB; antes era 48 MB. Um mapa acima disso precisa de novo ajuste antes do teste.
- **Armas de monstro:** nada a adaptar nos rastros: o `client.dll` tem 18 posições por arma, como o NA (`patch_trail_slots.py`), e nenhum *script* de arma do NA passa disso. O manifesto do preparo lista em `trail_overflows` a arma que passar; ela perderia os últimos rastros, sem fechar o cliente. O patch precisa estar no cliente antes do conteúdo.
- **Cenas:** a animação da câmera vem de `models/editor/_anim/<cena>.mdl`; o preparador já a acrescenta ao modelo da câmera quando o conteúdo traz o arquivo.
- O que ainda se declara à mão: cenas `maps/vcd/*.vcd` que o mapa dispara (sem a cena, o chefe só nasce se ela for pulada) e, em `contents[].monsters`, todo monstro que uma sala usa e não está num objetivo. Armas, golpes, projéteis, áreas e sons vêm sozinhos.
- **Conferir sempre:** `py -3.13 scripts/client/audit_monsters.py --quests "^quest_s3_"` (15 s). Segue cada monstro das salas até o modelo, a arma, o golpe, o projétil, o som e a linha do banco; a saída vazia (`{}`) é o esperado.
- Rodar o preparador de novo sempre que a entrada ou as linhas do banco mudarem; ele não remove nem altera o que já estava certo.

### 3.4 Classes de monstro que o 1.69 não tem

- Caminho A (classe substituta): `scripts/client/patch_npc_entities.py` registra o nome da entidade do NA sobre `CNPC_NormalMonster` numa cópia do `server.dll`. O monstro anda, usa os golpes do roteiro e morre; as mecânicas próprias não existem. Já registradas: `npc_eochaid`, `npc_morbus`, `npc_deathfreeze`, `npc_priest`, `npc_dullahan`, `npc_ghost`.
- Caminho B (mecânicas próprias) é etapa separada, uma mecânica por vez. Quando a mecânica falta e trava a luta, escrever a classe do NA em C++ (exemplos: `server-native/src/dullahan.cpp` e `eochaid.cpp`); contorno por dado só com o aceite do operador.
- Cada raid da faixa 100 pede uma classe nova (`npc_claire`, `npc_elculous`, `npc_macha`, `npc_agares`, `npc_lughlamhfada2`, `npc_selren`, `npc_marject`, `npc_aidan`): registrar todas na mesma passada do patch e conferir o resultado em `DLL_RESULTS` da receita.
- Nunca iniciar análise de binário inteiro das DLLs; ler só as funções necessárias.

### 3.5 Setores, salas e inimigos (reconstrução)

- Formato em `stage_additions.json` → `sectors[]`: `quest`, `sequence`, `sector`, `bsp`, `prop_items`, `gold_total`, `gold_per_prop`, e ou `entities` (pares nome/valor, para arena de chefe) ou `rooms` (sala = um gatilho do mapa que liga os seus *spawners*): `trigger`, `spawns` (`"<ponto> <classe> <variação> <quantidade>[/<vivos ao mesmo tempo>]"`), `boss`, `clear` (grupo cujo contador abre a porta) e `outputs`.
- Molde: as batalhas livres da Temporada 3 do 1.69 (setores 11001–11004 e 12001–12004) e as arenas 15100 (Eochaid) e 17100 (Dullahan).
- Como decidir mapa e ordem, pelas pistas do lump de entidades de cada BSP:
  - pontos `spawn_point_*` por sala (o tamanho da sala), `spawn_point_boss`, `bgm_boss`;
  - **mapa sem `trigger_changelevel` só pode ser o último**; mapa com saída pode ser o último também (o portal fica fechado e a fase acaba com o chefe);
  - marcadores `trig_equalquest*`: a fase que tem variação `_equal` termina num mapa com esses marcadores;
  - atores e cenas (`actor_<chefe>`), modelos de objeto que citam uma classe, comandos (`creta_group_wake`, `ammo_linkrope_change_infinite`), céu (variações dia/noite do mesmo mapa);
  - a ordem da história em `ChainBattleInfo` do NA.
- Ferramenta: `py -3.13 scripts/client/stage_map.py digest <mapa.bsp>` resume salas, pontos, portas e saídas; `stage_map.py check <regex da fase>` confere os setores escritos contra o mapa. `same_as` num setor reaproveita mapa e entidades de outro (fase da história e batalha livre).
- Comandos, armas e entidades do mapa que o 1.69 não tem: conferir antes de desenhar as salas (`05-recursos-nativos.md`).
- Regras que evitam fase travada: contar para a porta só os monstros do caminho (os de emboscada, que pulam de cima, não contam); conferir por *script* que todo nome usado (gatilho, ponto, alvo de saída) existe no lump do BSP preparado; todo `TemplateName` tem `MonsterInfo` e classe no `server.dll` do laboratório; o alvo do objetivo principal (`kill npc_x y`) é igual ao `TemplateName` do chefe; nenhum `SectorID` repete.
- Faixa de IDs usada: `17011`–`17071` (EP7: 170 + fase + mapa). Manter o padrão `<episódio><fase><mapa>` na faixa nova.
- Escrever no documento do conteúdo a tabela fase → mapas com o que é pista e o que é escolha; o operador compara com o que lembra do NA.

### 3.6 Quadro de missões

- O quadro da Temporada 3 é um mapa só para todas as cidades. A região só acende se: o filme `QuestDistrictSelection.gfx` tiver a área (`MC_Area<N>`; o do NA foi usado no lugar do 1.69 para a 36), o `client.dll` listar o conjunto (`patch_quest_districts.py`, lista `DISTRICTS`) e existirem os textos `GAMEUI_HEROES_QUEST_SET_<N>` e `..._LEVEL_<N>`.
- Regiões novas da faixa 100: 39 (Astera) e 40 (Rocheste Outskirts); conferir primeiro se o filme do NA tem as áreas e como o `client.dll` 1.69 lê os nomes novos.
- Battle Info: título, descrição e nome da fase vêm de `QuestInfo`; os objetivos de `QuestGoalInfo.Description`; o banner e o retrato são os arquivos da seção 3.3.

### 3.7 Drops, lojas, itens e Combine Craft

- `drops[]`: lista de um monstro do 1.69 como molde (`template`), com `replace` (troca de nomes de item), `keep`, `extra`, e `monsters` quando vários dividem a lista. No nível 95: chefes de batalha livre com a lista do Akadus e as peças `_lv95_`; comuns com a do guerreiro elfo do EP1.
- Itens da faixa: `items` (regex) no conteúdo, `counterpart`/`row_counterpart`/`category_map`/`column_values` para as colunas que o NA não tem; `crafts: true` traz Combine Craft, receitas e lojas de *craft*; `shops[]` põe as armas num NPC enquanto o *craft* não é jogado.
- Classes importadas (Miri): `class_imports.py`. Linha de tabela com `Feature` que o 1.69 não conhece **não pode sumir** quando o cliente espera a sequência completa (ranks de habilidade): fica como `Disable` (seção 7, "ícone ?").
- Armas da faixa podem exigir rank de maestria acima do teto do laboratório: conferir `RequiredSkillRank` depois de importar.
- Conjuntos: as linhas de `SetItemInfo` dos itens vêm junto (armas e as cinco peças de armadura do chefe no mesmo conjunto); um conjunto que o laboratório já tem mantém os seus efeitos. Conferir pelas vistas do servidor que o conjunto tem todas as bases (`weapon_<chefe>`, `head_…`, `upper_…`, `lower_…`, `hand_…`, `foot_…`).
- Modelo do 1.69 para equipamento de chefe: a peça tem linha em `CombineCraftInfo`, **stats 0 e sem `EnhanceType`/`QualityType`**; o tier (azul, roxo, laranja), os stats, o tipo de refino e o rank máximo de pergaminho vêm das partes (`CombineCraftPartsInfo`). No painel, dar a peça e escolher as partes em "Aplicar partes, refino e scrolls". As armas da classe importada (Miri) continuam no modelo do NA, com stats fixos e sem Combine Craft.
- Partes de Combine Craft: declarar `part_mold` no conteúdo (troca de nomes até a parte equivalente do 1.69 que tem `VariableStatInfo`; as da Regina têm, as do Lugh **não** — por isso o molde é a Regina). A faixa gerada é reconstrução (o NA não tem esse dado). Tipos de escudo sem molde (`grandtarge`) ficam sem faixa e fora do painel. As partes do Lugh do próprio 1.69 receberam a faixa pelo mesmo molde (`part_molds` no topo de `stage_additions.json`, pedido do operador de 22/12).
- Conferir depois de importar itens: par de categoria de troca existente no 1.69, peso, ícone com arquivo, e em cada grupo de cada peça pelo menos uma parte por tier com `VariableStatInfo` e `MaxStack` 1.
- Painel: depois de importar itens, conferir que todos têm nome em `item-names.json` (a busca do painel é pelo nome); as peças de placa do NA têm `_male` no nome da classe mas servem para todas as classes (`ClassRestriction` 4095).

### 3.8 Textos

- Três caminhos: palavras-chave do conteúdo (`text`), chaves citadas pelas linhas importadas (automático) e o conteúdo `na-text-repair` (todo texto que o 1.69 traz em coreano e o NA tem em inglês; `scripts/client/na_text.py`).
- **O 1.69 já tem muitas chaves do conteúdo futuro, em coreano.** Texto do NA só entrava onde a chave não existia; desde 22/12 também substitui linha com Hangul. Linhas com marcadores diferentes (`%s`, `{0:item}`) são puladas.
- Ao mudar de faixa, preparar de novo o `na-text-repair` não é necessário (ele cobre o arquivo inteiro); só os textos do conteúdo novo.
- Conferência: nenhuma chave citada pelas linhas importadas pode faltar ou estar em coreano no arquivo aplicado (ler de volta os dois arquivos, `english` e `english_eu`).

### 3.9 Cidade e história

- Cidade nova (Berbhe, conteúdo `s3-berbhe-town`): começa como teste de laboratório (`lab-<nome>`, `lab_tests.py`), `patch_town_routing.py` (comando de viagem, código da cidade, quadro), bloco em `scripts/lobby_data.txt`, NPCs por `npc_script_additions.py` (roteiro padrão pelo molde do 1.69, comandos e botões com id único), retratos e textos. Enquanto for teste, não entra na árvore do servidor; Berbhe deixou de ser em 25/12/2026, por decisão do operador, e vai na v4 (conteúdo e `client.dll`).
- **História** (`scripts/content/story_lines.py`, feita para o S3E03–S3E08): o gerador monta o roteiro de servidor a partir do NA. Fontes, da mais forte para a mais fraca: `StoryLineSkipGroupInfo` (os **comandos reais** de cada história: `start_storyline`, `give_quest`, `change_phase`, na ordem do servidor) → `StoryGoalInfo` (fases, com quem falar, que batalha vencer) → nome das chaves de texto (`..._PHASE_<fase>_TALK_<npc>_<n>[_<quem fala>|_BTN]`; sem `TALK` é a cena depois da batalha) → `story_replay` (só a linha principal; é o árbitro da ordem). A direção de cena de cada história fica em `SCENES`.
  - Uma fala revisada ganhou número novo **no fim** e a antiga ficou órfã no arquivo: a ordem dos números não é a da cena quando a conversa tem falas repetidas no fim. Conferir com a releitura (`seq`).
  - Batalha sem `Sectors`: a fase é pulada, mas fica no roteiro (depois das outras), para a progressão do painel parar ali. Ao dar setores a uma batalha, **rodar o gerador de novo**: ela volta ao lugar sozinha.
  - NPC sem roteiro padrão não pode abrir conversa: usar outro do mesmo prédio (`ALIAS`, `talk`/`from`). NPC pode estar escondido por uma história antiga em aberto (`DeleteNpc`): dar um segundo (`also`).
  - `If` encerra a cadeia de comandos e exige `Else`; para tirar um item sem travar, `take_item_silent`.
  - Presença de NPC por progresso: história oculta aberta no login (`PRESENCE`), com os nomes e fases do NA.
  - Episódio publicado depois: quem já terminou o anterior não roda mais o fim dele. Uma linha em `CONTINUES` (primeira história nova → última do episódio anterior) faz o login abri-la, uma vez só (`StoryLineInfo::after`, `login_openings`).
  - Câmera e objeto da cena depois da batalha: passo `!gatilho` na `seq`; o `stage_map.py check` confere se o mapa tem o gatilho. Procurar nos mapas `_ending` gatilhos que ninguém toca (`trigger_*camera*`, `*_on`/`*_off`).
  - Moradores de uma cidade nova também dependem da história (`S3E06_Goodbye_Berbhe`): antes dela, um NPC sem nome por prédio (`BERBHE_*`) responde, vende e conserta. A progressão do painel abre essas histórias ocultas antes de mudar a fase delas (`StoryPlan.login_given`).
  - "Prédio" dentro de uma fase (o brilho do `3_16`): entidades do mapa ligadas no setor, NPC `BLANK` e o lugar escrito **duas vezes**, no roteiro padrão e no `Talk` da história (`at`).
  - Lista de histórias "por local": lugar novo entra na matriz do `StoryLineList.gfx` (`gfx_patch.with_story_stage`); títulos de recompensa, em `titles` do `stage_additions.json`.
  - Conversa dentro da missão (os objetivos do NA dizem "If you missed the conversation after the battle…"): setor de `sequence` -1 em `stage_additions.json` e `stage: (setor, NPC)` na fase; `missed` quando o NA escreveu outra fala para quem saiu antes.
  - Prova: `tests/private_story.rs` joga tudo no motor do servidor (duas classes) e falha se alguém faltar no prédio, se uma fase não avançar ou se sobrar item.

## 4. Aplicar, nesta ordem

```bash
# 1. banco do conteúdo e arquivos do cliente (fora do Git)
py -3.13 scripts/content/stage_imports.py --content <slug>
py -3.13 scripts/content/story_lines.py   # histórias; de novo sempre que uma batalha ganhar setores
py -3.13 scripts/client/stage_na_content.py --content <slug>
# 2. testes focados
(cd scripts/content && py -3.13 -m unittest test_stage_imports test_content_additions test_export_npc_scripts)
(cd scripts/client && py -3.13 -m unittest test_stage_na_content test_apply_lab_content_additions test_apply_lab_hfs test_build_client_version)
# 3. perfis do servidor (≈ 15 min; reinicia o serviço game)
py -3.13 scripts/content/refresh_item_content.py --force > .cache/verification/<etapa>/refresh.log 2>&1
# 4. cópia de laboratório, com o cliente fechado
py -3.13 scripts/client/apply_lab_content_additions.py --client-copy .cache/play-client --apply --edits .cache/content-state/content-edits.json
```

- Mudança em Rust: teste focado dentro do `vcvars64.bat` do VS 18, banco `test-postgres` na porta do `.env`, depois `COMPOSE_PARALLEL_LIMIT=1 docker compose build` e `docker compose up -d --wait`.
- Versão do cliente para distribuir: **reconstruir a imagem `client-builder` sempre que o código da receita mudar** (ela carrega `scripts/client` e `scripts/content`), enfileirar o trabalho `content` e conferir a árvore do servidor contra a cópia de laboratório antes de o operador publicar no painel. Publicar é sempre do operador.
- Um trabalho pesado por vez; dois agentes nunca aplicam na cópia de laboratório ao mesmo tempo.

## 5. Conferência antes de chamar o operador

- [ ] Testes focados verdes, sem teste pulado.
- [ ] `game` saudável depois do refresh e log sem erro; os setores novos aparecem nas vistas do servidor.
- [ ] Banco do cliente (cópia): fases no `QuestSet` certo, `Feature` ligada, `AutoReveal`.
- [ ] Textos lidos de volta dos pacotes: título, descrição, nome da fase, **objetivos**, nomes dos monstros (`heroes_monster_<classe>_<variação>`), nome e faixa da região.
- [ ] Arquivos lidos de volta: banner de cada fase, retrato de cada solicitante, cenas `.vcd`, mapas.
- [ ] Itens da faixa: nome no painel, conjunto completo, requisito de maestria alcançável.
- [ ] Personagem de teste: nível suficiente pelo painel (a progressão até o teto funciona), missões **reveladas** no banco (`game_quests.revealed`).
- [ ] Entrada no roteiro `docs/client-tests/<trilha>.md` com o que é reconstrução e o que observar; `MIGRATION.md` e o histórico atualizados; commit.

## 6. Teste no cliente

- Sempre na cópia de laboratório (`start-lab.bat`), começando pela fase de menor risco (chefe de classe que o 1.69 já tem).
- Pedir ao operador: o ponto exato (mapa e sala) de porta que não abre, monstro sem modelo/arma, lugar sem saída; em fechamento do cliente, o relatório em `Documents\Vindictus EU GM\Report Error` (o `.mdmp` dá a exceção e a pilha).
- Regra do projeto: a primeira carga de um mapa novo é validada antes de montar o resto em cima dele.

## 7. Defeitos que já pagamos (não repetir)

| Sintoma no cliente | Causa | Correção | Onde |
|---|---|---|---|
| Cliente fecha ao carregar mapa do NA (`engine`, acesso inválido) | lump de objetos estáticos v7/v8 (64/72 bytes); o motor 1.69 lê 60 | conversão no preparador | `stage_na_content.static_props_as_169` |
| Chão e placas em *wireframe* branco | materiais embutidos no BSP apontam para bases que não foram copiadas | seguir o lump 40 e as bases | `bsp_embedded` |
| Cliente fecha ao entrar num prédio da cidade nova | `cc_change_town_state` com nome que o 1.69 não conhece | reescrever o estado no lump | `town_states_as_169` |
| "Global memory allocation failure" numa fase | texturas do NA sem compressão esgotam os 4 GB do cliente 32 bits | padrão DXT, lado ≤ 2048 | `texture_standard.py` |
| Região desenhada mas apagada no quadro | lista de regiões fixa no `client.dll` | lista nova | `patch_quest_districts.py` |
| Batalhas novas de uma região não aparecem no quadro depois de aumentar a lista | a cópia já tinha a lista curta e o remendo a dava por feita | a lista antiga é trocada no mesmo lugar (`OLDER`) | `patch_quest_districts.py` |
| Quadro sem regiões numa cidade nova | seletor de listas só conhece os códigos 0/2/3 | tratar a cidade nova como Colhen | `patch_town_routing.py` |
| Servidor recusa todos os perfis depois de ligar a camada | objetivo de fase `_equal` sem `QuestInfo` | deixar as `_equal` de fora | `stage_imports.py` |
| Nomes em coreano ou quadradinhos | o 1.69 já tinha a chave, em coreano; o texto do NA só entrava em chave ausente | substituir linha com Hangul | `na_text.py`, conteúdo `na-text-repair` |
| `HEROES_QUEST_GOAL_<n>` na Battle Info | a chave não contém nenhuma palavra do conteúdo | chaves citadas pelas linhas importadas | `stage_na_content.content_rows` |
| Battle Info sem o banner do chefe | só eram copiados arquivos com a palavra-chave no nome | banner e retrato por fase | `stage_na_content.quest_files` |
| Battle Info com "You may discover new content…" e sem imagem | a personagem recebeu a missão com `AutoReveal` desligado; `revealed` 0 ficou gravado | ligar `AutoReveal` antes; corrigir as linhas já gravadas | `game_quests.revealed` |
| Painel recusa subir a personagem ao teto ("fora do perfil") | o Rust exigia linha de EXP no nível-teto; o original devolve 0 | nível sem linha vale 0 | `minimum_character_list.rs` |
| Ícone "?" e custo 0 numa maestria depois de evoluir | ranks com `Feature` desconhecida eram descartados; o cliente espera a sequência | manter como `Disable` | `class_imports.py` (`CLOSED_TABLES`) |
| Chefe travado numa animação de mecânica | a classe substituta não tem a mecânica | a classe do NA em C++, com os eventos de modo dela | `server-native/src/eochaid.cpp` |
| Chefe não nasce depois da cena de abertura | a cena `maps/vcd/*_start.vcd` não foi copiada | declarar em `files` | `CONTENTS[...]['files']` |
| Árvore do servidor diferente da cópia de laboratório | imagem `client-builder` antiga rodou a receita velha | reconstruir a imagem antes do trabalho `content` | `compose.yaml` |
| Painel só acha a arma do chefe; armaduras importadas sem nome | a lista de nomes do painel lia só o texto do 1.69 e das classes importadas | incluir os textos dos conteúdos preparados | `export_item_names.staged_entries` |
| Conjunto do chefe sem bônus (só a arma da classe importada estava no conjunto) | `SetItemInfo`/`SetInfo`/`SetEffectInfo` dos itens do conteúdo não eram importados | linhas de conjunto junto com os itens | `stage_imports.set_rows` |
| Peças importadas fora das categorias do painel e do mercado | o NA guarda a categoria de troca por parte (`TUNIC`/`PLATEARMOR`) e os visuais em `DRESSUP`; o 1.69 por tipo (`PLATEARMOR`/`PLATEARMOR_TUNIC`) e em `AVATAR` | converter o par na importação | `stage_imports.trade_pair` |
| Itens importados sem ícone no painel | a conversão de ícones do painel lia só o 1.69 e as classes importadas | incluir os ícones dos conteúdos preparados | `export_panel_catalog.icon_sources` |
| Busca do painel lista itens do NA que não existem no servidor | as palavras-chave de texto do conteúdo também casam com itens não importados, e o painel lista todo item com nome | nome de item só entra se o item existe nas vistas do servidor | `export_item_names.known_items` |
| Peça de Combine Craft com stats em dobro (stats fixos do NA + partes) e refino pelo tipo errado | o NA mais novo tem stats fixos na linha do item; no 1.69 a peça de Combine Craft tem stats 0 e o tipo de refino vem da primeira parte | zerar stats e tipos das peças que têm linha de Combine Craft | `stage_imports.COMBINE_STATS` |
| Armadura e arma importadas sem peso | o NA zerou o peso de todos os itens | peso do item equivalente do 1.69 (`counterpart`) | `stage_imports.converted` |
| Painel não lista nenhuma parte na peça importada; a peça fica sem stats | o 1.69 exige em cada parte a faixa de bônus sorteado (`VariableStatInfo`) e partes que não empilham; o NA removeu o sistema (sem tabela, partes com pilha 9999) | gerar a faixa pelo molde da parte da Regina do mesmo tipo e tier, na proporção do stat, e `MaxStack` do molde (`part_mold` no conteúdo) | `stage_imports.variable_stat_rows` |
| Tooltip do painel com um "0" solto | "0" é o "sem descrição" do texto do jogo | não exportar como descrição | `export_item_names.py` |
| Cliente fecha em "Loading map <mapa>" com acesso inválido no `engine` (`0x4258ae57`, cópia de dezenas de MB para destino nulo) | o motor do 1.69 reserva 48 MB para os dados do mapa (*hunk*) e o lump de iluminação (8) do mapa sozinho passa disso (`3_23`: 55 MB) | reserva de 128 MB no `engine.dll` | `patch_engine_hunk_size.py` |
| Cliente fecha quando o chefe nasce (acesso inválido no `client`, `0x38827fd6`) | a arma do chefe tem mais rastros × pontos de ataque do que as 12 posições que o cliente 1.69 guarda por arma (espada do Dullahan: 3 × 6 = 18); a 13ª sobrescreve os contadores | 18 posições no `client.dll`, como o NA, com a arma original; conferir se a cópia tem o patch | `patch_trail_slots.py`, `trail_slots.py` |
| Câmera da cena de abertura parada | o modelo da câmera (`models/editor/cutscene_cam.mdl`) só inclui as animações das cenas do 1.69; a da cena nova (`models/editor/_anim/<cena>.mdl`) não está na lista | acrescentar as animações preparadas à lista de inclusão do modelo do 1.69 | `stage_na_content.camera_with_cutscenes` |
| Cena ou golpe sem efeitos visuais | os efeitos citados só nos scripts de eventos (`AE_CL_PLAY_EFFECT effects\\...\\x.efx`, com barra invertida) não eram seguidos | seguir as referências `.efx` dos scripts de eventos | `stage_na_content.event_effects` |
| Caixa ou placa do mapa toca o som e não dá a subarma | o item do NA não existe no 1.69, e o servidor só entrega subarmas cujo nome começa por um dos nomes que a arma aceita (`sticky_bomb`, `javelin`, `hookshot`…) | item com o nome do NA (`item_additions.json`), a entidade do projétil e o nome dele na lista da arma, em C++ | `server-native/src/spirit_bomb.cpp` |
| Gancho acerta o ponto fraco do chefe e nada acontece | o gancho chama uma função da classe do chefe (posição `0x6b4`), vazia em `CNPC_NormalMonster` | escrever essa função na classe do chefe (acerto, corda esticada, quebra) | `server-native/src/eochaid.cpp` |
| Ponto fraco nunca quebra, mesmo com o filtro certo | o chefe ficou no modo sem queda (`AE_NPC_ENABLE_SUPER_ARMOR_NO_DOWN_MODE`), que segura o medidor em 1 | usar o arquivo de eventos do NA inteiro, e não a mistura com o do 1.69 (`replace` e `as_na` no preparador) | `stage_na_content.py`, EP5 |
| Golpe do chefe não cria os monstros menores | o projétil cria (`create_summon_zacco`) uma entidade que o 1.69 não registra | conferir em `projectile.txt` e `summon_zacco` toda classe `npc_*` e registrar as que faltam | `patch_npc_entities.ENTITIES` |
| NPC da cidade nova não aparece | prédio só existe se um roteiro padrão põe NPC nele | roteiro padrão por NPC | `npc_script_additions.py` |
| A história principal parava no `S3E03_M01` para todos | O roteiro do próprio 1.69 manda para uma fase B que não existe no arquivo; os três seguintes estão em coreano | Roteiros do EP3 refeitos pelo gerador, com os setores de história do 1.69 | `story_lines.py` (`KEPT`) |
| Progressão do painel até o 95 parava no começo da Temporada 2 | As 47 missões da Temporada 2 têm `QuestInfo.Level` 99 (sem nível real; abrem no 70) | O plano usa o nível da dificuldade mais baixa quando o `Level` é 99 | `src/domain/progression_plan.rs` |
| `game` recusaria o perfil com as histórias (pego no teste) | `If` sem `Else` no meio de uma conversa | `take_item_silent` | `story_lines.py` |
| Conversa aberta dentro da fase só diz a fala padrão e não entrega o item da história | o `Talk` da história sem lugar vale só no prédio padrão do NPC (`dev`, no `BLANK`) | `location` no `Talk` | `story_lines.py` (`at`) |
| Exportar os roteiros passou de 1 para mais de 4 minutos | cada conexão marcava as classes de milhares de itens sem índice (22 s; são 11 conexões) | índice temporário durante a marcação (4 s), mesmo resultado | `class_imports._class_base` |
| As três passagens sorteadas de um mapa abrem todas depois da luta | o 1.69 religa os `trigger_sector_move` quando ninguém luta; o NA manda `combat_status_update_trigger_disable` antes | comando do NA no `server.dll` | `patch_na_map_commands.py` |
| Mapa do NA pede um comando, arma ou entidade que o 1.69 não tem | o recurso é nativo, das DLLs do NA | implementar o recurso; se for grande, a fase espera (não trocar por teleporte nem por regra própria) | `05-recursos-nativos.md` |
| Monstro anima o golpe, mas sem dano, projétil nem som (kobolds, sacerdotes, ogros, fantasmas, Creta de gelo) | o roteiro do modelo só inclui outro (`"$include$" ".../_goblin3_attack_motion.txt"`), e o preparador não seguia a inclusão; os golpes, projéteis, áreas e sons citados também ficavam de fora | o preparador segue inclusões e nomes sozinho; `audit_monsters.py` lista o que faltar | `stage_na_content.py`, `named_blocks.py` |
| Chefe parado (Rock), golpes que não saem (Creta de gelo) | o 1.69 tem a animação com o mesmo nome, em versão antiga, sem os golpes novos | cópia própria da animação do NA (`…_na.mdl`), sem mexer na do 1.69 | `stage_na_content.own_motions` |
| "No room for another section header" ao remendar o `client.dll` | o cabeçalho do arquivo está cheio | pôr o código no fim da última seção | `patch_na_map_commands.py` |
| Fase cai com monstro de classe nossa (achado antes de publicar, HK11) | função virtual chamada pela posição do NA, ou com outro número de argumentos: a pilha fica torta | posição e argumentos conferidos na tabela da classe do 1.69; nome de função da classe base já traz a posição do 1.69, o da classe derivada traz a do NA | `server-native/include/npc169.h` |
| Estátuas (Creta) acordadas ao entrar na sala | gerador com `GroupNumber` 0 e distância de despertar | ` @<grupo>` na linha de `spawns`: só o `creta_group_wake` do mapa ou um golpe acorda | `stage_imports.py`, `creta.cpp` |
| A região da fase não existe no filme do quadro do NA (37, Jardin): o NA trocou de quadro antes dela | o `QuestDistrictSelection.gfx` do NA para na 36 (`s3MaxDistrict`, `MC_Area<N>`, quadro `questSet_<N>`) | o preparador acrescenta a área ao filme, com a imagem do chefe, o ícone e o brilho do quadro novo do NA (`SailingMapDialog.gfx`, que tem as regiões de 37 em diante), e a lista do `client.dll` ganha o número | `gfx_patch.with_board_region`, `patch_quest_districts.py` |
| Monstro duplicado no banco (achado antes de publicar, EP8) | dois conteúdos trazem a mesma linha (Conall Cernach, no EP7 e em Hidden Path) | a primeira fica | `stage_imports.imported_rows` |
| Receita do NA some sem aviso (anéis do EP8) | ela pede uma parte que outro conteúdo traz, e a importação só conhecia o 1.69 e o próprio conteúdo | `uses`: itens de outro conteúdo que as receitas podem pedir | `stage_additions.json`, `stage_imports.craft_rows` |
| O monstro que a classe cria existe no banco, mas não no `npc_variations.txt` da cópia (parede da Arcana, achado antes de publicar) | a mescla só leva os blocos citados em `needles`, e o nome dele não estava lá | pôr a classe em `needles`; conferir todo par de `monsters` no arquivo já mesclado | `stage_na_content.py` |
| Entidade do mapa do NA que nenhuma DLL do 1.69 cria (`player_height_checker`, quem cai da arena não volta; `prop_wide_atk_debris`, destroços que também faltavam a Romel, Sreng e Spinos) | o `stage_map.py` confere os setores, não as classes das entidades | listar os `classname` do mapa e procurar cada um nas duas DLLs antes de dar o mapa por pronto; escrever a que faltar | `server-native/src/height_checker.cpp`, `wide_attack_debris.cpp` |
| Queda sem relação aparente com o golpe (achado na revisão de 24/12) | o nosso C++ chama uma função da DLL com o ponteiro errado, ou troca um método que recebe argumento na pilha por um que não o retira; o teste trocava a função por uma vazia e não via | ler o começo da função e um chamador na DLL antes de declarar; o teste confere o argumento e a pilha (`run_effect`) | `server-native/include/entity169.h`, `server-native/tests/entities.cpp` |
| O `game` recusa o perfil novo e não sobe | o perfil ganhou um campo que a imagem no ar não conhece (`after`) | instalar o perfil e a imagem juntos, no fechamento do grupo | `refresh_item_content.py` |
| Monstro sem o que veste ou carrega (coroa do Lubash, barril e estrela dos goblins; achado antes de publicar, EP9) | o `npc_variations.txt` nomeia esses modelos com chave própria (`crown`, `barrel`), e o preparador só lia `model` | todo valor `.mdl` do bloco vai junto; conferir com `audit_monsters.py` | `stage_na_content.variation_models` |
| Uma batalha serve a duas histórias e cada uma tem a sua conversa no mesmo mapa (Ergash, Rashanad) | o setor de história (`Sequence` -1) é escolhido pela história, não pela fase | um setor por conversa, com o mesmo mapa e o `story_sector_talk` de cada uma | `stage_additions.json`, `story_lines.py` (`stage`) |
| Elevador do mapa não anda (`3_26i`) | o BSP tem os gatilhos que levam os jogadores e ninguém os toca: quem tocava era o servidor do NA | o setor toca (`force_start_touch`) no começo e quando as ondas acabam, com um limite de tempo | setor 19071 |
| Sala espera por monstro que não conta (os que pulam das bordas podem morrer fora) | a sala que abre a porta somava os que nascem em cima | só contam os do chão; os de cima ficam em sala sem `clear` | `stage_map.py check` avisa |
| Textos de evento em coreano entram na cópia | a palavra-chave de texto era o nome do chefe, que o NA usa em eventos nunca traduzidos | palavras mais estreitas; o que o próprio conteúdo usa em coreano vem do inglês do NA com `text_as` | `stage_na_content.py` |
| Evento retirado que nenhuma DLL conhece, nem as do NA (`AE_REMOVE_UNTHROWN_PROJECTIL`) | erro de digitação no roteiro do NA | nada a fazer: o NA também o ignora | `stripped_events` |
| O preparador retira eventos que a classe nova usa | os roteiros foram preparados antes de as DLLs da cópia conhecerem os eventos | preparar o conteúdo de novo **depois** de aplicar as DLLs e conferir `stripped_events` | `stage_na_content.py` |
| Conversa da história que começa por um botão (a figura da fenda, `SuicideSquad_M01`, fase `E`) | no NA o NPC já está dizendo a fala padrão; das 2.916 conversas de história do 1.69, nenhuma começa por botão | `opens`: uma fala de outra fase da mesma história abre a conversa | `story_lines.py` |
| Objetivo ou fala cita história que o laboratório não tem (`{SuicideSquad_M04_Pulldown:story}`) | a história citada pede um modo que ficou fora | `GOAL_AS` usa a frase mais curta do próprio NA; a conversa leva só as falas que não a citam | `story_lines.py` |
| Fala sem nome nem retrato (Neamhain no interlúdio, `S3EX01_M02`, achado antes de publicar) | a chave do texto nomeia `NEAMHAIN`, que no `npc_talk_menu.txt` do NA é a heroína contratável; o bloco não vai para a cópia | falar pelo bloco `NEAMHAIN_BOSS`; conferir todo nome de `speakers` contra os blocos da cópia e os `needles` | `story_lines.py`, `stage_na_content.py` |
| Figura, gatilho ou placa do mapa da cidade não aparecem | a entidade do BSP e a placa têm a chave `feature`, e a `Feature` não existe no `FeatureMatrix` | linha em `feature_rows` com o nome exato do NA, sem trocar pela `Feature` do episódio | `stage_additions.json` |
| Mapa do NA com o mesmo nome de um do 1.69 seria pulado, e a fase nova ficaria sem o gatilho que só o do NA tem (Ein Lacher, achado antes de publicar) | o preparador nunca troca um mapa que o 1.69 já tem | `maps_as` traz o do NA com outro nome, com os reflexos do lump 40 sob os dois nomes; a fase comum fica com o do 1.69 | `stage_na_content.map_under_name` |
| Linha do `MonsterInfo` de uma dificuldade nova não entra: o monstro já existe | a importação pula monstro que o 1.69 ou outro conteúdo tem | `monster_difficulty` no conteúdo: só as linhas daquela dificuldade, com o `Identifier` que já temos e sem a escala de HP | `stage_imports.difficulty_rows` |
| Fala que nem o NA traduziu (o vendedor da loja do Ein Lacher) | o arquivo inglês do NA tem a linha em coreano | `own_text`, com a nossa tradução; `korean: False` deixa fora os eventos nunca traduzidos | `stage_na_content.py` |
| Mapa novo sem figura na tela de carregamento e sem minimapa (achado na leitura dos arquivos, não visto no cliente) | a `client.dll` os procura pelo nome do mapa (`scaleform/loading/<mapa>.dds`, `maps/minimap/<mapa>_minimap.vdf`), e os andares por comando do mapa (`load_minimap 3_20h_b`); nenhum lump os cita | vão junto com cada BSP. Conteúdo já preparado: `--add-map-pictures`, que não toca em mais nada | `stage_na_content.map_pictures` |
| Marcador cru no texto, `{0:rarityitem}` (achado na leitura dos arquivos, não visto no cliente) | o NA tem tipos de marcador que a `client.dll` do 1.69 não conhece: `rarityitem`, `name_relationship`, `time`, `craftskill`, `craftgrade` | os dois primeiros viram `item` e `name`; os outros não têm par e param a preparação até haver uma linha em `own_text`. Vale na preparação e, para classes, colaborações e histórias, na aplicação | `na_text.as_169`, `na_text.lost_markers` |
| O `game` recusa o perfil inteiro, "invalid private minimum creation assets", depois de importar títulos do NA | os títulos do NA dão ATK, MATK, Balance e Critical, e o servidor só lia os sete atributos com coluna | título aceita qualquer atributo de `CharacterStats`; antes de publicar, ler o perfil inteiro com `inspect-minimum-creation-assets`, que não abre banco | `domain/progression.rs`, `private_n95_contents` |
| `server` responde 503 enquanto o `game` está saudável | parar o `docker compose build` não para o BuildKit: a montagem abandonada terminou, tomou a etiqueta `:local` e aplicou uma migração mais nova que a do `server` | montar de uma cópia do commit, esperar `docker buildx history ls` sem montagem ativa e conferir a mesma imagem e a saúde de `server` **e** `game` | operação |
| Modelo do NA sem malha, com `.vvd` e `.vtx` no pacote | nome com 68 caracteres ou mais, cortado no cabeçalho do `.mdl`; ou `.vvd` na versão 5, que o 1.69 recusava | nome longo da v45 e versão 5 lidos em C++ | `datacache-native/src/` |
| Metal do NA fosco ou com brilho errado | o material `heroes_pbs` virava `Heroes_Armor` e perdia o mapa de metal e brilho | o shader do NA em C++, com os programas dele | `stdshader_dx9-native/src/heroes_pbs.cpp` |
| Cliente fecha uns 2 s depois de entrar na cidade com Delia ou Miri (`client.dll` `0x387da6b0`, `this` nulo) | um `ORIGINAL(...)` do nosso C++ era cópia do código gerado e perdia o remendo que outro passo da cadeia fez dentro da função (limite de classe de `0x387033b0`); 4 funções do cliente e 6 do servidor estavam assim | o `ORIGINAL` de função já remendada fica no lugar (`Builder.detour`); conferir `in_place` na saída do `native.py` e entrar na cidade com uma classe nova depois de cada religação | `scripts/reverse/client_source/native.py` |
| Com a Miri, qualquer tecla de andar leva para a frente e a direção não segue o mouse (24/12) | o conjunto de condições de animação (`As_Cond_*`) do 1.69 tem 128 números e a cadeia já usa os sete últimos (121 a 127) para a Delia e a Miri; o C++ do gancho e do Arcana registrou as cinco condições do NA em 122 a 126, por cima delas. A 126 da Miri ("pode virar Dragon Knight", ligada quase sempre) passou a valer também como "manter a direção da caminhada" | as condições que o NA acrescenta ganham números de 128 em diante, guardados ao lado do conjunto (`condition_sets.h`); as funções do 1.69 que recebem o número atendem os novos e seguem iguais para os antigos. **Antes de dar número a uma condição, conferir `CONDITION_NAMES` em `patch_class_routing.py`**; o mesmo vale para qualquer tabela que a cadeia já tenha estendido | `client-native/include/condition_sets.h`, `{client,server}-native/src/condition_sets.cpp` |
| Jogo fecha em `server.dll` `0x400f366e` quando um monstro do NA procura inimigo (Eochaid invocando os vermes, 24/12) | os monstros do NA feitos em C++ respondem o número de classe de IA que têm lá (Morbus `0x6c`, verme `0x6f`, Deathfreeze `0x75`, Aes Sidhe `0x77`/`0x78`, Arcana `0x79`, Rupacitus `0x7e`), e a tabela de relações entre classes do 1.69 só tem 108 (`0` a `0x6b`): a consulta lia fora dela | a tabela passa a ter as 178 classes do NA, preenchida pela mesma regra (monstro odeia jogador, ignora monstro). **Número que o NA usa como índice (classe de IA, condição, evento) precisa caber na tabela do 1.69: conferir o tamanho antes de reutilizar o número** | `server-native/src/ai_classes.cpp` |
| Jogo fecha em `server.dll` `0x404f806f` quando um golpe do jogador acerta (Arcana, golpe forte do "infighter", 25/12) | um efeito de estado do NA se retira de dentro da chamada que o avisa; o laço do 1.69 relê a contagem e a lista do grupo a cada passo, e o grupo já foi liberado (o do NA guarda o fim antes e passa) | os três laços desse formato param quando o grupo some. **Código do NA que apaga algo de dentro de uma chamada de retorno: conferir como o laço do 1.69 que o chama percorre a lista** | `server-native/src/status_effect_walk.cpp` |
| "Engine Error: Global memory allocation failure" ao entrar numa fase depois de abrir o marketplace (25/12) | o 1.69 pendura a tabela `DyeableParts` inteira em cada item (`engine.dll` `422bec20`), e a janela do marketplace copia o registro de todos os itens na primeira abertura (`client.dll` `384e80b0`). A tabela tinha 109 linhas; a Miri trouxe 459 (os inners dela), e cada cópia passou de ~8 KB para ~45 KB: perto de 1 GB por conjunto de cópias num processo de 32 bits | o registro da janela aponta para a lista do motor em vez de copiar, e na `engine.dll` a lista de cada item vira uma vista da tabela única (ler o banco de itens caiu de 1.005 MB para 80 MB, medido). **Linha nova numa tabela do banco do cliente pode custar memória por item: medir a memória do processo antes e depois de uma importação grande** (`memmap.py` e `memfind.py` do rascunho leem um jogo aberto) | `client-native/src/market_items.cpp`, `engine-native/src/dyeable_parts.cpp` |
| Jogo fecha em `materialsystem.dll` ao carregar o primeiro material `heroes_pbs` (Aes Sidhe, 25/12) | uma função posta à mão numa tabela virtual (`GetFallbackShader`, slot 1 da classe do shader) não tirava da pilha o argumento que o chamador passa; o `native.py` só confere a convenção de `REPLACE`, `ORIGINAL` e `SLOT`, e o teste chamava a função com a mesma assinatura errada | assinatura corrigida e teste que compara, slot a slot, o que cada função nossa tira da pilha com a original. **Função nossa posta numa tabela copiada do 1.69 precisa de um teste assim: nada mais confere a convenção dela** | `stdshader_dx9-native/src/heroes_pbs.cpp`, `CallbackTest` em `scripts/reverse/client_source/test_client_source.py` (confere todas as funções nossas postas em tabelas ou passadas como retorno de chamada, nas cinco DLLs) |
| Regiões diferentes do quadro com a mesma imagem de chefe na capa e o mesmo ícone (Jardin e Aidan com os de Donegal, 24/12) | a região nova era uma cópia da vizinha: o quadro `questSet_<N>` só tinha o rótulo, e um quadro sem desenho mantém o anterior | `with_board_region` recebe o `SailingMapDialog.gfx` do NA e traz dele o que o quadro `questSet_<N>` e o `MC_Area<N>` mostram; os atlas vão em `files`, com o nome do NA. Região nova: conferir se o quadro novo tem as duas (de 43 em diante o rótulo é `questset_<N>`, minúsculo) | `gfx_patch.with_board_region`, `stage_na_content.board_with_regions` |
| Bônus do conjunto não aparece no painel (Regina, 25/12) | o texto do 1.69 não tem o bônus de 120 conjuntos, e o do NA não tem nenhum (o cliente de lá calcula) | bônus sempre a partir de `SetEffectInfo`, no painel e, onde falta, no cliente. Conjunto novo não precisa de texto próprio | `scripts/content/tooltip_texts.py` |
| Scroll sem nome, sem efeito ou com `()` no painel (25/12) | 47 classes sem nome em inglês, 25 sem linha de efeito e 23 sem nenhuma linha em `EnchantStatInfo`; condição em branco (`" "`) tratada como condição | nome, efeito e condição que faltam saem do valor do servidor ou das palavras do NA; linha que ninguém escreveu é erro na preparação | `tooltip_texts.py`, `admin_tooltip.rs` |
| Efeito de scroll (`@efeito+N`) nunca acontecia em batalha (25/12) | o servidor mandava `StatusEffectDict` sempre vazio no `GameJoinMemberInfo` | os efeitos dos itens vestidos vão no dicionário (vale o maior; item quebrado ou vencido não dá nada). **Scroll nova com efeito: o tipo precisa de linha em `StatusEffectGroupInfo` e de tratador na `server.dll`** | `minimum_equipment.rs`, `minimum_mission.rs` |
| Efeito nosso podia fechar o jogo quando o jogador mata um monstro (25/12) | quatro efeitos copiavam 6 dos 7 métodos da tabela virtual; o sétimo é chamado na morte do alvo | tabela copiada com 7 métodos. **Classe copiada do 1.69: contar os métodos até o fim da tabela, não até o último que se troca** | `server-native/src/{arcana_effects,bubble_prison,freeze_player,polymorph}.cpp` |

## 8. O que muda na faixa do nível 100

- Teto 100: `MaxLevel`, linhas de EXP 95–99 (decidir entre os valores do 1.69 e os do NA) e a linha 100 desligada.
- Oito raids (Astera e Rocheste Outskirts), cada uma com classe nativa própria: o custo está nas classes e nas mecânicas, não nos setores (arena única, molde 15100/17100).
- `era` do arquivo de fases: acrescentar as `Feature` da época (`S3EP10_1`…`S3EP14`, `S4EP0`), sem as de reequilíbrio (`S4EP4`, `S4EP7`).
- Regiões 39 e 40 no quadro (seção 3.6); equipamento da faixa e os ranks de maestria que ele exige (seção 3.7).
- Refazer a proporção de `scale_from` com um chefe da faixa que os dois lados tenham, ou manter a do Lugh e registrar.
- Antes de começar: a meta do nível 95 jogada no cliente e a história decidida (se as fases continuam aparecendo pelo nível ou passam a depender dos NPCs).

## 9. Como dividir o trabalho

- A análise (causa, pistas, atribuição fase → mapa) fica na sessão principal; a execução vai para subagentes mais baratos com um resumo completo: o que já foi estabelecido, os moldes a seguir, o que não tocar, como verificar e o que relatar.
- Dois executores em paralelo só com arquivos disjuntos, sem escrever na cópia de laboratório e sem commit; a sessão principal confere (testes, leitura de volta), aplica e faz o commit.
- O relato de um executor não é prova: conferir os números antes de avisar o operador.
