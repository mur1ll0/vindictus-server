//! Bracelet gemstones: ItemRequestProperty.AddGemstoneInfo (the GEMSTONEINFO slots a new
//! BRACELET item gets), RequestBraceletCombinationProcessor (a gemstone fills one slot:
//! GS_<slot> with the rolled deltas, Arg = the gemstone Grade, Arg2 = its GemstoneInfo.ID),
//! RequestGemstoneRollbackProcessor (a changed slot goes back to the element it had) and the
//! GemstoneStat attribute entity (Item.Stat of a GS_<slot>).
//!
//! GEMSTONEINFO is "<type>;<grade>;…", one pair per slot sorted by GemstoneType (Diamond 0,
//! Sapphire 1, Ruby 2, Emerald 3); grade 0 is an empty slot. GS_<slot> holds
//! "<Stats index>;<delta>;…" over the gemstone's own GemstoneInfo stats.
use super::combine_craft::{self, PART_STATS};
use std::collections::BTreeMap;

pub const BRACELET: &str = "BRACELET";
pub const GEMSTONE: &str = "GEMSTONE";
pub const GEMSTONE_INFO: &str = "GEMSTONEINFO";
const GEMSTONE_STAT_PREFIX: &str = "GS_";
/// AttributeClass.GemstoneTypes (Enum.GetValues(GemstoneType)).
pub const GEMSTONE_TYPES: usize = 4;

/// BraceletCombinationResultCode.
pub const COMBINATION_SUCCESS: i32 = 0;
pub const CHANGING_SUCCESS: i32 = 1;
pub const CHANGING_SUCCESS_ROLLBACK: i32 = 2;
pub const NO_BRACELET_ITEM: i32 = 3;
pub const NO_GEMSTONE_ITEM: i32 = 4;
pub const NOT_BRACELET_ITEM: i32 = 5;
pub const NOT_GEMSTONE_ITEM: i32 = 6;
pub const DESTROY_ITEM_FAIL: i32 = 7;
pub const SAVE_FAIL: i32 = 8;
pub const WRONG_GEMSTONE_INFO_ATTRIBUTE: i32 = 9;
pub const ALREADY_COMBINED: i32 = 12;
pub const NOT_COMBINED: i32 = 13;
pub const ALREADY_HAS_ATTRIBUTE: i32 = 14;
pub const HAS_NOT_ATTRIBUTE: i32 = 15;
pub const WRONG_GOLD: i32 = 16;
pub const REQUIRED_GOLD: i32 = 17;
pub const NOT_SAME_TYPE: i32 = 18;
pub const NOT_EXIST_TYPE: i32 = 19;
pub const NOT_EXIST_GRADE: i32 = 20;
pub const STAT_EXTRACTION: i32 = 21;
pub const NOT_EXIST_GEMSTONE_ID: i32 = 22;
pub const ROLLBACK_FAIL: i32 = 24;
pub const ROLLBACK_NOT_SAME_ID: i32 = 25;
pub const PREVIOUS_GEMSTONE_STAT: i32 = 26;

/// BraceletCombinationResultCode names (ResultMessage = code.ToString()).
const RESULT_NAMES: [&str; 28] = [
    "CombinationSuccess",
    "ChangingSuccess",
    "ChangingSuccess_Rollback",
    "CombinationError_NoBraceletItem",
    "CombinationError_NoGemstoneItem",
    "CombinationError_NotBraceletItem",
    "CombinationError_NotGemstoneItem",
    "CombinationError_DestoryItemFail",
    "CombinationError_SaveFail",
    "CombinationError_WrongGemstoneInfoAttribute",
    "CombinationError_WrongStatAttribute",
    "CombinationError_WrongGemstoneType",
    "CombinationError_AlreadyCombined",
    "CombinationError_NotCombined",
    "CombinationError_AlreadyHasAttribute",
    "CombinationError_HasNotAttribute",
    "CombinationError_WrongGold",
    "CombiantionError_RequiredGold",
    "CombinationError_NotSameType",
    "CombinationError_NotExistType",
    "CombinationError_NotExistGrade",
    "CombinationError_StatExtraction",
    "CombinationError_NotExistGemstoneID",
    "CombinationError_ChangingDiffStat",
    "CombinationError_RollbackFail",
    "CombinationError_RollbackNotSameID",
    "CombinationError_PreviousGemstoneStat",
    "CombinationError_newGemstoneStat",
];

/// The ResultMessage of a code ("" outside the enum).
pub fn result_name(code: i32) -> &'static str {
    usize::try_from(code)
        .ok()
        .and_then(|i| RESULT_NAMES.get(i).copied())
        .unwrap_or("")
}

/// The GS_<slot> attribute name.
pub fn gemstone_stat_name(slot: i32) -> String {
    format!("{GEMSTONE_STAT_PREFIX}{slot}")
}

/// AttributeClass.GemstoneStats membership (GS_0 … GS_3).
pub fn is_gemstone_stat(name: &str) -> bool {
    (0..GEMSTONE_TYPES).any(|k| name == format!("{GEMSTONE_STAT_PREFIX}{k}"))
}

#[derive(Clone, Debug, PartialEq, Eq, thiserror::Error)]
pub enum BraceletError {
    #[error("malformed gemstone value")]
    Value,
    #[error("duplicate content row")]
    Duplicate,
}

/// Convert.ToInt32(string): white space and a sign allowed.
fn int(token: &str) -> Result<i32, BraceletError> {
    token
        .trim()
        .parse::<i32>()
        .map_err(|_| BraceletError::Value)
}

/// One enabled GemstoneInfo row; `stats` in PART_STATS order (GetGemstoneStatInfo).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Gemstone {
    pub id: i32,
    pub kind: i32,
    pub item_class: String,
    pub grade: i32,
    pub combination_price: i32,
    pub changing_price: i32,
    pub stats: [i32; 18],
}

impl Gemstone {
    /// GetGemstoneStatInfo(ItemClass)[name] (0 for a stat it does not set).
    fn base(&self, name: &str) -> i32 {
        PART_STATS
            .iter()
            .position(|s| *s == name)
            .map_or(0, |i| self.stats[i])
    }
}

/// The FeatureMatrix values AddGemstoneInfo reads.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct SlotSettings {
    pub duplication_count: i32,
    pub duplication_probability: i32,
    pub type_probability: String,
}

/// ItemContents' bracelet dictionaries.
#[derive(Clone, Debug, Default)]
pub struct Contents {
    /// Effective ItemClassInfo (Category, ExtraData) of the classes with a BRACELET or
    /// GEMSTONE row.
    classes: BTreeMap<String, (String, Option<String>)>,
    /// gemstoneInfoByID / gemstoneInfoByItemClass (enabled rows).
    by_id: BTreeMap<i32, Gemstone>,
    by_class: BTreeMap<String, i32>,
    settings: SlotSettings,
}

impl Contents {
    /// `classes`: the enabled ItemClassInfo rows (class, Category, ExtraData) in provider
    /// order, the last one of a class wins; `gemstones`: the enabled GemstoneInfo rows
    /// (ToDictionary by ID and by ItemClass: a duplicate refuses the load).
    pub fn new(
        classes: Vec<(String, String, Option<String>)>,
        gemstones: Vec<Gemstone>,
        settings: SlotSettings,
    ) -> Result<Self, BraceletError> {
        let mut out = Self {
            settings,
            ..Self::default()
        };
        for (class, category, extra) in classes {
            out.classes.insert(class, (category, extra));
        }
        for g in gemstones {
            if out.by_class.insert(g.item_class.clone(), g.id).is_some()
                || out.by_id.insert(g.id, g).is_some()
            {
                return Err(BraceletError::Duplicate);
            }
        }
        Ok(out)
    }
    /// ItemClassInfo.Category of a class with a BRACELET/GEMSTONE row.
    pub fn category(&self, class: &str) -> Option<&str> {
        self.classes.get(class).map(|(c, _)| c.as_str())
    }
    /// Whether a new item of `class` gets GEMSTONEINFO (ItemRequestProperty.Build_Common).
    pub fn is_bracelet(&self, class: &str) -> bool {
        self.category(class) == Some(BRACELET)
    }
    /// GetGemstoneInfo(int).
    pub fn gemstone(&self, id: i32) -> Option<&Gemstone> {
        self.by_id.get(&id)
    }
    /// GetGemstoneInfo(string).
    pub fn gemstone_of_class(&self, class: &str) -> Option<&Gemstone> {
        self.by_class.get(class).and_then(|id| self.by_id.get(id))
    }

    /// AddGemstoneInfo for a new item of `class` without GEMSTONEINFO: `None` when nothing
    /// is written (not a bracelet, a FeatureMatrix value missing, an unreadable
    /// ExtraData — all inside the source's try — or no slot). The source loops forever
    /// when the slot count exceeds what DuplicationCount allows; that is refused here.
    /// `next` is the `new Random()` of the call.
    pub fn gemstone_info(&self, class: &str, next: &mut dyn FnMut() -> f64) -> Option<String> {
        let (category, extra) = self.classes.get(class)?;
        if category != BRACELET {
            return None;
        }
        let s = &self.settings;
        if s.duplication_count == 0 || s.duplication_probability == 0 {
            return None;
        }
        if s.type_probability.is_empty() {
            return None;
        }
        let weights: Vec<&str> = s.type_probability.split(';').collect();
        if weights.len() != GEMSTONE_TYPES {
            return None;
        }
        let weights = weights
            .into_iter()
            .map(int)
            .collect::<Result<Vec<i32>, _>>()
            .ok()?;
        let total: f64 = weights.iter().map(|w| f64::from(*w)).sum();
        if total == 0.0 {
            return None;
        }
        // Convert.ToInt32(ExtraData): null is 0, "" throws.
        let mut slots = match extra {
            None => 0,
            Some(text) => int(text).ok()?,
        };
        let limit = i64::from(s.duplication_count.max(0)) * GEMSTONE_TYPES as i64;
        if i64::from(slots) > limit {
            return None;
        }
        let mut list: Vec<usize> = Vec::new();
        let mut taken = [0i32; GEMSTONE_TYPES];
        // A draw that lands past every bucket (rounding) draws again, as the source does.
        let mut rounds = 0u32;
        while slots > 0 {
            rounds += 1;
            if rounds > 1_000_000 {
                return None;
            }
            let mut start = 0.0;
            let r = next();
            for (key, weight) in weights.iter().enumerate() {
                let share = f64::from(*weight) / total;
                if r < share + start {
                    if taken[key] < s.duplication_count
                        && (taken[key] == 0
                            || next() <= f64::from(s.duplication_probability) / 100.0)
                    {
                        list.push(key);
                        taken[key] += 1;
                        slots -= 1;
                    }
                    break;
                }
                start += share;
            }
        }
        list.sort_unstable();
        (!list.is_empty()).then(|| {
            list.iter()
                .map(|k| format!("{k};0"))
                .collect::<Vec<_>>()
                .join(";")
        })
    }

    /// GemstoneStat.Stat of a GS_<slot> (value, Arg2 = GemstoneInfo.ID): `None` when the
    /// entity does not load (no gemstone for the ID) or has no delta (its Stat stays null);
    /// otherwise every non-zero stat of the gemstone plus its delta, in PART_STATS order.
    pub fn gemstone_stat(
        &self,
        value: &str,
        arg2: i32,
    ) -> Result<Option<Vec<(&'static str, i32)>>, BraceletError> {
        let Some(gem) = self.gemstone(arg2) else {
            return Ok(None);
        };
        let deltas = deltas(value)?;
        if deltas.is_empty() {
            return Ok(None);
        }
        Ok(Some(with_deltas(gem, &deltas)))
    }
}

/// The "<Stats index>;<value>;…" pairs of a GS_ value (only for an even token count,
/// unknown indexes skipped, a repeated stat throws: Dictionary.Add).
fn deltas(value: &str) -> Result<Vec<(&'static str, i32)>, BraceletError> {
    let tokens: Vec<&str> = value.split(';').collect();
    let mut out: Vec<(&'static str, i32)> = Vec::new();
    if !tokens.len().is_multiple_of(2) {
        return Ok(out);
    }
    for pair in tokens.as_chunks::<2>().0 {
        let name = combine_craft::stat_name(int(pair[0])?);
        let delta = int(pair[1])?;
        if let Some(name) = name {
            if out.iter().any(|(n, _)| *n == name) {
                return Err(BraceletError::Value);
            }
            out.push((name, delta));
        }
    }
    Ok(out)
}

/// The gemstone's non-zero stats plus the deltas (UpdateBonusStat and the processor's
/// newGemstoneStatDic).
fn with_deltas(gem: &Gemstone, deltas: &[(&'static str, i32)]) -> Vec<(&'static str, i32)> {
    PART_STATS
        .iter()
        .zip(gem.stats)
        .filter(|(_, base)| *base != 0)
        .map(|(name, base)| {
            let d = deltas
                .iter()
                .find(|(n, _)| n == name)
                .map_or(0, |(_, d)| *d);
            (*name, base.wrapping_add(d))
        })
        .collect()
}

/// The bounds of each entry of a gemstone's VariableStatInfo whose stat the gemstone sets:
/// (stat, the gemstone's own value, minimum, maximum). `None` on an unreadable entry.
fn bounds<'a>(gem: &Gemstone, spec: &'a str) -> Option<Vec<(&'a str, i32, i32, i32)>> {
    let mut out = Vec::new();
    for entry in spec.split(':') {
        if entry.is_empty() {
            continue;
        }
        let open = entry.find('(')?;
        let name = &entry[..open];
        let value = gem.base(name);
        if value == 0 {
            continue;
        }
        let (mut min, mut max) = (value, value);
        for token in entry[open..].split(['(', '|', ')']) {
            if token.is_empty() {
                continue;
            }
            let percent = token.contains('%');
            let n = int(&token.replace('%', "")).ok()?;
            let bound = if percent {
                value.wrapping_add(value.wrapping_mul(n) / 100)
            } else {
                value.wrapping_add(n)
            };
            if n < 0 {
                min = bound;
            } else {
                max = bound;
            }
        }
        out.push((name, value, min, max));
    }
    Some(out)
}

/// Every non-zero stat of a gemstone with the lowest and the highest value `extract` can
/// give it, in PART_STATS order (both are the gemstone's own value without an entry).
pub fn stat_ranges(gem: &Gemstone, spec: Option<&str>) -> Vec<(&'static str, i32, i32)> {
    let bounds = spec.and_then(|s| bounds(gem, s)).unwrap_or_default();
    PART_STATS
        .iter()
        .zip(gem.stats)
        .filter(|(_, base)| *base != 0)
        .map(|(name, base)| {
            bounds
                .iter()
                .find(|(n, ..)| n == name)
                .map_or((*name, base, base), |(_, _, min, max)| (*name, *min, *max))
        })
        .collect()
}

/// VariableStatExtraction: for each entry of the gemstone's VariableStatInfo whose stat the
/// gemstone sets, a value drawn inside the entry's bounds (two NextDouble each) and stored
/// as its delta; `None` (CombinationError_StatExtraction) without a spec, without an
/// indexed entry or on an unreadable entry (the source's catch).
pub fn extract(
    gem: &Gemstone,
    spec: Option<&str>,
    next: &mut dyn FnMut() -> f64,
) -> Option<String> {
    let spec = spec.filter(|s| !s.is_empty())?;
    let mut text = Vec::new();
    for (name, value, min, max) in bounds(gem, spec)? {
        let (d, e) = (next(), next());
        let rolled = combine_craft::draw(min, max, d, e);
        if let Some(index) = combine_craft::stat_index(name) {
            text.push(format!("{index};{}", rolled.wrapping_sub(value)));
        }
    }
    (!text.is_empty()).then(|| text.join(";"))
}

/// One stored attribute as the processor reads it.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Element {
    pub name: String,
    pub value: String,
    pub arg: i32,
    pub arg2: i32,
}

/// ItemOwner's rollback state after a change (BreaceletItemID, PreviousGemstoneInfo,
/// PreviousGemstoneElement).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Rollback {
    pub bracelet_id: i64,
    pub gemstone_info: String,
    pub element: Element,
}

/// The request with the items as the processor finds them.
pub struct Request<'a> {
    pub bracelet_id: i64,
    pub gemstone_id: i64,
    pub slot: i32,
    pub is_changing: bool,
    /// The bracelet's class and its attributes (`None`: not the owner's item).
    pub bracelet: Option<(&'a str, &'a [Element])>,
    /// The gemstone's class (`None`: not the owner's item).
    pub gemstone: Option<&'a str>,
    /// GetItems(Gold).ItemCount().
    pub gold: i64,
}

/// What a successful request writes and answers.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Combination {
    pub code: i32,
    /// GS_<slot> (Arg = gemstone Grade, Arg2 = GemstoneInfo.ID).
    pub stat: Element,
    pub gemstone_info: String,
    pub price: i32,
    pub previous_stat: Option<Vec<(&'static str, i32)>>,
    pub new_stat: Vec<(&'static str, i32)>,
}

/// A refused request: `None` fails without a message (FailMessage only).
pub type Refusal = Option<i32>;

/// The processor's decision and the rollback state it leaves on the owner (a change sets
/// it before the stat and destroy steps, so a later refusal keeps it).
pub struct Decision {
    pub result: Result<Combination, Refusal>,
    pub rollback: Option<Rollback>,
}

/// RequestBraceletCombinationProcessor up to the item changes. `spec` is the enabled
/// VariableStatInfo of a class; `next` the `new Random((int)DateTime.Now.Ticks)`.
pub fn combine(
    contents: &Contents,
    spec: &dyn Fn(&str) -> Option<String>,
    request: &Request<'_>,
    next: &mut dyn FnMut() -> f64,
) -> Decision {
    let mut rollback = None;
    let result = decide(contents, spec, request, next, &mut rollback);
    Decision { result, rollback }
}

fn decide(
    contents: &Contents,
    spec: &dyn Fn(&str) -> Option<String>,
    request: &Request<'_>,
    next: &mut dyn FnMut() -> f64,
    rollback: &mut Option<Rollback>,
) -> Result<Combination, Refusal> {
    if request.bracelet_id == -1 || request.gemstone_id == -1 {
        return Err(None);
    }
    let (bracelet_class, attributes) = request.bracelet.ok_or(Some(NO_BRACELET_ITEM))?;
    let gem_class = request.gemstone.ok_or(Some(NO_GEMSTONE_ITEM))?;
    let gem = contents
        .gemstone_of_class(gem_class)
        .ok_or(Some(NOT_EXIST_GEMSTONE_ID))?;
    if contents.category(bracelet_class) != Some(BRACELET) {
        return Err(Some(NOT_BRACELET_ITEM));
    }
    if contents.category(gem_class) != Some(GEMSTONE) {
        return Err(Some(NOT_GEMSTONE_ITEM));
    }
    let attribute = |name: &str| attributes.iter().find(|a| a.name == name);
    let info = attribute(GEMSTONE_INFO)
        .filter(|a| !a.value.is_empty())
        .ok_or(Some(WRONG_GEMSTONE_INFO_ATTRIBUTE))?;
    let (mut slot_type, mut slot_grade) = (-1, -1);
    let mut slots: Vec<(i32, i32)> = Vec::new();
    let tokens: Vec<&str> = info.value.split(';').collect();
    if tokens.len().is_multiple_of(2) {
        for (i, pair) in tokens.as_chunks::<2>().0.iter().enumerate() {
            if i32::try_from(i).ok() == Some(request.slot) {
                slot_type = int(pair[0]).map_err(|_| None)?;
                if gem.kind != slot_type {
                    return Err(Some(NOT_SAME_TYPE));
                }
                slot_grade = int(pair[1]).map_err(|_| None)?;
                if slot_grade != 0 && !request.is_changing {
                    return Err(Some(ALREADY_COMBINED));
                }
                if slot_grade == 0 && request.is_changing {
                    return Err(Some(NOT_COMBINED));
                }
            }
            slots.push((
                int(pair[0]).map_err(|_| None)?,
                int(pair[1]).map_err(|_| None)?,
            ));
        }
    }
    if slot_type == -1 {
        return Err(Some(NOT_EXIST_TYPE));
    }
    if slot_grade == -1 {
        return Err(Some(NOT_EXIST_GRADE));
    }
    let value = extract(gem, spec(gem_class).as_deref(), next).ok_or(Some(STAT_EXTRACTION))?;
    let stat = Element {
        name: gemstone_stat_name(request.slot),
        value,
        arg: gem.grade,
        arg2: gem.id,
    };
    let previous = attribute(&stat.name);
    match (request.is_changing, previous) {
        (false, Some(_)) => return Err(Some(ALREADY_HAS_ATTRIBUTE)),
        (true, None) => return Err(Some(HAS_NOT_ATTRIBUTE)),
        _ => {}
    }
    let price = if request.is_changing {
        gem.changing_price
    } else {
        gem.combination_price
    };
    if price == 0 {
        return Err(Some(WRONG_GOLD));
    }
    if request.gold < i64::from(price) {
        return Err(Some(REQUIRED_GOLD));
    }
    if let (true, Some(p)) = (request.is_changing, previous) {
        *rollback = Some(Rollback {
            bracelet_id: request.bracelet_id,
            gemstone_info: info.value.clone(),
            element: p.clone(),
        });
    }
    let gemstone_info = slots
        .iter()
        .enumerate()
        .map(|(j, (kind, grade))| {
            let grade = if i32::try_from(j).ok() == Some(request.slot) {
                gem.grade
            } else {
                *grade
            };
            format!("{kind};{grade}")
        })
        .collect::<Vec<_>>()
        .join(";");
    let previous_stat = match (request.is_changing, previous) {
        (true, Some(p)) => {
            // braceletItem.GemstoneStat(name): null without a loaded entity; an entity
            // without deltas has a null Stat, which throws.
            if contents.gemstone(p.arg2).is_none() {
                return Err(Some(PREVIOUS_GEMSTONE_STAT));
            }
            let stat = contents
                .gemstone_stat(&p.value, p.arg2)
                .map_err(|_| None)?
                .ok_or(None)?;
            Some(stat)
        }
        _ => None,
    };
    let new_stat = with_deltas(gem, &deltas(&stat.value).map_err(|_| None)?);
    Ok(Combination {
        code: if request.is_changing {
            CHANGING_SUCCESS
        } else {
            COMBINATION_SUCCESS
        },
        stat,
        gemstone_info,
        price,
        previous_stat,
        new_stat,
    })
}

/// RequestGemstoneRollbackProcessor up to the item change: the element and GEMSTONEINFO to
/// write back, or the refusal (`None`: no message).
pub fn rollback(
    state: Option<&Rollback>,
    bracelet_id: i64,
    bracelet_held: bool,
) -> Result<(Element, String), Refusal> {
    if bracelet_id == -1 {
        return Err(None);
    }
    let state = state
        .filter(|s| s.bracelet_id != 0 && !s.gemstone_info.is_empty())
        .ok_or(Some(ROLLBACK_FAIL))?;
    if state.bracelet_id != bracelet_id {
        return Err(Some(ROLLBACK_NOT_SAME_ID));
    }
    if !bracelet_held {
        return Err(Some(NO_BRACELET_ITEM));
    }
    Ok((state.element.clone(), state.gemstone_info.clone()))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn gem(id: i32, kind: i32, class: &str, grade: i32, stats: [(&str, i32); 4]) -> Gemstone {
        let mut s = [0; 18];
        for (name, v) in stats {
            s[PART_STATS.iter().position(|n| *n == name).unwrap()] = v;
        }
        Gemstone {
            id,
            kind,
            item_class: class.into(),
            grade,
            combination_price: 5000,
            changing_price: 6000,
            stats: s,
        }
    }

    fn contents() -> Contents {
        Contents::new(
            vec![
                ("bracelet_gold".into(), BRACELET.into(), Some("4".into())),
                ("bracelet_skin".into(), BRACELET.into(), Some("1".into())),
                ("gemstone_ruby_rank5".into(), GEMSTONE.into(), None),
                ("gemstone_diamond_rank3".into(), GEMSTONE.into(), None),
            ],
            vec![
                gem(
                    9,
                    2,
                    "gemstone_ruby_rank5",
                    5,
                    [("ATK", 5), ("MATK", 5), ("DEF", 5), ("HP", 75)],
                ),
                gem(
                    1,
                    0,
                    "gemstone_diamond_rank3",
                    3,
                    [("ATK", 250), ("MATK", 25), ("DEF", 25), ("HP", 25)],
                ),
            ],
            SlotSettings {
                duplication_count: 1,
                duplication_probability: 10,
                type_probability: "10;30;30;30".into(),
            },
        )
        .unwrap()
    }

    #[test]
    fn the_catalog_reads_a_gemstones_stat_ranges() {
        let c = contents();
        let diamond = c.gemstone(1).unwrap();
        assert_eq!(
            stat_ranges(diamond, Some("ATK(300):MATK(-10%|50):STR(9)")),
            [
                ("HP", 25, 25),
                ("ATK", 250, 550),
                ("DEF", 25, 25),
                ("MATK", 23, 75)
            ]
        );
        assert_eq!(stat_ranges(diamond, None)[1], ("ATK", 250, 250));
    }

    #[test]
    fn a_four_slot_bracelet_gets_every_type_once() {
        let c = contents();
        let mut values = [0.95, 0.05, 0.5, 0.95, 0.2, 0.05, 0.35].into_iter().cycle();
        let mut next = || values.next().unwrap();
        assert_eq!(
            c.gemstone_info("bracelet_gold", &mut next).as_deref(),
            Some("0;0;1;0;2;0;3;0")
        );
        // One slot: the first draw picks Ruby (0.5 falls in the third bucket).
        let mut one = [0.5].into_iter().cycle();
        let mut next = || one.next().unwrap();
        assert_eq!(
            c.gemstone_info("bracelet_skin", &mut next).as_deref(),
            Some("2;0")
        );
        assert_eq!(c.gemstone_info("gemstone_ruby_rank5", &mut next), None);
        assert_eq!(c.gemstone_info("unknown", &mut next), None);
    }

    #[test]
    fn the_laboratory_rule_lets_a_color_fill_every_slot() {
        let rules = SlotSettings {
            duplication_count: 4,
            duplication_probability: 100,
            type_probability: "10;30;30;30".into(),
        };
        let c = Contents::new(
            vec![("bracelet_gold".into(), BRACELET.into(), Some("4".into()))],
            vec![],
            rules,
        )
        .unwrap();
        // Every slot draws Ruby (0.5), then the repeat check (any value <= 1.0) passes.
        let mut ruby = [0.5].into_iter().cycle();
        let mut next = || ruby.next().unwrap();
        assert_eq!(
            c.gemstone_info("bracelet_gold", &mut next).as_deref(),
            Some("2;0;2;0;2;0;2;0")
        );
        let mut mixed = [0.05, 0.2, 0.95, 0.9, 0.5].into_iter().cycle();
        let mut next = || mixed.next().unwrap();
        assert_eq!(
            c.gemstone_info("bracelet_gold", &mut next).as_deref(),
            Some("0;0;1;0;3;0;3;0")
        );
    }

    #[test]
    fn more_slots_than_types_are_refused_instead_of_looping() {
        let c = Contents::new(
            vec![("bracelet_x".into(), BRACELET.into(), Some("5".into()))],
            vec![],
            SlotSettings {
                duplication_count: 1,
                duplication_probability: 10,
                type_probability: "10;30;30;30".into(),
            },
        )
        .unwrap();
        let mut next = || 0.5;
        assert_eq!(c.gemstone_info("bracelet_x", &mut next), None);
    }

    fn element(name: &str, value: &str, arg: i32, arg2: i32) -> Element {
        Element {
            name: name.into(),
            value: value.into(),
            arg,
            arg2,
        }
    }

    #[test]
    fn a_gemstone_fills_its_slot_and_binds_the_stat() {
        let c = contents();
        let attributes = [element(GEMSTONE_INFO, "0;0;1;0;2;0;3;0", 0, 0)];
        let spec = |class: &str| {
            (class == "gemstone_ruby_rank5").then(|| "ATK(30):MATK(30):DEF(30):HP(175)".to_owned())
        };
        let request = Request {
            bracelet_id: 7,
            gemstone_id: 8,
            slot: 2,
            is_changing: false,
            bracelet: Some(("bracelet_gold", &attributes)),
            gemstone: Some("gemstone_ruby_rank5"),
            gold: 5000,
        };
        // d = 1 gives z = 0: the middle of each [base, base + n].
        let mut middle = || 1.0;
        let d = combine(&c, &spec, &request, &mut middle);
        assert_eq!(d.rollback, None);
        let done = d.result.unwrap();
        assert_eq!(done.code, COMBINATION_SUCCESS);
        // ATK [5,35] → 20 (+15), MATK 20 (+15), DEF 20 (+15), HP [75,250] → 162 (+87).
        assert_eq!(done.stat, element("GS_2", "0;15;1;15;2;15;8;87", 5, 9));
        assert_eq!(done.gemstone_info, "0;0;1;0;2;5;3;0");
        assert_eq!(done.price, 5000);
        assert_eq!(
            done.new_stat,
            vec![("HP", 162), ("ATK", 20), ("DEF", 20), ("MATK", 20)]
        );
        // Not the slot's type, not enough gold, slot outside the bracelet.
        let wrong = Request { slot: 0, ..request };
        assert_eq!(
            combine(&c, &spec, &wrong, &mut middle).result,
            Err(Some(NOT_SAME_TYPE))
        );
        let poor = Request {
            gold: 4999,
            ..request
        };
        assert_eq!(
            combine(&c, &spec, &poor, &mut middle).result,
            Err(Some(REQUIRED_GOLD))
        );
        let outside = Request { slot: 4, ..request };
        assert_eq!(
            combine(&c, &spec, &outside, &mut middle).result,
            Err(Some(NOT_EXIST_TYPE))
        );
        // A bracelet without slots: the refusal the client used to see.
        let bare = Request {
            bracelet: Some(("bracelet_gold", &[])),
            ..request
        };
        assert_eq!(
            combine(&c, &spec, &bare, &mut middle).result,
            Err(Some(WRONG_GEMSTONE_INFO_ATTRIBUTE))
        );
        let no_spec = |_: &str| None;
        assert_eq!(
            combine(&c, &no_spec, &request, &mut middle).result,
            Err(Some(STAT_EXTRACTION))
        );
    }

    #[test]
    fn a_change_keeps_the_rollback_state() {
        let c = contents();
        let attributes = [
            element(GEMSTONE_INFO, "0;0;1;0;2;5;3;0", 0, 0),
            element("GS_2", "0;15;1;15;2;15;8;87", 5, 9),
        ];
        let spec = |_: &str| Some("ATK(30):MATK(30):DEF(30):HP(175)".to_owned());
        let request = Request {
            bracelet_id: 7,
            gemstone_id: 8,
            slot: 2,
            is_changing: true,
            bracelet: Some(("bracelet_gold", &attributes)),
            gemstone: Some("gemstone_ruby_rank5"),
            gold: 6000,
        };
        let mut low = || 1e-300;
        let d = combine(&c, &spec, &request, &mut low);
        let done = d.result.unwrap();
        assert_eq!(done.code, CHANGING_SUCCESS);
        assert_eq!(done.price, 6000);
        assert_eq!(
            done.previous_stat,
            Some(vec![("HP", 162), ("ATK", 20), ("DEF", 20), ("MATK", 20)])
        );
        let state = d.rollback.unwrap();
        assert_eq!(state.gemstone_info, "0;0;1;0;2;5;3;0");
        assert_eq!(state.element, attributes[1]);
        assert_eq!(
            rollback(Some(&state), 7, true),
            Ok((attributes[1].clone(), "0;0;1;0;2;5;3;0".to_owned()))
        );
        assert_eq!(
            rollback(Some(&state), 8, true),
            Err(Some(ROLLBACK_NOT_SAME_ID))
        );
        assert_eq!(rollback(None, 7, true), Err(Some(ROLLBACK_FAIL)));
        // An empty slot cannot be changed; a filled one cannot be combined again.
        let empty = [element(GEMSTONE_INFO, "0;0;1;0;2;0;3;0", 0, 0)];
        let r = Request {
            bracelet: Some(("bracelet_gold", &empty)),
            ..request
        };
        assert_eq!(
            combine(&c, &spec, &r, &mut low).result,
            Err(Some(NOT_COMBINED))
        );
        let again = Request {
            is_changing: false,
            ..request
        };
        assert_eq!(
            combine(&c, &spec, &again, &mut low).result,
            Err(Some(ALREADY_COMBINED))
        );
    }

    #[test]
    fn the_gemstone_stat_entity_adds_the_deltas() {
        let c = contents();
        assert_eq!(
            c.gemstone_stat("0;15;8;87", 9).unwrap(),
            Some(vec![("HP", 162), ("ATK", 20), ("DEF", 5), ("MATK", 5)])
        );
        assert_eq!(c.gemstone_stat("0;15", 99).unwrap(), None);
        assert_eq!(c.gemstone_stat("", 9).unwrap(), None);
        assert!(is_gemstone_stat("GS_3") && !is_gemstone_stat("GS_4"));
        assert_eq!(result_name(17), "CombiantionError_RequiredGold");
    }
}
