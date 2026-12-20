//! RequestItemCombinationProcessor / ItemCombinationSession for the selected character
//! (docs/future/combine-craft.md, CC4): the rules are `domain::combine_craft::combine`; this
//! reads the requested part items and the gold, gives the combined item (COMBINATION and
//! PS_<k>, unbound, mailed when the bag is full), takes the gold and the part items by ID,
//! and answers UpdateInventoryInfo and ItemCombinationResultMessage. ItemServiceProxy
//! forwards the request only with FeatureMatrix CombineCraft; a null class or part list
//! throws inside the session's try (CombinationError_System, no message).
use super::{
    character_lobby::UserKey, minimum_assets::Assets, minimum_character::MinimumError,
    minimum_give::Request,
};
use crate::{
    domain::{
        combine_craft::{self, HeldPart},
        give_item::GiveError,
        item_attribute::{self, Attributes},
        map_partition::OutgoingPacket,
    },
    protocol::{
        DEFAULT_MAX_BODY,
        inventory::{self as wire, ItemCombinationResult, Kind, Message, RequestItemCombination},
    },
};
use sqlx::PgPool;

/// EventType.RequestItemCombination, ItemLogType.DestroyItem/Combine_Item and
/// ActionType.Combine_Item.
const EVENT_REQUEST_ITEM_COMBINATION: i16 = 90;
const LOG_DESTROY: i16 = 3;
const LOG_COMBINE_ITEM: i16 = 52;
const ACTION_COMBINE_ITEM: i16 = 145;
/// AttributeClass.PartsMaxCount bounds a sane request.
const MAX_REQUESTED_PARTS: usize = 16;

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

fn result_packet(
    code: i32,
    item_class: &str,
    colors: [i32; 3],
) -> Result<OutgoingPacket, MinimumError> {
    Ok(OutgoingPacket {
        category: Kind::ItemCombinationResult.category(),
        body: wire::encode(
            Kind::ItemCombinationResult,
            Some(&Message::ItemCombinationResult(ItemCombinationResult {
                result_code: code,
                result_message: Some(combine_craft::result_name(code).to_owned()),
                item_class: Some(item_class.to_owned()),
                color1: colors[0],
                color2: colors[1],
                color3: colors[2],
            })),
            DEFAULT_MAX_BODY,
        )
        .map_err(|_| fail())?
        .to_vec(),
    })
}

/// The error answer: ItemCombinationResultMessage(code, name) ("" and -1 colors).
fn refused(code: i32) -> Result<Vec<OutgoingPacket>, MinimumError> {
    Ok(vec![result_packet(code, "", [-1; 3])?])
}

/// One requested part as stored: class, count and its attributes.
struct Stored {
    class: String,
    count: i32,
    attributes: Attributes,
}

#[allow(clippy::too_many_arguments)]
pub async fn combine(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    request: &RequestItemCombination,
    entity_ids: Vec<i64>,
    log: super::minimum_item_logs::Context,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let contents = assets.enhance.as_ref().ok_or_else(fail)?;
    let policy = contents.policy().ok_or_else(fail)?;
    if !policy
        .is_enabled(Some("CombineCraft"))
        .map_err(|_| fail())?
    {
        return Ok(Vec::new());
    }
    let (Some(class), Some(ids)) = (
        request.combined_item_class.as_deref(),
        request.parts_id_list.as_deref(),
    ) else {
        return Ok(Vec::new());
    };
    if ids.len() > MAX_REQUESTED_PARTS {
        return Ok(Vec::new());
    }
    let journal = super::minimum_item_logs::named_journal(pool, log.flags, "ItemCombination").await;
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
    // Owner.GetItem(partsID): the owner's items outside the RestoreStorage.
    let mut stored: Vec<Option<Stored>> = Vec::new();
    for id in ids {
        let row: Option<(Vec<u8>, i32)> = sqlx::query_as(
            "SELECT item_class_utf16,count FROM game_items WHERE id=$1 AND owner_id=$2 AND collection<>102",
        )
        .bind(id)
        .bind(cid)
        .fetch_optional(&mut *tx)
        .await?;
        stored.push(match row {
            None => None,
            Some((class, count)) => Some(Stored {
                class: text(&class)?,
                count,
                attributes: super::minimum_inventory::load_attributes(&mut tx, &[*id])
                    .await?
                    .remove(id)
                    .unwrap_or_default(),
            }),
        });
    }
    let gold_class = assets.inventory.gold_class().to_vec();
    let gold: i64 = sqlx::query_scalar(
        "SELECT COALESCE(sum(count),0)::BIGINT FROM game_items WHERE owner_id=$1 AND item_class_utf16=$2 AND collection<>102",
    )
    .bind(cid)
    .bind(&gold_class)
    .fetch_one(&mut *tx)
    .await?;
    let held: Vec<Option<HeldPart<'_>>> = stored
        .iter()
        .map(|s| {
            s.as_ref().map(|s| HeldPart {
                class: &s.class,
                variable_stat: s
                    .attributes
                    .get("VARIABLESTAT")
                    .map(|a| (a.value.as_str(), a.arg)),
            })
        })
        .collect();
    let combination = match combine_craft::combine(contents.combine(), class, &held, gold) {
        Ok(c) => c,
        Err(code) => return refused(code),
    };
    // A part stack of several items is not something the game makes (MaxStack 1).
    if stored.iter().flatten().any(|s| s.count != 1) {
        return Err(fail());
    }
    let attributes = Attributes::new(
        combination
            .attributes
            .iter()
            .map(|(n, v, a, a2)| {
                item_attribute::Attribute::from_stored(n.as_bytes(), v.as_bytes(), *a, *a2)
            })
            .collect::<Result<Vec<_>, _>>()
            .map_err(|_| fail())?,
    )
    .map_err(|_| fail())?;
    let combined = utf16(&combination.item_class);
    let empty = Attributes::default();
    let gold_rows: Vec<Request<'_>> = if combination.price > 0 {
        vec![Request {
            class: &gold_class,
            count: combination.price,
            bound: false,
            equipment: None,
            attributes: &empty,
        }]
    } else {
        Vec::new()
    };
    let gives = [Request {
        class: &combined,
        count: 1,
        bound: false,
        equipment: None,
        attributes: &attributes,
    }];
    let mut ids = entity_ids.into_iter();
    let mut next_id = || ids.next().ok_or_else(fail);
    // GiveItem (NoEmptySlot/UniqueConstraint mail the item), then DestroyItem(gold, parts).
    let given = match super::minimum_give::apply_force_mail(
        &mut tx,
        owner,
        assets,
        cid,
        &gold_rows,
        &gives,
        true,
        &mut next_id,
    )
    .await?
    {
        Ok(given) => given,
        Err(GiveError::NotEnoughItem) => return refused(combine_craft::DESTROY_FAIL),
        Err(_) => return refused(combine_craft::CREATE_ITEM_FAIL),
    };
    let mut slots = given.applied.slots.clone();
    for id in ids_of(request) {
        super::minimum_enhance::delete_item(&mut tx, cid, id).await?;
        slots.push(Some(super::minimum_move::deleted_slot(id)));
    }
    let colors = given
        .applied
        .created
        .first()
        .or_else(|| given.applied.system.first())
        .map(|i| i.colors);
    tx.commit().await?;
    super::minimum_item_logs::write_give(
        pool,
        cid,
        journal,
        EVENT_REQUEST_ITEM_COMBINATION,
        &given.applied,
        log,
    )
    .await;
    for s in stored.iter().flatten() {
        super::minimum_item_logs::write_requested_ledger(
            pool,
            cid,
            journal,
            LOG_DESTROY,
            ACTION_COMBINE_ITEM,
            &utf16(&s.class),
            1,
            log.flags,
        )
        .await;
    }
    super::minimum_item_logs::write_requested_ledger(
        pool,
        cid,
        journal,
        LOG_COMBINE_ITEM,
        ACTION_COMBINE_ITEM,
        &combined,
        1,
        log.flags,
    )
    .await;
    let mut packets = vec![OutgoingPacket {
        category: Kind::UpdateInventoryInfo.category(),
        body: wire::encode(
            Kind::UpdateInventoryInfo,
            Some(&Message::UpdateInventoryInfo(Some(slots))),
            DEFAULT_MAX_BODY,
        )
        .map_err(|_| fail())?
        .to_vec(),
    }];
    packets.extend(given.packets);
    // SendResultMessage(success, item.ItemClass, colors); without an item, the short form.
    packets.push(match colors {
        Some(colors) => result_packet(
            combine_craft::COMBINATION_SUCCESS,
            &combination.item_class,
            colors,
        )?,
        None => result_packet(combine_craft::COMBINATION_SUCCESS, "", [-1; 3])?,
    });
    Ok(packets)
}

fn ids_of(request: &RequestItemCombination) -> Vec<i64> {
    request.parts_id_list.clone().unwrap_or_default()
}
