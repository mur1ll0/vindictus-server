# Valores de jogo ajustáveis (base para o painel B4)

Onde ficam, no conteúdo, os números que definem drop, EXP, títulos, níveis e pilhas, e por onde eles chegam ao servidor e ao cliente. O painel de administrador (bloco B4) deve editar estes pontos. Pelo painel (B4.5, tela "Ajustes de jogo") já se editam as taxas do FeatureMatrix (`ExpRate/GoldRate/APRate` de combate e história, `ExpRate_Monster`), `QuestInfo.DropItemCountMin/Max`, `EnhanceServerInfo.SuccessRatio` e `EnchantInfo.Min/MaxSuccessRatio`. Desde o B4.5b, salvar na tela publica os valores como uma versão própria e o jogo relê o conteúdo com a sobreposição nova e troca em memória, sem reiniciar (`Runtime::reload_assets`); edições pendentes do ciclo antigo valem quando a versão é publicada. A sobreposição é aplicada na carga do servidor (`Assets::read_with_overlay`) e na cópia do cliente pelo `start-lab.bat` (`content_edits.apply_client_tuning`, inclusive o `EnhanceInfo.SuccessRatio` de todos os tipos no nível ajustado). Hoje eles são aplicados pela camada `scripts/content/content_overrides.py` (servidor) e por `scripts/client/apply_original_content.py` (cópia do cliente).

## Fontes

| Fonte | Caminho | SHA-256 | Papel |
|---|---|---|---|
| Conteúdo do servidor (modificado) | `ServidorVindictus/Server/zh-tw-x-gm/Bin/heroesContents.db3` | `fe0cf8bcef27…` | fonte amarrada de todos os perfis (o hash dele fica nos manifestos) |
| Conteúdo original do servidor | `TutorialRagezone/DB/server/heroesContents.db3` | `5d367666fd006ffd670e1fc85cfeb087006c3fa89522d108fb60a95925055781` | valores originais das colunas abaixo |
| Banco original do cliente | `TutorialRagezone/DB/client/sql/heroes.db3` | `c22ec7fe22f948250fc0e7dacf82acfdfe547141b03a0a6f10a1bda3cc436188` | valores originais aplicados na cópia `.cache/play-client/sql/heroes.db3` |

Os caminhos são relativos a `D:\PROJETOS\VindictusPrivate`. As três bases são somente leitura; a cópia do cliente guarda o estado anterior em `heroes.db3.pre-original-content`. Mais bancos de referência: `docs/client-compatibility.md`, seção "Bancos de conteúdo de referência".

## Pontos ajustáveis aplicados

| Tabela | Coluna | Chave da linha | O que controla | Modificado → original | Servidor (perfil → uso no Rust) | Cliente |
|---|---|---|---|---|---|---|
| `QuestInfo` | `DropItemCountMin`, `DropItemCountMax` | `ID` | quantos monstros comuns de uma fase recebem drop (sorteio Min..Max no `GetSectorSequence`) | 20/20 → 1/2 (269 quests) | `npc-scripts.json` `mission.quests` [3], [4] → `QuestDigest.item_count_min/max` → `MissionContents::assign_drops` | exibe e compara com o próprio banco |
| `QuestInfo` | `MaxPlayCount` | `ID` | limite de jogadas por dia | sem limite → ex.: 1 (55 quests) | `npc-scripts.json` `quests.quests` `MaxPlayCount` → contagem de jogadas do quadro | quadro de quests |
| `QuestInfo` | `QuestSet` | `ID` | conjunto de quests (agrupamento/quadro) | ex.: 1 → 2000 (5 quests) | `npc-scripts.json` `quests.quests` `QuestSet` | quadro de quests |
| `QuestInfo` | `DisableUserShip`, `EnableUserDSMode` | `ID` | se a quest aceita navio próprio / servidor dedicado de usuário | False → True (5 quests de dragão) | `npc-scripts.json` `mission.quests` | criação de navio |
| `QuestDifficultyInfo` | `MinLevel` | `QuestID`, `Difficulty` | nível mínimo por dificuldade | 1 → ex.: 50 (867 linhas) | `npc-scripts.json` `quests.difficulties` [2] → disponibilidade da quest por nível (`QuestOwner`) | o banco do cliente já tem o original |
| `StoryLineInfo` | `RewardExp` | `StoryLineID` | EXP da conclusão da história (vezes `ExpRate_Story`) | ex.: 2400 → 800 (10 histórias) | `npc-scripts.json` `storylines[].info.RewardExp` → `complete_storyline` | diário de histórias |
| `TitleGoalInfo` | `TargetCount` | `ID` | quantas ações a meta de título exige | 1 → 10…1000 (440 metas; aranha com chute 50, chute 25, agarrão 10/100/300/1000) | `npc-scripts.json` `progression.title_goal_targets` [2] → `Progression::proceed` | contador "x/N" da janela de títulos |
| `ItemClassInfo` | `MaxStack` | `ItemClass`, `Feature` | pilha máxima | 1000 → 100 (5.148 classes no servidor, 10 no cliente) | `item-catalog.json` `classes[].max_stack` → planejador de entrega e mover/empilhar | empilhar no inventário |
| `ItemClassInfo` | `ExpireIn` | `ItemClass`, `Feature` | validade em segundos ao criar o item | ex.: sem validade → 43200 (2 classes) | `item-economy.json` `classes[].expire_in` → `Item.Initialize` (validade) | tooltip |
| `ItemClassInfo` | `RequiredLevel` | `ItemClass`, `Feature` | nível para usar/equipar | 1 → 8 (`test_luck_150`) | `item-economy.json` `classes[].required_level` | — |
| `EnhanceServerInfo` | `SuccessRatio` | `EnhanceType` (o nível como texto), `EnhanceLevel`, `Feature` | chance de sucesso da melhoria por nível; é a que o `EnhanceItemProcessor` usa (sobrescreve a do `EnhanceInfo`) | 1.0 → 1.0 nos níveis 1–3, 0,75 (4–5), 0,5 (6–8), 0,4 (9–12), 0,33 (13–15) nas linhas `!zhCN` (12 linhas; o original guarda o valor como texto `'.33'` e o SQLite.NET do servidor lê `REAL` como `Single`) | `item-enhance.json` `server[].success_ratio` → `item_enhance::Contents::server_ratio` | o banco do cliente não tem a tabela |
| `EnhanceInfo` | `SuccessRatio` | `EnhanceType`, `EnhanceLevel`, `Feature` | chance exibida/da tabela por tipo de equipamento; no servidor o valor é trocado pelo do `EnhanceServerInfo` | 1.0 → ex.: 0,75/0,33 (2.210 linhas) | `item-enhance.json` `enhance[].success_ratio` (lido, não decide o sorteio) | `scripts/client/apply_original_content.py` aplica as 2.210 células na cópia |
| `EnchantInfo` | `MinSuccessRatio`, `MaxSuccessRatio` | `EnchantClass` | chance de sucesso do encantamento no início e no fim do minijogo (em %; `EnchantSuccessBonus` soma) | 100/100 → os valores originais, ex.: 25/60, 25/40, 35/74 (163 linhas) | `item-enhance.json` `enchant[].min_ratio`/`max_ratio` → `enchant::success_ratio` | `scripts/client/apply_original_content.py` aplica as células na cópia |
| `ManufactureRecipeInfo` | `ExperienceRequired`, `GradeRequired` | `RecipeID` | experiência e grau do ofício exigidos para aprender/fabricar a receita | 0/0 → os valores originais, ex.: 350/2, 370/2, 340/1 (1.695 e 1.534 linhas) | `item-enhance.json` `manufacture_recipes[]` → `manufacture::State::acquire_recipe` (e a fabricação, B3.1b) | `scripts/client/apply_original_content.py` aplicou as 3.229 células na cópia |

Notas:
- `EnhanceInfo` e `EnhanceServerInfo`: as mesmas chaves (`EnhanceType`, `EnhanceLevel`, `Feature`) nas duas bases; só `SuccessRatio` difere. `EnhanceStatInfo`, `EnhanceBonusServerInfo`, `EnhanceInsteadMaterialInfo` e `RepairEnhanceInfo` são iguais.
- `QuestInfo`, `QuestDifficultyInfo`, `StoryLineInfo` e `TitleGoalInfo` têm as mesmas chaves, na mesma ordem, nas duas bases. Em `ItemClassInfo` a chave é o par (`ItemClass`, `Feature`), porque `ItemClass` se repete; uma linha sem par (`hagie_noluck_inner_free`/`hagie_noluck_inner_armor`) mantém o valor do servidor.
- Os perfis `fiona-inventory` (entrega inicial) e `normal-equipment-profile` ainda leem `ExpireIn`/`RequiredLevel` do conteúdo do servidor: as únicas diferenças que veriam são dois `ExpireIn` e o `RequiredLevel` de um item de teste, e esses perfis estão amarrados à criação de personagem.


Regra do laboratório (decisão do operador, 20/12/2026): `FeatureMatrix` `BraceletSlotTypeDuplicationCount` 1 → 4 e `BraceletSlotTypeDuplicationProbability` 10 → 100, aplicados por `export_item_enhance.py` (`BRACELET_SLOT_RULES`) em `item-enhance.json` `features` → `bracelet::Contents::gemstone_info`. Cada slot de uma pulseira nova é sorteado sozinho por `BraceletGemstoneTypeProbability` (10;30;30;30: diamante 10 %, safira/rubi/esmeralda 30 %), então uma cor pode se repetir em todos os slots (quatro rubis numa `bracelet_gold` ≈ 0,8 %). Com os valores do conteúdo cada slot tinha uma cor diferente. Cada pulseira de um mesmo pedido de vários itens (ex.: dar 10 pelo painel) sorteia os seus slots (o original sorteia uma vez por pedido e repete nos itens). O cliente não lê essas chaves.

## Iguais nas duas bases (já originais)

- `MonsterInfo`: EXP (`Exp`), HP e dificuldade dos monstros.
- `MonsterDropItemInfo`: itens, pesos (`Weight`), absolutos (`IsAbsolute`) e drops únicos dos monstros.
- `PropItemWeightInfo`, `PropItemExpectationInfo`, `NamedPropItemInfo`, `NamedPropDropAmountInfo`: drops de props.
- `QuestGoalInfo`, `TitleInfo`, `TitleStatInfo`, `LevelUpExpInfo`, `CharacterClassInfo`.
- `FeatureMatrix`: taxas globais `ExpRate_Combat`, `GoldRate_Combat`, `APRate_Combat`, `ExpRate_Story`, `GoldRate_Story`, `APRate_Story`, `ExpRate_Monster` (só as URLs de `EndPoints` diferem).

Esses também são candidatos a ajuste no painel (por exemplo, as taxas do `FeatureMatrix` multiplicam EXP, ouro e AP), mas hoje já correspondem ao original.

## Diferenças ainda não usadas pelo servidor

Tabelas alteradas no conteúdo do servidor que pertencem a sistemas do B3 ou de cosméticos, sem consumidor no Rust: `CustomizeItemInfo`/`CustomizePriceInfo` (salão de beleza), `PetInfo` (36), `EquipItemInfo` (4), `EntityAttribute` (5). Quando esses sistemas forem migrados, decidir a fonte de cada uma e acrescentar aqui.

## Como reaplicar

```powershell
py -3.13 scripts/content/export_item_catalog.py --output .cache/private-content/item-catalog.json
py -3.13 scripts/content/export_item_economy.py --output .cache/private-content/item-economy.json
py -3.13 scripts/content/export_npc_scripts.py --output .cache/private-content/npc-scripts.json
py -3.13 scripts/content/export_item_enhance.py --output .cache/private-content/item-enhance.json
py -3.13 scripts/client/apply_original_content.py --client-copy .cache/play-client --apply
docker compose up -d --build --wait
```

## Ein Lacher: os três números do dano (PROVISÓRIO)

No modo igualado o dano não vem do equipamento, vem de três números por fase, classe e arma. A Nexon os guardava só no servidor dela, então os nossos são uma **estimativa que o operador ainda não confirmou** (`docs/future/na-content/ein-lacher-desenho.md`, 3.3). Ficam em **Ajustes de jogo → Ein Lacher (provisório)**, que só tem linhas com o perfil `equal-quest.json` ligado.

| Número | O que faz | Aceito | Valor inicial |
|---|---|---|---|
| `a` | coeficiente do dano do jogador; só a parte inteira conta | 1 a 1.000 | vida do chefe ÷ (180 s × rendimento), entre 1 e 100 |
| `b` | base do dano que o jogador recebe | 0,001 a 1.000 | a fórmula normal do 1.69 com o ataque do chefe e uma defesa de referência |
| `c` | vida de referência do dano recebido; 0 desliga a escala | 0 a 1.000.000 | 7.143 |

- As constantes de referência (180 s, rendimento 60, defesa 12.000, vida 7.143, limites de `a`) estão todas em `src/domain/equal_quest.rs`, módulo `reference`. Não há medida por classe nem por arma: o valor inicial é o mesmo para todas na mesma fase.
- Edição do tipo `equal_factor` (migração `0072_equal_quest.sql`), alvo `<fase>#<classe>#<1 ou 2>` ou `<fase>#*#0` para a fase inteira. A linha da arma vence a da fase, que vence o valor inicial; **Restaurar o padrão** apaga a edição.
- Publicada e recarregada na hora; vale na próxima partida. Para calibrar, `equal_quest_runs` guarda segundos, quedas e golpes de cada partida terminada.

## Chaves de evento no painel (extensão do laboratório)

Não existe no jogo original: em **Ajustes de jogo → Eventos** um admin liga ou desliga as chaves de evento do FeatureMatrix da região (EN-EU-X-GM). O exportador de economia (`scripts/content/export_item_economy.py`, seção `events`) lista as chaves que começam com `Event`, sem token de outra região (`kokr`, `jajp`, `zhcn`, `zhtw`, `cntw`, `thth`…), cujo valor é vazio, `1` ou uma versão (inteiros e caminhos são parâmetros de evento) e que alguma linha do conteúdo usa, mais as chaves gerais `BoostEvent` (todas as linhas de `PeriodicEventInfo`) e `AllUserGoalEvent` (todas as de `AllUserGoalInfo`): 231 chaves, com as linhas por tabela.

- A edição é do tipo `event` (`{"enabled": true|false}`, migração `0057_content_event_switches`), publicada como as taxas e recarregada na hora. O valor vira `1` (ligado em qualquer versão) ou `""` nas políticas do catálogo (itens de evento existem ou não) e dos NPCs (ShopInfo, StoryLineInfo/QuestInfo, falas), e vai ao cliente como override no `SyncFeatureMatrix` do próximo login.
- O painel marca as tabelas que o servidor já lê (ShopInfo, StoryLineInfo, QuestInfo, ItemClassInfo, EquipItemInfo, EventDropItemInfo — o núcleo de evento dos chefes, recalculado com as chaves —, PeriodicEventInfo — a recompensa do BoostEvent a cada BoostEventPeriod online — e StoryLinePeriodInfo); as outras (EventTemplate, AllUserGoalInfo, PeriodicEventInfo, cupons, títulos, drops…) aparecem riscadas: a chave liga, mas o efeito espera a migração desses sistemas (B5 Eventos/UserCare). O SAO, por exemplo, é quase todo `AllUserGoalInfo`.
- Metas coletivas (`AllUserGoalInfo`, datas fixas de 2013–2015): ao ligar a chave de uma meta, cada grupo de linhas da mesma Feature é deslocado para que a primeira janela comece na publicação da versão que ligou a chave (`event_since` do overlay); desligar e ligar de novo recomeça. Exige também `AllUserGoalEvent`.
- Missões (Ajustes de jogo → Missões, N95): as chaves do FeatureMatrix que o servidor já lê ao partir (`QuestContentsExtension.GetMaxPlayCount`): `Event_PlayCount_Unlimited` (1 = as fases com `QuestInfo.MaxPlayCount`, as raids, não têm limite) e `Event_PlayCount_Plus` (viagens somadas ao limite, 0–99). Publicadas como os ajustes de guilda e recarregadas na hora; valem na próxima partida. As viagens já contadas não mudam. Lugh e Eochaid têm `MaxPlayCount` 1 no banco original (o do servidor deixa vazio, sem limite; `content_overrides.py` restaura o original) e nenhuma linha de `QuestPeriodInfo`, então a contagem deles nunca zera.
- Agenda (Ajustes de jogo → Agenda, `GET/POST /api/tuning/schedule`, `DELETE /api/tuning/schedule/{name}`): eventos do AdminClient com modelo `EventTemplate` (exportado em `item-economy.json`), início e fim, período diário no horário do servidor e mensagens. A cada minuto o jogo liga ou desliga as chaves (`Chave` = "0", `Chave[valor]`) e os modificadores `droptable mod/reset`, fora das versões publicadas, e recarrega o conteúdo; o cliente recebe as chaves no `SyncFeatureMatrix` do próximo login.
- Descrição: o (i) de cada chave abre (mouse ou toque) o que o evento traz, montado no servidor (`GET /api/tuning/events/{key}`) a partir da seção `events[].detail` do exportador de economia (até 60 linhas por tabela) com nomes e ícones do catálogo do painel, e marca cada seção como "funciona no servidor" ou não.
- Chaves só de NPC: o exportador lê também o `NpcTalkInfo.xml` do servidor; uma chave usada só pela fala padrão de um NPC (o NPC fica na cidade enquanto ela estiver ligada) ou por uma condição `<feature>` de botão aparece com as tabelas `NpcTalkInfo` e `NpcCondition` (ambas migradas), e a descrição lista os NPCs com o local.
- Collabs (SAO e Fairy Tail, extensão de 03/11, `scripts/content/collabs.py`): filtros SAO e Fairy Tail do grupo Collabs; as chaves dos collabs de outras regiões (`_jajp`, `_kokr`, `_cn`) entram marcadas "adaptado de JP/KR/CN". O cartão Collabs tem os pacotes **SAO completo (EU)** e **Fairy Tail completo (EU)**: "Ligar tudo" marca as chaves do evento inteiro (NPCs, histórias, lojas, drops, um só conjunto de metas `Event_SAO_AllUserGoal_us` e `AllUserGoalEvent`) e desmarca as cópias de outras regiões; Salvar publica tudo numa versão. As roupas dos collabs ganham ClassRestriction das classes portadas cujo corpo tem modelo para elas (`collabs.unlock_masks`: categoria do grupo `label` no `player_costume.txt`; Lann/Kai/Hagie male, Karok giant, Hurk tall, as demais e a Miri female; acessórios sem modelo para todas as 12) no servidor (`content_additions.connect`) e na cópia do cliente (`apply_lab_content_additions.py`), salvo override do editor de itens. A primeira versão (28 bits, 03/11) deixava o tooltip sem classes e a prévia sem modelo no outro corpo (relato de 05/11). As roupas Fairy Tail não têm texturas (`materials/models/armor/fairytail`) em nenhum cliente disponível (EU 1.69, NA, Windictus 2023): aparecem brancas na prévia e xadrez vestidas. O laboratório desenha texturas próprias (06/11, `scripts/client/fairytail_textures.py`): blocos de cor e padrões simples (tecido, couro, metal) sobre as ilhas UV de cada modelo, com papel por altura, lado e área da ilha; a textura base já é a cor final, porque as peças usam as paletas fixas `fix_red/green/bluechannel` (tinta identidade da máscara RGB dos shaders de armadura), e o alfa do normal map é a máscara de brilho; VTF 7.2 DXT1/DXT5 com mipmaps como os do cliente. Os 42 arquivos ficam fora do git em `.cache/private-assets/collabs/fairytail` (`collab-assets.json`) e entram na cópia do cliente num pacote novo de `materials/models/armor/fairytail` (`apply_lab_content_additions.collab_asset_files`). O EU 1.69 também não tem os ícones das peças (`ItemClassInfo.Icon` `eq_fterza_jpn_*`, `eq_ftlucy_jpn_*`, `eq_ftwendy_jpn_*`, TGA 40x40 em `scaleform/item_icon`): o gerador copia os oficiais do cliente NA, que entram no último pacote original dessa pasta (o cliente não lê partes novas de uma pasta existente), e as cores das texturas seguem esses ícones (revisão de 06/11, depois do relato de peças brancas e ícone vazio). Troca (decisões de 05/11 e 06/11): a loja ENUS do Kirito (depois da história dele) vende as peças avatar do SAO e a loja de bingo do Makarov as da Erza, Lucy e Wendy (o Natsu fica de fora: nenhum cliente tem os modelos dele), em ouro porque um jogador sozinho não cumpre as metas coletivas: 50.000 por peça e 100.000 pelas raras/Shining/Klein (25.000 por Revival Stone ou Pink Bingo Coupon que custavam); as caixas ENUS do Kirito e do gato também passam a ouro (`ShopInfoPrice`: 25.000, 75.000, 100.000, 175.000 e 200.000) (`lab_content_additions.json`, servidor e cópia do cliente); as histórias dos collabs dão os itens sem a validade de 2014 (`export_npc_scripts.without_collab_expiry`; o cupom diário do Makarov chegava vencido). Os textos sem inglês no cliente EU (falas e nomes do Fairy Tail, itens dos collabs) vêm de `scripts/content/collab_texts.json` (inglês oficial do NA em `official_na`, traduções do laboratório em `lab`), aplicados só onde falta a linha ou ela está em coreano (cópia do cliente, catálogo do painel, cash shop e nomes de itens).
- Hipótese a confirmar no cliente: o cliente aplica as chaves do `SyncFeatureMatrix` também ao conteúdo que carrega (NPCs e decorações de evento); o roteiro `docs/client-tests/B5-eventos.md` verifica.
