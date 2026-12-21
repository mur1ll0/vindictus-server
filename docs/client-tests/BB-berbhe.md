# Roteiro de testes no cliente — BB (cidade de Berbhe, história e fases)

Trilha do estudo `docs/future/na-content/02-berbhe-cidade-e-historia.md` (etapas BB-1 a BB-7). Tudo aqui é **hipótese** até o operador confirmar no cliente.

> Os testes desta trilha que ainda não são conteúdo do jogo entram na cópia de laboratório como **teste de laboratório** (`scripts/client/lab_tests.py`): conteúdo preparado numa pasta `lab-<nome>`, aplicado só na cópia que o pediu (`lab-backup/lab-tests.json`). A árvore do cliente do servidor nunca o aplica, então ele não entra em versão distribuída.

## BB-1 — O mapa de Berbhe carrega no motor 1.69 (teste T1, sem código)

**O que o teste faz:** na cópia de laboratório, o bloco de Malina de `scripts/section_data2.txt` aponta para o mapa de Berbhe (`t04.bsp` do NA). A balsa de Colhen, em vez de Malina, entra em Berbhe. **Enquanto o teste estiver ligado, Malina não existe na cópia de laboratório.** Não há NPCs, prédios funcionais, minimapa, música nem viagem própria: isso é a etapa BB-2.

Pré-condição: teste ligado em 21/12/2026 (`lab-berbhe-town-map`: `t04.bsp` e 143 arquivos de que ele depende, 82 MB, com as texturas no padrão do projeto); jogo fechado antes de abrir; personagem de nível 20 ou mais (a balsa exige); servidor no ar (`docker compose ps`).

1. Abrir pelo `.cache/play-client/start-lab.bat` e entrar com a personagem.
2. Em Colhen, ir ao cais e falar com a balsa (o barqueiro que leva a Malina) → escolher a viagem.
3. Observar o carregamento e, se entrar, andar pela cidade por 2 ou 3 minutos (praça, cais, porta da estalagem).

- [ ] O mapa carrega e a personagem aparece dentro da cidade (lugar esperado: perto do cais/praça). Se o cliente fechar ou travar no carregamento, **pare e relate** (hora, mensagem; relatório em `Documents\Vindictus EU GM\Report Error`).
- [ ] Os objetos do cenário aparecem (casas, barris, correntes, engrenagens, estátua). Relatar: objetos faltando em massa, modelos "ERROR" vermelhos, objetos fora do lugar ou girados (seria o formato novo dos objetos estáticos lido errado).
- [ ] Texturas: relatar áreas roxas/xadrez ou pretas e onde ficam.
- [ ] Iluminação e céu normais; a água e os efeitos (tochas, velas, cordas) aparecem.
- [ ] Andar não trava nem atravessa o chão; as portas e gatilhos podem não fazer nada (esperado).
- [ ] Sair: fechar o jogo normalmente. Ao voltar, a personagem pode nascer em Malina/Berbhe ou em Colhen; relatar qual.

Limites conhecidos (não são defeito deste teste): sem NPCs e sem conversa; ícones e nomes do mapa são os de Malina; minimapa vazio; sem música e som ambiente (os arquivos ficam soltos e não foram copiados); a estátua de Cichol sem relevo (4 texturas com caminho escrito errado no material do NA); voltar para Colhen pode não funcionar pela balsa (use o relog ou o painel).

Relato: para cada item, "ok" ou o que apareceu, com captura de tela da praça e do cais; a memória do jogo se der (Gerenciador de Tarefas → `Vindictus.exe`).

**Desligar o teste (Malina volta ao normal):**

```powershell
py -3.13 scripts/client/apply_lab_content_additions.py --client-copy .cache/play-client --apply --edits .cache/content-state/content-edits.json --no-lab-tests
```

Ligar de novo: o mesmo comando com `--lab-test lab-berbhe-town-map` no lugar de `--no-lab-tests`. Refazer a preparação do zero: `py -3.13 scripts/client/stage_na_content.py --content lab-berbhe-town-map`.

Resultado: pendente.
