# Roteiro de testes no cliente — N95 (conteúdo do NA até o nível 95)

Trilha paralela `docs/future/na-content/01-nivel-95-dullahan.md` (etapas N95-1 a N95-9). Primeiro corte pelo caminho A: os chefes que o 1.69 não tem nascem sobre a classe nativa `CNPC_NormalMonster` (`scripts/client/patch_npc_entities.py`), com os golpes do `npc_variations.txt` e da tabela de ações, **sem** as mecânicas próprias do NA. Tudo neste roteiro é **hipótese** até o operador confirmar.

## Entradas

### N95-2a — Eochaid nasce e luta no `3_19` (checkpoint do método)
Pré-condição: `server.dll` da cópia com o patch de entidades (`3873faf6…`; *backup* `server.dll.5f0429365ee0ccd1.pre-npc.bak`); perfil `npc-scripts.json` reexportado com o setor 15100 e o `game` reiniciado; personagem de nível ≥ 80 (painel → Personagens → progressão).
- [ ] Quadro do barco, região "Lochlann Plains" (`QuestSet` 34) → a fase "Agony and Despair" (`quest_s3_ep5_eochaid`) aparece e entra.
- [ ] O mapa `3_19` carrega (a cena de abertura do próprio mapa pode tocar; o Eochaid da cena é a mesma entidade nova).
- [ ] Ao chegar à arena, o Eochaid nasce com o modelo dele, barra de vida e nome "Infected Eochaid".
- [ ] Ele anda, ataca (investida, golpe frontal, combo, salto para trás) e recebe dano; não fica em pose T.
- [ ] Ao morrer, a fase termina com a tela de recompensa; caem materiais `etc_eochaid_*` (presa, crina, garra, cauda).
- [ ] Relogar → os materiais continuam no inventário.
Limites conhecidos: sem montaria, escalada, balistas e ponto fraco (classe substituta); os objetivos de bônus `weakpoint_break` e `armorbroken` podem não disparar. Se o cliente fechar ao nascer o chefe, guardar o relatório de `Documents\Vindictus EU GM\Report Error` e parar aqui.

### N95-2b — Drops do Lugh (`quest_s3_ep4_lughlamhfada`)
Pré-condição: a mesma do N95-2a (perfil reexportado), personagem de nível ≥ 80.
- [ ] Completar a raid do Lugh → caem peças de combinação `combine_*_lv90_lughlamhfada_*` e materiais `etc_lughlamhfada_*` (antes não caía nada).
- [ ] Relogar → os itens continuam.
Limites conhecidos: pesos copiados da Regina (molde do 1.69); o Combine Craft (B3 item 5) ainda não transforma as peças em arma.

### N95-5a — Teto de nível 95
Pré-condição: perfil reexportado (`MaxLevel` 95, `LevelUpExpInfo` 90–94 ligadas pelo `stage_additions.json`), `game` reiniciado; cópia do cliente com o `heroes.db3` aplicado (`apply_lab_content_additions.py --apply`); personagem de nível 90 (painel → progressão).
- [ ] A barra de experiência no nível 90 deixa de estar travada; completar uma missão → sobe para 91 (EXP exigida 15.603.870 no 90).
- [ ] Relogar → nível 91 e EXP preservados.
- [ ] (Opcional) Painel → progressão até 95 → o nível 95 fica sem barra de EXP (teto).
Limites conhecidos: 23 ranks de habilidade com `LevelConstraint` entre 91 e 95 passam a ser aprendíveis no nível correspondente (dados do próprio 1.69).
