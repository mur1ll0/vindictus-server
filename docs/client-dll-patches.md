# DLLs do cliente de laboratório: como são gerados e versionados

Vale para `bin/client.dll`, `bin/server.dll` e `bin/engine.dll` da cópia `.cache/play-client`. O `server.dll` aqui é o servidor de jogo local que o próprio cliente carrega, não o servidor Rust.

## Resumo
- **Os DLLs não vão para o Git.** São binários proprietários (`AGENTS.md`, "Preservação"). Ficam só na cópia de laboratório, fora do repositório.
- **O que vai para o Git é o código que os gera.** São seis *scripts* Python em `scripts/client/`, cada um com seu teste. Cada DLL do laboratório é o original do 1.69 mais os patches desses *scripts*, aplicados numa ordem fixa. A saída é determinística: os mesmos originais e o mesmo *commit* dão os mesmos bytes.
- **Nenhum DLL é editado à mão** (editor hexadecimal, *debugger*, cópia de bytes avulsa). Toda mudança entra como código num desses *scripts*, com teste, e o DLL é refeito.
- **Verificado em 02/11/2026:** os três DLLs foram reconstruídos a partir dos originais, numa pasta descartável, com o *commit* `79c425d` da `feat/miri-class`. Os SHA-256 deram iguais aos da cópia em uso. Logs em `.cache/verification/dll-repro/`.
- O fonte recuperado da `engine.dll` (NA e 1.69) e o C++ sobre ela estão em `client-source.md` (24/12/2026). O par do NA confirma o `patch_engine_hunk_size.py`: lá o motor também reserva `0x8000000`.
- O `Vindictus.exe` e os outros 34 DLLs de `bin/` são iguais aos originais do 1.69 (`../Vindictus1.69EN/Vindictus EU/en-EU`). Só esses três mudam.

## Cadeias

| DLL | Original 1.69 (SHA-256, tamanho) | Cadeia de patches (ordem) | Atual (02/11/2026) |
|---|---|---|---|
| `client.dll` | `b284ba719047556b`, 14.719.200 | `patch_shop_list_limit.py` → `314272ec…` → `patch_class_table.py` → `0a0b866d…` → `patch_class_routing.py` → `c0b5d416…` → `patch_client_launcher_login.py` (→ `59b60e7a…`) → `patch_quest_districts.py` (→ `2e524d6d…`) → `patch_trail_slots.py` → `patch_na_map_commands.py` → `patch_native.py` (camada do nível 95) | `3754c2296fb4f283` (25/12/2026, com as condições do NA fora do conjunto de 128 do 1.69, a linha de teclas das classes novas, o relógio certo no painel de tecla e o marketplace sem cópia da tabela de tingíveis em cada item; antes do C++, `57af75c59e69057f`); a cópia de laboratório tem também o `patch_town_routing.py`: `9ef4b3f06a5f4729` |
| `server.dll` | `d7727e182f6cdec1`, 16.311.216 | `patch_class_table.py` → `c85a56d5…` → `patch_class_routing.py` (→ `38fb28d9…`; troca do `ExtremeMode` com as classes novas, 24/12/2026) → `patch_na_map_commands.py` → `patch_npc_entities.py` → `patch_native.py` (N95) | `26daab4f55d3da14` (25/12/2026, com os quatro efeitos de estado dos pergaminhos de artefato, o sétimo método nos efeitos nossos, o percurso dos efeitos de estado que para quando o grupo some, as condições do NA fora do conjunto de 128 do 1.69, a tabela de classes de IA do tamanho da do NA, o Spineslash da Miri, o pouso do Eochaid pela caixa inteira e os baús do chão do mapa dele; antes do C++, `14d3b0ad0657e365`, também na cópia de laboratório; o `client.dll` dela é `9ef4b3f06a5f4729`, com o `patch_town_routing.py` a mais) |
| `engine.dll` | `a3add9742f7fa03c`, 11.237.760 | `patch_engine_class_flags.py` → `51ea90e7…` → `patch_engine_iocp_sign.py` (→ `df6c70d2…`) → `patch_engine_hunk_size.py` (→ `3c230b31…`) → `patch_native.py` (camada do nível 95) | `ab6fd9192f329456` (25/12/2026, com uma só lista de tingíveis para todos os itens; antes do C++, `3c230b3151905e4f`), 11.710.976 |
| `stdshader_dx9.dll` | `d3c49a2e315f7be2` | `patch_native.py` (camadas com a Miri: v3 e v4) | `5bcce325d01c4d45` (24/12/2026) |
| `datacache.dll` | `ccbc68af256431ce` | `patch_native.py` (camadas com a Miri: v3 e v4) | `d419197e4c4db540` (24/12/2026) |

Os hashes intermediários são os que os *scripts* esperam na entrada. O hash final muda a cada mudança em `patch_class_routing.py` ou `EXTRA_CLASSES`. A lista acima vale para o *commit* da verificação; nos passos seguintes, o hash atual fica registrado no `docs/history/session-log.md`.

### Versões distribuídas em camadas (07/11/2026)
O launcher distribui quatro camadas (`docs/future/game-launcher.md` 4.7), montadas por `scripts/client/build_client_version.py`. A camada de classes vem de `scripts/client/class_layers.py`: os *scripts* de classe aceitam `--classes none|delia|delia,miri` (padrão: todas, a saída da tabela acima). A ordem das cadeias é sempre a mesma; uma camada só pula os passos de classe.

| Versão | `client.dll` | `server.dll` | `engine.dll` |
|---|---|---|---|
| v1 (sem classe nova) | loja → login do launcher: `57ea793688bcf97f` | original `d7727e182f6cdec1` | IOCP sobre o original: `60c3f4aaf3da6b0a` |
| v2 (+ Delia) | loja → `.hcls` (bound 11, `a9591d3a…`) → roteamento só da Delia → login: `bb6852295cff9642` | `.hcls` (`af43431e…`) → roteamento: `539dbfe5f6ffc23e` (24/12/2026; antes `651527214e9356a1`) | *flags* só da classe 10 → IOCP: `c4e97a77bd8b2c28` |
| v3 (+ Miri) | a cadeia da tabela acima: `59b60e7a1fd5cc74` | `38fb28d9df80d211` (24/12/2026; antes `c5b976ab8efa490b`, MI46, e `5f0429365ee0ccd1`) | `df6c70d2d66f52ed` |
| v4 (+ nível 95, 20/12/2026) | v3 → regiões do quadro (`patch_quest_districts.py`): `2e524d6d…` (23/12: com a região 35) → 18 rastros por arma (`patch_trail_slots.py`) → comandos dos mapas do NA (`patch_na_map_commands.py`): `06998a3c488c4265` (23/12/2026; antes `60147208b92b9753` e `2e524d6df1ae82c4`) | v3 → comandos dos mapas do NA (`patch_na_map_commands.py`) → entidades do NA (`patch_npc_entities.py`): `01113fb1e46fb79a` (23/12/2026; antes `8fc201fce4cf1001`, `ac80b5eb7c5d8051` e `3873faf62cfffd16`) | v3 → memória de mapa de 48 para 128 MB (`patch_engine_hunk_size.py`): `3c230b3151905e4f` (22/12/2026; antes igual à v3) → nosso C++: o resultado da tabela acima (25/12/2026) |

- O roteamento só da Delia deixa de fora os grupos da Miri (FLAMEBREATH, CHAIN, CUSTOM_EFFECT, FLAMEBREATH_LEAVE, SUMMON_PARENT, SUMMON_FOLLOW, a guarda dela e o tipo de status Dragon Knight). Os nomes de condição da Miri continuam na tabela de condições, com os mesmos ids da v3; nenhum *script* da Delia os usa.
- Os passos da v4 ficam no fim das cadeias e deixam um DLL já patchado como está. Por isso a árvore do cliente do servidor sobe da v3 para a v4 sem montagem nova: `build_client_version.py --raise-layer 4` marca a camada e cada `--refresh` aplica os passos que faltam e confere os hashes (`refresh_dlls`; um `client.dll` v4 de antes do `patch_trail_slots.py` é aceito como entrada, `STAGE_INPUTS`).
- Mudança no `patch_class_routing.py` (21/12/2026, MI46): a árvore do cliente do servidor também não pede montagem nova. No `--refresh`, um `client.dll` ou `server.dll` que não é o resultado da camada nem a entrada dos passos dela é refeito a partir dos *backups* `<dll>.<hash>.pre-routing.bak` da própria árvore (`rebuild_class_chains`: roteamento, login do launcher no `client.dll`, depois os passos da camada). Mudança antes do roteamento (limite da loja, `.hcls`) ou no `engine.dll` continua pedindo `seed`.
- `patch_town_routing.py` (21/12/2026, BB-2, **só na cópia de laboratório**, fora da cadeia das versões até o aceite no cliente): seção `.htwn` no `client.dll` com o comando `cc_enter_berbe_from_colhen`, que reaproveita a transição de Malina com outro nome de cidade (desvio na chamada de "definir cidade atual" em `0x3852ef87`), e a cidade `berbe` com o código de região 4 nos dois mapas de `0x388a2bc0`. Desde 22/12/2026 também desvia a entrada de `0x3826e0b0` (listas de regiões do quadro de missões por código de cidade e temporada: só conhece 0, 2 e 3, e qualquer outro código cai numa cauda que devolve a lista da Temporada 2 de Colhen para toda temporada): Berbhe lê as listas de Colhen. Os outros 15 pontos que leem o código da cidade (`0x382ba5a0`) comparam com Rocheste ou Malina e tratam o resto como Colhen; `0x3826e432` (pertence à lista?) usa uma contagem errada para código desconhecido, sem efeito visto. Entrada: o `client.dll` da camada 4 (`2e524d6d…`); resultado na cópia: `2bf43576…`; backup `client.dll.<hash>.pre-towns.bak`. É o último cabeçalho de seção que cabe no `client.dll`: o próximo passo que precisar de código novo deve crescer esta seção. Quando o BB-2 for aceito, o passo entra em `stage_dll_steps` e o resultado em `DLL_RESULTS`.
- Pacotes que a receita deixou de criar (21/12/2026): a árvore volta à versão publicada antes de cada `--refresh`, mas o `lab-backup` não volta, então um pacote antigo já publicado reaparecia sem dono e ficava no rascunho. O `apply_lab_content_additions.py` guarda em `lab-backup/retired-packs.json` todo pacote que já criou e não cria mais, e apaga o que reaparecer.
- A receita confere esses hashes (`DLL_RESULTS`). Quem mudar um patch atualiza a tabela e `DLL_RESULTS` no mesmo *commit*.

## Os *scripts*

| *Script* (teste) | DLL | O que faz | Entrada aceita | Marca no DLL | *Backup* que cria |
|---|---|---|---|---|---|
| `patch_shop_list_limit.py` (`test_patch_shop_list_limit.py`) | client | Limite de download da lista do *cash shop*: 1 MiB → 16 MiB (dois `push` imediatos) | Só o original (`SOURCE_SHA256`) | Nenhuma (bytes trocados) | `client.dll.b284ba719047556b.bak` |
| `patch_class_table.py` (`test_patch_class_table.py`) | client, server | Tabelas `{nome, corpo}` de classe e lista de nomes numa seção nova, com 32 entradas; `ACTIVE_CLASSES` | Sem `.hcls` | Seção `.hcls` | `<dll>.<hash>.pre-hcls.bak` |
| `patch_class_routing.py` (`test_patch_class_routing.py`) | client, server | Todo o roteamento e as mecânicas das classes extras (`EXTRA_CLASSES`: Delia 10, Miri 11); detalhe abaixo | `EXPECTED` (saída do `.hcls`); recusa DLL que já tem `.hrte` | Seção `.hrte`; `bin/class-routing.json` | `<dll>.<hash>.pre-routing.bak` |
| `patch_engine_class_flags.py` (`test_patch_engine_class_flags.py`) | engine | Um *byte* de classe por item para as classes extras (`CLASS_FLAGS`: 10 → `+0x1cd`, 11 → `+0x1ce`) | Sempre parte do original (`EXPECTED`); se a cópia já tem o patch, usa o `*.pre-classflags.bak` | Seção `.hflg` | `engine.dll.a3add9742f7fa03c.pre-classflags.bak` |
| `patch_client_launcher_login.py` (`test_patch_client_launcher_login.py`) | client | Login pelo launcher: com `-launcher_ticket <t>`, o `OnShow` do LoginDialog faz o que o OK faz, com o ticket como ID, sem esperar digitação; sem o parâmetro nada muda (`docs/future/game-launcher.md` §4.1) | O epílogo original em `0x3826ae0c` (`EPILOGUE`) | Seção `.hlgn` | `client.dll.<hash>.pre-launcherlogin.bak` |
| `patch_quest_districts.py` (`test_patch_quest_districts.py`) | client | N95-2a: a lista fixa de regiões da Temporada 3 do quadro (`0x3826e0b0`; {30, 31, 32, 33} em `0x38b45344`/`0x38b45388`) passa a {30–34, 36}, liberando a Rohorran Prairie (`QuestSet` 34, EP5) e Donegal (36, EP7, com o filme do quadro do NA) | Saída do login do launcher (sem `.hqds`); confere bytes dos dois pontos e as listas | Seção `.hqds` | `client.dll.<hash>.pre-districts.bak` |
| `patch_trail_slots.py` (`test_patch_trail_slots.py`) | client | N95-3: rastros por arma de 12 para 18, como no NA. As duas listas de `C_WeaponMeleeBase` (`+0xdd4`, `+0xe10`) passam para depois da maior classe da família (`+0xf10`, `+0xf58`), toda alocação da família pede `0xfa0` bytes e a gravação recusa índice fora da lista. Sem isso, a espada do Dullahan (3 rastros × 6 pontos) fechava o cliente em `0x38827fd6`. Pontos e bytes: `docs/future/client-trail-slots-study.md` | Os bytes originais dos 138 pontos, todos ou nenhum; aplica em qualquer camada | 138 trechos trocados no lugar, sem seção | `client.dll.<hash>.pre-trailslots.bak` |
| `patch_na_map_commands.py` (`test_patch_na_map_commands.py`) | client, server | N95-8c: comandos que os mapas do NA mandam e o 1.69 não tem. `cc_jumpable_set_client`/`cc_jumpable_set` (pular o vão do `3_20k`) nas duas DLLs; `combat_status_update_trigger_disable`/`_reset` (as salas não sorteadas do `3_20e`/`f`/`g` ficam fechadas) no servidor. Endereços do NA e do 1.69 no próprio script; o que ainda falta: `docs/future/na-content/05-recursos-nativos.md` | Os bytes originais de cada ponto; no servidor entra por baixo do `patch_npc_entities.py`, que é reposto por cima | Código no fim da última seção (o `client.dll` não tem espaço para outro cabeçalho de seção) | `<dll>.<hash>.pre-mapcommands.bak` |
| `patch_npc_entities.py` (`test_patch_npc_entities.py`) | server | N95, caminho A: `npc_eochaid`, `npc_morbus`, `npc_dullahan`, `npc_ghost`, `npc_deathfreeze`, `npc_priest` e `npc_worm` registrados sobre a fábrica de `CNPC_NormalMonster` (instalador da Regina `0x40a04e90` salta para o *stub*) | Saída do roteamento (sem `.hnpc`), ou uma cópia com lista menor de entidades cujo backup `.pre-npc.bak` a reproduz byte a byte; confere os bytes do instalador e o RTTI da fábrica | Seção `.hnpc` | `server.dll.<hash>.pre-npc.bak` |
| `patch_native.py` (`test_patch_native.py`) | client, server, engine, stdshader_dx9, datacache | HK1/HK2/CS4: o nosso C++ (`<dll>-native/`), **sempre o último passo**. As duas últimas DLLs não têm outro patch e entram em toda camada com a Miri, cujos materiais e modelos precisam delas (`shared_native_steps`). Ligar exige o compilador e o fonte recuperado, que o contêiner não tem: `--pack` liga na máquina de desenvolvimento e guarda o resultado em `.cache/private-assets/native/` (entrada privada da receita, com a volta em `*.undo.*`); a receita desfaz, roda os outros passos e aplica de novo |
| `patch_engine_hunk_size.py` (`test_patch_engine_hunk_size.py`) | engine | Memória de mapa (*hunk*): `push 0x3000000` → `push 0x8000000` em `Memory_Init` (`0x421ebf1c`). O mapa `3_23` do NA tem 55 MB só de iluminação (lump 8) e o motor reservava 48 MB para o mapa inteiro: o cliente fechava em "Loading map 3_23" com acesso inválido em `0x4258ae57` (cópia para destino nulo) | Os 5 bytes originais e o `mov ecx, 0x42bb367c` seguinte | 1 byte trocado | `engine.dll.<hash>.pre-hunksize.bak` |
| `patch_engine_iocp_sign.py` (`test_patch_engine_iocp_sign.py`) | engine | ProudNet: `jge` → `jmp` no teste com sinal do `OVERLAPPED` (sem isso, eventos de rede acima de 2 GB eram descartados; `docs/battle-transport.md`) | Os 4 bytes originais no endereço (`ORIGINAL`) | Bytes trocados | `engine.dll.<hash>.pre-iocpsign.bak` |

Sem `--apply`, todos simulam e só imprimem um relatório JSON com `before_sha256` e `after_sha256`. Todos se recusam a mexer no cliente original e só gravam numa cópia.

### `patch_class_routing.py`
Concentra quase todo o trabalho de classe nova: cerca de 4.000 linhas e mais de 120 tabelas de constantes. Os grupos que ele aplica (chaves do relatório JSON): `switches`, `tables`, `bits`, `class_bits`, `class_name`, `class_alias`, `class_defaults`, `class_weapons`, `client_weapon_switch`, `entity_slots`, `shape_class`, `precache`, `match_table`, `guard`, `gates`, `conditions`, `class_conditions`, `frame_keys`, `flag_checks`, `tooltips`, `item_mask`, `item_copy`, `costume`, `costume_gate`, `keyword_tables`, `event_file`, `custom_effect`, `delia_effects`, `flamebreath_leave`, `summon_parent`, `creation_grid`.
- O código novo vai para a seção `.hrte`. No código original entram só saltos para ela e trocas de imediatos. Os endereços de cada *stub* ficam em `bin/class-routing.json`, que `scripts/dev/lab_memory.py` lê para inspecionar a memória do jogo.
- Uma classe nova é uma entrada a mais em `EXTRA_CLASSES` (`ExtraClass(índice, chave, classe_base, corpo, figura, constantes, rostos, weapons=…, server_constants=…)`). Os grupos leem essa tabela. Mecânicas exclusivas de uma classe ficam presas ao índice dela (por exemplo `DELIA_MECHANICS` = `(10,)`).
- Para cada grupo, o teste desmonta o *stub* gerado (Capstone) e confere instruções e constantes no DLL patchado.

## Como a versão é rastreada
1. **Código:** a versão de um DLL é a do *commit* dos seis *scripts*. Uma mudança de patch é um *commit* comum, com teste, roteiro de cliente e entrada no histórico (`AGENTS.md`, "Git e conclusão de etapa").
2. **Guardas de entrada:** cada *script* confere o hash ou os bytes de entrada (`SOURCE_SHA256`, `EXPECTED`, `ORIGINAL`) e a seção marcadora. Assim nenhum patch é aplicado duas vezes nem fora de ordem. Quando a entrada esperada muda (por exemplo, `ACTIVE_CLASSES` muda o `.hcls`), o `EXPECTED` do roteamento e o do `scripts/reverse/v169_class_uses.py` mudam no mesmo *commit*.
3. **Hashes no histórico:** cada aplicação registra no `docs/history/session-log.md` o hash antes → depois e o log (`.cache/verification/<etapa>/`).
4. **Testes:** os do roteamento, do `engine.dll` *flags* e do IOCP montam o patch sobre os DLLs reais da cópia de laboratório (ou os *backups* originais) e conferem o código gerado. Sem a cópia eles pulam, e teste pulado não conta como evidência. Os da tabela de classes e da loja usam imagens sintéticas.
5. **Reconstrução:** a seção seguinte refaz os três DLLs a partir dos originais e prova que a cópia em uso corresponde ao código.

## Reconstruir do zero (a partir dos originais)
Para montar uma versão inteira (DLLs, `Mss32.dll`, `nmcogame.dll`, `heroes.db3`, pacotes), use a receita: `py -3.13 scripts/client/build_client_version.py --version 3 --out .cache/client-versions/v3` (`docs/future/game-launcher.md` 4.7). Para conferir só os DLLs da cópia em uso, ou para recuperá-los:

```bash
S=<pasta descartável>; B=.cache/play-client/bin; mkdir -p "$S/bin" .cache/verification/dll-repro
cp $B/client.dll.b284ba719047556b.bak "$S/bin/client.dll"
cp $B/server.dll.d7727e182f6cdec1.pre-hcls.bak "$S/bin/server.dll"
cp $B/engine.dll.a3add9742f7fa03c.pre-classflags.bak "$S/bin/engine.dll"
for p in patch_shop_list_limit patch_class_table patch_class_routing patch_client_launcher_login patch_engine_class_flags patch_engine_iocp_sign; do
  python -s -E scripts/client/$p.py --client-copy "$S" --apply > .cache/verification/dll-repro/$p.log 2>&1 || echo "$p falhou"
done
sha256sum "$S"/bin/{client,server,engine}.dll $B/{client,server,engine}.dll
```

Os originais também estão em `../Vindictus1.69EN/Vindictus EU/en-EU/bin` e em `../Client/bin`, que são somente leitura: copie, nunca aplique lá. Os *backups* com hash no nome podem ser conferidos pelo próprio nome.

## Reaplicar na cópia em uso depois de mudar um patch
Sempre **com o jogo fechado**: os DLLs ficam carregados enquanto ele roda.
- **Roteamento** (o caso comum): copie os `*.pre-routing.bak` atuais (`client.dll.0a0b866dcc0a1852.pre-routing.bak`, `server.dll.c85a56d5b845810f.pre-routing.bak`) sobre `bin/` e rode `patch_class_routing.py --apply`. Ele recusa um DLL que já tem `.hrte`. Depois, no `client.dll`, rode `patch_client_launcher_login.py --apply` de novo.
- **`.hcls`** (mudou `ACTIVE_CLASSES` ou a tabela de classes): parta dos `*.pre-hcls.bak` e rode de novo o `.hcls` e, depois, o roteamento.
- **`engine.dll`**: `patch_engine_class_flags.py` sempre parte do original e, por isso, **desfaz o patch IOCP**. Depois dele, rode `patch_engine_iocp_sign.py`, `patch_engine_hunk_size.py` e `patch_native.py --apply` de novo. A ordem é sempre essa: *flags* → IOCP → memória de mapa → C++.
- Depois de aplicar, confira o hash final no relatório e registre-o no histórico.

## *Backups* na pasta `bin/`
Cada *script* deixa a entrada que recebeu ao lado do DLL, com o hash dela no nome (`.pre-hcls`, `.pre-routing`, `.pre-classflags`, `.pre-iocpsign`, e o `.bak` do original do `client.dll`). Os outros nomes (`.pre-miri`, `.pre-chain`, `.pre-flame`, `.pre-look`, `.pre-keyword`, `.pre-dk`, `.pre-r2`…, `.pre-m7y`, `.pre-m8*`) são retratos que cada sessão guardou do DLL patchado antes de reaplicar, para voltar atrás rápido durante um teste de cliente. Com o código, qualquer um deles pode ser refeito a partir do *commit* do passo. Em 02/11/2026 eram 41 arquivos (671 MB). Apagar exige decisão do operador. Os quatro *backups* dos originais e dos `pre-routing`/`pre-hcls` atuais nunca saem.

## Regras para um patch novo
- Mudou o C++: `py -3.13 scripts/client/patch_native.py --client-copy .cache/play-client --pack --apply` (jogo fechado), depois os hashes novos da v4 em `DLL_RESULTS` e nas tabelas acima, no mesmo *commit*.
- Antes de procurar endereços, consulte o fonte recuperado das duas `client.dll` (`docs/client-source.md`): `compare.py <endereço ou nome>` mostra a regra do 1.69 ao lado da do NA. Uma regra inteira pode ser escrita em C++ (`client-native/`, `native.py`), ligada depois desta cadeia. Para o `server.dll` é o mesmo com `--server` e `server-native/`.
- Escreva o patch como código num dos *scripts* (no roteamento, como grupo novo ou como campo de `ExtraClass`) e acrescente o teste que desmonta o resultado. Nada de bytes avulsos na cópia.
- Endereços e *layouts* vêm de evidência registrada no comentário do grupo (endereço do 1.69, do NA x64, teste de cliente). Não invente valores.
- Um patch que parte do original, como o `engine.dll` *flags*, obriga a reaplicar os que vêm depois dele. Documente a ordem no *docstring* e nesta página.
- Antes de cada teste de cliente, procure limites de 10 classes (`cmp reg, 9`/`0xa`) nos caminhos novos (`scripts/reverse/v169_class_uses.py`).
- Um patch que corrige algo genérico do 1.69, sem relação com classe (como o IOCP), pode nascer em outra branch. Antes de reaplicar o `engine.dll`, junte as branches: os dois patches convivem na mesma cadeia.
