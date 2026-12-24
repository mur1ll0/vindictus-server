//! NPC shops and cash shop prices on the panel (B4.4). The views read the content the game
//! loaded; edits are validated against it, stay pending until an admin publishes a version,
//! and reach the game when it restarts: publishing schedules a maintenance that warns the
//! players, disconnects them at the end and restarts the server with the version (B4.4c).
//! GM and admin create and withdraw edits; only an admin publishes or cancels.
use super::admin_session::AdminError;
use crate::{
    domain::admin::Permission,
    infrastructure::{
        admin_characters::EnglishNames,
        admin_store::{AuditRecord, SessionAccount},
        content_edits::{self, ContentEdit, ContentVersion, EditOutcome},
        maintenance::{Maintenance, MaintenanceError, Plan},
        minimum_assets::Assets,
    },
};
use serde::{Deserialize, Serialize};
use sqlx::PgPool;
use std::{collections::BTreeMap, net::IpAddr};
use uuid::Uuid;

pub const MAX_PRICE: i64 = 2_000_000_000;
pub const MAX_CASH_PRICE: i64 = 1_000_000;
/// The longest maintenance notice the panel schedules.
pub const MAX_RESTART_MINUTES: i32 = 60;

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct ShopNpcView {
    pub npc: String,
    /// English name of the NPC, when the client has one.
    pub name: Option<String>,
    /// Place of the NPC (Colhen, Rocheste, Malina (Morvan), Eventos, ...).
    pub place: String,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct ShopSummary {
    pub shop_id: String,
    pub rows: usize,
    /// Rows the game sells in this region (FeatureMatrix of each row).
    pub available_rows: usize,
    /// NPCs that open the shop, from the NPC talk scripts; empty when none does.
    pub npcs: Vec<ShopNpcView>,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct ShopRowView {
    pub order: i16,
    pub item_class: String,
    pub item_name: Option<String>,
    pub count: i32,
    pub price_item_class: String,
    /// Effective price (the game's PriceCalc of PriceCount).
    pub price_count: i32,
    pub character_bind: bool,
    /// Rows with a purchase limit are not sold by the laboratory yet.
    pub restricted: bool,
    pub feature: Option<String>,
    /// The row's FeatureMatrix is enabled in this region, so the client shows it (NotSell,
    /// TestServer and other regions' events are not).
    pub available: bool,
    /// Icon file (GET /api/icons/item/{icon}).
    pub icon: Option<String>,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct CashCategoryView {
    pub category: String,
    pub products: usize,
    /// Lowest and highest product price of the category (cash).
    pub min_price: i32,
    pub max_price: i32,
}

#[derive(Debug, Deserialize, utoipa::ToSchema)]
#[serde(tag = "kind", rename_all = "snake_case")]
pub enum EditRequest {
    /// Add a row at a free Order, or change the row at that Order.
    ShopRow {
        shop_id: String,
        order: i16,
        item_class: String,
        count: i32,
        price_item_class: String,
        price_count: i64,
    },
    ShopRowRemove {
        shop_id: String,
        order: i16,
    },
    CashPrice {
        category: String,
        price: i64,
    },
    CashDefault {
        price: i64,
    },
    /// B4.5: a FeatureMatrix rate in percent (ExpRate_Combat, GoldRate_Story, ...).
    Feature {
        key: String,
        value: i32,
    },
    /// QuestInfo DropItemCountMin/Max: how many common monsters of a stage carry a drop.
    QuestDrop {
        quest: String,
        min: i32,
        max: i32,
    },
    /// EnhanceServerInfo SuccessRatio (0–1) of a type and level.
    EnhanceRatio {
        enhance_type: String,
        level: i32,
        ratio: f32,
    },
    /// EnchantInfo Min/MaxSuccessRatio (percent) of an enchant.
    EnchantRatio {
        class: String,
        min: i32,
        max: i32,
    },
    /// Ein Lacher: the three damage numbers of a battle, for one weapon (1 or 2) of a class or,
    /// without a class and with weapon 0, for the whole battle. No factor restores the default.
    EqualFactor {
        quest: String,
        class: Option<String>,
        weapon: u8,
        factor: Option<EqualFactorValues>,
    },
    /// A FeatureMatrix event switch on or off (laboratory extension).
    Event {
        key: String,
        enabled: bool,
    },
}

/// The content tables whose Feature the migrated server already evaluates.
pub const MIGRATED_EVENT_TABLES: [&str; 13] = [
    "ShopInfo",
    "StoryLineInfo",
    "QuestInfo",
    "ItemClassInfo",
    "EquipItemInfo",
    "EventDropItemInfo",
    "PeriodicEventInfo",
    "StoryLinePeriodInfo",
    "CouponShopVersionInfo",
    "CouponShopItemInfo",
    "AllUserGoalInfo",
    // NPC scripts: NpcTalkInfo defaults (the NPC stays in town) and <feature> button conditions.
    "NpcTalkInfo",
    "NpcCondition",
];

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventUseView {
    pub table: String,
    pub rows: i32,
    /// The server already reads this table's Feature (else the rows wait for their system).
    pub migrated: bool,
}
/// A FeatureMatrix event switch of the region (Ajustes de jogo → Eventos).
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventView {
    pub key: String,
    /// On in the original content of the region.
    pub original: bool,
    /// On now (the panel's switch, else the original).
    pub enabled: bool,
    pub uses: Vec<EventUseView>,
    /// The collab of the key (SAO, Fairy Tail), laboratory extension.
    pub collab: Option<String>,
    /// The other service a collab key comes from (JP, KR...): "adaptado de" in the panel.
    pub adapted: Option<String>,
}
/// A collab pack (scripts/content/collabs.py): the keys the whole event needs, switched on
/// together, and the other regions' copies switched off, in one published version.
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventPackView {
    pub id: String,
    pub name: String,
    pub collab: String,
    pub enable: Vec<String>,
    pub disable: Vec<String>,
}

/// An item of an event's description, with its English name and icon (icons/item/<icon>.png).
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventItemView {
    pub class: String,
    pub name: Option<String>,
    pub icon: Option<String>,
    pub count: i64,
}
/// An item sold by an NPC shop or a coupon shop of the event.
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventTradeView {
    /// ShopID, or the coupon shop version.
    pub shop: String,
    pub item: EventItemView,
    /// The price item (currency) and its count.
    pub price: EventItemView,
}
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventDropView {
    /// The monster (Class Variation); None for every boss.
    pub monster: Option<String>,
    pub item: EventItemView,
    /// Weight within the event's table.
    pub probability: i64,
    /// TodayQuest, or None.
    pub condition: Option<String>,
}
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventQuestView {
    pub id: String,
    pub title: Option<String>,
}
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventStoryView {
    pub id: String,
    pub npc: Option<ShopNpcView>,
    pub exp: i64,
    pub gold: i64,
    pub ap: i64,
    pub item: Option<EventItemView>,
    /// RewardTitle (TitleInfo ID), 0 without one.
    pub title: i64,
}
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventPeriodicView {
    /// Gold, AP, Exp or ITEM.
    pub kind: String,
    pub item: Option<EventItemView>,
    pub amount: i64,
    /// Possibility (weight among the enabled rewards).
    pub rate: i64,
}
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventGoalView {
    /// GoalName (a localization key).
    pub name: Option<String>,
    /// The goal's event regex (kill …, …).
    pub goal: Option<String>,
    pub count: i64,
    pub reward: Option<EventItemView>,
    pub start: Option<String>,
    pub end: Option<String>,
}
/// What an event switch brings (the panel's description of Ajustes de jogo → Eventos).
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EventDetailView {
    pub key: String,
    /// The NPCs of the event's shops and storylines.
    pub npcs: Vec<ShopNpcView>,
    pub shops: Vec<EventTradeView>,
    pub coupons: Vec<EventTradeView>,
    pub drops: Vec<EventDropView>,
    pub quests: Vec<EventQuestView>,
    pub stories: Vec<EventStoryView>,
    /// TitleInfo IDs.
    pub titles: Vec<i64>,
    pub periodic: Vec<EventPeriodicView>,
    pub goals: Vec<EventGoalView>,
    /// Every table naming the key, with what the server already reads.
    pub uses: Vec<EventUseView>,
    /// The tables the server already reads (each section works when its table is here).
    pub migrated: Vec<String>,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct FeatureView {
    pub key: String,
    pub value: i32,
}

/// A guild FeatureMatrix value: a switch is 1 (on) or 0 (off); saved as a `feature` edit.
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct GuildSettingView {
    pub key: String,
    pub value: i32,
    pub max: i32,
    pub switch: bool,
}

/// `equal_quest_factor` of Ein Lacher. The defaults are PROVISIONAL (domain::equal_quest).
#[derive(Clone, Copy, Debug, PartialEq, Serialize, Deserialize, utoipa::ToSchema)]
#[serde(deny_unknown_fields)]
pub struct EqualFactorValues {
    /// The player's whole damage coefficient: 1 to 1000, only the integer part counts.
    pub a: f64,
    /// The base of the damage taken: above 0, to 1000.
    pub b: f64,
    /// The reference health of the damage taken: 0 (no health scale) to 1000000.
    pub c: f64,
}
impl From<crate::domain::equal_quest::Factor> for EqualFactorValues {
    fn from(f: crate::domain::equal_quest::Factor) -> Self {
        Self {
            a: f.a,
            b: f.b,
            c: f.c,
        }
    }
}

/// One row of the Ein Lacher table: a battle (weapon 0) or one weapon of a class in it.
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EqualFactorView {
    pub quest: String,
    pub title: Option<String>,
    pub class: Option<String>,
    pub weapon: u8,
    /// EquipItemInfo.EquipClass of the weapon.
    pub equip_class: Option<String>,
    pub current: EqualFactorValues,
    /// The numbers without this row's own edit.
    pub default: EqualFactorValues,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct QuestDropView {
    pub quest: String,
    pub title: Option<String>,
    pub min: i32,
    pub max: i32,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EnhanceRatioView {
    pub enhance_type: String,
    pub level: i32,
    pub ratio: f32,
}

#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct EnchantRatioView {
    pub class: String,
    pub name: Option<String>,
    pub prefix: bool,
    pub rank: i32,
    pub min: i32,
    pub max: i32,
}

/// The tunable values the game loaded (published versions included).
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct TuningView {
    pub features: Vec<FeatureView>,
    /// The guild values (Ajustes de jogo → Guilda).
    pub guild: Vec<GuildSettingView>,
    pub quests: Vec<QuestDropView>,
    pub enhance: Vec<EnhanceRatioView>,
    pub enchants: Vec<EnchantRatioView>,
    /// Ein Lacher's damage numbers; empty while the system is off.
    pub equal_factors: Vec<EqualFactorView>,
    pub events: Vec<EventView>,
    pub packs: Vec<EventPackView>,
}

pub struct Actor<'a> {
    pub session: &'a SessionAccount,
    pub peer: Option<IpAddr>,
    pub operation_id: Uuid,
}

pub(crate) fn require(session: &SessionAccount, permission: Permission) -> Result<(), AdminError> {
    if session.role.is_some_and(|r| r.allows(permission)) {
        Ok(())
    } else {
        Err(AdminError::Forbidden)
    }
}

pub(crate) fn audit<'a>(
    actor: &'a Actor<'a>,
    action: &'static str,
    target_kind: &'static str,
    target: &'a str,
) -> AuditRecord<'a> {
    AuditRecord {
        account_id: Some(actor.session.account_id),
        actor_name: Some(&actor.session.username),
        role: actor.session.role,
        operation_id: Some(actor.operation_id),
        action,
        target_kind: Some(target_kind),
        target_id: Some(target),
        before: None,
        after: None,
        refused: false,
        peer: actor.peer,
    }
}

pub(crate) fn outcome(outcome: EditOutcome) -> Result<i64, AdminError> {
    match outcome {
        EditOutcome::Done(v) => Ok(v),
        EditOutcome::NotFound => Err(AdminError::NotFound),
        EditOutcome::Nothing => Err(AdminError::Unchanged("sem_pendentes")),
        EditOutcome::Repeated => Err(AdminError::RepeatedOperation),
    }
}

pub fn shops(
    session: &SessionAccount,
    assets: Option<&Assets>,
    names: &EnglishNames,
) -> Result<Vec<ShopSummary>, AdminError> {
    require(session, Permission::Read)?;
    let assets = assets.ok_or(AdminError::ContentUnavailable)?;
    let shops = assets.shops().ok_or(AdminError::ContentUnavailable)?;
    let mut by_id: BTreeMap<String, ShopSummary> = BTreeMap::new();
    for row in shops.all() {
        let summary = by_id
            .entry(row.shop_id.to_lowercase())
            .or_insert_with(|| ShopSummary {
                shop_id: row.shop_id.clone(),
                rows: 0,
                available_rows: 0,
                npcs: names
                    .shop_npcs(&row.shop_id)
                    .into_iter()
                    .map(|n| ShopNpcView {
                        name: names.npc_name(&n.npc),
                        npc: n.npc,
                        place: n.place,
                    })
                    .collect(),
            });
        summary.rows += 1;
        if assets.feature_enabled(row.feature.as_deref()) {
            summary.available_rows += 1;
        }
    }
    Ok(by_id.into_values().collect())
}

pub fn shop(
    session: &SessionAccount,
    assets: Option<&Assets>,
    names: &EnglishNames,
    shop_id: &str,
) -> Result<Vec<ShopRowView>, AdminError> {
    require(session, Permission::Read)?;
    let assets = assets.ok_or(AdminError::ContentUnavailable)?;
    let shops = assets.shops().ok_or(AdminError::ContentUnavailable)?;
    let rows: Vec<ShopRowView> = shops
        .rows_of(shop_id)
        .map(|r| ShopRowView {
            available: assets.feature_enabled(r.feature.as_deref()),
            icon: names.item_icon(&r.item_class),
            order: r.order,
            item_name: names.item_name(&r.item_class),
            item_class: r.item_class.clone(),
            count: r.count,
            price_item_class: r.price_item_class.clone(),
            price_count: r.price_count,
            character_bind: r.character_bind,
            restricted: r.restriction_count > 0,
            feature: r.feature.clone(),
        })
        .collect();
    if rows.is_empty() {
        return Err(AdminError::NotFound);
    }
    Ok(rows)
}

/// A tunable feature's current value: a guild switch as 1/0, else the integer.
fn guild_value(policy: &crate::domain::feature_policy::FeaturePolicy, key: &str) -> Option<i32> {
    match crate::domain::content_overlay::guild_setting(key) {
        Some(s) if s.switch => policy.is_enabled(Some(key)).ok().map(i32::from),
        _ => policy.get_integer(key).ok(),
    }
}

pub fn tuning(
    session: &SessionAccount,
    assets: Option<&Assets>,
    names: &EnglishNames,
) -> Result<TuningView, AdminError> {
    require(session, Permission::Read)?;
    let assets = assets.ok_or(AdminError::ContentUnavailable)?;
    let policy = assets.npc_policy();
    let features = crate::domain::content_overlay::TUNABLE_FEATURES
        .iter()
        .filter_map(|key| {
            let value = policy?.get_integer(key).ok()?;
            Some(FeatureView {
                key: (*key).to_owned(),
                value,
            })
        })
        .collect();
    let guild = crate::domain::content_overlay::GUILD_SETTINGS
        .iter()
        .filter_map(|s| {
            Some(GuildSettingView {
                key: s.key.to_owned(),
                value: guild_value(policy?, s.key)?,
                max: s.max,
                switch: s.switch,
            })
        })
        .collect();
    let quests = assets
        .mission()
        .map(|m| {
            m.drop_counts()
                .map(|(quest, min, max)| QuestDropView {
                    quest: quest.to_owned(),
                    title: names.quest_title(quest),
                    min,
                    max,
                })
                .collect()
        })
        .unwrap_or_default();
    let (enhance, enchants) = match assets.enhance_contents() {
        Some(c) => (
            c.server_ratios()
                .map(|(t, level, ratio)| EnhanceRatioView {
                    enhance_type: t.to_owned(),
                    level,
                    ratio,
                })
                .collect(),
            c.enchants()
                .map(|e| EnchantRatioView {
                    class: e.class.clone(),
                    name: names.enchant_name(&e.class, e.is_prefix),
                    prefix: e.is_prefix,
                    rank: e.level,
                    min: e.min_ratio,
                    max: e.max_ratio,
                })
                .collect(),
        ),
        None => (Vec::new(), Vec::new()),
    };
    let equal_factors = assets
        .equal_quest()
        .map(|system| {
            system
                .phases()
                .iter()
                .flat_map(|phase| {
                    std::iter::once(None)
                        .chain(system.weapons().iter().map(Some))
                        .map(move |w| {
                            let weapon = w.map(|w| (w.class.as_str(), w.weapon));
                            EqualFactorView {
                                quest: phase.quest.clone(),
                                title: names.quest_title(&phase.quest),
                                class: w.map(|w| w.class.clone()),
                                weapon: w.map_or(0, |w| w.weapon),
                                equip_class: w.map(|w| w.equip_class.clone()),
                                current: system.factor(phase, weapon).into(),
                                default: system.inherited(phase, weapon).into(),
                            }
                        })
                })
                .collect()
        })
        .unwrap_or_default();
    let current = assets.feature_version().to_owned();
    let events = assets
        .event_switches()
        .iter()
        .map(|x| {
            let original = crate::domain::feature_policy::FeaturePolicy::new([
                ("CurrentVer".to_owned(), Some(current.clone())),
                (x.key.clone(), x.value.clone()),
            ])
            .and_then(|p| p.is_enabled(Some(&x.key)))
            .unwrap_or(false);
            EventView {
                key: x.key.clone(),
                original,
                enabled: assets
                    .event_overrides
                    .get(&x.key)
                    .copied()
                    .unwrap_or(original),
                uses: x
                    .uses
                    .iter()
                    .map(|(table, rows)| EventUseView {
                        migrated: MIGRATED_EVENT_TABLES.contains(&table.as_str()),
                        table: table.clone(),
                        rows: *rows,
                    })
                    .collect(),
                collab: x.collab.clone(),
                adapted: x.adapted.clone(),
            }
        })
        .collect();
    let packs = assets
        .event_packs()
        .iter()
        .map(|p| EventPackView {
            id: p.id.clone(),
            name: p.name.clone(),
            collab: p.collab.clone(),
            enable: p.enable.clone(),
            disable: p.disable.clone(),
        })
        .collect();
    Ok(TuningView {
        features,
        guild,
        quests,
        enhance,
        enchants,
        equal_factors,
        events,
        packs,
    })
}

fn event_item(
    names: &EnglishNames,
    class: Option<&str>,
    count: Option<i64>,
) -> Option<EventItemView> {
    let class = class.filter(|c| !c.is_empty())?;
    Some(EventItemView {
        class: class.to_owned(),
        name: names.item_name(class),
        icon: names.item_icon(class),
        count: count.unwrap_or(0),
    })
}

/// The description of one event switch: its shops, coupon shops, drops, quests, stories,
/// titles, periodic rewards and collective goals, with English names and icons.
pub fn event_detail(
    session: &SessionAccount,
    assets: Option<&Assets>,
    names: &EnglishNames,
    key: &str,
) -> Result<EventDetailView, AdminError> {
    require(session, Permission::Read)?;
    let assets = assets.ok_or(AdminError::ContentUnavailable)?;
    let event = assets
        .event_switches()
        .iter()
        .find(|x| x.key == key)
        .ok_or(AdminError::NotFound)?;
    let d = &event.detail;
    let npc = |id: &str, place: String| ShopNpcView {
        name: names.npc_name(id),
        npc: id.to_owned(),
        place,
    };
    let mut npcs: Vec<ShopNpcView> = Vec::new();
    let mut add_npc = |view: ShopNpcView| {
        if !npcs.iter().any(|n| n.npc.eq_ignore_ascii_case(&view.npc)) {
            npcs.push(view);
        }
    };
    // NPCs whose default talk the key enables (they stay in town only while it is on).
    for (id, location) in &d.npcs {
        if let Some(id) = id.as_deref().filter(|i| !i.is_empty()) {
            add_npc(npc(id, location.clone().unwrap_or_default()));
        }
    }
    let trade = |shop: String,
                 item: Option<&str>,
                 count: Option<i64>,
                 price: Option<&str>,
                 price_count: Option<i64>| {
        Some(EventTradeView {
            shop,
            item: event_item(names, item, count)?,
            price: event_item(names, price, price_count)?,
        })
    };
    let shops: Vec<EventTradeView> = d
        .shops
        .iter()
        .filter_map(|(shop, item, count, price, price_count)| {
            let shop = shop.clone().unwrap_or_default();
            for n in names.shop_npcs(&shop) {
                add_npc(npc(&n.npc, n.place));
            }
            trade(
                shop,
                item.as_deref(),
                *count,
                price.as_deref(),
                *price_count,
            )
        })
        .collect();
    let stories = d
        .stories
        .iter()
        .filter_map(|(id, owner, exp, gold, ap, item, item_count, title)| {
            let owner = owner
                .as_deref()
                .filter(|n| !n.is_empty())
                .map(|n| npc(n, String::new()));
            if let Some(o) = &owner {
                add_npc(npc(&o.npc, String::new()));
            }
            Some(EventStoryView {
                id: id.clone()?,
                npc: owner,
                exp: exp.unwrap_or(0),
                gold: gold.unwrap_or(0),
                ap: ap.unwrap_or(0),
                item: event_item(names, item.as_deref(), *item_count),
                title: title.unwrap_or(0),
            })
        })
        .collect();
    Ok(EventDetailView {
        key: event.key.clone(),
        npcs,
        shops,
        coupons: d
            .coupons
            .iter()
            .filter_map(|(version, item, count, price, price_count)| {
                trade(
                    version.map(|v| v.to_string()).unwrap_or_default(),
                    item.as_deref(),
                    *count,
                    price.as_deref(),
                    *price_count,
                )
            })
            .collect(),
        drops: d
            .drops
            .iter()
            .filter_map(|(monster, item, probability, condition)| {
                Some(EventDropView {
                    monster: monster.clone(),
                    item: event_item(names, item.as_deref(), Some(1))?,
                    probability: probability.unwrap_or(0),
                    condition: condition.clone(),
                })
            })
            .collect(),
        quests: d
            .quests
            .iter()
            .flatten()
            .map(|id| EventQuestView {
                title: names.quest_title(id),
                id: id.clone(),
            })
            .collect(),
        stories,
        titles: d.titles.iter().flatten().copied().collect(),
        periodic: d
            .periodic
            .iter()
            .map(|(kind, arg, amount, rate)| EventPeriodicView {
                kind: kind.clone().unwrap_or_default(),
                item: event_item(names, arg.as_deref(), *amount),
                amount: amount.unwrap_or(0),
                rate: rate.unwrap_or(0),
            })
            .collect(),
        goals: d
            .goals
            .iter()
            .map(
                |(name, goal, count, reward, num, start, end)| EventGoalView {
                    name: name.clone(),
                    goal: goal.clone(),
                    count: count.unwrap_or(0),
                    reward: event_item(names, reward.as_deref(), *num),
                    start: start.clone(),
                    end: end.clone(),
                },
            )
            .collect(),
        uses: event
            .uses
            .iter()
            .map(|(table, rows)| EventUseView {
                migrated: MIGRATED_EVENT_TABLES.contains(&table.as_str()),
                table: table.clone(),
                rows: *rows,
            })
            .collect(),
        migrated: MIGRATED_EVENT_TABLES
            .iter()
            .map(|t| (*t).to_owned())
            .collect(),
    })
}

pub fn cash_categories(
    session: &SessionAccount,
    assets: Option<&Assets>,
) -> Result<Vec<CashCategoryView>, AdminError> {
    require(session, Permission::Read)?;
    let cash = assets
        .and_then(Assets::cash_shop)
        .ok_or(AdminError::ContentUnavailable)?;
    let names: BTreeMap<i32, String> = cash
        .categories()
        .iter()
        .filter_map(|c| Some((c.category_no, c.category_name.clone()?)))
        .collect();
    let mut by_name: BTreeMap<String, CashCategoryView> = BTreeMap::new();
    for p in cash.products() {
        let Some(name) = names.get(&p.element.category_no) else {
            continue;
        };
        let v = by_name
            .entry(name.clone())
            .or_insert_with(|| CashCategoryView {
                category: name.clone(),
                products: 0,
                min_price: i32::MAX,
                max_price: 0,
            });
        v.products += 1;
        v.min_price = v.min_price.min(p.element.sale_price);
        v.max_price = v.max_price.max(p.element.sale_price);
    }
    Ok(by_name.into_values().collect())
}

/// The edit's storage kind, target and value, after the checks against the loaded content.
fn validate(
    assets: &Assets,
    edit: &EditRequest,
) -> Result<(&'static str, String, Option<serde_json::Value>), AdminError> {
    let shop_of = |shop_id: &str| -> Result<String, AdminError> {
        let shops = assets.shops().ok_or(AdminError::ContentUnavailable)?;
        shops
            .rows_of(shop_id)
            .next()
            .map(|r| r.shop_id.clone())
            .ok_or(AdminError::NotFound)
    };
    match edit {
        EditRequest::ShopRow {
            shop_id,
            order,
            item_class,
            count,
            price_item_class,
            price_count,
        } => {
            let shop = shop_of(shop_id)?;
            let valid_class = |c: &str| {
                !c.is_empty() && c.len() <= 50 && c.is_ascii() && assets.has_item_class(c)
            };
            if *order < 0
                || !(1..=9999).contains(count)
                || !(1..=MAX_PRICE).contains(price_count)
                || !valid_class(item_class)
                || !(price_item_class == "gold" || valid_class(price_item_class))
            {
                return Err(AdminError::InvalidInput);
            }
            Ok((
                "shop_row",
                format!("{shop}#{order}"),
                Some(serde_json::json!({
                    "ItemClass": item_class, "Count": count,
                    "PriceItemClass": price_item_class, "PriceCount": price_count
                })),
            ))
        }
        EditRequest::ShopRowRemove { shop_id, order } => {
            let shop = shop_of(shop_id)?;
            if *order < 0 {
                return Err(AdminError::InvalidInput);
            }
            Ok(("shop_row_remove", format!("{shop}#{order}"), None))
        }
        EditRequest::CashPrice { category, price } => {
            let cash = assets.cash_shop().ok_or(AdminError::ContentUnavailable)?;
            let known = cash
                .categories()
                .iter()
                .any(|c| c.category_name.as_deref() == Some(category.as_str()));
            if !known || !(1..=MAX_CASH_PRICE).contains(price) {
                return Err(AdminError::InvalidInput);
            }
            Ok((
                "cash_price",
                category.clone(),
                Some(serde_json::json!({ "price": price })),
            ))
        }
        EditRequest::Feature { key, value } => {
            let max = match crate::domain::content_overlay::guild_setting(key) {
                Some(s) => Some(s.max),
                None => crate::domain::content_overlay::TUNABLE_FEATURES
                    .contains(&key.as_str())
                    .then_some(crate::domain::content_overlay::MAX_RATE),
            };
            let known = max.is_some()
                && assets
                    .npc_policy()
                    .is_some_and(|p| guild_value(p, key).is_some());
            if !known || !(0..=max.unwrap_or(0)).contains(value) {
                return Err(AdminError::InvalidInput);
            }
            Ok((
                "feature",
                key.clone(),
                Some(serde_json::json!({ "value": value })),
            ))
        }
        EditRequest::QuestDrop { quest, min, max } => {
            let mission = assets.mission().ok_or(AdminError::ContentUnavailable)?;
            if !mission.drop_counts().any(|(q, _, _)| q == quest) {
                return Err(AdminError::NotFound);
            }
            if !(0..=*max).contains(min) || *max > crate::domain::content_overlay::MAX_DROP_COUNT {
                return Err(AdminError::InvalidInput);
            }
            Ok((
                "quest_drop",
                quest.clone(),
                Some(serde_json::json!({ "min": min, "max": max })),
            ))
        }
        EditRequest::EnhanceRatio {
            enhance_type,
            level,
            ratio,
        } => {
            let contents = assets
                .enhance_contents()
                .ok_or(AdminError::ContentUnavailable)?;
            if contents.server_ratio(enhance_type, *level).is_none() {
                return Err(AdminError::NotFound);
            }
            if !(0.0..=1.0).contains(ratio) {
                return Err(AdminError::InvalidInput);
            }
            Ok((
                "enhance_ratio",
                format!("{enhance_type}#{level}"),
                Some(serde_json::json!({ "ratio": ratio })),
            ))
        }
        EditRequest::EnchantRatio { class, min, max } => {
            let contents = assets
                .enhance_contents()
                .ok_or(AdminError::ContentUnavailable)?;
            if contents.enchant(class).is_none() {
                return Err(AdminError::NotFound);
            }
            if !(0..=*max).contains(min) || *max > 100 {
                return Err(AdminError::InvalidInput);
            }
            Ok((
                "enchant_ratio",
                class.clone(),
                Some(serde_json::json!({ "min": min, "max": max })),
            ))
        }
        EditRequest::EqualFactor {
            quest,
            class,
            weapon,
            factor,
        } => {
            let system = assets.equal_quest().ok_or(AdminError::ContentUnavailable)?;
            let phase = system.phase(quest).ok_or(AdminError::NotFound)?;
            let weapon = match (class.as_deref(), *weapon) {
                (None, 0) => None,
                (Some(class), n)
                    if system
                        .weapons()
                        .iter()
                        .any(|w| w.class == class && w.weapon == n) =>
                {
                    Some((class, n))
                }
                _ => return Err(AdminError::NotFound),
            };
            let value = match factor {
                None => serde_json::json!({ "default": true }),
                Some(EqualFactorValues { a, b, c }) => {
                    let factor = crate::domain::equal_quest::Factor {
                        a: *a,
                        b: *b,
                        c: *c,
                    }
                    .rounded();
                    if !factor.valid() {
                        return Err(AdminError::InvalidInput);
                    }
                    serde_json::json!(EqualFactorValues::from(factor))
                }
            };
            Ok((
                "equal_factor",
                crate::domain::equal_quest::factor_key(&phase.quest, weapon),
                Some(value),
            ))
        }
        EditRequest::Event { key, enabled } => {
            if !assets.event_switches().iter().any(|x| &x.key == key) {
                return Err(AdminError::NotFound);
            }
            Ok((
                "event",
                key.clone(),
                Some(serde_json::json!({ "enabled": enabled })),
            ))
        }
        EditRequest::CashDefault { price } => {
            if !(1..=MAX_CASH_PRICE).contains(price) {
                return Err(AdminError::InvalidInput);
            }
            Ok((
                "cash_default",
                "default".into(),
                Some(serde_json::json!({ "price": price })),
            ))
        }
    }
}

pub async fn create_edit(
    pool: &PgPool,
    assets: Option<&Assets>,
    actor: &Actor<'_>,
    edit: &EditRequest,
) -> Result<i64, AdminError> {
    require(actor.session, Permission::Manage)?;
    let assets = assets.ok_or(AdminError::ContentUnavailable)?;
    let (kind, target, value) = validate(assets, edit)?;
    outcome(
        content_edits::create(
            pool,
            kind,
            &target,
            value.as_ref(),
            actor.session.account_id,
            audit(actor, "content.edit", "content", &target),
        )
        .await?,
    )
}

pub async fn withdraw(pool: &PgPool, actor: &Actor<'_>, id: i64) -> Result<(), AdminError> {
    require(actor.session, Permission::Manage)?;
    let target = id.to_string();
    outcome(
        content_edits::withdraw(
            pool,
            id,
            audit(actor, "content.withdraw", "content", &target),
        )
        .await?,
    )
    .map(|_| ())
}

/// Publish the pending edits as the next version and schedule the restart that applies it
/// in `minutes` (0 = now). Without a game runtime the version stays to be applied.
pub async fn publish(
    pool: &PgPool,
    actor: &Actor<'_>,
    maintenance: Option<&Maintenance>,
    minutes: i32,
) -> Result<(i64, Option<Plan>), AdminError> {
    require(actor.session, Permission::Administer)?;
    if !(0..=MAX_RESTART_MINUTES).contains(&minutes) {
        return Err(AdminError::InvalidInput);
    }
    if maintenance.is_some_and(|m| m.current().is_some()) {
        return Err(AdminError::Unchanged("manutencao"));
    }
    let mut record = audit(actor, "content.publish", "content", "version");
    record.after = Some(serde_json::json!({ "restart_minutes": minutes }).to_string());
    let version = outcome(content_edits::publish(pool, actor.session.account_id, record).await?)?;
    let plan = match maintenance {
        Some(m) => {
            let v = i32::try_from(version).map_err(|_| AdminError::InvalidInput)?;
            match m.schedule(minutes * 60, v, &actor.session.username) {
                Ok(plan) => Some(plan),
                // Another publish scheduled first; its restart loads every published version.
                Err(MaintenanceError::Busy) => m.current(),
                Err(MaintenanceError::Delay) => return Err(AdminError::InvalidInput),
            }
        }
        None => None,
    };
    Ok((version, plan))
}

/// What a tuning save did (B4.5b).
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct TuningApplied {
    pub version: i64,
    /// The game took the values now, without a restart. When false the version stays
    /// published and the next restart applies it.
    pub live: bool,
    /// Enhance/Enchant chances also show in the client's own windows: its copy takes them
    /// when opened through start-lab.bat.
    pub client_refresh: bool,
    /// Event switches reach the client in SyncFeatureMatrix: it sees them at its next login.
    pub relog: bool,
}

pub const MAX_TUNING_EDITS: usize = 300;

/// The server's own marketplace listings (laboratory extension, Ajustes de jogo).
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct MarketAutoView {
    pub enabled: bool,
    /// Hours between two runs (1–168).
    pub interval_hours: i32,
    /// Listings per run (1–1000).
    pub items: i32,
    /// Days each listing stays open (1–30).
    pub days: i32,
    /// Seconds since the Unix epoch of the last run.
    pub last_run_unix: Option<i64>,
    pub last_listed: i32,
    /// Classes the loaded content allows (None without the game content).
    pub candidates: Option<usize>,
}
#[derive(Debug, Deserialize, utoipa::ToSchema)]
pub struct MarketAutoRequest {
    pub operation_id: Uuid,
    pub enabled: bool,
    pub interval_hours: i32,
    pub items: i32,
    pub days: i32,
}
fn market_auto_view(
    state: crate::infrastructure::minimum_marketplace::AutoState,
    runtime: Option<&crate::infrastructure::lab_frontend::Runtime>,
) -> MarketAutoView {
    const EPOCH_TICKS: i64 = 621_355_968_000_000_000;
    MarketAutoView {
        enabled: state.settings.enabled,
        interval_hours: state.settings.interval_hours,
        items: state.settings.items,
        days: state.settings.days,
        last_run_unix: state.last_run.map(|t| (t - EPOCH_TICKS) / 10_000_000),
        last_listed: state.last_listed,
        candidates: runtime
            .and_then(|r| r.minimum_assets())
            .map(|a| crate::infrastructure::minimum_marketplace::auto_candidates(&a)),
    }
}
pub async fn market_auto(
    pool: &PgPool,
    session: &SessionAccount,
    runtime: Option<&crate::infrastructure::lab_frontend::Runtime>,
) -> Result<MarketAutoView, AdminError> {
    require(session, Permission::Read)?;
    let state = crate::infrastructure::minimum_marketplace::auto_settings(pool)
        .await
        .map_err(|_| AdminError::ContentUnavailable)?;
    Ok(market_auto_view(state, runtime))
}
/// Save the auto-listing settings (admin); audited with the values before and after.
/// The game's minute tick reads them, so they apply without a restart.
pub async fn save_market_auto(
    pool: &PgPool,
    runtime: Option<&crate::infrastructure::lab_frontend::Runtime>,
    actor: &Actor<'_>,
    request: &MarketAutoRequest,
) -> Result<MarketAutoView, AdminError> {
    use crate::domain::marketplace::auto::Settings;
    require(actor.session, Permission::Administer)?;
    let settings = Settings {
        enabled: request.enabled,
        interval_hours: request.interval_hours,
        items: request.items,
        days: request.days,
    };
    if !settings.valid() {
        return Err(AdminError::InvalidInput);
    }
    let json = |s: &Settings| {
        serde_json::json!({"enabled": s.enabled, "interval_hours": s.interval_hours, "items": s.items, "days": s.days})
            .to_string()
    };
    let mut record = audit(actor, "content.market_auto", "content", "market_auto");
    let mut tx = pool.begin().await?;
    let before = crate::infrastructure::minimum_marketplace::save_auto_settings(&mut tx, &settings)
        .await
        .map_err(|_| AdminError::InvalidInput)?;
    record.before = Some(json(&before.settings));
    record.after = Some(json(&settings));
    match crate::infrastructure::admin_store::insert_audit(&mut tx, &record).await {
        Ok(()) => tx.commit().await?,
        Err(sqlx::Error::Database(e)) if e.is_unique_violation() => {
            return Err(AdminError::RepeatedOperation);
        }
        Err(e) => return Err(e.into()),
    }
    let state = crate::infrastructure::minimum_marketplace::auto_settings(pool)
        .await
        .map_err(|_| AdminError::ContentUnavailable)?;
    Ok(market_auto_view(state, runtime))
}

/// The content edits of a tuning save, checked against the loaded content.
#[derive(Debug)]
pub struct TuningRows {
    /// Kind, target and value, as `content_edits::publish_now` takes them.
    pub rows: Vec<(&'static str, String, Option<serde_json::Value>)>,
    pub client_refresh: bool,
    pub relog: bool,
}
pub fn tuning_rows(assets: &Assets, edits: &[EditRequest]) -> Result<TuningRows, AdminError> {
    if edits.is_empty() || edits.len() > MAX_TUNING_EDITS {
        return Err(AdminError::InvalidInput);
    }
    let mut out = TuningRows {
        rows: Vec::with_capacity(edits.len()),
        client_refresh: false,
        relog: false,
    };
    for edit in edits {
        match edit {
            EditRequest::Feature { .. }
            | EditRequest::QuestDrop { .. }
            | EditRequest::EqualFactor { .. } => {}
            EditRequest::EnhanceRatio { .. } | EditRequest::EnchantRatio { .. } => {
                out.client_refresh = true;
            }
            EditRequest::Event { .. } => out.relog = true,
            _ => return Err(AdminError::InvalidInput),
        }
        out.rows.push(validate(assets, edit)?);
    }
    Ok(out)
}

/// Save tuning values (admin): FeatureMatrix rates, quest drop counts, Enhance and Enchant
/// chances are read by the server when used, so they publish as their own version and the
/// game reloads its contents at once. Shop and cash edits keep the pending/maintenance cycle.
pub async fn apply_tuning(
    pool: &PgPool,
    runtime: Option<&crate::infrastructure::lab_frontend::Runtime>,
    actor: &Actor<'_>,
    edits: &[EditRequest],
) -> Result<TuningApplied, AdminError> {
    require(actor.session, Permission::Administer)?;
    let runtime = runtime.ok_or(AdminError::ContentUnavailable)?;
    let assets = runtime
        .minimum_assets()
        .ok_or(AdminError::ContentUnavailable)?;
    let TuningRows {
        rows,
        client_refresh,
        relog,
    } = tuning_rows(&assets, edits)?;
    drop(assets);
    let record = audit(actor, "content.tuning", "content", "tuning");
    let version =
        outcome(content_edits::publish_now(pool, actor.session.account_id, &rows, record).await?)?;
    let overlay = content_edits::loaded_overlay(pool).await?;
    let live = match runtime.reload_assets(overlay).await {
        Ok(()) => {
            let v = i32::try_from(version).map_err(|_| AdminError::InvalidInput)?;
            content_edits::mark_version_applied(pool, v).await?;
            if let Some(path) = runtime.content_output() {
                let value = content_edits::overlay(pool).await?;
                if let Err(e) = write_atomic(path, value.to_string().as_bytes()).await {
                    tracing::warn!(error = %e, "content edits for the client launcher not written");
                }
            }
            true
        }
        Err(e) => {
            tracing::warn!(error = ?e, version, "live tuning not loaded; the next restart applies it");
            false
        }
    };
    Ok(TuningApplied {
        version,
        live,
        client_refresh,
        relog,
    })
}

async fn write_atomic(path: &std::path::Path, bytes: &[u8]) -> std::io::Result<()> {
    let partial = path.with_extension("partial");
    tokio::fs::write(&partial, bytes).await?;
    tokio::fs::rename(&partial, path).await
}

/// Cancel the scheduled maintenance (Delay -1 of the original operation); audited.
pub async fn cancel_maintenance(
    pool: &PgPool,
    actor: &Actor<'_>,
    maintenance: &Maintenance,
) -> Result<(), AdminError> {
    require(actor.session, Permission::Administer)?;
    let current = maintenance.current().ok_or(AdminError::NotFound)?;
    let target = current.version.to_string();
    let mut record = audit(actor, "content.maintenance_cancel", "content", &target);
    record.before =
        Some(serde_json::json!({ "remaining_seconds": current.remaining_seconds }).to_string());
    let mut tx = pool.begin().await?;
    match crate::infrastructure::admin_store::insert_audit(&mut tx, &record).await {
        Ok(()) => tx.commit().await?,
        Err(sqlx::Error::Database(e)) if e.is_unique_violation() => {
            return Err(AdminError::RepeatedOperation);
        }
        Err(e) => return Err(e.into()),
    }
    maintenance.cancel();
    Ok(())
}

pub async fn edits(
    pool: &PgPool,
    session: &SessionAccount,
) -> Result<(Vec<ContentEdit>, Vec<ContentVersion>), AdminError> {
    require(session, Permission::Read)?;
    Ok((
        content_edits::list(pool, 200).await?,
        content_edits::versions(pool, 50).await?,
    ))
}

/// A registered event of the schedule (Ajustes de jogo → Agenda).
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct ScheduledEventView {
    pub name: String,
    pub template: Option<String>,
    pub feature: Option<String>,
    pub start_script: Option<String>,
    pub end_script: Option<String>,
    /// UTC Unix seconds.
    pub start_at: Option<i64>,
    pub end_at: Option<i64>,
    /// Seconds of the server's local day.
    pub period_begin: Option<i32>,
    pub period_end: Option<i32>,
    pub start_message: Option<String>,
    pub notify_message: Option<String>,
    pub end_message: Option<String>,
    pub notify_interval: Option<i32>,
    pub running: bool,
    /// Script commands the laboratory does not run (freetoken, droptable mod_fishing, …).
    pub unsupported: Vec<String>,
}
#[derive(Debug, Serialize, utoipa::ToSchema)]
pub struct ScheduleView {
    pub templates: Vec<crate::infrastructure::item_economy::EventTemplate>,
    pub events: Vec<ScheduledEventView>,
    /// The server's civil offset (local = UTC + offset) for the daily period.
    pub offset_seconds: i64,
    /// The running events' keys and drop modifiers.
    pub overrides: BTreeMap<String, String>,
    pub drop_modifiers: BTreeMap<String, i32>,
}
/// A registration (admin): a template fills Feature and the scripts; given fields win.
#[derive(Debug, Deserialize, utoipa::ToSchema)]
pub struct ScheduleRequest {
    pub operation_id: Uuid,
    pub name: String,
    pub template: Option<String>,
    pub feature: Option<String>,
    pub start_script: Option<String>,
    pub end_script: Option<String>,
    pub start_at: Option<i64>,
    pub end_at: Option<i64>,
    pub period_begin: Option<i32>,
    pub period_end: Option<i32>,
    pub start_message: Option<String>,
    pub notify_message: Option<String>,
    pub end_message: Option<String>,
    pub notify_interval: Option<i32>,
}

fn unsupported(script: Option<&str>) -> Vec<String> {
    crate::domain::event_schedule::script(script.unwrap_or(""))
        .into_iter()
        .filter_map(|c| match c {
            crate::domain::event_schedule::Command::Unsupported(s) => Some(s),
            _ => None,
        })
        .collect()
}

/// The schedule: templates, registered events and what is running.
pub async fn schedule(
    session: &SessionAccount,
    pool: &PgPool,
    runtime: Option<&crate::infrastructure::lab_frontend::Runtime>,
) -> Result<ScheduleView, AdminError> {
    require(session, Permission::Read)?;
    let runtime = runtime.ok_or(AdminError::ContentUnavailable)?;
    let assets = runtime
        .minimum_assets()
        .ok_or(AdminError::ContentUnavailable)?;
    let state = runtime.schedule();
    let listed = crate::infrastructure::event_scheduler::list(pool, &state).await?;
    let (overrides, drop_modifiers) = {
        let s = state
            .lock()
            .unwrap_or_else(std::sync::PoisonError::into_inner);
        (s.overrides.clone(), s.drop_modifiers.clone())
    };
    Ok(ScheduleView {
        templates: assets.event_templates().to_vec(),
        events: listed
            .into_iter()
            .map(|l| {
                let r = l.registration;
                let mut unsupported_commands = unsupported(r.start_script.as_deref());
                unsupported_commands.extend(unsupported(r.end_script.as_deref()));
                ScheduledEventView {
                    name: r.name,
                    template: r.template,
                    feature: r.feature,
                    start_script: r.start_script,
                    end_script: r.end_script,
                    start_at: r.start_at,
                    end_at: r.end_at,
                    period_begin: r.period_begin,
                    period_end: r.period_end,
                    start_message: r.start_message,
                    notify_message: r.notify_message,
                    end_message: r.end_message,
                    notify_interval: r.notify_interval,
                    running: l.running,
                    unsupported: unsupported_commands,
                }
            })
            .collect(),
        offset_seconds: runtime.quest_clock().civil_offset_seconds,
        overrides,
        drop_modifiers,
    })
}

async fn audit_alone(
    actor: &Actor<'_>,
    pool: &PgPool,
    action: &'static str,
    name: &str,
) -> Result<(), AdminError> {
    let mut tx = pool.begin().await?;
    match crate::infrastructure::admin_store::insert_audit(
        &mut tx,
        &audit(actor, action, "event", name),
    )
    .await
    {
        Ok(()) => Ok(tx.commit().await?),
        Err(sqlx::Error::Database(e)) if e.is_unique_violation() => {
            Err(AdminError::RepeatedOperation)
        }
        Err(e) => Err(e.into()),
    }
}

/// RegisterEvent (admin, audited): the next minute's pass starts it when due.
pub async fn register_event(
    pool: &PgPool,
    runtime: Option<&crate::infrastructure::lab_frontend::Runtime>,
    actor: &Actor<'_>,
    request: ScheduleRequest,
) -> Result<ScheduleView, AdminError> {
    use crate::infrastructure::event_scheduler::{self as scheduler, RegisterError};
    require(actor.session, Permission::Administer)?;
    let runtime = runtime.ok_or(AdminError::ContentUnavailable)?;
    let assets = runtime
        .minimum_assets()
        .ok_or(AdminError::ContentUnavailable)?;
    let templates = |name: &str| {
        assets
            .event_templates()
            .iter()
            .find(|t| t.name == name)
            .map(|t| {
                (
                    t.feature.clone(),
                    t.start_script.clone(),
                    t.end_script.clone(),
                )
            })
    };
    let now = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map_or(0, |d| i64::try_from(d.as_secs()).unwrap_or(0));
    let name = request.name.clone();
    let registration = scheduler::Registration {
        name: request.name,
        template: request.template,
        feature: request.feature,
        start_script: request.start_script,
        end_script: request.end_script,
        start_at: request.start_at,
        end_at: request.end_at,
        period_begin: request.period_begin,
        period_end: request.period_end,
        start_message: request.start_message,
        notify_message: request.notify_message,
        end_message: request.end_message,
        notify_interval: request.notify_interval,
    };
    let state = runtime.schedule();
    match scheduler::register(
        pool,
        &state,
        &templates,
        registration,
        actor.session.account_id,
        now,
    )
    .await?
    {
        Ok(()) => {}
        Err(RegisterError::Running) => return Err(AdminError::Exists),
        Err(RegisterError::NoTemplate) => return Err(AdminError::NotFound),
        Err(RegisterError::Time | RegisterError::Invalid) => return Err(AdminError::InvalidInput),
    }
    drop(assets);
    audit_alone(actor, pool, "content.schedule", &name).await?;
    schedule(actor.session, pool, Some(runtime)).await
}

/// RemoveEvent (admin, audited): a running event ends at the next minute's pass.
pub async fn remove_event(
    pool: &PgPool,
    runtime: Option<&crate::infrastructure::lab_frontend::Runtime>,
    actor: &Actor<'_>,
    name: &str,
) -> Result<ScheduleView, AdminError> {
    require(actor.session, Permission::Administer)?;
    if !crate::infrastructure::event_scheduler::remove(pool, name).await? {
        return Err(AdminError::NotFound);
    }
    audit_alone(actor, pool, "content.schedule_remove", name).await?;
    schedule(actor.session, pool, runtime).await
}
