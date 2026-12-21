//! Goddess's Grace in a battle (operator report 2026-12-21: buying it while dead kept the client
//! loading). Recovered from the C# reference:
//! - RequestGoddessProtectionMessage (BattleServiceProxy, UseSecondPassword) →
//!   UseInventoryItemInQuest(CID, ItemClass): UseInventoryItemInQuestProcessor checks the class
//!   (UsableItemList), the play state and the player's death, turns a solo revive of a character
//!   at or below GoddessProtectionPersonalFreeLevelLimit into the free `cash_revive_newbiefree`,
//!   destroys one item (DestroyItem, QuestActionReward) unless free or an event feature is on and
//!   applies the item's UseConsumable MicroPlay effects (the revive reaches the host as
//!   ApplyMicroPlayEffects). A refusal answers nothing (FailMessage of an OkOrFail operation).
//! - DirectPurchaseCashShopItemMessage (CashShopServiceProxy, in a game not finished) →
//!   DirectPickUpByProductNo (BeginDirectPurchaseItem of the product's SalePrice, ResultingItems
//!   ProductID → 1) → GiveItem(ForceMail, CashShop) → UseInventoryItemInQuest of each class →
//!   DirectPurchaseCashShopItemResultMessage (true/Empty, or false with BeginPurchaseItemFail,
//!   GiveItemFail, UseInventoryItemInQuestFail). The NISMS billing is the laboratory cash balance
//!   (as the cash shop and the guild purchase): the debit, the item and an order row already
//!   picked up (remain 0) are one transaction. Not migrated: the Tir coin purchase (cashType 2,
//!   answered as its BuyItemUseTir failure), IsConsecutivePurchase, the cafe revives (no cafe type
//!   in the laboratory: refused as their constraint does), QuestInfo.IsHardcore (0 in every
//!   1.69 quest) and the GoddessProtection play log.
use super::{
    character_lobby::UserKey,
    minimum_assets::Assets,
    minimum_character::MinimumError,
    minimum_mission::{self as mission, Mission},
};
use crate::domain::{map_partition::OutgoingPacket, mission::MissionContents};
use sqlx::PgPool;

/// UseInventoryItemInQuestProcessor.UsableItemList.
const USABLE: [&str; 8] = [
    "cash_revive_solo",
    "cash_revive_solo_pccafe",
    "cash_revive_party",
    "cash_revive_newbiefree",
    "cash_revive_party_exchange",
    "cash_revive_solo_gift",
    "cash_revive_practice",
    "cash_revive_solo_homevip_kr",
];
const NEWBIE_FREE: &str = "cash_revive_newbiefree";
const PRACTICE: &str = "cash_revive_practice";
/// MicroPlayEffect operation of ApplyMicroPlayEffect(..., "UseConsumable").
const USE_CONSUMABLE: i32 = 1;
/// EventType.GiveItem / ActionType.CashShop / ItemLogType.GiveItem (as the cash shop pick-up).
const EVENT_GIVE_ITEM: i16 = 40;
const ACTION_CASH_SHOP: i16 = 25;
const LOG_GIVE: i16 = 2;

fn fail() -> MinimumError {
    MinimumError::Conflict
}

fn is_revive_solo(class: &str) -> bool {
    class.starts_with("cash_revive_solo") || class == NEWBIE_FREE || class == PRACTICE
}

/// The values UseInventoryItemInQuestProcessor reads besides the play.
#[derive(Clone, Copy, Debug)]
pub struct UseRules {
    /// FeatureMatrix GoddessProtectionPersonalFreeLevelLimit.
    pub free_level_limit: i32,
    /// E3_Event_2010 or Event_PAX_2011_enUS: nothing is destroyed.
    pub event: bool,
}

/// What UseInventoryItemInQuestProcessor reads of the play and the player.
#[derive(Clone, Copy, Debug)]
pub struct Play {
    /// PlayState.InGame (a finished quest is no longer in game).
    pub in_game: bool,
    pub alive: bool,
    pub practice: bool,
    pub level: i32,
}
impl Play {
    pub fn of(mission: &Mission) -> Self {
        Self {
            in_game: mission.in_game && !mission.completion.finished,
            alive: mission.alive,
            practice: mission.option.is_practice_mode,
            level: mission.member.level,
        }
    }
}

/// UseInventoryItemInQuestProcessor's checks: the class whose effects apply and whether one is
/// destroyed, or None when the operation fails.
pub fn revive_use(play: Play, item_class: &str, rules: UseRules) -> Option<(String, bool)> {
    if !USABLE.contains(&item_class) {
        return None;
    }
    let mut class = item_class.to_owned();
    let mut passed = play.in_game;
    if is_revive_solo(&class) && play.alive {
        passed = false;
    }
    // The party revive's loop tests the user's own Alive for every player.
    if class.starts_with("cash_revive_party") && play.alive {
        passed = false;
    }
    let practice = play.practice;
    let level = play.level;
    if matches!(
        class.as_str(),
        "cash_revive_solo" | "cash_revive_solo_pccafe" | "cash_revive_solo_homevip_kr"
    ) {
        if practice {
            class = PRACTICE.to_owned();
        } else if level <= rules.free_level_limit {
            class = NEWBIE_FREE.to_owned();
        }
    }
    if class == PRACTICE && !practice {
        passed = false;
    }
    if class == NEWBIE_FREE && level > rules.free_level_limit {
        passed = false;
    }
    // CafeType 1 (PC cafe) and 3/4 (home VIP): the laboratory has no cafe type.
    if class == "cash_revive_solo_pccafe" || class == "cash_revive_solo_homevip_kr" {
        passed = false;
    }
    if !passed {
        return None;
    }
    let destroy = class != NEWBIE_FREE && class != PRACTICE && !rules.event;
    Some((class, destroy))
}

/// UseInventoryItemInQuest: the item destroyed (unless free) and the effects applied. None when
/// it fails (nothing is sent to the client, as the original's FailMessage).
#[allow(clippy::too_many_arguments)]
pub async fn use_in_quest(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    contents: &MissionContents,
    state: &mut Mission,
    cid: i64,
    item_class: &str,
    rules: UseRules,
) -> Result<Option<Vec<OutgoingPacket>>, MinimumError> {
    let Some((class, destroy)) = revive_use(Play::of(state), item_class, rules) else {
        return Ok(None);
    };
    let mut packets = Vec::new();
    if destroy {
        match mission::destroy_consumable(pool, owner, assets, cid, &class).await {
            Ok(more) => packets.extend(more),
            // DestroyItem failed (none held): the operation fails before the effects.
            Err(MinimumError::Conflict) => return Ok(None),
            Err(e) => return Err(e),
        }
    }
    let caster = state.member.slot;
    packets.extend(mission::apply_effect(
        state,
        contents,
        caster,
        0,
        &class,
        USE_CONSUMABLE,
    )?);
    Ok(Some(packets))
}

/// DirectPickUpByProductNo and the GiveItem that follows.
#[derive(Debug)]
pub enum Paid {
    /// The product's ProductID (the class to use) and the inventory/mail packets.
    Bought {
        class: String,
        packets: Vec<OutgoingPacket>,
    },
    /// "No Cash Item": the original fails without BeginDirectPurchaseItem in the reason, so the
    /// proxy answers nothing.
    UnknownProduct,
    /// BeginDirectPurchaseItem failed (not enough cash).
    NotEnoughCash,
    /// GiveItem failed: the transaction rolls the debit back.
    GiveFailed,
}

fn utf16(text: &str) -> Vec<u8> {
    text.encode_utf16().flat_map(u16::to_le_bytes).collect()
}

/// One product bought and given (ForceMail): the debit of its SalePrice, the item (one per
/// product, as ResultingItems counts products) and the order row picked up at once.
#[allow(clippy::too_many_arguments)]
pub async fn direct_purchase(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    product_no: i32,
    entity_ids: Vec<i64>,
    log: super::minimum_item_logs::Context,
) -> Result<Paid, MinimumError> {
    let Some(product) = assets
        .cash_shop
        .as_ref()
        .and_then(|c| c.product(product_no))
    else {
        return Ok(Paid::UnknownProduct);
    };
    let Some(class) = product.element.product_id.clone().filter(|c| !c.is_empty()) else {
        return Ok(Paid::UnknownProduct);
    };
    let key = utf16(&class);
    if assets.stats_index.class(Some(&key)).is_none() {
        return Ok(Paid::GiveFailed);
    }
    let price = product.element.sale_price;
    let operation = super::minimum_item_logs::operation_journal(pool, log.flags).await;
    let journal = super::minimum_item_logs::named_journal(pool, log.flags, "GiveItem").await;
    let mut ids = entity_ids.into_iter();
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, owner, cid).await?;
    let debited: Option<i32> = sqlx::query_scalar(
        "UPDATE game_cash_balances SET balance=balance-$2 WHERE uid=$1 AND balance>=$2 RETURNING balance",
    )
    .bind(owner.uid)
    .bind(price)
    .fetch_optional(&mut *tx)
    .await?;
    if debited.is_none() {
        return Ok(Paid::NotEnoughCash);
    }
    sqlx::query("LOCK TABLE game_items,game_equippables IN SHARE ROW EXCLUSIVE MODE")
        .execute(&mut *tx)
        .await?;
    let give = [super::minimum_give::Request {
        class: &key,
        count: 1,
        bound: false,
        equipment: None,
        attributes: &crate::domain::item_attribute::EMPTY,
    }];
    let given = match super::minimum_give::apply_force_mail(
        &mut tx,
        owner,
        assets,
        cid,
        &[],
        &give,
        true,
        &mut || ids.next().ok_or_else(fail),
    )
    .await?
    {
        Ok(given) => given,
        Err(_) => return Ok(Paid::GiveFailed),
    };
    sqlx::query("INSERT INTO game_cash_orders(uid,cid,product_no,item_class_utf16,pieces,expire_days,remain_quantity,price) VALUES($1,$2,$3,$4,$5,$6,0,$7)")
        .bind(owner.uid)
        .bind(cid)
        .bind(product_no)
        .bind(&product.class_utf16)
        .bind(product.element.product_pieces)
        .bind(product.element.product_expire)
        .bind(price)
        .execute(&mut *tx)
        .await?;
    tx.commit().await?;
    super::minimum_item_logs::write_give(
        pool,
        cid,
        operation,
        EVENT_GIVE_ITEM,
        &given.applied,
        log,
    )
    .await;
    super::minimum_item_logs::write_requested_ledger(
        pool,
        cid,
        journal,
        LOG_GIVE,
        ACTION_CASH_SHOP,
        &key,
        1,
        log.flags,
    )
    .await;
    let mut packets = vec![mission::inventory_packet(given.applied.slots.clone())?];
    packets.extend(given.packets);
    Ok(Paid::Bought { class, packets })
}

#[cfg(test)]
mod tests {
    use super::*;

    const RULES: UseRules = UseRules {
        free_level_limit: 15,
        event: false,
    };
    const DEAD: Play = Play {
        in_game: true,
        alive: false,
        practice: false,
        level: 90,
    };

    fn used(play: Play, class: &str, rules: UseRules) -> Option<(String, bool)> {
        revive_use(play, class, rules)
    }

    #[test]
    fn a_dead_player_in_game_uses_and_spends_a_solo_revive() {
        assert_eq!(
            used(DEAD, "cash_revive_solo", RULES),
            Some(("cash_revive_solo".into(), true))
        );
        assert_eq!(
            used(DEAD, "cash_revive_solo_gift", RULES),
            Some(("cash_revive_solo_gift".into(), true))
        );
        assert_eq!(
            used(DEAD, "cash_revive_party", RULES),
            Some(("cash_revive_party".into(), true))
        );
    }

    #[test]
    fn alive_finished_or_unknown_classes_fail() {
        let alive = Play {
            alive: true,
            ..DEAD
        };
        assert_eq!(used(alive, "cash_revive_solo", RULES), None);
        assert_eq!(used(alive, "cash_revive_party", RULES), None);
        let finished = Play {
            in_game: false,
            ..DEAD
        };
        assert_eq!(used(finished, "cash_revive_solo", RULES), None);
        assert_eq!(used(DEAD, "life_potion_cash_lvl1", RULES), None);
        assert_eq!(used(DEAD, "", RULES), None);
    }

    #[test]
    fn low_levels_revive_free_and_practice_uses_its_own_class() {
        let newbie = Play { level: 15, ..DEAD };
        assert_eq!(
            used(newbie, "cash_revive_solo", RULES),
            Some((NEWBIE_FREE.into(), false))
        );
        assert_eq!(used(DEAD, NEWBIE_FREE, RULES), None);
        let practice = Play {
            practice: true,
            ..DEAD
        };
        assert_eq!(
            used(practice, "cash_revive_solo", RULES),
            Some((PRACTICE.into(), false))
        );
        assert_eq!(used(DEAD, PRACTICE, RULES), None);
    }

    #[test]
    fn cafe_revives_fail_and_events_spend_nothing() {
        assert_eq!(used(DEAD, "cash_revive_solo_pccafe", RULES), None);
        assert_eq!(used(DEAD, "cash_revive_solo_homevip_kr", RULES), None);
        let event = UseRules {
            event: true,
            ..RULES
        };
        assert_eq!(
            used(DEAD, "cash_revive_solo", event),
            Some(("cash_revive_solo".into(), false))
        );
    }
}
