# Cliente, endereço e contas: evidências e limites

Estado atual em 2026-10-13: o operador confirmou login de lab169_a, configuração da segunda senha, tutorial local com Fiona/Tieve e abertura da tela de criação no cliente candidato. Check no perfil Murael foi confirmado no cliente com That name is available and can be used; Create ainda termina em Response from server Delayed na última tentativa de criação. Após o novo handler, o evento do prólogo foi persistido no PostgreSQL, mas o tutorial continua em cada tentativa de criação. O operador relata desconexão após OK no timeout; zero personagens foram criados. Veja [observação do prólogo](evidence/auth/character-prologue-client.json). Isso não comprova personagem persistido, seleção ou cidade. Veja [evidência sanitizada](evidence/auth/lab-frontend-client.json) e [frontend TCP restrito](lab-frontend-tcp.md). As seções estáticas abaixo descrevem a investigação inicial; o comando probe-frontend continua sendo apenas diagnóstico.

Verificação estática e preparação de cópia em 2026-10-10. Nenhum executável legado foi iniciado e nenhum arquivo original de cliente/servidor foi alterado nesta investigação.

## Qual cliente usar

O candidato para os primeiros testes de compatibilidade é `../Vindictus1.69EN/Vindictus EU/en-EU`. A pasta `../Client` tem os mesmos hashes SHA-256 para todos os nove arquivos comparados, inclusive `Vindictus.exe`, `bin/client.dll`, `bin/server.dll`, as duas DLLs em `bip`, os scripts de inicialização e as duas configurações comparadas. Isso prova equivalência desses arquivos; não prova equivalência de todos os recursos nem compatibilidade jogável com o servidor.

Os dois `start.bat`, linha 1, contêm:

```bat
start vindictus.exe -stage -dev -lang en-eu-x-gm -noupdate -threads 4
```

O nome da pasta sugere versão 1.69. `CurrentInfo.txt` informa data de compilação/distribuição de 2016-07-11. A versão de protocolo e o pareamento completo com os serviços ainda precisam de validação. Não usar um cliente atual como substituto presumidamente compatível.

O inventário reproduzível está em [evidence/client/inventory.json](evidence/client/inventory.json). Para gerá-lo novamente a partir da raiz deste projeto:

```powershell
py -3.13 scripts/client/inventory_client.py
```

O script abre os bancos SQLite com `mode=ro` e `PRAGMA query_only=ON`, compara hashes e registra strings com offsets; não executa nem modifica binários legados.

## Clientes de referência

Quatro instalações são usadas para comparar comportamento e arquivos. Todas são evidência somente leitura; nada é executado nem alterado nelas por scripts deste projeto.

| Caminho | O que é | Uso |
|---|---|---|
| `../Vindictus1.69EN/Vindictus EU/en-EU` | cliente 1.69 EN original (`CurrentInfo.txt` de 2016-07-11) | origem da cópia de laboratório |
| `.cache/play-client` | cópia completa do 1.69 EN preparada por `scripts/client/prepare_lab_client.py` (uma célula do banco SQLite do cliente alterada) | cliente usado nos testes contra este servidor |
| `C:\Windictus 2023` | cliente do servidor privado Windictus que o operador jogava (versão mais nova, `Windictus.exe` como launcher) | referência de comportamento e de arquivos do jogo funcionando; comparação de binários e recursos |
| `F:\Games\vindictus\hfsExtracted` e `.cache\bin_x64` | cliente NA oficial da Nexon, baixado pelo operador em 26/10/2026 (`CurrentInfo.txt` de 2026-10-15). **O jogo foi removido pelo operador (informado em 21/12/2026)**; restam os pacotes extraídos (`hfsExtracted`, com `sqlite\heroes.db3`), os DLLs de 64 bits (`.cache\bin_x64`, 48 arquivos) e o manifesto de atualização (`F:\Games\vindictus\patchdata`). Ficaram de fora, por estarem soltos na raiz do cliente e não nos pacotes: `sound/bgm` e `sound/ambient` (290 arquivos, 985 MiB), `media` (vídeos) e `bin` (DLLs de 32 bits). Se um deles for necessário, pedir ao operador para baixar o cliente de novo; detalhes em `docs/future/na-content/00-metodo-e-bloqueios.md`, seção 1 | fonte futura, via REA ou extração, dos arquivos das classes que faltam no 1.69 EN (por exemplo, Delia), sempre com uma decisão explícita antes de copiar algo para a cópia de laboratório |

Comparação de 23/10/2026 (tamanho e SHA-256 truncado):

| Arquivo | 1.69 EN e play-client | Windictus 2023 |
|---|---|---|
| `bin/engine.dll` | 11.237.760, `a3add9742f7fa03c` | 11.191.568, `a65917279827a00f` |
| `bin/client.dll` | 14.719.200, `b284ba719047556b` | 15.057.680, `747f89a7c5f8bac8` |
| `bin/server.dll` | 16.311.216, `d7727e182f6cdec1` | 16.334.608, `89d0e00a4f3e322d` |
| `bin/shaderapidx9.dll` | 4.527.616, `f13869d1ed1078db` | igual |
| `bin/materialsystem.dll` | 787.968, `fcf4de9a13cd1eba` | igual |
| pacotes `.hfs` | 2.683 | 3.598 (2.580 com o mesmo nome; 103 só no 1.69 EN; 1.018 só no Windictus) |

A cópia de laboratório é idêntica ao 1.69 EN nesses arquivos. O Windictus 2023 é outra versão do jogo; arquivos dele não devem ser copiados para o cliente de teste sem uma decisão explícita, porque o protocolo recuperado é o do 1.69 EN.

O `start.bat` do 1.69 EN e da cópia inicia com `-stage -dev` (modo desenvolvedor da engine Source). Isso é hipótese, ainda não testada, para o wireframe visto em props do Inn: o servidor não envia nada de renderização.

## Bancos de conteúdo de referência

Caminhos informados pelo operador em 23/10/2026 (todos somente leitura, relativos a `D:\PROJETOS\VindictusPrivate`). SHA-256 truncado em 12 dígitos.

| Nome | Caminho | Conteúdo | TitleGoalInfo |
|---|---|---|---|
| Client1 | `Client` | cliente (mesmos binários do 1.69 EN) | — |
| DB1 | `Client\sql\heroes.db3` | banco do cliente, `205ebffb85bd` | 482 metas, todas TargetCount 1 |
| DB2 | `ServidorVindictus\database\*.bak` | backups SQL Server (heroes, HeroesExcept, heroesLog, heroesMarketPlace, heroesRank, heroesShare), restaurados como `study_*` | — (dados de jogo; não têm tabelas de conteúdo) |
| Client2 | `Vindictus1.69EN\Vindictus EU\en-EU` | cliente 1.69 EN, origem de `.cache/play-client` | `sql\heroes.db3` igual ao DB1 |
| DB3 | `Vindictus1.69EN\mod db` | `heroes.db3` (`205ebffb85bd`, igual ao DB1) e `heroesContents.db3` (`fe0cf8bcef27`, igual ao do servidor) | todas TargetCount 1 |
| DB4 | `TutorialRagezone\TannakaBins + Server & Client DB\Server and Client DB (Unused)` | `client\sql\heroes.db3` (`c22ec7fe22f9`), `server\heroesContents.db3` (`f371faf5e7b7`) e `hfs\286FE9924483F382029EF68BA6C260B3C2563BF9.hfs` (banco dentro de HFS) | 440 de 482 com TargetCount > 1 |
| DB5 | `TutorialRagezone\DB` | `client\sql\heroes.db3` (`c22ec7fe22f9`, igual ao DB4), `server\heroesContents.db3` (`5d367666fd00`), `server\Free Beauty Shop for EU\heroesContents.db3` (`7d85486d6b50`) e `DB in hfs\286FE9924483F382029EF68BA6C260B3C2563BF9.hfs` | 440 de 482 com TargetCount > 1 |
| servidor | `ServidorVindictus\Server\zh-tw-x-gm\Bin\heroesContents.db3` | conteúdo usado pelos exportadores deste projeto, `fe0cf8bcef27` | todas TargetCount 1 |

Achado de 23/10/2026: o conteúdo do servidor, o banco do cliente 1.69 EN e o `mod db` têm as 482 metas de título com TargetCount 1 (conteúdo modificado). Os bancos do TutorialRagezone (DB4 e DB5) têm as contagens originais: aranha com chute 50, chute 25, agarrão 10/100/300/1000. A única diferença em `TitleGoalInfo` entre o servidor e o DB5 são 440 valores de TargetCount; IDs, títulos, Target, IsPositive, IsParty e todo o `TitleInfo` são iguais. Os dados de jogo herdados (`study_heroes`) batem com as contagens originais: progresso 51 sem aquisição nas metas de 100/300/1000, e progresso até 8 na meta de 50 com só 2 de 49 personagens com o título.

## Endereço IP do servidor: bootstrap recuperado

A inspeção estática recuperou dois endereços distintos. Em `sql/heroes.db3`, a linha `FeatureMatrix.EndPoints` da coluna `EN-EU-X-GM` aponta para `http://192.168.0.200/en-EU-x-GM/EndPoint.txt`. Esse é o servidor HTTP que publica a lista. No disco VMDK do pacote, o arquivo `xampp/htdocs/en-eu-x-gm/EndPoint.txt` contém o endereço de jogo `192.168.50.227:27015` dentro da árvore KeyValues `Address / Vindictus Test / IP`. São valores antigos e inconsistentes entre si; ambos precisam ser ajustados para o laboratório.

A rotina nativa de `engine.dll` consulta `EndPoints`, usa WinINet para buscar o texto e lê `IP`, `platform_server_code` e `localized_name`. A evidência inclui SHA256, offsets, disassembly e arquivo extraído em [evidence/client/endpoint-static.json](evidence/client/endpoint-static.json). A extração do VMDK usa 7-Zip sem iniciar a VM. O SQLite `hfs_extracted/sqlite/heroes.db3` contém URL oficial diferente; a precedência do override `sql/` sobre os arquivos HFS ainda precisa de validação durante a execução.

O frontend legado usa TCP27015 (`ServiceCore.dll.config:50` e `FrontendServicePool.cs:92`). O Rust atual oferece HTTP operacional8080 e um comando diagnóstico loopback probe-frontend na TCP27015. Esse comando só envia bootstrap e recusa o login; ainda não implementa o frontend completo do jogo. Nenhuma dessas verificações afirma que o cliente já consegue conectar ou autenticar.

### Preparar uma cópia do cliente

Use uma cópia completa de `../Vindictus1.69EN/Vindictus EU/en-EU` em `.cache/play-client`, com `sql/heroes.db3` preservado. A ferramenta recusa os diretórios originais e hard links para o banco original. Ela altera uma única célula, cria backup SQLite consistente e gera o arquivo HTTP:

```powershell
# Dry-run: somente apresenta as alterações planejadas.
py -3.13 scripts/client/prepare_lab_client.py --client-copy .cache/play-client --web-root .cache/client-bootstrap --bootstrap-base-url http://127.0.0.1:8081 --game-host 127.0.0.1 --game-port 27015
# Aplicar à cópia com backup antes da alteração.
py -3.13 scripts/client/prepare_lab_client.py --client-copy .cache/play-client --web-root .cache/client-bootstrap --bootstrap-base-url http://127.0.0.1:8081 --game-host 127.0.0.1 --game-port 27015 --apply
# Publicar a lista localmente em outra janela/terminal durante o teste.
py -3.13 -m http.server 8081 --bind 127.0.0.1 --directory .cache/client-bootstrap
```

Para um cliente em outra máquina, substitua o host HTTP e o host de jogo pelo IPv4 do servidor na rede local e publique o HTTP naquele endereço. A porta HTTP da lista e a TCP do jogo têm funções distintas. Só publicar `EndPoint.txt` não cria o frontend nem os serviços de batalha.

A mudança foi executada sobre uma cópia isolada do SQLite real em `.cache/client-lab` e testada com sete testes de preservação. O hash original permaneceu idêntico; [preparation.json](evidence/client/preparation.json) registra a prova. Esse diretório contém somente o banco copiado para testar o preparador, não um cliente completo. A aceitação durante a execução do cliente permanece pendente.

Os `.cfg` originais usam uma codificação XOR recuperada; não devem ser sobrescritos com texto simples. `start.bat` mantém o comando já existente `-stage -dev -lang en-eu-x-gm -noupdate -threads 4`. Não foi inventado um parâmetro `-ip`, `-port` ou `+connect` para login.

## Como o legado cria contas

A autenticação inicial é baseada em um **passport/sessão**. `legacy/decompiled/ServiceCore-be65d59d2385/ServiceCore.EndPointNetwork/UserLoginMessage.cs:8` declara `Passport`; o mesmo contrato contém endereço local, MachineID, NexonID, UpToDateInfo e CheckSum. Não é o contrato de uma API HTTP de cadastro com usuário e senha.

Em `legacy/decompiled/FrontendServiceCore-6be475728091/FrontendServiceCore.States/Initial.cs:28`, o frontend recebe `UserLoginMessage` e entra em `PassportCheck` na linha 45. O caminho normal de `PassportCheck.cs:260` solicita `CheckPassport` ao LoginService, que valida a sessão e também tem verificações de versão em `LoginServiceCore.Processor/CheckPassportProcessor.cs:132` e linha 140.

Existe um modo de laboratório já presente nos binários, condicionado ao feature flag `NGM_disable` (`PassportCheck.cs:146`). Nesse caminho, um passport não vazio vira `NexonID` (limitado a 24 caracteres), e o identificador numérico é calculado com `passport.ToLower().GetHashCode()` (`PassportCheck.cs:209` e linha 214). O flag vale `1` nas colunas `EN-EU-X-GM` e `ZH-TW-X-GM` tanto no SQLite do cliente quanto no `heroesContents.db3` do servidor, conforme o inventário. A cultura, a versão do runtime, a arquitetura e o comportamento exato desse hash precisam ser tratados como compatibilidade, não substituídos por um hash Rust arbitrário.

Depois que a autenticação encaminha `UserLogin`, `legacy/decompiled/LoginServiceCore-1600fb4b593d/LoginServiceCore.Processor/UserLoginProcessor.cs:75` procura o nome em `dbo.[User]`. Se ele não existe, as linhas 101 a 115 constroem e inserem o registro com o identificador de sessão. Isso é **provisionamento de um usuário do jogo após autenticação**, não evidência de senha local ou de cadastro independente. O modelo `LoginServiceCore/User.cs:7` mapeia `dbo.[User]`; `SecondPassword` é um campo distinto e não comprova autenticação primária com senha.

Também existe `TryCheckDeveloperPassport` (`LoginServiceCore/LoginService.cs:198`), mas `EnableDeveloperPassport` está `False` no arquivo original `ServiceCore.dll.config:260`. Não foi ativado nem usado. O comportamento de laboratório não deve ser promovido a serviço público.

## Contas da base Rust

O comando de provisionamento da base Rust é:

```text
vindictus-server create-account --username estudante --password-stdin
```

Ele exige uma senha pela entrada padrão e armazena uma conta no esquema independente do PostgreSQL. As migrações devem estar aplicadas. Em PowerShell7, use o helper que solicita a senha sem exibi-la e a envia ao CLI por stdin:

```powershell
pwsh -File scripts/dev/create-account.ps1 -Username estudante
```

**Essa conta ainda não permite entrar no cliente Vindictus.** Falta implementar e validar o adaptador entre autenticação local, passport do laboratório, identificadores legados, frontend TCP e sessão do jogo. Criar uma linha manualmente em `dbo.[User]` também não resolve os serviços e contratos ausentes.

## Critérios para marcar compatibilidade como concluída

- [x] Comparação dos executáveis e scripts dos dois candidatos, registrada por SHA-256.
- [x] Leitura somente leitura das tabelas e flags relevantes dos SQLite legados.
- [x] Fluxo estático de criação de usuário e handshake inicial recuperado dos assemblies .NET.
- [x] Formato e origem estáticos recuperados; preparador testado em cópia SQLite com backup. Aceitação no jogo ainda pendente.
- [x] Framing, ISAAC, transporte cifrado e payload UserLogin comparados com fixtures C# recuperadas. Negociação e sessão reais ainda pendentes.
- [ ] Login local com falhas controladas, sem conceder permissões privilegiadas por padrão.
- [ ] Criação/listagem de personagens e sessão de jogo verificadas.
- [ ] Entrada em batalha e persistência após reconexão verificadas.

## Teste técnico disponível agora
O serviço operacional em Docker pode ser testado por /health/ready e /capabilities em http://127.0.0.1:8080. O segundo continua informando game_client_compatible=false e game_authentication_available=false.

Para diagnóstico de rede no próprio host, sem autenticação:
    cargo run --locked -- probe-frontend --bind 127.0.0.1:27015

O endereço de jogo da cópia preparada pode apontar para127.0.0.1:27015 durante futura investigação de handshake. A ferramenta emite bootstrap e rejeita logins com Reason13/PermissionFailed; não existe cenário de jogo aceito. Essa porta não é publicada pelo Compose e o probe não aceita bindings para outras máquinas. O envelope categoria0 de UserLogin foi recuperado e testado contra Framework x86/x64 e sockets reais (M11.6; [contrato](login-ingress.md)). Demais tipos polimórficos, ligação à sessão e aceitação pelo cliente continuam pendentes. Use o cliente legado fornecido como candidato, não um cliente atual presumidamente compatível.

Prioridade intermediária atual: login → seleção → cidade/movimento básicos. Consulte [caminho mínimo e bloqueios](client-minimum-path.md); isso não conclui a migração completa nem o aceite de batalha/recompensas.

## Execução da cópia em 2026-10-12

A cópia completa .cache/play-client abriu a tela inicial, confirmada pelo operador. EndPoint.txt foi buscado com HTTP200 e as duas tentativas sintéticas em SERVER1 chegaram ao probe como LoginRefused; o cliente apresentou “The Client/Server detected some issues with the connection.” O diagnóstico envia recusa13 deliberadamente. Isso comprova ingresso no laboratório preparado, sem autenticação, criação/seleção ou cidade. A precedência geral de todas as fontes de configuração não foi isolada.

O diálogo Bad image de Mss32.dll foi resolvido somente na cópia. A DLL das pastas originais não tinha cabeçalhos MZ/PE; a entrada en-EU/Mss32.dll da distribuição split fornecida foi recuperada de Vindictus.z03 (disk3, offset1544037482, deflate174720→374272bytes), validada pelo CRC32b67c7f6c e PE x86. Backup da DLL copiada foi mantido; hashes originais permaneceram iguais. Nenhum binário ou asset foi incluído no Git. [runtime-ingress.json](evidence/client/runtime-ingress.json) contém apenas hashes/contagens e observações. A captura automatizada da janela falhou; as observações de tela são do operador.

Pode manter o cliente na tela de login enquanto o servidor é implementado. Uma nova tentativa será útil depois de substituir a recusa diagnóstica por um fluxo recuperado e verificado; repetir agora produz a mesma recusa. Reinicie quando houver alteração na cópia/configuração de bootstrap.


M13.3d.2b: o [servidor TCP de laboratório](lab-frontend-tcp.md) substitui a recusa diagnóstica no runtime preparado. O iniciador e endpoint foram verificados; o operador confirmou login, registro da segunda senha e tela de criação após tutorial local/Tieve. Criação/seleção/cidade não estão implementadas.

Check do nome Murael foi confirmado pelo operador no candidato1.69EN (That name is available and can be used). M15.1b.1 preserva as coleções de criação e MySettings; a transação base seguinte foi verificada no escopo interno restrito. O botãoCreate ainda não foi ligado ao fluxo completo e o último erro observado foi Server response delayed. Aparência/itens/habilidades/Summary, seleção/PlayerLoader e cidade/movimento continuam pendentes; não há compatibilidade completa declarada.

M15.1b.2e.10a preserva os estados de títulos/MicroPlay/missões e valida a projeção da aparência do lobby contra o original. Gate e import/replay/restart passaram; nenhum novo teste do cliente ocorreu. O Create continua indisponível até integrar grants/logs/journal,efeitos de abertura/fechamento,Summary/lista e lifecycle. A próxima tentativa deve aguardar essa integração; seleção/cidade/movimento ainda pendentes.

M15.1b.2e.10b.1 verifica o armazenamento dos defaults e as tentativas independentes de logs Skill/Title. Os callbacks completos e a ligação ao Create ainda faltam. Nenhum teste novo do cliente ou nova compatibilidade foi declarado.

M15.1b.2e.10b.2 preserva os dois contadores de journal e verifica a gravação de CustomizeCharacter. ItemLog/ItemLedger e a integração completa do initializer/Summary/lifecycle ainda bloqueiam Create. Nenhum novo teste do cliente; seleção/cidade/movimento continuam pendentes.

M15.1b.2e.10b.3 verifica as projeções e a persistência dos logs ItemLog/ItemLedger. A emissão real durante GiveItem/SaveWithoutSync e a integração do initializer/Summary/lifecycle ainda bloqueiam Create. Nenhum novo teste do cliente; seleção/cidade/movimento continuam pendentes.

M15.1b.2e.10b.4 coordena internamente inventário→logs→ledgers e preserva o estado compartilhado,com prova de conta candidata vazia. Aparência/callbacks/LoginLogout/Summary/lifecycle ainda bloqueiam Create. Nenhum novo teste do cliente;seleção/cidade/movimento permanecem pendentes.

M15.1b.2e.10b.5 liga internamente inventário/logs/ledgers à preparação e gravação da aparência da primeira Fiona. Gate e Docker/restart passaram; callbacks,fechamento ItemProxy,LoginLogout/Summary/lifecycle/TCP Create ainda pendentes. Sem novo teste do cliente;Create,seleção/cidade/movimento continuam indisponíveis.

M15.1b.2e.10b.6 verifica argumentos privados/cache de habilidades e hooks por habilidade antes do Submit. Efeitos completos Stat/AP/observables/títulos,initializer/Summary/lifecycle/TCP Create pendentes. Sem teste novo do cliente;Create,seleção/cidade/movimento indisponíveis.

M15.1b.2e.10b.7 verifica transições AP em memória e política APMax privada,sem gravar fora do Submit. Stats/multicast/observables/títulos e initializer/Summary/lifecycle/TCP Create pendentes. Sem teste novo do cliente;Create,seleção/cidade/movimento indisponíveis.

M15.1b.2e.10b.8: fórmulas de stats,ramo de equipamentos vazios e ordem interna INT/AP/observables verificados em Framework x86/x64. Perfil privado real também difere por arquitetura; vincular o serviço original antes de integrar. Sem frontend novo/teste cliente;Create continua indisponível. Faltam peso/multicast/títulos/Submit,initializer e Summary/lifecycle/TCPCreate antes de criação/seleção/cidade/movimento.

M15.1b.2e.10b.9: carga base real e kernel de Gear vazio verificados contra Framework x86/x64. Proxima integracao usa Framework48-x64 como alvo explicito medido;bitness original permanece desconhecido e pendente para paridade completa. Ainda faltam multicast/titulos/AP/Submit,initializer e Summary/lifecycle/TCPCreate;sem teste novo de cliente ou mudanca no frontend. Create,selecao,cidade/movimento continuam indisponiveis.

M15.1b.2e.10b.10: efeitos de equipamentos/maestrias recuperados contra640 cenarios Framework48-x64; nao e loader nem Create. O inventario inicial exige projecao real de Gear/slots/set bonus antes de integrar carga/stats/callbacks/AP/Submit. Summary/lifecycle/TCPCreate e teste real de criacao/relogin,selecao,cidade/movimento seguem pendentes. Frontend nativo nao substituido; nenhum novo teste de cliente.

M15.1b.2e.10b.11: corrigida a inferencia do lote anterior: cinco itens equippable ficam na bolsa,PartNULL;Gear inicial emite20placeholders/12mapas. Projecao e bonus inicial ligados a customization e comparados ao legado;nao e callback/actor/TCPCreate. Loader geral Gear/sets removido do caminho critico desse MVP. Faltam callbacks/stats/AP/Submit,fechamento ItemProxy,Summary/lifecycle/TCPCreate e aceite real de criacao/relogin,selecao,cidade/movimento. Sem frontend novo/testecliente.

M15.1b.2e.10b.12: multicast interno de skills por-log/pre-Submit validado contra256cenarios porFrameworkx86/x64;erro/replay verificados em PostgreSQL isolado. Corrigida a ordem:SaveWithoutSync nao atualiza stats. Actor/AP/observables concretos e mesmo Submit,ItemProxy/failures,Summary/lifecycle/TCPCreate e teste real seguem pendentes. Frontend nativo nao substituido;Create,selecao,cidade/movimento continuam indisponiveis.

M15.1b.2e.10b.13: fase interna de skills com runtime concreto detached/unloaded,APsemalteracao/callbacks concluido e transacao verificada;replay fresh recusado. Guards completos comparados ao Framework e perfilprivadovinculado. Ainda faltam initializer/Join/Login/titulos/status/ItemProxy,Summary/lifecycle/TCPCreate antes de testar Create,selecao,cidade/movimento. Nenhum novo frontend ou teste de cliente nesta etapa.

M15.1b.2e.10b.14: prefixo interno MissionBook/titulos iniciais/stats/SP composto e verificado,com falhas/commits na ordem recuperada. Ainda faltam demais construtores/Join/Login/ItemProxy,Summary/lifecycle/TCPCreate. Nenhum novo teste do cliente;Create,selecao,cidade/movimento continuam indisponiveis.

M15.1b.2e.10b.15: carga interna CostumeManager ligada ao prefixo opaco,com contexto/mapas e ausencia de Save/identidade verificados. Ainda faltam Vocation/demais construtores/Join/Login/ItemProxy,Summary/lifecycle/TCPCreate. Nenhum novo testecliente;Create,selecao,cidade/movimento indisponiveis.

M15.1b.2e.10b.16: Vocation/VocationSkill preservados no schema 25 e construtor inicial com ausencia comprovada vinculado ao estado de Costume. Restam os demais construtores, Join/Login/ItemProxy, Summary/lifecycle e TCP Create. Nao houve novo teste do cliente; criacao persistente, selecao e cidade/movimento continuam indisponiveis.

M15.1b.2e.10b.17: contexto inicial Whisper/Guild composto apos Vocation no ramo InGameGuild ativo. Sem novo teste do cliente; ainda faltam demais construtores, Join/Login/ItemProxy/Summary/lifecycle/TCP Create. Criacao persistente, selecao e cidade/movimento continuam indisponiveis.

M15.1b.2e.10b.18a: StatusEffect preservado integralmente no schema26 e guard de ausencia sob lock verificado. Construtor/Save/clock/profiling e TownCampfire ainda pendentes. Nenhum novo teste do cliente; Create,selecao,cidade/movimento indisponiveis.

M15.1b.2e.10b.18b: StatusEffect vazio/UTC/Save e TownCampfire internos compostos apos Social,comparados ao Framework. Sem novo frontend ou testecliente;restam Attendance/demais construtores/Join/Login/ItemProxy/Summary/lifecycle/TCPCreate. Criacao persistente,selecao,cidade/movimento continuam indisponiveis.

M15.1b.2e.10b.19: Attendance inicial composto apos Status/TownCampfire no ramo primeira personagem/evento expirado,com consulta UserInfo e clock/parse/catches validados. Restam Roulette/Marble/Captcha,Join/Login/ItemProxy/Summary/lifecycle/TCPCreate. Nenhum novo frontend/testecliente;Create,selecao,cidade/movimento indisponiveis.

M15.1b.2e.10b.20: Roulette/Marble de instancia compostos apos Attendance,com MarbleLog independente e falhas/identidade preservadas. Restam Captcha e fechamento do construtor,Join/Login/ItemProxy/Summary/lifecycle/TCPCreate. Nenhum novo frontend/testecliente;Create,selecao,cidade/movimento indisponiveis.

M15.1b.2e.10b.21a: schema27 preserva UserCaptcha integral e comprova ausencia do candidato sob lock e apos reinicio. Construtor Captcha/Join/Login/ItemProxy/Summary/TCPCreate continuam pendentes. Nenhum novo frontend/testecliente;criacao,selecao e cidade/movimento indisponiveis.

M15.1b.2e.10b.21b: Captcha inicial e Save/logout vazio recuperados e comparados ao Framework. Nenhum frontend novo/testecliente;restam fechamento do construtor,Join/Login/ItemProxy/Summary/lifecycle/TCPCreate e aceite real. Create/relogin de personagem,selecao e cidade/movimento indisponiveis.

M15.1b.2e.10b.22a: schema28 permite verificar as linhas sinteticas de Captcha gravadas no logout sem enfraquecer os24registros importados. Gate358Rust/194PG executados/41Python e Docker/reinicio/nove preservacoes passaram. Fonte inalterada,candidato ausente,native0 no volume normal. A ordem restante de Create/Join/lista esta em [create-activation.md](create-activation.md). Nenhum novo testecliente ou frontend;Create continua indisponivel.

M15.1b.2e.10b.22b: [root e inicio do Join](first-root-join.md) verificados internamente:guard transfer0/8campos,composicao inicial,LastCID e MicroPlay. Gate363Rust/202PG executados/41Python e Docker/reinicio/dez verificacoes de preservacao passaram. Nenhum novo frontend ou testecliente. Create,personagem persistido/relogin,selecao,cidade e movimento continuam pendentes.

M15.1b.2e.10b.22c: [Attendance e titulos iniciais](initial-title-runtime.md) verificados no backend:370Rust/210PG nativos/44Python,Docker/reinicio e11preservacoes. Nenhum novo teste do cliente. Create,relogin,selecao,cidade e movimento continuam pendentes.

M15.1b.2e.10b.22d: [associacoes do inventario inicial](item-loader-state.md) preservadas eGear inicial admitido somente com provedores comprovados vazios. Gate372Rust/216PGnativos/44Python,Docker/restart e12preservacoes passaram. Nenhum novo frontend/testecliente;Create,relogin,selecao,cidade e movimento continuam pendentes.

M15.1b.2e.10b.22e: [prefixo inicial ItemOwner](initial-item-bootstrap.md) composto ate receitas,antes Active/mail. 373 Rust;222 PostgreSQL nativos isolados,zero ignorados;44 Python;zero falhas/avisos. Docker locked/schema31/readiness/conta/duplicata/nonroot/restart e12preservacoes passaram. Nenhum novo frontend/testecliente;Create/relogin/selecao/cidade/movimento continuam pendentes.

M15.1b.2e.10b.22f.1:[Mail preservado e consulta negativa validada](mail-reference.md). 375 Rust;227 PostgreSQL nativos isolados,zero ignorados;44 Python;zero falhas/avisos. Docker locked/schema32/readiness/conta/duplicata/nonroot/restart e13preservacoes passaram. Scheduler/carga restante doItemOwner eCreate ainda pendentes;nenhum novo testecliente ou compatibilidade declarada.

M15.1c.1: [Create mínimo de laboratório](minimum-character-create.md) verificado no gate (376 Rust, 233 PostgreSQL nativos, 44 Python) e confirmado pelo operador no cliente candidato 1.69 EN ([evidência sanitizada](evidence/auth/minimum-character-create.json)): criação da primeira Fiona persistiu 1 personagem inicializado, 23 slots de aparência, 2 habilidades e 11 itens, retornando `CharacterListMessage` (479) preenchida no lobby. Ao clicar para entrar na cidade, o cliente enviou `SelectCharacterMessage` (categoria 481), ainda sem handler, permanecendo em `Entering the game with your selected character...` até `Response from server delayed`. Seleção, entrada na cidade e movimento são o escopo da próxima etapa (M15.1c.2).

M15.1c.2 (em andamento): oracle diferencial `.NET Framework 4.8` (`x86`/`x64`, `189` casos de fio, `8` mapas `.dat`, `400` vizinhanças de partição e `8` passos de `Channel`), codecs das 14 mensagens (`src/protocol/minimum_map.rs`), framing sem cifra (`PlainReceiver` em `src/protocol/transport.rs`), domínio de partição/canal (`src/domain/map_partition.rs`) e helpers de atributos/skills (`src/domain/character_stats.rs`, `src/domain/skill_runtime.rs`) implementados e verificados em `tests/minimum_map.rs` (2/2 PASS). Restam os módulos de infraestrutura (`minimum_selection.rs` e `channel_server.rs`), ligação em `lab_frontend.rs` / `main.rs`, testes integrados PostgreSQL + TCP e ativação do listener de canal (`127.0.0.1:27003`) para teste no cliente.

M15.1c.2 (backend e ativação): seleção mínima transacional e canal TCP sem cifra implementados; gate único 378 Rust/235 PostgreSQL/44 Python, zero falhas/avisos. HTTP8081/frontend27015/canal27003 ativos em loopback, oito mapas conferidos com o oracle e Fiona preservada (1 inicializado/23 costumes/2 skills/11 itens). **Aceite de seleção/entrada/cidade/movimento no cliente 1.69 EN ainda pendente do operador**, solicitado via `.cache/play-client/start.bat`; commit local após confirmação. Evidência: [minimum-character-selection.json](evidence/auth/minimum-character-selection.json). Serviços opcionais adiados e M01–M24 não concluídos.

M15.1c.2 — correção de login após teste real: operador observou Access Violation antes da seleção. Corrigido CharacterList479 que enviava uma Fiona sem LoginPartyState: vetor agora [0], alinhado à lista, conforme o legado. Duas regressões falham antes e passam após; 8 PostgreSQL/TCP + 2 mapa e gate378Rust/235PG/44Python aprovados,zero falhas/avisos. Runtime corrigido ativo; novo aceite de login/seleção/cidade/movimento pendente. [Evidência sanitizada](evidence/auth/minimum-login-crash.json); sem alterações no cliente ou nos dados da Fiona.

M15.1c.2 — operador confirmou login após correção do vetor de estados. Corrigida a desconexão seguinte na seleção: stats passam a usar a arquitetura explícita do frontend (x64), independentemente da política de corpo; DEX18/DEF9 testados no TCP completo. Regresso antes falha por EOF e depois passa; 8PG/TCP+2mapa e gate378Rust/235PG/44Python,zero falhas/avisos. Runtime corrigido ativo, Fiona preservada; novo aceite de cidade/movimento pendente. [Evidência](evidence/auth/minimum-selection-arithmetic.json).

M15.1c.2 — operador confirmou seleção/carregamento após aritmética x64, mas cliente carregou lobby_event e ficou preso. LoginOk mínimo enviava UserCare CareUser/Promise (0/0); corrigido para Nothing (-1/-1), conforme construtor/enums originais. Regressão TCP falha antes (0 vs -1) e passa após; 8PG/TCP+2mapa e gate378Rust/235PG/44Python,zero falhas/avisos. Runtime reiniciado e Fiona preservada; novo aceite real de cidade/movimento pendente, sem commit. [Evidência](evidence/auth/minimum-inactive-user-care.json).

M15.1c.2 — aceite real do operador em 20/10/2026: seleção, entrada na cidade e movimento funcionaram após UserCare=-1/-1. Commit local autorizado, sem push. Inventário ainda em Downloading data e equipamento não visível, portanto esses recursos não estão aceitos. Próximo: integração do inventário/equipamento, sem duplicar os 11 itens. [Roteiro PvE e prioridades](playable-game-roadmap.md). Workflow GitHub de push/PR removido a pedido; verificação local mantida.

M15.1c.3/P0-01 — snapshot inicial InventoryInfo468 e QueryInventory529 implementados para a Fiona mínima preservada, sem novas entregas/mutações. Oracle48casos Frameworkx86=x64, foco10PG/TCP+12Rust+5Python; gate 381Rust/237PG/45Python,zero falhas/avisos. Preflight readonly com11IDs reais/3abas; runtime atualizado e Fiona preservada. Aceite real de abertura do inventário/itens/relogin pendente. Equipar/desequipar ainda P0-02. [Evidência](evidence/auth/minimum-inventory-runtime.json).

M15.1c.3/P0-01 — aceite real em 20/10/2026: operador confirmou entrada, inventário aberto e equipamentos iniciais na bolsa. Reabertura/relogin não confirmados separadamente. Premium Open foi erro de digitação do identificador, confirmado pelo operador; login sem alteração. Próximo P0-02 equipar/desequipar e equipamento persistido. [Evidência](evidence/auth/minimum-inventory-runtime.json).

P0-02a — codecs EquipItem457/EquipmentInfo458 e kernel de slots verificados contra métodos/serializer Framework recuperados, com dependências instrumentadas:128sequências/90casoswire por arquitetura. Gate385Rust/237PG/45Python,zero falhas/avisos. Sem handler de mutação, persistência ou aceite real de equipar; inventário aceito d2fc604 permanece ativo. Próximo: loader de Gear vestido/requisitos/carga/aparência e transação completa antes de testar no cliente. [Evidência](evidence/auth/minimum-equipment-foundation.json).
