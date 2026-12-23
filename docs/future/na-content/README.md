# Conteúdo do NA que falta no 1.69: documentos de migração futura

Pasta criada em 09/11/2026 a pedido do operador. Cada documento cobre um conteúdo do cliente NA (`F:\Games\vindictus`) que o cliente e o servidor 1.69 não têm, com o que copiar, o que converter e o que escrever. Nada aqui foi implementado.

- Comece por [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md): fontes, formatos, conversões, ferramentas do projeto e os bloqueios comuns.
- A análise pedida do nível 95 está em [01-nivel-95-dullahan.md](01-nivel-95-dullahan.md).
- O estudo de viabilidade da cidade de Berbhe, da história S3E04–S3E07 e das fases está em [02-berbhe-cidade-e-historia.md](02-berbhe-cidade-e-historia.md).
- A meta atual do operador (22/12/2026: todas as batalhas até o nível 95; nível 100 e 105 registrados para depois) e a ordem de trabalho estão em [03-meta-ate-o-nivel-95.md](03-meta-ate-o-nivel-95.md).
- O passo a passo de uma faixa de nível, com as conferências e os defeitos já pagos no nível 95 (base da próxima faixa e da futura skill), está em [04-guia-de-migracao-de-nivel.md](04-guia-de-migracao-de-nivel.md). Os recursos nativos que o 1.69 não tem (gancho, Abominação) e o que espera por eles: [05-recursos-nativos.md](05-recursos-nativos.md).
- Os sistemas do NA que o 1.69 não lê (349 tabelas) estão em [sistemas-tabelas-do-na.md](sistemas-tabelas-do-na.md).
- Classes novas (o NA tem 28) não entram aqui: seguem [../new-classes.md](../new-classes.md), [../miri-class-port.md](../miri-class-port.md) e a skill `new-class-port`.
- Os demais documentos são gerados por `scripts/reverse/na_content_inventory.py` a partir do catálogo `scripts/reverse/na_content_catalog.py`; para atualizar, rode o script de novo.

## Temporada 3 (continuação do que o 1.69 tem)

| Conteúdo | Nível | Fases | Classes nativas que faltam | Mapas novos | Arquivos que faltam | MiB (arquivos + mapas) |
|---|---|---|---|---|---|---|
| [S3 EP5 — cume de Ben Chenner: Eochaid e Morbus](s3-ep5-ben-chenner-eochaid.md) | 90 | 6 | `npc_eochaid`, `npc_morbus` | 1 | 389 | 133.0 |
| [S3 EP6 — Berbhe (cidade e cais), centro de Berbhe e a Abominação](s3-ep6-berbhe-abominacao.md) | 90 | 9 | `npc_habitant`, `npc_morbus` | 17 | 779 | 840.4 |
| [S3 EP7 — Donegal e Dullahan (nível 95)](s3-ep7-donegal-dullahan.md) | 95 | 8 | `npc_deathfreeze`, `npc_dullahan`, `npc_ghost`, `npc_priest` | 16 | 1765 | 1072.6 |
| [S3 EP8 — Aes Sidhe](s3-ep8-aes-sidhe.md) | 90–95 | 2 | `npc_aessidhe` | 2 | 430 | 248.4 |
| [S3 EP8 extra — Arcana (Jardin)](s3-ep8-arcana.md) | 95 | 1 | `npc_arcana` | 2 | 759 | 214.0 |
| [S3 EP9 — região do 3_26 e Rupacitus](s3-ep9-rupacitus.md) | 95 | 11 | `npc_deathfreeze`, `npc_rupacitus` | 18 | 587 | 623.9 |
| [S3 EP10 — Claire (Astera)](s3-ep10-claire.md) | 100 | 1 | `npc_claire` | 1 | 706 | 155.0 |
| [S3 EP10 — Elchulus (Astera)](s3-ep10-elchulus.md) | 100 | 1 | `npc_elculous` | 2 | 239 | 185.8 |
| [S3 EP10 — Macha (Astera)](s3-ep10-macha.md) | 100 | 1 | `npc_macha` | 2 | 1213 | 363.1 |
| [S3 EP11 — Agares](s3-ep11-agares.md) | 100 | 1 | `npc_agares` | 1 | 227 | 55.5 |
| [S3 EP12 — Lugh Lamhfada (segunda luta)](s3-ep12-lugh-lamhfada-2.md) | 100 | 1 | `npc_lughlamhfada2` | 2 | 315 | 145.5 |
| [S3 EP13 — Selren](s3-ep13-selren.md) | 100 | 1 | `npc_selren` | 1 | 394 | 198.5 |
| [S3 EP14 — Marject](s3-ep14-marject.md) | 100 | 1 | `npc_marject` | 1 | 169 | 61.3 |
| [S4 EP0 — Aodhan](s4-ep0-aodhan.md) | 100 | 1 | `npc_aidan` | 1 | 198 | 82.4 |
| [S3 EX — história extra (9 missões de nível 80)](s3-ex-historia-extra.md) | 80 | 9 | `npc_morbus` | 0 | 444 | 219.3 |

## Redeemers (`QuestSet` 9000)

| Conteúdo | Nível | Fases | Classes nativas que faltam | Mapas novos | Arquivos que faltam | MiB (arquivos + mapas) |
|---|---|---|---|---|---|---|
| [Redeemers — Neamhain](redeemers-neamhain.md) | 90 | 4 | `npc_neamhain`, `npc_neit` | 1 | 509 | 275.1 |
| [Redeemers — Balor](redeemers-balor.md) | 90 | 4 | `npc_balor`, `npc_balor_horse` | 2 | 565 | 134.7 |
| [Redeemers — Brigid](redeemers-brigid.md) | 100 | 2 | `npc_brigit` | 1 | 885 | 389.4 |
| [Redeemers — Laura](redeemers-laura.md) | 105 | 2 | `npc_laura`, `npc_laura_stem` | 2 | 364 | 151.9 |

## Temporada 4

| Conteúdo | Nível | Fases | Classes nativas que faltam | Mapas novos | Arquivos que faltam | MiB (arquivos + mapas) |
|---|---|---|---|---|---|---|
| [S4 EP1 — Vanguarda (Fort Cessair)](s4-ep1-vanguarda.md) | 105 | 1 | `npc_vanguard_knight` | 1 | 188 | 136.0 |
| [S4 EP2 — Neberez](s4-ep2-neberez.md) | 105 | 1 | `npc_neberez` | 1 | 595 | 371.8 |
| [S4 EP2 extra 1 — Ragnahim](s4-ep2-ragnahim.md) | 105 | 1 | `npc_ragnahim` | 1 | 216 | 154.4 |
| [S4 EP2 extra 2 — Siete](s4-ep2-siete.md) | 105 | 1 | `npc_siete` | 1 | 650 | 273.2 |
| [S4 EP3 — Epona](s4-ep3-epona.md) | 105 | 3 | `npc_epona`, `npc_ragnahim`, `npc_vanguard_two_hand` | 1 | 730 | 535.3 |
| [S4 EP3 extra — Taratan](s4-ep3-taratan.md) | 105 | 1 | `npc_taratan` | 3 | 172 | 154.6 |
| [S4 EP4 — Romel](s4-ep4-romel.md) | 110 | 1 | `npc_romel` | 2 | 524 | 205.8 |
| [S4 EP4 extra — Naberius](s4-ep4-naberius.md) | 110 | 1 | `npc_naberius` | 1 | 156 | 111.0 |
| [S4 EP5 — Milled](s4-ep5-milled.md) | 110 | 1 | `npc_milled` | 3 | 263 | 194.2 |
| [S4 EP5 extra — Ceasair](s4-ep5-ceasair.md) | 110 | 1 | `npc_ceasair` | 2 | 306 | 166.7 |
| [S4 EP6 — Enok](s4-ep6-enok.md) | 110 | 1 | `npc_enok` | 1 | 176 | 129.9 |
| [S4 EP7 — Irusan](s4-ep7-irusan.md) | 115 | 1 | `npc_irusan` | 1 | 371 | 253.8 |
| [S4 EP7 extra 1 — Golem de Mana](s4-ep7-golem-de-mana.md) | 115 | 1 | `npc_mana_golem` | 1 | 241 | 70.8 |
| [S4 EP7 extra 2 — Bárbaro](s4-ep7-barbaro.md) | 115 | 1 | `npc_barbarian` | 1 | 197 | 89.9 |
| [S4 EP8 — Bres](s4-ep8-bres.md) | 115 | 1 | `npc_bres` | 2 | 381 | 623.7 |
| [S4 EP9 — Sreng](s4-ep9-sreng.md) | 120 | 1 | `npc_sreng` | 1 | 164 | 157.8 |
| [S4 EP10 — Spinos](s4-ep10-spinos.md) | 120 | 1 | `npc_spinos` | 1 | 230 | 173.5 |
| [S4 EP10 extra — Butcher](s4-ep10-butcher.md) | 120 | 1 | `npc_butcher` | 1 | 121 | 410.3 |
| [S4 EP11 — Morgant](s4-ep11-morgant.md) | 120 | 1 | `npc_morgant` | 1 | 266 | 191.1 |
| [S4 EP12 — Lucian](s4-ep12-lucian.md) | 125 | 1 | `npc_lucian` | 1 | 243 | 655.1 |
| [S4 EP13 — Semias](s4-ep13-semias.md) | 125 | 1 | `npc_semias` | 1 | 256 | 146.1 |
| [S4 EP14 — Uscias](s4-ep14-uscias.md) | 125 | 1 | `npc_uscias` | 1 | 488 | 326.1 |
| [S4 EP15 — Esras](s4-ep15-esras.md) | 125 | 1 | `npc_esras` | 1 | 248 | 167.8 |

## Raids semanais

| Conteúdo | Nível | Fases | Classes nativas que faltam | Mapas novos | Arquivos que faltam | MiB (arquivos + mapas) |
|---|---|---|---|---|---|---|
| [Raid semanal — Taros](raid-semanal-taros.md) | 110–125 | 2 | `npc_unknown`, `npc_unknown_giant` | 2 | 717 | 535.1 |
| [Raid semanal — Fullmetal](raid-semanal-fullmetal.md) | 115 | 1 | `npc_fullmetal` | 1 | 823 | 462.2 |
| [Raid semanal — Medusa e Jormungandr](raid-semanal-medusa.md) | 120 | 1 | `npc_jormungandr`, `npc_medusa` | 1 | 1006 | 494.7 |

## Modos, sistemas e conteúdo reaproveitado

| Conteúdo | Nível | Fases | Classes nativas que faltam | Mapas novos | Arquivos que faltam | MiB (arquivos + mapas) |
|---|---|---|---|---|---|---|
| [Ein Lacher (fases `_equal`, equipamento igualado)](sistema-ein-lacher.md) | 90+ | 0 | `npc_aessidhe`, `npc_agares`, `npc_aidan`, `npc_arcana` e mais 9 | 0 | 2256 | 890.7 |
| [Masmorras especiais (`quest_special_*`)](sistema-masmorras-especiais.md) | 90–125 | 31 | `npc_aessidhe`, `npc_agares`, `npc_aidan`, `npc_arcana` e mais 7 | 2 | 2527 | 1130.4 |
| [Raids gigantes em servidor dedicado (`*_ds`, Total War)](sistema-raids-gigantes-ds.md) | 30–125 | 28 | `npc_dullahan`, `npc_rupacitus` | 8 | 265 | 367.4 |
| [Temporadas 1 e 2 renovadas (fases e mapas `_new`)](sistema-s1-s2-renovados.md) | 65–77 | 36 | — | 74 | 36 | 1362.8 |
| [Torre de Ein Lacher, Mirage Tower e campo de treino](sistema-torres-e-treino.md) | 10–110 | 5 | `npc_agares`, `npc_deathfreeze`, `npc_morbus` | 3 | 1219 | 614.7 |
| [Red Moon's Energy (masmorras de farm da S4)](sistema-red-moon-farming.md) | 110 | 4 | — | 8 | 456 | 285.2 |
| [Casa de guilda e masmorra de guilda](sistema-guilda-casa-e-masmorra.md) | 120 | 1 | — | 8 | 13 | 81.3 |
| [Tir Na Scath (Shadow Raid)](sistema-shadow-raid.md) | 125 | 1 | — | 1 | 83 | 65.2 |
| [Relacionamento com NPCs e missões de designação (`assignment_*`)](sistema-relacionamento-e-missoes.md) | 1 | 24 | — | 0 | 0 | 0.0 |
| [Hero Path, minijogos e PvP de monstros](sistema-heropath-e-minijogos.md) | 1–90 | 12 | `npc_macha` | 7 | 131 | 101.4 |
| [Eventos sazonais (Halloween, inverno, mapas `hw_*`)](sistema-eventos-sazonais.md) | 1–70 | 40 | — | 29 | 411 | 1195.1 |
