# Nível 95: o que é necessário para trazer Donegal e o Dullahan ao 1.69

Status: análise (09/11/2026), pedido do operador. Nada implementado, nada copiado. Os números vêm de `scripts/reverse/na_content_inventory.py`; o inventário completo está em [s3-ep7-donegal-dullahan.md](s3-ep7-donegal-dullahan.md), e os dois episódios anteriores em [s3-ep5-ben-chenner-eochaid.md](s3-ep5-ben-chenner-eochaid.md) e [s3-ep6-berbhe-abominacao.md](s3-ep6-berbhe-abominacao.md). Método, formatos e ferramentas: [00-metodo-e-bloqueios.md](00-metodo-e-bloqueios.md). **Hipótese** marca o que não foi testado no cliente.

## 0. Estado da implementação (19/12/2026)

Decisões do operador (N95-0) aceitas em 19/12/2026 (seção 11: cópia autorizada do EP5 ao EP7, classe substituta primeiro, Berbhe fora, teto 95, EP5 como teste, armas por loja). Implementado e testado fora do cliente; **todo o comportamento no jogo é hipótese até o roteiro `docs/client-tests/N95-nivel-95.md`**.

| Etapa | Estado | Onde |
|---|---|---|
| N95-1 | feito | `scripts/client/stage_na_content.py`, `scripts/content/stage_imports.py`, `scripts/content/stage_additions.json` |
| N95-2 | feito; checkpoint N95-2a aprovado no cliente em 20/12 (Eochaid nasce e luta no `3_19`); relato de 21/12 corrigido por dados (N95-2d: infecção sai pela animação, baús de gancho ligados com ela; `scripts/client/eochaid_fixes.py`), cliente pendente | `scripts/client/patch_npc_entities.py`: `npc_eochaid` e mais 5 nomes do NA sobre `CNPC_NormalMonster` (no NA as 6 classes herdam direto da base `CHeroes_AI_BaseActor`, como o NormalMonster; ele sobrescreve 8 métodos da base, o Lugh 29); setor 15100 no `3_19`; drops do Eochaid e do Lugh |
| N95-3/4/5 | feito no banco e nos arquivos, cliente pendente | raid `quest_s3_ep7_dullahan` revelada no quadro (`QuestSet` 36), setor 17100 no `3_23` do NA, `MonsterInfo` escalado pela proporção do Lugh, teto 95 |
| N95-6 | feito no banco e nos arquivos (N95-6b, 21/12), cliente pendente | 18 armas e escudos + `draker_dullahan` na loja do Ferghus; peças e materiais; N95-6b: armas, escudos e placas da Abominação para as 12 classes (loja), placas do Dullahan (`models/armor/devilsine`), armaduras de tecido e avatares dos dois (`models/armor/dullahan`, `models/armor/eochaid`), anéis do Dullahan e cintos da Abominação na Bryn, Combine Craft e receitas das armas e placas, Essência do Eochaid no drop (brinco da Bryn); **fora:** `underseal`/`truth`, variações "rare"/CN, a raid da Abominação |
| N95-7 | feito no banco e nos arquivos preparados (22/12), cliente pendente | N95-7a–g: as sete batalhas livres no quadro (`S3EP7` ligada), setores 17011–17071 reconstruídos nos 13 mapas `3_22*` (`sectors` com `rooms` em `stage_additions.json`), 16 monstros comuns do EP7, drops dos chefes e comuns; tabela fase → mapa em [s3-ep7-donegal-dullahan.md](s3-ep7-donegal-dullahan.md), seção 5a; mecânicas próprias na N95-8 |
| N95-8, N95-9 | pendente | mecânicas próprias, Combine Craft, EP6/Berbhe, história `S3E07` |

## 1. Resposta curta

O conteúdo de nível 95 do NA é o episódio **S3 EP7**: a região **Donegal** (`QuestSet` 36, "Lv. 95 - 100"), com 7 batalhas e a raid do **Dullahan** (`quest_s3_ep7_dullahan`, "The Missing Soul"), mais o conjunto de equipamento de nível 95 (uma arma do Dullahan por tipo de arma, armadura de placas, materiais e receitas de *Combine Craft*).

Para ele funcionar no cliente e no servidor 1.69 faltam sete coisas, em ordem de custo:

| # | O que falta | Tamanho medido | Custo |
|---|---|---|---|
| 1 | **Código nativo dos monstros** no `server.dll`/`client.dll` 1.69: `CNPC_Dullahan` (+ `CNPC_Ghost`, a alma), `CNPC_DeathFreeze`, `CNPC_Priest` e `CNPC_Morbus` (os monstros comuns da região) | 34 símbolos próprios do Dullahan; 29 eventos de animação desconhecidos do 1.69 nos roteiros | **alto** (é o bloqueio) |
| 2 | **Mapas:** 16 BSPs (`3_22a`–`3_22h_mboss`, `3_23`, `3_23_ds`, `3_23_ending`) | 540,8 MiB | baixo se a hipótese do formato se confirmar |
| 3 | **Arquivos:** modelos, materiais, efeitos, sons, ícones, cenas | 1.765 arquivos, 531,8 MiB; ao menos 28 `.mdl` v45 a converter e 12 VMT `heroes_pbs` nas pastas maiores | médio (ferramentas existem para classe, falta a variante de monstro) |
| 4 | **Linhas escritas à mão no servidor:** `Sectors`, `Entity`/`EntityAttribute` (spawns) e `MonsterDropItemInfo` (pesos) das 8 fases | o cliente NA não as tem | médio–alto (reconstrução) |
| 5 | **Banco convertido** nos dois lados: 8 fases, 59 dificuldades, 33 objetivos, 47 linhas de monstro, 251 itens (209 do Dullahan mais as peças comuns `_lv95`), receitas | tabelas que o 1.69 já tem | médio |
| 6 | **Teto de nível** 90 → 95 e o nome da região no quadro | 3 pontos de dados | baixo |
| 7 | **História** `S3E07` (14 linhas, 931 textos) e a cidade de Berbhe | roteiro é do servidor; a cidade exige código de cliente | alto; **dispensável** no primeiro corte |

Download a mais para o jogador: ≈ 1,07 GiB (seria a versão 5 do cliente no launcher; virou a camada 4 da receita em 20/12/2026, `docs/future/game-launcher.md` 4.7).

## 2. Onde o 1.69 está hoje

- Teto de nível 90 (`FeatureMatrix.MaxLevel` = 90 no servidor e no cliente).
- Último episódio ligado: S3 EP4 (Lugh). O EP5 (Eochaid) tem os dados e os mapas, mas não a classe nativa do chefe, e a *feature* `S3EP5` está vazia para `ZH-TW-X-GM`.
- Entre o 1.69 e o nível 95 há **dois episódios**: EP5 (Ben Chenner, nível 90) e EP6 (centro de Berbhe e a Abominação, nível 90, `QuestSet` 35). Não são obrigatórios para jogar o EP7, mas:
  - o `CNPC_Morbus` (infectados) aparece nos mapas dos três episódios (`3_16`–`3_18`, `3_20a`–`k`, `3_22a`–`h`);
  - os modelos `kobold3`, `goblin3`, `ogre2`/`ogre3` das batalhas de Donegal entram no EP6;
  - o Eochaid é o teste mais barato do método (só falta a classe).

## 3. Teto de nível 95

| Ponto | Onde | Hoje | Mudança |
|---|---|---|---|
| `MaxLevel` | `FeatureMatrix` do servidor e do `heroes.db3` do cliente | 90 | 95 |
| Experiência por nível | `LevelUpExpInfo` (existe no servidor e no cliente; 200 linhas no servidor) | níveis 90+ com `Feature` = `Disable` | ligar as linhas 90–94 (os valores já estão lá: 15.603.870 para o 90 → 16.468.598 para o 94) |
| Peso base por nível | `CharacterBaseLoadInfo` (servidor) | vai até o nível 100 | nada |
| Texto da faixa | `GameUI_Heroes_Quest_Set_Level_36` | não existe no 1.69 | acrescentar ("Lv. 95 - 100") |

- No Rust, a progressão lê `LevelUpExpInfo` e `MaxLevel` pelo perfil exportado (`scripts/content/export_npc_scripts.py`): é reexportar e testar o ganho de nível 90 → 91.
- **A conferir:** habilidades com `SkillRankInfo.LevelConstraint` acima de 90 e AP por nível; o painel (`admin_progression`) já usa `progression.max_level()`.
- No `FeatureMatrix` do NA, `S3EP7` entrou no `EN-US` na versão 4.00.00 e está vazio para `EN-EU`: o EU nunca recebeu o EP7, então não existe "1.69 com Dullahan" oficial para comparar.

## 4. A região no quadro do barco

- O quadro agrupa as fases por `QuestInfo.QuestSet`. O cliente monta o nome com `#GameUI_Heroes_Quest_Set_%d` e a faixa com `…Quest_Set_Level_%d` (as duas *strings* de formato existem no `client.dll` 1.69). Para Donegal bastam, **por hipótese**, as fases com `QuestSet` 36 no `heroes.db3` do cliente e as chaves `GAMEUI_HEROES_QUEST_SET_36` = "Donegal" e `…_LEVEL_36` = "Lv. 95 - 100" no texto.
- As fases S3 do 1.69 usam os conjuntos 30–34 com `QuestGroupID` `S3CH1`/`S3CH2`; as do EP7 usam 36 com `S3CH1`. **A conferir no cliente** se o quadro da Temporada 3 (`shiplistdialog.gfx`) mostra um conjunto novo sem arte própria: teste barato, uma fase clonada com `QuestSet` 36.
- **Berbhe:** no NA, do EP6 em diante a história acontece na cidade de Berbhe (`t04.bsp`) e o embarque é pelo cais próprio (`lobby_multiplayer_berbe.bsp`, bloco `berbe` de `scripts/lobby_data.txt`). O `client.dll` 1.69 não tem nenhuma *string* `berbe` (o NA tem `EnterBerbeFromColhen`, `EnterBerbeFromRochest`, `cc_enter_berbe_from_colhen` e o diálogo `SailingMapDialog`). A cidade é, portanto, **código de cliente novo** (estados de jogo, viagem, mapa da cidade), não só arquivos.
- **Recomendação para o primeiro corte:** não trazer Berbhe. Oferecer Donegal no quadro do barco que já existe (Colhen/Rocheste, `s3_lobby_multiplayer*`). O `lobby_data.txt` do 1.69 tem outra estrutura (`combat`/`expedition`) e não precisa mudar.

## 5. Fases

| Fase | Título | Alvo principal | Classe do alvo | Mapa do chefe (pelo lump de entidades) |
|---|---|---|---|---|
| `quest_s3_ep7_saw_free_battle` | A Long, Dark Path | `npc_kobold saw` (Eviscerator) | Kobold (1.69 tem) + modelo `kobold3` | região `3_22*` |
| `quest_s3_ep7_dubanak_free_battle` | Frozen Land | `npc_deathfreeze dubanak` (Duvanak) | **DeathFreeze** (falta) | `3_22d` cita a classe |
| `quest_s3_ep7_creta_ice_free_battle` | Nothing to Lose | `npc_creta ice_boss` (Conall Cernach) | Creta (1.69 tem) + modelo novo | região `3_22*` |
| `quest_s3_ep7_cannon_free_battle` | You Only Live Once | `npc_kobold cannon` (Abadok) | Kobold + `kobold3` | região `3_22*` |
| `quest_s3_ep7_arcbard_free_battle` | Impermanence | `npc_deathfreeze arcbard` (Erkanbald) | **DeathFreeze** | região `3_22*` |
| `quest_s3_ep7_ice_spell_free_battle` | A Clue | `npc_priest ice_spell` (Cardante) | **Priest** (falta) | região `3_22*` |
| `quest_s3_ep7_johanus_free_battle` | What to Believe In | `npc_deathfreeze johanus` (Johanus) | **DeathFreeze** | `3_22h_mboss` (ator `actor_johanus`) |
| `quest_s3_ep7_dullahan` (raid) | The Missing Soul | `npc_dullahan general` | **Dullahan** + **Ghost** | `3_23` |

- Objetivos de bônus: `weakpoint_break npc_dullahan general` e `spirit_separation` (os dois dependem de mecânica nativa: ponto fraco e separação da alma), `armorbroken`, `kill.+kick.*`, `get item iron_ore_lvl5`.
- Recompensa da raid: 2.400.000 de EXP, 64.700 de ouro e `slayer_stamp_limit>slayer_stamp` (troca de item, pendência conhecida do B2).
- **O que não se copia:** qual BSP cada batalha usa, em que ordem, e o que nasce em cada sala. No 1.69 isso é `Sectors` + `Entity`/`EntityAttribute`, que o cliente NA não tem. Os BSPs trazem as âncoras: salas com `spawn_point_room<N>_m<M>` ou `spawn_point_<a>_<b>_<c>`, gatilhos `trig_door*`, `trig_lock_*`, `trig_infection*`, `round_countdown_trigger`. A sequência das batalhas livres é reconstrução (jogando no NA ou por vídeo); a da raid é direta.
- **Raid, linhas do servidor (molde: `quest_s3_ep4_lughlamhfada`, setor 14100, 4 entidades):**
  - `Sectors`: (`quest_s3_ep7_dullahan`, 1, *SectorID novo*, `3_23`, peso 100);
  - `trigger_once` `trig_boss` (no NA o próprio BSP já liga `trig_freeze`, `trig_invincible`, `trig_assist_freeze`, `trig_teleport_assist`);
  - `npc_template_maker` `npc_boss`: `TemplateName` = `npc_dullahan general`, `DestinationGroup` = `boss_spawn`, `MaxNPCCount` 1, `MaxLiveChildren` 1, `DropItem` (núcleos) e `OnAllSpawnedDead` para parar a música;
  - as almas nascem em `ghost_spawn_01`/`ghost_spawn_02` por código do chefe (`TASK_DULLAHAN_SPIRIT_SEPARATION`), não por spawner.

## 6. Monstros

| Classe | No `server.dll` 1.69 | Símbolos próprios no NA | O que o código faz (pelos nomes) |
|---|---|---|---|
| `CNPC_Dullahan` | **não** | 34: `SCHED_DULLAHAN_SPIRIT_BATTLE`, `…_ATTACK_SEAL`, `…_SHIELD`, `…_MOVE_TO_CENTER`, `…_ROUTE_BLOCKED_ATTACK`, `…_RETURN_NORMAL_BATTLE`; `TASK_DULLAHAN_SPIRIT_SEPARATION`/`COMBINE`, `…_EQUIP_SHIELD`, `…_TARGET_SEAL`; `AE_DULLAHAN_STORM_BOLT_*`, `…_SHIELD_CREATE/REMOVE`, `…_GHOST_FUSION`; ConVar `dullahan_separation_time`; `models/monster/dullahan/spirit_bomb.mdl`, `effects/monster/S3_dullahan/head_bomb.efx`, texto `GameUI_Heroes_dullahan_bomb_count` | luta com a alma separada, selo no alvo, escudo, raio, bombas de espírito com contagem |
| `CNPC_Ghost` | **não** | `AE_GHOST_MOVE_TO_DULLAHAN`, `AE_GHOST_MARK_TARGET` | a alma do Dullahan (`npc_ghost`, 10.040.625 de HP) |
| `CNPC_DeathFreeze` | **não** | 2 eventos, 4 ConVars de salto | três subchefes (Duvanak, Erkanbald, Johanus), 114 arquivos de modelo |
| `CNPC_Priest` | **não** | — | Cardante e os sacerdotes comuns |
| `CNPC_Morbus` | **não** | (EP5) | infectados comuns de Berbhe e Donegal |
| Kobold, Creta, Goblin, Ogre | sim | — | variações e modelos novos (`kobold3`, `ogre3`, `creta_ice_boss`): só texto e arquivos |

- `MonsterInfo` do Dullahan no NA: nível 95, HP 10.442.250, ATK 19.400, DEF 17.500 (linha `S4EP1&&!S4EP4`; usar a linha `!S4EP1&&!S4EP4`, a original, com DEF 18.500). Copiável.
- `npc_variations.txt`: o bloco `npc_dullahan` tem os modos de ataque por faixa de HP (`mode_attack` → `mode_attack_hp_lv1`…) e a lista `ai_action` com pesos. Isso é texto e funciona com qualquer classe que leia o formato comum.
- Roteiros de animação (`_dullahan_attack_motion.txt`, 340 KB, e mais três): 132 eventos distintos nos modelos da região, 29 desconhecidos do 1.69: 13 próprios (`AE_DULLAHAN_*`, `AE_DEATHFREEZE_*`, `AE_GHOST_*`) e 16 genéricos do NA (`AE_CL_ENABLE_EFFECT`, `AE_WEAPON_PLAY_SEQUENCE`, `AE_WEAPON_ENABLE/DISABLE_ATTACK_POINTS`, `AE_WEAKPOINT_EVENT`, `AE_SCALE_BONE_*`, `AE_NPC_TELEPORT_TO_MARK_PLAYER`…). **Hipótese:** o 1.69 ignora evento desconhecido com aviso no console; se não ignorar, a preparação precisa retirá-los.
- **Caminho recomendado** (seção 4 do método): classe substituta primeiro (o Dullahan anda, usa os golpes do roteiro e morre), depois as mecânicas uma a uma. Sem a separação da alma, o objetivo `spirit_separation` e a recompensa dele ficam fora.

## 7. Drops

- **Lista do NA** (`MonsterDropKeyItemInfo`, dificuldades 2, 3 e 5, 33 itens):
  - peças de combinação do chefe: `combine_wpart1_lv95_dullahan_5_1`, `combine_shieldpart1_…`, `combine_lshieldpart1_…`, `combine_apart1_{head,upper,lower,hand,foot}_lv95_dullahan_5_1`;
  - peças comuns do nível: `combine_wpart2`–`5_lv95_5_1`, `combine_apart2`–`3_lv95_5_1`;
  - `sealed_power_dullahan`, `spellbook_material_fomorbook_s3ep7`, `randomitem_heromode_box`;
  - 15 pergaminhos de encantamento: `remember`, `repeatsay`, `time`, `injustice`, `justice`, `fresh`, `undead`, `delicate`, `underseal` (prefixos); `expedition`, `echo`, `stigma`, `judgment`, `convict`, `truth` (sufixos). Treze já existem em `EnchantInfo` do 1.69; **`underseal` e `truth` são novos** (trazer `EnchantInfo`/`EnchantStatInfo`).
- **Pesos:** não existem no cliente. Molde no servidor 1.69: a Regina (`MonsterID` 781) tem 420 linhas em `MonsterDropItemInfo` = 70 itens × 6 dificuldades (1–5 e 99), com as peças `combine_*_lv90_regina_<grau>_<n>` em pesos 110–4.600 e `IsAbsolute` verdadeiro. Trocar `lv90_regina` por `lv95_dullahan` reproduz a estrutura; os pesos ficam como decisão de servidor (ajustáveis depois pelo painel).
- O servidor 1.69 **não tem drop de nenhum chefe depois do monstro 800**: o Lugh (803) também não tem. Vale escrever os dois juntos.
- Drops de monstros comuns, props, baús e núcleos de história (`PropItem*`, `StoryLineDropItemInfo`) das batalhas livres: reconstrução pelo molde do EP4.

## 8. Armas e armaduras de nível 95 por classe

O NA tem uma arma do Dullahan por tipo (36) mais dois escudos. O laboratório suporta 19 desses itens (12 classes: as 10 do 1.69, Delia e Miri). Todas as armas: nível 95, ATK e MATK 14.800 (a espada grande, por exemplo: velocidade 9, crítico 67, equilíbrio 68, `EnhanceType` `WEAPON_LVL5_15`).

| Classe | Item | Modelo no NA (`models/weapon/<tipo>/…`) |
|---|---|---|
| Lann | `dualsword_dullahan`, `dualspear_dullahan` | `dualsword_s3_chapter2_ep3.mdl`, `dualspear_s3_chapter2_ep3.mdl` |
| Fiona | `longsword_dullahan`, `longhammer_dullahan`, `smallshield_dullahan`, `largeshield_dullahan` | `longsword_s3_chapter2_ep3.mdl`, `hammer_s3_chapter2_ep3.mdl`; escudos: `CostumeType` 74 e 75, modelo não resolvido pelo script (conferir `scripts/shields.txt`) |
| Evie | `staff_dullahan`, `scythe_dullahan` | `staff_s3_chapter2_ep3.mdl`, `scythe_s3_chapter2_ep3.mdl` |
| Karok | `pillar_dullahan`, `blaster_dullahan` | `pillar_s3_chapter2_ep3.mdl`, `blaster_s3_chapter2_ep3.mdl` |
| Kai | `bow_dullahan`, `crossgun_dullahan` | `bow_s3_chapter2_ep3.mdl`, `crossgun_s3_chapter2_ep3.mdl` |
| Vella | `dualsword_dullahan`, `dualblade_dullahan` | `dualsword_s3_chapter2_ep3.mdl`, `dualblade_s3_chapter2_ep3.mdl` |
| Hurk | `greatsword_dullahan` | `greatsword_s3_chapter2_ep3.mdl` |
| Lynn | `battleglaive_dullahan` | `battleglaive_s3_chapter2_ep3.mdl` |
| Arisha | `longblade_dullahan` | `longblade_s3_chapter2_ep3.mdl` |
| Sylas | `phantomdagger_dullahan` | `phantomdagger_s3_chapter2_ep3.mdl` |
| Delia | `bastardsword_dullahan` | `bastardsword_s3_chapter2_ep3.mdl` |
| Miri | `draker_dullahan` | `draker_dullahan.mdl` (a linha do item já está no laboratório, o modelo não) |

- Nenhum desses modelos existe no laboratório. O nome interno do conjunto é `s3_chapter2_ep3` (modelos, ícones `eq_<tipo>_s3_chapter2_ep3`, cena `sound/cutscene/S3_CH2_EP3_dullahan`).
- O item aponta para o modelo pelo `EquipItemInfo.CostumeType`, que é a chave de um bloco em `scripts/weapon_<tipo>.txt` (tabela completa em [s3-ep7-donegal-dullahan.md](s3-ep7-donegal-dullahan.md), seção 7); esse bloco precisa ser mesclado no script do 1.69 junto com o modelo.
- **Ficam de fora** 19 armas de tipos que o 1.69 não tem: `teide` (Hurk) e `blute` (Lynn), `whip` (Arisha), e as das 16 classes que não existem aqui.
- **Armaduras:** `PLATE_ARMOR` (5 peças, `ClassRestriction` `all`) e dois conjuntos `CLOTH` de 5 peças por corpo (`female`, `man`); modelos em `models/armor/dullahan` (178 arquivos, 12 `.mdl` v45). O corpo feminino do NA em armaduras já mostrou pele atravessando a peça (seção 3.7 do porte da Miri): a mesma correção se aplica.
- **Fabricação:** as armas saem de *Combine Craft* (`CombineCraftInfo` 40 linhas, `CombineCraftPartsInfo` 27, `CraftShopInfo` 47, `ManufactureRecipeInfo` 46, `RecipeMaterialInfo` 288; todas tabelas que o 1.69 tem). **O Combine Craft é a pendência do item 5 do B3 no servidor Rust.** Sem ele as peças caem mas não viram arma. Alternativas para o primeiro corte: entregar as armas prontas por loja ou pelo painel.
- **Não vêm:** reforja e afinação (`ReforgeInfo`, `ReforgeMaterialInfo`, `ItemTuning*`), que o 1.69 não tem.
- Importação: mesma conversão de `scripts/content/class_imports.py` (colunas do 1.69, `ClassRestriction` em máscara), com seleção por item em vez de por classe.

## 9. História e textos

- A história `S3E07` tem 14 linhas (`M01_INTRO` … `M09_END`, `S01`–`S05`) e 931 chaves de texto no NA; passa em Berbhe (falas com Bryn, Ceara na loja de Berbhe).
- O roteiro das histórias é do servidor e não vem no cliente. Reescrever exige a cidade.
- **Primeiro corte sem história:** as fases aparecem pelo nível (`AutoGiveLevel`/revelação) ou pelo painel (progressão). Os 554 textos de fases, monstros e itens entram por mescla.

## 10. Ordem de trabalho sugerida

Cada linha é uma etapa com teste focado; **C** marca checkpoint de cliente.

| Etapa | Entrega | Teste |
|---|---|---|
| N95-0 | Decisões do operador (seção 11) | — |
| N95-1 | Preparador de conteúdo de fase (variante do `stage_na_class.py`) e extensão das camadas de adição para as tabelas de fase | testes Python dos conversores |
| N95-2 | EP5 pelo caminho A: entidade `npc_eochaid` sobre classe substituta, *feature* ligada, setor e drops escritos | **C:** Eochaid nasce e luta no `3_19` |
| N95-3 | Mapa `3_23` e arquivos do Dullahan no laboratório; fase de laboratório vazia | **C:** o mapa carrega |
| N95-4 | `npc_dullahan` e `npc_ghost` sobre classe substituta; roteiros limpos dos eventos desconhecidos | **C:** o Dullahan luta e morre |
| N95-5 | Teto 95, `QuestSet` 36 no quadro, fase da raid completa (banco dos dois lados, setor, drops) | **C:** raid pelo quadro até a recompensa; relogin |
| N95-6 | Itens de nível 95 das 12 classes (armas, armadura, materiais, encantamentos novos) | **C:** equipar cada arma; modelo e ícone |
| N95-7 | Batalhas livres de Donegal (`DeathFreeze`, `Priest`, `Morbus`; setores e spawns reconstruídos) | **C:** uma batalha por subchefe |
| N95-8 | Mecânicas próprias do Dullahan (separação da alma, selo, escudo, raio) e do Eochaid (`CNPC_Eochaid`: escalada e queda `TASK_EOCHAID_CLIMB_*`, reação à quebra do olho pelo gancho `SCHED_EOCHAID_WEAKPOINT_BREAK`, montaria `AE_EOCHAID_MOUNTING`/`DISMOUNTING`, balistas do céu `AE_EOCHAID_*_ENV_BALISTA_*` e `cc_env_ballista_manager_regist_in_eochaid`, pele infectada `AE_CL_TEXTURE_TRANSITION`, troca de modo `AE_EOCHAID_FORCE_AI_MODE`/`RANDOM_CHANGE_MODE`), uma por etapa. Por dados em 22/12 (cliente pendente, N95-2e/2f/3s): quebra da infecção com lança, monstrinhos `npc_worm`, bomba das placas com separação e fusão da alma. Continua nativo: escalada, pendura e montaria do Eochaid, balistas do céu, contagem de bombas, câmera da batalha da alma, efeitos do escudo | **C:** cada mecânica |
| N95-9 | Opcionais: Combine Craft (B3 item 5), EP6, Berbhe, história | — |

## 11. Decisões que são do operador

1. **Copiar os arquivos do NA** deste conteúdo para o laboratório (a autorização dada para a Miri não se estende sozinha).
2. **Classe substituta ou reconstrução** do Dullahan (seção 4 do método): recomendo a substituta primeiro.
3. **Berbhe:** recomendo deixar fora e oferecer Donegal no quadro que já existe.
4. **EP5 e EP6 antes** do EP7, ou direto ao Dullahan: recomendo só o EP5 como teste do método (N95-2).
5. **Teto 95** para todos ou só no laboratório.
6. **Como as armas chegam** enquanto o Combine Craft não existir: loja, painel, ou esperar o item 5 do B3.
7. **Quando:** este trabalho é uma trilha paralela, como as classes novas; não muda a ordem do B5.

## 12a. Levantamento de 21/12/2026: o que falta da história e das fases do Dullahan

Pedido do operador (21/12): "só tem a fase do Dullahan, bem incompleta; falta toda a história e as fases até chegar nele, com textos completos, e a fase e os inimigos funcionais". Medido no NA (`heroes.db3`, `resource/story_replay/english`) e no servidor 1.69 (`Data/XML`, `heroesContents.db3`):

| Peça | No NA | No laboratório | Falta |
|---|---|---|---|
| Linhas de história da Temporada 3 depois do EP3 | `StoryLineInfo`: S3E04 8 linhas, S3E05 9, S3E06 21, S3E07 15 | só `S3E04_M01_Intro`, desligada (`Disable`) | 52 linhas, os objetivos de fase (`StoryGoalInfo`, ≈ 600 linhas: `talk_to`, `QuestClear`, `has_item`, `Reveal`/`Proceed`/`Complete`) e a ordem das batalhas (`ChainBattleInfo`, 8 do EP7) |
| Diálogos | só o texto de releitura (`story_replay/english/MainStream_S3/S3E07_M01_Intro.txt`…), em inglês | os XML do servidor (`Data/XML/Season3_Episode<N>`) vão até `S3E04_M01_Intro.xml` | os XML das 52 linhas, escritos a partir do texto de releitura (o formato é `Phase` → `Goal` + `Talk id=<NPC>` → `Do` → `talk`/`button_set`) |
| NPCs da história | EP6 e EP7 acontecem em **Berbhe** (`Stage` = `Berbe`): Ceara, Caithleann, Machina, Meer, Ruderek, Gertrud, Reshau, Romu, Remu | Colhen e Rocheste; Berbhe não existe (código de cliente, seção 4) | ou Berbhe (cidade nova no cliente), ou os diálogos com NPCs que o 1.69 tem |
| Batalhas livres do EP7 | 7 fases (`quest_s3_ep7_*_free_battle`), na ordem da história: Eviscerator → Cardante → Duvanak → Conall Cernach → Erkanbald → Cardante → raid → Johanus | importadas e ocultas (`S3EP7` desligada) | setores e spawns (o cliente NA não tem `Sectors`/`Entity`: reconstrução pelos pontos dos BSPs `3_22a`–`3_22h_mboss`), drops, objetivos de bônus |
| Inimigos | `CNPC_DeathFreeze` (Duvanak, Erkanbald, Johanus), `CNPC_Priest` (Cardante), `CNPC_Morbus`, Kobold/Creta/Goblin/Ogre com modelos novos | as 3 classes novas já ligadas sobre `CNPC_NormalMonster` (`patch_npc_entities.py`), modelos e roteiros do EP7 na cópia | linhas de `MonsterInfo` dos monstros comuns de cada sala e o teste de cada um em combate; mecânicas próprias na N95-8 |
| Raid do Dullahan | mecânica da alma separada, selo, escudo, raios | Dullahan sobre a classe substituta, sem as mecânicas | N95-8 (classe nativa) |

**Ordem proposta** (cada linha uma etapa com roteiro de cliente):
1. **N95-7a–g:** as 7 batalhas livres de Donegal jogáveis pelo quadro, uma por etapa (setores, spawns, drops, `S3EP7` ligada fase a fase), começando pela do Eviscerator (Kobold, classe que o 1.69 tem) para validar os BSPs `3_22*`; depois as de DeathFreeze e Priest.
2. **N95-9a:** história do EP7 (as 15 linhas, objetivos e diálogos em inglês do NA), com a cadeia de batalhas; depende da decisão sobre Berbhe.
3. **N95-9b:** histórias do EP4 (resto), EP5 e EP6, na mesma forma.
4. **N95-8:** mecânicas próprias do Dullahan e do Eochaid.

**Atualização de 21/12/2026:** o estudo [02-berbhe-cidade-e-historia.md](02-berbhe-cidade-e-historia.md) mediu a opção (b) e mostrou que a cidade é quase toda dado (≈ 10 pontos de DLL); ela passa a ser a recomendada.

**Decisão do operador pendente (D-N95-H):** onde a história do EP6/EP7 acontece: (a) recomendado: com NPCs que o 1.69 já tem (Ceara e Marrec existem; as falas de Caithleann, Machina, Meer, Ruderek e Gertrud passam a NPCs de Colhen/Rocheste, texto do NA sem mudança); (b) Berbhe como cidade nova (código de cliente: estados de jogo, viagem, mapa `t04.bsp`; custo alto); (c) sem história (só as fases pelo quadro).

## 12. Riscos

- **Hipótese central não testada:** que o 1.69 aceita uma entidade nova sobre a classe de outro monstro e que os roteiros do NA rodam nela. O N95-2 existe para testar isso com o menor custo.
- **Hipótese:** BSP do NA carrega no motor 1.69 (mesma versão e mesmos lumps; props com material `heroes_pbs` podem ficar sem textura até a troca de shader).
- Os spawns e pesos reconstruídos não serão iguais aos do NA.
- A raid é para grupo: depende do multijogador do B5 (aceite no cliente pendente).
- Sem a classe própria, os objetivos `weakpoint_break` e `spirit_separation` não disparam.
