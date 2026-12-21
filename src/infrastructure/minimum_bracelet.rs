//! RequestBraceletCombinationProcessor and RequestGemstoneRollbackProcessor for the selected
//! character (the General Store's Bracelet Crafting): the rules are `domain::bracelet`; this
//! reads the bracelet, the gemstone and the gold, takes the price and one gemstone by ID,
//! writes GS_<slot> and GEMSTONEINFO, binds the bracelet, and answers UpdateInventoryInfo
//! (and UpdateStat when the bracelet is worn) and BraceletCombinationResultMessage. The
//! rollback state (ItemOwner.BreaceletItemID and the previous element) lives with the
//! connection, as ItemOwner lives with the player entity.
use super::{
    character_lobby::UserKey, minimum_assets::Assets, minimum_character::MinimumError,
    minimum_give::Request,
};
use crate::{
    domain::{
        bracelet::{self, Element, Rollback},
        item_attribute::Attributes,
        item_colors::ColorRandom,
        map_partition::OutgoingPacket,
    },
    protocol::{
        DEFAULT_MAX_BODY,
        inventory::{
            self as wire, BraceletCombinationResult, Kind, Message, RequestBraceletCombination,
        },
        mission::StrDict,
    },
};
use sqlx::{PgPool, Postgres, Transaction};

/// EventType.RequestBraceletCombination, ItemLogType.DestroyItem/BraceletCombination and
/// ActionType.BraceletCombination_Success/BraceletChanging_Success.
const EVENT_REQUEST_BRACELET_COMBINATION: i16 = 87;
const LOG_DESTROY: i16 = 3;
const LOG_BRACELET_COMBINATION: i16 = 48;
const ACTION_COMBINATION_SUCCESS: i16 = 116;
const ACTION_CHANGING_SUCCESS: i16 = 118;

fn fail() -> MinimumError {
    MinimumError::Conflict
}

fn utf16(s: &str) -> Vec<u8> {
    s.encode_utf16().flat_map(u16::to_le_bytes).collect()
}

fn text(b: &[u8]) -> Result<String, MinimumError> {
    String::from_utf16(
        &b.as_chunks::<2>()
            .0
            .iter()
            .map(|v| u16::from_le_bytes(*v))
            .collect::<Vec<_>>(),
    )
    .map_err(|_| fail())
}

fn stat_dict(stat: Option<&[(&'static str, i32)]>) -> StrDict<i32> {
    StrDict(stat.map(|s| s.iter().map(|(n, v)| ((*n).to_owned(), *v)).collect()))
}

/// SendResultMessage(braceletItemID, gemstoneID, code, previousStat, newStat).
fn result_packet(
    bracelet_id: i64,
    gemstone_id: i64,
    code: i32,
    previous: Option<&[(&'static str, i32)]>,
    new: Option<&[(&'static str, i32)]>,
) -> Result<OutgoingPacket, MinimumError> {
    Ok(OutgoingPacket {
        category: Kind::BraceletCombinationResult.category(),
        body: wire::encode(
            Kind::BraceletCombinationResult,
            Some(&Message::BraceletCombinationResult(
                BraceletCombinationResult {
                    bracelet_item_id: bracelet_id,
                    gemstone_item_id: gemstone_id,
                    result_code: code,
                    result_message: Some(bracelet::result_name(code).to_owned()),
                    previous_stat: stat_dict(previous),
                    new_stat: stat_dict(new),
                },
            )),
            DEFAULT_MAX_BODY,
        )
        .map_err(|_| fail())?
        .to_vec(),
    })
}

fn update_inventory(
    slots: Vec<Option<crate::protocol::inventory::Slot>>,
) -> Result<OutgoingPacket, MinimumError> {
    Ok(OutgoingPacket {
        category: Kind::UpdateInventoryInfo.category(),
        body: wire::encode(
            Kind::UpdateInventoryInfo,
            Some(&Message::UpdateInventoryInfo(Some(slots))),
            DEFAULT_MAX_BODY,
        )
        .map_err(|_| fail())?
        .to_vec(),
    })
}

/// Owner.GetItem(id): the owner's item outside the RestoreStorage, with its attributes.
async fn held(
    tx: &mut Transaction<'_, Postgres>,
    cid: i64,
    id: i64,
) -> Result<Option<(String, i32, Attributes)>, MinimumError> {
    let row: Option<(Vec<u8>, i32)> = sqlx::query_as(
        "SELECT item_class_utf16,count FROM game_items WHERE id=$1 AND owner_id=$2 AND collection<>102",
    )
    .bind(id)
    .bind(cid)
    .fetch_optional(&mut **tx)
    .await?;
    let Some((class, count)) = row else {
        return Ok(None);
    };
    let attributes = super::minimum_inventory::load_attributes(tx, &[id])
        .await?
        .remove(&id)
        .unwrap_or_default();
    Ok(Some((text(&class)?, count, attributes)))
}

fn elements(attributes: &Attributes) -> Vec<Element> {
    attributes
        .as_slice()
        .iter()
        .map(|a| Element {
            name: a.name.clone(),
            value: a.value.clone(),
            arg: a.arg,
            arg2: a.arg2,
        })
        .collect()
}

/// The owned, connected character's transaction with the item tables locked.
async fn begin<'a>(
    pool: &'a PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
) -> Result<Transaction<'a, Postgres>, MinimumError> {
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, owner, cid).await?;
    let connected: bool =
        sqlx::query_scalar("SELECT is_connected FROM game_character_info WHERE id=$1")
            .bind(cid)
            .fetch_one(&mut *tx)
            .await?;
    if !connected {
        return Err(fail());
    }
    sqlx::query("LOCK TABLE game_items,game_equippables IN SHARE ROW EXCLUSIVE MODE")
        .execute(&mut *tx)
        .await?;
    super::minimum_inventory::snapshot_with_equipment(&mut tx, owner, assets, cid, None).await?;
    Ok(tx)
}

/// GS_<slot> and GEMSTONEINFO of the bracelet, its slot row, and UpdateStat when worn.
#[allow(clippy::too_many_arguments)]
async fn write_bracelet(
    tx: &mut Transaction<'_, Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    item: i64,
    stat: &Element,
    gemstone_info: &str,
    slots: &mut Vec<Option<crate::protocol::inventory::Slot>>,
) -> Result<Option<OutgoingPacket>, MinimumError> {
    let arithmetic = assets.item_arithmetic.ok_or_else(fail)?;
    let current = super::minimum_inventory::load_attributes(tx, &[item])
        .await?
        .remove(&item)
        .unwrap_or_default();
    super::minimum_enhance::set_attribute_args(
        tx,
        item,
        &current,
        &stat.name,
        Some(&stat.value),
        stat.arg,
        stat.arg2,
    )
    .await?;
    super::minimum_enhance::set_attribute_args(
        tx,
        item,
        &current,
        bracelet::GEMSTONE_INFO,
        Some(gemstone_info),
        0,
        0,
    )
    .await?;
    slots.push(Some(
        super::minimum_enhance::slot_of(tx, owner, assets, cid, item).await?,
    ));
    let equipped: Option<i16> = sqlx::query_scalar("SELECT part FROM game_equippables WHERE id=$1")
        .bind(item)
        .fetch_optional(&mut **tx)
        .await?
        .flatten();
    Ok(match equipped {
        Some(_) => Some(
            super::minimum_selection::update_stat(tx, owner, assets, cid, arithmetic)
                .await?
                .0,
        ),
        None => None,
    })
}

/// The packets to send and the rollback state the request leaves (`None`: unchanged).
pub struct Combined {
    pub packets: Vec<OutgoingPacket>,
    pub rollback: Option<Rollback>,
}

pub async fn combine(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    request: &RequestBraceletCombination,
    entity_ids: Vec<i64>,
    log: super::minimum_item_logs::Context,
) -> Result<Combined, MinimumError> {
    let contents = assets.enhance.as_ref().ok_or_else(fail)?;
    let (bracelet_id, gemstone_id) = (request.bracelet_item_id, request.gemstone_item_id);
    let mut tx = begin(pool, owner, assets, cid).await?;
    let bracelet_item = held(&mut tx, cid, bracelet_id).await?;
    let gemstone_item = held(&mut tx, cid, gemstone_id).await?;
    let gold_class = assets.inventory.gold_class().to_vec();
    let gold: i64 = sqlx::query_scalar(
        "SELECT COALESCE(sum(count),0)::BIGINT FROM game_items WHERE owner_id=$1 AND item_class_utf16=$2 AND collection<>102",
    )
    .bind(cid)
    .bind(&gold_class)
    .fetch_one(&mut *tx)
    .await?;
    let bracelet_elements = bracelet_item.as_ref().map(|(_, _, a)| elements(a));
    let spec = |class: &str| contents.combine().variable_stat(class).map(str::to_owned);
    // new Random((int)DateTime.Now.Ticks).
    let ticks = super::lab_clock::utc_now().map_err(|_| fail())?.ticks();
    let mut random = ColorRandom::from_seed(ticks as i32);
    let decision = bracelet::combine(
        contents.bracelet(),
        &spec,
        &bracelet::Request {
            bracelet_id,
            gemstone_id,
            slot: request.gemstone_index,
            is_changing: request.is_changing,
            bracelet: bracelet_item
                .as_ref()
                .zip(bracelet_elements.as_deref())
                .map(|((class, ..), e)| (class.as_str(), e)),
            gemstone: gemstone_item.as_ref().map(|(class, ..)| class.as_str()),
            gold,
        },
        &mut || random.next_double(),
    );
    let rollback = decision.rollback;
    let done = match decision.result {
        Ok(done) => done,
        Err(None) => {
            return Ok(Combined {
                packets: Vec::new(),
                rollback,
            });
        }
        Err(Some(code)) => {
            return Ok(Combined {
                packets: vec![result_packet(bracelet_id, gemstone_id, code, None, None)?],
                rollback,
            });
        }
    };
    let refused = |code| -> Result<Combined, MinimumError> {
        Ok(Combined {
            packets: vec![result_packet(bracelet_id, gemstone_id, code, None, None)?],
            rollback: rollback.clone(),
        })
    };
    let journal = super::minimum_item_logs::named_journal(
        pool,
        log.flags,
        if request.is_changing {
            "BraceletCombination_Changing"
        } else {
            "BraceletCombination_Combination"
        },
    )
    .await;
    // DestroyItem(gold price, the gemstone by ID 1).
    let empty = Attributes::default();
    let destroys = [Request {
        class: &gold_class,
        count: done.price,
        bound: false,
        equipment: None,
        attributes: &empty,
    }];
    let mut ids = entity_ids.into_iter();
    let mut next_id = || ids.next().ok_or_else(fail);
    let applied =
        match super::minimum_give::apply(&mut tx, owner, assets, cid, &destroys, &[], &mut next_id)
            .await?
        {
            Ok(a) => a,
            Err(_) => return refused(bracelet::DESTROY_ITEM_FAIL),
        };
    let mut slots = applied.slots.clone();
    let Some((gemstone_class, gemstone_count, _)) = &gemstone_item else {
        return Err(fail());
    };
    if *gemstone_count <= 1 {
        if *gemstone_count < 1 {
            return refused(bracelet::DESTROY_ITEM_FAIL);
        }
        super::minimum_enhance::delete_item(&mut tx, cid, gemstone_id).await?;
        slots.push(Some(super::minimum_move::deleted_slot(gemstone_id)));
    } else {
        sqlx::query("UPDATE game_items SET count=count-1 WHERE id=$1 AND owner_id=$2")
            .bind(gemstone_id)
            .bind(cid)
            .execute(&mut *tx)
            .await?;
        slots.push(Some(
            super::minimum_enhance::slot_of(&mut tx, owner, assets, cid, gemstone_id).await?,
        ));
    }
    // braceletItem.IsCharacterBinded = true.
    sqlx::query("UPDATE game_items SET tradable=false WHERE id=$1 AND owner_id=$2")
        .bind(bracelet_id)
        .bind(cid)
        .execute(&mut *tx)
        .await?;
    let update_stat = write_bracelet(
        &mut tx,
        owner,
        assets,
        cid,
        bracelet_id,
        &done.stat,
        &done.gemstone_info,
        &mut slots,
    )
    .await?;
    tx.commit().await?;
    let action = if request.is_changing {
        ACTION_CHANGING_SUCCESS
    } else {
        ACTION_COMBINATION_SUCCESS
    };
    super::minimum_item_logs::write_give(
        pool,
        cid,
        journal,
        EVENT_REQUEST_BRACELET_COMBINATION,
        &applied,
        log,
    )
    .await;
    super::minimum_item_logs::write_requested_ledger(
        pool,
        cid,
        journal,
        LOG_DESTROY,
        action,
        &utf16(gemstone_class),
        1,
        log.flags,
    )
    .await;
    if let Some((class, ..)) = &bracelet_item {
        super::minimum_item_logs::write_requested_ledger(
            pool,
            cid,
            journal,
            LOG_BRACELET_COMBINATION,
            action,
            &utf16(class),
            1,
            log.flags,
        )
        .await;
    }
    let mut packets = vec![update_inventory(slots)?];
    packets.extend(update_stat);
    packets.push(result_packet(
        bracelet_id,
        gemstone_id,
        done.code,
        done.previous_stat.as_deref(),
        Some(&done.new_stat),
    )?);
    Ok(Combined { packets, rollback })
}

/// The packets to send and whether the rollback state is spent.
pub struct RolledBack {
    pub packets: Vec<OutgoingPacket>,
    pub clear: bool,
}

pub async fn rollback(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    bracelet_id: i64,
    state: Option<&Rollback>,
) -> Result<RolledBack, MinimumError> {
    let mut tx = begin(pool, owner, assets, cid).await?;
    let held_bracelet = match state {
        Some(s) => held(&mut tx, cid, s.bracelet_id).await?.is_some(),
        None => false,
    };
    let (element, gemstone_info) = match bracelet::rollback(state, bracelet_id, held_bracelet) {
        Ok(v) => v,
        Err(None) => {
            return Ok(RolledBack {
                packets: Vec::new(),
                clear: false,
            });
        }
        Err(Some(code)) => {
            return Ok(RolledBack {
                packets: vec![result_packet(bracelet_id, -1, code, None, None)?],
                clear: false,
            });
        }
    };
    let mut slots = Vec::new();
    let update_stat = write_bracelet(
        &mut tx,
        owner,
        assets,
        cid,
        bracelet_id,
        &element,
        &gemstone_info,
        &mut slots,
    )
    .await?;
    tx.commit().await?;
    let mut packets = vec![update_inventory(slots)?];
    packets.extend(update_stat);
    packets.push(result_packet(
        bracelet_id,
        -1,
        bracelet::CHANGING_SUCCESS_ROLLBACK,
        None,
        None,
    )?);
    Ok(RolledBack {
        packets,
        clear: true,
    })
}
