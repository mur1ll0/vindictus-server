# Roteiro de testes no cliente — BB (cidade de Berbhe, história e fases)

Trilha do estudo `docs/future/na-content/02-berbhe-cidade-e-historia.md` (etapas BB-1 a BB-7). Tudo aqui é **hipótese** até o operador confirmar no cliente.

> Os testes desta trilha que ainda não são conteúdo do jogo entram na cópia de laboratório como **teste de laboratório** (`scripts/client/lab_tests.py`): conteúdo preparado numa pasta `lab-<nome>`, aplicado só na cópia que o pediu (`lab-backup/lab-tests.json`). A árvore do cliente do servidor nunca o aplica, então ele não entra em versão distribuída. O desvio do `client.dll` desta trilha (`scripts/client/patch_town_routing.py`) também está só na cópia de laboratório.

## BB-1 — O mapa de Berbhe carrega no motor 1.69

Resultado (21/12/2026, 18:25): **falhou** — o cliente fechou ao carregar `maps/t04.bsp` (`EXCEPTION_ACCESS_VIOLATION` em `engine.dll` `0x4210ff54`, leitura de modelo nulo no carregador de objetos estáticos).

Causa: o lump de objetos estáticos (`sprp`) do NA é versão 7, com entradas de 64 bytes; o motor 1.69 lê 60 bytes por entrada em qualquer versão (`engine.dll` `0x421b22b5`) e sai do passo a partir do segundo objeto. Correção: o preparador converte o lump para o formato do 1.69 (`stage_na_content.static_props_as_169`), validado nos mapas `3_15` e `3_19`, que existem nos dois clientes. Os 15 mapas de Donegal/Dullahan tinham o mesmo defeito e foram preparados de novo. O teste por troca do mapa de Malina foi retirado; o carregamento do mapa passa a ser conferido no BB-2.

## BB-2 — Berbhe como cidade própria, pelo barqueiro de Colhen

**O que mudou na cópia de laboratório:** Malina voltou ao normal. Berbhe é uma quarta cidade: bloco `berbe` em `scripts/section_data2.txt`, mapa `t04.bsp` convertido, comando de cliente `cc_enter_berbe_from_colhen` e código de região 4. **No servidor**, o barqueiro do cais de Colhen pergunta o destino ("Malina" ou "Berbhe"), com as falas do NA; a viagem a Berbhe tem os mesmos dois modos da de Malina (barco gratuito depois da espera, ou 2.000 de ouro para ir agora).

Pré-condição: jogo fechado antes de abrir; servidor no ar (`docker compose ps`, `game` saudável); personagem de nível 20 ou mais (o barqueiro já exigia) e 2.000 de ouro para o modo expresso.

1. Abrir pelo `.cache/play-client/start-lab.bat` e entrar com a personagem.
2. Em Colhen, ir ao cais e falar com o barqueiro → "Board Boat".
3. Escolher "Malina" → "End" (não viajar): só para ver que o ramo antigo continua igual.
4. Falar de novo → "Board Boat" → "Berbhe" → "Express" (2.000 de ouro) e aguardar os 3 segundos.
5. Em Berbhe, andar 2 ou 3 minutos (praça, cais, porta da estalagem). Fechar o jogo, abrir de novo e entrar com a mesma personagem.
6. Voltar a Colhen pelo NPC de viagem de Berbhe (no NA ele se chama "Shop"; fica no ponto de saída da cidade, a leste da torre do sino pela posição no mapa): entrar no ponto, "Go to Colhen" → "Express" (2.000 de ouro) e aguardar os 3 segundos.

- [ ] O barqueiro mostra a pergunta de destino com os botões "Malina", "Berbhe" e "Cancel", com texto (não o nome da chave).
- [ ] "Malina" leva às opções de sempre (barco gratuito, expresso, fim).
- [ ] "Berbhe" → "Express": o ouro é cobrado, a contagem aparece e o jogo carrega **Berbhe** (tela de carregamento e depois a cidade). Se o cliente fechar, **pare e relate** (hora; relatório em `Documents\Vindictus EU GM\Report Error`). Se nada acontecer depois da contagem, relatar também: significa que o comando novo não foi reconhecido.
- [ ] Os objetos do cenário aparecem no lugar (casas, barris, correntes, engrenagens, estátua). Relatar: objetos faltando em massa, modelos "ERROR" vermelhos, objetos fora do lugar ou girados.
- [ ] Texturas: relatar áreas roxas/xadrez ou pretas e onde ficam. Iluminação, céu, água e efeitos (tochas, velas, cordas) normais.
- [ ] Andar não trava nem atravessa o chão. Portas e prédios podem não fazer nada (esperado).
- [ ] Depois de fechar e abrir: a personagem entra em Berbhe (esperado), em Colhen ou em outro lugar; relatar qual.
- [ ] O NPC de viagem abre a conversa com texto (não o nome da chave) e os botões "Go to Colhen" e "End Conversation"; "Express" cobra o ouro e leva a **Colhen**. Relatar se o ponto não abrir conversa nenhuma (o prédio não foi reconhecido) ou se nada acontecer depois da contagem.
- [ ] Viagem a Malina de verdade (opcional): "Board Boat" → "Malina" → "Express" entra em Malina, como antes.

Limites conhecidos (não são defeito deste teste): sem NPCs em Berbhe e sem conversa; minimapa e mapa da cidade vazios; sem música e som ambiente; a estátua de Cichol sem relevo; os demais NPCs de Berbhe são da etapa BB-3; outros jogadores não aparecem em Berbhe. Se o NPC de viagem não funcionar, o comando abaixo põe em Colhen toda personagem que está em Berbhe.

Relato: para cada item, "ok" ou o que apareceu, com captura de tela da praça e do cais; a memória do jogo se der (Gerenciador de Tarefas → `Vindictus.exe`).

**Voltar a Colhen sem o NPC (jogo fechado):**

```powershell
docker compose exec -T postgres sh -c 'psql -U "$POSTGRES_USER" -d "$POSTGRES_DB" -c "UPDATE game_character_info SET region_code=0 WHERE region_code=4"'
```

**Desligar a trilha na cópia de laboratório e no servidor:**

```powershell
py -3.13 scripts/client/apply_lab_content_additions.py --client-copy .cache/play-client --apply --edits .cache/content-state/content-edits.json --no-lab-tests
```

```powershell
Remove-Item .cache/private-content/stage-imports/berbhe-town
```

```powershell
py -3.13 scripts/content/refresh_item_content.py --force
```

O primeiro comando tira a cidade da cópia; os outros dois devolvem ao barqueiro o diálogo antigo. O `client.dll` da cópia volta pelo backup `bin/client.dll.<hash>.pre-towns.bak`.

Resultado: pendente.
