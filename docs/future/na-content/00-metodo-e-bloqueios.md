# Método comum e bloqueios para trazer conteúdo do NA ao 1.69

Status: estudo (09/11/2026). Nada implementado, nada copiado. Vale para todos os documentos desta pasta. **Hipótese** marca o que não foi testado no cliente.

## 1. Fontes comparadas

| Lado | Caminho | Uso |
|---|---|---|
| NA, arquivos | `F:\Games\vindictus\hfsExtracted` (355.640 arquivos, 94,8 GiB) | modelos, mapas, efeitos, sons, scripts, textos; só leitura |
| NA, banco | `hfsExtracted\sqlite\heroes.db3` (495 tabelas, já em claro) | fases, monstros, itens, receitas |
| NA, código 32 bits | **não está mais no disco** (era `F:\Games\vindictus\appdata\en-US\bin`) | mesma arquitetura do 1.69; melhor fonte para refazer classes nativas; pedir novo download se for preciso |
| NA, código 64 bits | `.cache/bin_x64` (cópia pedida pelo operador, 48 arquivos) | os mesmos símbolos e a mesma lógica; fonte de leitura enquanto os de 32 bits não voltarem |
| NA, manifesto | `F:\Games\vindictus\patchdata\<hash>` (JSON em zlib, caminhos em base64 UTF-16) | lista e tamanho de todo arquivo que o cliente tinha, inclusive os que não estão mais no disco |
| 1.69, cliente | `.cache/play-client` (`hfs_extracted`, `sql/heroes.db3`, `bin/`) | o que o laboratório tem hoje (inclui Delia e Miri) |
| 1.69, servidor | `..\ServidorVindictus\Server\zh-tw-x-gm\Bin\heroesContents.db3` (251 tabelas) | setores, entidades, drops: o que o cliente não tem |

**Atualização de 21/12/2026:** o operador removeu o jogo NA e manteve só `hfsExtracted`, `patchdata` e `.cache/bin_x64`. O que ficava solto na raiz do cliente, fora dos pacotes, não está nessas pastas: `sound/bgm` (161 arquivos, 766 MiB) e `sound/ambient` (129, 218 MiB) — música e ambiente das fases e cidades —, `media` (vídeos; 13 arquivos, 140 MiB que o 1.69 não tem) e `bin` (DLLs de 32 bits). Dos sons soltos, o 1.69 não tem 141 (505 MiB): 68 (231 MiB) existem em `C:\Windictus 2023\sound` com o mesmo tamanho (os 5 de Berbhe entre eles) e 73 (274 MiB) não existem nesta máquina (quase todos da Temporada 4, mais `amb_3_22e_night_loop.wav` de Donegal). Lista em `.cache/verification/berbhe/na-loose-sound-nowhere.txt`. O operador pode baixar o cliente de novo: pedir pela pasta que falta.

Os DLLs só foram lidos por busca de *strings* (regra de carga da máquina: nenhuma análise de binário inteiro).

## 2. Onde o 1.69 termina

- `FeatureMatrix` do servidor (coluna `ZH-TW-X-GM`): `S3EP4` ligado, `S3EP5` vazio, `MaxLevel` = 90.
- `server.dll` 1.69: 108 classes `CNPC_*` (RTTI). O último chefe da Temporada 3 com classe própria é o Lugh (`CNPC_Lughlamhfada`, EP4).
- Conteúdo do servidor: `Sectors` vai até `quest_s3_ep4_lughlamhfada`; `MonsterDropItemInfo` só tem monstros até o `MonsterID` 800 (a Regina, 781, tem 420 linhas; o Lugh, 803, nenhuma).
- O EP5 (Eochaid) está pela metade: fases, mapas `3_16`–`3_19`, modelos e `npc_variations.txt` existem, a classe nativa não.

## 3. O que o cliente NA tem e o que não tem

| Parte do conteúdo | No cliente NA? | Como obter |
|---|---|---|
| `QuestInfo`, `QuestDifficultyInfo`, `QuestGoalInfo`, `MonsterInfo` | sim | converter colunas (o NA tem colunas a mais) |
| Itens, equipamento, receitas (`ItemClassInfo`, `EquipItemInfo`, `CraftShopInfo`, `CombineCraft*`, `Manufacture*`, `RecipeMaterialInfo`, `SetItemInfo`) | sim | converter; `ClassRestriction` texto → máscara |
| Lista de drops por fase (`MonsterDropKeyItemInfo`) | sim, **sem pesos** | serve de lista; pesos pelo molde do 1.69 |
| `Sectors`, `SectorGroupInfo`, `Entity`, `EntityAttribute` (sequência de mapas, spawners, gatilhos) | **não** | escrever, usando os nomes do lump de entidades do BSP |
| `MonsterDropItemInfo`, `PropItem*`, `NamedProp*`, `StoryLineDropItemInfo` | **não** | escrever pelo molde de uma fase equivalente do 1.69 |
| Histórias (fases da história, condições, recompensas) | **não** (só os textos) | reescrever a partir dos textos `HEROES_STORYLINE_*` |
| Comportamento do chefe | parte em texto (`npc_variations.txt`, roteiros `_*_motion.txt`), parte em código nativo | ver seção 4 |

Os BSPs do NA não trazem os spawners das fases: `3_22a` tem 22 `info_npc_spawn_destination` e nenhum `npc_template_maker` de monstro. No 1.69 é igual (o `3_15` do Lugh só tem o gatilho `trig_boss`; o spawner `npc_boss` está na tabela `Entity` do servidor). Isso confirma, para os mapas de raid, a hipótese 1.1 do [editor de fases](../stage-editor.md): **quem define o que nasce é o servidor**.

## 4. O bloqueio principal: cada chefe é uma classe nativa

- Cada chefe tem uma classe C++ no `server.dll` (a parte *host* do cliente) e, quase sempre, uma tabela de rede no `client.dll`. Exemplo: `CNPC_Dullahan` / `DT_NPC_DULLAHAN`, com 34 símbolos próprios (3 atividades, 12 eventos de animação, 6 condições, 6 agendas, 7 tarefas).
- O NA tem **73 classes `CNPC_*` que o 1.69 não tem**: Aessidhe, Aessidhe_Summon, Agares, Aidan, Arcana, Balor, BalorHorse, BalorRider, Barbarian, Bres, Brigit, Butcher, Ceasair, Chipmunk, Claire, Companion, DeathFreeze, Dullahan, Elculous, ElculousPlayerAlly, Enok, Eochaid, Epona, Esras, FullMetal, FullMetal_Giant, Garvan, Ghost, Habitant, Hose, Irusan, Jormungandr, Laura, Laura_Stem, Lucian, Lughlamhfada2, Macha, ManaGolem, Marject, Mate, Medusa, Milled, Mimic, Morbus, Morfessa, Morgant, Naberius, Naberius_Arms, Neamhain, Neberez, Neit, Neit_Tentacle, PlayerStartMenuActor, Priest, Ragnahim, Romel, Rupacitus, Selren, Semias, Siete, SoulAbsorb, Spinos, Sreng, StartActor, StoneStatue, Taratan, Unknown_Giant, Uscias, Vanguard_Knight, Vanguard_Revival, Vanguard_Two_Hand, Wordless, Worm.
- O que **não** é código: a lista de ataques e os pesos por fase de vida (`mode_attack` → `ai_action` em `npc_variations.txt`), os golpes, áreas de dano, sons e efeitos de cada animação (roteiros `_<chefe>_*_motion.txt`). Isso é texto e vem junto com o modelo.
- Os roteiros usam eventos `AE_*` genéricos que o 1.69 também não conhece (no Dullahan: `AE_CL_ENABLE_EFFECT`, `AE_WEAPON_PLAY_SEQUENCE`, `AE_WEAKPOINT_EVENT`, `AE_CL_ENABLE_CAM_REGULAR_DIST`…). Cada documento lista os seus.

Três caminhos, do mais barato ao mais fiel:

| Caminho | O que é | Custo | Resultado |
|---|---|---|---|
| A. Classe substituta | registrar a entidade nova (`npc_dullahan`) sobre uma classe que o 1.69 tem (um chefe humanoide de arma, por exemplo) e retirar ou traduzir, na preparação, os eventos que o 1.69 não conhece | médio: um *stub* de fábrica de entidade nos dois DLLs, mais a limpeza dos roteiros | o chefe anda, ataca com os golpes do roteiro e morre; **sem** as mecânicas próprias (no Dullahan: separação do espírito, escudo, selo, raio) |
| B. Classe reconstruída | ler as funções da classe no `server.dll` de 32 bits do NA e reescrevê-las como *stubs* numa seção nova dos DLLs do 1.69, como foi feito para a Delia e a Miri (`scripts/client/patch_class_routing.py`) | alto: dezenas de funções por chefe; cada chefe é um trabalho próprio | mecânicas iguais às do NA |
| C. Trocar a base do cliente | usar o cliente NA inteiro | proibitivo para este projeto (protocolo, 495 tabelas, proteção) | — |

Recomendação: **A primeiro, B por mecânica**, com checkpoint de cliente entre os dois. O primeiro chefe a tentar é o Eochaid (EP5), porque os arquivos já estão no 1.69 e só falta a classe: é o teste mais barato do caminho A.

**Hipótese a confirmar antes de qualquer promessa:** que a tabela de fábricas de entidade do `server.dll` 1.69 aceita uma entrada nova apontando para o construtor de outra classe (foi o que o porte da Delia fez para `player_delia`, seção 8.10 de [../new-classes.md](../new-classes.md)), e que o cliente aceita a entidade com a tabela de rede da classe substituta.

## 5. Formatos: o que é igual e o que converte

| Tipo | NA | 1.69 | Ação |
|---|---|---|---|
| `.bsp` | VBSP 20, lumps 7/9/27 versão 2, 8/10/56 versão 1, *game lump* `sprp` versão 7 ou 8 (entradas de 64 ou 72 bytes por objeto estático) | igual nos lumps; `sprp` versão 5 ou 6 (entradas de 60 bytes) | **converter o `sprp`**: o motor 1.69 lê 60 bytes por entrada em qualquer versão e fecha o jogo num modelo nulo (BB-1, 21/12/2026); o preparador grava o lump no formato do 1.69 (`stage_na_content.static_props_as_169`, bytes a mais no fim de cada entrada, validado em `3_15` e `3_19`) |
| `.mdl` | v44 e v45 (589 de 2.340 modelos de monstro são v45) | v44; v45 pela nossa `datacache.dll` | `mdl_v45_to_v44.for_169`: converte quando o nome cabe em 63 caracteres; senão fica v45 |
| `.vvd` | v4 e v5 (267 arquivos, sobretudo cenário novo) | v4; v5 pela nossa `datacache.dll` | copiar |
| `.vvd` / `.vtx` / `.phy` | v4 / v7 / 16 | iguais | copiar |
| `.vtf` | 7.2 | 7.2 | copiar |
| `.vmt` | shader `heroes_pbs` em 2.747 materiais | o mesmo, pela nossa `stdshader_dx9.dll` (`docs/client-source.md`) | copiar com o `$pbrmap`; a transição vira o `Heroes_PBS` em que termina (`stage_na_class.pbs_material`) |
| `.efx`, scripts `.txt` | texto | texto | copiar; scripts compartilhados por mescla (`scripts/client/kv_merge.py`) |
| som | `.wav` | `.wav`, `.mp3` | copiar; entradas em `game_sounds_heroes_monster.txt` por mescla |
| grafo `.ain` | o NA não tem nenhum | o 1.69 só tem 40, de mapas antigos e cidades | não é necessário |
| ícones e imagens | `.tga`/`.dds` em `scaleform/` | iguais | copiar |

## 6. Ferramentas do projeto que já servem

- **Preparação de arquivos do NA:** `scripts/client/stage_na_class.py` (cópia por nome, fecho de materiais, conversão v45→v44, cópia de mescla dos scripts). Para conteúdo de fase falta uma variante por monstro e mapa (mesmas funções, outra regra de seleção).
- **Teste de laboratório:** um conteúdo preparado numa pasta `lab-<nome>` (`scripts/client/lab_tests.py`) só é aplicado na cópia do cliente que o pediu (`apply_lab_content_additions.py --lab-test lab-<nome>`, registrado em `lab-backup/lab-tests.json`; `--no-lab-tests` desliga). A árvore do cliente do servidor nunca o aplica: serve para checkpoints de cliente que ainda não são conteúdo. Primeiro uso: `lab-berbhe-town-map` (BB-1). Hoje não há nenhum: a cidade de Berbhe deixou de ser teste em 25/12/2026, por decisão do operador, e é o conteúdo `s3-berbhe-town` da camada do nível 95. Para promover um teste: nome comum em `CONTENTS`, preparar de novo, conferir na cópia que nenhum pacote muda (a ordem alfabética dos conteúdos decide a das mesclas) e aplicar com `--no-lab-tests`.
- **Mapas:** o preparador segue, além dos materiais e dos objetos estáticos, os arquivos que o lump de entidades cita (modelos de `prop_dynamic`, *sprites*, tabelas de correção de cor), desde 21/12/2026. Desde 22/12/2026 segue também o **lump de arquivos embutidos** (lump 40, um zip): o `vbsp` grava ali cópias dos materiais com o reflexo do lugar (`maps/<mapa>/<material>_<x>_<y>_<z>.vmt`, um `patch` que inclui o material-base); o mapa cita a cópia, e sem o material-base o motor desenha a superfície em *wireframe* (relato de Berbhe). Converte ainda os nomes de estado de cidade que o 1.69 não conhece (`cc_change_town_state`, tabela fixa de 14 nomes no `client.dll`; nome fora dela fecha o cliente) e recusa um nome sem equivalente. Os mapas do EP5 e do EP7 foram preparados de novo com as duas regras em 22/12 (EP7: 2.570 arquivos).
- **Pacotes:** `scripts/client/hfs.py` (pacote `.hfs` novo com o índice regravado). Mapas podem ir soltos em `maps/` (seção 6 do editor de fases).
- **Banco do cliente:** `scripts/client/apply_lab_content_additions.py` (aplica linhas numa cópia do `heroes.db3`, idempotente, com backup).
- **Banco do servidor:** `scripts/content/content_additions.py` (vistas temporárias na frente do `heroesContents.db3`, sem alterá-lo) e `scripts/content/class_imports.py` (linhas do NA convertidas para as colunas do 1.69). Hoje cobrem itens, habilidades e receitas; **falta** estender para `QuestInfo`, `QuestDifficultyInfo`, `QuestGoalInfo`, `MonsterInfo`, `Sectors`, `Entity`, `EntityAttribute` e `MonsterDropItemInfo`.
- **Exportação para o Rust:** `scripts/content/export_npc_scripts.py` (perfil de missões) e os demais `export_*.py`.
- **DLLs:** `scripts/client/patch_class_routing.py` (seção nova, *stubs*, despacho por classe).
- **Distribuição:** versão nova do cliente pelo launcher (`scripts/dev/publish-client-version.ps1`); cada conteúdo é uma versão.

## 7. Regras de conversão do banco

- Copiar só as colunas que o 1.69 tem. `QuestInfo` do NA tem 13 a mais, `MonsterInfo` 4, `ItemClassInfo` 7, `EquipItemInfo` 8.
- O NA repete linhas por `Feature` (`S3EP7_X1&&!S4EP4` e `S3EP7_X1&&S4EP4`): escolher a linha da época do conteúdo (a sem os reequilíbrios `S4EP*`) e gravar a `Feature` com um nome que o servidor 1.69 conheça, ligado no `FeatureMatrix`.
- `ClassRestriction`: texto no NA (`fiona`, `female`, `all`, `dualsword`), máscara de bits no 1.69.
- IDs numéricos (`MonsterInfo.Identifier`, IDs de objetivo, `SectorID`): manter os do NA quando livres no 1.69; os de setor são novos.
- Tabelas que o 1.69 não tem (349, em [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md)) ficam de fora.

## 8. Ordem geral e teste

1. Preparar arquivos → pacote → **checkpoint de cliente: o mapa carrega** (comando de laboratório para entrar na fase vazia).
2. Classe do chefe (caminho A) → **checkpoint: o chefe nasce e luta**.
3. Banco (cliente e servidor), setores, drops, itens → fase completa pelo quadro.
4. Mecânicas próprias (caminho B), uma por etapa.
5. Entrada no roteiro `docs/client-tests/` de cada etapa visível.

## 9. Regras que continuam valendo

- O cliente NA é evidência só de leitura. **Copiar arquivos do NA para o laboratório é decisão do operador** (foi dada para a Miri em 30/10; não se estende sozinha a outro conteúdo).
- Arquivos do jogo nunca entram no Git; a preparação fica em `.cache/private-assets`.
- Um trabalho pesado por vez; nenhuma análise de binário inteiro.
- Fases de raid dependem do multijogador do B5 para grupo; solo usa o caminho do B2.

## 10. Como atualizar esta pasta

```bash
py -3.13 -s -E scripts/reverse/na_content_inventory.py
```

Regrava todos os documentos gerados e o `README.md` (≈ 2 minutos com os índices em `.cache/na-content`; apagar essa pasta refaz os índices, ≈ 6 minutos). Um conteúdo novo é uma entrada em `scripts/reverse/na_content_catalog.py`. Os arquivos `00-…` e `01-…` são escritos à mão.
