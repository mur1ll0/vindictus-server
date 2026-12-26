//! Local check of the item catalog's tooltips against the private content cache: every item
//! with stats in the game's content shows them (docs/client-tests/B4-painel.md, IT1).
//! Run explicitly: `cargo test --test private_item_tooltips -- --ignored`.
use std::{
    collections::{BTreeMap, BTreeSet},
    fs::File,
};
use vindictus_server::infrastructure::{
    admin_characters::EnglishNames,
    admin_item_search::{Filter, MAX_PER_PAGE, PickerItem},
    minimum_assets::Assets,
};

const CONTENT: &str = ".cache/private-content";

fn key(hex: &str) -> String {
    let bytes: Vec<u8> = (0..hex.len())
        .step_by(2)
        .map(|i| u8::from_str_radix(&hex[i..i + 2], 16).unwrap())
        .collect();
    String::from_utf16(
        &bytes
            .as_chunks::<2>()
            .0
            .iter()
            .map(|b| u16::from_le_bytes(*b))
            .collect::<Vec<_>>(),
    )
    .unwrap()
}

/// (minimum, maximum) of a stat; equal when it is not drawn.
fn stat(item: &PickerItem, name: &str) -> (i32, i32) {
    item.tooltip
        .as_ref()
        .unwrap()
        .stats
        .iter()
        .find(|s| s.key == name)
        .map_or((0, 0), |s| (s.min.unwrap_or(s.value), s.value))
}

#[test]
#[ignore = "requires the private content cache"]
fn every_catalog_item_with_stats_shows_them() {
    // The laboratory's own asset list, read from the host's folder.
    let list = std::fs::read_to_string("docker/lab/minimum-creation-assets.json")
        .unwrap()
        .replace("/content/", &format!("{CONTENT}/"));
    let path = std::env::temp_dir().join(format!("item-tooltips-{}.json", std::process::id()));
    std::fs::write(&path, list).unwrap();
    let assets = Assets::read(&path);
    std::fs::remove_file(&path).unwrap();
    let assets = assets.unwrap();
    let open = |name: &str| File::open(format!("{CONTENT}/{name}")).unwrap();
    let names = EnglishNames::read(open("item-names.json"))
        .unwrap()
        .with_catalog(open("panel-catalog.json"))
        .unwrap();
    let mut items: BTreeMap<String, PickerItem> = BTreeMap::new();
    for category in names.trade_categories() {
        for page in 1.. {
            let found = names
                .pick_items(
                    &Filter {
                        category: Some(&category.code),
                        include_hidden: true,
                        page,
                        per_page: MAX_PER_PAGE,
                        ..Filter::default()
                    },
                    Some(&assets),
                )
                .unwrap();
            if found.items.is_empty() {
                break;
            }
            items.extend(
                found
                    .items
                    .into_iter()
                    .map(|i| (i.class.to_ascii_lowercase(), i)),
            );
        }
    }
    // What the exported content gives stats to: equipment, parts, gemstones, combined items.
    let read = |name: &str| -> serde_json::Value { serde_json::from_reader(open(name)).unwrap() };
    let nonzero = |v: &serde_json::Value| {
        v.as_array()
            .unwrap()
            .iter()
            .any(|n| n.as_i64().unwrap() != 0)
    };
    // Equipment of another region only: its class or its stats need a Feature.
    let plain = |row: &serde_json::Value| {
        row["feature"]
            .is_null()
            .then(|| key(row["item_utf16"].as_str().unwrap()).to_ascii_lowercase())
    };
    let classes: BTreeSet<String> = read("item-catalog.json")["classes"]
        .as_array()
        .unwrap()
        .iter()
        .filter_map(plain)
        .collect();
    let mut everywhere = BTreeSet::new();
    let mut expected: BTreeMap<&str, BTreeSet<String>> = BTreeMap::new();
    let mut expect = |kind, row: &serde_json::Value| {
        let class = key(row["item_utf16"].as_str().unwrap()).to_ascii_lowercase();
        expected.entry(kind).or_default().insert(class);
    };
    for row in read("item-stats.json")["rows"].as_array().unwrap() {
        if nonzero(&row["stats"]) {
            expect("equipment", row);
            everywhere.extend(plain(row).filter(|c| classes.contains(c)));
        }
    }
    let enhance = read("item-enhance.json");
    for (kind, table) in [("part", "combine_parts"), ("gemstone", "gemstones")] {
        for row in enhance[table].as_array().unwrap() {
            if nonzero(&row["stats"]) {
                expect(kind, row);
            }
        }
    }
    for row in enhance["combine_crafts"].as_array().unwrap() {
        expect("combined", row);
    }
    let shown = |class: &String| {
        items
            .get(class)
            .map(|i| !i.tooltip.as_ref().unwrap().stats.is_empty())
    };
    let mut blank = Vec::new();
    for (kind, classes) in &expected {
        let count = |want: Option<bool>| classes.iter().filter(|c| shown(c) == want).count();
        println!(
            "{kind}: {} with stats, {} shown, {} blank, {} without a category",
            classes.len(),
            count(Some(true)),
            count(Some(false)),
            count(None)
        );
        blank.extend(classes.iter().filter(|c| shown(c) == Some(false)));
    }
    println!(
        "{} items listed, {} with stats; blank (other regions): {}",
        items.len(),
        items.keys().filter(|c| shown(c) == Some(true)).count(),
        blank.len()
    );
    for class in [
        "s2_ring_crescent",
        "longsword_regina",
        "staff_braha",
        "gemstone_diamond_rank3",
    ] {
        let tip = items.get(class).and_then(|i| i.tooltip.as_ref());
        println!("{class}: {tip:?}");
    }

    let ring = &items["s2_ring_crescent"];
    assert_eq!(
        ["STR", "DEX", "INT", "WILL"].map(|s| stat(ring, s)),
        [(60, 60), (60, 60), (120, 120), (60, 60)]
    );
    // The orange part of each of the five groups, with what the game draws on each.
    let sword = &items["longsword_regina"];
    assert_eq!(stat(sword, "ATK"), (6584 + 4390, 7080 + 4720));
    assert_eq!(stat(sword, "Balance"), (27 + 41, 30 + 45));
    assert_eq!(stat(sword, "ATK_Speed"), (3 + 4, 4 + 5));
    let parts = &sword.tooltip.as_ref().unwrap().parts;
    assert_eq!(parts.len(), 5);
    assert!(parts.iter().all(|p| p.rarity == Some(5)));
    assert_eq!(stat(&items["gemstone_diamond_rank3"], "ATK"), (250, 550));
    // The content writes this class with a capital; giving the item needs it so.
    let shorts = &items["2010_worldcup_lower"];
    assert_eq!(shorts.class, "2010_Worldcup_lower");
    assert!(!shorts.tooltip.as_ref().unwrap().stats.is_empty());
    let wrong: Vec<_> = blank.iter().filter(|c| everywhere.contains(**c)).collect();
    assert!(wrong.is_empty(), "{wrong:?}");
}
