"""Catálogo dos conteúdos do NA medidos por na_content_inventory.py (um documento por entrada).

Campos: slug (nome do arquivo), title, group, quests (regex sobre QuestInfo.ID), keywords (nomes usados em
arquivos, mapas, itens, textos e símbolos nativos), file_keywords (só para arquivos, quando o nome é ambíguo),
maps (globs de BSP), map_keywords, items (trechos de ItemClass), monsters (classe, variação) além dos alvos
das fases, story (prefixo das histórias nos textos), qprefix (prefixo das fases para a busca por tabela),
scan (termos da busca por tabela), native (palavras dos símbolos nativos), paths (globs de arquivos), notes.
"""

GROUPS = [
    ('s3', 'Temporada 3 (continuação do que o 1.69 tem)'),
    ('redeemers', 'Redeemers (`QuestSet` 9000)'),
    ('s4', 'Temporada 4'),
    ('weekly', 'Raids semanais'),
    ('system', 'Modos, sistemas e conteúdo reaproveitado'),
]


def boss(slug, title, group, quests, keyword, maps, **extra):
    spec = {'slug': slug, 'title': title, 'group': group, 'quests': quests, 'keywords': [keyword], 'maps': maps,
            'items': [f'_{keyword}'], 'qprefix': None}
    spec.update(extra)
    return spec


CONTENTS = [
    # ---------------- Temporada 3
    {'slug': 's3-ep5-ben-chenner-eochaid', 'title': 'S3 EP5 — cume de Ben Chenner: Eochaid e Morbus', 'group': 's3',
     'quests': r'^quest_s3_ep5_', 'keywords': ['eochaid', 'morbus'], 'maps': ['3_16', '3_17', '3_18', '3_19', '3_19_ex'],
     'items': ['_eochaid'], 'story': 'S3E05', 'qprefix': 'quest_s3_ep5',
     'monsters': [('npc_eochaid', 'general'), ('npc_morbus', None)],
     'notes': """
**Estado no 1.69:** conteúdo pela metade. O banco do servidor e do cliente já têm as 3 fases, os mapas `3_16`–`3_19`, os modelos e o bloco de
`npc_variations.txt`, mas a *feature* `S3EP5` está desligada (`ZH-TW-X-GM` = vazio) e o `server.dll` 1.69 não tem `CNPC_Eochaid` nem `CNPC_Morbus`.
É o conteúdo mais barato em arquivos e o primeiro teste do método de classe nativa nova para monstro. Pré-requisito natural do nível 95."""},
    {'slug': 's3-ep6-berbhe-abominacao', 'title': 'S3 EP6 — Berbhe (cidade e cais), centro de Berbhe e a Abominação', 'group': 's3',
     'quests': r'^quest_s3_ep6_', 'keywords': ['habitant'], 'file_keywords': ['habitant', 'berbe'],
     'maps': ['3_20*', '3_21', 't04', 't04_*', 'lobby_multiplayer_berbe*'], 'items': ['_habitant'], 'story': 'S3E06', 'qprefix': 'quest_s3_ep6',
     'notes': """
**Região nova:** `QuestSet` 35, "Downtown Berbhe" (o texto do 1.69 já tem a chave 35, em coreano). É aqui que o NA introduz a cidade de **Berbhe**
(`t04.bsp`) e o cais próprio (`lobby_multiplayer_berbe.bsp`, bloco `berbe` de `scripts/lobby_data.txt`). O `client.dll` 1.69 não tem nenhuma
string `berbe` (o NA tem `EnterBerbeFromColhen`, `EnterBerbeFromRochest`, `cc_enter_berbe_from_colhen`): **a cidade exige código de cliente novo**.
Sem a cidade, as fases podem ser oferecidas no quadro de Rocheste/Colhen (o quadro lista por `QuestSet`), que é o caminho recomendado para o primeiro corte.
A raid é `quest_s3_ep6_habitant` (Abominação), classe nativa `CNPC_Habitant`."""},
    {'slug': 's3-ep7-donegal-dullahan', 'title': 'S3 EP7 — Donegal e Dullahan (nível 95)', 'group': 's3',
     'quests': r'^quest_s3_ep7_', 'keywords': ['dullahan', 'deathfreeze'], 'file_keywords': ['dullahan', 'deathfreeze', 's3_chapter2_ep3', 's3_ch2_ep3'], 'maps': ['3_22*', '3_23', '3_23_ds', '3_23_ending'],
     'items': ['dullahan', '_lv95'], 'story': 'S3E07', 'qprefix': 'quest_s3_ep7',
     'monsters': [('npc_ghost', None)],
     'notes': """
**Região nova:** `QuestSet` 36, "Donegal", faixa "Lv. 95 - 100". Seis batalhas livres mais a raid `quest_s3_ep7_dullahan` ("The Missing Soul").
A análise completa do pedido (teto de nível, região no barco, fases, monstros, drops, armas por classe e ordem de trabalho) está em
[01-nivel-95-dullahan.md](01-nivel-95-dullahan.md); este arquivo é o inventário medido."""},
    {'slug': 's3-ep8-aes-sidhe', 'title': 'S3 EP8 — Aes Sidhe', 'group': 's3', 'quests': r'^quest_s3_ep8_(aessidhe|ex_story)',
     'keywords': ['aessidhe'], 'maps': ['3_24', '3_24_ending'], 'items': ['_aessidhe'], 'story': 'S3E08', 'qprefix': 'quest_s3_ep8'},
    {'slug': 's3-ep8-arcana', 'title': 'S3 EP8 extra — Arcana (Jardin)', 'group': 's3', 'quests': r'^quest_s3_ep8_extra_arcana',
     'keywords': ['arcana'], 'maps': ['3_25', '3_25_ending'], 'items': ['_arcana'], 'qprefix': 'quest_s3_ep8_extra'},
    {'slug': 's3-ep9-rupacitus', 'title': 'S3 EP9 — região do 3_26 e Rupacitus', 'group': 's3', 'quests': r'^quest_s3_ep9_',
     'keywords': ['rupacitus'], 'maps': ['3_26*'], 'items': ['_rupacitus'], 'story': 'S3E09', 'qprefix': 'quest_s3_ep9'},
    boss('s3-ep10-claire', 'S3 EP10 — Claire (Astera)', 's3', r'^quest_s3_ep10_claire', 'claire', ['3_27a'], file_keywords=['monster/claire', 'claire_'], story='S3E10'),
    boss('s3-ep10-elchulus', 'S3 EP10 — Elchulus (Astera)', 's3', r'^quest_s3_ep10_elculous', 'elculous', ['3_27b', '3_27b_story'],
         file_keywords=['elculous_strong', 's3_elculous'], monsters=[('npc_elculous', None)]),
    boss('s3-ep10-macha', 'S3 EP10 — Macha (Astera)', 's3', r'^quest_s3_ep10_macha', 'macha', ['3_27c', '3_27c_story'], file_keywords=['monster/macha', '_macha']),
    boss('s3-ep11-agares', 'S3 EP11 — Agares', 's3', r'^quest_s3_ep11_', 'agares', ['3_28']),
    boss('s3-ep12-lugh-lamhfada-2', 'S3 EP12 — Lugh Lamhfada (segunda luta)', 's3', r'^quest_s3_ep12_', 'lughlamhfada2', ['3_29', '3_29_skill'],
         items=['_lugh2', 'lughlamhfada2']),
    boss('s3-ep13-selren', 'S3 EP13 — Selren', 's3', r'^quest_s3_ep13_', 'selren', ['3_30']),
    boss('s3-ep14-marject', 'S3 EP14 — Marject', 's3', r'^quest_s3_ep14_', 'marject', ['3_31']),
    boss('s4-ep0-aodhan', 'S4 EP0 — Aodhan', 's3', r'^quest_s4_ep0_', 'aidan', ['4_00'], file_keywords=['monster/aidan', 's4_aidan'], items=['_aidan']),
    {'slug': 's3-ex-historia-extra', 'title': 'S3 EX — história extra (9 missões de nível 80)', 'group': 's3', 'quests': r'^quest_s3_ex0',
     'keywords': [], 'maps': [], 'story': 'S3EX01', 'qprefix': 'quest_s3_ex0', 'scan': ['quest_s3_ex0'],
     'notes': 'Missões de história que reaproveitam mapas antigos. Os BSPs de cada missão não saem do cliente (a ligação fase → mapa é do servidor): '
              'precisam ser reconstruídos a partir dos textos da história e das variantes `_return`/`_ex` dos mapas.'},

    # ---------------- Redeemers
    boss('redeemers-neamhain', 'Redeemers — Neamhain', 'redeemers', r'^quest_suicide_neamhain', 'neamhain', ['w_boss'],
         file_keywords=['monster/neamhain', 'monster/neit', 'monster/s3_neamhain'], items=['_neamhain_raid', 'neamhain_wing'], scan=['quest_suicide_neamhain'],
         monsters=[('npc_neit', None)], native=['NEAMHAIN', 'NEIT_']),
    boss('redeemers-balor', 'Redeemers — Balor', 'redeemers', r'^quest_suicide_balor', 'balor', ['w_boss02', 'w_boss02_ending'],
         monsters=[('npc_balor_horse', None), ('npc_balor_horse_rider', None)]),
    boss('redeemers-brigid', 'Redeemers — Brigid', 'redeemers', r'^quest_suicide_brigit', 'brigit', ['w_boss03']),
    boss('redeemers-laura', 'Redeemers — Laura', 'redeemers', r'^quest_suicide_laura', 'laura', ['w_boss04', 'w_boss04_story'],
         file_keywords=['monster/laura', 's4_laura'], items=['_laura_raid'], monsters=[('npc_laura_stem', None)], native=['LAURA_']),

    # ---------------- Temporada 4
    boss('s4-ep1-vanguarda', 'S4 EP1 — Vanguarda (Fort Cessair)', 's4', r'^quest_s4_ep1_vanguard', 'vanguard', ['4_01'],
         file_keywords=['monster/vanguard'], items=['_vanguard']),
    boss('s4-ep2-neberez', 'S4 EP2 — Neberez', 's4', r'^quest_s4_ep2_neberez', 'neberez', ['4_02']),
    boss('s4-ep2-ragnahim', 'S4 EP2 extra 1 — Ragnahim', 's4', r'^quest_s4_ep2_ex1_', 'ragnahim', ['4_03']),
    boss('s4-ep2-siete', 'S4 EP2 extra 2 — Siete', 's4', r'^quest_s4_ep2_ex2_', 'siete', ['4_04'], file_keywords=['monster/siete', 's4_siete', '_siete']),
    boss('s4-ep3-epona', 'S4 EP3 — Epona', 's4', r'^quest_s4_ep3_(epona|story)', 'epona', ['4_05']),
    boss('s4-ep3-taratan', 'S4 EP3 extra — Taratan', 's4', r'^quest_s4_ep3_ex1_', 'taratan', ['4_06', '4_06_skill*']),
    boss('s4-ep4-romel', 'S4 EP4 — Romel', 's4', r'^quest_s4_ep4_romel', 'romel', ['4_07', '4_07_skill']),
    boss('s4-ep4-naberius', 'S4 EP4 extra — Naberius', 's4', r'^quest_s4_ep4_ex1_', 'naberius', ['4_08']),
    boss('s4-ep5-milled', 'S4 EP5 — Milled', 's4', r'^quest_s4_ep5_milled', 'milled', ['4_09', '4_09_bossmap', '4_09_skill'],
         file_keywords=['monster/milled', 's4_milled'], map_keywords=[]),
    boss('s4-ep5-ceasair', 'S4 EP5 extra — Ceasair', 's4', r'^quest_s4_ep5_ex1_', 'ceasair', ['4_10', '4_10_skill']),
    boss('s4-ep6-enok', 'S4 EP6 — Enok', 's4', r'^quest_s4_ep6_', 'enok', ['4_11'], file_keywords=['monster/enok', 's4_enok']),
    boss('s4-ep7-irusan', 'S4 EP7 — Irusan', 's4', r'^quest_s4_ep7_irusan', 'irusan', ['4_13']),
    boss('s4-ep7-golem-de-mana', 'S4 EP7 extra 1 — Golem de Mana', 's4', r'^quest_s4_ep7_ex1_', 'mana_golem', ['4_12'], native=['MANAGOLEM', 'MANA_GOLEM']),
    boss('s4-ep7-barbaro', 'S4 EP7 extra 2 — Bárbaro', 's4', r'^quest_s4_ep7_ex2_', 'barbarian', ['4_14'], file_keywords=['monster/barbarian', 's4_barbarian']),
    boss('s4-ep8-bres', 'S4 EP8 — Bres', 's4', r'^quest_s4_ep8_', 'bres', ['4_15', '4_15_skill'], file_keywords=['monster/bres', 's4_bres'], native=['BRES_']),
    boss('s4-ep9-sreng', 'S4 EP9 — Sreng', 's4', r'^quest_s4_ep9_', 'sreng', ['4_16']),
    boss('s4-ep10-spinos', 'S4 EP10 — Spinos', 's4', r'^quest_s4_ep10_spinos', 'spinos', ['4_17']),
    boss('s4-ep10-butcher', 'S4 EP10 extra — Butcher', 's4', r'^quest_s4_ep10_ex1_', 'butcher', ['4_18'], file_keywords=['monster/butcher', 's4_butcher']),
    boss('s4-ep11-morgant', 'S4 EP11 — Morgant', 's4', r'^quest_s4_ep11_', 'morgant', ['4_19']),
    boss('s4-ep12-lucian', 'S4 EP12 — Lucian', 's4', r'^quest_s4_ep12_', 'lucian', ['4_20']),
    boss('s4-ep13-semias', 'S4 EP13 — Semias', 's4', r'^quest_s4_ep13_', 'semias', ['4_21']),
    boss('s4-ep14-uscias', 'S4 EP14 — Uscias', 's4', r'^quest_s4_ep14_', 'uscias', ['4_22']),
    boss('s4-ep15-esras', 'S4 EP15 — Esras', 's4', r'^quest_s4_ep15_', 'esras', ['4_23']),

    # ---------------- Raids semanais
    boss('raid-semanal-taros', 'Raid semanal — Taros', 'weekly', r'^quest_weekly_raid_taros', 'taros', ['w01', 'w01h'],
         monsters=[('npc_unknown', None), ('npc_unknown_giant', None)], native=['NPC_UNKNOWN', 'UNKNOWN_GIANT', 'TAROS']),
    boss('raid-semanal-fullmetal', 'Raid semanal — Fullmetal', 'weekly', r'^quest_weekly_raid_fullmetal', 'fullmetal', ['w02']),
    boss('raid-semanal-medusa', 'Raid semanal — Medusa e Jormungandr', 'weekly', r'^quest_weekly_raid_medusa', 'medusa', ['w03'],
         monsters=[('npc_jormungandr', None)]),

    # ---------------- Sistemas
    {'slug': 'sistema-ein-lacher', 'title': 'Ein Lacher (fases `_equal`, equipamento igualado)', 'group': 'system', 'quests': r'_equal$',
     'keywords': [], 'maps': [], 'scan': ['EqualQuest', 'equalquest'], 'level': '90+',
     'notes': 'Reaproveita os mapas das fases normais com atributos igualados. Depende de tabelas que o 1.69 não tem inteiras (`EqualQuestDifficulty`, '
              '`EqualQuestGroupInfo`, `EqualQuestItemReward`, `SimulationEqualQuestTitleInfo`) e de interface própria no cliente (`equal_blesssailingdialog.gfx`). '
              'O servidor 1.69 tem só `EqualQuestTitleReward`.'},
    {'slug': 'sistema-masmorras-especiais', 'title': 'Masmorras especiais (`quest_special_*`)', 'group': 'system', 'quests': r'^quest_special_',
     'keywords': [], 'maps': ['09_boss_special', '11c_special'], 'scan': ['SpecialDungeon', 'quest_special_'],
     'notes': 'Pares de chefes antigos em versão forte. Reaproveitam classes nativas que o 1.69 já tem na maior parte (Ingkells, Kakrish, Larken, Ikrium, Kadan…); '
              'as de nível 115+ usam chefes novos (Aes Sidhe, Arcana, Neberez…) e dependem dos documentos deles.'},
    {'slug': 'sistema-raids-gigantes-ds', 'title': 'Raids gigantes em servidor dedicado (`*_ds`, Total War)', 'group': 'system',
     'quests': r'(_ds$|_ds_event$|^quest_totalwar|_event_ds$|^quest_bear_giant_event|_ancient_.*_event$|_all_event$)', 'keywords': [],
     'maps': ['*_ds', 'totalwar_01'], 'scan': ['GiantRaid', '_ds'],
     'notes': 'Dependem do `srcds.exe` (servidor dedicado), decisão D-S2 do B5. Os mapas `_ds` são cópias dos mapas de raid com ajustes para 24 jogadores.'},
    {'slug': 'sistema-s1-s2-renovados', 'title': 'Temporadas 1 e 2 renovadas (fases e mapas `_new`)', 'group': 'system', 'quests': r'_new$',
     'keywords': [], 'maps': ['*_new', '*_new_night', '*_new_dusk', '01_boss'], 'scan': ['_new'],
     'notes': 'O NA refez os mapas de Perilous Ruins, Hoarfrost, Ainle, Ortel e da Temporada 2 e trocou as fases antigas por versões `_new`. '
              'Não é conteúdo novo de jogo: é substituição. Só interessa se o objetivo for a paridade com o NA.'},
    {'slug': 'sistema-torres-e-treino', 'title': 'Torre de Ein Lacher, Mirage Tower e campo de treino', 'group': 'system',
     'quests': r'^quest_(struggle_tower|mirage_tower|training_ground)', 'keywords': [], 'maps': ['struggle_tower*', 'lobby_dps'],
     'scan': ['MirageTower', 'StruggleTower', 'TrainingGround']},
    {'slug': 'sistema-red-moon-farming', 'title': "Red Moon's Energy (masmorras de farm da S4)", 'group': 'system', 'quests': r'_farming_0',
     'keywords': [], 'maps': ['*_farming'], 'scan': ['FarmingDungeon', '_farming_']},
    {'slug': 'sistema-guilda-casa-e-masmorra', 'title': 'Casa de guilda e masmorra de guilda', 'group': 'system', 'quests': r'^quest_crescent_guild',
     'keywords': [], 'maps': ['g01', '*_guild', 'lobby_multiplayer_guild'], 'scan': ['GuildHouse', 'GuildDungeon', 'GuildFarm']},
    {'slug': 'sistema-shadow-raid', 'title': 'Tir Na Scath (Shadow Raid)', 'group': 'system', 'quests': r'^quest_shadow_', 'keywords': [],
     'maps': ['fortress_of_shadow'], 'scan': ['ShadowRaid', 'shadow_citadel']},
    {'slug': 'sistema-relacionamento-e-missoes', 'title': 'Relacionamento com NPCs e missões de designação (`assignment_*`)', 'group': 'system',
     'quests': r'^assignment_', 'keywords': [], 'maps': [], 'scan': ['Relationship', 'assignment_']},
    {'slug': 'sistema-heropath-e-minijogos', 'title': 'Hero Path, minijogos e PvP de monstros', 'group': 'system',
     'quests': r'^quest_(heropath|minigame|pvp_)', 'keywords': [], 'maps': ['minigame*', 'sc_mini*', 'pve_competition', 'nolwenn'],
     'scan': ['HeroPath', 'Minigame', 'BrawlMonsters', 'PlayableMonster']},
    {'slug': 'sistema-eventos-sazonais', 'title': 'Eventos sazonais (Halloween, inverno, mapas `hw_*`)', 'group': 'system', 'quests': r'^quest_event|^event_',
     'keywords': [], 'maps': ['hw_*', '*_halloween', '*_winter', 't05_school'], 'scan': ['quest_event']},
]
