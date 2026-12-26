//! Combine Craft parts of a combined item (docs/future/combine-craft.md). The recovered
//! reference: ItemCombinationSession writes COMBINATION ("0;<part ID>;1;<part ID>;…", the
//! CombineCraftPartsInfo IDs in CombineCraftInfo.PartsList order) and one PS_<k> per part
//! (Value = the part's VARIABLESTAT "<Stats index>;<delta>;…", Arg = part ID, Arg2 = the
//! VARIABLESTAT Arg, an AbilityClassInfo.ID or 0). Item.MainPart is the part of the first
//! pair: its EnhanceType, QualityType and EnchantMaxLevel replace the EquipItemInfo values
//! (ItemContents.GetEnhanceInfo/GetQualityStatInfo, EnchantSession). Item.PartsStats feeds
//! the Enhance/Quality multiplications, and each PartsStat entity adds the part's stats to
//! Item.Stat. ItemRequestProperty.AddVariableStat rolls the VARIABLESTAT deltas inside the
//! VariableStatInfo ranges.
use std::collections::BTreeMap;

pub const COMBINATION: &str = "COMBINATION";
/// AttributeClass.PartsMaxCount.
pub const PARTS_MAX: usize = 5;
pub const PARTS_STAT_PREFIX: &str = "PS_";

/// ServiceCore.CharacterServiceOperations.Stats from ATK (0): StatDictExtension maps an
/// index to its name and back.
pub const STATS: [&str; 25] = [
    "ATK",
    "MATK",
    "DEF",
    "STR",
    "DEX",
    "INT",
    "WILL",
    "LUCK",
    "HP",
    "STAMINA",
    "HEAVY_LOAD",
    "LOAD_PENALTY",
    "MEDIUM_LOAD",
    "TOTAL_LOAD",
    "ATK_Speed",
    "ATK_Absolute",
    "Critical",
    "CritFactor",
    "Res_Critical",
    "Balance",
    "PVP_ATK",
    "PVP_MATK",
    "PVP_DEF",
    "TOWN_SPEED",
    "SKILL_RANK_SUM",
];

/// GetCombineCraftPartStat: the part's ItemStat keys, in the order they are set.
pub const PART_STATS: [&str; 18] = [
    "STR",
    "DEX",
    "INT",
    "LUCK",
    "WILL",
    "HP",
    "STAMINA",
    "ATK",
    "DEF",
    "MATK",
    "ATK_Speed",
    "Critical",
    "Balance",
    "Res_Critical",
    "PVP_ATK",
    "PVP_MATK",
    "PVP_DEF",
    "TOWN_SPEED",
];

/// GetPlayerStatTypeName.
pub fn stat_name(index: i32) -> Option<&'static str> {
    usize::try_from(index)
        .ok()
        .and_then(|i| STATS.get(i).copied())
}

/// GetPlayerStatTypeIndex.
pub fn stat_index(name: &str) -> Option<i32> {
    STATS
        .iter()
        .position(|s| *s == name)
        .and_then(|i| i32::try_from(i).ok())
}

/// The PS_<k> attribute name of part `k` (0..PARTS_MAX).
pub fn parts_stat_name(k: usize) -> String {
    format!("{PARTS_STAT_PREFIX}{k}")
}

/// AttributeClass.PartsStats membership.
pub fn is_parts_stat(name: &str) -> bool {
    (0..PARTS_MAX).any(|k| parts_stat_name(k) == name)
}

#[derive(Clone, Debug, PartialEq, Eq, thiserror::Error)]
pub enum CombineError {
    #[error("malformed combined item value")]
    Value,
    #[error("duplicate content row")]
    Duplicate,
}

/// One enabled CombineCraftPartsInfo row.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Part {
    pub id: i32,
    pub group: String,
    pub item_class: String,
    pub changing_material_group: i32,
    /// Values in PART_STATS order.
    pub stats: [i32; 18],
    pub enhance_type: Option<String>,
    pub quality_type: Option<String>,
    pub enchant_max_level: Option<i32>,
    pub ability_group: Option<String>,
    /// ExtractPrice (gold) and ExtractResultItem of DecomposeItemProcessor.
    pub extract_price: i32,
    pub extract_result: Option<String>,
    /// ItemClassInfo.Rarity of the part item (None without an ItemClassInfo row).
    pub rarity: Option<i32>,
}

impl Part {
    pub fn base(&self, stat: &str) -> i32 {
        PART_STATS
            .iter()
            .position(|s| *s == stat)
            .map_or(0, |i| self.stats[i])
    }
}

/// One CombineCraftInfo row. `enabled` is FeatureMatrix.IsEnable(Feature): only enabled
/// rows are in ItemContents.combineCraftInfo (the NPC combination and the Enhance fail
/// rewards); the panel also reads the groups of a disabled row (operator decision of
/// 19/12/2026 for the female raid armour).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Craft {
    pub item_class: String,
    pub price: i32,
    /// PartsList: each PartsGroupN with a non-null PartsGroupIconN, in order.
    pub groups: Vec<String>,
    pub enabled: bool,
}

/// One AbilityClassGroupInfo row.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct GroupAbility {
    pub ability_class: String,
    /// Probability (a decimal column) as text.
    pub probability: String,
}

#[derive(Clone, Debug, Default)]
pub struct Contents {
    crafts: BTreeMap<String, Craft>,
    parts: BTreeMap<i32, Part>,
    parts_by_class: BTreeMap<String, i32>,
    /// VariableStatInfo.VariableStat of the enabled rows by ItemClass.
    variable: BTreeMap<String, String>,
    /// AbilityClassGroupInfo by ID, in provider order.
    ability_groups: BTreeMap<String, Vec<GroupAbility>>,
    /// AbilityClassInfo ID by AbilityClass.
    abilities: BTreeMap<String, i32>,
    /// ChangingMaterialGroupInfo by ID (MultiDictionary: provider order).
    changing: BTreeMap<i32, Vec<(String, i32)>>,
}

impl Contents {
    /// `crafts` holds every row; a class with an enabled row keeps the enabled one
    /// (ToDictionary over the enabled rows refuses a duplicate).
    pub fn new(
        crafts: Vec<Craft>,
        parts: Vec<Part>,
        variable: Vec<(String, String)>,
        ability_groups: Vec<(String, GroupAbility)>,
        abilities: Vec<(String, i32)>,
    ) -> Result<Self, CombineError> {
        let mut out = Self::default();
        for craft in crafts {
            match out.crafts.get(&craft.item_class) {
                Some(old) if old.enabled && craft.enabled => return Err(CombineError::Duplicate),
                Some(old) if old.enabled => {}
                _ => {
                    out.crafts.insert(craft.item_class.clone(), craft);
                }
            }
        }
        for part in parts {
            if out
                .parts_by_class
                .insert(part.item_class.clone(), part.id)
                .is_some()
                || out.parts.insert(part.id, part).is_some()
            {
                return Err(CombineError::Duplicate);
            }
        }
        for (class, spec) in variable {
            if out.variable.insert(class, spec).is_some() {
                return Err(CombineError::Duplicate);
            }
        }
        for (id, row) in ability_groups {
            out.ability_groups.entry(id).or_default().push(row);
        }
        for (class, id) in abilities {
            if out.abilities.insert(class, id).is_some() {
                return Err(CombineError::Duplicate);
            }
        }
        Ok(out)
    }
    /// ChangingMaterialGroupInfo rows (ID, Material, Count).
    pub fn set_changing_materials(&mut self, rows: Vec<(i32, String, i32)>) {
        for (id, material, count) in rows {
            self.changing.entry(id).or_default().push((material, count));
        }
    }
    /// GetChangingMaterialGroupInfo(id): (Material, Count), empty when unknown.
    pub fn changing_materials(&self, id: i32) -> &[(String, i32)] {
        self.changing.get(&id).map_or(&[], Vec::as_slice)
    }
    /// The craft row of a class, enabled or not.
    pub fn craft(&self, class: &str) -> Option<&Craft> {
        self.crafts.get(class)
    }
    /// GetCombineCraftInfo: only an enabled row.
    pub fn enabled_craft(&self, class: &str) -> Option<&Craft> {
        self.crafts.get(class).filter(|c| c.enabled)
    }
    /// GetCombineCraftPartInfo(int).
    pub fn part(&self, id: i32) -> Option<&Part> {
        self.parts.get(&id)
    }
    /// GetCombineCraftPartInfo(string).
    pub fn part_of_class(&self, class: &str) -> Option<&Part> {
        self.parts_by_class
            .get(class)
            .and_then(|id| self.parts.get(id))
    }
    /// GetCombineCraftPartInfosByPartsGroup, by ID.
    pub fn parts_of_group<'a>(&'a self, group: &'a str) -> impl Iterator<Item = &'a Part> + 'a {
        self.parts.values().filter(move |p| p.group == group)
    }
    pub fn variable_stat(&self, class: &str) -> Option<&str> {
        self.variable.get(class).map(String::as_str)
    }
    pub fn ability_group(&self, id: &str) -> &[GroupAbility] {
        self.ability_groups.get(id).map_or(&[], Vec::as_slice)
    }
    /// GetAbilityClassInfo(abilityClass).ID.
    pub fn ability_id(&self, class: &str) -> Option<i32> {
        self.abilities.get(class).copied()
    }
    /// GetAbilityClassInfo(id).AbilityClass.
    pub fn ability_class(&self, id: i32) -> Option<&str> {
        self.abilities
            .iter()
            .find(|(_, v)| **v == id)
            .map(|(k, _)| k.as_str())
    }
}

/// Convert.ToInt32(string) of a token (leading/trailing white space and a sign allowed).
fn int(token: &str) -> Result<i32, CombineError> {
    token.trim().parse::<i32>().map_err(|_| CombineError::Value)
}

/// Item.MainPart from the COMBINATION value: the part of the second token (null with fewer
/// than two tokens or an unknown ID).
pub fn main_part<'a>(
    contents: &'a Contents,
    value: &str,
) -> Result<Option<&'a Part>, CombineError> {
    let tokens: Vec<&str> = value.split(';').collect();
    if tokens.len() < 2 {
        return Ok(None);
    }
    Ok(contents.part(int(tokens[1])?))
}

/// Item.PartsStats summed as Enhance/Quality.UpdatePartsStat keep it: for each PS_<k>
/// (k < PartsMaxCount) whose Arg is a known part, the part's non-zero stats plus the
/// value's deltas (pairs read while two tokens remain, unknown stat indexes skipped).
pub fn parts_stats<'a>(
    contents: &Contents,
    attribute: impl Fn(&str) -> Option<(&'a str, i32)>,
) -> Result<BTreeMap<String, i32>, CombineError> {
    let mut out: BTreeMap<String, i32> = BTreeMap::new();
    for k in 0..PARTS_MAX {
        let Some((value, arg)) = attribute(&parts_stat_name(k)) else {
            continue;
        };
        let Some(part) = contents.part(arg) else {
            continue;
        };
        for (name, base) in PART_STATS.iter().zip(part.stats) {
            if base != 0 {
                let entry = out.entry((*name).to_owned()).or_insert(0);
                *entry = entry.wrapping_add(base);
            }
        }
        let tokens: Vec<&str> = value.split(';').collect();
        if tokens.len() >= 2 {
            for pair in tokens.as_chunks::<2>().0 {
                // The delta is converted only for a known stat.
                if let Some(name) = stat_name(int(pair[0])?) {
                    let delta = int(pair[1])?;
                    let entry = out.entry(name.to_owned()).or_insert(0);
                    *entry = entry.wrapping_add(delta);
                }
            }
        }
    }
    Ok(out)
}

/// The deltas of a VARIABLESTAT/PS value as PartsStat/VariableStat.TryLoad reads them:
/// pairs only for an even, non-zero token count; a repeated stat throws (Dictionary.Add).
pub fn value_deltas(value: &str) -> Result<Vec<(&'static str, i32)>, CombineError> {
    let tokens: Vec<&str> = value.split(';').collect();
    let mut out: Vec<(&'static str, i32)> = Vec::new();
    if !tokens.len().is_multiple_of(2) {
        return Ok(out);
    }
    for pair in tokens.as_chunks::<2>().0 {
        let index = int(pair[0])?;
        let delta = int(pair[1])?;
        if let Some(name) = stat_name(index) {
            if out.iter().any(|(n, _)| *n == name) {
                return Err(CombineError::Value);
            }
            out.push((name, delta));
        }
    }
    Ok(out)
}

/// PartsStat.Stat of a PS_<k> entity: `None` when TryLoad fails (no part for the Arg) or
/// UpdateBonusStat finds no delta; otherwise the part's stat plus delta for every part
/// stat where either is non-zero, in the part stat order.
pub fn parts_stat_entity(
    contents: &Contents,
    value: &str,
    arg: i32,
) -> Result<Option<Vec<(&'static str, i32)>>, CombineError> {
    let Some(part) = contents.part(arg) else {
        return Ok(None);
    };
    variable_stat_entity(part, value)
}

/// VariableStat.Stat of a part item (GetCombineCraftPartStat of its own class): the same
/// sums as a PartsStat entity; `None` without a delta.
pub fn variable_stat_entity(
    part: &Part,
    value: &str,
) -> Result<Option<Vec<(&'static str, i32)>>, CombineError> {
    let deltas = value_deltas(value)?;
    if deltas.is_empty() {
        return Ok(None);
    }
    Ok(Some(
        PART_STATS
            .iter()
            .zip(part.stats)
            .filter_map(|(name, base)| {
                let delta = deltas
                    .iter()
                    .find(|(n, _)| n == name)
                    .map_or(0, |(_, d)| *d);
                (base != 0 || delta != 0).then(|| (*name, base.wrapping_add(delta)))
            })
            .collect(),
    ))
}

/// One VariableStatInfo range: the rolled value lies in [min, max]; the stored delta is
/// value - base (`base` = the part's own stat).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Range {
    pub stat: &'static str,
    pub index: i32,
    pub base: i32,
    pub min: i32,
    pub max: i32,
}

impl Range {
    pub fn min_delta(&self) -> i32 {
        self.min.wrapping_sub(self.base)
    }
    pub fn max_delta(&self) -> i32 {
        self.max.wrapping_sub(self.base)
    }
}

/// AddVariableStat's reading of "DEF(139):Res_Critical(1)" for a part: each entry's
/// bounds start at the part's stat; a negative number lowers the minimum, a positive one
/// raises the maximum, "%" makes it a percentage of the part's stat (integer division).
/// Stats without a Stats index are not written.
pub fn ranges(part: &Part, spec: &str) -> Result<Vec<Range>, CombineError> {
    Ok(entries(part, spec)?
        .into_iter()
        .filter_map(|(_, range)| range)
        .collect())
}

/// Every stat a part gives with the lowest and the highest value AddVariableStat can draw,
/// in PART_STATS order (both are the part's own stat without a spec entry for it).
pub fn stat_ranges(part: &Part, spec: Option<&str>) -> Vec<(&'static str, i32, i32)> {
    let ranges = spec.and_then(|s| ranges(part, s).ok()).unwrap_or_default();
    PART_STATS
        .iter()
        .zip(part.stats)
        .map(|(name, base)| {
            ranges
                .iter()
                .find(|r| r.stat == *name)
                .map_or((*name, base, base), |r| (*name, r.min, r.max))
        })
        .filter(|(_, min, max)| *min != 0 || *max != 0)
        .collect()
}

/// The highest part of each group of a combined class, in PartsList order: the greatest
/// Rarity, the lowest ID among equals (the parts of one tier differ only in their icon and
/// abilities). `None` when a group has no part.
pub fn highest_parts<'a>(contents: &'a Contents, craft: &'a Craft) -> Option<Vec<&'a Part>> {
    craft
        .groups
        .iter()
        .map(|group| {
            contents
                .parts_of_group(group)
                .max_by_key(|p| (p.rarity, std::cmp::Reverse(p.id)))
        })
        .collect()
}

/// Every entry of the spec with its bounds (name, min, max) and, when the stat has a Stats
/// index, its Range; AddVariableStat rolls every entry, writes only the indexed ones.
/// One spec entry: its (min, max) and its Range when the stat has a Stats index.
type Entry = ((i32, i32), Option<Range>);

fn entries(part: &Part, spec: &str) -> Result<Vec<Entry>, CombineError> {
    let mut out = Vec::new();
    for entry in spec.split(':') {
        if entry.is_empty() {
            continue;
        }
        let open = entry.find('(').ok_or(CombineError::Value)?;
        let name = &entry[..open];
        let base = part.base(name);
        let (mut min, mut max) = (base, base);
        for token in entry[open..].split(['(', '|', ')']) {
            if token.is_empty() {
                continue;
            }
            let percent = token.contains('%');
            let n = int(&token.replace('%', ""))?;
            let bound = if percent {
                base.checked_mul(n)
                    .map(|v| v / 100)
                    .and_then(|v| base.checked_add(v))
            } else {
                base.checked_add(n)
            }
            .ok_or(CombineError::Value)?;
            if n < 0 {
                min = bound;
            } else {
                max = bound;
            }
        }
        let range = match stat_index(name) {
            Some(index) => Some(Range {
                stat: STATS[usize::try_from(index).map_err(|_| CombineError::Value)?],
                index,
                base,
                min,
                max,
            }),
            None => None,
        };
        out.push(((min, max), range));
    }
    Ok(out)
}

/// AddVariableStat's draw inside [min, max]: a normal around the middle with a sixth of the
/// width as deviation (Box-Muller with two NextDouble), (int) truncated and clamped. A
/// non-finite value casts to int.MinValue in the CLR, so it clamps to the minimum.
pub fn draw(min: i32, max: i32, d: f64, e: f64) -> i32 {
    let middle = f64::from((min.wrapping_add(max)) as f32 / 2.0);
    let deviation = f64::from((max.wrapping_sub(min)) as f32 / 2.0 / 3.0);
    let z = (-2.0 * d.ln()).sqrt() * (std::f64::consts::PI * 2.0 * e).sin();
    let value = middle + deviation * z;
    let rolled = if value.is_finite()
        && value > f64::from(i32::MIN) - 1.0
        && value < f64::from(i32::MAX) + 1.0
    {
        value.trunc() as i32
    } else {
        i32::MIN
    };
    if rolled > max {
        max
    } else if rolled < min {
        min
    } else {
        rolled
    }
}

/// ItemRequestProperty.AddVariableStat for a part item without VARIABLESTAT: the deltas
/// drawn for each indexed entry and the ability drawn by Probability from the part's
/// AbilityClassGroup (0 when the drawn class has no AbilityClassInfo). `None` when nothing
/// is written (no spec, no indexed entry, or an unknown ability group, whose Sum throws
/// inside the source's try). `next` is the entry Random, `ability` the group Random.
pub fn roll(
    contents: &Contents,
    part: &Part,
    spec: &str,
    next: &mut dyn FnMut() -> f64,
    ability: &mut dyn FnMut() -> f64,
) -> Result<Option<(String, i32)>, CombineError> {
    if spec.is_empty() {
        return Ok(None);
    }
    let mut text = Vec::new();
    for ((min, max), range) in entries(part, spec)? {
        let (d, e) = (next(), next());
        let value = draw(min, max, d, e);
        if let Some(range) = range {
            text.push(format!(
                "{};{}",
                range.index,
                value.wrapping_sub(range.base)
            ));
        }
    }
    if text.is_empty() {
        return Ok(None);
    }
    let mut id = 0;
    if let Some(group) = part.ability_group.as_deref().filter(|g| !g.is_empty()) {
        let rows = contents.ability_group(group);
        if rows.is_empty() && !contents.ability_groups.contains_key(group) {
            return Ok(None);
        }
        let probability = |r: &GroupAbility| r.probability.trim().parse::<f64>().unwrap_or(0.0);
        let total: f64 = rows.iter().map(probability).sum();
        let mut left = ability() * total;
        for row in rows {
            left -= probability(row);
            if left <= 0.0 {
                id = contents.ability_id(&row.ability_class).unwrap_or(0);
                break;
            }
        }
    }
    Ok(Some((text.join(";"), id)))
}

/// The VARIABLESTAT text AddVariableStat writes for these deltas (ranges order).
pub fn variable_value(ranges: &[Range], deltas: &[i32]) -> String {
    ranges
        .iter()
        .zip(deltas)
        .map(|(r, d)| format!("{};{}", r.index, d))
        .collect::<Vec<_>>()
        .join(";")
}

/// The abilities AddVariableStat can roll for a part: its group's rows with a known
/// AbilityClassInfo and a positive probability, as (ID, class).
pub fn abilities<'a>(contents: &'a Contents, part: &Part) -> Vec<(i32, &'a str)> {
    let Some(group) = part.ability_group.as_deref().filter(|g| !g.is_empty()) else {
        return Vec::new();
    };
    contents
        .ability_group(group)
        .iter()
        .filter(|r| r.probability.trim().parse::<f64>().is_ok_and(|p| p > 0.0))
        .filter_map(|r| {
            contents
                .ability_id(&r.ability_class)
                .map(|id| (id, r.ability_class.as_str()))
        })
        .collect()
}

/// The panel's choice for one part slot: the part ID, one delta per VariableStatInfo
/// range (in range order) and the ability (0 without one).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Choice {
    pub part: i32,
    pub deltas: Vec<i32>,
    pub ability: i32,
}

#[derive(Clone, Copy, Debug, PartialEq, Eq, thiserror::Error)]
pub enum Refusal {
    #[error("the item is not a combined craft item")]
    NoCraft,
    #[error("the part count differs from the item's groups")]
    PartCount,
    #[error("unknown part")]
    UnknownPart,
    #[error("part of another group")]
    WrongGroup,
    #[error("the same part twice")]
    SamePart,
    #[error("the part has no VariableStatInfo")]
    NoVariableStat,
    #[error("bonus outside the part's range")]
    Bonus,
    #[error("ability not in the part's group")]
    Ability,
}

impl Refusal {
    pub fn name(self) -> &'static str {
        match self {
            Self::NoCraft => "no-combine-craft",
            Self::PartCount => "part-count",
            Self::UnknownPart => "unknown-part",
            Self::WrongGroup => "part-group",
            Self::SamePart => "same-part",
            Self::NoVariableStat => "no-variable-stat",
            Self::Bonus => "part-bonus",
            Self::Ability => "part-ability",
        }
    }
}

/// The attributes ItemCombinationSession would write for these parts, judged by the
/// session's rules (one part per group in order, no part twice, a VARIABLESTAT on every
/// part) and by AddVariableStat's ranges and abilities. Returns (name, value, arg, arg2).
pub fn attributes(
    contents: &Contents,
    craft: &Craft,
    choices: &[Choice],
) -> Result<Vec<(String, String, i32, i32)>, Refusal> {
    if choices.len() != craft.groups.len() || choices.len() > PARTS_MAX {
        return Err(Refusal::PartCount);
    }
    let mut combination = Vec::new();
    let mut stats = Vec::new();
    for (k, (choice, group)) in choices.iter().zip(&craft.groups).enumerate() {
        let part = contents.part(choice.part).ok_or(Refusal::UnknownPart)?;
        if &part.group != group {
            return Err(Refusal::WrongGroup);
        }
        if choices[..k].iter().any(|c| c.part == choice.part) {
            return Err(Refusal::SamePart);
        }
        let spec = contents
            .variable_stat(&part.item_class)
            .filter(|s| !s.is_empty())
            .ok_or(Refusal::NoVariableStat)?;
        let ranges = ranges(part, spec).map_err(|_| Refusal::NoVariableStat)?;
        if ranges.is_empty() {
            return Err(Refusal::NoVariableStat);
        }
        if choice.deltas.len() != ranges.len()
            || ranges
                .iter()
                .zip(&choice.deltas)
                .any(|(r, d)| !(r.min_delta()..=r.max_delta()).contains(d))
        {
            return Err(Refusal::Bonus);
        }
        let rollable = abilities(contents, part);
        let ability_ok = if rollable.is_empty() {
            choice.ability == 0
        } else {
            rollable.iter().any(|(id, _)| *id == choice.ability)
        };
        if !ability_ok {
            return Err(Refusal::Ability);
        }
        combination.push(format!("{k};{}", part.id));
        stats.push((
            parts_stat_name(k),
            variable_value(&ranges, &choice.deltas),
            part.id,
            choice.ability,
        ));
    }
    let mut out = vec![(COMBINATION.to_owned(), combination.join(";"), 0, 0)];
    out.extend(stats);
    Ok(out)
}

/// The choices stored on an item (COMBINATION order), for the panel's current values.
pub fn stored_choices<'a>(
    contents: &Contents,
    combination: &str,
    attribute: impl Fn(&str) -> Option<(&'a str, i32, i32)>,
) -> Option<Vec<Choice>> {
    let tokens: Vec<&str> = combination.split(';').collect();
    let mut out = Vec::new();
    for (k, pair) in tokens.as_chunks::<2>().0.iter().enumerate() {
        let part = contents.part(int(pair[1]).ok()?)?;
        let (value, _, ability) = attribute(&parts_stat_name(k))?;
        let spec = contents.variable_stat(&part.item_class)?;
        let ranges = ranges(part, spec).ok()?;
        let deltas = value_deltas(value).ok()?;
        out.push(Choice {
            part: part.id,
            deltas: ranges
                .iter()
                .map(|r| {
                    deltas
                        .iter()
                        .find(|(n, _)| *n == r.stat)
                        .map_or(0, |(_, d)| *d)
                })
                .collect(),
            ability,
        });
    }
    Some(out)
}

/// ItemCombinationResultCode names in enum order (the ResultMessage text).
pub const RESULT_NAMES: [&str; 23] = [
    "CombinationSuccess",
    "ChangingSuccess",
    "CombinationError_HasNotCombinedItem",
    "CombinationError_NoCombinedItem",
    "CombinationError_HasNotPartItem",
    "CombinationError_NoPartItem",
    "CombinationError_SamePartItem",
    "CombinationError_NotSamePartsCount",
    "CombinationError_NotSameGroup",
    "CombinationError_HasNotAttribute",
    "CombinationError_HasNotGold",
    "CombinationError_HasNotMaterials",
    "CombinationError_CreateItemFail",
    "CombinationError_DestroyFail",
    "CombinationError_SaveFail",
    "CombinationError_WrongIndex",
    "CombinationError_EnhanceLevelConstraint",
    "CombinationError_NoEnhance",
    "CombinationError_QualityLevelConstraint",
    "CombinationError_NoQuality",
    "CombinationError_EnchantLevelConstraint",
    "CombinationError_NoEnchant",
    "CombinationError_System",
];
pub const COMBINATION_SUCCESS: i32 = 0;
pub const NO_COMBINED_ITEM: i32 = 3;
pub const HAS_NOT_PART_ITEM: i32 = 4;
pub const NO_PART_ITEM: i32 = 5;
pub const SAME_PART_ITEM: i32 = 6;
pub const NOT_SAME_PARTS_COUNT: i32 = 7;
pub const NOT_SAME_GROUP: i32 = 8;
pub const HAS_NOT_ATTRIBUTE: i32 = 9;
pub const HAS_NOT_GOLD: i32 = 10;
pub const CREATE_ITEM_FAIL: i32 = 12;
pub const DESTROY_FAIL: i32 = 13;

/// The name a result code is sent with.
pub fn result_name(code: i32) -> &'static str {
    usize::try_from(code)
        .ok()
        .and_then(|i| RESULT_NAMES.get(i).copied())
        .unwrap_or("CombinationError_System")
}

/// One requested part item as the session reads it: its class and its VARIABLESTAT
/// (Value, Arg) when present; `None` for an ID the owner does not hold.
#[derive(Clone, Copy, Debug)]
pub struct HeldPart<'a> {
    pub class: &'a str,
    pub variable_stat: Option<(&'a str, i32)>,
}

/// What a successful combination does: take `price` gold and the part items, give the
/// combined class with these attributes (COMBINATION, then PS_<k>).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Combination {
    pub item_class: String,
    pub price: i32,
    pub attributes: Vec<(String, String, i32, i32)>,
}

/// ItemCombinationSession.Process up to the item changes (IsManufacture false), in the
/// source's order: an enabled CombineCraftInfo, each ID held and a part, no part twice,
/// the craft's part count and group order, the gold, then a VARIABLESTAT on every part.
/// The error is the ItemCombinationResultCode the session sends.
pub fn combine(
    contents: &Contents,
    combined_class: &str,
    parts: &[Option<HeldPart<'_>>],
    gold: i64,
) -> Result<Combination, i32> {
    let craft = contents
        .enabled_craft(combined_class)
        .ok_or(NO_COMBINED_ITEM)?;
    let mut infos: Vec<&Part> = Vec::new();
    for held in parts {
        let held = held.ok_or(HAS_NOT_PART_ITEM)?;
        let info = contents.part_of_class(held.class).ok_or(NO_PART_ITEM)?;
        if infos.iter().any(|p| p.id == info.id) {
            return Err(SAME_PART_ITEM);
        }
        infos.push(info);
    }
    if craft.groups.len() != infos.len() {
        return Err(NOT_SAME_PARTS_COUNT);
    }
    if craft.groups.iter().zip(&infos).any(|(g, p)| *g != p.group) {
        return Err(NOT_SAME_GROUP);
    }
    if gold < i64::from(craft.price) {
        return Err(HAS_NOT_GOLD);
    }
    let combination = infos
        .iter()
        .enumerate()
        .map(|(k, p)| format!("{k};{}", p.id))
        .collect::<Vec<_>>()
        .join(";");
    let mut attributes = vec![(COMBINATION.to_owned(), combination, 0, 0)];
    for (k, (held, info)) in parts.iter().zip(&infos).enumerate() {
        let (value, arg) = held
            .and_then(|h| h.variable_stat)
            .ok_or(HAS_NOT_ATTRIBUTE)?;
        attributes.push((parts_stat_name(k), value.to_owned(), info.id, arg));
    }
    Ok(Combination {
        item_class: craft.item_class.clone(),
        price: craft.price,
        attributes,
    })
}

pub const CHANGING_SUCCESS: i32 = 1;
pub const HAS_NOT_COMBINED_ITEM: i32 = 2;
pub const HAS_NOT_MATERIALS: i32 = 11;
pub const WRONG_INDEX: i32 = 15;
pub const ENHANCE_LEVEL_CONSTRAINT: i32 = 16;
pub const NO_ENHANCE: i32 = 17;
pub const QUALITY_LEVEL_CONSTRAINT: i32 = 18;
pub const NO_QUALITY: i32 = 19;
pub const ENCHANT_LEVEL_CONSTRAINT: i32 = 20;
pub const NO_ENCHANT: i32 = 21;
/// An exception inside the session's try: no message is sent.
pub const SYSTEM: i32 = 22;

/// What PartChangingSession reads besides the content.
pub struct ChangeRequest<'a> {
    /// The combined item's class and attributes (`None`: not held).
    pub combined: Option<(&'a str, &'a [super::item_attribute::Attribute])>,
    pub target_index: i32,
    /// The new part item's class and VARIABLESTAT (`None`: not held).
    pub part: Option<(&'a str, Option<(&'a str, i32)>)>,
}

/// The limits of the new main part the session checks (GetQualityMaxLevel,
/// GetEnchantInfo(...).EnchantLevel, GetEnhanceMaxLevel).
pub trait ChangeLimits {
    fn quality_max_level(&self, kind: Option<&str>) -> i32;
    fn enchant_level(&self, class: &str) -> Option<i32>;
    fn enhance_max_level(&self, kind: Option<&str>) -> i32;
}

/// A successful part change: the materials to take, the attributes to set (PS_<k>,
/// COMBINATION) and whether ENHANCE goes back to 0 (a rarer new main part).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct PartChange {
    pub materials: Vec<(String, i32)>,
    pub parts_stat: (String, String, i32, i32),
    pub combination: String,
    pub reset_enhance: bool,
}

/// PartChangingSession.Process up to the item changes, in the source's order. `held` is
/// Owner.GetItems(material).ItemCount(). The error is the ItemCombinationResultCode the
/// session sends (SYSTEM: an exception, nothing sent).
pub fn change_part(
    contents: &Contents,
    limits: &dyn ChangeLimits,
    request: &ChangeRequest<'_>,
    held: &dyn Fn(&str) -> i64,
) -> Result<PartChange, i32> {
    let attribute = |list: &[super::item_attribute::Attribute], name: &str| {
        list.iter().find(|a| a.name == name).cloned()
    };
    let (class, attributes) = request.combined.ok_or(HAS_NOT_COMBINED_ITEM)?;
    let craft = contents.enabled_craft(class).ok_or(NO_COMBINED_ITEM)?;
    let (part_class, variable) = request.part.ok_or(HAS_NOT_PART_ITEM)?;
    let new = contents.part_of_class(part_class).ok_or(NO_PART_ITEM)?;
    let index = usize::try_from(request.target_index).map_err(|_| SYSTEM)?;
    if craft.groups.len() < index.wrapping_add(1) {
        return Err(WRONG_INDEX);
    }
    if craft.groups[index] != new.group {
        return Err(NOT_SAME_GROUP);
    }
    let combination = attribute(attributes, COMBINATION).ok_or(HAS_NOT_ATTRIBUTE)?;
    let stat = attribute(attributes, &parts_stat_name(index)).ok_or(HAS_NOT_ATTRIBUTE)?;
    let old = contents.part(stat.arg).ok_or(NO_PART_ITEM)?;
    // GetItemClassInfo(old part class) is null without a row.
    let old_rarity = old.rarity.ok_or(NO_PART_ITEM)?;
    let mut reset_enhance = false;
    if index == 0 {
        if let Some(quality) = attribute(attributes, "QUALITY") {
            let max = limits.quality_max_level(new.quality_type.as_deref());
            if max == -1 {
                return Err(NO_QUALITY);
            }
            if quality.arg > max {
                return Err(QUALITY_LEVEL_CONSTRAINT);
            }
        }
        for slot in ["PREFIX", "SUFFIX"] {
            if let Some(enchant) = attribute(attributes, slot) {
                let level = limits.enchant_level(&enchant.value).ok_or(NO_ENCHANT)?;
                // EnchantLevel > int? is false for a null EnchantMaxLevel.
                if new.enchant_max_level.is_some_and(|max| level > max) {
                    return Err(ENCHANT_LEVEL_CONSTRAINT);
                }
            }
        }
        if let Some(enhance) = attribute(attributes, "ENHANCE") {
            let max = limits.enhance_max_level(new.enhance_type.as_deref());
            if max == -1 {
                return Err(NO_ENHANCE);
            }
            let level: i32 = enhance.value.trim().parse().map_err(|_| SYSTEM)?;
            if level > max {
                return Err(ENHANCE_LEVEL_CONSTRAINT);
            }
            reset_enhance = new.rarity.unwrap_or(0) > old_rarity;
        }
    }
    let mut materials = Vec::new();
    for (material, count) in contents.changing_materials(new.changing_material_group) {
        if held(material) < i64::from(*count) {
            return Err(HAS_NOT_MATERIALS);
        }
        materials.push((material.clone(), *count));
    }
    let (value, arg) = variable.ok_or(HAS_NOT_ATTRIBUTE)?;
    let tokens: Vec<&str> = combination.value.split(';').collect();
    let mut rebuilt = Vec::new();
    if tokens.len() >= 2 {
        for (k, pair) in tokens.as_chunks::<2>().0.iter().enumerate() {
            let id = if k == index {
                new.id.to_string()
            } else {
                pair[1].to_owned()
            };
            rebuilt.push(format!("{};{id}", pair[0]));
        }
    }
    Ok(PartChange {
        materials,
        parts_stat: (parts_stat_name(index), value.to_owned(), new.id, arg),
        combination: rebuilt.join(";"),
        reset_enhance,
    })
}

/// Gear.ToAbilityInfo: for each equipped item whose class has an enabled CombineCraftInfo,
/// the non-zero Arg2 of PS_0..PS_<PartCount-1> (an AbilityClassInfo.ID), without repeats,
/// in equipment order. `attribute(item, name)` is the item's (Value, Arg, Arg2).
pub fn ability_list<'a, I>(contents: &Contents, items: I) -> Vec<i32>
where
    I: IntoIterator<Item = (&'a str, &'a [super::item_attribute::Attribute])>,
{
    let mut out: Vec<i32> = Vec::new();
    for (class, attributes) in items {
        let Some(craft) = contents.enabled_craft(class) else {
            continue;
        };
        for k in 0..craft.groups.len() {
            let name = parts_stat_name(k);
            if let Some(a) = attributes.iter().find(|a| a.name == name)
                && a.arg2 != 0
                && !out.contains(&a.arg2)
            {
                out.push(a.arg2);
            }
        }
    }
    out
}

/// DecomposeItemProcessor for a part item: (ExtractPrice, ExtractResultItem); `None` when
/// the class is not a part (the Manufacture decompose, not this processor's part branch).
pub fn extraction<'a>(contents: &'a Contents, class: &str) -> Option<(i32, Option<&'a str>)> {
    contents
        .part_of_class(class)
        .map(|p| (p.extract_price, p.extract_result.as_deref()))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn part(id: i32, group: &str, class: &str, def: i32, enhance: &str, enchant: i32) -> Part {
        let mut stats = [0; 18];
        stats[8] = def;
        Part {
            id,
            group: group.into(),
            item_class: class.into(),
            changing_material_group: 3,
            stats,
            enhance_type: Some(enhance.into()),
            quality_type: Some("ARMOR_LVL_8_5".into()),
            enchant_max_level: Some(enchant),
            ability_group: None,
            extract_price: 2000,
            extract_result: Some("combine_material_sign_lv1".into()),
            rarity: Some(5),
        }
    }

    fn contents() -> Contents {
        let mut upper = part(
            11,
            "apart1_upper",
            "upper_5_1",
            793,
            "PLATE_ARMOR_LVL5_15",
            9,
        );
        upper.ability_group = Some("2".into());
        let mut accessory = part(19, "apart2", "apart2_5_1", 0, "", 0);
        accessory.enhance_type = None;
        accessory.enchant_max_level = None;
        accessory.stats[0] = 144; // STR
        accessory.stats[2] = 194; // INT
        Contents::new(
            vec![Craft {
                item_class: "upper_regina_female".into(),
                price: 350_000,
                groups: vec!["apart1_upper".into(), "apart2".into()],
                enabled: false,
            }],
            vec![
                upper,
                accessory,
                part(
                    45,
                    "apart1_upper",
                    "upper_4_1",
                    699,
                    "PLATE_ARMOR_LVL5_6",
                    6,
                ),
            ],
            vec![
                ("upper_5_1".into(), "DEF(139):Res_Critical(1)".into()),
                ("upper_4_1".into(), "DEF(84)".into()),
                (
                    "apart2_5_1".into(),
                    "Res_Critical(3):STR(36):DEX(18):INT(49):WILL(16)".into(),
                ),
            ],
            vec![
                (
                    "2".into(),
                    GroupAbility {
                        ability_class: "ability_def_shield_lv1".into(),
                        probability: "25".into(),
                    },
                ),
                (
                    "2".into(),
                    GroupAbility {
                        ability_class: "ability_def_avoid_lv3".into(),
                        probability: "0".into(),
                    },
                ),
            ],
            vec![
                ("ability_def_shield_lv1".into(), 2_000_101),
                ("ability_def_avoid_lv3".into(), 2_000_303),
            ],
        )
        .unwrap()
    }

    #[test]
    fn the_catalog_reads_the_highest_part_of_each_group_with_its_ranges() {
        let c = contents();
        let craft = c.craft("upper_regina_female").unwrap();
        let parts = highest_parts(&c, craft).unwrap();
        assert_eq!(parts.iter().map(|p| p.id).collect::<Vec<_>>(), [11, 19]);
        // Rarity decides, not the ID.
        let mut lower = part(11, "g", "a", 1, "", 0);
        lower.rarity = Some(4);
        let c2 = Contents::new(
            vec![],
            vec![
                lower,
                part(12, "g", "b", 2, "", 0),
                part(13, "g", "c", 2, "", 0),
            ],
            vec![],
            vec![],
            vec![],
        )
        .unwrap();
        let mut craft = craft.clone();
        craft.groups = vec!["g".into()];
        assert_eq!(highest_parts(&c2, &craft).unwrap()[0].id, 12);
        craft.groups.push("unknown".into());
        assert_eq!(highest_parts(&c2, &craft), None);
        // Res_Critical is drawn from 0; a part without a spec keeps its own stat.
        assert_eq!(
            stat_ranges(parts[0], c.variable_stat("upper_5_1")),
            [("DEF", 793, 932), ("Res_Critical", 0, 1)]
        );
        assert_eq!(stat_ranges(parts[0], None), [("DEF", 793, 793)]);
    }

    #[test]
    fn ranges_start_at_the_parts_stat() {
        let c = contents();
        let r = ranges(c.part(11).unwrap(), "DEF(139):Res_Critical(1)").unwrap();
        assert_eq!(
            r.iter()
                .map(|r| (r.stat, r.index, r.min_delta(), r.max_delta()))
                .collect::<Vec<_>>(),
            [("DEF", 2, 0, 139), ("Res_Critical", 18, 0, 1)]
        );
        let p = ranges(c.part(11).unwrap(), "DEF(-10%|10%):Unknown(5)").unwrap();
        assert_eq!((p[0].min, p[0].max), (793 - 79, 793 + 79));
        assert_eq!(p.len(), 1);
    }

    #[test]
    fn the_panel_writes_what_the_combination_session_writes() {
        let c = contents();
        let craft = c.craft("upper_regina_female").unwrap();
        assert!(!craft.enabled && c.enabled_craft("upper_regina_female").is_none());
        let choices = [
            Choice {
                part: 11,
                deltas: vec![139, 1],
                ability: 2_000_101,
            },
            Choice {
                part: 19,
                deltas: vec![3, 36, 18, 49, 16],
                ability: 0,
            },
        ];
        assert_eq!(
            attributes(&c, craft, &choices).unwrap(),
            [
                (COMBINATION.into(), "0;11;1;19".into(), 0, 0),
                ("PS_0".into(), "2;139;18;1".into(), 11, 2_000_101),
                ("PS_1".into(), "18;3;3;36;4;18;5;49;6;16".into(), 19, 0),
            ]
        );
        let refused = |choices: &[Choice]| attributes(&c, craft, choices).unwrap_err();
        assert_eq!(refused(&choices[..1]), Refusal::PartCount);
        let mut wrong = choices.clone();
        wrong[0].deltas[0] = 140;
        assert_eq!(refused(&wrong), Refusal::Bonus);
        let mut wrong = choices.clone();
        wrong[0].ability = 2_000_303; // probability 0: never rolled
        assert_eq!(refused(&wrong), Refusal::Ability);
        let mut wrong = choices.clone();
        wrong[1].ability = 2_000_101;
        assert_eq!(refused(&wrong), Refusal::Ability);
        let mut wrong = choices.clone();
        wrong.swap(0, 1);
        assert_eq!(refused(&wrong), Refusal::WrongGroup);
    }

    #[test]
    fn the_roll_stays_in_the_ranges_and_draws_an_ability() {
        let c = contents();
        let part = c.part(11).unwrap();
        // d = 1 gives z = 0: the middle of [793, 932] and of [0, 1].
        let mut middle = || 1.0;
        let mut first = || 0.0;
        assert_eq!(
            roll(
                &c,
                part,
                "DEF(139):Res_Critical(1)",
                &mut middle,
                &mut first
            )
            .unwrap(),
            Some(("2;69;18;0".to_owned(), 2_000_101))
        );
        // Tiny d: far tails clamp to the bounds; the unknown stat still draws.
        let mut values = [1e-300, 0.25, 1e-300, 0.75, 1.0, 0.0].into_iter();
        let mut next = || values.next().unwrap();
        let mut last = || 0.99;
        assert_eq!(
            roll(
                &c,
                part,
                "DEF(139):Unknown(3):Res_Critical(1)",
                &mut next,
                &mut last
            )
            .unwrap(),
            Some(("2;139;18;0".to_owned(), 2_000_101))
        );
        assert_eq!(draw(5, 10, 0.0, 0.25), 5);
        assert_eq!(roll(&c, part, "", &mut middle, &mut first).unwrap(), None);
        assert_eq!(c.ability_class(2_000_101), Some("ability_def_shield_lv1"));
    }

    #[test]
    fn the_npc_combination_follows_the_session_order() {
        let mut crafts = vec![Craft {
            item_class: "upper_regina_male".into(),
            price: 350_000,
            groups: vec!["apart1_upper".into(), "apart2".into()],
            enabled: true,
        }];
        crafts.push(Craft {
            item_class: "upper_regina_female".into(),
            price: 350_000,
            groups: vec!["apart1_upper".into(), "apart2".into()],
            enabled: false,
        });
        let base = contents();
        let parts: Vec<Part> = [11, 19, 45]
            .iter()
            .map(|id| base.part(*id).unwrap().clone())
            .collect();
        let c = Contents::new(crafts, parts, vec![], vec![], vec![]).unwrap();
        let part = |class, v: Option<(&'static str, i32)>| {
            Some(HeldPart {
                class,
                variable_stat: v,
            })
        };
        let good = [
            part("upper_5_1", Some(("2;139;18;1", 2_000_101))),
            part("apart2_5_1", Some(("3;36", 0))),
        ];
        let made = combine(&c, "upper_regina_male", &good, 350_000).unwrap();
        assert_eq!(made.price, 350_000);
        assert_eq!(
            made.attributes,
            [
                (COMBINATION.into(), "0;11;1;19".into(), 0, 0),
                ("PS_0".into(), "2;139;18;1".into(), 11, 2_000_101),
                ("PS_1".into(), "3;36".into(), 19, 0),
            ]
        );
        assert_eq!(
            combine(&c, "upper_regina_female", &good, 350_000),
            Err(NO_COMBINED_ITEM)
        );
        assert_eq!(
            combine(&c, "upper_regina_male", &[None, good[1]], 350_000),
            Err(HAS_NOT_PART_ITEM)
        );
        assert_eq!(
            combine(
                &c,
                "upper_regina_male",
                &[part("stone", None), good[1]],
                350_000
            ),
            Err(NO_PART_ITEM)
        );
        assert_eq!(
            combine(&c, "upper_regina_male", &[good[0], good[0]], 350_000),
            Err(SAME_PART_ITEM)
        );
        assert_eq!(
            combine(&c, "upper_regina_male", &good[..1], 350_000),
            Err(NOT_SAME_PARTS_COUNT)
        );
        assert_eq!(
            combine(&c, "upper_regina_male", &[good[1], good[0]], 350_000),
            Err(NOT_SAME_GROUP)
        );
        assert_eq!(
            combine(&c, "upper_regina_male", &good, 349_999),
            Err(HAS_NOT_GOLD)
        );
        assert_eq!(
            combine(
                &c,
                "upper_regina_male",
                &[good[0], part("apart2_5_1", None)],
                350_000
            ),
            Err(HAS_NOT_ATTRIBUTE)
        );
        assert_eq!(result_name(HAS_NOT_GOLD), "CombinationError_HasNotGold");
        assert_eq!(result_name(99), "CombinationError_System");
    }

    struct Limits;
    impl ChangeLimits for Limits {
        fn quality_max_level(&self, kind: Option<&str>) -> i32 {
            if kind.is_some() { 5 } else { -1 }
        }
        fn enchant_level(&self, class: &str) -> Option<i32> {
            match class {
                "rank7" => Some(7),
                "rank9" => Some(9),
                _ => None,
            }
        }
        fn enhance_max_level(&self, kind: Option<&str>) -> i32 {
            match kind {
                Some("PLATE_ARMOR_LVL5_15") => 15,
                Some("PLATE_ARMOR_LVL5_6") => 6,
                _ => -1,
            }
        }
    }

    #[test]
    fn a_part_change_follows_the_session_order() {
        let base = contents();
        let mut tier4 = base.part(45).unwrap().clone();
        tier4.rarity = Some(4);
        tier4.changing_material_group = 2;
        let parts = vec![
            base.part(11).unwrap().clone(),
            base.part(19).unwrap().clone(),
            tier4,
        ];
        let mut c = Contents::new(
            vec![Craft {
                item_class: "upper_regina_male".into(),
                price: 1,
                groups: vec!["apart1_upper".into(), "apart2".into()],
                enabled: true,
            }],
            parts,
            vec![],
            vec![],
            vec![],
        )
        .unwrap();
        c.set_changing_materials(vec![
            (2, "gold".into(), 160_000),
            (2, "cloth_lvl5".into(), 10),
        ]);
        let attr = |n: &str, v: &str, arg: i32| super::super::item_attribute::Attribute {
            name: n.into(),
            value: v.into(),
            arg,
            arg2: 0,
        };
        // A tier 5 main part (id 11) at +10 with a rank 9 prefix.
        let item = vec![
            attr(COMBINATION, "0;11;1;19", 0),
            attr("PS_0", "2;139", 11),
            attr("PS_1", "3;36", 19),
            attr("ENHANCE", "5", 0),
        ];
        let plenty = |_: &str| 1_000_000_i64;
        let change = |item: &[super::super::item_attribute::Attribute],
                      index,
                      held: &dyn Fn(&str) -> i64| {
            change_part(
                &c,
                &Limits,
                &ChangeRequest {
                    combined: Some(("upper_regina_male", item)),
                    target_index: index,
                    part: Some(("upper_4_1", Some(("2;84", 0)))),
                },
                held,
            )
        };
        let done = change(&item, 0, &plenty).unwrap();
        assert_eq!(
            done,
            PartChange {
                materials: vec![("gold".into(), 160_000), ("cloth_lvl5".into(), 10)],
                parts_stat: ("PS_0".into(), "2;84".into(), 45, 0),
                combination: "0;45;1;19".into(),
                reset_enhance: false,
            }
        );
        assert_eq!(change(&item, 1, &plenty), Err(NOT_SAME_GROUP));
        assert_eq!(change(&item, 2, &plenty), Err(WRONG_INDEX));
        assert_eq!(change(&item, -1, &plenty), Err(SYSTEM));
        assert_eq!(change(&item, 0, &|_| 0), Err(HAS_NOT_MATERIALS));
        let mut high = item.clone();
        high[3] = attr("ENHANCE", "10", 0);
        assert_eq!(change(&high, 0, &plenty), Err(ENHANCE_LEVEL_CONSTRAINT));
        let mut enchanted = item.clone();
        enchanted.push(attr("PREFIX", "rank9", 0));
        assert_eq!(
            change(&enchanted, 0, &plenty),
            Err(ENCHANT_LEVEL_CONSTRAINT)
        );
        enchanted[4] = attr("PREFIX", "unknown", 0);
        assert_eq!(change(&enchanted, 0, &plenty), Err(NO_ENCHANT));
        assert_eq!(change(&item[1..], 0, &plenty), Err(HAS_NOT_ATTRIBUTE));
        assert_eq!(
            extraction(&c, "upper_5_1"),
            Some((2000, Some("combine_material_sign_lv1")))
        );
        assert_eq!(extraction(&c, "stone"), None);
    }

    #[test]
    fn the_ability_list_reads_the_enabled_crafts_parts() {
        let base = contents();
        let parts: Vec<Part> = [11, 19]
            .iter()
            .map(|id| base.part(*id).unwrap().clone())
            .collect();
        let craft = |class: &str, enabled| Craft {
            item_class: class.into(),
            price: 1,
            groups: vec!["apart1_upper".into(), "apart2".into()],
            enabled,
        };
        let c = Contents::new(
            vec![craft("upper_male", true), craft("upper_female", false)],
            parts,
            vec![],
            vec![],
            vec![],
        )
        .unwrap();
        let attr = |n: &str, arg2: i32| super::super::item_attribute::Attribute {
            name: n.into(),
            value: "2;1".into(),
            arg: 11,
            arg2,
        };
        let male = vec![attr("PS_0", 900), attr("PS_1", 0), attr("PS_4", 950)];
        let other = vec![attr("PS_0", 900), attr("PS_1", 901)];
        assert_eq!(
            ability_list(
                &c,
                [
                    ("upper_male", male.as_slice()),
                    ("upper_female", other.as_slice()),
                    ("upper_male", other.as_slice()),
                ]
            ),
            [900, 901]
        );
    }

    #[test]
    fn parts_feed_the_item_like_the_reference() {
        let c = contents();
        assert_eq!(main_part(&c, "0;45;1;19").unwrap().unwrap().id, 45);
        assert_eq!(main_part(&c, "0").unwrap(), None);
        assert!(main_part(&c, "0;x").is_err());
        let attrs = [("PS_0", ("2;139;18;1", 11)), ("PS_1", ("3;36", 19))];
        let get = |n: &str| attrs.iter().find(|(k, _)| *k == n).map(|(_, v)| *v);
        let sums = parts_stats(&c, get).unwrap();
        assert_eq!(sums.get("DEF"), Some(&(793 + 139)));
        assert_eq!(sums.get("STR"), Some(&(144 + 36)));
        assert_eq!(sums.get("Res_Critical"), Some(&1));
        assert_eq!(
            parts_stat_entity(&c, "2;139;18;1", 11).unwrap().unwrap(),
            [("DEF", 932), ("Res_Critical", 1)]
        );
        // An empty value keeps the entity without a Stat; an unknown part fails TryLoad.
        assert_eq!(parts_stat_entity(&c, "", 11).unwrap(), None);
        assert_eq!(parts_stat_entity(&c, "2;1", 999).unwrap(), None);
        assert!(parts_stat_entity(&c, "2;1;2;3", 11).is_err());
        assert_eq!(
            stored_choices(&c, "0;11;1;19", |n| match n {
                "PS_0" => Some(("2;139;18;1", 11, 2_000_101)),
                "PS_1" => Some(("3;36", 19, 0)),
                _ => None,
            })
            .unwrap()[1]
                .deltas,
            [0, 36, 0, 0, 0]
        );
    }
}
