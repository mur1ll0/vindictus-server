//! ItemOwner.ProcessItemRequest for the selected character: plans with domain::give_item,
//! applies VirtualModifyItem/VirtualCreateItem in the caller's transaction and returns the
//! Sync slot diff. Gold keeps its count checksum. `apply_force_mail` is ItemImpl.GiveItem
//! with FailMethodEnum.ForceMail: the leftovers become system items mailed by
//! SendGiveItemFailMail in the same transaction.
use super::{
    character_lobby::UserKey, minimum_assets::Assets, minimum_character::MinimumError,
    minimum_item_logs::NumChange,
};
use crate::{
    domain::{
        give_item::{self, ClassInfo, Destroy, Give, GiveError, Held, Inventory, Leftover, Plan},
        initial_inventory::{self, gold_checksum},
        item_attribute::{self, Attributes, StackKeys},
        item_location::ItemLocation,
    },
    protocol::inventory::Slot,
};
use sqlx::{Postgres, Transaction};

/// One ItemClass (UTF-16LE) and count; IsCharacterBinded false as GiveItem(string, int).
pub struct Request<'a> {
    pub class: &'a [u8],
    pub count: i32,
    /// GiveItemRequest IsCharacterBinded (ignored for destroy requests).
    pub bound: bool,
    /// ItemRequestProperty colors and durability of an existing equipment (buyback);
    /// None draws material colors with full durability.
    pub equipment: Option<Equipment>,
    /// ItemRequestProperty.Attribute (ItemClassEx attributes or a sold item's clone).
    pub attributes: &'a Attributes,
}
/// Equippable fields kept by Item.ToRequestInfo.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Equipment {
    pub colors: [i32; 3],
    pub reduced: i32,
    pub bonus: i32,
}
/// Item created by MakeItem, for LogManager CreateItem records.
pub struct CreatedItem {
    pub id: i64,
    pub class_utf16: Vec<u8>,
    pub count: i32,
    pub colors: [i32; 3],
    pub reduced: i32,
    pub bonus: i32,
}
pub struct Applied {
    /// UpdateInventoryInfo diff: modified items (deleted as empty SlotInfo), then created.
    pub slots: Vec<Option<Slot>>,
    pub changes: Vec<NumChange>,
    pub created: Vec<CreatedItem>,
    /// MakeSystemItems of the leftovers (owner NULL, null location); only `apply_leftover`.
    pub system: Vec<CreatedItem>,
    /// The merged ItemOperationResult of `apply_leftover` (NoEmptySlot/UniqueConstraint).
    pub failure: Option<GiveError>,
}
#[derive(sqlx::FromRow)]
struct Row {
    id: i64,
    item_class_utf16: Vec<u8>,
    count: i32,
    collection: i16,
    slot: i32,
    tradable: bool,
    expire_ticks: Option<i64>,
}

fn units(class: &[u8]) -> Vec<u16> {
    class
        .as_chunks::<2>()
        .0
        .iter()
        .map(|b| u16::from_le_bytes(*b))
        .collect()
}

/// Effective ItemClassInfo of a request; unknown classes are InvalidItemClass.
pub(super) fn class_info(assets: &Assets, class: &[u8]) -> Result<Option<ClassInfo>, MinimumError> {
    let Some(indexed) = assets.stats_index.class(Some(class)) else {
        return Ok(None);
    };
    let economy = assets
        .economy
        .as_ref()
        .and_then(|e| e.get(indexed.source_index))
        .ok_or(MinimumError::Conflict)?;
    let tircoin = assets
        .catalog
        .policy
        .is_enabled(Some("ingame_cashshop_tircoin_system"))?
        && assets.inventory.contains_tircoin(class);
    Ok(Some(ClassInfo {
        class: class.to_vec(),
        max_stack: indexed.max_stack,
        storage: indexed.storage,
        unique: economy.unique,
        equippable: indexed.equippable,
        expire_in: economy.expire_in,
        tircoin,
    }))
}

/// Caller holds the owned-character transaction; this locks the item tables for
/// writing and validates the inventory profile before planning.
pub(super) async fn apply(
    tx: &mut Transaction<'_, Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    destroys: &[Request<'_>],
    gives: &[Request<'_>],
    ids: &mut (dyn FnMut() -> Result<i64, MinimumError> + Send),
) -> Result<Result<Applied, GiveError>, MinimumError> {
    apply_with(
        tx,
        owner,
        assets,
        cid,
        destroys,
        gives,
        &[],
        ids,
        true,
        false,
    )
    .await
}
/// `apply` with the ExpireDateTime each request carries (Item.ToRequestInfo of a system
/// item): `Some` keeps that expiry instead of the class ExpireIn.
#[allow(clippy::too_many_arguments)]
pub(super) async fn apply_expiring(
    tx: &mut Transaction<'_, Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    gives: &[Request<'_>],
    expiries: &[Option<i64>],
    item_impl: bool,
    ids: &mut (dyn FnMut() -> Result<i64, MinimumError> + Send),
) -> Result<Result<Applied, GiveError>, MinimumError> {
    apply_with(
        tx,
        owner,
        assets,
        cid,
        &[],
        gives,
        expiries,
        ids,
        item_impl,
        false,
    )
    .await
}
/// ProcessItemRequest(..., out systemItem): NoEmptySlot and UniqueConstraint apply the bound
/// part and return the leftovers as system items (`Applied::system`, `Applied::failure`).
#[allow(clippy::too_many_arguments)]
pub(super) async fn apply_leftover(
    tx: &mut Transaction<'_, Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    destroys: &[Request<'_>],
    gives: &[Request<'_>],
    item_impl: bool,
    ids: &mut (dyn FnMut() -> Result<i64, MinimumError> + Send),
) -> Result<Result<Applied, GiveError>, MinimumError> {
    apply_with(
        tx,
        owner,
        assets,
        cid,
        destroys,
        gives,
        &[],
        ids,
        item_impl,
        true,
    )
    .await
}
/// ItemImpl.GiveItem(FailMethodEnum.ForceMail): what was given and what was mailed.
pub struct ForceMailed {
    pub applied: Applied,
    /// GiveItem.ResultEnum: Success (0), Mailed_UniqueViolation (1), Mailed_NoEmptySlot (2).
    pub result: u8,
    /// SendGiveItemFailMail: GameUI_Heroes_GiveFailMail_Success_Console per mailed item.
    pub packets: Vec<crate::domain::map_partition::OutgoingPacket>,
    pub mails: Vec<i64>,
}
/// ItemImpl.GiveItem with ForceMail (ItemTransactionScope "ItemGive_ForceMail"): the
/// leftovers of a full inventory or a unique class go to the owner's mailbox as
/// DungeonItemMail, one mail per system item, in the caller's transaction. Other failures
/// give nothing.
#[allow(clippy::too_many_arguments)]
pub(super) async fn apply_force_mail(
    tx: &mut Transaction<'_, Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    destroys: &[Request<'_>],
    gives: &[Request<'_>],
    item_impl: bool,
    ids: &mut (dyn FnMut() -> Result<i64, MinimumError> + Send),
) -> Result<Result<ForceMailed, GiveError>, MinimumError> {
    let applied =
        match apply_leftover(tx, owner, assets, cid, destroys, gives, item_impl, ids).await? {
            Ok(a) => a,
            Err(e) => return Ok(Err(e)),
        };
    let result = match applied.failure {
        None => 0,
        Some(GiveError::UniqueConstraint) => 1,
        Some(_) => 2,
    };
    let mut packets = Vec::new();
    let mut mails = Vec::new();
    for item in &applied.system {
        let mail = super::minimum_mail::send_give_fail_mail(tx, assets, cid, item.id).await?;
        mails.push(mail);
        packets.push(super::minimum_shop::system_message(
            super::minimum_shop::SYSTEM,
            "GameUI_Heroes_GiveFailMail_Success_Console",
            &[
                String::from_utf16_lossy(&units(&item.class_utf16)),
                item.count.to_string(),
            ],
        )?);
    }
    if !mails.is_empty() {
        super::minimum_mail::notice(cid);
    }
    Ok(Ok(ForceMailed {
        applied,
        result,
        packets,
        mails,
    }))
}

/// `apply` for ItemOwner.CraftItem callers: equippable "_lvlN" classes are given as they
/// are (only ItemImpl.GiveItem converts them).
pub(super) async fn apply_craft(
    tx: &mut Transaction<'_, Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    destroys: &[Request<'_>],
    gives: &[Request<'_>],
    ids: &mut (dyn FnMut() -> Result<i64, MinimumError> + Send),
) -> Result<Result<Applied, GiveError>, MinimumError> {
    apply_with(
        tx,
        owner,
        assets,
        cid,
        destroys,
        gives,
        &[],
        ids,
        false,
        false,
    )
    .await
}

#[allow(clippy::too_many_arguments)]
async fn apply_with(
    tx: &mut Transaction<'_, Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    destroys: &[Request<'_>],
    gives: &[Request<'_>],
    expiries: &[Option<i64>],
    ids: &mut (dyn FnMut() -> Result<i64, MinimumError> + Send),
    item_impl: bool,
    leftover: bool,
) -> Result<Result<Applied, GiveError>, MinimumError> {
    if destroys.len() + gives.len() > 256 || !(expiries.is_empty() || expiries.len() == gives.len())
    {
        return Err(MinimumError::Conflict);
    }
    // ItemRequestProperty.Build_Common: a part requested without VARIABLESTAT gets one, a
    // bracelet without GEMSTONEINFO its gemstone slots.
    let rolled = gives
        .iter()
        .map(|g| {
            let variable = with_variable_stat(assets, g.class, g.attributes)?;
            let base = variable.as_ref().unwrap_or(g.attributes);
            Ok(with_gemstone_info(assets, g.class, base)?.or(variable))
        })
        .collect::<Result<Vec<_>, MinimumError>>()?;
    let rolled_gives: Vec<Request<'_>> = gives
        .iter()
        .zip(&rolled)
        .map(|(g, r)| Request {
            class: g.class,
            count: g.count,
            bound: g.bound,
            equipment: g.equipment,
            attributes: r.as_ref().unwrap_or(g.attributes),
        })
        .collect();
    // Laboratory rule (BR1c): a bracelet request without GEMSTONEINFO rolls its slots for
    // every item it creates (the source builds one ItemRequestProperty per request, so ten
    // bracelets of one GiveItem share one roll); the requests that came with slots keep them.
    let fresh_slots: Vec<bool> = gives
        .iter()
        .zip(&rolled)
        .map(|(g, r)| {
            !g.attributes
                .as_slice()
                .iter()
                .any(|a| a.name.contains(crate::domain::bracelet::GEMSTONE_INFO))
                && r.as_ref().is_some_and(|r| {
                    r.as_slice()
                        .iter()
                        .any(|a| a.name == crate::domain::bracelet::GEMSTONE_INFO)
                })
        })
        .collect();
    let gives = &rolled_gives[..];
    sqlx::query("LOCK TABLE game_items,game_equippables IN SHARE ROW EXCLUSIVE MODE")
        .execute(&mut **tx)
        .await?;
    super::minimum_inventory::snapshot_with_equipment(tx, owner, assets, cid, None).await?;
    let rows: Vec<Row> = sqlx::query_as(
        // ItemStorage.ItemClassDict leaves out the RestoreStorage.
        "SELECT id,item_class_utf16,count,collection,slot,tradable,expire_ticks FROM game_items WHERE owner_id=$1 AND collection<>102 ORDER BY id LIMIT 4097",
    )
    .bind(cid)
    .fetch_all(&mut **tx)
    .await?;
    let held_ids: Vec<i64> = rows.iter().map(|r| r.id).collect();
    let attributes = super::minimum_inventory::load_attributes(tx, &held_ids).await?;
    let mut keys = StackKeys::default();
    // ItemRequestProperty.Build_Attribute_Expire/MinUpTime turn these into
    // ExpireDateTime and a formatted UtcNow, which this profile does not port.
    if gives.iter().any(|g| {
        g.attributes.get(item_attribute::EXPIRE).is_some()
            || g.attributes.get(item_attribute::MIN_UPTIME).is_some()
    }) {
        return Ok(Err(GiveError::Unsupported));
    }
    let held = rows
        .iter()
        .map(|r| {
            Ok((
                r.item_class_utf16.clone(),
                Held {
                    id: r.id,
                    count: r.count,
                    location: ItemLocation {
                        collection: u8::try_from(r.collection)
                            .map_err(|_| MinimumError::Conflict)?,
                        slot: r.slot,
                    },
                    bound: !r.tradable,
                    expires: r.expire_ticks.is_some(),
                    attributes: attributes.get(&r.id).map_or(0, |a| keys.intern(a)),
                },
            ))
        })
        .collect::<Result<Vec<_>, MinimumError>>()?;
    let mut infos = Vec::with_capacity(destroys.len() + gives.len());
    for r in destroys.iter().chain(gives) {
        match class_info(assets, r.class)? {
            Some(info) => infos.push(info),
            None => return Ok(Err(GiveError::InvalidItemClass)),
        }
    }
    let (maximum_durability, bundle_exceed) = assets.inventory.limits()?;
    let story_tab = assets
        .catalog
        .policy
        .is_enabled(Some("StoryTabInInventory"))?;
    let (destroy_infos, give_infos) = infos.split_at(destroys.len());
    // Equipment attributes must have a migrated Item.Stat; enchant conditions read the
    // owner (enchant scrolls are EquipItemInfo classes too).
    let owner_context = super::minimum_item_stat::context(tx, cid).await?;
    for (g, info) in gives.iter().zip(give_infos) {
        if info.equippable
            && !g.attributes.is_empty()
            && super::minimum_item_stat::equipment_with(
                assets,
                g.class,
                g.attributes,
                Some(&owner_context),
            )
            .is_err()
        {
            return Ok(Err(GiveError::Unsupported));
        }
    }
    let destroy_requests: Vec<Destroy<'_>> = destroys
        .iter()
        .zip(destroy_infos)
        .map(|(r, class)| Destroy {
            class,
            count: r.count,
        })
        .collect();
    let give_requests: Vec<Give<'_>> = gives
        .iter()
        .zip(give_infos)
        .map(|(r, class)| Give {
            class,
            count: r.count,
            bound: r.bound,
            attributes: keys.intern(r.attributes),
        })
        .collect();
    let bags: Vec<u8> = super::minimum_inventory::bags(tx, cid)
        .await?
        .into_iter()
        .map(|b| u8::try_from(b).map_err(|_| MinimumError::Conflict))
        .collect::<Result<_, _>>()?;
    let inventory = Inventory {
        items: &held,
        bags: &bags,
        bundle_exceed,
        story_tab,
        item_impl,
    };
    let partial = if leftover {
        give_item::plan_leftover(&inventory, &destroy_requests, &give_requests)
    } else {
        give_item::plan(&inventory, &destroy_requests, &give_requests).map(|plan| {
            give_item::Partial {
                plan,
                ..Default::default()
            }
        })
    };
    let partial = match partial {
        Ok(p) => p,
        Err(e) => return Ok(Err(e)),
    };
    let properties: Vec<(Option<Equipment>, &Attributes, Option<i64>)> = gives
        .iter()
        .enumerate()
        .map(|(i, g)| {
            (
                g.equipment,
                g.attributes,
                expiries.get(i).copied().flatten(),
            )
        })
        .collect();
    let mut applied = write(
        tx,
        owner,
        assets,
        cid,
        &held,
        &infos,
        partial.plan,
        &partial.leftover,
        &properties,
        &fresh_slots,
        maximum_durability,
        ids,
    )
    .await?;
    applied.failure = partial.failure;
    Ok(Ok(applied))
}

#[allow(clippy::too_many_arguments)]
async fn write(
    tx: &mut Transaction<'_, Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    held: &[(Vec<u8>, Held)],
    infos: &[ClassInfo],
    plan: Plan,
    leftover: &[Leftover],
    properties: &[(Option<Equipment>, &Attributes, Option<i64>)],
    fresh_slots: &[bool],
    maximum_durability: i32,
    ids: &mut (dyn FnMut() -> Result<i64, MinimumError> + Send),
) -> Result<Applied, MinimumError> {
    let owner_context = super::minimum_item_stat::context(tx, cid).await?;
    let mut changes = Vec::new();
    let mut deleted = Vec::new();
    for &(id, count) in &plan.modified {
        let (class, item) = held
            .iter()
            .find(|(_, h)| h.id == id)
            .ok_or(MinimumError::Conflict)?;
        let info = infos
            .iter()
            .find(|i| i.class == *class)
            .ok_or(MinimumError::Conflict)?;
        if info.equippable {
            // An equipped item would also leave the Gear (unequip, stats and equipment
            // sync), which this slice does not migrate; a bag item is deleted with its
            // Equippable row. MaxStack 1 makes every destroy reach 0.
            let part: Option<Option<i16>> =
                sqlx::query_scalar("SELECT part FROM game_equippables WHERE id=$1 FOR UPDATE")
                    .bind(id)
                    .fetch_optional(&mut **tx)
                    .await?;
            if count != 0 || part.flatten().is_some() {
                return Err(MinimumError::Conflict);
            }
            sqlx::query("DELETE FROM game_equippables WHERE id=$1")
                .bind(id)
                .execute(&mut **tx)
                .await?;
        }
        if count == 0 {
            delete_attributes(tx, id).await?;
            sqlx::query("DELETE FROM game_items WHERE id=$1 AND owner_id=$2")
                .bind(id)
                .bind(cid)
                .execute(&mut **tx)
                .await?;
            deleted.push(id);
        } else {
            let checksum = assets
                .inventory
                .is_gold(class)
                .then(|| gold_checksum(id, Some(cid), &units(class), count));
            sqlx::query("UPDATE game_items SET count=$3,checksum=$4 WHERE id=$1 AND owner_id=$2")
                .bind(id)
                .bind(cid)
                .bind(count)
                .bind(checksum)
                .execute(&mut **tx)
                .await?;
        }
        changes.push(NumChange {
            item_id: id,
            class_utf16: class.clone(),
            delta: count - item.count,
        });
    }
    let mut created = Vec::with_capacity(plan.created.len());
    let mut system = Vec::with_capacity(leftover.len());
    // Bound VirtualCreateItems go to the owner; MakeSystemItems initializes the leftovers
    // the same way, without owner and with SetNullLocation.
    // (class, count, bound, location, request, owner)
    type Target<'c> = (&'c [u8], i32, bool, ItemLocation, usize, Option<i64>);
    let targets: Vec<Target<'_>> = plan
        .created
        .iter()
        .map(|c| {
            (
                c.class.as_slice(),
                c.count,
                c.bound,
                c.location,
                c.request,
                Some(cid),
            )
        })
        .chain(leftover.iter().map(|l| {
            (
                l.class.as_slice(),
                l.count,
                l.bound,
                ItemLocation::NULL,
                l.request,
                None,
            )
        }))
        .collect();
    {
        let mut random = assets.random.lock().await;
        // One time-seeded Random for every bracelet of this call, so items created in the
        // same tick do not repeat a seed.
        let mut slot_random = crate::domain::item_colors::ColorRandom::from_seed(
            super::lab_clock::utc_now()
                .map_err(|_| MinimumError::Conflict)?
                .ticks() as i32,
        );
        let mut first_of_request: Vec<bool> = vec![true; fresh_slots.len()];
        for (class, count, bound, location, request, holder) in targets {
            let info = infos
                .iter()
                .find(|i| i.class == class)
                .ok_or(MinimumError::Conflict)?;
            let id = ids()?;
            let gold = assets.inventory.is_gold(class);
            let checksum = gold.then(|| gold_checksum(id, holder, &units(class), count));
            let (given, attributes, given_expiry) = properties
                .get(request)
                .copied()
                .ok_or(MinimumError::Conflict)?;
            let rerolled = match (fresh_slots.get(request), first_of_request.get_mut(request)) {
                (Some(true), Some(first)) if !*first => {
                    reroll_gemstone_info(assets, class, attributes, &mut slot_random)?
                }
                (_, Some(first)) => {
                    *first = false;
                    None
                }
                _ => None,
            };
            let attributes = rerolled.as_ref().unwrap_or(attributes);
            let given_expiry = given_expiry
                .map(crate::domain::legacy_user_data::SqlDateTime2::from_ticks)
                .transpose()
                .map_err(|_| MinimumError::Conflict)?;
            // Item.Initialize: ExpireIn sets ExpireDateTime = UtcNow + ExpireIn (sampled per
            // item); SubmitChanges stores it as SQL datetime, read back millisecond-rounded.
            let expire = crate::domain::item_time::initialize_expiry(
                given_expiry,
                false,
                info.expire_in,
                &mut || {
                    super::lab_clock::utc_now()
                        .map_err(|_| crate::domain::item_time::ItemTimeError::Clock)
                },
            )
            .map_err(|_| MinimumError::Conflict)?
            .expiry
            .map(|t| {
                t.sql_parameter()
                    .and_then(crate::domain::legacy_user_data::SqlDateTime::framework_date_time)
                    .map(|t| t.ticks())
            })
            .transpose()
            .map_err(|_| MinimumError::Conflict)?;
            sqlx::query("INSERT INTO game_items(id,item_class_utf16,owner_id,count,collection,slot,expire_ticks,tradable,checksum) VALUES($1,$2,$3,$4,$5,$6,$9,$7,$8)")
                .bind(id)
                .bind(class)
                .bind(holder)
                .bind(count)
                .bind(i16::from(location.collection))
                .bind(location.slot)
                .bind(!bound)
                .bind(checksum)
                .bind(expire)
                .execute(&mut **tx)
                .await?;
            insert_attributes(tx, id, attributes).await?;
            let (colors, reduced, bonus) = if let (true, Some(e)) = (info.equippable, given) {
                sqlx::query("INSERT INTO game_equippables(id,part,color1,color2,color3,reduced_durability,max_durability_bonus) VALUES($1,NULL,$2,$3,$4,$5,$6)")
                    .bind(id)
                    .bind(e.colors[0])
                    .bind(e.colors[1])
                    .bind(e.colors[2])
                    .bind(e.reduced)
                    .bind(e.bonus)
                    .execute(&mut **tx)
                    .await?;
                (e.colors, e.reduced, e.bonus)
            } else if info.equippable {
                let base = assets
                    .stats_index
                    .get(Some(class))
                    .ok_or(MinimumError::Conflict)?;
                let names = assets
                    .color_index
                    .get(class)
                    .ok_or(MinimumError::Conflict)?;
                let stat = super::minimum_item_stat::equipment_with(
                    assets,
                    class,
                    attributes,
                    Some(&owner_context),
                )?
                .stat;
                let e = initial_inventory::new_equipment_with_stat(
                    base,
                    &stat,
                    names,
                    assets.colors_materials(),
                    &mut random,
                    maximum_durability,
                )
                .map_err(|_| MinimumError::Conflict)?;
                sqlx::query("INSERT INTO game_equippables(id,part,color1,color2,color3,reduced_durability,max_durability_bonus) VALUES($1,NULL,$2,$3,$4,$5,$6)")
                    .bind(id)
                    .bind(e.colors[0])
                    .bind(e.colors[1])
                    .bind(e.colors[2])
                    .bind(e.reduced)
                    .bind(e.bonus)
                    .execute(&mut **tx)
                    .await?;
                (e.colors, e.reduced, e.bonus)
            } else {
                ([-1; 3], 0, 0)
            };
            let item = CreatedItem {
                id,
                class_utf16: class.to_vec(),
                count,
                colors,
                reduced,
                bonus,
            };
            if holder.is_some() {
                created.push(item);
            } else {
                system.push(item);
            }
        }
    }
    let owner_rows =
        super::minimum_inventory::snapshot_with_equipment(tx, owner, assets, cid, None)
            .await?
            .slots
            .ok_or(MinimumError::Conflict)?
            .into_iter()
            .flatten()
            .collect::<Vec<_>>();
    let mut slots = Vec::with_capacity(changes.len() + created.len());
    for change in &changes {
        slots.push(Some(if deleted.contains(&change.item_id) {
            super::minimum_move::deleted_slot(change.item_id)
        } else {
            owner_rows
                .iter()
                .find(|s| s.id == change.item_id)
                .cloned()
                .ok_or(MinimumError::Conflict)?
        }));
    }
    for c in &created {
        slots.push(Some(
            owner_rows
                .iter()
                .find(|s| s.id == c.id)
                .cloned()
                .ok_or(MinimumError::Conflict)?,
        ));
    }
    Ok(Applied {
        slots,
        changes,
        created,
        system,
        failure: None,
    })
}

/// ItemRequestProperty.AddVariableStat for a Combine Craft part requested without a
/// VARIABLESTAT: the request's attributes plus the drawn one (Value, Arg = ability ID).
/// Both draws use a System.Random seeded with (int)Ticks, as the source; a failure inside
/// the source's try adds nothing. `None` keeps the request as it is.
pub(super) fn with_variable_stat(
    assets: &Assets,
    class: &[u8],
    attributes: &Attributes,
) -> Result<Option<Attributes>, MinimumError> {
    use crate::domain::{combine_craft, item_colors::ColorRandom};
    if attributes
        .as_slice()
        .iter()
        .any(|a| a.name.contains("VARIABLESTAT"))
    {
        return Ok(None);
    }
    let Some(contents) = assets.enhance.as_ref() else {
        return Ok(None);
    };
    let combine = contents.combine();
    let units: Vec<u16> = class
        .as_chunks::<2>()
        .0
        .iter()
        .map(|c| u16::from_le_bytes(*c))
        .collect();
    let Ok(text) = String::from_utf16(&units) else {
        return Ok(None);
    };
    let (Some(part), Some(spec)) = (combine.part_of_class(&text), combine.variable_stat(&text))
    else {
        return Ok(None);
    };
    let ticks = super::lab_clock::utc_now()
        .map_err(|_| MinimumError::Conflict)?
        .ticks();
    // (int)DateTime.Now.Ticks: the low 32 bits.
    let seed = ticks as i32;
    let (mut entries, mut abilities) = (ColorRandom::from_seed(seed), ColorRandom::from_seed(seed));
    let Ok(Some((value, ability))) = combine_craft::roll(
        combine,
        part,
        spec,
        &mut || entries.next_double(),
        &mut || abilities.next_double(),
    ) else {
        return Ok(None);
    };
    let mut list = attributes.as_slice().to_vec();
    list.push(
        item_attribute::Attribute::from_stored(b"VARIABLESTAT", value.as_bytes(), ability, 0)
            .map_err(|_| MinimumError::Conflict)?,
    );
    Attributes::new(list)
        .map(Some)
        .map_err(|_| MinimumError::Conflict)
}

/// ItemRequestProperty.AddGemstoneInfo for a BRACELET requested without GEMSTONEINFO: the
/// request's attributes plus the drawn slots (Arg and Arg2 0). The draws use a
/// System.Random seeded with (int)Ticks, as the source's `new Random()` is time-seeded.
/// `None` keeps the request as it is.
pub(super) fn with_gemstone_info(
    assets: &Assets,
    class: &[u8],
    attributes: &Attributes,
) -> Result<Option<Attributes>, MinimumError> {
    use crate::domain::{bracelet, item_colors::ColorRandom};
    if attributes
        .as_slice()
        .iter()
        .any(|a| a.name.contains(bracelet::GEMSTONE_INFO))
    {
        return Ok(None);
    }
    let Some(contents) = assets.enhance.as_ref() else {
        return Ok(None);
    };
    let units: Vec<u16> = class
        .as_chunks::<2>()
        .0
        .iter()
        .map(|c| u16::from_le_bytes(*c))
        .collect();
    let Ok(text) = String::from_utf16(&units) else {
        return Ok(None);
    };
    if !contents.bracelet().is_bracelet(&text) {
        return Ok(None);
    }
    let ticks = super::lab_clock::utc_now()
        .map_err(|_| MinimumError::Conflict)?
        .ticks();
    let mut random = ColorRandom::from_seed(ticks as i32);
    let Some(value) = contents
        .bracelet()
        .gemstone_info(&text, &mut || random.next_double())
    else {
        return Ok(None);
    };
    let mut list = attributes.as_slice().to_vec();
    list.push(
        item_attribute::Attribute::from_stored(
            bracelet::GEMSTONE_INFO.as_bytes(),
            value.as_bytes(),
            0,
            0,
        )
        .map_err(|_| MinimumError::Conflict)?,
    );
    Attributes::new(list)
        .map(Some)
        .map_err(|_| MinimumError::Conflict)
}

/// `attributes` with a new GEMSTONEINFO drawn from `random` (another bracelet of the same
/// request); `None` when the class draws no slots.
fn reroll_gemstone_info(
    assets: &Assets,
    class: &[u8],
    attributes: &Attributes,
    random: &mut crate::domain::item_colors::ColorRandom,
) -> Result<Option<Attributes>, MinimumError> {
    use crate::domain::bracelet;
    let Some(contents) = assets.enhance.as_ref() else {
        return Ok(None);
    };
    let Ok(text) = String::from_utf16(&units(class)) else {
        return Ok(None);
    };
    let Some(value) = contents
        .bracelet()
        .gemstone_info(&text, &mut || random.next_double())
    else {
        return Ok(None);
    };
    let list = attributes
        .as_slice()
        .iter()
        .map(|a| {
            if a.name == bracelet::GEMSTONE_INFO {
                item_attribute::Attribute::from_stored(
                    bracelet::GEMSTONE_INFO.as_bytes(),
                    value.as_bytes(),
                    0,
                    0,
                )
                .map_err(|_| MinimumError::Conflict)
            } else {
                Ok(a.clone())
            }
        })
        .collect::<Result<Vec<_>, _>>()?;
    Attributes::new(list)
        .map(Some)
        .map_err(|_| MinimumError::Conflict)
}

/// Item.InitAttribute rows, inserted in Attribute.Values order so their identity
/// order is the load order.
pub(super) async fn insert_attributes(
    tx: &mut Transaction<'_, Postgres>,
    item: i64,
    attributes: &Attributes,
) -> Result<(), MinimumError> {
    if attributes.is_empty() {
        return Ok(());
    }
    let ready: bool =
        sqlx::query_scalar("SELECT initialized FROM game_item_identity WHERE singleton FOR SHARE")
            .fetch_one(&mut **tx)
            .await?;
    if !ready {
        return Err(MinimumError::Conflict);
    }
    for a in attributes.as_slice() {
        sqlx::query("INSERT INTO game_item_attributes(id,item_id,attribute_bytes,value_bytes,arg,arg2) VALUES(nextval('game_item_attribute_id'),$1,$2,$3,$4,$5)")
            .bind(item)
            .bind(a.name.as_bytes())
            .bind(a.value.as_bytes())
            .bind(a.arg)
            .bind(a.arg2)
            .execute(&mut **tx)
            .await?;
    }
    Ok(())
}
/// ItemAttribute rows go with their item (no FK in the source schema).
pub(super) async fn delete_attributes(
    tx: &mut Transaction<'_, Postgres>,
    item: i64,
) -> Result<(), MinimumError> {
    sqlx::query("DELETE FROM game_item_attributes WHERE item_id=$1")
        .bind(item)
        .execute(&mut **tx)
        .await?;
    Ok(())
}

/// Laboratory grant (no source counterpart): GiveItem(itemClass, num) for an
/// offline first Fiona, so the client receives the change through InventoryInfo
/// on the next selection. IDs come from a separate entity Service.ID.
pub async fn lab_grant(
    pool: &sqlx::PgPool,
    assets: &Assets,
    cid: Option<i64>,
    class: &str,
    count: i32,
    service_id: i32,
) -> Result<Result<usize, GiveError>, MinimumError> {
    Ok(
        lab_grant_with(pool, assets, cid, class, count, service_id, false)
            .await?
            .map(|(slots, _)| slots),
    )
}
/// `lab_grant` with FailMethodEnum.ForceMail: what does not fit is mailed as the original
/// rewards do (DungeonItemMail); (changed slots, mails).
pub async fn lab_grant_force_mail(
    pool: &sqlx::PgPool,
    assets: &Assets,
    cid: Option<i64>,
    class: &str,
    count: i32,
    service_id: i32,
) -> Result<Result<(usize, usize), GiveError>, MinimumError> {
    lab_grant_with(pool, assets, cid, class, count, service_id, true).await
}
#[allow(clippy::too_many_arguments)]
async fn lab_grant_with(
    pool: &sqlx::PgPool,
    assets: &Assets,
    cid: Option<i64>,
    class: &str,
    count: i32,
    service_id: i32,
    force_mail: bool,
) -> Result<Result<(usize, usize), GiveError>, MinimumError> {
    let cid = match cid {
        Some(cid) => cid,
        None => {
            let all: Vec<i64> = sqlx::query_scalar(
                "SELECT cid FROM game_minimum_character_initialization WHERE initialized LIMIT 2",
            )
            .fetch_all(pool)
            .await?;
            match all[..] {
                [cid] => cid,
                _ => return Err(MinimumError::Conflict),
            }
        }
    };
    if class.is_empty()
        || class.len() > 512
        || !class.is_ascii()
        || !(1..=i32::MAX).contains(&count)
    {
        return Err(MinimumError::Conflict);
    }
    // An ItemClassEx ("class[NAME:value(arg)<arg2>,...]"), as GiveItem(string, int) parses.
    let (class, attributes) =
        item_attribute::parse_class_ex(class).map_err(|_| MinimumError::Conflict)?;
    if class.is_empty() || class.len() > 50 {
        return Err(MinimumError::Conflict);
    }
    let key: Vec<u8> = class.encode_utf16().flat_map(u16::to_le_bytes).collect();
    let user: Option<(i32, String, i64)> = sqlx::query_as(
        "SELECT u.id,u.name,u.local_revision FROM game_character_info c JOIN game_users u ON u.id=c.uid WHERE c.id=$1",
    )
    .bind(cid)
    .fetch_optional(pool)
    .await?;
    let (uid, name, revision) = user.ok_or(MinimumError::Conflict)?;
    let owner = UserKey {
        uid,
        name: &name,
        revision,
    };
    let flags = super::minimum_item_logs::flags(assets)?;
    let journal = super::minimum_item_logs::operation_journal(pool, flags).await;
    let mut authority = crate::application::character_creation::EntityAuthority::new(service_id);
    let mut ids = move || {
        let now = super::lab_clock::utc_now().map_err(|_| MinimumError::Conflict)?;
        authority
            .allocate(now)
            .map(|a| a.entity_time.ticks())
            .map_err(|_| MinimumError::Conflict)
    };
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, &owner, cid).await?;
    let connected: bool =
        sqlx::query_scalar("SELECT is_connected FROM game_character_info WHERE id=$1")
            .bind(cid)
            .fetch_one(&mut *tx)
            .await?;
    if connected {
        return Err(MinimumError::Conflict);
    }
    let request = [Request {
        class: &key,
        count,
        bound: false,
        equipment: None,
        attributes: &attributes,
    }];
    let (applied, mails) = if force_mail {
        match apply_force_mail(&mut tx, &owner, assets, cid, &[], &request, true, &mut ids).await? {
            Ok(given) => (given.applied, given.mails.len()),
            Err(e) => return Ok(Err(e)),
        }
    } else {
        match apply(&mut tx, &owner, assets, cid, &[], &request, &mut ids).await? {
            Ok(applied) => (applied, 0),
            Err(e) => return Ok(Err(e)),
        }
    };
    tx.commit().await?;
    super::minimum_item_logs::write_give(
        pool,
        cid,
        journal,
        super::minimum_item_logs::LAB_GRANT,
        &applied,
        super::minimum_item_logs::Context {
            flags,
            civil_offset_seconds: 0,
        },
    )
    .await;
    Ok(Ok((applied.slots.len(), mails)))
}

impl Applied {
    /// The log records of this change, without the slot diff.
    pub fn clone_for_logs(&self) -> Self {
        Self {
            slots: Vec::new(),
            changes: self
                .changes
                .iter()
                .map(|c| NumChange {
                    item_id: c.item_id,
                    class_utf16: c.class_utf16.clone(),
                    delta: c.delta,
                })
                .collect(),
            created: self
                .created
                .iter()
                .map(|c| CreatedItem {
                    id: c.id,
                    class_utf16: c.class_utf16.clone(),
                    count: c.count,
                    colors: c.colors,
                    reduced: c.reduced,
                    bonus: c.bonus,
                })
                .collect(),
            system: Vec::new(),
            failure: self.failure,
        }
    }
}

async fn held_count(
    tx: &mut Transaction<'_, Postgres>,
    cid: i64,
    key: &[u8],
) -> Result<i64, sqlx::Error> {
    sqlx::query_scalar(
        "SELECT COALESCE(SUM(count),0)::BIGINT FROM game_items WHERE owner_id=$1 AND item_class_utf16=$2",
    )
    .bind(cid)
    .bind(key)
    .fetch_one(&mut **tx)
    .await
}

/// Admin panel item change (B4.3b): GiveItem(ItemClassEx, num) or ItemOwner.DestroyItem(class,
/// num) through the same planner as the game, for an offline initialized character.
#[derive(Clone, Copy, Debug)]
pub enum PanelItemChange<'a> {
    Give(&'a str),
    Destroy(&'a str),
}

#[derive(Debug)]
pub enum PanelItemOutcome {
    /// Held count of the class before and after.
    Applied {
        before: i64,
        after: i64,
    },
    Refused(GiveError),
    /// ENHANCE/PREFIX/SUFFIX values the game could not produce for the class.
    Attributes(crate::domain::item_upgrade::Refusal),
    /// The character is in a live session: its inventory belongs to the connection.
    Online,
    /// The audit's operation id was already used: nothing applied.
    Repeated,
    /// `panel_remove_item`: the character has no such item.
    NotFound,
    /// `panel_remove_item`: the item is worn (its gear and stats belong to the game).
    Equipped,
}

/// The panel's audit row is written in the same transaction, with the held count of the
/// class before and after, so a change and its audit commit together.
pub async fn panel_change(
    pool: &sqlx::PgPool,
    assets: &Assets,
    cid: i64,
    change: PanelItemChange<'_>,
    count: i32,
    service_id: i32,
    mut audit: super::admin_store::AuditRecord<'_>,
) -> Result<PanelItemOutcome, MinimumError> {
    let text = match change {
        PanelItemChange::Give(t) | PanelItemChange::Destroy(t) => t,
    };
    if text.is_empty() || text.len() > 512 || !text.is_ascii() || !(1..=i32::MAX).contains(&count) {
        return Err(MinimumError::Conflict);
    }
    // DestroyItem(class, num) takes a plain class; GiveItem an ItemClassEx.
    let (class, attributes) =
        item_attribute::parse_class_ex(text).map_err(|_| MinimumError::Conflict)?;
    let destroy = matches!(change, PanelItemChange::Destroy(_));
    if class.is_empty() || class.len() > 50 || (destroy && class != text) {
        return Err(MinimumError::Conflict);
    }
    // Enhance and enchants only with the values the game could produce for the class.
    if !destroy
        && let Err(refusal) = super::admin_item_upgrade::check_give(assets, &class, &attributes)
    {
        tracing::warn!(check = refusal.name(), "panel item attributes refused");
        return Ok(PanelItemOutcome::Attributes(refusal));
    }
    let key: Vec<u8> = class.encode_utf16().flat_map(u16::to_le_bytes).collect();
    let user: Option<(i32, String, i64)> = sqlx::query_as(
        "SELECT u.id,u.name,u.local_revision FROM game_character_info c JOIN game_users u ON u.id=c.uid WHERE c.id=$1",
    )
    .bind(cid)
    .fetch_optional(pool)
    .await?;
    let (uid, name, revision) = user.ok_or(MinimumError::Conflict)?;
    let owner = UserKey {
        uid,
        name: &name,
        revision,
    };
    let flags = super::minimum_item_logs::flags(assets)?;
    let journal = match change {
        PanelItemChange::Give(_) => super::minimum_item_logs::operation_journal(pool, flags).await,
        PanelItemChange::Destroy(_) => {
            super::minimum_item_logs::destroy_item_journal(pool, flags).await
        }
    };
    let mut authority = crate::application::character_creation::EntityAuthority::new(service_id);
    let mut ids = move || {
        let now = super::lab_clock::utc_now().map_err(|_| MinimumError::Conflict)?;
        authority
            .allocate(now)
            .map(|a| a.entity_time.ticks())
            .map_err(|_| MinimumError::Conflict)
    };
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, &owner, cid).await?;
    let connected: bool =
        sqlx::query_scalar("SELECT is_connected FROM game_character_info WHERE id=$1")
            .bind(cid)
            .fetch_one(&mut *tx)
            .await?;
    if connected {
        return Ok(PanelItemOutcome::Online);
    }
    let before = held_count(&mut tx, cid, &key).await?;
    let request = [Request {
        class: &key,
        count,
        bound: false,
        equipment: None,
        attributes: &attributes,
    }];
    let (destroys, gives): (&[Request<'_>], &[Request<'_>]) = match change {
        PanelItemChange::Give(_) => (&[], &request),
        PanelItemChange::Destroy(_) => (&request, &[]),
    };
    let applied = match apply(&mut tx, &owner, assets, cid, destroys, gives, &mut ids).await? {
        Ok(applied) => applied,
        Err(e) => return Ok(PanelItemOutcome::Refused(e)),
    };
    let after = held_count(&mut tx, cid, &key).await?;
    audit.before = Some(serde_json::json!({ "item": text, "count": before }).to_string());
    audit.after = Some(serde_json::json!({ "item": text, "count": after }).to_string());
    match super::admin_store::insert_audit(&mut tx, &audit).await {
        Ok(()) => {}
        Err(sqlx::Error::Database(e)) if e.is_unique_violation() => {
            return Ok(PanelItemOutcome::Repeated);
        }
        Err(e) => return Err(e.into()),
    }
    tx.commit().await?;
    let context = super::minimum_item_logs::Context {
        flags,
        civil_offset_seconds: 0,
    };
    match change {
        PanelItemChange::Give(_) => {
            super::minimum_item_logs::write_give(
                pool,
                cid,
                journal,
                super::minimum_item_logs::LAB_GRANT,
                &applied,
                context,
            )
            .await;
        }
        PanelItemChange::Destroy(_) => {
            super::minimum_item_logs::write_destroy_ledger(pool, cid, journal, &key, count, flags)
                .await;
        }
    }
    Ok(PanelItemOutcome::Applied { before, after })
}

/// DestroyItem(ItemSelector.ItemID(item), num) from the panel: `count` of that one item
/// (its attributes and expiry do not matter, unlike a DestroyItem by class), with the
/// audit in the same transaction. Before and after are the item's own count.
pub async fn panel_remove_item(
    pool: &sqlx::PgPool,
    assets: &Assets,
    cid: i64,
    item_id: i64,
    count: i32,
    mut audit: super::admin_store::AuditRecord<'_>,
) -> Result<PanelItemOutcome, MinimumError> {
    if !(1..=i32::MAX).contains(&count) {
        return Err(MinimumError::Conflict);
    }
    let user: Option<(i32, String, i64)> = sqlx::query_as(
        "SELECT u.id,u.name,u.local_revision FROM game_character_info c JOIN game_users u ON u.id=c.uid WHERE c.id=$1",
    )
    .bind(cid)
    .fetch_optional(pool)
    .await?;
    let (uid, name, revision) = user.ok_or(MinimumError::Conflict)?;
    let owner = UserKey {
        uid,
        name: &name,
        revision,
    };
    let flags = super::minimum_item_logs::flags(assets)?;
    let journal = super::minimum_item_logs::destroy_item_journal(pool, flags).await;
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, &owner, cid).await?;
    let connected: bool =
        sqlx::query_scalar("SELECT is_connected FROM game_character_info WHERE id=$1")
            .bind(cid)
            .fetch_one(&mut *tx)
            .await?;
    if connected {
        return Ok(PanelItemOutcome::Online);
    }
    sqlx::query("LOCK TABLE game_items,game_equippables IN SHARE ROW EXCLUSIVE MODE")
        .execute(&mut *tx)
        .await?;
    super::minimum_inventory::snapshot_with_equipment(&mut tx, &owner, assets, cid, None).await?;
    let row: Option<(Vec<u8>, i32)> =
        sqlx::query_as("SELECT item_class_utf16,count FROM game_items WHERE id=$1 AND owner_id=$2")
            .bind(item_id)
            .bind(cid)
            .fetch_optional(&mut *tx)
            .await?;
    let Some((class, before)) = row else {
        return Ok(PanelItemOutcome::NotFound);
    };
    let worn: Option<Option<i16>> =
        sqlx::query_scalar("SELECT part FROM game_equippables WHERE id=$1")
            .bind(item_id)
            .fetch_optional(&mut *tx)
            .await?;
    if worn.flatten().is_some() {
        return Ok(PanelItemOutcome::Equipped);
    }
    if count > before {
        return Ok(PanelItemOutcome::Refused(GiveError::NotEnoughItem));
    }
    let mut changed = super::minimum_mail::Changed::default();
    if !super::minimum_mail::destroy_owned_item(&mut tx, assets, cid, item_id, count, &mut changed)
        .await?
    {
        return Ok(PanelItemOutcome::Refused(GiveError::InvalidRequest));
    }
    let after = before - count;
    let text = String::from_utf16_lossy(&units(&class));
    audit.before = Some(
        serde_json::json!({ "item": text, "item_id": item_id.to_string(), "count": before })
            .to_string(),
    );
    audit.after = Some(
        serde_json::json!({ "item": text, "item_id": item_id.to_string(), "count": after })
            .to_string(),
    );
    match super::admin_store::insert_audit(&mut tx, &audit).await {
        Ok(()) => {}
        Err(sqlx::Error::Database(e)) if e.is_unique_violation() => {
            return Ok(PanelItemOutcome::Repeated);
        }
        Err(e) => return Err(e.into()),
    }
    tx.commit().await?;
    super::minimum_item_logs::write_destroy_ledger(pool, cid, journal, &class, count, flags).await;
    Ok(PanelItemOutcome::Applied {
        before: i64::from(before),
        after: i64::from(after),
    })
}
