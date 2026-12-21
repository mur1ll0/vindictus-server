//! Item.Stat of an equipment item: ItemClassInfo.GetStat() plus the Stat of its
//! attribute entities, as Item.UpdateItemStat(null) builds it. ENHANCE, QUALITY and
//! PREFIX/SUFFIX carry a Stat (the enchant conditions read the owner's level, class, skill
//! ranks and titles); each PS_<k> of a combined item adds its part's stat (COMBINATION has
//! none, but its main part gives ENHANCE/QUALITY their types and the parts feed their
//! multiplications, `domain::combine_craft`); ANTIBIND and RESTORED (set by
//! MoveToBuybackStorage) have none; each GS_<slot> of a bracelet adds its gemstone's stat
//! (GEMSTONEINFO has none). Other
//! equipment attributes (ENHANCEOTHER feeds Gear.GetEnhanceOtherValue) are refused, so
//! the applied EnhanceOther value is always 0.
use super::{minimum_assets::Assets, minimum_character::MinimumError};
use crate::{
    domain::{
        bracelet,
        character_stats::Arithmetic,
        combine_craft,
        enchant::{self, Context},
        enhance,
        item_attribute::Attributes,
        item_stats::ItemStat,
    },
    protocol::inventory::Slot,
};
use sqlx::{Postgres, Transaction};
use std::collections::{BTreeMap, BTreeSet};

pub(super) const ENHANCE: &str = "ENHANCE";
pub(super) const ANTIBIND: &str = "ANTIBIND";
pub(super) const RESTORED: &str = "RESTORED";
pub(super) const PREFIX: &str = "PREFIX";
pub(super) const SUFFIX: &str = "SUFFIX";
pub(super) const QUALITY: &str = "QUALITY";

pub(super) struct EquipmentStat {
    pub stat: ItemStat,
    /// Item.EnhanceLevel (0 without the entity).
    pub enhance_level: i32,
    /// EquippedItemInfo.Effect: Enhance.Effect when the entity exists.
    pub effect: Option<i32>,
    /// Prefix/Suffix StatBonusStatus (empty without the entity).
    pub prefix_status: Vec<(i32, bool)>,
    pub suffix_status: Vec<(i32, bool)>,
    /// PrefixEnchantLevel / SuffixEnchantLevel.
    pub prefix_level: i32,
    pub suffix_level: i32,
    /// Item.QualityLevel: Quality.Level with the attribute, 2 without it.
    pub quality_level: i32,
}

/// ItemOwner.Comm values the enchant conditions read.
#[derive(Default)]
pub(super) struct ItemContext {
    level: i32,
    class: i32,
    selected_title: Option<i32>,
    skills: BTreeMap<String, i32>,
    titles: BTreeSet<i32>,
}
impl Context for ItemContext {
    fn level(&self) -> i32 {
        self.level
    }
    fn class(&self) -> i32 {
        self.class
    }
    fn skill_rank(&self, skill: Option<&str>) -> i32 {
        skill.and_then(|s| self.skills.get(s)).copied().unwrap_or(0)
    }
    fn title_acquired(&self, title: i32) -> bool {
        self.titles.contains(&title)
    }
    fn selected_title(&self) -> Option<i32> {
        self.selected_title
    }
}

fn fail() -> MinimumError {
    MinimumError::Conflict
}

/// The owner's level, class, selected title, skill ranks and acquired titles.
pub(super) async fn context(
    tx: &mut Transaction<'_, Postgres>,
    cid: i64,
) -> Result<ItemContext, MinimumError> {
    let (level, class, selected_title): (i32, i32, Option<i32>) = sqlx::query_as(
        "SELECT level,class::integer,selected_title FROM game_character_info WHERE id=$1",
    )
    .bind(cid)
    .fetch_one(&mut **tx)
    .await?;
    let skills: Vec<(Vec<u8>, i32)> =
        sqlx::query_as("SELECT skill_utf16,rank FROM game_skills WHERE cid=$1 LIMIT 4097")
            .bind(cid)
            .fetch_all(&mut **tx)
            .await?;
    let titles: Vec<i32> =
        sqlx::query_scalar("SELECT title_id FROM game_titles WHERE cid=$1 AND acquired LIMIT 4097")
            .bind(cid)
            .fetch_all(&mut **tx)
            .await?;
    let mut map = BTreeMap::new();
    for (skill, rank) in skills {
        let units: Vec<u16> = skill
            .as_chunks::<2>()
            .0
            .iter()
            .map(|b| u16::from_le_bytes(*b))
            .collect();
        map.insert(String::from_utf16(&units).map_err(|_| fail())?, rank);
    }
    Ok(ItemContext {
        level,
        class,
        selected_title,
        skills: map,
        titles: titles.into_iter().collect(),
    })
}

/// Item.Stat for the equipment class and attributes. Without a configured arithmetic
/// both measured profiles are evaluated and must agree.
pub(super) fn equipment_with(
    assets: &Assets,
    class: &[u8],
    attributes: &Attributes,
    owner: Option<&ItemContext>,
) -> Result<EquipmentStat, MinimumError> {
    let base = assets.stats_index.get(Some(class)).ok_or_else(fail)?;
    let mut out = EquipmentStat {
        stat: base.clone(),
        enhance_level: 0,
        effect: None,
        prefix_status: Vec::new(),
        suffix_status: Vec::new(),
        prefix_level: 0,
        suffix_level: 0,
        quality_level: 2,
    };
    if attributes.is_empty() {
        return Ok(out);
    }
    if attributes
        .as_slice()
        .iter()
        // LOOK (Item.Look) and COSTUMELOC change the appearance only; VALUE is a
        // GeneralValue, whose Stat is null (the colored dye ampoule's color).
        .any(|a| {
            ![
                ENHANCE,
                ANTIBIND,
                RESTORED,
                PREFIX,
                SUFFIX,
                QUALITY,
                "LOOK",
                "COSTUMELOC",
                "VALUE",
                combine_craft::COMBINATION,
                bracelet::GEMSTONE_INFO,
            ]
            .contains(&a.name.as_str())
                && !combine_craft::is_parts_stat(&a.name)
                && !bracelet::is_gemstone_stat(&a.name)
        })
    {
        return Err(fail());
    }
    // Only stat-free attributes: the enhance contents are not consulted.
    if attributes.as_slice().iter().all(|a| {
        ["LOOK", "COSTUMELOC", "VALUE", bracelet::GEMSTONE_INFO].contains(&a.name.as_str())
    }) {
        return Ok(out);
    }
    let contents = assets.enhance.as_ref().ok_or_else(fail)?;
    // A combined item (COMBINATION) reads its EnhanceType/QualityType from Item.MainPart
    // and feeds Item.PartsStats to the Enhance/Quality multiplications.
    let combine = contents.combine();
    let combination = attributes.get(combine_craft::COMBINATION);
    let main = combination
        .map(|a| combine_craft::main_part(combine, &a.value))
        .transpose()
        .map_err(|_| fail())?
        .flatten();
    let parts = combination
        .map(|_| {
            combine_craft::parts_stats(combine, |name| {
                attributes.get(name).map(|a| (a.value.as_str(), a.arg))
            })
        })
        .transpose()
        .map_err(|_| fail())?;
    let enhance_kind = if combination.is_some() {
        main.and_then(|p| p.enhance_type.as_deref())
    } else {
        contents.enhance_type(class)
    };
    if let Some(value) = attributes.get(ENHANCE).map(|a| a.value.as_str()) {
        let run = |arithmetic| {
            enhance::load_with_parts(
                Some(value),
                0,
                |level| enhance_kind.and_then(|k| contents.stat_rows_of(k, level)),
                base,
                parts.as_ref(),
                arithmetic,
            )
            .map_err(|_| fail())
        };
        let (_, loaded) = match assets.item_arithmetic {
            Some(arithmetic) => run(arithmetic)?,
            None => {
                let x86 = run(Arithmetic::FrameworkX86)?;
                if run(Arithmetic::FrameworkX64)? != x86 {
                    return Err(fail());
                }
                x86
            }
        };
        out.stat.add(Some(&loaded.stat)).map_err(|_| fail())?;
        out.enhance_level = loaded.level;
        let info = |l| enhance_kind.and_then(|k| contents.info_of(k, l));
        out.effect = enhance::current_level(loaded.level, 0, |l| info(l).is_some())
            .and_then(info)
            .map(|i| i.effect);
    }
    if let Some(attribute) = attributes.get(QUALITY) {
        // Quality.TryLoad on a fresh entity: an Arg of 0 keeps Level 0 and no Stat;
        // otherwise UpdateBonusStat(null) over GetQualityStatInfo (an empty list without
        // rows), the same Add/Multiply rule as Enhance on a non-combined item.
        out.quality_level = attribute.arg;
        if attribute.arg != 0 {
            let rows = if combination.is_some() {
                if attribute.arg <= 0 {
                    &[][..]
                } else {
                    // GetQualityStatInfo of a combined item: a missing main part throws
                    // (NullReferenceException), a null QualityType too (ContainsKey(null)).
                    let kind = main
                        .ok_or_else(fail)?
                        .quality_type
                        .as_deref()
                        .ok_or_else(fail)?;
                    contents.quality_stat_rows_of(kind, attribute.arg)
                }
            } else {
                contents.quality_stat_rows(class, attribute.arg)
            };
            let run = |arithmetic| {
                enhance::bonus_stat_with_parts(base, parts.as_ref(), Some(rows), arithmetic)
                    .map_err(|_| fail())
            };
            let stat = match assets.item_arithmetic {
                Some(arithmetic) => run(arithmetic)?,
                None => {
                    let x86 = run(Arithmetic::FrameworkX86)?;
                    if run(Arithmetic::FrameworkX64)? != x86 {
                        return Err(fail());
                    }
                    x86
                }
            };
            out.stat.add(Some(&stat)).map_err(|_| fail())?;
        }
    }
    // PartsStat entities (PS_<k>): the part's stat plus its rolled deltas.
    for k in 0..combine_craft::PARTS_MAX {
        let Some(a) = attributes.get(&combine_craft::parts_stat_name(k)) else {
            continue;
        };
        let Some(lines) =
            combine_craft::parts_stat_entity(combine, &a.value, a.arg).map_err(|_| fail())?
        else {
            continue;
        };
        let mut stat = ItemStat::default();
        for (name, value) in lines {
            stat.set(Some(&name.encode_utf16().collect::<Vec<_>>()), value)
                .map_err(|_| fail())?;
        }
        out.stat.add(Some(&stat)).map_err(|_| fail())?;
    }
    // GemstoneStat entities (GS_<slot>): the gemstone's stat plus its rolled deltas.
    for a in attributes.as_slice() {
        if !bracelet::is_gemstone_stat(&a.name) {
            continue;
        }
        let Some(lines) = contents
            .bracelet()
            .gemstone_stat(&a.value, a.arg2)
            .map_err(|_| fail())?
        else {
            continue;
        };
        let mut stat = ItemStat::default();
        for (name, value) in lines {
            stat.set(Some(&name.encode_utf16().collect::<Vec<_>>()), value)
                .map_err(|_| fail())?;
        }
        out.stat.add(Some(&stat)).map_err(|_| fail())?;
    }
    for name in [PREFIX, SUFFIX] {
        let Some(attribute) = attributes.get(name) else {
            continue;
        };
        let owner = owner.ok_or_else(fail)?;
        let now = super::lab_clock::utc_now().map_err(|_| fail())?.ticks();
        // (UtcNow - epoch) in seconds for Arg2.ToDateTime().
        let now_unix = (now - 621_355_968_000_000_000) / 10_000_000;
        let equip_class = assets.equip_class.get(class).cloned().flatten();
        let loaded = enchant::load(
            contents.enchant(&attribute.value),
            contents.enchant_stats(&attribute.value),
            attribute.arg,
            attribute.arg2,
            now_unix,
            equip_class.as_deref(),
            owner,
        )
        .map_err(|_| fail())?;
        // LoadAttributeEntity removes an expired enchant; none is created by this port.
        if loaded.expired {
            return Err(fail());
        }
        out.stat.add(loaded.stat.as_ref()).map_err(|_| fail())?;
        if name == PREFIX {
            out.prefix_status = loaded.status;
            out.prefix_level = loaded.level;
        } else {
            out.suffix_status = loaded.status;
            out.suffix_level = loaded.level;
        }
    }
    Ok(out)
}

/// Item.EnhanceLevel of a projected slot (its ENHANCE attribute, 0 without it).
pub(super) fn slot_enhance_level(slot: &Slot) -> i32 {
    slot.attributes
        .iter()
        .flatten()
        .flatten()
        .find(|a| a.name.as_deref() == Some(ENHANCE))
        .map_or(0, |a| enhance::level(a.value.as_deref()))
}

/// Item.QualityLevel of a projected slot (2 without a QUALITY attribute).
pub(super) fn slot_quality_level(slot: &Slot) -> i32 {
    slot.attributes
        .iter()
        .flatten()
        .flatten()
        .find(|a| a.name.as_deref() == Some(QUALITY))
        .map_or(2, |a| a.arg)
}

/// Prefix/SuffixEnchantLevel of a projected slot (unknown classes are 0).
pub(super) fn slot_enchant_levels(assets: &Assets, slot: &Slot) -> (i32, i32) {
    let level = |name: &str| {
        slot.attributes
            .iter()
            .flatten()
            .flatten()
            .find(|a| a.name.as_deref() == Some(name))
            .and_then(|a| a.value.as_deref())
            .and_then(|v| assets.enhance.as_ref()?.enchant(v))
            .map_or(0, |i| i.level)
    };
    (level(PREFIX), level(SUFFIX))
}
