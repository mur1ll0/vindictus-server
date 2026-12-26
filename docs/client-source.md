# Código-fonte recuperado das duas `client.dll` (NA e 1.69)

Pedido do operador em 23/12/2026: transformar a `client.dll` do NA (`.cache/bin_x64`, x64, `0be9bfa584761111`) e a do 1.69 (`b284ba719047556b`, x86) em código que recompila, para comparar as regras e aplicá-las no 1.69 sem procurar bytes à mão.

## O que existe
| Peça | Onde (local, fora do Git) | Serve para |
|---|---|---|
| **Assembly com símbolos** | `.cache/client-source/{na,v169}/asm/` | É o fonte que **recompila a DLL**. Um arquivo por classe (`class/`), por biblioteca (`lib/`) ou por faixa de 64 KB (`text/`), e os dados em `data/`. Cada função é um segmento; todo endereço é um símbolo; o endereço original fica no comentário da linha |
| **Pseudo-C** | `.cache/client-source/{na,v169}/c/`, mesmos nomes de arquivo | **Ler e comparar** as regras. Não recompila: o descompilador adivinha tipos |
| **Índice** | `.cache/client-source/{na,v169}/index.tsv` | endereço, símbolo, título, arquivo e linha do pseudo-C, endereço do par na outra DLL, pontuação |
| **Diferenças de regra** | `.cache/client-source/rules.tsv` | pares cujas constantes, comparações (`cmp`), valores ou textos diferem |
| **C++ nosso** | `client-native/` (no Git) | funções do 1.69 reescritas em C++ e ligadas na DLL |

O fonte recuperado é proprietário: nunca vai para o Git (`AGENTS.md`). No Git ficam as ferramentas (`scripts/reverse/client_source/`) e o C++ escrito por nós.

## Situação medida (23/12/2026)
| | NA (x64) | 1.69 (x86) |
|---|---|---|
| DLL refeita a partir do fonte | **idêntica, byte a byte** | **idêntica, byte a byte** |
| Funções descompiladas (falhas) | 99.146 (0) | 109.165 (1) |
| Instruções em texto / como `DB` | 6.227.660 / 55.058 | 3.383.519 / 4.079 |
| Funções com nome | 35.792 | 20.671 |
| Funções pareadas | 15.784 | 15.784 |

- `DB` com a instrução no comentário: codificação que o MASM não reproduz (alinhamento, `push rbx` com prefixo REX, salto indireto com REX.W). O conteúdo está certo, só não é editável como texto.
- Ficam como bytes (`raw/`): cabeçalho, recursos, `.pdata`, assinatura e o `.vmp0` (VMProtect). Funções virtualizadas por ele não têm fonte.
- Os nomes RTTI do NA são embaralhados (`I21Aojmnw6wMo`). Os nomes de lá vêm do par no 1.69; classe que só existe no NA continua com o nome embaralhado.

### Quanto confiar no par
- Contra o mapa de slots da Delia que o projeto já tinha (`na-x64-to-169-vtables.json`, em parte conferido à mão): 20 slots com par no 1.69, 9 pareados aqui, todos iguais, e 11 sem par. Nenhuma inversão de ordem em 266 slots da tabela do jogador.
- Quando os dois lados são métodos virtuais, a classe coincide em cerca de 97 %.
- A pontuação do índice conta a evidência: ≥ 2 é forte; 1 a 2 é boa; abaixo de 1 é **pista**, confira lendo os dois corpos.
- Sem par não quer dizer que a função não existe no outro lado: pode ser curta demais, ter sido embutida em outra ou estar fundida com cópias iguais (o NA funde).

## Uso
Comparar uma regra (endereço de qualquer das duas, ou parte do nome ou do título):
```powershell
py -3.13 scripts/reverse/client_source/compare.py 38828180
```
```powershell
py -3.13 scripts/reverse/client_source/compare.py C_WeaponMeleeBase
```
O primeiro exemplo mostra `0xc` → `0x12`: o limite de 12 rastros que virou 18 no NA (`docs/future/client-trail-slots-study.md`).

Refazer a DLL depois de editar o assembly (só o arquivo mudado é montado de novo):
```powershell
py -3.13 scripts/reverse/client_source/link.py v169
```
A saída é `.cache/client-source/v169/client.dll`. A peça tem de caber no lugar original; se crescer, o ligador recusa e o caminho é o C++. `--verify` exige igualdade com o original. `gen_asm.py` apaga e regera `asm/`: mudança que deve durar vai para `client-native/`.

### Aplicar uma regra no 1.69 em C++
1. Ache a função do 1.69 e o par do NA com `compare.py`; leia o assembly do 1.69 para confirmar parâmetros e convenção.
2. Escreva `client-native/src/<assunto>.cpp` com `client169.h`: `REPLACE` (o corpo novo), `ORIGINAL` (o corpo antigo, ainda chamável), `CLIENT` (outra função do cliente), `CLIENT_DATA` (variável). Exemplo que roda: `client-native/tests/envelope.cpp`. O `ORIGINAL` é uma cópia montada do código gerado; quando outro passo da cadeia já mudou o **interior** da função (limite de classe, desvio), ele passa a ser a própria função no lugar, alcançada por um trecho com as primeiras instruções e um salto para o resto, para não perder essa mudança. O `native.py` lista essas funções em `in_place`. Uma função assim pode ter a mudança logo na entrada (o limite das condições em `0x387de55b`): só é recusada (`already changed`) a que é substituída **sem** `ORIGINAL`, porque nada guardaria o que o outro passo fez. A conferência de convenção mede a função até onde a seguinte começa (`index.tsv`): uma que termina em salto para outra não é medida pelo `ret` da vizinha.
3. Ligue sobre a DLL original ou sobre uma já modificada pelos *scripts* de `scripts/client`:
```powershell
py -3.13 scripts/reverse/client_source/native.py --in .cache/play-client/bin/client.dll --out .cache/client-source/client-native.dll
```
A ferramenta cria a seção `.hsrc` e troca a entrada da função por um salto. Ela recusa: função que outro patch já mudou, convenção de chamada que quebraria a pilha, símbolo indefinido, construtor global, exceção ou TLS no C++.

`client-native/src` tem o gancho (HK1, HK2). A cadeia de `docs/client-dll-patches.md` continua valendo; o `native.py` entra **depois** dela, por `scripts/client/patch_native.py`.

**O NA não se copia para o 1.69.** Ponteiros têm 8 bytes lá e 4 aqui, então todo deslocamento de campo muda (`+0x394c` no NA é `+0xdd4` no 1.69). O NA mostra a regra; os campos vêm do par no 1.69.

## `server.dll` (NA e 1.69)
Feito em 23/12/2026 com as mesmas ferramentas e o mesmo formato, em pastas próprias: `.cache/server-source`, projeto do Ghidra em `..\Tools\ghidra-work\server-source`. O NA (`.cache/bin_x64/server.dll`, `9f674dbab6f31b0d`) é x64; o do 1.69 (`Vindictus1.69EN`, `d7727e182f6cdec1`) é **x86**, base `0x40000000`. A cópia do laboratório não serve de base: já tem os nossos patches.

| | NA (x64) | 1.69 (x86) |
|---|---|---|
| DLL refeita a partir do fonte | **idêntica, byte a byte** | **idêntica, byte a byte** |
| Instruções em texto / como `DB` | 3.644.608 / 39.288 | 3.119.013 / 4.645 |
| Funções com nome | 31.151 de 77.609 | 24.792 de 103.531 |
| Funções pareadas | 17.371 | 17.371 |
| Funções descompiladas (falhas) | 77.050 (0) | 101.421 (0) |

Dos pares, 4.001 têm constantes ou textos diferentes (`.cache/server-source/rules.tsv`). Conferência independente: nas tabelas virtuais de `CHeroesPlayer`, `CHeroes_AI_BaseActor`, `CWeaponHookshot` e `CBaseTrigger`, 1.458 pares e nenhum fora de ordem; de 54 comandos presentes nas duas DLLs, 17 pareados, todos certos. O erro do pareamento é faltar, não trocar.

Todo comando das seções acima aceita `--server` (ou `SOURCE_MODULE=server` no ambiente); `analyze.ps1` e `export.ps1` aceitam `-Module server`. Sem isso vale o cliente.
```powershell
py -3.13 scripts/reverse/client_source/compare.py --server CWeaponHookshot
```
- **Regenerar**: `pipeline.py --server` roda a sequência toda (`--from <passo>` continua de onde parou). Um passo por vez, com prioridade baixa; os pesados esperam acabar qualquer `cargo`, `rustc` ou `docker build`.
- **Nomes do NA**: uma classe do servidor devolve o próprio nome num método virtual. Isso deu nome verdadeiro a 1.268 classes, inclusive às que só existem no NA (`CWeaponLinkrope`, `CNPC_Habitant`).
- **Quem usa o quê** (`refs.py`): funções que citam um texto ou endereço; `--missing`, o que uma função chama e não tem par; `--class`, bases, tabelas e métodos próprios com o slot correspondente na outra DLL; `--fields`, campos, chaves do mapa, entradas, saídas e tabela de rede.
```powershell
py -3.13 scripts/reverse/client_source/refs.py na CWeaponLinkrope --class --server
```
- **C++ no 1.69**: `server-native/src` com `server169.h` (`SERVER`, `SERVER_DATA`, mais `REPLACE` e `ORIGINAL`). `SLOT(endereço, …)` troca um **ponteiro** guardado na DLL: método de uma tabela virtual, função de retorno ou entrada da tabela de construtores globais (5.996 entradas em `0x40a372e8`), que é por onde uma entidade, um comando ou uma tabela de rede novos se registram. Exemplo que roda: `server-native/tests/registration.cpp`.
```powershell
py -3.13 scripts/reverse/client_source/native.py --server --in .cache/play-client/bin/server.dll --out .cache/server-source/server-native.dll
```
`server-native/src` tem o gancho e a plataforma `func_move_shuttle` (HK1, HK2). O mapa do que falta para o gancho, a Abominação e a transformação está em `docs/future/na-content/06-mapa-server-dll.md`.

## `engine.dll` e as outras DLLs (24/12/2026)
Mesmas ferramentas e mesmo formato. Todo comando aceita `--module <nome>` (`--server` é o atalho de `--module server`; no ambiente, `SOURCE_MODULE=<nome>`), e cada DLL tem a sua pasta `.cache/<nome>-source` e o seu projeto do Ghidra. A lista está em `MODULES` (`toolchain.py`): outra DLL de `bin/` pede só uma linha lá, com a base dela no 1.69, e depois `pipeline.py --module <nome>`.

| `--module` | NA (x64) | 1.69 (x86) | Refeita a partir do fonte | Funções NA / 1.69 (falhas) | Pares | Por que está aqui |
|---|---|---|---|---|---|---|
| `engine` | `14c707bc60ab7ef2` | `a3add9742f7fa03c`, base `0x42000000` | **idênticas** | 83.320 (1) / 96.533 (2) | 11.510 | já leva três patches nossos (`client-dll-patches.md`) |
| `stdshader_dx9` | `753ed08939b7edbc` | `d3c49a2e315f7be2`, base `0x10000000` | **idênticas** | 7.711 (0) / 8.458 (0) | 559 | `heroes_pbs`, `Heroes_PBS_Texture_Transition` e `HeroesColorGrading` do NA não existem no 1.69 |
| `datacache` | `3117aebd5862c6fd` | `ccbc68af256431ce`, base `0x10000000` | **idênticas** | 1.502 (0) / 1.433 (0) | 223 | é onde o NA separa o `.mdl` v44 do v45 |
| `studiorender` | `dfe73404918dc8a3` | `92207c153232390b`, base `0x2c000000` | **idênticas** | 6.079 (0) / 3.195 (0) | 260 | desenha os modelos; **nenhuma mudança necessária foi achada** até agora |

```powershell
py -3.13 scripts/reverse/client_source/compare.py --module engine 421ebf10
```
Esse exemplo é o tamanho da memória de mapa: `0x3000000` no 1.69 e `0x8000000` no NA, o mesmo valor do `patch_engine_hunk_size.py`.

- **Confiança nos pares da `engine.dll`**: 1.801 com pontuação ≥ 2, 3.225 de 1 a 2 e 6.484 abaixo de 1 (pista). De 57 comandos de console presentes nas duas, 19 pareados, todos certos. Nas tabelas virtuais, 22 de 30.858 slots pareados fora de ordem. Nas DLLs pequenas a maior parte das funções não tem par: procure pelo texto com `refs.py`.
- **C++ na `engine.dll` 1.69**: `engine-native/` com `engine169.h` (`ENGINE`, `ENGINE_DATA`, mais `REPLACE`, `ORIGINAL` e `SLOT`). Exemplo que roda na original e na do laboratório: `engine-native/tests/buffer.cpp`. `engine-native/src/dyeable_parts.cpp` (25/12/2026) é o primeiro nosso: uma só lista de `DyeableParts` para todos os itens. A DLL entra no `patch_native.py` como as outras duas da camada do nível 95, depois dos três patches de bytes; essa fonte e a `market_items.cpp` da `client.dll` vão também para a camada 3 (`CLASS_SOURCES`). O teste (`engine-native/tests/items.cpp`, `ItemsTest` com `SOURCE_MODULE=engine`) carrega a `engine.dll` de verdade, lê o `heroes.db3` inteiro e exige o mesmo resumo de todos os itens na original e na nossa.
- **C++ nas demais**: `native.py --module <nome>` lê `<nome>-native/`. `stdshader_dx9-native/` (`stdshader169.h`: `STDSHADER`, `STDSHADER_DATA`, tabelas do motor no `namespace shader`) e `datacache-native/` (`datacache169.h`: `DATACACHE`) entram na cópia e na receita por `patch_native.py`.
- **`heroes_pbs`** (CS4, 24/12/2026; 2.747 materiais do NA): `Heroes_PBS`, `Heroes_PBS_Texture_Transition` e as versões `_DX9` das duas em `stdshader_dx9-native/src/heroes_pbs.cpp`. Desenham com os programas compilados do próprio NA (`shaders/fxc/heroes_pbs_vs30`, `heroes_pbs_ps30` e `pbs_tex_transition_ps30.vcs`): o formato do arquivo, os registradores e as combinações de luz são os do 1.69. O teste monta 3.000 materiais sorteados por classe e exige que a DLL do NA e a nossa façam as mesmas chamadas ao motor. As interfaces do motor têm posições diferentes nas duas (`stdshader169.h`). `HeroesColorGrading` continua sem versão no 1.69.
- **`.mdl` v45** (CS4): a v45 só acrescenta o nome longo do modelo depois do cabeçalho, e o 1.69 não confere a versão. O nome serve para achar o `.vvd` e o `.vtx` (`0x1000b0f0`); com 68 caracteres ou mais, o nome cortado do cabeçalho não os acha. `datacache-native/src/model_name.cpp` usa o nome longo. O preparador continua convertendo para a v44 quando o nome cabe em 63 caracteres (`mdl_v45_to_v44.for_169`).
- **`.vvd` v5** (CS4; 267 arquivos do NA, medidos em 24/12): é a v4 com um segundo par de coordenadas de textura por vértice no fim. O 1.69 recusava o arquivo e o modelo ficava sem malha. `vertex_file.cpp` o lê como v4; o segundo par é ignorado.

## Regenerar do zero (cerca de 1 h; sempre um trabalho pesado por vez)
Ordem, em `scripts/reverse/client_source/`, para cada DLL (`na`, `v169`):
1. `analyze.ps1 -Name <dll> -Dll <caminho>`: análise completa no Ghidra (8 a 15 min, até 8 GB). O projeto fica em `..\Tools\ghidra-work\client-source`.
2. `export.ps1 -Script ExportMap.java`; `gaps.py <dll>`; `export.ps1 -Script CreateMissed.java` (funções que ninguém referencia); `ExportMap.java` de novo; `ExportPseudoC.java` (retomável).
3. `xref.py <dll>` nas duas; `names.py v169`; `match.py`; `names.py na`.
4. `gen_asm.py <dll>`, `link.py <dll> --verify`, `split_c.py <dll>` nas duas; `compare.py --report`.

Testes: `py -3.13 -m unittest discover -s scripts/reverse/client_source`. Com `SOURCE_MODULE=server` no ambiente, os mesmos testes valem para o `server.dll`. Os de C++ carregam as DLLs num processo de 32 bits sem executar a inicialização delas e comparam o resultado das funções.
`CallbackTest` (nos cinco módulos com C++ nosso) cobre o que o `native.py` não vê: carrega a DLL de verdade, acha todo lugar que guarda o endereço de uma função nossa (slot de tabela virtual copiada, função entregue a outra do 1.69, listas) e exige que ela tire da pilha o mesmo que a do 1.69 no mesmo lugar, e que a cópia da tabela não seja menor que a original; função sem par conhecido reprova até ganhar uma linha em `Callbacks.LIKE`.
