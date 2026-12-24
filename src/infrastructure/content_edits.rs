//! Content edits of the admin panel (B4.4): pending edits, published versions, the cumulative
//! overlay the host script exports, and the applied mark. Kept apart from character state.
use super::admin_store::{self, AuditRecord};
use serde::Serialize;
use sqlx::{PgPool, Postgres, Transaction};
use uuid::Uuid;

#[derive(Clone, Debug, Serialize, sqlx::FromRow, utoipa::ToSchema)]
pub struct ContentEdit {
    pub id: i64,
    /// shop_row, shop_row_remove, cash_price or cash_default.
    pub kind: String,
    /// "<ShopID>#<Order>", the category, or "default".
    pub target: String,
    /// JSON text of the new values (none for a removal).
    pub value: Option<String>,
    /// pending, published or withdrawn.
    pub state: String,
    pub version: Option<i32>,
    pub created_by: Option<String>,
    /// UTC, RFC 3339.
    pub created_at: String,
}

#[derive(Clone, Debug, Serialize, sqlx::FromRow, utoipa::ToSchema)]
pub struct ContentVersion {
    pub version: i32,
    pub published_by: Option<String>,
    pub published_at: String,
    /// When the host script applied it (exporters, client copy, game restart).
    pub applied_at: Option<String>,
    pub edits: i64,
}

#[derive(Debug, PartialEq, Eq)]
pub enum EditOutcome {
    Done(i64),
    NotFound,
    Nothing,
    Repeated,
}

async fn finish(
    mut tx: Transaction<'_, Postgres>,
    audit: &AuditRecord<'_>,
    value: i64,
) -> Result<EditOutcome, sqlx::Error> {
    match admin_store::insert_audit(&mut tx, audit).await {
        Ok(()) => {
            tx.commit().await?;
            Ok(EditOutcome::Done(value))
        }
        Err(sqlx::Error::Database(e)) if e.is_unique_violation() => Ok(EditOutcome::Repeated),
        Err(e) => Err(e),
    }
}

pub async fn create(
    pool: &PgPool,
    kind: &str,
    target: &str,
    value: Option<&serde_json::Value>,
    author: Uuid,
    mut audit: AuditRecord<'_>,
) -> Result<EditOutcome, sqlx::Error> {
    let mut tx = pool.begin().await?;
    let id: i64 = sqlx::query_scalar(
        "INSERT INTO content_edits (kind, target, value, created_by)
         VALUES ($1, $2, $3::jsonb, $4) RETURNING id",
    )
    .bind(kind)
    .bind(target)
    .bind(value.map(|v| v.to_string()))
    .bind(author)
    .fetch_one(&mut *tx)
    .await?;
    audit.after = Some(
        serde_json::json!({ "edit": id, "kind": kind, "target": target, "value": value })
            .to_string(),
    );
    finish(tx, &audit, id).await
}

/// Withdraw a pending edit (it stays, marked withdrawn).
pub async fn withdraw(
    pool: &PgPool,
    id: i64,
    mut audit: AuditRecord<'_>,
) -> Result<EditOutcome, sqlx::Error> {
    let mut tx = pool.begin().await?;
    let done = sqlx::query(
        "UPDATE content_edits SET state = 'withdrawn' WHERE id = $1 AND state = 'pending'",
    )
    .bind(id)
    .execute(&mut *tx)
    .await?
    .rows_affected();
    if done == 0 {
        return Ok(EditOutcome::NotFound);
    }
    audit.before = Some(serde_json::json!({ "edit": id, "state": "pending" }).to_string());
    audit.after = Some(serde_json::json!({ "edit": id, "state": "withdrawn" }).to_string());
    finish(tx, &audit, id).await
}

/// Publish every pending edit as the next version.
pub async fn publish(
    pool: &PgPool,
    author: Uuid,
    mut audit: AuditRecord<'_>,
) -> Result<EditOutcome, sqlx::Error> {
    let mut tx = pool.begin().await?;
    sqlx::query("LOCK TABLE content_versions IN SHARE ROW EXCLUSIVE MODE")
        .execute(&mut *tx)
        .await?;
    let pending: i64 =
        sqlx::query_scalar("SELECT count(*) FROM content_edits WHERE state = 'pending'")
            .fetch_one(&mut *tx)
            .await?;
    if pending == 0 {
        return Ok(EditOutcome::Nothing);
    }
    let version: i32 =
        sqlx::query_scalar("SELECT COALESCE(max(version), 0) + 1 FROM content_versions")
            .fetch_one(&mut *tx)
            .await?;
    sqlx::query("INSERT INTO content_versions (version, published_by) VALUES ($1, $2)")
        .bind(version)
        .bind(author)
        .execute(&mut *tx)
        .await?;
    sqlx::query(
        "UPDATE content_edits SET state = 'published', version = $1 WHERE state = 'pending'",
    )
    .bind(version)
    .execute(&mut *tx)
    .await?;
    audit.after = Some(serde_json::json!({ "version": version, "edits": pending }).to_string());
    finish(tx, &audit, i64::from(version)).await
}

/// A live tuning (B4.5b): the edits enter already published, as their own next version,
/// without touching other pending edits.
pub async fn publish_now(
    pool: &PgPool,
    author: Uuid,
    edits: &[(&str, String, Option<serde_json::Value>)],
    mut audit: AuditRecord<'_>,
) -> Result<EditOutcome, sqlx::Error> {
    if edits.is_empty() {
        return Ok(EditOutcome::Nothing);
    }
    let mut tx = pool.begin().await?;
    sqlx::query("LOCK TABLE content_versions IN SHARE ROW EXCLUSIVE MODE")
        .execute(&mut *tx)
        .await?;
    let version: i32 =
        sqlx::query_scalar("SELECT COALESCE(max(version), 0) + 1 FROM content_versions")
            .fetch_one(&mut *tx)
            .await?;
    sqlx::query("INSERT INTO content_versions (version, published_by) VALUES ($1, $2)")
        .bind(version)
        .bind(author)
        .execute(&mut *tx)
        .await?;
    let mut superseded = 0;
    for (kind, target, value) in edits {
        // A pending edit of the same value would undo this one when published later.
        superseded += sqlx::query(
            "UPDATE content_edits SET state = 'withdrawn'
             WHERE state = 'pending' AND kind = $1 AND target = $2",
        )
        .bind(kind)
        .bind(target)
        .execute(&mut *tx)
        .await?
        .rows_affected();
        sqlx::query(
            "INSERT INTO content_edits (kind, target, value, created_by, state, version)
             VALUES ($1, $2, $3::jsonb, $4, 'published', $5)",
        )
        .bind(kind)
        .bind(target)
        .bind(value.as_ref().map(|v| v.to_string()))
        .bind(author)
        .bind(version)
        .execute(&mut *tx)
        .await?;
    }
    let listed: Vec<_> = edits
        .iter()
        .map(|(kind, target, value)| {
            serde_json::json!({ "kind": kind, "target": target, "value": value })
        })
        .collect();
    audit.after = Some(
        serde_json::json!({ "version": version, "edits": listed, "withdrawn_pending": superseded })
            .to_string(),
    );
    finish(tx, &audit, i64::from(version)).await
}

/// The game took this one version live (B4.5b).
pub async fn mark_version_applied(pool: &PgPool, version: i32) -> Result<(), sqlx::Error> {
    sqlx::query("UPDATE content_versions SET applied_at = now() WHERE version = $1")
        .bind(version)
        .execute(pool)
        .await?;
    Ok(())
}

pub async fn list(pool: &PgPool, limit: i64) -> Result<Vec<ContentEdit>, sqlx::Error> {
    sqlx::query_as(
        "SELECT e.id, e.kind, e.target, e.value::text AS value, e.state, e.version,
                a.username AS created_by,
                to_char(e.created_at AT TIME ZONE 'UTC', 'YYYY-MM-DD\"T\"HH24:MI:SS\"Z\"') AS created_at
         FROM content_edits e LEFT JOIN accounts a ON a.id = e.created_by
         ORDER BY (e.state = 'pending') DESC, e.id DESC
         LIMIT $1",
    )
    .bind(limit)
    .fetch_all(pool)
    .await
}

pub async fn versions(pool: &PgPool, limit: i64) -> Result<Vec<ContentVersion>, sqlx::Error> {
    sqlx::query_as(
        "SELECT v.version, a.username AS published_by,
                to_char(v.published_at AT TIME ZONE 'UTC', 'YYYY-MM-DD\"T\"HH24:MI:SS\"Z\"') AS published_at,
                to_char(v.applied_at AT TIME ZONE 'UTC', 'YYYY-MM-DD\"T\"HH24:MI:SS\"Z\"') AS applied_at,
                (SELECT count(*) FROM content_edits e WHERE e.version = v.version) AS edits
         FROM content_versions v LEFT JOIN accounts a ON a.id = v.published_by
         ORDER BY v.version DESC LIMIT $1",
    )
    .bind(limit)
    .fetch_all(pool)
    .await
}

/// The cumulative overlay of every published edit (a later edit of a target wins), as the
/// content exporters read it (`.cache/private-content/content-edits.json`).
pub async fn overlay(pool: &PgPool) -> Result<serde_json::Value, sqlx::Error> {
    let rows: Vec<(String, String, Option<String>, i32, i64)> = sqlx::query_as(
        "SELECT e.kind, e.target, e.value::text, e.version,
                COALESCE(extract(epoch FROM v.published_at)::bigint, 0)
         FROM content_edits e LEFT JOIN content_versions v ON v.version = e.version
         WHERE e.state = 'published' ORDER BY e.id",
    )
    .fetch_all(pool)
    .await?;
    let mut shops = std::collections::BTreeMap::new();
    let mut prices = std::collections::BTreeMap::new();
    let mut default = serde_json::Value::Null;
    // B4.5 tuning: the newest edit of each target wins.
    let mut features = std::collections::BTreeMap::new();
    let mut quest_drops = std::collections::BTreeMap::new();
    let mut enhance_ratios = std::collections::BTreeMap::new();
    let mut enchant_ratios = std::collections::BTreeMap::new();
    let mut equal_factors = std::collections::BTreeMap::new();
    let mut events = std::collections::BTreeMap::new();
    let mut event_since = std::collections::BTreeMap::new();
    // Item editor: added items by class, base overrides, hidden and removed classes.
    let mut items = std::collections::BTreeMap::new();
    let mut item_overrides = std::collections::BTreeMap::new();
    let mut hidden_items = std::collections::BTreeSet::new();
    let mut removed_items = std::collections::BTreeSet::new();
    let mut version = 0;
    for (kind, target, value, v, published) in rows {
        version = version.max(v);
        let value: serde_json::Value = value
            .as_deref()
            .map(serde_json::from_str)
            .transpose()
            .map_err(|e| sqlx::Error::Decode(Box::new(e)))?
            .unwrap_or(serde_json::Value::Null);
        match kind.as_str() {
            "shop_row" => {
                shops.insert(target, value);
            }
            "shop_row_remove" => {
                shops.insert(target, serde_json::Value::Null);
            }
            "cash_price" => {
                prices.insert(target, value["price"].clone());
            }
            "cash_default" => default = value["price"].clone(),
            "feature" => {
                features.insert(target, value["value"].clone());
            }
            "quest_drop" => {
                quest_drops.insert(target, serde_json::json!([value["min"], value["max"]]));
            }
            "enhance_ratio" => {
                enhance_ratios.insert(target, value["ratio"].clone());
            }
            "enchant_ratio" => {
                enchant_ratios.insert(target, serde_json::json!([value["min"], value["max"]]));
            }
            "equal_factor" => {
                // Back to the default: the server's own numbers.
                if value["default"] == serde_json::json!(true) {
                    equal_factors.remove(&target);
                } else {
                    equal_factors.insert(
                        target,
                        serde_json::json!([value["a"], value["b"], value["c"]]),
                    );
                }
            }
            "event" => {
                // A switch keeps the time it was turned on while it stays on.
                if value["enabled"] == serde_json::json!(true) {
                    if events.get(&target) != Some(&serde_json::json!(true)) {
                        event_since.insert(target.clone(), published);
                    }
                } else {
                    event_since.remove(&target);
                }
                events.insert(target, value["enabled"].clone());
            }
            "item" => {
                removed_items.remove(&target);
                let mut item = value;
                item["ItemClass"] = serde_json::json!(target);
                items.insert(target, item);
            }
            "item_remove" => {
                items.remove(&target);
                hidden_items.remove(&target);
                removed_items.insert(target);
            }
            "item_override" => {
                // An override without changes gives the item its original values and model back.
                if override_is_empty(&value) {
                    item_overrides.remove(&target);
                } else {
                    item_overrides.insert(target, value);
                }
            }
            "item_hide" => {
                if value["hidden"].as_bool() == Some(true) {
                    hidden_items.insert(target);
                } else {
                    hidden_items.remove(&target);
                }
            }
            _ => {}
        }
    }
    // A removed row is {"ShopID","Order","Remove":true}; the target carries both keys.
    let shop_rows: Vec<serde_json::Value> = shops
        .into_iter()
        .filter_map(|(target, value)| {
            let (shop, order) = target.rsplit_once('#')?;
            let order: i64 = order.parse().ok()?;
            Some(if value.is_null() {
                serde_json::json!({ "ShopID": shop, "Order": order, "Remove": true })
            } else {
                let mut row = value;
                row["ShopID"] = serde_json::json!(shop);
                row["Order"] = serde_json::json!(order);
                row
            })
        })
        .collect();
    Ok(serde_json::json!({
        "format_version": 1,
        "version": version,
        "shop_rows": shop_rows,
        "cash_prices": prices,
        "cash_default": default,
        "features": features,
        "quest_drops": quest_drops,
        "enhance_ratios": enhance_ratios,
        "enchant_ratios": enchant_ratios,
        "equal_factors": equal_factors,
        "events": events,
        "event_since": event_since,
        "items": items.into_values().collect::<Vec<_>>(),
        "item_overrides": item_overrides,
        "hidden_items": hidden_items,
        "removed_items": removed_items,
    }))
}

/// A base item override that changes nothing: no columns, no text and no replacement model.
pub fn override_is_empty(value: &serde_json::Value) -> bool {
    ["set", "text"].iter().all(|k| {
        value
            .get(k)
            .and_then(serde_json::Value::as_object)
            .is_none_or(serde_json::Map::is_empty)
    }) && !value.get("model").is_some_and(serde_json::Value::is_object)
}

/// The newest published version with an item editor edit (0 = none): the host re-exports the
/// server's items up to it (scripts/content/refresh_item_content.py).
pub async fn latest_item_version(pool: &PgPool) -> Result<i32, sqlx::Error> {
    let version: Option<i32> = sqlx::query_scalar(
        "SELECT max(version) FROM content_edits WHERE state = 'published' AND kind = ANY($1)",
    )
    .bind(&ITEM_KINDS[..])
    .fetch_one(pool)
    .await?;
    Ok(version.unwrap_or(0))
}

/// Item editor edit kinds (migration 0049).
pub const ITEM_KINDS: [&str; 4] = ["item", "item_override", "item_hide", "item_remove"];

/// Pending and published item editor edits, oldest first (bounded).
pub async fn item_edits(pool: &PgPool, limit: i64) -> Result<Vec<ContentEdit>, sqlx::Error> {
    sqlx::query_as(
        "SELECT e.id, e.kind, e.target, e.value::text AS value, e.state, e.version,
                a.username AS created_by,
                to_char(e.created_at AT TIME ZONE 'UTC', 'YYYY-MM-DD\"T\"HH24:MI:SS\"Z\"') AS created_at
         FROM content_edits e LEFT JOIN accounts a ON a.id = e.created_by
         WHERE e.kind = ANY($1) AND e.state IN ('pending', 'published')
         ORDER BY e.id LIMIT $2",
    )
    .bind(&ITEM_KINDS[..])
    .bind(limit)
    .fetch_all(pool)
    .await
}

/// The overlay as the game server applies it at start, bounds checked.
pub async fn loaded_overlay(
    pool: &PgPool,
) -> Result<crate::domain::content_overlay::Overlay, sqlx::Error> {
    let value = overlay(pool).await?;
    serde_json::from_value::<crate::domain::content_overlay::Overlay>(value)
        .map_err(|e| sqlx::Error::Decode(Box::new(e)))?
        .validate()
        .map_err(|e| sqlx::Error::Decode(Box::new(e)))
}

/// The game server loaded (or the host script exported) this version: it is applied.
pub async fn mark_applied(pool: &PgPool, version: i32) -> Result<bool, sqlx::Error> {
    Ok(sqlx::query(
        "UPDATE content_versions SET applied_at = now() WHERE version <= $1 AND applied_at IS NULL",
    )
    .bind(version)
    .execute(pool)
    .await?
    .rows_affected()
        > 0)
}

#[cfg(test)]
mod tests {
    use super::override_is_empty;
    use serde_json::json;

    #[test]
    fn an_override_with_only_a_replacement_model_is_kept() {
        assert!(override_is_empty(&json!({})));
        assert!(override_is_empty(&json!({"set": {}, "text": {}})));
        assert!(!override_is_empty(&json!({"set": {}, "text": {},
            "model": {"assets": "kit_0123456789abcdef", "model": "models/armor/a/pc_female_a_upper.mdl"}})));
        assert!(!override_is_empty(
            &json!({"set": {"EquipItemInfo": {"DEF": 1}}})
        ));
    }
}
