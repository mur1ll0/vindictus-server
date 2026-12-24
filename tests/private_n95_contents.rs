//! N95 (docs/future/na-content/01-nivel-95-dullahan.md): the stage content of the private export
//! (scripts/content/stage_additions.json through stage_imports.py); skipped without the export.
use vindictus_server::infrastructure::npc_scripts::Profile;

fn profile() -> Profile {
    let path = std::env::var("STORY_PROFILE")
        .unwrap_or_else(|_| ".cache/private-content/npc-scripts.json".to_owned());
    let file = std::fs::File::open(path).unwrap();
    Profile::read(file).unwrap()
}

/// A spawner of the given template among the quest sectors' entities (MissionContents numbers them serially).
/// A few maps write a number after the name ("npc_ancient_glasgavelen general 100").
fn has_template(entities: &[vindictus_server::domain::mission::MapEntity], template: &str) -> bool {
    entities.iter().any(|e| {
        e.attributes
            .iter()
            .filter(|(k, _)| k == "TemplateName")
            .filter_map(|(_, v)| v.strip_prefix(template))
            .any(|rest| rest.is_empty() || rest.starts_with(' '))
    })
}

#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn private_export_has_the_level_95_cap() {
    let p = profile();
    let progression = p.progression.as_ref().unwrap();
    assert_eq!(progression.max_level(), 95);
    assert_eq!(progression.level_exp(89), Some(15_394_982));
    assert_eq!(progression.level_exp(90), Some(15_603_870));
    assert_eq!(progression.level_exp(94), Some(16_468_598));
    assert_eq!(progression.level_exp(95), None);
    let g = progression.give_exp(15_000_000, 90, 1_000_000).unwrap();
    assert_eq!((g.level, g.exp, g.level_up_exp), (91, 396_130, 15_815_741));
}

/// Ein Lacher: the whole export loads with its titles, 22 of them with stats that have no
/// CharacterInfo column, and the server has the titles the achievement panel counts.
#[test]
#[ignore = "requires the private exports npc-scripts.json and equal-quest.json"]
fn private_export_has_the_titles_of_ein_lacher_with_their_combat_stats() {
    use vindictus_server::domain::character_stats::Field;
    let p = profile();
    let progression = p.progression.as_ref().unwrap();
    let stats = |title, fields: [Field; 2]| {
        let stats = progression.title_stats(&[title], &[], 1, 90).unwrap();
        fields.map(|f| stats.get(f))
    };
    assert_eq!(stats(420_710, [Field::Atk, Field::Matk]), [6, 6]);
    assert_eq!(stats(420_714, [Field::Balance, Field::Critical]), [1, 1]);
    let path = std::env::var("EQUAL_QUEST_PROFILE")
        .unwrap_or_else(|_| ".cache/private-content/equal-quest.json".to_owned());
    let system: serde_json::Value =
        serde_json::from_reader(std::fs::File::open(path).unwrap()).unwrap();
    let titles = system["titles"].as_array().unwrap();
    let known = titles
        .iter()
        .filter(|t| progression.has_title(t["title"].as_i64().unwrap() as i32))
        .count();
    assert_eq!((titles.len(), known), (160, 39));
}

#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn private_export_has_the_eochaid_raid_sector() {
    let p = profile();
    let mission = p.mission.as_ref().unwrap();
    assert!(mission.builder("quest_s3_ep5_eochaid").is_some());
    mission.check_supported("quest_s3_ep5_eochaid", 1).unwrap();
    assert!(has_template(mission.entities(), "npc_eochaid general"));
    let eochaid = mission.monster_info("npc_eochaid general", 1).unwrap();
    assert_eq!(eochaid.identifier, 815);
    assert!(eochaid.hp1 > 0);
}

#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn private_export_has_the_dullahan_raid_and_the_free_battles() {
    let p = profile();
    let mission = p.mission.as_ref().unwrap();
    assert!(mission.builder("quest_s3_ep7_dullahan").is_some());
    mission.check_supported("quest_s3_ep7_dullahan", 2).unwrap();
    assert!(has_template(mission.entities(), "npc_dullahan general"));
    let dullahan = mission.monster_info("npc_dullahan general", 2).unwrap();
    assert_eq!(dullahan.identifier, 976);
    // The free battles of Donegal (N95-7), which the story of EP7 asks for (BB-6).
    assert!(mission.builder("quest_s3_ep7_saw_free_battle").is_some());
}

/// The raids of EP8 and the battle of its extra episode (stage_additions.json, N95-9): the boss, the six monsters
/// Aes Sidhe calls and his thirteen makers.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn private_export_has_the_battles_of_episode_8() {
    let p = profile();
    let mission = p.mission.as_ref().unwrap();
    for quest in [
        "quest_s3_ep8_aessidhe",
        "quest_s3_ep8_extra_arcana",
        "quest_s3_ep8_ex_story01",
    ] {
        assert!(mission.builder(quest).is_some(), "{quest}");
        mission
            .check_supported(quest, 1)
            .unwrap_or_else(|e| panic!("{quest}: {e:?}"));
    }
    for (template, identifier) in [
        ("npc_aessidhe general", 1040),
        ("npc_arcana general", 1063),
        ("npc_creta ice_boss", 984),
        ("npc_aessidhe_summon young_braha", 1054),
        ("npc_aessidhe_summon old_braha", 1055),
        ("npc_aessidhe_summon kraken", 1056),
        ("npc_aessidhe_summon aessidhe_big", 1057),
        ("npc_aessidhe_summon young_braha_1", 1060),
        ("npc_aessidhe_summon old_braha_1", 1061),
    ] {
        assert!(has_template(mission.entities(), template), "{template}");
        let info = mission.monster_info(template, 1).unwrap();
        assert_eq!(info.identifier, identifier, "{template}");
        assert!(info.hp1 > 0, "{template}");
    }
}

/// Aidan (stage_additions.json, N95-10): the raid, the seven free battles and the three quests of the storylines, with
/// every monster their rooms and the bosses call.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn private_export_has_the_battles_of_episode_9() {
    let p = profile();
    let mission = p.mission.as_ref().unwrap();
    for quest in [
        "quest_s3_ep9_rupacitus",
        "quest_s3_ep9_strong_free_battle",
        "quest_s3_ep9_magic_free_battle",
        "quest_s3_ep9_icebound_free_battle",
        "quest_s3_ep9_breeder_free_battle",
        "quest_s3_ep9_guardian_free_battle",
        "quest_s3_ep9_glodarmor_free_battle",
        "quest_s3_ep9_greed_free_battle",
        "quest_s3_ep9_story01",
        "quest_s3_ep9_story02",
        "quest_s3_ep9_story03",
    ] {
        assert!(mission.builder(quest).is_some(), "{quest}");
        mission
            .check_supported(quest, 1)
            .unwrap_or_else(|e| panic!("{quest}: {e:?}"));
    }
    for (template, identifier) in [
        ("npc_goblin wild_normal", 1064),
        ("npc_goblin wild_archer", 1065),
        ("npc_goblin wild_berserker", 1066),
        ("npc_goblin wild_bomber", 1067),
        ("npc_goblin wild_strong", 1068),
        ("npc_goblin wild_breeder", 1069),
        ("npc_goblin wild_magic", 1070),
        ("npc_goblin wild_greed", 1071),
        ("npc_ogre deathfreeze_guardian", 1083),
        ("npc_ogre deathfreeze_icebound", 1084),
        ("npc_ogre deathfreeze_glodarmor", 1085),
        ("npc_rupacitus general", 1088),
        ("npc_creta cold_named", 1090),
        ("npc_mimic normal", 1091),
        ("npc_mimic coin", 1093),
        ("npc_cragdigger gold", 1094),
        ("npc_deathfreeze warrior_ep9", 1095),
        ("npc_deathfreeze valiant_ep9", 1096),
        ("npc_deathfreeze shaman_ep9", 1097),
        ("npc_deathfreeze assassin_ep9", 1098),
        ("npc_creta ice_ep9", 1099),
        ("npc_goblin wild_archer_low", 1101),
        ("npc_goblin wild_bomber_low", 1102),
    ] {
        assert!(has_template(mission.entities(), template), "{template}");
        let info = mission.monster_info(template, 1).unwrap();
        assert_eq!(info.identifier, identifier, "{template}");
        assert!(info.hp1 > 0, "{template}");
    }
    // the bosses call these themselves: no room has them
    for (template, identifier) in [
        ("npc_wisp ice_stone", 1087),
        ("npc_attackdog wild_breeder_wolf", 1089),
    ] {
        let info = mission.monster_info(template, 1).unwrap();
        assert_eq!(info.identifier, identifier, "{template}");
    }
}

/// Peer into the Rift (N95-11): the battle of the storylines SuicideSquad_M01 to M03, for one player.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn private_export_has_the_battle_of_the_rift() {
    const QUEST: &str = "quest_suicidesquad_rock";
    let p = profile();
    let mission = p.mission.as_ref().unwrap();
    assert!(mission.builder(QUEST).is_some());
    mission.check_supported(QUEST, 1).unwrap();
    // the HP of the NA (1,024,000) by the ratio every imported monster has
    let info = mission.monster_info("npc_morbus rock", 1).unwrap();
    assert_eq!((info.identifier, info.hp1), (905, 430_252));
}

/// Ein Lacher (N95-12): its 28 battles up to level 95 (without `quest_` and `_equal`) and the boss of each, at the
/// difficulty of the mode, 999: the same HP for every one, the NA's and not scaled.
const EIN_LACHER: [(&str, &str); 28] = [
    ("s3_ep1_regina", "npc_regina queen"),
    (
        "s3_ep3_ancient_glasgavelen",
        "npc_ancient_glasgavelen general",
    ),
    ("s3_ep4_lughlamhfada", "npc_lughlamhfada general"),
    ("s3_ep1_woodenelf_free_battle", "npc_woodenelf general"),
    ("s3_ep2_woodenelf_free_battle", "npc_woodenelf akadus"),
    ("s3_ep4_woodenelf_free_battle", "npc_creta capitan"),
    ("s3_ep6_captain_free_battle", "npc_goblin captain"),
    ("s3_ep6_cook_free_battle", "npc_kobold cook"),
    ("s3_ep6_doctor_free_battle", "npc_kobold doctor"),
    (
        "s3_ep6_special_forces_free_battle",
        "npc_goblin special_forces",
    ),
    ("s3_ep6_sixeye_free_battle", "npc_ogre sixeye"),
    ("s3_ep7_saw_free_battle", "npc_kobold saw"),
    ("s3_ep7_dubanak_free_battle", "npc_deathfreeze dubanak"),
    ("s3_ep7_cannon_free_battle", "npc_kobold cannon"),
    ("s3_ep7_arcbard_free_battle", "npc_deathfreeze arcbard"),
    ("s3_ep7_johanus_free_battle", "npc_deathfreeze johanus"),
    ("s3_ep4_01", "npc_gnoll ancient_wolf"),
    ("s3_ep8_aessidhe", "npc_aessidhe general"),
    ("s3_ep7_dullahan", "npc_dullahan general"),
    ("s3_ep8_extra_arcana", "npc_arcana general"),
    ("s3_ep9_rupacitus", "npc_rupacitus general"),
    ("s3_ep9_strong_free_battle", "npc_goblin wild_strong"),
    ("s3_ep9_magic_free_battle", "npc_goblin wild_magic"),
    (
        "s3_ep9_guardian_free_battle",
        "npc_ogre deathfreeze_guardian",
    ),
    ("s3_ep9_breeder_free_battle", "npc_goblin wild_breeder"),
    (
        "s3_ep9_icebound_free_battle",
        "npc_ogre deathfreeze_icebound",
    ),
    (
        "s3_ep9_glodarmor_free_battle",
        "npc_ogre deathfreeze_glodarmor",
    ),
    ("s3_ep9_greed_free_battle", "npc_goblin wild_greed"),
];

#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn private_export_has_the_battles_of_ein_lacher() {
    const DIFFICULTY: i32 = 999;
    let p = profile();
    let mission = p.mission.as_ref().unwrap();
    for (battle, boss) in EIN_LACHER {
        let quest = format!("quest_{battle}_equal");
        assert!(mission.builder(&quest).is_some(), "{quest}");
        mission
            .check_supported(&quest, DIFFICULTY)
            .unwrap_or_else(|e| panic!("{quest}: {e:?}"));
        // the second weapon is held back (QuestSettingsInfo), as the NA client says
        let settings = mission.settings(&quest, DIFFICULTY).unwrap();
        assert!(
            settings.iter().any(|(k, _)| k == "SetSubWeaponLimit"),
            "{quest}"
        );
        assert!(has_template(mission.entities(), boss), "{boss}");
        let info = mission.monster_info(boss, DIFFICULTY).unwrap();
        assert_eq!(info.hp1, 423_000, "{boss}");
        // the ordinary battle keeps the monster it had
        let ordinary = mission.monster_info(boss, 1).unwrap();
        assert_eq!(ordinary.identifier, info.identifier, "{boss}");
        assert_ne!(ordinary.hp1, info.hp1, "{boss}");
    }
}

/// The shop of Ein Lacher at the two seal sellers: 16 of the NA's 23 rows, the pass at ten seals.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn private_export_has_the_shop_of_ein_lacher() {
    let p = profile();
    let rows: Vec<_> = p
        .shop_rows
        .iter()
        .filter(|r| r.shop_id.eq_ignore_ascii_case("MINISHOP_EQUALQUEST_Shop"))
        .collect();
    assert_eq!(rows.len(), 16);
    let pass = rows
        .iter()
        .find(|r| r.item_class == "ticket_equalquest")
        .unwrap();
    assert_eq!(
        (pass.price_item_class.as_str(), pass.price_count),
        ("equalquest_stamp", 10)
    );
}

/// The battles of EP4, EP5 and EP6 whose rooms are ours (stage_additions.json, N95-8a to 8c).
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn private_export_has_the_battles_of_episodes_4_to_6() {
    let p = profile();
    let mission = p.mission.as_ref().unwrap();
    for quest in [
        "quest_s3_ep4_01",
        "quest_s3_ep4_02",
        "quest_s3_ep4_03",
        "quest_s3_ep4_04",
        "quest_s3_ep5_01",
        "quest_s3_ep5_02",
        "quest_s3_ep5_03",
        "quest_s3_ep5_04",
        "quest_s3_ep5_morbus_free_battle",
        "quest_s3_ep6_rock_free_battle",
        "quest_s3_ep6_doctor_free_battle",
    ] {
        assert!(mission.builder(quest).is_some(), "{quest}");
        mission
            .check_supported(quest, 1)
            .unwrap_or_else(|e| panic!("{quest}: {e:?}"));
    }
}

#[test]
#[ignore = "requires the private exports .cache/private-content/item-catalog.json and item-enhance.json"]
fn private_export_has_the_boss_gear_crafts() {
    use vindictus_server::infrastructure::{item_catalog, item_enhance};
    let catalog = item_catalog::read_package(
        std::fs::File::open(".cache/private-content/item-catalog.json").unwrap(),
    )
    .unwrap();
    let enhance = item_enhance::Profile::read(
        std::fs::File::open(".cache/private-content/item-enhance.json").unwrap(),
    )
    .unwrap()
    .bind(&catalog)
    .unwrap();
    // N95-6b: Combine Craft of the Abomination weapons and of the Dullahan plate armour, five part groups
    // for a weapon and three for an armour piece (the NA's CombineCraftInfo).
    let combine = enhance.combine();
    assert_eq!(
        combine.craft("greatsword_habitant").unwrap().groups.len(),
        5
    );
    assert_eq!(
        combine.craft("upper_dullahan_male").unwrap().groups.len(),
        3
    );
    assert!(
        combine
            .part_of_class("combine_wpart1_lv95_dullahan_5_1")
            .is_some()
    );
    // The rings Bryn crafts from the Dullahan's Essence, and the 1.69 Eochaid earring.
    let ring = enhance.recipe("recipe_s3ep7_ring_rare").unwrap();
    assert!(
        ring.materials
            .iter()
            .any(|(m, _)| m == "sealed_power_dullahan")
    );
    assert!(enhance.recipe("recipe_earring_innocent_cry").is_some());
}
