//! NPC shop and cash shop routes (B4.4): the loaded content, pending edits, versions,
//! publishing and the maintenance that restarts the game with a published version.
use super::{AdminState, Authenticated, Refusal};
use crate::{
    application::content_admin::{
        self, Actor, CashCategoryView, EditRequest, ShopRowView, ShopSummary,
    },
    infrastructure::{
        content_edits::{ContentEdit, ContentVersion},
        maintenance::Plan,
    },
};
use axum::{
    Json,
    extract::{Path, State},
};
use serde::{Deserialize, Serialize};
use utoipa::ToSchema;
use uuid::Uuid;

fn assets(
    state: &AdminState,
) -> Option<std::sync::Arc<crate::infrastructure::minimum_assets::Assets>> {
    state.runtime.as_ref().and_then(|r| r.minimum_assets())
}

/// NPC shops of the loaded content, with their row counts.
#[utoipa::path(get, path = "/api/shops",
    responses((status = 200, body = Vec<ShopSummary>), (status = 403, body = super::ApiError)))]
pub(super) async fn shops(
    State(state): State<AdminState>,
    auth: Authenticated,
) -> Result<Json<Vec<ShopSummary>>, Refusal> {
    Ok(Json(content_admin::shops(
        &auth.session,
        assets(&state).as_deref(),
        &state.names,
    )?))
}

/// The rows of one NPC shop as the game sells them.
#[utoipa::path(get, path = "/api/shops/{shop_id}", params(("shop_id" = String, Path)),
    responses((status = 200, body = Vec<ShopRowView>), (status = 404, body = super::ApiError)))]
pub(super) async fn shop(
    State(state): State<AdminState>,
    auth: Authenticated,
    Path(shop_id): Path<String>,
) -> Result<Json<Vec<ShopRowView>>, Refusal> {
    Ok(Json(content_admin::shop(
        &auth.session,
        assets(&state).as_deref(),
        &state.names,
        &shop_id,
    )?))
}

/// Cash shop categories with product counts and prices.
#[utoipa::path(get, path = "/api/cash-shop/categories",
    responses((status = 200, body = Vec<CashCategoryView>), (status = 403, body = super::ApiError)))]
pub(super) async fn cash_categories(
    State(state): State<AdminState>,
    auth: Authenticated,
) -> Result<Json<Vec<CashCategoryView>>, Refusal> {
    Ok(Json(content_admin::cash_categories(
        &auth.session,
        assets(&state).as_deref(),
    )?))
}

/// The tunable game values as loaded (B4.5): FeatureMatrix rates, quest drop counts,
/// Enhance and Enchant success ratios.
#[utoipa::path(get, path = "/api/tuning",
    responses((status = 200, body = content_admin::TuningView), (status = 403, body = super::ApiError)))]
pub(super) async fn tuning(
    State(state): State<AdminState>,
    auth: Authenticated,
) -> Result<Json<content_admin::TuningView>, Refusal> {
    Ok(Json(content_admin::tuning(
        &auth.session,
        assets(&state).as_deref(),
        &state.names,
    )?))
}

/// What one event switch brings (Ajustes de jogo → Eventos): NPCs, shop and coupon shop
/// items, drops, quests, stories, titles, periodic rewards and collective goals.
#[utoipa::path(get, path = "/api/tuning/events/{key}", params(("key" = String, Path)),
    responses((status = 200, body = content_admin::EventDetailView), (status = 403, body = super::ApiError),
              (status = 404, body = super::ApiError), (status = 503, body = super::ApiError)))]
pub(super) async fn event_detail(
    State(state): State<AdminState>,
    auth: Authenticated,
    Path(key): Path<String>,
) -> Result<Json<content_admin::EventDetailView>, Refusal> {
    Ok(Json(content_admin::event_detail(
        &auth.session,
        assets(&state).as_deref(),
        &state.names,
        &key,
    )?))
}

/// The event schedule (laboratory extension of the AdminClient events): templates,
/// registered events and what is running.
#[utoipa::path(get, path = "/api/tuning/schedule",
    responses((status = 200, body = content_admin::ScheduleView), (status = 403, body = super::ApiError),
              (status = 503, body = super::ApiError)))]
pub(super) async fn schedule(
    State(state): State<AdminState>,
    auth: Authenticated,
) -> Result<Json<content_admin::ScheduleView>, Refusal> {
    Ok(Json(
        content_admin::schedule(&auth.session, state.auth.pool(), state.runtime.as_deref()).await?,
    ))
}

/// Register or change an event (admin): it starts and ends by its times at the minute.
#[utoipa::path(post, path = "/api/tuning/schedule", request_body = content_admin::ScheduleRequest,
    responses((status = 200, body = content_admin::ScheduleView), (status = 400, body = super::ApiError),
              (status = 403, body = super::ApiError), (status = 404, body = super::ApiError),
              (status = 409, body = super::ApiError), (status = 503, body = super::ApiError)))]
pub(super) async fn register_event(
    State(state): State<AdminState>,
    auth: Authenticated,
    Json(body): Json<content_admin::ScheduleRequest>,
) -> Result<Json<content_admin::ScheduleView>, Refusal> {
    let actor = Actor {
        session: &auth.session,
        peer: auth.peer,
        operation_id: body.operation_id,
    };
    Ok(Json(
        content_admin::register_event(state.auth.pool(), state.runtime.as_deref(), &actor, body)
            .await?,
    ))
}

/// Remove an event (admin): a running one ends at the next minute.
#[utoipa::path(delete, path = "/api/tuning/schedule/{name}", params(("name" = String, Path),
    ("operation_id" = Uuid, Query)),
    responses((status = 200, body = content_admin::ScheduleView), (status = 403, body = super::ApiError),
              (status = 404, body = super::ApiError), (status = 409, body = super::ApiError)))]
pub(super) async fn remove_event(
    State(state): State<AdminState>,
    auth: Authenticated,
    Path(name): Path<String>,
    axum::extract::Query(query): axum::extract::Query<OperationQuery>,
) -> Result<Json<content_admin::ScheduleView>, Refusal> {
    let actor = Actor {
        session: &auth.session,
        peer: auth.peer,
        operation_id: query.operation_id,
    };
    Ok(Json(
        content_admin::remove_event(state.auth.pool(), state.runtime.as_deref(), &actor, &name)
            .await?,
    ))
}

#[derive(Deserialize, ToSchema)]
pub(super) struct OperationQuery {
    operation_id: Uuid,
}

#[derive(Deserialize, ToSchema)]
pub(super) struct TuningSave {
    operation_id: Uuid,
    /// feature, quest_drop, enhance_ratio, enchant_ratio, equal_factor or event edits (1–300).
    edits: Vec<EditRequest>,
}

/// Save tuning values (admin, B4.5b): published as their own version and loaded by the game
/// at once, without a restart.
#[utoipa::path(post, path = "/api/tuning", request_body = TuningSave,
    responses((status = 200, body = content_admin::TuningApplied), (status = 400, body = super::ApiError),
              (status = 403, body = super::ApiError), (status = 404, body = super::ApiError),
              (status = 409, body = super::ApiError), (status = 503, body = super::ApiError)))]
pub(super) async fn save_tuning(
    State(state): State<AdminState>,
    auth: Authenticated,
    Json(body): Json<TuningSave>,
) -> Result<Json<content_admin::TuningApplied>, Refusal> {
    let actor = Actor {
        session: &auth.session,
        peer: auth.peer,
        operation_id: body.operation_id,
    };
    Ok(Json(
        content_admin::apply_tuning(
            state.auth.pool(),
            state.runtime.as_deref(),
            &actor,
            &body.edits,
        )
        .await?,
    ))
}

/// The server's own marketplace listings (laboratory extension, B5 mercado).
#[utoipa::path(get, path = "/api/tuning/market-auto",
    responses((status = 200, body = content_admin::MarketAutoView), (status = 403, body = super::ApiError)))]
pub(super) async fn market_auto(
    State(state): State<AdminState>,
    auth: Authenticated,
) -> Result<Json<content_admin::MarketAutoView>, Refusal> {
    Ok(Json(
        content_admin::market_auto(state.auth.pool(), &auth.session, state.runtime.as_deref())
            .await?,
    ))
}

/// Save the auto-listing settings (admin, audited); applied at the game's next minute tick.
#[utoipa::path(post, path = "/api/tuning/market-auto", request_body = content_admin::MarketAutoRequest,
    responses((status = 200, body = content_admin::MarketAutoView), (status = 400, body = super::ApiError),
              (status = 403, body = super::ApiError), (status = 409, body = super::ApiError)))]
pub(super) async fn save_market_auto(
    State(state): State<AdminState>,
    auth: Authenticated,
    Json(body): Json<content_admin::MarketAutoRequest>,
) -> Result<Json<content_admin::MarketAutoView>, Refusal> {
    let actor = Actor {
        session: &auth.session,
        peer: auth.peer,
        operation_id: body.operation_id,
    };
    Ok(Json(
        content_admin::save_market_auto(state.auth.pool(), state.runtime.as_deref(), &actor, &body)
            .await?,
    ))
}

#[derive(Serialize, ToSchema)]
pub(super) struct ContentState {
    /// Pending first, then the latest.
    edits: Vec<ContentEdit>,
    versions: Vec<ContentVersion>,
    /// The scheduled restart, if any.
    maintenance: Option<Plan>,
}

#[utoipa::path(get, path = "/api/content",
    responses((status = 200, body = ContentState), (status = 403, body = super::ApiError)))]
pub(super) async fn content_state(
    State(state): State<AdminState>,
    auth: Authenticated,
) -> Result<Json<ContentState>, Refusal> {
    let (edits, versions) = content_admin::edits(state.auth.pool(), &auth.session).await?;
    let maintenance = state
        .runtime
        .as_ref()
        .and_then(|r| r.maintenance().current());
    Ok(Json(ContentState {
        edits,
        versions,
        maintenance,
    }))
}

#[derive(Deserialize, ToSchema)]
pub(super) struct NewEdit {
    operation_id: Uuid,
    edit: EditRequest,
}

#[derive(Serialize, ToSchema)]
pub(super) struct Created {
    id: i64,
}

/// A pending edit, checked against the loaded content.
#[utoipa::path(post, path = "/api/content/edits", request_body = NewEdit,
    responses((status = 200, body = Created), (status = 400, body = super::ApiError),
              (status = 403, body = super::ApiError), (status = 409, body = super::ApiError)))]
pub(super) async fn create_edit(
    State(state): State<AdminState>,
    auth: Authenticated,
    Json(body): Json<NewEdit>,
) -> Result<Json<Created>, Refusal> {
    let actor = Actor {
        session: &auth.session,
        peer: auth.peer,
        operation_id: body.operation_id,
    };
    let id = content_admin::create_edit(
        state.auth.pool(),
        assets(&state).as_deref(),
        &actor,
        &body.edit,
    )
    .await?;
    Ok(Json(Created { id }))
}

#[derive(Deserialize, ToSchema)]
pub(super) struct Operation {
    operation_id: Uuid,
}

#[utoipa::path(post, path = "/api/content/edits/{id}/withdraw", params(("id" = i64, Path)),
    request_body = Operation,
    responses((status = 204), (status = 404, body = super::ApiError)))]
pub(super) async fn withdraw(
    State(state): State<AdminState>,
    auth: Authenticated,
    Path(id): Path<i64>,
    Json(body): Json<Operation>,
) -> Result<axum::http::StatusCode, Refusal> {
    let actor = Actor {
        session: &auth.session,
        peer: auth.peer,
        operation_id: body.operation_id,
    };
    content_admin::withdraw(state.auth.pool(), &actor, id).await?;
    Ok(axum::http::StatusCode::NO_CONTENT)
}

#[derive(Deserialize, ToSchema)]
pub(super) struct Publish {
    operation_id: Uuid,
    /// Minutes until the restart that applies the version (0–60; 0 = now).
    minutes: i32,
}

#[derive(Serialize, ToSchema)]
pub(super) struct Published {
    version: i64,
    /// The scheduled restart (absent when the panel runs without the game).
    maintenance: Option<Plan>,
}

/// Publish the pending edits as the next version (admin) and schedule the maintenance: every
/// player gets the original NoticeShutDownMessage countdown, is disconnected at the end, and
/// the game restarts with the version.
#[utoipa::path(post, path = "/api/content/publish", request_body = Publish,
    responses((status = 200, body = Published), (status = 400, body = super::ApiError),
              (status = 403, body = super::ApiError), (status = 409, body = super::ApiError)))]
pub(super) async fn publish(
    State(state): State<AdminState>,
    auth: Authenticated,
    Json(body): Json<Publish>,
) -> Result<Json<Published>, Refusal> {
    let actor = Actor {
        session: &auth.session,
        peer: auth.peer,
        operation_id: body.operation_id,
    };
    let maintenance = state.runtime.as_ref().map(|r| r.maintenance());
    let (version, maintenance) =
        content_admin::publish(state.auth.pool(), &actor, maintenance, body.minutes).await?;
    Ok(Json(Published {
        version,
        maintenance,
    }))
}

/// Cancel the scheduled maintenance (admin); the version stays published.
#[utoipa::path(post, path = "/api/content/maintenance/cancel", request_body = Operation,
    responses((status = 204), (status = 403, body = super::ApiError), (status = 404, body = super::ApiError)))]
pub(super) async fn cancel_maintenance(
    State(state): State<AdminState>,
    auth: Authenticated,
    Json(body): Json<Operation>,
) -> Result<axum::http::StatusCode, Refusal> {
    let actor = Actor {
        session: &auth.session,
        peer: auth.peer,
        operation_id: body.operation_id,
    };
    let runtime = state
        .runtime
        .as_ref()
        .ok_or(crate::application::admin_session::AdminError::NotFound)?;
    content_admin::cancel_maintenance(state.auth.pool(), &actor, runtime.maintenance()).await?;
    Ok(axum::http::StatusCode::NO_CONTENT)
}

/// Item icon of the client (PNG exported by export_panel_catalog.py), for the panel's lists.
#[utoipa::path(get, path = "/api/icons/item/{icon}", params(("icon" = String, Path)),
    responses((status = 200, content_type = "image/png"), (status = 404, body = super::ApiError)))]
pub(super) async fn item_icon(
    State(state): State<AdminState>,
    _auth: Authenticated,
    Path(icon): Path<String>,
) -> Result<axum::response::Response, Refusal> {
    use axum::response::IntoResponse;
    let name = icon.strip_suffix(".png").unwrap_or(&icon);
    let valid = !name.is_empty()
        && name.len() <= 96
        && name.bytes().all(|b| b.is_ascii_alphanumeric() || b == b'_');
    let Some(dir) = state.icons_dir.as_ref().filter(|_| valid) else {
        return Err(crate::application::admin_session::AdminError::NotFound.into());
    };
    let bytes = tokio::fs::read(dir.join("item").join(format!("{name}.png")))
        .await
        .map_err(|_| Refusal::from(crate::application::admin_session::AdminError::NotFound))?;
    Ok((
        [
            (axum::http::header::CONTENT_TYPE, "image/png"),
            (axum::http::header::CACHE_CONTROL, "private, max-age=86400"),
        ],
        bytes,
    )
        .into_response())
}
