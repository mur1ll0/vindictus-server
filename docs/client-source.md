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
2. Escreva `client-native/src/<assunto>.cpp` com `client169.h`: `REPLACE` (o corpo novo), `ORIGINAL` (o corpo antigo, ainda chamável), `CLIENT` (outra função do cliente), `CLIENT_DATA` (variável). Exemplo que roda: `client-native/tests/envelope.cpp`.
3. Ligue sobre a DLL original ou sobre uma já modificada pelos *scripts* de `scripts/client`:
```powershell
py -3.13 scripts/reverse/client_source/native.py --in .cache/play-client/bin/client.dll --out .cache/client-source/client-native.dll
```
A ferramenta cria a seção `.hsrc` e troca a entrada da função por um salto. Ela recusa: função que outro patch já mudou, convenção de chamada que quebraria a pilha, símbolo indefinido, construtor global, exceção ou TLS no C++.

`client-native/src` tem a âncora do gancho (HK1); a cópia de laboratório ainda não mudou. A cadeia de `docs/client-dll-patches.md` continua valendo; o `native.py` entra **depois** dela.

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
`server-native/src` tem a âncora do gancho e a plataforma `func_move_shuttle` (HK1); a cópia de laboratório ainda não mudou. O mapa do que falta para o gancho, a Abominação e a transformação está em `docs/future/na-content/06-mapa-server-dll.md`.

## Regenerar do zero (cerca de 1 h; sempre um trabalho pesado por vez)
Ordem, em `scripts/reverse/client_source/`, para cada DLL (`na`, `v169`):
1. `analyze.ps1 -Name <dll> -Dll <caminho>`: análise completa no Ghidra (8 a 15 min, até 8 GB). O projeto fica em `..\Tools\ghidra-work\client-source`.
2. `export.ps1 -Script ExportMap.java`; `gaps.py <dll>`; `export.ps1 -Script CreateMissed.java` (funções que ninguém referencia); `ExportMap.java` de novo; `ExportPseudoC.java` (retomável).
3. `xref.py <dll>` nas duas; `names.py v169`; `match.py`; `names.py na`.
4. `gen_asm.py <dll>`, `link.py <dll> --verify`, `split_c.py <dll>` nas duas; `compare.py --report`.

Testes: `py -3.13 -m unittest discover -s scripts/reverse/client_source`. Com `SOURCE_MODULE=server` no ambiente, os mesmos testes valem para o `server.dll`. Os de C++ carregam as DLLs num processo de 32 bits sem executar a inicialização delas e comparam o resultado das funções.
