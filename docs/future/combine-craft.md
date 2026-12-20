# Combine Craft (peças de raid nível 90)

Pedido do operador (19/12/2026, relato da Mirilab): escolher no painel o tier ("qualidade" azul, roxo ou laranja) das peças nível 90 como o set da Regina, com os stats subindo pelo tier, e refinar essas peças. Decisão do mesmo dia: migrar o **Combine Craft completo**, começando pelo painel (CC1).

## Evidência recuperada (C# descompilado, conteúdo 1.69)

- **Formato no item.** `ItemCombinationSession` grava `COMBINATION` = `"0;<ID>;1;<ID>;…"` (IDs de `CombineCraftPartsInfo`, na ordem de `CombineCraftInfo.PartsList`) e um `PS_<k>` por parte: `Value` = o `VARIABLESTAT` da parte (`"<índice Stats>;<delta>;…"`), `Arg` = ID da parte, `Arg2` = `Arg` do `VARIABLESTAT` (ID de `AbilityClassInfo` ou 0). `QUALITY` só quando o ofício a define. O item sai sem vínculo.
- **Parte principal** (`Item.MainPart`, o segundo token do `COMBINATION`): `EnhanceType`, `QualityType` e `EnchantMaxLevel` dela substituem os da `EquipItemInfo` (que são NULL nas peças de raid; sem partes a peça tem stats zero e não refina). `EnchantSession` recusa scroll de rank acima de `EnchantMaxLevel` (`LevelConstraint`, 15).
- **Stats.** Cada `PS_<k>` soma ao `Item.Stat` os stats da parte (`GetCombineCraftPartStat`) mais os deltas; `Item.PartsStats` entra na multiplicação de Enhance e Quality (`(float)(stat da classe + stat das partes) * valor`).
- **Tier.** É o `ItemClassInfo.Rarity` da parte: 3 (Intermediate, azul), 4 (Advanced, roxo), 5 (Rare, laranja) — as cores do tooltip do painel. `ChangingMaterialGroup` 1/2/3 acompanha o tier, mas é o grupo de custo da troca de parte (`ChangingMaterialGroupInfo`). Ex.: peito da Regina, DEF 606 / 699 / 793, refino até +5 / +6…+10 / +15, scroll até rank 6 / 6…8 / 9.
- **Bônus sorteado.** `AddVariableStat` lê `VariableStatInfo` (ex.: `DEF(139):Res_Critical(1)`): o valor vai do stat da parte até +139 (número negativo baixa o mínimo; `%` é percentual), sorteado por normal truncada; grava-se o delta. Partes tier 5 com `AbilityClassGroup` sorteiam uma habilidade pela `Probability`.
- **Femininas.** `CombineCraftInfo` das armaduras femininas da Regina, Braha e Guardião tem `Feature=Disable`: só a combinação no NPC (e as partes devolvidas na quebra do refino) depende dessa linha; stats, refino e scroll vêm das partes.

## Decisões do operador (19/12/2026)

- Corte: Combine Craft completo, em etapas; o painel primeiro.
- Femininas `Disable`: o painel grava as partes mesmo assim (lê os grupos da linha desligada); a combinação no NPC continua desligada como no 1.69.
- Bônus: o painel grava o máximo do intervalo por padrão, editável dentro do intervalo do jogo.
- Habilidade: escolha no painel (só as sorteáveis, `Probability` > 0); o efeito em combate fica para o B3 item 5 (`Gear.ToAbilityInfo`).

## Etapas

- [x] **CC1 — partes pelo painel** (19/12/2026): `src/domain/combine_craft.rs` (formato, intervalos, parte principal, `PartsStats`), exportador `export_item_enhance.py` formato 8 (`CombineCraftInfo`, `CombineCraftPartsInfo`, `VariableStatInfo`, `AbilityClassGroupInfo`, `AbilityClassInfo`), `Item.Stat` com `COMBINATION`/`PS_<k>` (`minimum_item_stat`), trava `EnchantMaxLevel` no encantamento do jogo, editor do painel (botões de tier, parte por grupo, bônus, habilidade; refino e scrolls pela parte principal). Roteiro `docs/client-tests/B3-equipamento.md`, entrada CC1.
- [x] **CC1b — qualidade no tooltip do painel** (20/12/2026): nome na cor do tier da parte principal, linha "Qualidade: Azul/Roxo/Laranja" e lista das partes.
- [x] **CC2 — refino no ferreiro do jogo** (20/12/2026): `EnhanceItemByDataProcessor` com o `EnhanceType` da parte principal; numa falha sem runa, `(int)((float)PartCount * OnFailRecipeRatio)` partes distintas sorteadas por `random.Next(0, PartCount)` voltam como itens com `VARIABLESTAT` (valor do `PS_<k>`, `Arg` = `Arg2` dele) e entram nas recompensas de falha. Só com `CombineCraftInfo` ligada: as armaduras femininas (`Disable`) quebram sem devolver partes, como no 1.69. No conteúdo, só as falhas `Destroy` (+9 em diante) têm `OnFailRecipeRatio` 0,5.
- [x] **CC3 — partes como itens** (20/12/2026): toda criação de item pelo planejador de entrega (drop, loja, GiveItem, painel, correio de sobra) sorteia o `VARIABLESTAT` de uma parte pedida sem ele, como `ItemRequestProperty.AddVariableStat`: normal truncada no intervalo de cada stat (Box-Muller, desvio de um sexto da largura), habilidade pela `Probability` do `AbilityClassGroup`, `System.Random` semeado com `(int)Ticks`. O tooltip do painel mostra os stats da parte (stat da parte + delta) e a habilidade, inclusive de cada parte de uma peça combinada. A parte não é equipamento: o `VariableStat` não entra em stat de personagem.
- [x] **CC4 — combinação no NPC** (20/12/2026): `RequestItemCombinationMessage` (categoria 30: classe combinada e IDs das partes) e `ItemCombinationResultMessage` (32: código, nome do `ItemCombinationResultCode`, classe e cores), com fixtures do oráculo C# (`generate-item-sync-wire-fixtures.ps1`, 24 casos novos; o script passou a achar o compilador e as referências v4.8.1 instalados). `ItemCombinationSession` em `combine_craft::combine` (ordem do original: craft ligado, partes do dono, parte conhecida, sem repetir, quantidade e ordem dos grupos, ouro, `VARIABLESTAT` em cada parte) e `minimum_combine` (entrega a peça sem vínculo, com correio se a mochila estiver cheia; tira o ouro e as partes pelo ID). Só com a feature `CombineCraft` (exportada no perfil, formato 8). As femininas `Disable` respondem `NoCombinedItem`, como no 1.69. Fora: combinação por ofício (`ManufactureManager` com alvo combinado continua recusado).
- [ ] **CC5 — troca de parte** (`PartChangingSession`, `ChangingMaterialGroupInfo`) e **extração** (`ExtractPrice`/`ExtractResultItem`, `DecomposeItemProcessor`).
- [ ] **CC6 — habilidades em combate** (B3 item 5): `Gear.ToAbilityInfo` → `MicroPlayer.AbilityList`, com o `AbilityBonus` de prop.

## Limites do CC1

- Mercado recusa item com `PS_*` (como antes); comércio direto não existe no 1.69.
- O cliente lê as partes pelo próprio `heroes.db3`: tooltip ("View combination information"), cor e stats no cliente precisam do checkpoint de cliente CC1.
