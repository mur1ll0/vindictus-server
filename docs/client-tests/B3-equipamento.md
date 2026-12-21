# Roteiro de testes no cliente — B3 progressão de equipamento

Bloco B3 (atributos de item, Craft, Enhance, Enchant e complementos: slots, reparo completo, armazenamento pessoal e SkillEnhance). O item 5 (Combine Craft e habilidades de item) foi adiado pelo operador. Gate fechado em 24/10/2026 (resultado no `docs/history/session-log.md`). Nenhuma entrada foi testada no cliente ainda; as do B1 e do B2 também continuam pendentes (`docs/client-tests/B2-fases.md`).

## Preparação
1. Conteúdo privado regenerado no B3: `.cache/private-content/item-enhance.json` (formato 6; melhoria, encantamento, manufatura, qualidade e SkillEnhance). A cópia do cliente (`.cache/play-client`) já recebeu os valores originais de `EnhanceInfo`, `EnchantInfo` e `ManufactureRecipeInfo` (`py -3.13 scripts/client/apply_original_content.py --client-copy .cache/play-client` deve listar 0 pendências).
2. Runtime no Docker: `docker compose up -d --build --wait` (recompila a imagem, aplica as migrações até a 0038 e sobe `bootstrap`, `server` e `game`). Conferir `http://127.0.0.1:8081/en-eu-x-gm/EndPoint.txt` (SERVER1) antes de abrir o cliente.
3. Personagem: a mesma Fiona inicial do B0–B2. Com ela **deslogada** (o `lab-give-item.ps1` recusa personagem conectado), conceder:
   - ouro: `pwsh scripts/dev/lab-give-item.ps1 -ItemClass gold -Count 200000`;
   - pergaminhos de encantamento: `-ItemClass "enchant_scroll[PREFIX:bitter]" -Count 1` e `-ItemClass "enchant_scroll[SUFFIX:kobold]" -Count 1`;
   - melhoria: a pedra da arma inicial (para espada longa nível 1, `-ItemClass enhance_stone_lvl1 -Count 20`; a janela do ferreiro mostra a pedra exigida para outra arma);
   - manufatura (receita `iron_ore_lvl2`, ofício `metal_weapon`): `-ItemClass iron_ore_lvl1 -Count 10` e `-ItemClass metal_solvent_lvl1 -Count 5`;
   - reparo completo: uma segunda peça igual a uma peça da bolsa (mesma classe);
   - SkillEnhance: `-ItemClass skillenhance_use_stamina_decrease_lv1 -Count 3`, `-ItemClass life_erg_crystal -Count 10` e, para o caso com runa, `-ItemClass skill_enhance_rune_gift_lv1 -Count 1`.
4. Alternativa nativa (depuração): `docker compose stop game bootstrap` e `scripts/dev/start-lab-frontend.ps1` com o perfil e os assets de sempre; logs em `.cache/verification`.

## Ordem de gameplay (uma sessão)
1. Entrar na cidade e abrir o inventário: B3.0a (pergaminhos com atributo) e as abas atuais (B3.4c, antes do comando).
2. Ferreiro: melhorar a arma até falhar e restaurar pelo depósito: B3.2c, B3.2b (atributos e EquipmentInfo da peça melhorada), B3.2d; depois o reparo completo da peça que perdeu durabilidade máxima: B3.4b.
3. Encantamento: B3.3 com os dois pergaminhos.
4. Ofício: aprender e fabricar no NPC de ofício: B3.1a e B3.1b (conferir a qualidade e o nome de fabricante).
5. Histórias que abram slot de equipamento e aba de armazenamento, se a progressão chegar nelas (ou um NPC de teste): B3.4a e B3.4c.
6. Habilidades: abrir o aprimoramento numa habilidade da Fiona que aceite o grupo 2 (ex.: `skill_fiona_smash*`), usar Erg, confirmar com sucesso e com falha: B3.4d-1.
7. Uma missão curta usando a habilidade aprimorada e, na volta, restaurar a durabilidade: B3.4d-2.
8. Relogar no fim e conferir tudo o que as entradas listam como preservado (níveis de melhoria/encantamento, itens restaurados, ofício e receitas, itens fabricados, slot/aba abertos, aprimoramento e durabilidade).

## Como relatar
Para cada linha marcada: ID da entrada e número da linha (ex.: `B3.2c-3`), o que foi feito, o que apareceu na tela (texto do diálogo/mensagem; captura se possível) e o horário aproximado (hh:mm), para comparar com `docker compose logs game` (ou os logs nativos em `.cache/verification`). Linhas não testadas ficam desmarcadas com o motivo (ex.: "história não alcançada").

### B3.0a — Itens com atributos no inventário (pergaminhos de encantamento)
Pré-condição: Fiona **deslogada**; conceder pergaminhos com atributo e ouro: `pwsh scripts/dev/lab-give-item.ps1 -ItemClass "enchant_scroll[PREFIX:bitter]" -Count 1`, de novo com `-ItemClass "enchant_scroll[SUFFIX:kobold]"` e `-ItemClass gold -Count 10000`. Containers recompilados (`docker compose up -d --build --wait`).
- [ ] Entrar no jogo e abrir o inventário → os dois pergaminhos aparecem com o nome do encantamento (prefixo "Bitter", sufixo "Kobold") no tooltip, não como pergaminho genérico.
- [ ] Vender um pergaminho numa loja de NPC → ouro pelo preço de venda; a aba de recompra mostra o pergaminho com o mesmo encantamento; recomprar → volta ao inventário com o encantamento.
- [ ] Relogar → os pergaminhos continuam com o encantamento.
- [ ] (Se cair numa fase) um `enchant_scroll[...]` de drop de monstro é recolhido e aparece com o encantamento.
Limites conhecidos: usar o pergaminho para encantar ainda não existe (B3.3) e é recusado; equipamento com atributos (ENHANCE, QUALITY, PREFIX/SUFFIX) ainda é recusado na entrega e no carregamento até o cálculo de ItemStat (B3.2/B3.3); destruir por história/consumo uma classe que tenha itens com atributo é recusado (a ordem do DestroyComparer usa o valor do item); EXPIRE e MIN_UPTIME em pedidos de entrega são recusados.

### B3.2b — Equipamento melhorado (ENHANCE) no inventário e vestido
Pré-condição: Fiona **deslogada**; `pwsh scripts/dev/lab-give-item.ps1 -ItemClass longsword_swordwind -Count 1` e `pwsh scripts/dev/lab-give-item.ps1 -ItemClass "longsword_swordwind[ENHANCE:6]" -Count 1`. Containers recompilados com o perfil `item-enhance.json` (já referenciado pelo `docker/lab/minimum-creation-assets.json`).
- [ ] Entrar e abrir o inventário → a segunda espada aparece como "+6" no nome/tooltip, com ATK maior que a espada comum e durabilidade máxima maior.
- [ ] Equipar a espada +6 → a janela de personagem mostra o ATK somado ao da melhoria; a arma exibe o efeito visual de melhoria (Effect 6 do `EnhanceInfo`).
- [ ] Trocar pela espada comum e de volta → os atributos sobem e descem conforme a peça; reparar a +6 num ferreiro custa mais que a comum com o mesmo desgaste (o valor do item soma os pontos de `RepairEnhanceInfo`).
- [ ] Relogar → a espada continua +6, equipada, com os mesmos atributos.
Limites conhecidos: melhorar no ferreiro ainda não existe (B3.2c); QUALITY, PREFIX/SUFFIX e os outros atributos de equipamento seguem recusados; classes `_lvlN` equipáveis (que o original converte em ENHANCE) seguem recusadas.

### B3.2c — Melhorar no ferreiro (Enhance)
Pré-condição: Fiona **deslogada**; ouro e materiais: `pwsh scripts/dev/lab-give-item.ps1 -ItemClass gold -Count 200000`, `-ItemClass enhance_stone_lvl1 -Count 60`, `-ItemClass enhance_elixir -Count 5` e uma arma `-ItemClass longsword_swordwind -Count 2`. Chances originais (`EnhanceServerInfo`): +1 a +3 sempre; +4/+5 75%; +6 a +8 50%; +9 a +12 40%; +13 a +15 33%.
- [ ] Ferghus → Enhance: escolher a espada **na bolsa**, colocar a pedra pedida e confirmar → +1 com sucesso; ouro e pedras descontados pelo valor da janela; o nome passa a "+1".
- [ ] Repetir até falhar em +4/+5 → mensagem de falha "RankDown" e a espada volta um nível; a durabilidade máxima pode cair (chance pelo nível).
- [ ] Em +6 a +8 uma falha volta a +0 ("RankReset").
- [ ] Ao chegar a +9 com sucesso, a espada fica vinculada ao personagem (não negociável).
- [ ] Uma falha a partir de +9 destrói a espada ("Destroy"): ela some da bolsa, uma parte dos materiais volta e o ferreiro avisa a destruição.
- [ ] Tentar melhorar dentro de uma fase → mensagem "não é possível fabricar na dungeon".
- [ ] Relogar → nível de melhoria, ouro e materiais preservados; a espada destruída não volta à bolsa.
Limites conhecidos: melhorar uma peça **vestida** ainda é recusado (sem resposta); a lista de restauração (`QueryRestoreItemList`) e o restaurar com AP vêm na próxima etapa — a peça destruída fica guardada no depósito de restauração (até 5) mas ainda não aparece na janela; o evento "enhance a shot", runas sem extra e a sobra que iria por correio são recusados; a chance não mostra a mensagem de depuração de GM.

### B3.2d — Restaurar item destruído (depósito de restauração)
Pré-condição: uma peça destruída numa falha de melhoria a partir de +9 (B3.2c) e AP suficiente (o preço em AP aparece na janela).
- [ ] Abrir a janela de restauração no NPC → a peça destruída aparece com o nível de melhoria e o preço em AP.
- [ ] Restaurar → o AP desce pelo preço, a peça volta à bolsa com o mesmo nível de melhoria, vinculada e marcada como já restaurada; a lista fica vazia.
- [ ] Destruir de novo a mesma peça → como já foi restaurada, ela some de vez e aparece o aviso de restauração.
- [ ] Sem AP suficiente → falha da compra, a peça continua na lista.
- [ ] Relogar → a lista e a peça restaurada se mantêm.
Limites conhecidos: com a bolsa cheia a restauração é recusada (o original mandaria por correio); peças com validade não são restauradas.

### B3.3 — Encantar no NPC (Enchant)
Pré-condição: uma peça de equipamento na bolsa (não vestida), um pergaminho de encantamento compatível com ela (lab: `scripts/dev/lab-give-item.ps1` com `enchant_scroll_...[PREFIX:<classe>]`) e ouro para o preço da janela.
- [ ] Abrir a janela de encantamento com a peça e o pergaminho → aparecem a chance atual e a meta do minijogo.
- [ ] Jogar os dados (dado comum do NPC) → o valor atual sobe e a chance acompanha; o dado é consumido.
- [ ] Encantar com sucesso → o pergaminho some, a peça mostra o prefixo/sufixo e os bônus; as condições não cumpridas aparecem apagadas.
- [ ] Falhar → o pergaminho some; a peça perde durabilidade máxima (ou é destruída e vai para o depósito de restauração nos encantamentos que destroem).
- [ ] Cancelar → a janela fecha sem consumir nada.
- [ ] Relogar → o encantamento e os bônus se mantêm.
Limites conhecidos: peça vestida é recusada; encantamentos com validade e o `enchant_elixir_br` são recusados; numa missão aparece "não é possível no calabouço".

### B3.1a — Aprender e subir o ofício (manufatura) com um NPC
Pré-condição: personagem sem ofício; um NPC de ofício (NIEVE, BARAX, ARTHYEN, JARLATH ou CARYL, conforme a cidade) com as opções de aprender ofício e de subir grau.
- [ ] Entrar no jogo → a janela de ofício abre sem erro (lista vazia).
- [ ] No NPC, escolher aprender o ofício → o ofício aparece no grau 0 com 0 de experiência; o diálogo continua.
- [ ] Escolher aprender de novo → o NPC responde com a falha do comando (já aprendido) e nada muda.
- [ ] Escolher subir de grau sem a experiência máxima do grau → resposta de falha, o grau não muda.
- [ ] Relogar → o ofício e as receitas aprendidas continuam na janela.
Limites conhecidos: `remove_manufacture` e a entrega de receitas por quest (`AutoGiveQuest`) ainda não existem; fabricar é a B3.1b.

### B3.1b — Fabricar um item (ofício)
Pré-condição: ofício aprendido (B3.1a), uma receita aprendida (ou listada sempre) com a experiência e o grau exigidos, e os materiais e o ouro da receita na bolsa.
- [ ] Abrir a janela de fabricação e fabricar a receita → os materiais somem uma vez, o item aparece na bolsa e aparece a mensagem de experiência ganha (ganho, atual, máximo do grau).
- [ ] Equipamento fabricado → mostra a qualidade sorteada (e o nome do personagem como fabricante); os atributos do equipamento refletem a qualidade.
- [ ] Fabricar sem material → diálogo de material insuficiente, nada muda.
- [ ] Fabricar uma receita acima do grau → diálogo de receita indisponível.
- [ ] Relogar → o item fabricado, a qualidade e a experiência do ofício se mantêm.
Limites conhecidos: Combine Craft (peças, item 5 do B3) não responde; bolsa cheia recusa a fabricação (o original mandaria a sobra por correio); nomes de personagem fora do ASCII imprimível recusam o equipamento fabricado.

### B3.4a — Expandir slot de equipamento pela história
Pré-condição: uma história ou NPC que execute `open_equipment_slot` para uma parte travada (parte com `IsExpandedSlot`, mostrada como bloqueada na janela de equipamento).
- [ ] Antes do comando → a parte aparece bloqueada e não aceita equipamento.
- [ ] Executar o comando → a parte desbloqueia na hora (janela de equipamento atualizada) e o diálogo continua.
- [ ] Executar de novo → nada muda e o diálogo continua.
- [ ] Equipar um item nessa parte → funciona.
- [ ] Relogar → a parte continua desbloqueada.

### B3.4b — Reparo completo (durabilidade máxima)
Pré-condição: duas peças da mesma classe na bolsa (não vestidas), uma com durabilidade máxima reduzida (por exemplo por falhas de melhoria/encantamento), e ouro para o preço mostrado.
- [ ] No NPC de reparo, escolher o reparo de durabilidade máxima com a peça danificada como alvo e a outra como material → o ouro desce pelo preço, a peça material some e a durabilidade máxima do alvo sobe (até o limite); aparece a mensagem de sucesso com a quantidade recuperada.
- [ ] Usar uma peça de outra classe como material → diálogo de material diferente, nada muda.
- [ ] Usar como alvo uma peça já com durabilidade máxima cheia → diálogo de reparo impossível.
- [ ] Sem ouro suficiente → diálogo de ouro insuficiente, nada muda.
- [ ] Relogar → a durabilidade máxima reparada se mantém.
Limites conhecidos: peças vestidas (alvo ou material) não respondem.

### B3.4c — Abrir aba de armazenamento pessoal (`give_storage`)
Pré-condição: uma história ou NPC que execute `give_storage` para uma aba extra (2–5, 7 ou 8).
- [ ] Antes do comando → a aba aparece fechada/indisponível; mover item para ela falha com o diálogo de movimento.
- [ ] Executar o comando → a aba abre na hora, sem validade, e o diálogo continua.
- [ ] Mover um item para a aba nova → o item fica lá.
- [ ] Receber itens com as abas padrão cheias → os itens vão para a aba nova.
- [ ] Relogar → a aba continua aberta com os itens.
Limites conhecidos: abas com validade (itens de aba extra), renomear/marcar abas (`UpdateStorageStatus`) e o depósito compartilhado não foram migrados; um personagem com uma aba nesses estados não carrega o inventário.

### B3.4d-1 — Aprimorar habilidade (SkillEnhance)
Pré-condição: uma habilidade aprendida que aceite o grupo da pedra (`SkillInfo.SkillEnhanceGroup`), uma pedra de aprimoramento (`skillenhance_*`) e cristais de Erg (`*_erg_crystal`) na bolsa; opcionalmente uma runa `skill_enhance_rune_*`.
- [ ] Abrir o aprimoramento da habilidade com a pedra → a janela abre com chance 0 e o máximo da pedra.
- [ ] Usar cristais de Erg → os cristais somem e a chance sobe (sem passar do máximo); usar mais quando já está no máximo → mensagem de chance máxima.
- [ ] Confirmar com sucesso → a pedra some, a habilidade mostra o aprimoramento (lista de habilidades e janela).
- [ ] Confirmar com falha sem runa → a pedra some e a habilidade fica com a penalidade.
- [ ] Confirmar com falha usando runa → a runa some, a habilidade perde o aprimoramento e chega uma pedra protegida (runa comum em pedra não protegida); com runa premium e pedra protegida a pedra é mantida.
- [ ] Fechar a janela sem confirmar → nada é consumido além dos cristais já usados.
- [ ] Relogar → o aprimoramento continua na lista de habilidades e entra na batalha (MicroPlay).
Limites conhecidos: durabilidade do aprimoramento (gasto em batalha e restauração) é a B3.4d-2; bolsa cheia para a pedra protegida recusa a confirmação (o original mandaria por correio).

### B3.4d-2 — Durabilidade do aprimoramento de habilidade
Pré-condição: uma habilidade com aprimoramento bem-sucedido (B3.4d-1) e uma pedra do mesmo tipo na bolsa.
- [ ] Usar a habilidade em um calabouço (fora do modo prática) → a durabilidade do aprimoramento cai (janela/tooltip da habilidade).
- [ ] Gastar até zerar → aparece a mensagem de durabilidade esgotada da habilidade.
- [ ] Restaurar com a pedra → a pedra some, a durabilidade volta pelo valor de reparo da pedra e aparece a mensagem com antes/depois.
- [ ] Restaurar com durabilidade cheia → mensagem de durabilidade já cheia, nada consumido.
- [ ] Relogar → a durabilidade se mantém.
Limites conhecidos: a poção de durabilidade máxima (`skill_enhance_max_durability_potion`) não foi migrada; em grupo (B5) o host não repassa o gasto aos outros jogadores.

### B3.5 — Abrir caixa de presente (RandomItem)
Pré-condição: uma caixa do sistema antigo na bolsa (ex.: `randomitem_levelup_gift_lvl10`, "Level Up Gift (Lv 10 or higher)") e o nível exigido pela caixa (10 nesse exemplo); espaço livre na bolsa.
- [ ] Abaixo do nível → clique direito em "usar" mostra o diálogo de nível insuficiente e a caixa fica.
- [ ] Com o nível → a caixa some (uma unidade), aparecem a mensagem "item usado", uma mensagem por item recebido e a janela de recompensas; para a Fiona, a caixa de nível 10 dá `randomitem_levelup_v2_15`, 3 `energy_potion_lvl1`, `longsword_saver` e `levelup_belt_lvl10`.
- [ ] Relogar → os itens recebidos continuam na bolsa e a caixa não volta.
Limites conhecidos: caixas com chave, Titicore, classes raras/pacote e a sobra por correio com a bolsa cheia não respondem; o anúncio global de item raro não é enviado.

### B3.6 — Abrir caixa de presente (RandomItemV2)
Pré-condição: `randomitem_levelup_v2_10` ("Level Up Gift (Lv 10 or higher)") na bolsa ou na aba de cash; personagem nível 10 ou mais; espaço livre na bolsa.
- [ ] Abaixo do nível → diálogo de nível insuficiente; a caixa fica.
- [ ] Com o nível → confirmar o uso: a caixa some, aparecem "item usado", uma mensagem "recebeu" por item e a janela de recompensas; para a Fiona: `levelup_belt_lvl10`, 3 `cashshop_trade_coin` (se a feature `ingame_cashshop_preshow` estiver ligada), 20 `life_potion_lvl2_gift`, `randomitem_levelup_v2_15` e `longsword_saver`.
- [ ] A `randomitem_levelup_v2_15` recebida, com nível 15, abre do mesmo jeito (as `phoenix_feather` chegam vinculadas).
- [ ] Relogar → os itens continuam e a caixa não volta.
Limites conhecidos: caixas V2 com chave, Titicore, tempo de recarga, exclusivas, raras ou em sequência, recompensas de AP ou com validade e a sobra por correio não respondem; o anúncio global não é enviado.

### B3.7 — Equipamento com validade, Enhance do item equipado e craft do Ferghus
Pré-condição: `levelup_belt_lvl10` (Hero Belt) na bolsa; `longsword_saver` equipada com `enhance_stone_lvl1` e ouro; os materiais da receita do Ferghus (5 `iron_ore_lvl1`, 1 `skin_lvl1`, 2 `chieftain_hammer`).
- [ ] Equipar o Hero Belt → ele vai para o slot do cinto e os atributos mudam; quando a validade acaba, o cinto continua no slot sem dar atributos.
- [ ] Enhance da Sword of Salvation equipada no Ferghus → resultado da melhoria, a espada fica equipada e os atributos do personagem atualizam.
- [ ] Craft da Sword of Salvation no Ferghus → os materiais saem, a espada aparece na bolsa; sem materiais → diálogo de material insuficiente.
- [ ] Relogar → cinto equipado, melhoria e espada fabricada continuam.
Limites conhecidos: Enhance que destruiria um item equipado é recusado sem resposta; a missão diária "TryCraftItem" não conta.

### B3.8 — Enhance que destrói um item equipado
Pré-condição: uma arma equipada num nível de Enhance em que a falha destrói (ex.: +3 de uma arma comum, conforme `EnhanceInfo.OnFail = Destroy`), pedra e ouro.
- [ ] Falha com destruição → a arma sai do personagem (slot vazio, visual e atributos atualizados) e, quando restaurável, aparece na lista de restauração.
- [ ] Relogar → o slot continua vazio e a arma continua na restauração.

### CS2 — Cash shop (catálogo de laboratório)
Pré-condição: `pwsh scripts/dev/lab-give-cash.ps1` creditou cash na conta (padrão 1.000.000); servidor com `cash-shop.json`.
- [ ] Abrir o cash shop → aparecem as categorias (uma por tipo de item: avatares, cabelos, pacotes, itens de cash…) e os produtos com preço; o saldo mostra o cash creditado.
- [ ] Comprar um produto → o saldo diminui pelo preço × quantidade; com saldo insuficiente aparece a mensagem de cash insuficiente.
- [ ] Abrir o depósito (Depot) do cash shop → a compra aparece; retirar → o item vai para a aba cash do inventário e sai do depósito.
- [ ] Favoritar e desfavoritar um produto → a lista de desejos acompanha (até 30).
- [ ] Relogar → saldo, depósito e itens retirados continuam.
Limites conhecidos: presentes, reembolso, inventário compartilhado, moedas Tir, milhagem e produtos com validade não funcionam; os preços são da tabela de laboratório.

### CS3 — Botão do cash shop e loja de visual
Pré-condição: saldo creditado (`pwsh scripts/dev/lab-give-cash.ps1`).
- [ ] Depois do login, o botão do cash shop/Depot fica ativo e abre o catálogo com o saldo.
- [ ] Loja de visual: comprar um cabelo e uma inner armor (permanente ou 30 dias) com cash → mensagem de sucesso, o saldo cai pelo preço da tabela e os itens aparecem na aba cash do inventário (a parte correspondente fica desequipada, como no original); os de 30 dias mostram a validade.
- [ ] Preço com cupom → mensagem de falha da loja de visual, nada muda.
Limites conhecidos: cupons, pinturas grátis, mudança de rosto/corpo e pacotes de avatar respondem falha.

### CS4 — Loja de visual: cupons, Tir, pinturas, rosto/corpo e pacotes
Pré-condição: cupons da loja de visual na bolsa (ex.: `cash_free_hair_*`, `cash_unlimitedpass_*`, `cash_freepass_*` via `lab-give-item.ps1`), `tir_coin` para pagar com Tir, saldo de cash.
- [ ] Cupom de valor ou de preço fixo → o item vem sem cobrar cash e um cupom sai da bolsa; cupom que cobre um preço maior que o permitido mostra o aviso de cupom inválido.
- [ ] Unlimited pass → o item vem permanente e o cupom é consumido.
- [ ] Free pass → o próprio cupom fica equipado com o visual escolhido e com validade (dias do nome do cupom).
- [ ] Pagar com Tir → as moedas Tir saem; sem moedas suficientes, falha.
- [ ] Pintura de rosto/corpo (inclusive as grátis) → a posição/tamanho/rotação escolhidos ficam no personagem e na pintura equipada.
- [ ] Mudança de rosto/corpo (lookchange) → pele, olhos, sobrancelha, altura, busto, brilho e formato do corpo mudam e continuam depois de relogar.
- [ ] Pacote de avatar → o pacote vai para a bolsa.

### CS6 — Depot ativo e itens da aba cash equipáveis
- [ ] Depois do login, o botão Depot/cash shop fica ativo (a sincronização de features traz `CashShop`).
- [ ] Equipar o cabelo, a inner armor e a maquiagem comprados (aba cash) → equipam e o visual muda; relogar mantém.


### CS8 — lista de produtos do Depot
Pré-condições: `.cache/play-client/bin/client.dll` com o patch de limite (`python scripts/client/patch_shop_list_limit.py --client-copy .cache/play-client` mostra `already_patched: true`); ShopList gerado por `pwsh scripts/dev/lab-export-shop-list.ps1`; `bootstrap` e `game` saudáveis.
- [ ] Clicar em Depot → a janela mostra "Loading" e depois a lista de produtos (sem "An error occured while communicating with the server").
- [ ] Navegar pelas abas/categorias → os produtos aparecem com ícone e preço.
- [ ] Os produtos mostram o nome em inglês (por exemplo "Merc Recovery Potion") e a descrição; nenhum item aparece em coreano.
- [ ] Comprar um produto → o saldo diminui e a compra aparece no depósito; retirar → vai para a aba cash.
- Relatar: se a janela abrir vazia, travar ou mostrar outro erro, o horário do clique (para os logs do `game`) e quanto tempo levou para abrir. A lista tem até 10 produtos por categoria (317); para mais, `pwsh scripts/dev/lab-export-shop-list.ps1 -PerCategory 25` antes de clicar (sem reiniciar nada).

### CS9 — comprar pelo Depot
Pré-condições: `game` reconstruído com a porta 27080 publicada; saldo creditado (`pwsh scripts/dev/lab-give-cash.ps1`).
- [ ] Comprar um produto no Depot → mensagem de compra concluída (sem "SSO Authentication Failed"); o saldo cai pelo preço × quantidade.
- [ ] O item comprado aparece no depósito; retirar → vai para a aba cash do inventário.
- [ ] Comprar sem saldo suficiente → mensagem de saldo insuficiente; nada é debitado.
- Relatar: horário e mensagem de qualquer erro (os logs do `game` registram "laboratory web shop purchase answered" com o código).

### GG1 — Goddess's Grace morta na fase (relato de 21/12)
Pré-condições: Docker reconstruído em 21/12 com o handler (`game` registra "direct cash purchase processed"); personagem de nível > 15 (até o 15 o reviver é grátis, `cash_revive_newbiefree`); saldo creditado (`pwsh scripts/dev/lab-give-cash.ps1`); entrar numa fase qualquer e morrer.
- [ ] Morta, na janela da Goddess's Grace clicar em comprar com cash → a janela fecha, a personagem revive com vida cheia e invencível por alguns segundos; o saldo cai pelo preço do produto; nenhum Goddess's Grace sobra no inventário (comprado e usado).
- [ ] Morrer de novo e comprar sem saldo suficiente → a compra é recusada na hora (sem ficar carregando) e nada é debitado.
- [ ] Com um `cash_revive_solo` no inventário (painel → dar item), morrer e usar pela mesma janela → revive e o item some do inventário.
- [ ] Sair da fase e relogar → saldo e inventário como deixados.
- Relatar: horário de cada clique (os logs do `game` registram "goddess protection used/refused" e "direct cash purchase processed" com o `reason`: 0 ok, 1 sem saldo, 3 entrega, 4 uso).
Limites conhecidos: compra com moedas Tir (`cashType` 2) responde falha de compra; reviver de PC café/Home VIP recusado (o laboratório não tem tipo de café); a Goddess's Grace de grupo (`cash_revive_party`) só foi testada solo.

### ST1 — Storage Chest Expansion Ticket
Pré-condições: `warehouse_ticket_free` no inventário (comprado no Depot e retirado); `game` reconstruído.
- [ ] Usar o ticket numa aba bloqueada do inventário → a aba abre, o ticket some (ou diminui) e a aba continua aberta depois de relogar.
- [ ] Tentar usar outro ticket numa aba já aberta → nada muda e o ticket fica.

### ST2 — Storage Chest com prazo
Pré-condições: um ticket com prazo (ex.: "Storage Chest Expansion Ticket (30 days)") retirado do Depot; `game` reconstruído.
- [ ] Usar o ticket numa aba bloqueada → a aba abre e mostra o tempo restante (≈30 dias).
- [ ] Usar outro ticket com prazo na mesma aba → o tempo restante soma.
- [ ] Usar um ticket permanente numa aba com prazo → a aba fica permanente.

### VIP1 — VIP e VVIP
Pré-condições: "VIP Service (7 Days)" e "VVIP Service (7 Days)" comprados no Depot e retirados; `game` reconstruído.
- [ ] Usar o VIP Service → mensagem de VIP, ícone do efeito com ~7 dias, ATK/MATK/WILL sobem (+19/+18/+10 até o nível 10) e o personagem aparece como VIP.
- [ ] Relogar → o efeito e os atributos continuam.
- [ ] Usar o VVIP Service → o efeito passa a ser o da conta (VVIP) e o personagem aparece como VVIP; outro personagem da conta também recebe.
- [ ] Entrar numa fase com o efeito → a missão carrega e os atributos com bônus valem no combate.
- Relatar: o que o cliente mostra (ícone, tempo, atributos) e o horário de qualquer erro.

### VIP3 — itens diários do VVIP
Pré-condições: VVIP ativo (VVIP Service usado); `game` reconstruído.
- [ ] Ao usar o VVIP ou entrar com ele → mensagens de item diário; o inventário recebe 3 "Goddess Grace (VVIP Benefit)" (revive) e 20 "Merc Recovery Potion Plus (VVIP)".
- [ ] Gastar uma poção e relogar no mesmo dia → nada novo; no dia seguinte (UTC) completa de novo até 20.
- [ ] Com menos de 1 revive, a cada hora cheia (UTC) chega 1 revive.

### EL1 — Enhancement Elixir no Ferghus
Pré-condições: `python scripts/client/apply_lab_content_additions.py --client-copy .cache/play-client --apply` aplicado; `game` reconstruído.
- [ ] Abrir a loja do Ferghus → "Enhancement Elixir" aparece por 4.000 de ouro; comprar → o ouro cai e o item vai para a bolsa.
- [ ] Usar o Elixir num aprimoramento acima de +5.

### SO1 — Sort e Sort All
Pré-condições: itens espalhados em mais de uma aba da bolsa; `game` reconstruído.
- [ ] "Sort" numa aba → os itens dela ficam juntos a partir do primeiro slot, equipados primeiro, depois por tipo/nível.
- [ ] "Sort All" → os itens de todas as abas disponíveis se reorganizam a partir da primeira aba.
- [ ] Ordenar de novo antes de 30 s → diálogo de espera; nada muda.
- [ ] Ordenar a aba cash → os itens dela se reorganizam.

### HS1 — Fontes termais (Bath Soap)
Pré-condições: dois Bath Soap (ex.: Rose Bath Soap, `hotspring_powder_rose`) no inventário; personagem na cidade com fonte termal, canal 1; `game` reconstruído.
- [ ] Abrir a fonte termal → a interface carrega sem erro (lista vazia na primeira vez).
- [ ] Colocar um Bath Soap → um sabonete é gasto; a fonte mostra o sabonete com seu nome e o tempo.
- [ ] Colocar outro igual antes de 1 minuto → mensagem de que outro jogador usou há pouco; o segundo sabonete fica no inventário.
- [ ] Colocar o sabonete estando dentro da água, sentar e esperar ~30 s → telepathy com o nome do sabonete e o efeito nos buffs com o bônus (Rose: ATK/MATK); some ao expirar (90 min).
- [ ] Relogar → o efeito continua com o tempo restante.

### EQ1 — Equipar e desequipar no barco
Causa: no barco o servidor salvava a troca e mandava o visual só para o próprio jogador; não avisava o anfitrião do barco (`MemberInfo`) nem o canal da cidade (`UpdateLook`), e por isso o visual ficava o antigo no barco e de volta à cidade. Dentro da fase o servidor também não recusava a troca, como o original faz.
Pré-condições: `game` reconstruído; personagem com uma peça de armadura ou arma no inventário que mude o visual.
- [ ] No barco (aceitar uma missão, antes de começar): equipar a peça pela Battle Inventory → o personagem no barco aparece com ela. Desequipar → a peça some.
- [ ] Sair do barco sem começar → na cidade o personagem aparece com o equipamento escolhido no barco.
- [ ] Aceitar de novo, trocar a peça no barco e começar a fase → o personagem entra na fase com a peça nova (ataque/defesa dela valendo).
- [ ] Dentro da fase, tentar trocar equipamento → recusado (mensagem de que não é possível equipar na batalha); nada muda.
- [ ] Na cidade, equipar e desequipar → o visual muda como antes (não regressão).
Resultado esperado: o visual acompanha o equipamento no barco e na volta à cidade; na fase a troca é recusada.

### DY1 — Ampola de tintura vazia (Clodagh Dye Ampoule)
Pré-condições: `dye_empty_event_cash` no inventário (a `DeliaLab`, cid 639287373299843079, já tem uma); sidecar `.cache/private-content/dye-ample.json` exportado (`python -s -E scripts/content/export_dye_ample.py --output .cache/private-content/dye-ample.json`); `game` reconstruído com este passo; personagem na cidade.
- [ ] Usar a ampola (botão direito) → abre a paleta de cores do cliente; a ampola continua igual no inventário até escolher.
- [ ] Escolher uma cor e confirmar → a ampola vira "Dye Ampoule" colorida (`dye_color_cash`) com a cor escolhida (ícone e dica com a cor); o log do `game` mostra "minimum dye ampoule colored and synchronized".
- [ ] Relogar → a ampola colorida continua com a mesma cor.
- [ ] Fechar a paleta sem escolher → nada muda; usar a ampola de novo reabre a paleta.
Limites conhecidos: tingir uma peça com a ampola colorida (`DyeItemCashMessage`) não está portado; os registros SimpleLog da sessão (candidatos, semente) não são gravados; a ampola de avatar (`dye_empty_avatar_*`) segue o mesmo caminho, mas não foi testada.

### PW1 — Carga (peso) pela classe e pelo nível da personagem
Causa (relato Mirilab, 19/12/2026): o servidor calculava a carga média com a `CharacterBaseLoadInfo` da classe inicial no nível 1 (297,81) para qualquer personagem; o original lê a linha da classe e do nível dela (`StatManager.CalculateItemStat` → `GetMediumLoadWeight(Class, Level)`). No nível 90 o limite é 600,53 (+ Weight Mastery). A redução de peso das maestrias de armadura já era aplicada por peça; o limite é que estava baixo para todo mundo acima do nível 2.
Pré-condições: `game` reconstruído com este passo e perfis reexportados (`npc-scripts.json` com `base_loads`); `Mirilab` (nível 90, Plate Armor Mastery rank 11, Weight Mastery rank 10) com o set Regina feminino (5 peças de 133); para comparar, uma personagem original de nível alto (ex.: Fiona) com armadura pesada.
- [ ] Entrar com a `Mirilab` vestindo o set Regina completo → o peso fica abaixo do limite (carga 515 de 760,53); sem marca de excesso e sem lentidão de movimento ou de recuperação de stamina.
- [ ] Anotar o peso total e o limite que a janela de personagem mostrar → esperado 515 de carga (cada peça 133 − 30 da maestria); relatar os números se forem outros.
- [ ] Com uma personagem original de nível alto, equipar armadura pesada → o limite acompanha o nível (não o do nível 1).
- [ ] Relogar → mesmo resultado.
Limites conhecidos: sem as linhas `base_loads` (perfil antigo) o servidor volta ao valor do nível 1; uma classe/nível sem linha usa −1,0, como o original.

### CC1 — Tier e refino das peças nível 90 pelo painel (Combine Craft)
Causa (relato Mirilab, 19/12/2026): as peças de raid nível 90 (Regina, Braha, Guardião, Lugh) não têm stats nem tipo de refino próprios; o tier, o refino e o rank máximo de scroll vêm das partes do Combine Craft (`docs/future/combine-craft.md`). O painel agora grava as partes como o jogo (`COMBINATION`/`PS_<k>`).
Pré-condições: `game` reconstruído com este passo e `item-enhance.json` reexportado (formato 8); `Mirilab` fora do jogo, com o set Regina feminino (peças sem partes).
- [ ] Painel → personagem → peito da Regina → "Refino e scrolls": aparece "Partes (Combine Craft)" com dois ou três grupos e o aviso de combinação desligada (feminina); botões Azul, Roxo, Laranja.
- [ ] Escolher Laranja → a parte principal fica laranja ("Rare", refino até +15, scroll até rank 9); o tooltip "depois" mostra DEF maior (≈ 793 + 139 no peito) e os stats da parte 2 (STR/INT/DEX/WILL).
- [ ] Refino +10 e um scroll → aplicar; relogar a Mirilab → a peça aparece com o refino, os stats e a cor/tier no tooltip do cliente; o "View combination information" do tooltip mostra as partes (relatar o que aparece).
- [ ] Trocar para Azul → refino máximo cai para +5 (um +10 é recusado); Roxo → +6…+10 conforme a variante.
- [ ] Em jogo, encantar a peça com scroll de rank acima do limite da parte principal → recusado (resultado `LevelConstraint`); dentro do limite funciona.
- [ ] A janela de personagem mostra a defesa e os atributos somando as partes; relatar os números.
Limites conhecidos: refino no ferreiro do jogo para peça combinada passou a funcionar no CC2 (entrada abaixo); partes como itens, combinação no NPC, troca de parte e extração ainda não migradas; a habilidade escolhida fica gravada sem efeito em combate.

### CC1b — Qualidade no tooltip do painel
Pré-condições: `game` reconstruído com este passo; uma peça nível 90 com partes gravadas pelo painel (CC1).
- [ ] Painel → personagem → passar o mouse sobre a peça → nome na cor do tier da parte principal, linha "Qualidade: Azul/Roxo/Laranja · <raridade>" e a seção "Partes (Combine Craft)" com cada parte na sua cor (★ na principal).
- [ ] Peça sem partes ou item comum → sem a linha de qualidade nem a seção de partes.
Limites conhecidos: só o painel; o tooltip do cliente vem do próprio cliente.

### CC2 — Refinar no ferreiro do jogo uma peça nível 90 com partes
Pré-condições: `game` reconstruído com este passo; peça Regina com partes (CC1), por exemplo uma arma ou peça masculina (Combine Craft ligado) e uma peça feminina (desligado); pedras `enhance_stone_lvl5` e `enhance_elixir` e ouro suficientes (painel).
- [ ] Ferreiro (Ferghus) → refinar a peça +0 → +1 → a janela aceita e o refino sobe; os materiais são os do tipo da parte principal (tier laranja: pedra lvl5, 20.000 de ouro no +1).
- [ ] Peça sem partes → o ferreiro recusa como antes (sem tipo de refino).
- [ ] Falhar um refino +9 ou acima numa peça masculina/arma (pode ajustar a chance no painel, Ajustes de jogo) → a peça quebra e metade das partes (arredondado para baixo) volta ao inventário como itens de parte; a mensagem de falha lista as partes.
- [ ] O mesmo numa peça feminina → quebra sem devolver partes (combinação desligada no 1.69).
- [ ] Relogar → refino, partes devolvidas e o estado da peça (ou a peça no armazém de restauração) preservados.
Limites conhecidos: as partes devolvidas ainda não podem ser recombinadas no NPC (CC4) nem mostram seus stats no painel (CC3).

### CC3 — Partes do Combine Craft como itens
Pré-condições: `game` reconstruído com este passo; personagem com espaço no inventário.
- [ ] Painel → dar uma parte (ex.: `combine_apart1_upper_lv90_regina_5_1`) → no inventário do jogo aparece o item de parte; o tooltip do painel mostra DEF da parte + bônus sorteado (793…932 neste exemplo) e, nas partes tier 5 com grupo de habilidade, "Habilidade: …".
- [ ] Dar a mesma parte de novo → o bônus sorteado muda (cada entrega sorteia).
- [ ] Passar o mouse sobre uma peça combinada → cada parte com a sua habilidade, quando houver.
- [ ] Tooltip do cliente da parte → relatar o que mostra (stats e habilidade vêm do `VARIABLESTAT`).
- [ ] Relogar → a parte mantém o mesmo bônus.
Limites conhecidos: a parte ainda não pode ser usada na combinação do NPC (CC4); drops de parte só onde o conteúdo já os tem.

### CC4 — Combinar partes no NPC (Combine Craft)
Pré-condições: `game` reconstruído com este passo e `item-enhance.json` reexportado (feature `CombineCraft`); personagem com 350.000 de ouro e as partes de uma peça masculina ou arma da Regina (painel: dar `combine_wpart1_lv90_regina_5_1`, `combine_wpart2_lv90_…` etc. conforme os grupos da arma; cada parte sai com bônus sorteado).
- [ ] Abrir a combinação do Combine Craft no NPC (relatar qual NPC/menu abre a janela) → a janela lista os grupos da peça e aceita as partes do inventário.
- [ ] Combinar → mensagem de sucesso, a peça nova aparece no inventário, o ouro cai 350.000 e as partes somem. Tooltip do painel: qualidade/tier da parte principal e as partes.
- [ ] Tentar com ouro insuficiente → erro "HasNotGold"; nada muda.
- [ ] Tentar uma peça feminina da Regina → recusado (combinação desligada no 1.69).
- [ ] Relogar → a peça combinada com as partes e os bônus preservados.
Limites conhecidos: troca de parte e extração (CC5) ainda não; habilidades sem efeito em combate (CC6).

### CC5 — Trocar parte de uma peça e extrair parte
Pré-condições: `game` reconstruído com este passo e `item-enhance.json` reexportado (formato 9); uma peça combinada (CC4) e outra parte do mesmo grupo de uma das partes dela; ouro e materiais do grupo de troca (ex.: tier 5 = `ChangingMaterialGroup` 3: 320.000 de ouro, `cloth_lvl5` 15, `skin_lvl5` 15, `iron_ore_lvl5` 20, `gathering_orb_lvl0` 20, `gathering_orb_lvl2` 4) — dar pelo painel.
- [ ] Na janela do Combine Craft, trocar a parte principal pela nova → "ChangingSuccess"; os materiais somem, a parte nova sai do inventário e a peça mostra a parte nova no tooltip do painel (a parte antiga não volta).
- [ ] Trocar a parte principal de uma peça +10 por uma parte que só refina até +5 → recusado (EnhanceLevelConstraint); por uma de tier mais alto → o refino volta a 0.
- [ ] Sem materiais → "HasNotMaterials"; nada muda.
- [ ] Extrair uma parte (opção de decompor/extrair do cliente, relatar onde fica) → custa 2.000 de ouro e dá `combine_material_sign_lv1`; a parte some.
- [ ] Relogar → peça, partes e materiais preservados.
Limites conhecidos: decompor itens que não são partes (Manufacture) não está migrado (sem resposta); habilidades sem efeito em combate (CC6).

### CC6a — Habilidade de item ativa na fase
Pré-condições: `game` reconstruído com este passo; peça masculina ou arma da Regina combinada (CC4) ou com partes pelo painel (CC1), com uma parte tier 5 que tenha habilidade de combate (ex.: arma com `ability_atk_s3ch1_earthquake_lv5`); equipada.
- [ ] Entrar numa fase e lutar → o efeito da habilidade aparece em combate (relatar o que vê: terremoto, escudo de dano etc.).
- [ ] A mesma peça desequipada → sem o efeito.
- [ ] Peça feminina da Regina com habilidade gravada pelo painel → sem efeito (no 1.69 a combinação dela está desligada e o jogo não envia a habilidade).
Limites conhecidos: o bônus de drop por habilidade é o CC6b.

### CC6b — Bônus de drop por habilidade de item
Pré-condições: perfis republicados (`npc-scripts.json` com `abilities`/`quest_groups`) e `game` reconstruído com este passo; peça masculina ou arma da Regina com uma parte tier 5 cuja habilidade é de drop (`ability_etc_s3ch1_drop_bonus_*`, ex.: `..._ore_lvl5_lv4`, 9%), escolhida no painel; equipada. As de `_lv5`/`_lv5_6` exigem o título 420403/420423 adquirido. Só valem nas quests do grupo `S3CH1` (temporada 3, EP1 a EP4: `quest_s3_ep1_regina`, `quest_s3_ep1_01` a `_05`, EP2 Braha, EP3, EP4 Lugh).
- [ ] Numa quest `S3CH1`, quebrar várias vezes os props nomeados que dão o item da habilidade (minério `ore_s3ep1` para `iron_ore_lvl5`; potes `stage*_common`/`erg_s3ep1` para `magic_powder`, `life_erg_crystal`, sinais) → de vez em quando aparece o aviso de sistema "habilidade de item ativada" com o nome da personagem e o nome da habilidade, e um erg extra do item cai para a personagem (pegar e conferir na mochila).
- [ ] A mesma peça numa quest fora de `S3CH1` → nunca aparece o aviso.
- [ ] Habilidade `_lv5` sem o título exigido → nunca aparece o aviso.
- [ ] Peça desequipada antes de entrar na fase → nunca aparece o aviso.
Limites conhecidos: como no original, só o primeiro prop de cada nome num setor pode dar o bônus (os repetidos ganham `_` no nome e não acham tabela); a coleta (`GatheringRock`, pedra de coleta) ainda não está migrada, então o bônus da coleta não acontece; o conteúdo 1.69 não tem habilidade de prop comum (evento 1), só de prop nomeado (evento 2). Em grupo (B5), os outros jogadores também veem o aviso, mas a desistência deles não é conhecida pelo host.

### CC6c — Coleta (pedras de coleta) e bônus de habilidade na coleta
Pré-condições: `game` reconstruído com este passo; personagem com a coleta aprendida (conversa com a Meve, `acquire_manufacture gathering`); uma quest com pedras de coleta, ex.: `quest_s3_ep1_02` a `_04` (`gathering_s3ep1`), `quest_desert_ep2_*`, `quest_mountain`. Para o bônus: peça com habilidade `ability_etc_s3ch1_drop_bonus_orb_lvl2_*` (item `gathering_orb_lvl2`) equipada, numa quest S3 EP1–EP4.
- [ ] Coletar uma pedra comum (`RequiredExp` 0) → o item da pedra chega à mochila com o aviso de item obtido; às vezes aparece "experiência de manufatura +1" e o painel de manufatura mostra a coleta subindo.
- [ ] Coletar a mesma pedra de novo → aviso de sistema de que já coletou (`GATHERING_Fail_AlreadyTaggedUser`), sem item.
- [ ] Pedra rara (`rare_gathering_*`, `RequiredExp` 90) com coleta abaixo de 90 → aviso de pontos de coleta insuficientes, sem item.
- [ ] Com a peça do bônus (`orb_lvl2`) numa pedra `gathering_s3ep1` → às vezes o aviso "habilidade de item ativada" e um `gathering_orb_lvl2` a mais, além do item normal.
- [ ] Sem a coleta aprendida → aviso de pontos de coleta insuficientes.
Limites conhecidos: a coleta em grupo está no roteiro B5 (`B5-multijogador.md`, MP9); a fadiga (`HasRewardPanalty`) não existe na região. O texto exato dos avisos vem do cliente (relatar o que aparece).

### BR1 — Bracelet Crafting (gemas na pulseira)
Pré-condições: `game` reconstruído com este passo e perfil `item-enhance.json` republicado (formato 10); pulseira (`bracelet_skin`/`copper`/`silver`/`gold`, 1 a 4 slots) obtida depois do passo, ou a `bracelet_gold` da MiriLab já reparada; gemas (`gemstone_<tipo>_rank5` custa 5.000 de ouro; `rank3` 98.500) e ouro suficiente.
- [ ] General Store → Bracelet Crafting → arrastar a pulseira → a janela aceita e mostra os slots; as cores são sorteadas por slot e podem se repetir (comprar algumas pulseiras e comparar).
- [ ] Painel → dar 10 `bracelet_gold` de uma vez → cada uma com as suas cores ("Slots de gema" no tooltip), não as mesmas nas dez.
- [ ] Painel → personagem → inventário → passar o mouse na pulseira → "Slots de gema" com a cor de cada slot igual à do jogo, "vazio" ou o nome e o grau da gema encaixada.
- [ ] Arrastar uma gema para o slot do mesmo tipo e confirmar → ouro e uma gema consumidos, o slot fica preenchido, os bônus aparecem no tooltip da pulseira e ela fica vinculada (não negociável).
- [ ] Gema de tipo diferente do slot → recusada; ouro insuficiente → recusada sem consumir nada.
- [ ] Pulseira equipada com gema → os atributos da personagem sobem (ATK/MATK/DEF/HP da gema).
- [ ] Trocar a gema de um slot preenchido (se o cliente oferecer) → novo sorteio dos bônus; se oferecer "manter o anterior", os bônus antigos voltam.
Limites conhecidos: pulseiras criadas antes deste passo não têm slots (o servidor antigo nunca as criava assim); a da MiriLab foi reparada no banco do laboratório.
