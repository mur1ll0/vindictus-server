# Estudo: aumentar o limite de rastros de arma do `client.dll` 1.69

Data: 22/12/2026. **Depois do estudo, no mesmo dia, o desenho (a) com 18 posições foi aplicado** (`scripts/client/patch_trail_slots.py`): o operador jogou a raid do Dullahan com a espada original e aprovou. O texto abaixo é o da análise, feita antes, sem alterar arquivos nem testar no jogo.

**Como ler:** **[L]** = lido no código, com o endereço. **[I]** = inferido, sem prova direta. A marca no início de uma seção ou antes de uma tabela vale para tudo ali que não tenha marca própria. **Nenhum byte novo foi executado**: foram montados e desmontados em memória. As tabelas de endereços e bytes foram geradas por programa a partir da DLL, não digitadas.

**Binários lidos:** `client.dll` do laboratório (`2bf43576…`, base `0x38000000`), o original 1.69 (`b284ba719047556b`) e o `client.dll` de 64 bits do NA (`.cache/bin_x64`, base `0x180000000`). Listagens em `.cache/verification/trail-slots/`; os *scripts* de leitura estão em `tools/`, na mesma pasta.

## Resumo

- **Dá para aumentar, e sem seção nova.** O desenho (a) move as duas listas para o fim do objeto e só troca números dentro de instruções que já existem. Os bytes estão todos listados na seção 5.
- **O alvo é 18, não 24.** O cliente NA também usa lista fixa, com 18 posições, e a mesma conta. Com 18, nenhum *script* de arma do NA passa do limite **[L]**.
- **Tamanho do desenho (a):** 92 alterações obrigatórias (43 instruções, o bloco do construtor, a trava e 47 tamanhos de alocação) e mais 46 de coerência (tamanho informado no registro das classes).
- **Existe uma correção bem menor para o fechamento do cliente:** a trava (c), um trecho contínuo de 54 bytes numa única função. Evita a queda, mas os rastros que não cabem ficam errados ou somem.
- **Recomendação:** (a) com 18 posições e a trava embutida, primeiro só na cópia de laboratório. Se a prioridade for só impedir a queda já, (c) sozinha.
- **Risco aberto hoje:** `hammer_ogre3_deathfreeze_guardian` já está no laboratório (*script* e modelo) com o mesmo formato que derrubou o cliente na espada do Dullahan. Ver 6.5.

## O que este estudo corrige

| Suposição anterior | O que o código mostra |
|---|---|
| O NA precisa de até 24 posições | O NA tem 18 (`0x12`) e corta os pontos quando `rastros × pontos > 18`: `0x1802eee6e` **[L]** |
| As adagas fantasmas (4 × 6) funcionam porque o modelo tem poucos pontos | `C_WeaponPhantomDagger` não usa a lista de 12. Tem criação própria (`0x3882a480`), que guarda os rastros num vetor dinâmico em `+0xe74` **[L]**. O comentário no topo de `trail_slots.py` está errado nesse ponto |
| `0x38828180` é a virtual `0x408` | A virtual é `0x388288a0`: recria o verificador de ataque (`+0xe4c`) e salta para `0x38828180` **[L]** |
| 32 armas do `weapon_meleebase.txt` do NA estouram | 32 têm `rastros × faixa > 12`, mas 31 chegam de fato ao índice 12 ou mais. A outra só divide posições (cálculo sobre o *script*) |
| Um ajuste com código novo pode ganhar uma seção | Não cabe mais nenhum cabeçalho de seção no `client.dll` do laboratório: a tabela termina em `0x3f0` e os dados começam em `0x400` **[L]** |

As contas sobre *scripts* aplicam as regras do analisador do cliente, lidas em `0x388105fc` **[L]**, aos arquivos de cada conjunto.

## 1. Estado dos rastros no objeto

Tudo fica em `C_WeaponMeleeBase`, que deriva de `C_WeaponHeroesBase` → `C_BaseCombatWeapon` → `C_BaseAnimating` → `C_BaseEntity` (informação de tipos da DLL) **[L]**. `C_WeaponHeroesBase` tem `0xdd0` bytes; os campos abaixo são os que `C_WeaponMeleeBase` acrescenta, até `0xe50`.

| Campo | Tipo | Significado | Prova |
|---|---|---|---|
| `+0xdd0` | float | instante da última atualização do verificador de ataque; começa em −1 | `0x38827e18`, `0x38827e4d` |
| `+0xdd4` … `+0xe00` | 12 identificadores | **lista 1**: um rastro (`C_PlaneTrail`) por par ponto e rastro | `0x38827fd6`, `0x38828069` |
| `+0xe04` | int | menor ponto de ataque do *script* | `0x3882824d` (endereço passado a `0x3880de40`) |
| `+0xe08` | int | pontos por rastro, já cortado para caber em 12 | `0x3882826f`, `0x3882829f` |
| `+0xe0c` | byte | flag do golpe, sem relação com rastros: liga no impacto e zera no início e no fim do ataque | `0x38827a20`, `0x38826be5`, `0x38826c20` |
| `+0xe10` … `+0xe3c` | 12 identificadores | **lista 2**: as cópias do rastro "remanescente" | `0x388280ed` |
| `+0xe40` | int | qual rastro é o remanescente (`remain_trail_index`); −1 = nenhum | `0x388282c7` |
| `+0xe44` | int | cópias por ponto (`remain_count`) | `0x388282d8` |
| `+0xe48` | byte | 1 quando a lista 2 está em uso; os laços só percorrem a lista 2 com ele ligado | `0x388282de`, `0x388281dd` |
| `+0xe4c` | ponteiro | verificador de ataque do modelo (0x70 bytes): pontos em `+0x3c`, contagem em `+0x48`, 0xc4 bytes por ponto | `0x388288cf`, `0x38828026` |

**Índices [L]:**
- Lista 1: `pontos × rastro − menor + ponto` (`0x38827fc3`–`0x38827fd4`).
- Lista 2: `remain_count × ponto + cópia` (`0x388280e5`, `0x38828162`).

A lista 1 é gravada **sem checar limite**. A lista 2 é checada (`0x38828104`). Só a lista 1 pode estourar.

**Por que o cliente fechou:** a conta é **[L]**; que ela explica a queda do Dullahan é **[I]**, apoiado no endereço da queda (`0x38827fd6`) e nos 6 pontos do modelo. Com 3 rastros × 6 pontos, os pontos caem para 12 ÷ 3 = 4. O terceiro rastro, no ponto 4, vai para o índice 12, que é o próprio `+0xe04`. No ponto 5 a conta usa esse valor estragado e lê fora da memória, em `0x38827fd6`.

**Pontos de ataque do modelo [L]:** o cliente conta os pares de anexos `ATTACK_POINT_START_nn` e `ATTACK_POINT_END_nn` do `.mdl` (`0x388d3730`). A queda exige um modelo com pontos suficientes. A espada do Dullahan tem 6.

### O que vem depois, em cada classe derivada

**[L]** (construtores, tabelas de rede e fábricas). O primeiro campo próprio fica logo em `+0xe50`, encostado no ponteiro `+0xe4c`. Por isso as listas não podem crescer no lugar: empurrariam os campos de todas as derivadas, inclusive campos de rede com deslocamento fixo.

| Classe | Tamanho | Campos próprios a partir de `+0xe50` |
|---|---|---|
| `C_WeaponMeleeBase`, `C_WeaponMixedBase`, `C_WeaponSword` e as 13 derivadas de `Sword` com `0xe50` bytes | `0xe50` | nenhum |
| `C_WeaponBattleGlaive` | `0xe58` | `+0xe50` escala (float), `+0xe54` flag (`0x38811a1d`, `0x38811a3e`) |
| `C_WeaponCarry` | `0xe80` | `+0xe50 m_targetEntity`, `+0xe54 m_isAttached`, `+0xe58 m_carryType` (campos de rede) |
| `C_WeaponBow` | `0xe90` | `+0xe50 m_currentBowType` (campo de rede) |
| `C_WeaponCrossGun` | `0xe98` | `+0xe50` flag, `+0xe54` e `+0xe58` floats |
| `C_WeaponPhantomDagger` | `0xea0` | `+0xe74` vetor dinâmico de rastros, `+0xe80` contagem |
| `C_WeaponLift` | `0xee8` | `+0xe50 m_targetEntity`, `+0xe54 m_isAttached`, `+0xe58 m_liftObjMass`… |
| `C_WeaponBladeBase`, `C_WeaponDualBlade` | `0xf08` | `+0xe50 m_isDualType`, `+0xe58 m_hChainL`, `+0xe80 m_length`; vetor dinâmico de rastros em `+0xee0`, contagem em `+0xeec` |

## 2. Todos os pontos que leem ou gravam os campos

**[L]**, com o endereço em cada linha. São 97 linhas em 22 funções; 44 dependem do 12. **Nenhum acesso direto fica fora de `C_WeaponMeleeBase`**, a não ser uma função morta do `BattleGlaive`. As outras classes chegam às listas chamando essas funções.

"Código morto" = nenhuma chamada direta e nenhum ponteiro para a função na DLL. Mesmo assim esses pontos entram no ajuste.

### Papel de cada caminho

**[L]** para as chamadas e os endereços.

| Situação | Caminho |
|---|---|
| Criação da entidade | `0x38826820` (só no primeiro aviso de dados) → virtual `0x408` = `0x388288a0` → `0x38828180` |
| Troca de modelo | `0x38826760` (virtual `0x74`) → virtual `0x408`: apaga e recria tudo. O papel do nome é **[I]**; as chamadas são **[L]** |
| `AE_WEAPON_ENABLE_TRAIL_POINT` (evento `0x33`) | `0x3881f820` → `0x3881f912` lê `ponto rastro cópia` → virtual `0x6a4` = `0x38827570` → `0x38826eb0` ou `0x38826f20` |
| `AE_WEAPON_DISABLE_TRAIL_POINT` (evento `0x34`) | `0x3881f964` → virtual `0x6a8` = `0x388275e0` → as mesmas duas |
| `AE_WEAPON_SCALE_TRAIL_POINT` (evento `0x35`) | `0x3881f9b6` → virtual `0x6ac` = `0x38826cc0` |
| Por quadro | virtual `0x4cc` = `0x38827e10`; com tempo de efeito ativo, também `0x38827250` |
| Destruição | `0x38827420`, chamada pelos destrutores de todas as classes da família |

- O terceiro número do evento é a cópia da lista 2. Sem ele vale −1 e o evento age na lista 1 (`0x388275bb`).
- `BattleGlaive` trata os eventos `0x33` e `0x34` em `0x388118d0`, chama as mesmas virtuais e **depois repassa o evento ao tratador comum** **[L]**.
- Ligar e desligar checam o limite (`cmp eax, 0xb` + `ja`, sem sinal). Um evento para um rastro que não cabe é ignorado, sem queda.
- O evento de escala **não** checa a lista 1 (`0x38826d2a`), mas só lê. O valor passa pela checagem de número de série da entidade e por uma conversão para `C_PlaneTrail`.

### Tabela por função

**`0x38811cb0`, escala dos rastros (código morto)**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38811d10` | `lea esi, [ebx + 0xdd4]` | lista 1 | endereço | sim: posição da lista |
| `0x38811d16` | `mov edi, 0xc` | contador | laço | sim: 12 voltas |

**`0x38826900`, cálculo do índice (código morto)**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826900` | `mov eax, [ecx + 0xe08]` | pontos por rastro | leitura | indireto: valor limitado por 12 |
| `0x3882690b` | `sub eax, [ecx + 0xe04]` | menor ponto | leitura | não |

**`0x38826920`, zera a lista 2 (código morto)**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826923` | `mov [ecx + 0xe40], eax` | rastro remanescente | gravação | não |
| `0x38826929` | `mov [ecx + 0xe44], eax` | quantidade remanescente | gravação | não |
| `0x3882692f` | `mov [ecx + 0xe48], 0` | flag da lista 2 | gravação | não |

**`0x38826940`, lê a flag (código morto)**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826940` | `mov al, [ecx + 0xe48]` | flag da lista 2 | leitura | não |

**`0x38826a10`, construtor de C_WeaponMeleeBase**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826a3c` | `24 × mov [esi + campo], eax (até 0x38826ac6)` | listas 1 e 2 | gravação de −1 | sim: 24 gravações avulsas |
| `0x38826acc` | `fstp [esi + 0xdd0]` | instante | gravação | não |
| `0x38826ad4` | `mov [esi + 0xe40], eax` | rastro remanescente | gravação | não |
| `0x38826ada` | `mov [esi + 0xe44], eax` | quantidade remanescente | gravação | não |
| `0x38826ae6` | `mov [esi + 0xe0c], cl` | flag de impacto | gravação | não |
| `0x38826aec` | `mov [esi + 0xe48], cl` | flag da lista 2 | gravação | não |

**`0x38826b80`, virtual 0x690, início do ataque**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826be5` | `mov [esi + 0xe0c], 0` | flag de impacto | gravação | não |

**`0x38826bf0`, virtual 0x694, fim do ataque**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826c20` | `mov [esi + 0xe0c], 0` | flag de impacto | gravação | não |

**`0x38826cc0`, virtual 0x6ac, evento de escala**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826d11` | `cmp [esi + 0xe40], edi` | rastro remanescente | leitura | não |
| `0x38826d19` | `mov eax, [esi + 0xe08]` | pontos por rastro | leitura | indireto: valor limitado por 12 |
| `0x38826d22` | `sub eax, [esi + 0xe04]` | menor ponto | leitura | não |
| `0x38826d2a` | `lea ecx, [esi + eax*4 + 0xdd4]` | lista 1 | endereço | sim: posição da lista |
| `0x38826d3c` | `mov eax, [esi + 0xe44]` | quantidade remanescente | leitura | não |
| `0x38826d47` | `cmp eax, 0xc` | limite | comparação | sim: 12 |
| `0x38826d4c` | `lea ecx, [esi + eax*4 + 0xe10]` | lista 2 | endereço | sim: posição da lista |

**`0x38826eb0`, liga/desliga na lista 1**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826eda` | `mov eax, [esi + 0xe08]` | pontos por rastro | leitura | indireto: valor limitado por 12 |
| `0x38826ee5` | `sub eax, [esi + 0xe04]` | menor ponto | leitura | não |
| `0x38826eed` | `cmp eax, 0xb` | limite | comparação | sim: último índice 11 |
| `0x38826ef2` | `lea ecx, [esi + eax*4 + 0xdd4]` | lista 1 | endereço | sim: posição da lista |

**`0x38826f20`, liga/desliga na lista 2**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826f53` | `mov eax, [esi + 0xe44]` | quantidade remanescente | leitura | não |
| `0x38826f5e` | `cmp eax, 0xb` | limite | comparação | sim: último índice 11 |
| `0x38826f63` | `lea ecx, [esi + eax*4 + 0xe10]` | lista 2 | endereço | sim: posição da lista |

**`0x38826fb0`, apaga um rastro (código morto)**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38826fda` | `mov eax, [esi + 0xe08]` | pontos por rastro | leitura | indireto: valor limitado por 12 |
| `0x38826fe5` | `sub eax, [esi + 0xe04]` | menor ponto | leitura | não |
| `0x38826fed` | `cmp eax, 0xb` | limite | comparação | sim: último índice 11 |
| `0x38826ff2` | `lea ecx, [esi + eax*4 + 0xdd4]` | lista 1 | endereço | sim: posição da lista |

**`0x38827010`, índice → ponto e rastro (código morto)**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38827030` | `idiv [esi + 0xe08]` | pontos por rastro | leitura | indireto: valor limitado por 12 |
| `0x3882703a` | `add edx, [esi + 0xe04]` | menor ponto | leitura | não |
| `0x38827045` | `idiv [esi + 0xe08]` | pontos por rastro | leitura | indireto: valor limitado por 12 |

**`0x38827060`, cor de todos os rastros**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x3882706a` | `lea esi, [ebp + 0xe10]` | lista 2 | endereço | sim: posição da lista |
| `0x38827070` | `mov ebx, 0xc` | contador | laço | sim: 12 voltas |
| `0x38827075` | `mov ecx, [esi - 0x3c]` | lista 1 (a partir da 2) | leitura | sim: distância 12 × 4 = 0x3c |
| `0x388270b1` | `cmp [ebp + 0xe48], 0` | flag da lista 2 | leitura | não |

**`0x38827110`, apaga todos de imediato**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38827115` | `lea esi, [ebx + 0xe10]` | lista 2 | endereço | sim: posição da lista |
| `0x3882711b` | `mov edi, 0xc` | contador | laço | sim: 12 voltas |
| `0x38827120` | `mov ecx, [esi - 0x3c]` | lista 1 (a partir da 2) | leitura | sim: distância 12 × 4 = 0x3c |
| `0x3882715b` | `cmp [ebx + 0xe48], 0` | flag da lista 2 | leitura | não |

**`0x388271b0`, desliga todos com esmaecimento**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x388271b5` | `lea esi, [ebx + 0xe10]` | lista 2 | endereço | sim: posição da lista |
| `0x388271bb` | `mov edi, 0xc` | contador | laço | sim: 12 voltas |
| `0x388271c0` | `mov ecx, [esi - 0x3c]` | lista 1 (a partir da 2) | leitura | sim: distância 12 × 4 = 0x3c |
| `0x388271fb` | `cmp [ebx + 0xe48], 0` | flag da lista 2 | leitura | não |

**`0x38827250`, tempo de efeito em todos**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38827255` | `lea esi, [ebx + 0xdd4]` | lista 1 | endereço | sim: posição da lista |
| `0x3882725b` | `mov edi, 0xc` | contador | laço | sim: 12 voltas |
| `0x388272bc` | `cmp [ebx + 0xe48], 0` | flag da lista 2 | leitura | não |
| `0x388272c5` | `lea esi, [ebx + 0xe10]` | lista 2 | endereço | sim: posição da lista |
| `0x388272cb` | `mov edi, 0xc` | contador | laço | sim: 12 voltas |

**`0x38827420`, destrutor de C_WeaponMeleeBase**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x3882745c` | `lea esi, [edi + 0xdd4]` | lista 1 | endereço | sim: posição da lista |
| `0x38827462` | `mov ebp, 0xc` | contador | laço | sim: 12 voltas |
| `0x388274ac` | `cmp [edi + 0xe48], 0` | flag da lista 2 | leitura | não |
| `0x388274b5` | `lea esi, [edi + 0xe10]` | lista 2 | endereço | sim: posição da lista |
| `0x388274bb` | `mov ebp, 0xc` | contador | laço | sim: 12 voltas |
| `0x3882750b` | `mov [edi + 0xe40], 0xffffffff` | rastro remanescente | gravação | não |
| `0x38827515` | `mov [edi + 0xe44], 0xffffffff` | quantidade remanescente | gravação | não |
| `0x3882751f` | `mov [edi + 0xe48], 0` | flag da lista 2 | gravação | não |
| `0x38827528` | `mov [edi + 0xe04], eax` | menor ponto | gravação | não |
| `0x3882752e` | `mov [edi + 0xe08], eax` | pontos por rastro | gravação | indireto: valor limitado por 12 |

**`0x388276a0`, virtual 0x6f4, impacto do golpe**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x388278f3` | `cmp [ecx + 0xe0c], 0` | flag de impacto | leitura | não |
| `0x38827a20` | `mov [ecx + 0xe0c], 1` | flag de impacto | gravação | não |

**`0x38827e10`, virtual 0x4cc, atualização por quadro**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38827e18` | `fld [ebx + 0xdd0]` | instante | leitura | não |
| `0x38827e4d` | `fstp [ebx + 0xdd0]` | instante | gravação | não |
| `0x38827e55` | `lea esi, [ebx + 0xdd4]` | lista 1 | endereço | sim: posição da lista |
| `0x38827e5b` | `mov edi, 0xc` | contador | laço | sim: 12 voltas |
| `0x38827e9c` | `cmp [ebx + 0xe48], 0` | flag da lista 2 | leitura | não |
| `0x38827ea5` | `lea esi, [ebx + 0xe10]` | lista 2 | endereço | sim: posição da lista |
| `0x38827eab` | `mov edi, 0xc` | contador | laço | sim: 12 voltas |

**`0x38827f90`, cria um rastro na lista 1**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38827fc3` | `mov esi, [edi + 0xe08]` | pontos por rastro | leitura | indireto: valor limitado por 12 |
| `0x38827fce` | `sub esi, [edi + 0xe04]` | menor ponto | leitura | não |
| `0x38827fd6` | `mov eax, [edi + esi*4 + 0xdd4]` | lista 1 | leitura | sim: posição da lista |
| `0x38828069` | `mov [edi + esi*4 + 0xdd4], ecx` | lista 1 | gravação | sim: posição da lista |
| `0x38828076` | `mov [edi + esi*4 + 0xdd4], 0xffffffff` | lista 1 | gravação | sim: posição da lista |

**`0x38828090`, cria rastros na lista 2**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x388280ed` | `lea ebx, [edi + eax*4 + 0xe10]` | lista 2 | endereço | sim: posição da lista |
| `0x38828104` | `cmp [esp + 0x10], 0xc` | limite | comparação | sim: 12 |

**`0x38828180`, cria todos os rastros**

| Endereço | Instrução | Campo | Acesso | Depende de 12? |
|---|---|---|---|---|
| `0x38828189` | `lea esi, [edi + 0xdd4]` | lista 1 | endereço | sim: posição da lista |
| `0x3882818f` | `mov ebx, 0xc` | contador | laço | sim: 12 voltas |
| `0x388281dd` | `cmp [edi + 0xe48], bl` | flag da lista 2 | leitura | não |
| `0x388281e5` | `lea esi, [edi + 0xe10]` | lista 2 | endereço | sim: posição da lista |
| `0x388281eb` | `mov ebx, 0xc` | contador | laço | sim: 12 voltas |
| `0x38828236` | `mov [edi + 0xe40], ebp` | rastro remanescente | gravação | não |
| `0x3882823c` | `mov [edi + 0xe44], ebp` | quantidade remanescente | gravação | não |
| `0x38828242` | `mov [edi + 0xe48], bl` | flag da lista 2 | gravação | não |
| `0x3882824d` | `lea esi, [edi + 0xe04]` | menor ponto | endereço | não |
| `0x3882826f` | `mov [edi + 0xe08], ecx` | pontos por rastro | gravação | indireto: valor limitado por 12 |
| `0x38828283` | `mov edx, [edi + 0xe08]` | pontos por rastro | leitura | indireto: valor limitado por 12 |
| `0x3882828e` | `cmp edx, 0xc` | limite | comparação | sim: 12 |
| `0x38828297` | `mov eax, 0xc` | divisão | cálculo | sim: 12 ÷ rastros |
| `0x3882829f` | `mov [edi + 0xe08], eax` | pontos por rastro | gravação | indireto: valor limitado por 12 |
| `0x388282c7` | `mov [edi + 0xe40], eax` | rastro remanescente | gravação | não |
| `0x388282d8` | `mov [edi + 0xe44], ecx` | quantidade remanescente | gravação | não |
| `0x388282de` | `mov [edi + 0xe48], 1` | flag da lista 2 | gravação | não |

### O ponteiro `+0xe4c`

São 59 acessos em 28 funções. Nenhum depende do 12 e nenhum muda nos desenhos (a) e (c), salvo os dois de `0x38827f90` que a trava reescreve.

| Função | Endereços |
|---|---|
| `0x38811cb0` | `38811cb3`, `38811cd0`, `38811cf8` |
| `0x388267d0` | `388267d0` |
| `0x388267e0` | `388267e0`, `388267e9` |
| `0x38826950` | `38826950` |
| `0x38826960` | `38826960`, `38826969` |
| `0x38826a10` | `38826ae0` |
| `0x38826b80` | `38826bb6` |
| `0x38826bf0` | `38826bf6` |
| `0x38826c30` | `38826c3c`, `38826c45`, `38826c77`, `38826ca3` |
| `0x38826cc0` | `38826cd0`, `38826cd9` |
| `0x38826eb0` | `38826ebc`, `38826ec5` |
| `0x38826f20` | `38826f2c`, `38826f35` |
| `0x38826fb0` | `38826fbc`, `38826fc5` |
| `0x38827010` | `38827013`, `3882701c` |
| `0x38827340` | `38827346`, `3882734f` |
| `0x38827420` | `38827425`, `38827452` |
| `0x38827570` | `3882757c`, `38827585` |
| `0x388275e0` | `388275ec`, `388275f5` |
| `0x38827df0` | `38827df0` |
| `0x38827e10` | `38827e2a`, `38827e38` |
| `0x38827f20` | `38827f28`, `38827f36` |
| `0x38827f70` | `38827f70` |
| `0x38827f90` | `38827fa0`, `38827fa9`, `38828020` |
| `0x38828090` | `388280a3`, `388280ac`, `3882810b` |
| `0x38828180` | `38828399` |
| `0x38828730` | `38828761`, `38828769`, `388287b3`, `3882880d` |
| `0x388288a0` | `388288a3`, `388288cf`, `388288e2`, `388288f5` |
| `0x3882a480` | `3882a487`, `3882a4b5`, `3882a4c8`, `3882a5de` |

### Como os falsos positivos foram separados

A busca cobriu os deslocamentos `0xdc4` a `0xe4c` em **todo o código** da DLL, não só na faixa `0x38810000`–`0x38840000`. A janela começa antes de `0xdd4` porque funções de tabelas secundárias recebem o objeto deslocado em 4, 8 ou 12 bytes. Cada acerto foi classificado assim:

1. **Tabela virtual:** a função está na tabela de uma classe fora da família. Prova direta.
2. **Quem chama:** as funções que a chamam são de outra classe. Prova forte.
3. **Vizinhança:** está entre funções de outra classe, na mesma unidade de compilação. É **[I]**.

Alguns acertos estão em classes da própria família, mas em outros campos **[L]** (os dois do segundo item não entram na tabela abaixo):
- `0x38735770` (`C_WeaponBow`, objeto deslocado em 8): `+0xe48` ali é `+0xe50`, campo do arco.
- `0x38736070` (`C_WeaponCrossGun`, deslocado em 4) e `0x38811890` (`BattleGlaive`, deslocado em 8): `+0xe4c` é `+0xe50` e `+0xe54`.
- `0x3881f2d0` e `0x3881fef0`: usam `+0xdc8`, que é de `C_WeaponHeroesBase`.

<details><summary>Falsos positivos por classe (113 funções)</summary>

A coluna "classe" mostra a primeira classe encontrada; numa função herdada há outras.

| Classe | Critério | Funções |
|---|---|---|
| `CHeroesHudActionOnMonster` | quem chama | `38601840` |
| `CHeroesHudActionOnProp` | quem chama | `38818450`, `38818510` |
| `CTextWindow` | vizinhança (inferido) | `381bedd0` |
| `C_AI_BaseNPC` | quem chama | `381bed50` |
| `C_DualLinkBullet` | vizinhança (inferido) | `387372a0` |
| `C_DynamicPropCarryable` | tabela virtual | `3808a530` |
| `C_DynamicPropCarryable` | vizinhança (inferido) | `3808a450`, `3808a4b0` |
| `C_HeroesCastlet` | tabela virtual | `38721020`, `387211e0`, `387212b0`, `38721620` |
| `C_HeroesCastlet` | vizinhança (inferido) | `38720fd0`, `38720fe0`, `38721530` |
| `C_HeroesCollectibleItem` | vizinhança (inferido) | `385360e0` |
| `C_HeroesSecondaryWeapon` | quem chama | `387214b0` |
| `C_HeroesSecondaryWeapon` | tabela virtual | `38721580` |
| `C_HeroesShield` | quem chama | `38721170`, `38721460` |
| `C_HeroesShield` | tabela virtual | `38721810` |
| `C_ParticleFire` | tabela virtual | `3818a2a0` |
| `C_PropJeep` | tabela virtual | `380962c0`, `38096b80` |
| `C_PropJeep` | vizinhança (inferido) | `38096140`, `38096270`, `380964c0`, `38096aa0` |
| `C_RandomBox` | vizinhança (inferido) | `38068a60`, `38068af0` |
| `C_TreasureBox` | vizinhança (inferido) | `380687f0`, `38068880` |
| `C_WeaponBareHand` | tabela virtual | `3881f2d0` |
| `C_WeaponBow` | tabela virtual | `38735770` |
| `C_WeaponDualLinker` | quem chama | `3881fea0` |
| `C_WeaponDualLinker` | vizinhança (inferido) | `387371c0`, `38737230` |
| `C_WeaponFragThrower` | quem chama | `3882b560` |
| `C_WeaponFragThrower` | tabela virtual | `387377f0` |
| `C_WeaponFragThrower` | vizinhança (inferido) | `387376f0`, `3882b430`, `3882b440` |
| `C_WeaponGrappling` | quem chama | `3881c720`, `3881ca40`, `3881cd20` |
| `C_WeaponGrappling` | tabela virtual | `3881af20`, `3881afb0`, `3881b200`, `3881b5c0`, `3881b7a0`, `3881be90`, `3881c130`, `3881c7b0`, `3881c840`, `3881cb40`, `3881cc90`, `3881cee0` |
| `C_WeaponGrappling` | vizinhança (inferido) | `3881a5e0`, `3881a8c0`, `3881a930`, `3881b6e0`, `3881bfb0`, `3881c6a0`, `3881cb20` |
| `C_WeaponGuardGem` | tabela virtual | `3881d3f0`, `3881d570` |
| `C_WeaponGuardGem` | vizinhança (inferido) | `3881d500`, `3881d540`, `3881d5a0` |
| `C_WeaponHarpoon` | quem chama | `38820800`, `38821010`, `38821c30`, `38821d10` |
| `C_WeaponHarpoon` | tabela virtual | `388214a0`, `388214c0`, `38821550`, `38821790`, `38821800`, `38821ed0`, `38821fa0` |
| `C_WeaponHarpoon` | vizinhança (inferido) | `38820720`, `388207c0`, `38820880`, `38820890` |
| `C_WeaponHeroesBase` | vizinhança (inferido) | `3881fc50` |
| `C_WeaponHookshot` | quem chama | `388208f0`, `38820be0`, `38821320` |
| `C_WeaponHookshot` | tabela virtual | `388210a0`, `38821460`, `38821480`, `38821ca0`, `38821da0`, `38821f10`, `38822020` |
| `C_WeaponHookshot` | vizinhança (inferido) | `38821090`, `38821170`, `38821180`, `38821190`, `38821710`, `38821b40`, `38821bf0` |
| `C_WeaponJavelin` | quem chama | `3882b4b0` |
| `C_WeaponJavelin` | tabela virtual | `38822530`, `38822770` |
| `C_WeaponJavelin` | vizinhança (inferido) | `388224f0`, `38822650` |
| `C_WeaponPhantomDagger` | quem chama | `3881fef0` |
| `C_WeaponRangeBase` | tabela virtual | `3882b5c0` |
| `C_WeaponRangeBase` | vizinhança (inferido) | `3882b500` |
| `NetworkVar_m_actionStateSharedData@C_HeroesPlayer` | vizinhança (inferido) | `38701bc0` |
| `NetworkVar_m_pMetamorphosis@C_HeroesPlayer` | vizinhança (inferido) | `386f62f0` |

</details>

**Limite do método:** a busca acha deslocamentos escritos na instrução. Um acesso montado em tempo de execução escaparia. Não vi nenhum, e as três funções que alcançam a lista 1 a partir da 2 (`[esi − 0x3c]`) só apareceram porque o corpo inteiro foi lido.

## 3. Tamanho e alocação por classe

Todas são criadas pelo mesmo `operator new` (`0x380528b0`), que pede a memória e **zera o bloco com o tamanho pedido** **[L]**. A liberação (`0x38052990`) não usa tamanho **[L]**. Cada classe tem duas fábricas: a da rede e a do registro por nome.

| Classe | Tamanho | `push` do tamanho antes do `new` | `push` do tamanho no registro |
|---|---|---|---|
| `C_WeaponBareHand` | `0xe50` | `0x3882c9a1`, `0x3882d791` | `0x3882c9ef`, `0x38abec9c` |
| `C_WeaponBattleGlaive` | `0xe58` | `0x38811991`, `0x38811a01` | `0x38811a5f`, `0x38abcc8c` |
| `C_WeaponBladeBase` | `0xf08` | `0x38816c01`, `0x38816c40` | `0x38816c6f`, `0x38abcddc` |
| `C_WeaponBlaster` | `0xe50` | `0x3882cf51`, `0x3882dbf1` | `0x3882cf9f`, `0x38abf1dc` |
| `C_WeaponBow` | `0xe90` | `0x38735ae1`, `0x38735b20` | `0x38735b4f`, `0x38ab782c` |
| `C_WeaponCarry` | `0xe80` | `0x38817991`, `0x388179d0` | `0x388179ff`, `0x38abd17c` |
| `C_WeaponCrossGun` | `0xe98` | `0x38736bd1`, `0x38736c10` | `0x38736c3f`, `0x38ab797c` |
| `C_WeaponDualBlade` | `0xf08` | `0x38816ce1`, `0x38816d71` | `0x38816d2f`, `0x38abce9c` |
| `C_WeaponDualSpear` | `0xe50` | `0x3882cce1`, `0x3882da11` | `0x3882cd2f`, `0x38abef9c` |
| `C_WeaponDualSword` | `0xe50` | `0x3882cb41`, `0x3882d8d1` | `0x3882cb8f`, `0x38abee1c` |
| `C_WeaponGreatSword` | `0xe50` | `0x3882d0f1`, `0x3882dd31` | `0x3882d13f`, `0x38abf35c` |
| `C_WeaponHammer` | `0xe50` | `0x3882cc11`, `0x3882d971` | `0x3882cc5f`, `0x38abeedc` |
| `C_WeaponLift` | `0xee8` | `0x388259b1`, `0x388259f0` | `0x38825a1f`, `0x38abe22c` |
| `C_WeaponLongBlade` | `0xe50` | `0x3882d1c1`, `0x3882ddd1` | `0x3882d20f`, `0x38abf41c` |
| `C_WeaponLongBow` | `0xe50` | `0x3882d311`, `0x3882de71` | `0x3882d35f`, `0x38abf4dc` |
| `C_WeaponLongSword` | `0xe50` | `0x3882ca71`, `0x3882d831` | `0x3882cabf`, `0x38abed5c` |
| `C_WeaponMeleeBase` | `0xe50` | `0x38827391`, `0x388273d0` | `0x388273ff`, `0x38abe5ec` |
| `C_WeaponMixedBase` | `0xe50` | `0x38828b41`, `0x38828ba1` | `0x38828bef`, `0x38abe79c` |
| `C_WeaponPhantomDagger` | `0xea0` | `0x3882a3d1`, `0x3882a410` | `0x3882a43f`, `0x38abe8ec` |
| `C_WeaponPillar` | `0xe50` | `0x3882ce81`, `0x3882db51` | `0x3882cecf`, `0x38abf11c` |
| `C_WeaponScythe` | `0xe50` | `0x3882d021`, `0x3882dc91` | `0x3882d06f`, `0x38abf29c` |
| `C_WeaponShortBow` | `0xe50` | `0x3882d3e1`, `0x3882df11` | `0x3882d42f`, `0x38abf59c` |
| `C_WeaponStaff` | `0xe50` | `0x3882cdb1`, `0x3882dab1` | `0x3882cdff`, `0x38abf05c` |
| `C_WeaponSword` | `0xe50` | `0x3882c8e1` | não achado |

- **Completude [L]:** o construtor base `0x38826a10` é alcançado de 50 lugares, 49 por `call` e **1 por `jmp`** (`0x388273e3`): 31 em fábricas e 19 em construtores derivados. Quem procurar só `call` perde uma alocação. Todos terminam numa das 47 alocações acima ou em construtores que ninguém chama.
- **Cópia ou comparação em bloco [L]:** não achei. Os tamanhos da família só aparecem em alocação, registro e campos de rede próprios das derivadas; não há cópia de bloco com esses tamanhos divididos por 4.
- **Rede [L]:** nenhuma tabela de rede de `C_WeaponMeleeBase` aponta para `+0xdd4`–`+0xe48`.
- **Predição [L]:** o mapa de `C_WeaponMeleeBase` (`0x38cb2314`) tem uma única entrada, a que o compilador põe quando não há campos. As listas não são copiadas pela predição.
- **Tamanho no registro:** `CClassMap` guarda o valor. Não achei uso que influencie a alocação, mas não segui todos os leitores; que ele não importa é **[I]**.
- **`server.dll`:** contém as chaves `TrailData` e `attack_points`, mas não a classe `C_PlaneTrail`. As listas parecem existir só no cliente **[I]**.

## 4. O limite no cliente NA

Achado pelas mesmas chaves do *script*: o analisador está em torno de `0x1802b4089` e a criação em `0x1802eece0` **[L]**.

| Item | 1.69 | NA (64 bits) |
|---|---|---|
| Lista 1 | 12 em `+0xdd4` | **18** em `+0x3904` |
| Lista de rastros do tipo `line` | não existe | 18 em `+0x394c` |
| Menor ponto, pontos por rastro | `+0xe04`, `+0xe08` | `+0x3994`, `+0x3998` |
| Lista 2 | 12 em `+0xe10` | 18 em `+0x39a0` |
| Rastro remanescente, cópias, flag | `+0xe40`, `+0xe44`, `+0xe48` | `+0x39e8`, `+0x39ec`, `+0x39f0` |
| Verificador de ataque | `+0xe4c` | `+0x39f8` |
| Tamanho do objeto | `0xe50` | `0x3a00` |
| Corte | `12 / rastros` | `18 / rastros` (`0x1802eee6e`–`0x1802eee7b`) |
| Gravação na lista 1 | sem limite | **também sem limite** (`0x1802ee330`) |
| Pontos por rastro no *script* | até 10 | até 10 |

**[L]** para a tabela acima. O NA não resolveu a falta de checagem; só aumentou a lista. 3 × 6 = 18 cabe exatamente.

### Maior índice que cada *script* produz

Cálculo sobre o *script*, supondo que o modelo tem todos os pontos. "Divide" = dois pares ponto e rastro caem na mesma posição, e só o primeiro ganha rastro.

| Conjunto | Armas no `meleebase` | Passam com 12 | Passam com 18 | Dividem com 18 | Dividem com 24 | Dividem com 32 |
|---|---|---|---|---|---|---|
| 1.69 original | 156 | 0 | 0 | 0 | 0 | 0 |
| Laboratório | 182 | 2 | 0 | 1 | 0 | 0 |
| NA | 350 | 31 | **0** | 6 | 2 | 0 |

No 1.69 original, fora desse arquivo, só `dualblade` divide posições na lista de 12 e só `phantomdagger` passaria dela; as duas mostram os rastros por vetor próprio.

Nos outros arquivos do NA também não há nenhum estouro com 18. Com 12 estouram `draker` (2), `katamadhar` (1), `lance` (1), `orbis` (1), `teide` (5) e `phantomdagger` (5, sem efeito).

## 5. Desenhos

### (a) Listas no fim do objeto

Bytes atuais: **[L]**. O funcionamento depois da troca é **[I]** até ser jogado. As duas listas vão para `+0xf10` em **todas** as classes, logo depois da maior (`0xf08`), e toda alocação passa a pedir o mesmo tamanho. Como a posição é igual para todas, o código base continua com um número fixo em cada instrução.

| Valor | 12 (hoje) | **18 (recomendado)** | 24 | 32 |
|---|---|---|---|---|
| Lista 1 | `+0xdd4` | `+0xf10` | `+0xf10` | `+0xf10` |
| Lista 2 | `+0xe10` | `+0xf58` | `+0xf70` | `+0xf90` |
| Tamanho de todas as classes | `0xe50`–`0xf08` | `0xfa0` | `0xfd0` | `0x1010` |
| Distância entre as listas (`[esi − x]`) | `0x3c` | `0x48` | `0x60` | `0x80` |

32 é o teto deste desenho: a distância é um byte com sinal, e −0x80 é o menor valor possível. As listas para 24 e 32 estão em `design_a_24.txt` e `design_a_32.txt`.

**Por que 18:** é o comportamento do NA, inclusive nas armas que dividem posições. Com 24 ou 32 apareceriam rastros que o próprio NA não mostra. A folga vem da trava, não de posições a mais.

**Seção nova:** nenhuma. **Relocações:** nenhum dos bytes alterados pertence a uma relocação **[L]**. **Camadas:** os 138 trechos são idênticos no original 1.69 e no laboratório **[L]**, então o ajuste serve a qualquer versão.

#### a.1 Instruções (43)

| Endereço | Função | Bytes atuais | Bytes novos (18) | Instrução nova |
|---|---|---|---|---|
| `0x38811d10` | `0x38811cb0` | `8d b3 d4 0d 00 00` | `8d b3 10 0f 00 00` | `lea esi, [ebx + 0xf10]` |
| `0x38811d16` | `0x38811cb0` | `bf 0c 00 00 00` | `bf 12 00 00 00` | `mov edi, 0x12` |
| `0x38826d2a` | `0x38826cc0` | `8d 8c 86 d4 0d 00 00` | `8d 8c 86 10 0f 00 00` | `lea ecx, [esi + eax*4 + 0xf10]` |
| `0x38826d47` | `0x38826cc0` | `83 f8 0c` | `83 f8 12` | `cmp eax, 0x12` |
| `0x38826d4c` | `0x38826cc0` | `8d 8c 86 10 0e 00 00` | `8d 8c 86 58 0f 00 00` | `lea ecx, [esi + eax*4 + 0xf58]` |
| `0x38826eed` | `0x38826eb0` | `83 f8 0b` | `83 f8 11` | `cmp eax, 0x11` |
| `0x38826ef2` | `0x38826eb0` | `8d 8c 86 d4 0d 00 00` | `8d 8c 86 10 0f 00 00` | `lea ecx, [esi + eax*4 + 0xf10]` |
| `0x38826f5e` | `0x38826f20` | `83 f8 0b` | `83 f8 11` | `cmp eax, 0x11` |
| `0x38826f63` | `0x38826f20` | `8d 8c 86 10 0e 00 00` | `8d 8c 86 58 0f 00 00` | `lea ecx, [esi + eax*4 + 0xf58]` |
| `0x38826fed` | `0x38826fb0` | `83 f8 0b` | `83 f8 11` | `cmp eax, 0x11` |
| `0x38826ff2` | `0x38826fb0` | `8d 8c 86 d4 0d 00 00` | `8d 8c 86 10 0f 00 00` | `lea ecx, [esi + eax*4 + 0xf10]` |
| `0x3882706a` | `0x38827060` | `8d b5 10 0e 00 00` | `8d b5 58 0f 00 00` | `lea esi, [ebp + 0xf58]` |
| `0x38827070` | `0x38827060` | `bb 0c 00 00 00` | `bb 12 00 00 00` | `mov ebx, 0x12` |
| `0x38827075` | `0x38827060` | `8b 4e c4` | `8b 4e b8` | `mov ecx, [esi - 0x48]` |
| `0x38827115` | `0x38827110` | `8d b3 10 0e 00 00` | `8d b3 58 0f 00 00` | `lea esi, [ebx + 0xf58]` |
| `0x3882711b` | `0x38827110` | `bf 0c 00 00 00` | `bf 12 00 00 00` | `mov edi, 0x12` |
| `0x38827120` | `0x38827110` | `8b 4e c4` | `8b 4e b8` | `mov ecx, [esi - 0x48]` |
| `0x388271b5` | `0x388271b0` | `8d b3 10 0e 00 00` | `8d b3 58 0f 00 00` | `lea esi, [ebx + 0xf58]` |
| `0x388271bb` | `0x388271b0` | `bf 0c 00 00 00` | `bf 12 00 00 00` | `mov edi, 0x12` |
| `0x388271c0` | `0x388271b0` | `8b 4e c4` | `8b 4e b8` | `mov ecx, [esi - 0x48]` |
| `0x38827255` | `0x38827250` | `8d b3 d4 0d 00 00` | `8d b3 10 0f 00 00` | `lea esi, [ebx + 0xf10]` |
| `0x3882725b` | `0x38827250` | `bf 0c 00 00 00` | `bf 12 00 00 00` | `mov edi, 0x12` |
| `0x388272c5` | `0x38827250` | `8d b3 10 0e 00 00` | `8d b3 58 0f 00 00` | `lea esi, [ebx + 0xf58]` |
| `0x388272cb` | `0x38827250` | `bf 0c 00 00 00` | `bf 12 00 00 00` | `mov edi, 0x12` |
| `0x3882745c` | `0x38827420` | `8d b7 d4 0d 00 00` | `8d b7 10 0f 00 00` | `lea esi, [edi + 0xf10]` |
| `0x38827462` | `0x38827420` | `bd 0c 00 00 00` | `bd 12 00 00 00` | `mov ebp, 0x12` |
| `0x388274b5` | `0x38827420` | `8d b7 10 0e 00 00` | `8d b7 58 0f 00 00` | `lea esi, [edi + 0xf58]` |
| `0x388274bb` | `0x38827420` | `bd 0c 00 00 00` | `bd 12 00 00 00` | `mov ebp, 0x12` |
| `0x38827e55` | `0x38827e10` | `8d b3 d4 0d 00 00` | `8d b3 10 0f 00 00` | `lea esi, [ebx + 0xf10]` |
| `0x38827e5b` | `0x38827e10` | `bf 0c 00 00 00` | `bf 12 00 00 00` | `mov edi, 0x12` |
| `0x38827ea5` | `0x38827e10` | `8d b3 10 0e 00 00` | `8d b3 58 0f 00 00` | `lea esi, [ebx + 0xf58]` |
| `0x38827eab` | `0x38827e10` | `bf 0c 00 00 00` | `bf 12 00 00 00` | `mov edi, 0x12` |
| `0x38827fd6` | `0x38827f90` | `8b 84 b7 d4 0d 00 00` | `8b 84 b7 10 0f 00 00` | `mov eax, [edi + esi*4 + 0xf10]` |
| `0x38828069` | `0x38827f90` | `89 8c b7 d4 0d 00 00` | `89 8c b7 10 0f 00 00` | `mov [edi + esi*4 + 0xf10], ecx` |
| `0x38828076` | `0x38827f90` | `c7 84 b7 d4 0d 00 00 ff ff ff ff` | `c7 84 b7 10 0f 00 00 ff ff ff ff` | `mov [edi + esi*4 + 0xf10], 0xffffffff` |
| `0x388280ed` | `0x38828090` | `8d 9c 87 10 0e 00 00` | `8d 9c 87 58 0f 00 00` | `lea ebx, [edi + eax*4 + 0xf58]` |
| `0x38828104` | `0x38828090` | `83 7c 24 10 0c` | `83 7c 24 10 12` | `cmp [esp + 0x10], 0x12` |
| `0x38828189` | `0x38828180` | `8d b7 d4 0d 00 00` | `8d b7 10 0f 00 00` | `lea esi, [edi + 0xf10]` |
| `0x3882818f` | `0x38828180` | `bb 0c 00 00 00` | `bb 12 00 00 00` | `mov ebx, 0x12` |
| `0x388281e5` | `0x38828180` | `8d b7 10 0e 00 00` | `8d b7 58 0f 00 00` | `lea esi, [edi + 0xf58]` |
| `0x388281eb` | `0x38828180` | `bb 0c 00 00 00` | `bb 12 00 00 00` | `mov ebx, 0x12` |
| `0x3882828e` | `0x38828180` | `83 fa 0c` | `83 fa 12` | `cmp edx, 0x12` |
| `0x38828297` | `0x38828180` | `b8 0c 00 00 00` | `b8 12 00 00 00` | `mov eax, 0x12` |

#### a.2 Construtor (1 bloco, 144 bytes em `0x38826a3c`)

São 24 gravações de −1, uma por posição, sem espaço para mais. O bloco vira três preenchimentos: as duas áreas antigas e a nova. **Manter as antigas em −1 é proposital**: um ponto esquecido acharia "sem rastro", em vez de zero, que aponta para a entidade 0.

Bytes atuais:
```text
89 86 d4 0d 00 00 89 86 d8 0d 00 00 89 86 dc 0d 00 00 89 86 e0 0d 00 00 89 86 e4 0d 00 00 89 86 e8 0d 00 00 89 86 ec 0d 00 00 89 86 f0 0d 00 00 89 86 f4 0d 00 00 89 86 f8 0d 00 00 89 86 fc 0d 00 00 89 86 00 0e 00 00 89 86 10 0e 00 00 89 86 14 0e 00 00 89 86 18 0e 00 00 89 86 1c 0e 00 00 89 86 20 0e 00 00 89 86 24 0e 00 00 89 86 28 0e 00 00 89 86 2c 0e 00 00 89 86 30 0e 00 00 89 86 34 0e 00 00 89 86 38 0e 00 00 89 86 3c 0e 00 00
```
Bytes novos:
```text
57 8d be d4 0d 00 00 b9 0c 00 00 00 f3 ab 8d be 10 0e 00 00 b9 0c 00 00 00 f3 ab 8d be 10 0f 00 00 b9 24 00 00 00 f3 ab 5f eb 65 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90 90
```
```text
38826a3c  push edi
38826a3d  lea edi, [esi + 0xdd4]
38826a43  mov ecx, 0xc
38826a48  rep stosd es:[edi], eax
38826a4a  lea edi, [esi + 0xe10]
38826a50  mov ecx, 0xc
38826a55  rep stosd es:[edi], eax
38826a57  lea edi, [esi + 0xf10]
38826a5d  mov ecx, 0x24
38826a62  rep stosd es:[edi], eax
38826a64  pop edi
38826a65  jmp 0x38826acc
```
`eax` já vale −1 e `edi` é preservado; `ecx` é zerado logo depois pelo código original (`0x38826ad2`).

#### a.3 Trava (1 bloco, 54 bytes em `0x38827fa0`)

A mesma do desenho (c), com `0x12` no lugar de `0x0c`:
```text
8b 8f 4c 0e 00 00 33 c0 85 c9 74 05 8b 01 ff 50 34 3b d8 0f 8d c9 00 00 00 56 8b b7 08 0e 00 00 0f af 74 24 14 2b b7 04 0e 00 00 03 f3 83 fe 12 0f 83 ab 00 00 00
```

#### a.4 Alocações (47) e registro (46)

Em cada endereço da tabela da seção 3, a instrução tem 5 bytes, `68` + tamanho em 4 bytes. Só o tamanho muda:

| Tamanho atual | Bytes atuais | Bytes novos (18) |
|---|---|---|
| `0xe50` | `68 50 0e 00 00` | `68 a0 0f 00 00` |
| `0xe58` | `68 58 0e 00 00` | `68 a0 0f 00 00` |
| `0xe80` | `68 80 0e 00 00` | `68 a0 0f 00 00` |
| `0xe90` | `68 90 0e 00 00` | `68 a0 0f 00 00` |
| `0xe98` | `68 98 0e 00 00` | `68 a0 0f 00 00` |
| `0xea0` | `68 a0 0e 00 00` | `68 a0 0f 00 00` |
| `0xee8` | `68 e8 0e 00 00` | `68 a0 0f 00 00` |
| `0xf08` | `68 08 0f 00 00` | `68 a0 0f 00 00` |

As 47 alocações são obrigatórias. As 46 do registro são por coerência.

**O que (a) deixa de fora:** o vetor próprio das adagas e das lâminas (não precisam), a checagem no evento de escala (só leitura) e os rastros do tipo `line` do NA (nenhum *script* `weapon_*` do NA usa).

### (b) Ponteiro para um bloco à parte

`+0xdd4` e `+0xe10` passariam a guardar ponteiros, e o objeto não mudaria de tamanho. As 47 alocações ficariam intactas. Parece viável **[I]**, mas pior (bytes atuais **[L]**):

- **12 laços** mudam um byte cada (`lea` → `mov`, mesmo comprimento):

| Endereço | Bytes atuais | Bytes novos |
|---|---|---|
| `0x38811d10` | `8d b3 d4 0d 00 00` | `8b b3 d4 0d 00 00` |
| `0x3882706a` | `8d b5 10 0e 00 00` | `8b b5 10 0e 00 00` |
| `0x38827115` | `8d b3 10 0e 00 00` | `8b b3 10 0e 00 00` |
| `0x388271b5` | `8d b3 10 0e 00 00` | `8b b3 10 0e 00 00` |
| `0x38827255` | `8d b3 d4 0d 00 00` | `8b b3 d4 0d 00 00` |
| `0x388272c5` | `8d b3 10 0e 00 00` | `8b b3 10 0e 00 00` |
| `0x3882745c` | `8d b7 d4 0d 00 00` | `8b b7 d4 0d 00 00` |
| `0x388274b5` | `8d b7 10 0e 00 00` | `8b b7 10 0e 00 00` |
| `0x38827e55` | `8d b3 d4 0d 00 00` | `8b b3 d4 0d 00 00` |
| `0x38827ea5` | `8d b3 10 0e 00 00` | `8b b3 10 0e 00 00` |
| `0x38828189` | `8d b7 d4 0d 00 00` | `8b b7 d4 0d 00 00` |
| `0x388281e5` | `8d b7 10 0e 00 00` | `8b b7 10 0e 00 00` |

- **19 contadores e limites e 3 distâncias** mudam exatamente como em a.1.
- **9 acessos indexados** não cabem no lugar. Cada um vira duas instruções (carregar o ponteiro e indexar), de 7 para 9 bytes, ou de 11 para 13 no caso de `0x38828076`:

| Endereço | Bytes atuais | Instrução atual |
|---|---|---|
| `0x38826d2a` | `8d 8c 86 d4 0d 00 00` | `lea ecx, [esi + eax*4 + 0xdd4]` |
| `0x38826d4c` | `8d 8c 86 10 0e 00 00` | `lea ecx, [esi + eax*4 + 0xe10]` |
| `0x38826ef2` | `8d 8c 86 d4 0d 00 00` | `lea ecx, [esi + eax*4 + 0xdd4]` |
| `0x38826f63` | `8d 8c 86 10 0e 00 00` | `lea ecx, [esi + eax*4 + 0xe10]` |
| `0x38826ff2` | `8d 8c 86 d4 0d 00 00` | `lea ecx, [esi + eax*4 + 0xdd4]` |
| `0x38827fd6` | `8b 84 b7 d4 0d 00 00` | `mov eax, [edi + esi*4 + 0xdd4]` |
| `0x38828069` | `89 8c b7 d4 0d 00 00` | `mov [edi + esi*4 + 0xdd4], ecx` |
| `0x38828076` | `c7 84 b7 d4 0d 00 00 ff ff ff ff` | `mov [edi + esi*4 + 0xdd4], 0xffffffff` |
| `0x388280ed` | `8d 9c 87 10 0e 00 00` | `lea ebx, [edi + eax*4 + 0xe10]` |

- Isso obriga a reescrever 6 funções: `0x38826cc0`, `0x38826eb0`, `0x38826f20`, `0x38826fb0`, `0x38827f90` e `0x38828090`.
- O construtor (`0x38826a10`) precisaria alocar o bloco e o destrutor (`0x38827420`) liberar. O destrutor termina num salto (`0x38827539`) e não tem espaço livre: os dois laços teriam de virar um. Código novo em seção própria não cabe (cabeçalho cheio), só crescendo a `.htwn`, que não existe nas versões distribuídas.

**Não montei os bytes finais dessas oito funções**, porque o desenho perde para (a) em tudo, menos em não mexer nas alocações.

### (c) Manter 12 e recusar o que passar

Um trecho contínuo dentro de `0x38827f90`, lido por inteiro **[L]**. O original gasta 34 bytes para obter a contagem de pontos; a forma compacta gasta 25, e os 9 que sobram são exatamente a checagem.

Bytes atuais (`0x38827fa0`, 54 bytes):
```text
83 bf 4c 0e 00 00 00 74 0f 8b 8f 4c 0e 00 00 8b 01 8b 50 34 ff d2 eb 02 33 c0 3b d8 0f 8d c0 00 00 00 56 8b b7 08 0e 00 00 0f af 74 24 14 2b b7 04 0e 00 00 03 f3
```
Bytes novos:
```text
8b 8f 4c 0e 00 00 33 c0 85 c9 74 05 8b 01 ff 50 34 3b d8 0f 8d c9 00 00 00 56 8b b7 08 0e 00 00 0f af 74 24 14 2b b7 04 0e 00 00 03 f3 83 fe 0c 0f 83 ab 00 00 00
```
```text
38827fa0  mov ecx, [edi + 0xe4c]
38827fa6  xor eax, eax
38827fa8  test ecx, ecx
38827faa  je 0x38827fb1
38827fac  mov eax, [ecx]
38827fae  call [eax + 0x34]
38827fb1  cmp ebx, eax
38827fb3  jge 0x38828082
38827fb9  push esi
38827fba  mov esi, [edi + 0xe08]
38827fc0  imul esi, [esp + 0x14]
38827fc5  sub esi, [edi + 0xe04]
38827fcb  add esi, ebx
38827fcd  cmp esi, 0xc
38827fd0  jae 0x38828081
```

- `jae` compara sem sinal, então também recusa índice negativo.
- `0x38828081` é a saída que a própria função já usa depois de empilhar `esi`.
- Nenhuma relocação no trecho e nenhum salto para o meio dele **[L]**.
- Nenhuma arma do 1.69 original chega ao índice 12 por esse caminho, então a trava nunca age no conteúdo original.

**O que fica de fora:** o visual **[I]**. Numa arma 3 × 6 sem cortes, dos 18 pares, 12 funcionam, 4 caem numa posição já ocupada (acendem o rastro errado) e 2 são recusados.

### Descartados

- **Crescer no lugar:** impedido pelos campos das derivadas em `+0xe50` (seção 1), inclusive os de rede.
- **Aumentar só a lista 1:** três funções percorrem as duas listas com um só contador e distância fixa (`0x38827075`, `0x38827120`, `0x388271c0`). Teriam de ser reescritas.
- **Usar o vetor dinâmico das adagas para todas:** os campos ficam em `+0xe74`, fora do objeto de `0xe50`, e o caminho não tem rastro remanescente.

## 6. Riscos reais

### 6.1 Se um ponto for esquecido

Consequências **[I]**, deduzidas do que cada ponto faz.

| Ponto esquecido em (a) | Consequência | Gravidade |
|---|---|---|
| Uma alocação | o construtor grava além do bloco e corrompe a memória; a queda aparece depois, em outro lugar | **alta** |
| Um leitor de lista | acha −1 na área antiga: aquele rastro não liga, não muda de cor ou não é apagado | baixa |
| O laço do destrutor | os rastros da arma ficam órfãos | média |
| Um contador | sobram posições sem tratar | baixa a média |
| Uma distância `0x3c` | lê identificadores errados, já dentro da área nova | média |
| Um limite `0xb` | eventos acima do índice 11 são ignorados | baixa |

O pior caso, a alocação, é também o mais fácil de provar por teste: basta exigir que toda chamada ao `new` que leva ao construtor base peça o tamanho novo.

Em (b), um ponto esquecido trata o ponteiro como identificador ou grava por cima dele. Em (c) não há o que esquecer.

### 6.2 Armas que passam por este código

**[L]**: fábricas da seção 3 e tabelas virtuais.

Usam as listas de 12: `barehand`, `longsword`, `dualsword`, `hammer`, `dualspear`, `staff`, `pillar`, `blaster`, `scythe`, `greatsword`, `longblade`, `longbow`, `shortbow`, `battleglaive`, `bow`, `crossgun`, `carry` e as armas de monstro (`meleebase`). Na cópia de laboratório a Miri e a Delia usam `weapon_greatsword`.

Casos especiais:
- **Adagas fantasmas** (`phantomdagger`): criação, eventos e atualização próprios, com vetor dinâmico. Só o construtor e o destrutor base tocam as listas.
- **Lâminas** (`bladebase`, `dualblade`): chamam a criação base **e depois** montam um vetor próprio (`0x38816640`), que é o que os eventos usam (`0x38814090`, `0x38814110`). A base não estoura porque são 14 rastros: 12 ÷ 14 = 0, e tudo cai nas posições 0 e 1.
- **Erguer objetos** (`lift`): não cria rastros (`0x388265f0`), mas herda construtor e destrutor.

Mesmo as que não usam as listas **precisam da alocação nova**, porque o construtor base grava nelas.

### 6.3 Memória e custo

Tamanhos **[L]**; quantidades de rastros por arma são contas sobre os *scripts*.

- Por arma: de 152 bytes (lâminas) a 336 bytes (`0xe50`) a mais.
- Cada rastro é uma entidade de `0x608` bytes (1.544), alocada em `0x38671be2` **[L]**. A espada do Dullahan passaria a ter 18.
- **Efeito colateral nas lâminas duplas:** com 18, a lista base vai de 2 para até 15 rastros por arma, cerca de 20 KB, atualizados por quadro. Ninguém os liga, então não devem aparecer na tela **[I]**. O NA faz a mesma conta.
- Nas demais armas do 1.69 original nada muda na lista 1.
- **Lista 2:** com `remain_count` 6 (`longblade`), passam a caber 3 pontos em vez de 2.

### 6.4 O que não dá para verificar sem jogar

- Se os 18 rastros da espada ficam visualmente certos com os materiais convertidos.
- Se há acesso indireto às listas que a busca não vê.
- Corrupção de memória tardia: exige partidas longas, com muitas armas criadas e destruídas.
- Desempenho com vários monstros de 18 rastros na tela.

### 6.5 Risco que já existe no laboratório

No `weapon_meleebase.txt` atual da cópia, duas armas chegam ao índice 13:

| Arma | Rastros × pontos | Pontos no modelo | Modelo na cópia? |
|---|---|---|---|
| `hammer_ogre3_deathfreeze_guardian` | 3 × 6 | 7 | **sim** |
| `sword_barbarian_big` | 3 × 6 | 7 (modelo do NA) | não |

A primeira deve fechar o cliente do mesmo jeito que a espada do Dullahan se o ogro nascer **[I]**. Não achei missão atual que use essa variante. Não corrigi, por estar fora do escopo.

O `weapon_draker.txt` também chega ao índice 12 em 2 modelos, mas o 1.69 não tem a entidade `weapon_draker`; hoje não tem efeito.

## 7. Plano de verificação

### Testes sem o jogo (molde `test_patch_*.py`)

1. **Entrada:** recusa DLL com bytes diferentes do esperado em qualquer ponto; rodar duas vezes não muda nada.
2. **Diferença exata:** fora dos trechos listados, nenhum byte muda. São 138 em (a) e 1 em (c).
3. **Relocações:** nenhum byte alterado cai numa entrada da tabela.
4. **Desmontagem:** nas 14 funções de lista não sobra deslocamento em `0xdd4`–`0xe00` nem em `0xe10`–`0xe3c`; no construtor eles só aparecem no preenchimento com −1.
5. **Alocações:** seguir os 50 acessos ao construtor base (49 `call` e 1 `jmp`) até o `new` e exigir o tamanho novo em todas. É o teste mais importante.
6. **Medidas:** lista 1 em ou após `0xf08`; lista 2 = lista 1 + 4 × N; tamanho ≥ lista 2 + 4 × N; 4 × N ≤ `0x80`.
7. **Trava:** os dois desvios caem em `0x38828081` e `0x38828082`, e a instrução em `0x38827fd6` continua no lugar.
8. **Conteúdo:** nenhum *script* `weapon_*` do laboratório produz índice ≥ N. Com 12, este teste já apontaria o martelo de 6.5.

### Roteiro mínimo no cliente

| # | O que fazer | O que cobre |
|---|---|---|
| 1 | Criar personagem, equipar e trocar `longsword`, `dualsword`, `hammer`, `greatsword`; golpes e *smash* | família `Sword`, eventos |
| 2 | `longblade`: golpes que deixam rastro parado | lista 2 |
| 3 | `battleglaive`, `dualblade`/`bladebase`, `phantomdagger` | classes com campos próprios |
| 4 | `bow` e `crossgun` | alocações fora da faixa principal |
| 5 | `staff`, `scythe`, `pillar`, `blaster`, `dualspear` | demais fábricas |
| 6 | Pegar e arremessar objeto; erguer inimigo | `carry`, `lift` |
| 7 | Raid do Dullahan com a espada **sem** cortes | 18 posições, caso original |
| 8 | Entrar e sair de masmorra 5 vezes, trocando arma e canal | destruição e memória |

**Esperado:** nenhuma queda; rastros iguais aos de hoje em 1 a 6; três rastros na espada em 7. O passo 8 procura erro tardio: uma queda em endereço sem relação com armas também conta como suspeita do ajuste.

Para (c), bastam 1 e 7.

## 8. Esforço e recomendação

| Desenho | Alterações | Escrita e testes sem o jogo | Cliente | Risco |
|---|---|---|---|---|
| (c) trava, 12 | 1 trecho, 54 bytes | poucos minutos de uma sessão como esta | curta | muito baixo |
| **(a) listas no fim, 18** | 138: 92 obrigatórias + 46 de coerência | algo como 10 a 20 minutos | roteiro completo | baixo a médio |
| (b) ponteiro | 34 trocas simples + 8 funções reescritas | bem mais que (a); não estimei | roteiro completo | médio a alto |

Os tempos são só de trabalho automatizado. O que pesa em (a) é a sessão de jogo do operador, porque toda arma corpo a corpo passa pelo código alterado.

**Recomendação: (a) com 18 posições, já com a trava.** O conjunto de pontos é fechado e conferível por teste, não precisa de seção nova e o resultado é o comportamento do NA. Evita cortar rastros à mão nas outras armas do NA que ainda serão importadas.

**Quando ficar com (c):** se bastar que o cliente não feche. Custa quase nada, e o corte por dados (`trail_slots.py`) continua servindo para as armas que precisarem ficar bonitas.

Ordem sugerida:
1. Aplicar (a) só na cópia de laboratório, no fim da cadeia, como foi feito com a `.htwn`.
2. Rodar o roteiro da seção 7.
3. Só depois do aceite: retirar o `trail_limit` do Dullahan em `stage_na_content.py`, mudar `MAX_SLOTS` para 18 em `trail_slots.py`, incluir o passo em `build_client_version.py` com `DLL_RESULTS`, e atualizar `docs/client-dll-patches.md` e a seção 7 do guia de migração.

### O que ficou sem confirmar

- Nada foi executado. Os bytes novos foram montados e desmontados só em memória.
- Não segui todos os leitores do tamanho guardado no registro das classes.
- Os falsos positivos marcados "vizinhança" não têm prova direta de classe.
- A invisibilidade dos rastros extras das lâminas duplas é dedução.
- Não medi o limite total de entidades do cliente. O identificador comporta 16.384 posições (`and 0x3fff`), mas não verifiquei se outro limite vem antes.
- Os nomes "troca de modelo" e "por quadro" vêm do comportamento das funções, não de símbolos.
