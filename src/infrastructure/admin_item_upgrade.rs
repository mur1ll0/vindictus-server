//! Panel edit of one equipment item's ENHANCE level, PREFIX/SUFFIX enchants and, for a
//! Combine Craft item, its parts (docs/future/painel-personagem-e-busca.md, section 2;
//! docs/future/combine-craft.md, CC1): the content's facts about the class, the options the
//! item accepts, a before/after tooltip preview and the offline write with its audit row.
//! The rules are `domain::item_upgrade` and `domain::combine_craft`; the stats are the game's
//! Item.Stat (`minimum_item_stat::equipment_with`, through `admin_tooltip::build`). Item
//! stats are recomputed from the items when the character loads, so an offline change needs
//! no Gear refresh; the costumes do not depend on these attributes.
use super::{
    admin_characters::{EnglishNames, ItemAttribute},
    admin_store::{self, AuditRecord},
    admin_tooltip::{self, ItemTooltip},
    item_enhance::Contents,
    minimum_assets::Assets,
    minimum_character::MinimumError,
};
use crate::domain::{
    combine_craft::{self as cc, COMBINATION},
    item_attribute::Attributes,
    item_upgrade::{self, ENHANCE, Facts, PREFIX, Refusal, SUFFIX},
};
use serde::{Deserialize, Serialize};
use sqlx::{PgPool, Postgres, Transaction};

fn fail() -> MinimumError {
    MinimumError::Conflict
}

fn utf16_key(class: &str) -> Vec<u8> {
    class.encode_utf16().flat_map(u16::to_le_bytes).collect()
}

/// The content's facts of an equipment class; None when the class is not equipment.
pub(super) struct ClassFacts {
    class: String,
    category: String,
    equip_class: Option<String>,
    enchantable: bool,
    max_enhance: i32,
}

/// What a combined item's attributes add to the facts: its main part's limits.
#[derive(Clone, Copy)]
struct PartLimits {
    max_enhance: i32,
    enchant_max: Option<i32>,
}

/// The limits of the item's attributes: `None` when not combined (no COMBINATION).
fn part_limits(contents: &Contents, list: &[ItemAttribute]) -> Result<Option<PartLimits>, ()> {
    let Some(combination) = attribute(list, COMBINATION) else {
        return Ok(None);
    };
    let main = cc::main_part(contents.combine(), &combination.value).map_err(|_| ())?;
    Ok(Some(PartLimits {
        max_enhance: contents.max_level_of(main.and_then(|p| p.enhance_type.as_deref())),
        enchant_max: match main {
            None => Some(0),
            Some(p) => p.enchant_max_level,
        },
    }))
}

impl ClassFacts {
    pub(super) fn of(assets: &Assets, class: &str) -> Option<Self> {
        let key = utf16_key(class);
        let contents = assets.enhance.as_ref()?;
        let category = assets
            .equipment
            .as_ref()?
            .category(&assets.catalog, &key)
            .ok()?;
        Some(Self {
            class: class.to_owned(),
            category,
            equip_class: assets.equip_class.get(&key).cloned().flatten(),
            enchantable: contents.enchantable(&key).is_some_and(|e| e != 0),
            max_enhance: contents.max_level(&key),
        })
    }
    pub(super) fn facts(&self) -> Facts<'_> {
        self.facts_with(None)
    }
    fn facts_with(&self, parts: Option<PartLimits>) -> Facts<'_> {
        Facts {
            class: &self.class,
            category: &self.category,
            equip_class: self.equip_class.as_deref(),
            enchantable: self.enchantable,
            max_enhance: parts.map_or(self.max_enhance, |p| p.max_enhance),
            enchant_max: parts.and_then(|p| p.enchant_max),
        }
    }
}

/// The panel's "give item" with ENHANCE/PREFIX/SUFFIX attributes: the values the game could
/// produce for the class (B4.3b only checked that the stats were computable).
pub(super) fn check_give(
    assets: &Assets,
    class: &str,
    attributes: &Attributes,
) -> Result<(), Refusal> {
    if [ENHANCE, PREFIX, SUFFIX]
        .iter()
        .all(|n| attributes.get(n).is_none())
    {
        return Ok(());
    }
    let facts = ClassFacts::of(assets, class).ok_or(Refusal::NotEnchantable)?;
    let contents = assets.enhance.as_ref().ok_or(Refusal::UnknownEnchant)?;
    item_upgrade::check_attributes(&facts.facts(), attributes, |c| contents.enchant(c))
}

/// One enchant the item accepts, with the client's texts.
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EnchantOption {
    /// EnchantClass.
    pub class: String,
    pub name: String,
    /// EnchantLevel (1 = rank F … 6 = A, 7–9 = ranks 9–7).
    pub rank: i32,
    pub min_arg: i32,
    pub max_arg: i32,
    /// The stat lines (with their conditions) as the tooltip shows them.
    pub lines: Vec<String>,
}

/// One part of a Combine Craft group as the panel offers it.
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct PartOption {
    /// CombineCraftPartsInfo.ID.
    pub id: i32,
    pub item_class: String,
    pub name: Option<String>,
    /// The part item's ItemClassInfo.Rarity (3 = Intermediate, 4 = Advanced, 5 = Rare) and
    /// its client name.
    pub rarity: Option<i32>,
    pub rarity_name: Option<String>,
    /// ChangingMaterialGroup (the part change cost group).
    pub changing_material_group: i32,
    /// Largest Enhance level of the part's EnhanceType (-1 without one).
    pub enhance_max: i32,
    /// EnchantMaxLevel (None: no limit).
    pub enchant_max: Option<i32>,
    /// The part's own stats (non-zero), as "label value".
    pub stats: Vec<String>,
    /// The VariableStatInfo bonus ranges; empty when the part has none (not selectable).
    pub ranges: Vec<BonusRange>,
    /// The abilities the part can roll (empty: none).
    pub abilities: Vec<AbilityOption>,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct BonusRange {
    /// Stats index written in the PS value.
    pub index: i32,
    pub stat: String,
    pub label: String,
    /// The delta added to the part's stat: min_delta..=max_delta.
    pub min_delta: i32,
    pub max_delta: i32,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct AbilityOption {
    /// AbilityClassInfo.ID (PS Arg2).
    pub id: i32,
    pub class: String,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct PartGroup {
    pub group: String,
    pub parts: Vec<PartOption>,
}

/// A part choice: the part, one delta per bonus range (range order) and the ability (0
/// without one).
#[derive(Clone, Debug, Serialize, Deserialize, utoipa::ToSchema)]
pub struct PartChoice {
    pub part: i32,
    pub deltas: Vec<i32>,
    #[serde(default)]
    pub ability: i32,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct CombineOptions {
    /// CombineCraftInfo is enabled (the NPC combination); false for the 1.69 female raid
    /// armour, whose parts the panel still writes (operator decision of 19/12/2026).
    pub craft_enabled: bool,
    /// The item's groups (CombineCraftInfo.PartsList order).
    pub groups: Vec<PartGroup>,
    /// The item's parts in COMBINATION order (empty without parts).
    pub current: Vec<PartChoice>,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct UpgradeOptions {
    pub item_class: String,
    /// Largest Enhance level of the item's type; 0 without refining.
    pub enhance_max: i32,
    pub enhance: i32,
    pub enchantable: bool,
    pub prefix: Option<String>,
    pub prefix_arg: i32,
    pub suffix: Option<String>,
    pub suffix_arg: i32,
    pub prefixes: Vec<EnchantOption>,
    pub suffixes: Vec<EnchantOption>,
    /// The Combine Craft parts of a combined class (None for other items).
    pub combine: Option<CombineOptions>,
    pub tooltip: ItemTooltip,
}

/// The values the panel asks for: Enhance level (0 removes), each enchant with its Arg and,
/// when given, the Combine Craft parts (an empty list removes them).
#[derive(Clone, Debug, Default)]
pub struct Upgrade {
    pub enhance: i32,
    pub prefix: Option<(String, i32)>,
    pub suffix: Option<(String, i32)>,
    pub parts: Option<Vec<PartChoice>>,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct UpgradePreview {
    pub before: ItemTooltip,
    pub after: ItemTooltip,
}

/// An item of the character, as the edit reads it.
struct Held {
    class: String,
    attributes: Vec<ItemAttribute>,
    tradable: bool,
    equippable: Option<(i32, i32, [i32; 3])>,
}

type HeldRow = (Vec<u8>, bool, Option<i32>, Option<i32>, Option<[i32; 3]>);

async fn held(
    tx: &mut Transaction<'_, Postgres>,
    cid: i64,
    item: i64,
) -> Result<Option<Held>, MinimumError> {
    let row: Option<HeldRow> = sqlx::query_as(
        "SELECT i.item_class_utf16, i.tradable, e.reduced_durability, e.max_durability_bonus,
                ARRAY[e.color1, e.color2, e.color3]
         FROM game_items i JOIN game_equippables e ON e.id = i.id
         WHERE i.id = $1 AND i.owner_id = $2",
    )
    .bind(item)
    .bind(cid)
    .fetch_optional(&mut **tx)
    .await?;
    let Some((class, tradable, lost, bonus, colors)) = row else {
        return Ok(None);
    };
    let attributes: Vec<(Vec<u8>, Vec<u8>, i32, i32)> = sqlx::query_as(
        "SELECT attribute_bytes, value_bytes, arg, arg2 FROM game_item_attributes
         WHERE item_id = $1 ORDER BY id LIMIT 64",
    )
    .bind(item)
    .fetch_all(&mut **tx)
    .await?;
    let units: Vec<u16> = class
        .as_chunks::<2>()
        .0
        .iter()
        .map(|p| u16::from_le_bytes(*p))
        .collect();
    let ascii = |b: &[u8]| String::from_utf8_lossy(b).into_owned();
    Ok(Some(Held {
        class: String::from_utf16(&units).map_err(|_| fail())?,
        attributes: attributes
            .into_iter()
            .map(|(name, value, arg, arg2)| ItemAttribute {
                name: ascii(&name),
                value: ascii(&value),
                arg,
                arg2,
            })
            .collect(),
        tradable,
        equippable: Some((
            lost.unwrap_or(0),
            bonus.unwrap_or(0),
            colors.unwrap_or([0; 3]),
        )),
    }))
}

fn attribute<'a>(list: &'a [ItemAttribute], name: &str) -> Option<&'a ItemAttribute> {
    list.iter().find(|a| a.name == name)
}

fn is_parts_attribute(name: &str) -> bool {
    name == COMBINATION || cc::is_parts_stat(name)
}

/// The item's attributes with ENHANCE/PREFIX/SUFFIX replaced and, when `parts` is given,
/// COMBINATION/PS_<k> replaced by them (others kept, in order).
fn replaced(
    list: &[ItemAttribute],
    upgrade: &Upgrade,
    parts: Option<&[(String, String, i32, i32)]>,
) -> Vec<ItemAttribute> {
    let mut out: Vec<ItemAttribute> = list
        .iter()
        .filter(|a| {
            ![ENHANCE, PREFIX, SUFFIX].contains(&a.name.as_str())
                && (parts.is_none() || !is_parts_attribute(&a.name))
        })
        .cloned()
        .collect();
    for (name, value, arg, arg2) in parts.unwrap_or_default() {
        out.push(ItemAttribute {
            name: name.clone(),
            value: value.clone(),
            arg: *arg,
            arg2: *arg2,
        });
    }
    if upgrade.enhance != 0 {
        out.push(ItemAttribute {
            name: ENHANCE.into(),
            value: upgrade.enhance.to_string(),
            arg: 0,
            arg2: 0,
        });
    }
    for (name, value) in [(PREFIX, &upgrade.prefix), (SUFFIX, &upgrade.suffix)] {
        if let Some((class, arg)) = value {
            out.push(ItemAttribute {
                name: name.into(),
                value: class.clone(),
                arg: *arg,
                arg2: 0,
            });
        }
    }
    out
}

/// Judges the request and returns the item's attributes after it.
fn judge(
    assets: &Assets,
    facts: &ClassFacts,
    held: &[ItemAttribute],
    upgrade: &Upgrade,
) -> Result<Vec<ItemAttribute>, Refusal> {
    let contents = assets.enhance.as_ref().ok_or(Refusal::UnknownEnchant)?;
    let parts = match &upgrade.parts {
        None => None,
        Some(choices) if choices.is_empty() => Some(Vec::new()),
        Some(choices) => {
            let craft = contents
                .combine()
                .craft(&facts.class)
                .ok_or(Refusal::Parts(cc::Refusal::NoCraft))?;
            let choices: Vec<cc::Choice> = choices
                .iter()
                .map(|c| cc::Choice {
                    part: c.part,
                    deltas: c.deltas.clone(),
                    ability: c.ability,
                })
                .collect();
            Some(cc::attributes(contents.combine(), craft, &choices).map_err(Refusal::Parts)?)
        }
    };
    let after = replaced(held, upgrade, parts.as_deref());
    let limits =
        part_limits(contents, &after).map_err(|()| Refusal::Parts(cc::Refusal::UnknownPart))?;
    let facts = facts.facts_with(limits);
    item_upgrade::check_enhance(&facts, upgrade.enhance)?;
    for (value, prefix) in [(&upgrade.prefix, true), (&upgrade.suffix, false)] {
        if let Some((class, arg)) = value {
            item_upgrade::check_enchant(&facts, contents.enchant(class), prefix, *arg)?;
        }
    }
    Ok(after)
}

fn options_of(
    names: &EnglishNames,
    assets: &Assets,
    facts: &Facts<'_>,
    prefix: bool,
) -> Vec<EnchantOption> {
    let Some(contents) = assets.enhance.as_ref() else {
        return Vec::new();
    };
    item_upgrade::options(facts, contents.enchants(), prefix)
        .into_iter()
        .map(|info| {
            let (name, lines) = admin_tooltip::enchant_text(names, assets, &info.class, prefix);
            EnchantOption {
                class: info.class.clone(),
                name,
                rank: info.level,
                min_arg: info.min_arg,
                max_arg: info.max_arg,
                lines,
            }
        })
        .collect()
}

fn stat_label(names: &EnglishNames, stat: &str) -> String {
    names
        .text(&format!("GAMEUI_HEROES_ITEMSTAT_{stat}"))
        .unwrap_or_else(|| stat.to_owned())
}

/// The Combine Craft options of a combined class: each group's parts with their tier,
/// limits, stats, bonus ranges and abilities, and the item's current parts.
fn combine_options(
    names: &EnglishNames,
    contents: &Contents,
    class: &str,
    held: &[ItemAttribute],
) -> Option<CombineOptions> {
    let combine = contents.combine();
    let craft = combine.craft(class)?;
    let groups = craft
        .groups
        .iter()
        .map(|group| PartGroup {
            group: group.clone(),
            parts: combine
                .parts_of_group(group)
                .map(|part| {
                    let rarity = names
                        .item_info(&part.item_class)
                        .and_then(|i| i.get("r")?.as_i64())
                        .and_then(|r| i32::try_from(r).ok());
                    let ranges = combine
                        .variable_stat(&part.item_class)
                        .and_then(|spec| cc::ranges(part, spec).ok())
                        .unwrap_or_default();
                    PartOption {
                        id: part.id,
                        item_class: part.item_class.clone(),
                        name: names.item_name(&part.item_class),
                        rarity,
                        rarity_name: rarity.and_then(|r| {
                            names.text(&format!("GAMEUI_HEROES_ITEMTOOLTIP_RARITY_{r}"))
                        }),
                        changing_material_group: part.changing_material_group,
                        enhance_max: contents.max_level_of(part.enhance_type.as_deref()),
                        enchant_max: part.enchant_max_level,
                        stats: cc::PART_STATS
                            .iter()
                            .zip(part.stats)
                            .filter(|(_, v)| *v != 0)
                            .map(|(s, v)| format!("{} {v}", stat_label(names, s)))
                            .collect(),
                        ranges: ranges
                            .iter()
                            .map(|r| BonusRange {
                                index: r.index,
                                stat: r.stat.to_owned(),
                                label: stat_label(names, r.stat),
                                min_delta: r.min_delta(),
                                max_delta: r.max_delta(),
                            })
                            .collect(),
                        abilities: cc::abilities(combine, part)
                            .into_iter()
                            .map(|(id, class)| AbilityOption {
                                id,
                                class: class.to_owned(),
                            })
                            .collect(),
                    }
                })
                .collect(),
        })
        .collect();
    let current = attribute(held, COMBINATION)
        .and_then(|c| {
            cc::stored_choices(combine, &c.value, |name| {
                attribute(held, name).map(|a| (a.value.as_str(), a.arg, a.arg2))
            })
        })
        .unwrap_or_default()
        .into_iter()
        .map(|c| PartChoice {
            part: c.part,
            deltas: c.deltas,
            ability: c.ability,
        })
        .collect();
    Some(CombineOptions {
        craft_enabled: craft.enabled,
        groups,
        current,
    })
}

#[derive(Debug)]
pub enum Outcome<T> {
    Done(T),
    /// No equipment item of this character with that ID.
    NotFound,
    /// The item is not refinable/enchantable that way.
    Refused(Refusal),
    /// The item already has these values.
    Unchanged,
    Online,
    Repeated,
}

async fn read_only(pool: &PgPool) -> Result<Transaction<'_, Postgres>, MinimumError> {
    let mut tx = pool.begin().await?;
    sqlx::query("SET TRANSACTION ISOLATION LEVEL REPEATABLE READ READ ONLY")
        .execute(&mut *tx)
        .await?;
    Ok(tx)
}

async fn holder(
    tx: &mut Transaction<'_, Postgres>,
    cid: i64,
) -> Result<(super::minimum_item_stat::ItemContext, i32, i32), MinimumError> {
    let context = super::minimum_item_stat::context(tx, cid).await?;
    let (level, class): (i32, i16) =
        sqlx::query_as("SELECT level, class FROM game_character_info WHERE id = $1")
            .bind(cid)
            .fetch_one(&mut **tx)
            .await?;
    Ok((context, level, i32::from(class)))
}

fn tooltip(
    names: &EnglishNames,
    assets: &Assets,
    owner: &(super::minimum_item_stat::ItemContext, i32, i32),
    item: &Held,
    attributes: &[ItemAttribute],
) -> ItemTooltip {
    admin_tooltip::build(
        names,
        Some(assets),
        Some((&owner.0, owner.1, owner.2)),
        &admin_tooltip::Input {
            class: &item.class,
            attributes,
            tradable: item.tradable,
            equippable: item.equippable,
        },
    )
}

/// The Enhance levels, enchants and parts one item of the character accepts.
pub async fn options(
    pool: &PgPool,
    names: &EnglishNames,
    assets: &Assets,
    cid: i64,
    item: i64,
) -> Result<Outcome<UpgradeOptions>, MinimumError> {
    let mut tx = read_only(pool).await?;
    let Some(held) = held(&mut tx, cid, item).await? else {
        return Ok(Outcome::NotFound);
    };
    let owner = holder(&mut tx, cid).await?;
    tx.commit().await?;
    let Some(facts) = ClassFacts::of(assets, &held.class) else {
        return Ok(Outcome::Refused(Refusal::NotEnchantable));
    };
    let contents = assets.enhance.as_ref().ok_or_else(fail)?;
    let limits = part_limits(contents, &held.attributes).unwrap_or(Some(PartLimits {
        max_enhance: -1,
        enchant_max: Some(0),
    }));
    let current = facts.facts_with(limits);
    let enchant = |name| attribute(&held.attributes, name).map(|a| (a.value.clone(), a.arg));
    let (prefix, prefix_arg) = enchant(PREFIX).unzip();
    let (suffix, suffix_arg) = enchant(SUFFIX).unzip();
    Ok(Outcome::Done(UpgradeOptions {
        enhance_max: current.max_enhance.max(0),
        enhance: attribute(&held.attributes, ENHANCE)
            .and_then(|a| a.value.parse().ok())
            .unwrap_or(0),
        enchantable: facts.enchantable,
        prefix,
        prefix_arg: prefix_arg.unwrap_or(0),
        suffix,
        suffix_arg: suffix_arg.unwrap_or(0),
        // Without the main part's limit: the panel filters by the chosen main part.
        prefixes: options_of(names, assets, &facts.facts(), true),
        suffixes: options_of(names, assets, &facts.facts(), false),
        combine: combine_options(names, contents, &held.class, &held.attributes),
        tooltip: tooltip(names, assets, &owner, &held, &held.attributes),
        item_class: held.class,
    }))
}

/// Before/after tooltips for the requested values, without writing.
pub async fn preview(
    pool: &PgPool,
    names: &EnglishNames,
    assets: &Assets,
    cid: i64,
    item: i64,
    upgrade: &Upgrade,
) -> Result<Outcome<UpgradePreview>, MinimumError> {
    let mut tx = read_only(pool).await?;
    let Some(held) = held(&mut tx, cid, item).await? else {
        return Ok(Outcome::NotFound);
    };
    let owner = holder(&mut tx, cid).await?;
    tx.commit().await?;
    let Some(facts) = ClassFacts::of(assets, &held.class) else {
        return Ok(Outcome::Refused(Refusal::NotEnchantable));
    };
    let after = match judge(assets, &facts, &held.attributes, upgrade) {
        Ok(after) => after,
        Err(refusal) => return Ok(Outcome::Refused(refusal)),
    };
    Ok(Outcome::Done(UpgradePreview {
        before: tooltip(names, assets, &owner, &held, &held.attributes),
        after: tooltip(names, assets, &owner, &held, &after),
    }))
}

/// The attributes as audit text: ENHANCE, PREFIX and SUFFIX with their Arg, and the parts.
fn audit_view(list: &[ItemAttribute], tradable: bool) -> String {
    let pick = |name| attribute(list, name).map(|a| format!("{}({})", a.value, a.arg));
    let parts: Vec<String> = list
        .iter()
        .filter(|a| cc::is_parts_stat(&a.name))
        .map(|a| format!("{}={}({},{})", a.name, a.value, a.arg, a.arg2))
        .collect();
    serde_json::json!({
        "enhance": pick(ENHANCE), "prefix": pick(PREFIX), "suffix": pick(SUFFIX),
        "combination": attribute(list, COMBINATION).map(|a| a.value.clone()), "parts": parts,
        "tradable": tradable
    })
    .to_string()
}

/// Write the values on an offline character's item, with the audit row in the same
/// transaction. Values the game binds at (Enhance 9, EnchantLevel 7) make it untradable;
/// ItemCombinationSession gives the combined item unbound.
pub async fn apply(
    pool: &PgPool,
    assets: &Assets,
    cid: i64,
    item: i64,
    upgrade: &Upgrade,
    mut audit: AuditRecord<'_>,
) -> Result<Outcome<(String, String)>, MinimumError> {
    let user: Option<(i32, String, i64)> = sqlx::query_as(
        "SELECT u.id,u.name,u.local_revision FROM game_character_info c JOIN game_users u ON u.id=c.uid WHERE c.id=$1",
    )
    .bind(cid)
    .fetch_optional(pool)
    .await?;
    let (uid, name, revision) = user.ok_or_else(fail)?;
    let owner = super::character_lobby::UserKey {
        uid,
        name: &name,
        revision,
    };
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, &owner, cid).await?;
    let connected: bool =
        sqlx::query_scalar("SELECT is_connected FROM game_character_info WHERE id=$1")
            .bind(cid)
            .fetch_one(&mut *tx)
            .await?;
    if connected {
        return Ok(Outcome::Online);
    }
    let Some(held) = held(&mut tx, cid, item).await? else {
        return Ok(Outcome::NotFound);
    };
    let Some(facts) = ClassFacts::of(assets, &held.class) else {
        return Ok(Outcome::Refused(Refusal::NotEnchantable));
    };
    let after = match judge(assets, &facts, &held.attributes, upgrade) {
        Ok(after) => after,
        Err(refusal) => return Ok(Outcome::Refused(refusal)),
    };
    // The stats must stay computable, as for every item the game loads.
    let stored = Attributes::new(
        after
            .iter()
            .map(|a| {
                crate::domain::item_attribute::Attribute::from_stored(
                    a.name.as_bytes(),
                    a.value.as_bytes(),
                    a.arg,
                    a.arg2,
                )
            })
            .collect::<Result<Vec<_>, _>>()
            .map_err(|_| fail())?,
    )
    .map_err(|_| fail())?;
    let context = super::minimum_item_stat::context(&mut tx, cid).await?;
    super::minimum_item_stat::equipment_with(
        assets,
        &utf16_key(&held.class),
        &stored,
        Some(&context),
    )?;
    let current = super::minimum_inventory::load_attributes(&mut tx, &[item])
        .await?
        .remove(&item)
        .unwrap_or_default();
    if upgrade.parts.is_some() {
        let names = std::iter::once(COMBINATION.to_owned())
            .chain((0..cc::PARTS_MAX).map(cc::parts_stat_name));
        for name in names {
            let new = attribute(&after, &name);
            super::minimum_enhance::set_attribute_args(
                &mut tx,
                item,
                &current,
                &name,
                new.map(|a| a.value.as_str()),
                new.map_or(0, |a| a.arg),
                new.map_or(0, |a| a.arg2),
            )
            .await?;
        }
    }
    let enhance = (upgrade.enhance != 0).then(|| upgrade.enhance.to_string());
    super::minimum_enhance::set_attribute_args(
        &mut tx,
        item,
        &current,
        ENHANCE,
        enhance.as_deref(),
        0,
        0,
    )
    .await?;
    let contents = assets.enhance.as_ref().ok_or_else(fail)?;
    let mut levels = [0; 2];
    for (n, (name, value)) in [(PREFIX, &upgrade.prefix), (SUFFIX, &upgrade.suffix)]
        .into_iter()
        .enumerate()
    {
        let (class, arg) = value
            .as_ref()
            .map_or((None, 0), |(c, a)| (Some(c.as_str()), *a));
        levels[n] = class
            .and_then(|c| contents.enchant(c))
            .map_or(0, |i| i.level);
        super::minimum_enhance::set_attribute_args(&mut tx, item, &current, name, class, arg, 0)
            .await?;
    }
    let tradable = held.tradable && !item_upgrade::binds(upgrade.enhance, levels);
    if tradable != held.tradable {
        sqlx::query("UPDATE game_items SET tradable=false WHERE id=$1")
            .bind(item)
            .execute(&mut *tx)
            .await?;
    }
    let before = audit_view(&held.attributes, held.tradable);
    let after = audit_view(&after, tradable);
    if before == after {
        return Ok(Outcome::Unchanged);
    }
    audit.before = Some(before.clone());
    audit.after = Some(after.clone());
    match admin_store::insert_audit(&mut tx, &audit).await {
        Ok(()) => {}
        Err(sqlx::Error::Database(e)) if e.is_unique_violation() => return Ok(Outcome::Repeated),
        Err(e) => return Err(e.into()),
    }
    tx.commit().await?;
    Ok(Outcome::Done((before, after)))
}
