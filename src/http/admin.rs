//! Administration panel API (B4) on its own loopback listener, separate from the game TCP
//! and from the operational endpoints. The panel never implements the game login.
use crate::{
    application::admin_session::{self, AdminError, PanelAuth},
    domain::admin::{Permission, SessionToken, same_secret},
    infrastructure::admin_store::{AuditEntry, AuditFilter, SessionAccount},
};
use axum::{
    Json, Router,
    extract::{ConnectInfo, DefaultBodyLimit, FromRequestParts, Query, State},
    http::{HeaderMap, HeaderValue, Method, StatusCode, header, request::Parts},
    response::{IntoResponse, Response},
    routing::{get, post},
};
use serde::{Deserialize, Serialize};
use std::{
    net::{IpAddr, SocketAddr},
    path::Path,
    time::Duration,
};
use tower_http::{
    services::{ServeDir, ServeFile},
    set_header::SetResponseHeaderLayer,
    timeout::TimeoutLayer,
};
use utoipa::{IntoParams, OpenApi, ToSchema};
use zeroize::Zeroizing;

mod accounts;
mod characters;
mod client_versions;
mod content;
mod items;
mod models;
mod world;

pub const COOKIE: &str = "vindictus_admin";
pub const CSRF_HEADER: &str = "x-csrf-token";
const MAX_BODY: usize = 8 * 1024;

#[derive(Clone)]
pub struct AdminState {
    auth: PanelAuth,
    secure_cookie: bool,
    names: std::sync::Arc<crate::infrastructure::admin_characters::EnglishNames>,
    /// The game's runtime: item content and the level-up chain's values (and, in B5, the
    /// live sessions).
    runtime: Option<std::sync::Arc<crate::infrastructure::lab_frontend::Runtime>>,
    /// Exported client icons (PNG), served to the panel.
    icons_dir: Option<std::sync::Arc<std::path::PathBuf>>,
    /// The client copy's files (HFS packs), for model kits.
    client: Option<std::sync::Arc<crate::infrastructure::client_files::ClientFiles>>,
    /// Private assets folder (.cache/private-assets) where the item editor keeps kits.
    private_assets: Option<std::sync::Arc<std::path::PathBuf>>,
    /// The host's item export stamp (.cache/private-content/item-content.json).
    item_stamp: Option<std::sync::Arc<std::path::PathBuf>>,
    /// Update store and key folder of "Versões do cliente" (L5).
    client_dist: Option<std::sync::Arc<crate::infrastructure::client_dist_store::StorePaths>>,
    /// Staging folder of client version drafts (`${CLIENT_SERVER_DIR}/staging`, game-launcher.md 4.10).
    client_staging: Option<std::sync::Arc<std::path::PathBuf>>,
}

impl AdminState {
    /// `secure_cookie` marks the cookie Secure; leave it off for plain http://127.0.0.1.
    pub fn new(auth: PanelAuth, secure_cookie: bool) -> Self {
        Self {
            auth,
            secure_cookie,
            names: std::sync::Arc::default(),
            runtime: None,
            icons_dir: None,
            client: None,
            private_assets: None,
            item_stamp: None,
            client_dist: None,
            client_staging: None,
        }
    }
    /// Client version drafts: where uploaded files wait for publishing.
    pub fn with_client_staging(mut self, staging: std::path::PathBuf) -> Self {
        self.client_staging = Some(std::sync::Arc::new(staging));
        self
    }
    /// "Versões do cliente": the update store (read and written) and the folder of its private key.
    pub fn with_client_dist(mut self, store: std::path::PathBuf, keys: std::path::PathBuf) -> Self {
        self.client_dist = Some(std::sync::Arc::new(
            crate::infrastructure::client_dist_store::StorePaths { store, keys },
        ));
        self
    }
    /// Item editor: where uploaded kits are kept and the host's item export stamp.
    pub fn with_item_editor(
        mut self,
        private_assets: Option<std::path::PathBuf>,
        item_stamp: Option<std::path::PathBuf>,
    ) -> Self {
        self.private_assets = private_assets.map(std::sync::Arc::new);
        self.item_stamp = item_stamp.map(std::sync::Arc::new);
        self
    }
    /// English item/skill/status names (scripts/content/export_item_names.py).
    /// Directory of the exported icons (icons/item/<icon>.png).
    pub fn with_icons(mut self, dir: std::path::PathBuf) -> Self {
        self.icons_dir = Some(std::sync::Arc::new(dir));
        self
    }
    /// The client copy (scripts/client/hfs.py layout), for the model viewer and kits.
    pub fn with_client(mut self, files: crate::infrastructure::client_files::ClientFiles) -> Self {
        self.client = Some(std::sync::Arc::new(files));
        self
    }
    /// The game's runtime, needed to change items and progression.
    pub fn with_runtime(
        mut self,
        runtime: std::sync::Arc<crate::infrastructure::lab_frontend::Runtime>,
    ) -> Self {
        self.runtime = Some(runtime);
        self
    }
    pub fn with_names(
        mut self,
        names: crate::infrastructure::admin_characters::EnglishNames,
    ) -> Self {
        self.names = std::sync::Arc::new(names);
        self
    }
}

#[derive(OpenApi)]
#[openapi(
    info(
        title = "Vindictus admin panel",
        description = "Laboratory administration API (B4)."
    ),
    paths(
        login,
        launcher_login,
        launcher_ticket,
        launcher_logout,
        register,
        me,
        my_password,
        session,
        logout,
        audit,
        accounts::list,
        accounts::create,
        accounts::set_role,
        accounts::set_password,
        accounts::set_status,
        characters::of_account,
        characters::mine,
        characters::sheet,
        characters::change_item,
        characters::remove_item,
        characters::move_item,
        characters::sort_inventory,
        characters::adjust_cash,
        characters::pets,
        characters::add_pet,
        characters::remove_pet,
        characters::pet_types,
        characters::catalog,
        characters::picker,
        characters::trade_categories,
        characters::upgrade_options,
        characters::upgrade_preview,
        characters::upgrade_item,
        characters::progression,
        characters::progression_plan,
        characters::effects_catalog,
        content::shops,
        content::shop,
        content::cash_categories,
        content::tuning,
        content::save_tuning,
        content::event_detail,
        content::schedule,
        content::register_event,
        content::remove_event,
        content::market_auto,
        content::save_market_auto,
        content::content_state,
        content::create_edit,
        content::withdraw,
        content::publish,
        content::cancel_maintenance,
        content::item_icon,
        models::kit,
        models::item_model,
        items::list,
        items::detail,
        items::save,
        items::hide,
        items::remove,
        items::restore,
        items::upload_kit,
        items::kit,
        items::status,
        items::costumes,
        world::world,
        client_versions::view,
        client_versions::set_minimum,
        client_versions::withdraw,
        client_versions::add_news,
        client_versions::set_news_hidden,
        client_versions::draft,
        client_versions::files,
        client_versions::upload_file,
        client_versions::remove_file,
        client_versions::drop_change,
        client_versions::discard,
        client_versions::request_content,
        client_versions::publish_draft
    ),
    components(schemas(
        models::ItemModel,
        items::SaveItem,
        items::HideItem,
        items::ItemOperation,
        items::ItemEditCreated,
        items::CostumeOption,
        items::CostumeItem,
        crate::application::item_editor::EditorItemSummary,
        crate::application::item_editor::EditorItemDetail,
        crate::application::item_editor::ItemDraft,
        crate::application::item_editor::DraftSaved,
        crate::application::item_editor::ItemContentStatus,
        crate::infrastructure::admin_characters::ItemUsage,
        crate::infrastructure::admin_characters::ItemHolder,
        crate::infrastructure::item_kits::StoredKit,
        LoginRequest,
        OwnPassword,
        SessionResponse,
        LauncherSessionResponse,
        LauncherTicketResponse,
        AuditEntry,
        ApiError,
        crate::infrastructure::admin_accounts::AccountSummary,
        accounts::CreateAccount,
        accounts::SetRole,
        accounts::SetPassword,
        accounts::SetStatus,
        crate::infrastructure::admin_characters::CharacterSummary,
        crate::infrastructure::admin_characters::CharacterSheet,
        crate::infrastructure::minimum_pet::PanelPet,
        crate::infrastructure::minimum_pet::PanelPetType,
        characters::AddPet,
        characters::RemovePet,
        crate::infrastructure::admin_characters::CharacterStats,
        crate::infrastructure::admin_characters::CharacterItem,
        crate::infrastructure::admin_characters::ItemAttribute,
        crate::infrastructure::admin_characters::CharacterSkill,
        crate::infrastructure::admin_characters::CharacterStatusEffect,
        crate::infrastructure::admin_characters::CharacterTitle,
        crate::application::admin_character_edits::ChangeResult,
        characters::ItemChange,
        characters::ItemMove,
        characters::InventorySort,
        characters::Sorted,
        characters::CashChange,
        crate::infrastructure::admin_characters::CatalogItem,
        crate::infrastructure::admin_item_search::Page,
        crate::infrastructure::admin_item_search::PickerItem,
        crate::infrastructure::admin_item_search::TradeCategory,
        crate::infrastructure::admin_item_search::TradeSubCategory,
        crate::infrastructure::admin_item_upgrade::UpgradeOptions,
        crate::infrastructure::admin_item_upgrade::EnchantOption,
        crate::infrastructure::admin_item_upgrade::UpgradePreview,
        crate::infrastructure::admin_item_upgrade::CombineOptions,
        crate::infrastructure::admin_item_upgrade::PartGroup,
        crate::infrastructure::admin_item_upgrade::PartOption,
        crate::infrastructure::admin_item_upgrade::PartChoice,
        crate::infrastructure::admin_item_upgrade::BonusRange,
        crate::infrastructure::admin_item_upgrade::AbilityOption,
        crate::application::admin_character_edits::UpgradeResult,
        characters::EnchantChoice,
        characters::UpgradeValues,
        characters::UpgradeChange,
        crate::infrastructure::admin_characters::CatalogEffect,
        crate::application::admin_character_edits::ProgressionResult,
        crate::application::admin_character_edits::ReachPlan,
        crate::application::admin_character_edits::PlanQuestView,
        crate::application::admin_character_edits::PlanSkipView,
        crate::domain::progression_plan::StoryPlan,
        characters::ProgressionChange,
        crate::application::content_admin::ShopSummary,
        crate::application::content_admin::ShopNpcView,
        crate::application::content_admin::ShopRowView,
        crate::application::content_admin::CashCategoryView,
        crate::application::content_admin::TuningView,
        crate::application::content_admin::TuningApplied,
        content::TuningSave,
        crate::application::content_admin::FeatureView,
        crate::application::content_admin::GuildSettingView,
        crate::application::content_admin::QuestDropView,
        crate::application::content_admin::EnhanceRatioView,
        crate::application::content_admin::EnchantRatioView,
        crate::application::content_admin::EditRequest,
        crate::infrastructure::content_edits::ContentEdit,
        crate::infrastructure::content_edits::ContentVersion,
        content::ContentState,
        crate::application::world_admin::WorldView,
        crate::application::world_admin::PortView,
        crate::application::world_admin::ChannelView,
        crate::application::world_admin::MemberView,
        crate::application::world_admin::MapView,
        crate::application::world_admin::RelayView,
        crate::application::world_admin::GroupView,
        crate::application::world_admin::ContentVersionView,
        content::NewEdit,
        content::Created,
        content::Operation,
        content::Publish,
        content::Published,
        crate::infrastructure::maintenance::Plan,
        crate::application::client_versions::ClientVersionsView,
        crate::infrastructure::client_dist_store::StoreView,
        crate::infrastructure::client_dist_store::VersionSummary,
        crate::infrastructure::launcher_news::NewsRow,
        client_versions::SetMinimum,
        client_versions::WithdrawVersion,
        client_versions::Withdrawn,
        client_versions::NewNews,
        client_versions::NewsCreated,
        client_versions::NewsVisibility,
        crate::application::client_drafts::DraftView,
        crate::application::client_drafts::PublishedFile,
        crate::infrastructure::client_drafts::DraftRow,
        crate::infrastructure::client_drafts::ItemRow,
        crate::infrastructure::client_drafts::JobRow,
        client_versions::DraftPath,
        client_versions::DraftOperation,
        client_versions::JobQueued,
        client_versions::PublishDraft,
        client_versions::DraftPublished
    ))
)]
pub struct ApiDoc;

/// OpenAPI document of the panel API, as committed in web/admin/openapi.json.
pub fn openapi_json() -> String {
    let mut doc = ApiDoc::openapi();
    doc.info.version = env!("CARGO_PKG_VERSION").into();
    doc.info.license = None;
    doc.to_pretty_json().unwrap_or_default() + "\n"
}

/// API router; with `ui_dir` the built single-page app is served for every other path.
pub fn router(state: AdminState, ui_dir: Option<&Path>) -> Router {
    let api = Router::new()
        .route("/api/session/login", post(login))
        .route("/api/launcher/login", post(launcher_login))
        .route("/api/launcher/ticket", post(launcher_ticket))
        .route("/api/launcher/logout", post(launcher_logout))
        .route("/api/session/register", post(register))
        .route("/api/me", get(me))
        .route("/api/me/password", post(my_password))
        .route("/api/session", get(session))
        .route("/api/session/logout", post(logout))
        .route("/api/audit", get(audit))
        .route("/api/accounts", get(accounts::list).post(accounts::create))
        .route("/api/accounts/{username}/role", post(accounts::set_role))
        .route(
            "/api/accounts/{username}/password",
            post(accounts::set_password),
        )
        .route(
            "/api/accounts/{username}/status",
            post(accounts::set_status),
        )
        .route(
            "/api/accounts/{username}/characters",
            get(characters::of_account),
        )
        .route("/api/me/characters", get(characters::mine))
        .route("/api/characters/{cid}", get(characters::sheet))
        .route("/api/characters/{cid}/items", post(characters::change_item))
        .route(
            "/api/characters/{cid}/inventory/move",
            post(characters::move_item),
        )
        .route(
            "/api/characters/{cid}/inventory/sort",
            post(characters::sort_inventory),
        )
        .route("/api/characters/{cid}/cash", post(characters::adjust_cash))
        .route(
            "/api/characters/{cid}/pets",
            get(characters::pets).post(characters::add_pet),
        )
        .route(
            "/api/characters/{cid}/pets/{pet}/remove",
            post(characters::remove_pet),
        )
        .route("/api/pets/types", get(characters::pet_types))
        .route(
            "/api/characters/{cid}/items/{item}/remove",
            post(characters::remove_item),
        )
        .route(
            "/api/characters/{cid}/items/{item}/upgrade",
            get(characters::upgrade_options).post(characters::upgrade_item),
        )
        .route(
            "/api/characters/{cid}/items/{item}/upgrade/preview",
            post(characters::upgrade_preview),
        )
        .route("/api/items", get(characters::catalog))
        .route("/api/items/catalog", get(characters::picker))
        .route("/api/items/categories", get(characters::trade_categories))
        .route("/api/status-effects", get(characters::effects_catalog))
        .route("/api/shops", get(content::shops))
        .route("/api/shops/{shop_id}", get(content::shop))
        .route("/api/cash-shop/categories", get(content::cash_categories))
        .route(
            "/api/tuning",
            get(content::tuning).post(content::save_tuning),
        )
        .route("/api/tuning/events/{key}", get(content::event_detail))
        .route(
            "/api/tuning/schedule",
            get(content::schedule).post(content::register_event),
        )
        .route(
            "/api/tuning/schedule/{name}",
            axum::routing::delete(content::remove_event),
        )
        .route(
            "/api/tuning/market-auto",
            get(content::market_auto).post(content::save_market_auto),
        )
        .route("/api/content", get(content::content_state))
        .route("/api/world", get(world::world))
        .route("/api/client-versions", get(client_versions::view))
        .route(
            "/api/client-versions/minimum",
            post(client_versions::set_minimum),
        )
        .route(
            "/api/client-versions/withdraw",
            post(client_versions::withdraw),
        )
        .route("/api/client-versions/news", post(client_versions::add_news))
        .route(
            "/api/client-versions/news/{id}/hidden",
            post(client_versions::set_news_hidden),
        )
        .route("/api/client-versions/draft", get(client_versions::draft))
        .route("/api/client-versions/files", get(client_versions::files))
        .route(
            "/api/client-versions/draft/remove",
            post(client_versions::remove_file),
        )
        .route(
            "/api/client-versions/draft/drop",
            post(client_versions::drop_change),
        )
        .route(
            "/api/client-versions/draft/discard",
            post(client_versions::discard),
        )
        .route(
            "/api/client-versions/draft/content",
            post(client_versions::request_content),
        )
        .route("/api/item-editor/items", get(items::list).post(items::save))
        .route("/api/item-editor/costumes", get(items::costumes))
        .route("/api/item-editor/items/{item_class}", get(items::detail))
        .route(
            "/api/item-editor/items/{item_class}/hide",
            post(items::hide),
        )
        .route(
            "/api/item-editor/items/{item_class}/remove",
            post(items::remove),
        )
        .route(
            "/api/item-editor/items/{item_class}/restore",
            post(items::restore),
        )
        .route("/api/item-editor/status", get(items::status))
        .route("/api/content/edits", post(content::create_edit))
        .route("/api/content/edits/{id}/withdraw", post(content::withdraw))
        .route("/api/content/publish", post(content::publish))
        .route(
            "/api/content/maintenance/cancel",
            post(content::cancel_maintenance),
        )
        .route(
            "/api/characters/{cid}/progression",
            post(characters::progression),
        )
        .route(
            "/api/characters/{cid}/progression/plan",
            get(characters::progression_plan),
        )
        .layer(SetResponseHeaderLayer::overriding(
            header::CACHE_CONTROL,
            HeaderValue::from_static("no-store"),
        ))
        .layer(DefaultBodyLimit::max(MAX_BODY))
        .layer(TimeoutLayer::with_status_code(
            StatusCode::REQUEST_TIMEOUT,
            Duration::from_secs(10),
        ))
        .with_state(state.clone());
    // Icons may be cached by the browser (the API is no-store).
    let icons = Router::new()
        .route("/api/icons/item/{icon}", get(content::item_icon))
        .route("/api/models/kit", get(models::kit))
        .route("/api/items/{item_class}/model", get(models::item_model))
        .with_state(state.clone());
    // Model kits: up to 64 MiB, with time to receive and check them.
    let kits = Router::new()
        .route("/api/item-editor/kits", post(items::upload_kit))
        .route("/api/item-editor/kits/{assets}", get(items::kit))
        .layer(SetResponseHeaderLayer::overriding(
            header::CACHE_CONTROL,
            HeaderValue::from_static("no-store"),
        ))
        .layer(DefaultBodyLimit::max(
            crate::infrastructure::item_kits::MAX_KIT_BYTES,
        ))
        .layer(TimeoutLayer::with_status_code(
            StatusCode::REQUEST_TIMEOUT,
            Duration::from_secs(120),
        ))
        .with_state(state.clone());
    // Client version drafts (game-launcher.md 4.10): a client file up to 256 MiB; publishing compresses the
    // changed files and computes deltas, which can take minutes for large packs.
    let client_files = Router::new()
        .route(
            "/api/client-versions/draft/file",
            axum::routing::put(client_versions::upload_file),
        )
        .route(
            "/api/client-versions/draft/publish",
            post(client_versions::publish_draft),
        )
        .layer(SetResponseHeaderLayer::overriding(
            header::CACHE_CONTROL,
            HeaderValue::from_static("no-store"),
        ))
        .layer(DefaultBodyLimit::max(
            usize::try_from(crate::infrastructure::client_tree::MAX_STAGED_FILE)
                .unwrap_or(usize::MAX),
        ))
        .layer(TimeoutLayer::with_status_code(
            StatusCode::REQUEST_TIMEOUT,
            Duration::from_secs(900),
        ))
        .with_state(state.clone());
    let api = icons.merge(kits).merge(client_files).merge(api);
    let app = match ui_dir {
        Some(dir) => api
            .fallback_service(ServeDir::new(dir).fallback(ServeFile::new(dir.join("index.html")))),
        None => api,
    };
    app.layer(SetResponseHeaderLayer::if_not_present(
        header::X_CONTENT_TYPE_OPTIONS,
        HeaderValue::from_static("nosniff"),
    ))
    .layer(SetResponseHeaderLayer::if_not_present(
        header::X_FRAME_OPTIONS,
        HeaderValue::from_static("DENY"),
    ))
    .layer(SetResponseHeaderLayer::if_not_present(
        header::REFERRER_POLICY,
        HeaderValue::from_static("no-referrer"),
    ))
    .layer(SetResponseHeaderLayer::if_not_present(
        header::CONTENT_SECURITY_POLICY,
        HeaderValue::from_static(
            "default-src 'self'; img-src 'self' data:; style-src 'self' 'unsafe-inline'; \
             frame-ancestors 'none'; base-uri 'none'; form-action 'self'",
        ),
    ))
}

/// Error body of every refused request.
#[derive(Debug, Serialize, ToSchema)]
pub struct ApiError {
    /// Stable machine-readable code.
    code: &'static str,
    message: String,
}

enum Refusal {
    Admin(AdminError),
    Csrf,
    Origin,
}

impl From<AdminError> for Refusal {
    fn from(error: AdminError) -> Self {
        Self::Admin(error)
    }
}

impl IntoResponse for Refusal {
    fn into_response(self) -> Response {
        let (status, code, message): (StatusCode, &'static str, String) = match self {
            // A refused client version change says why (the store's own message, never a path outside the client).
            Self::Admin(AdminError::ClientRefused(text)) => {
                (StatusCode::CONFLICT, "cliente_recusado", text)
            }
            other => {
                let (status, code, message) = match other {
                    Self::Csrf => (
                        StatusCode::FORBIDDEN,
                        "csrf",
                        "Recarregue a página e tente de novo.",
                    ),
                    Self::Origin => (
                        StatusCode::FORBIDDEN,
                        "origem_recusada",
                        "Origem da requisição recusada.",
                    ),
                    Self::Admin(error) => match error {
                        AdminError::InvalidCredentials => (
                            StatusCode::UNAUTHORIZED,
                            "credenciais_invalidas",
                            "Login ou senha inválidos, ou conta sem acesso ao painel.",
                        ),
                        AdminError::RateLimited => (
                            StatusCode::TOO_MANY_REQUESTS,
                            "muitas_tentativas",
                            "Muitas tentativas. Aguarde um minuto.",
                        ),
                        AdminError::Busy => (
                            StatusCode::SERVICE_UNAVAILABLE,
                            "autenticacao_ocupada",
                            "Autenticação ocupada. Tente de novo.",
                        ),
                        AdminError::Unauthenticated => (
                            StatusCode::UNAUTHORIZED,
                            "sessao_encerrada",
                            "Sessão encerrada. Entre de novo.",
                        ),
                        AdminError::Forbidden => (
                            StatusCode::FORBIDDEN,
                            "papel_insuficiente",
                            "Seu papel não permite esta ação.",
                        ),
                        AdminError::InvalidInput => (
                            StatusCode::BAD_REQUEST,
                            "entrada_invalida",
                            "Dados inválidos.",
                        ),
                        AdminError::NotFound => {
                            (StatusCode::NOT_FOUND, "nao_encontrado", "Não encontrado.")
                        }
                        AdminError::Exists => (
                            StatusCode::CONFLICT,
                            "conta_existente",
                            "Já existe uma conta com esse login.",
                        ),
                        AdminError::RepeatedOperation => (
                            StatusCode::CONFLICT,
                            "operacao_repetida",
                            "Esta operação já foi aplicada.",
                        ),
                        AdminError::Online => (
                            StatusCode::CONFLICT,
                            "precisa_estar_offline",
                            "O personagem está no jogo. Saia do jogo (ou desconecte) e tente de novo.",
                        ),
                        AdminError::ItemRefused(name) => {
                            (StatusCode::CONFLICT, "item_recusado", item_refusal(&name))
                        }
                        AdminError::NotEditable => (
                            StatusCode::BAD_REQUEST,
                            "fora_do_perfil",
                            "O jogo recusou a mudança: item inválido para essa operação, ou personagem fora do perfil do laboratório (o motivo fica no log do servidor).",
                        ),
                        AdminError::ContentUnavailable => (
                            StatusCode::SERVICE_UNAVAILABLE,
                            "conteudo_indisponivel",
                            "O conteúdo de itens do servidor não está carregado.",
                        ),
                        AdminError::Unchanged(why) => (
                            StatusCode::CONFLICT,
                            "sem_mudanca",
                            match why {
                                "nivel" => {
                                    "Nível alvo inválido: precisa ser maior que o atual e até o nível máximo."
                                }
                                "sem_pendentes" => "Não há edições pendentes para publicar.",
                                "mover" => "O item já está nesse espaço.",
                                "organizar" => "O inventário já está organizado.",
                                "manutencao" => {
                                    "Já há uma manutenção agendada; cancele-a ou espere o reinício."
                                }
                                "item_base" => {
                                    "Itens base não são removidos: oculte o item ou restaure os valores originais."
                                }
                                "item_existente" => "Já existe um item com essa classe.",
                                "item_igual" => "Nada mudou em relação ao item atual.",
                                "kit_invalido" => {
                                    "Kit inválido: precisa ser o zip do add-on (kit.json, só models/ e materials/, sem caminhos fora deles, até 64 MiB)."
                                }
                                "kit_colide" => {
                                    "Um arquivo do kit já existe no cliente. Exporte o modelo e os materiais com nomes novos no add-on."
                                }
                                "kit_outro_modelo" => {
                                    "O kit não substitui o modelo deste item: exporte-o no add-on com o caminho do modelo original do item (o da prévia)."
                                }
                                "kit_de_outro_item" => {
                                    "Outro item já tem um kit com um destes arquivos. Restaure o modelo dele ou exporte com outro nome."
                                }
                                "modelo_sem_secao" => {
                                    "A categoria do item não tem modelo de roupa no player_costume.txt (use inner, avatar ou armadura)."
                                }
                                "sem_costume_type" => {
                                    "Não há CostumeType livre na faixa do editor."
                                }
                                "efeito" => {
                                    "O jogo recusou o efeito: tipo/nível inexistente, efeito do cliente ou que não pode substituir o atual."
                                }
                                _ => {
                                    "O jogo não fez nenhuma mudança (por exemplo, nível máximo, título já obtido ou AP no limite)."
                                }
                            },
                        ),
                        AdminError::NotEnough => (
                            StatusCode::CONFLICT,
                            "saldo_insuficiente",
                            "Saldo insuficiente para o débito.",
                        ),
                        AdminError::LastAdmin => (
                            StatusCode::CONFLICT,
                            "ultimo_admin",
                            "A última conta admin não pode perder o papel.",
                        ),
                        AdminError::Unavailable(_) => {
                            tracing::warn!("admin panel storage unavailable");
                            (
                                StatusCode::SERVICE_UNAVAILABLE,
                                "indisponivel",
                                "Banco de dados indisponível.",
                            )
                        }
                        AdminError::ClientRefused(_) => (
                            StatusCode::CONFLICT,
                            "cliente_recusado",
                            "Mudança do cliente recusada.",
                        ),
                    },
                };
                (status, code, message.to_owned())
            }
        };
        // The code is a fixed label; request values and the message's details stay out.
        if code != "sessao_encerrada" {
            tracing::warn!(code, status = status.as_u16(), "panel request refused");
        }
        (status, Json(ApiError { code, message })).into_response()
    }
}

/// The game's GiveItem/DestroyItem failure names (GiveError) as panel messages.
fn item_refusal(name: &str) -> &'static str {
    match name {
        "InvalidItemClass" => "Classe de item inexistente no conteúdo do servidor.",
        "DestroyItemFail_NotEnoughItem" => "O personagem não tem essa quantidade do item.",
        "DestroyItemFail_InvalidRequest" => "Pedido de item inválido.",
        "GiveItemFail_ExceedBundleCount" => "A quantidade passa do limite de pilhas do inventário.",
        "GiveItemFail_UniqueConstraint" => "Item único: o personagem já tem um.",
        "GiveItemFail_NoEmptySlot" => "Sem espaço livre no inventário.",
        "no-enhance" => "Este item não tem refino (EnhanceType).",
        "enhance-level" => "Nível de refino fora dos níveis do tipo do item.",
        "enhance-value" => "O refino precisa ser um número.",
        "not-enchantable" => "Este item não aceita encantamento.",
        "unknown-enchant" => "Encantamento inexistente no conteúdo.",
        "wrong-slot" => "Esse encantamento é do outro lado (prefixo/sufixo).",
        "not-available" => "Esse encantamento não serve para este item (restrição do scroll).",
        "equipped" => "O item está vestido: desequipe-o antes de removê-lo.",
        "timed-enchant" => "Encantamentos temporários não são editados pelo painel.",
        "enchant-argument" => "Valor do encantamento fora da faixa do scroll.",
        _ => {
            "Pedido fora do que o servidor já migrou (por exemplo, item com atributos ou que expira)."
        }
    }
}

fn peer(parts_extensions: &axum::http::Extensions) -> Option<IpAddr> {
    parts_extensions
        .get::<ConnectInfo<SocketAddr>>()
        .map(|ConnectInfo(addr)| addr.ip())
}

/// Same-origin check for state-changing requests (login included, against login CSRF).
fn check_origin(headers: &HeaderMap) -> Result<(), Refusal> {
    if headers
        .get("sec-fetch-site")
        .is_some_and(|v| v.as_bytes() != b"same-origin" && v.as_bytes() != b"none")
    {
        return Err(Refusal::Origin);
    }
    let Some(origin) = headers.get(header::ORIGIN) else {
        return Ok(());
    };
    let host = headers.get(header::HOST).ok_or(Refusal::Origin)?;
    let origin = origin.to_str().map_err(|_| Refusal::Origin)?;
    let host = host.to_str().map_err(|_| Refusal::Origin)?;
    match origin
        .strip_prefix("http://")
        .or_else(|| origin.strip_prefix("https://"))
    {
        Some(rest) if rest == host => Ok(()),
        _ => Err(Refusal::Origin),
    }
}

fn cookie_token(headers: &HeaderMap) -> Option<SessionToken> {
    headers
        .get_all(header::COOKIE)
        .iter()
        .filter_map(|v| v.to_str().ok())
        .flat_map(|v| v.split(';'))
        .filter_map(|pair| pair.trim().split_once('='))
        .find(|(name, _)| *name == COOKIE)
        .and_then(|(_, value)| SessionToken::parse(value))
}

/// An authenticated panel request. Methods other than GET/HEAD also pass the origin and
/// CSRF checks.
pub struct Authenticated {
    token: SessionToken,
    session: SessionAccount,
    peer: Option<IpAddr>,
}

impl Authenticated {
    fn require(&self, permission: Permission) -> Result<(), Refusal> {
        if self.session.role.is_some_and(|r| r.allows(permission)) {
            Ok(())
        } else {
            Err(AdminError::Forbidden.into())
        }
    }
}

impl FromRequestParts<AdminState> for Authenticated {
    type Rejection = Response;

    async fn from_request_parts(parts: &mut Parts, state: &AdminState) -> Result<Self, Response> {
        let mutating = !matches!(parts.method, Method::GET | Method::HEAD);
        if mutating {
            check_origin(&parts.headers).map_err(IntoResponse::into_response)?;
        }
        let token = cookie_token(&parts.headers)
            .ok_or_else(|| Refusal::from(AdminError::Unauthenticated).into_response())?;
        if mutating {
            let header = parts
                .headers
                .get(CSRF_HEADER)
                .and_then(|v| v.to_str().ok())
                .unwrap_or("");
            if !same_secret(header, &token.csrf()) {
                return Err(Refusal::Csrf.into_response());
            }
        }
        let session = state
            .auth
            .authorize(&token)
            .await
            .map_err(|e| Refusal::from(e).into_response())?;
        Ok(Self {
            token,
            session,
            peer: peer(&parts.extensions),
        })
    }
}

#[derive(Deserialize, ToSchema)]
pub struct LoginRequest {
    username: String,
    #[schema(value_type = String, format = Password)]
    password: Zeroizing<String>,
}

#[derive(Serialize, ToSchema)]
pub struct LauncherSessionResponse {
    /// Launcher session: send it as `Authorization: Bearer <session>` to get game tickets and to
    /// log out when the launcher closes.
    #[schema(value_type = String)]
    session: Zeroizing<String>,
    /// Longest life of the session if the launcher never logs out, in seconds.
    expires_in: u64,
}

#[derive(Serialize, ToSchema)]
pub struct LauncherTicketResponse {
    /// One-time game login ticket: start the client with `-launcher_ticket <ticket>`. Valid
    /// while the launcher session lasts.
    #[schema(value_type = String)]
    ticket: Zeroizing<String>,
}

#[derive(Serialize, ToSchema)]
pub struct SessionResponse {
    username: String,
    /// admin, gm, leitura, or null for an account that only sees its own data.
    #[schema(value_type = Option<String>, example = "admin")]
    role: Option<crate::domain::admin::PanelRole>,
    /// Send back in the X-CSRF-Token header of every POST/PUT/DELETE.
    csrf_token: String,
}

fn session_cookie(state: &AdminState, value: &str, max_age: u64) -> HeaderValue {
    let secure = if state.secure_cookie { "; Secure" } else { "" };
    HeaderValue::from_str(&format!(
        "{COOKIE}={value}; HttpOnly; SameSite=Strict; Path=/; Max-Age={max_age}{secure}"
    ))
    .unwrap_or_else(|_| HeaderValue::from_static("vindictus_admin=; Max-Age=0; Path=/"))
}

/// Log in with the game account's login and password; the account needs a panel role.
#[utoipa::path(post, path = "/api/session/login", request_body = LoginRequest,
    responses((status = 200, body = SessionResponse), (status = 401, body = ApiError),
              (status = 429, body = ApiError)))]
async fn login(
    State(state): State<AdminState>,
    ConnectInfoOpt(peer): ConnectInfoOpt,
    headers: HeaderMap,
    Json(request): Json<LoginRequest>,
) -> Result<Response, Refusal> {
    check_origin(&headers)?;
    let password = Zeroizing::new(request.password.as_bytes().to_vec());
    let granted = state.auth.login(&request.username, password, peer).await?;
    Ok(granted_response(&state, granted))
}

/// Launcher login (trilha L): login and password of any active account, with the panel's
/// throttle and lockout; opens a launcher session (bearer, no cookie, no panel access) that lasts
/// until the launcher logs out. A native launcher sends no Origin; a browser page of another
/// origin is refused like on the panel login.
#[utoipa::path(post, path = "/api/launcher/login", request_body = LoginRequest,
    responses((status = 200, body = LauncherSessionResponse), (status = 401, body = ApiError),
              (status = 429, body = ApiError)))]
async fn launcher_login(
    State(state): State<AdminState>,
    ConnectInfoOpt(peer): ConnectInfoOpt,
    headers: HeaderMap,
    Json(request): Json<LoginRequest>,
) -> Result<Json<LauncherSessionResponse>, Refusal> {
    check_origin(&headers)?;
    let password = Zeroizing::new(request.password.as_bytes().to_vec());
    let session = state
        .auth
        .launcher_login(&request.username, password, peer)
        .await?;
    Ok(Json(LauncherSessionResponse {
        session: Zeroizing::new(session.as_str().to_owned()),
        expires_in: crate::application::admin_session::LAUNCHER_SESSION_SECONDS,
    }))
}

/// One-time game ticket for Play, for the launcher session in `Authorization: Bearer`; it stays
/// valid while the session lasts.
#[utoipa::path(post, path = "/api/launcher/ticket",
    responses((status = 200, body = LauncherTicketResponse), (status = 401, body = ApiError)))]
async fn launcher_ticket(
    State(state): State<AdminState>,
    headers: HeaderMap,
) -> Result<Json<LauncherTicketResponse>, Refusal> {
    check_origin(&headers)?;
    let session = bearer_token(&headers).ok_or(Refusal::Admin(AdminError::Unauthenticated))?;
    let ticket = state.auth.launcher_ticket(&session).await?;
    Ok(Json(LauncherTicketResponse {
        ticket: Zeroizing::new(ticket.as_str().to_owned()),
    }))
}

/// The launcher closes: ends its session (`Authorization: Bearer`) and unspent tickets.
#[utoipa::path(post, path = "/api/launcher/logout",
    responses((status = 204), (status = 401, body = ApiError)))]
async fn launcher_logout(
    State(state): State<AdminState>,
    headers: HeaderMap,
) -> Result<StatusCode, Refusal> {
    check_origin(&headers)?;
    let session = bearer_token(&headers).ok_or(Refusal::Admin(AdminError::Unauthenticated))?;
    state.auth.launcher_logout(&session).await?;
    Ok(StatusCode::NO_CONTENT)
}

fn bearer_token(headers: &HeaderMap) -> Option<SessionToken> {
    headers
        .get(header::AUTHORIZATION)?
        .to_str()
        .ok()?
        .strip_prefix("Bearer ")
        .and_then(|value| SessionToken::parse(value.trim()))
}

/// Open registration: a new account without a panel role, logged in like a login. It only
/// sees its own data; an admin gives roles.
#[utoipa::path(post, path = "/api/session/register", request_body = LoginRequest,
    responses((status = 200, body = SessionResponse), (status = 400, body = ApiError),
              (status = 409, body = ApiError), (status = 429, body = ApiError)))]
async fn register(
    State(state): State<AdminState>,
    ConnectInfoOpt(peer): ConnectInfoOpt,
    headers: HeaderMap,
    Json(request): Json<LoginRequest>,
) -> Result<Response, Refusal> {
    check_origin(&headers)?;
    let password = Zeroizing::new(request.password.as_bytes().to_vec());
    let granted = state
        .auth
        .register(&request.username, password, peer)
        .await?;
    Ok(granted_response(&state, granted))
}

fn granted_response(state: &AdminState, granted: admin_session::LoginGranted) -> Response {
    let cookie = session_cookie(
        state,
        granted.token.as_str(),
        admin_session::SESSION_SECONDS,
    );
    let body = SessionResponse {
        username: granted.session.username,
        role: granted.session.role,
        csrf_token: granted.token.csrf(),
    };
    ([(header::SET_COOKIE, cookie)], Json(body)).into_response()
}

/// The logged-in account's own data (any account, with or without a panel role).
#[utoipa::path(get, path = "/api/me",
    responses((status = 200, body = crate::infrastructure::admin_accounts::AccountSummary),
              (status = 401, body = ApiError)))]
async fn me(
    State(state): State<AdminState>,
    auth: Authenticated,
) -> Result<Json<crate::infrastructure::admin_accounts::AccountSummary>, Refusal> {
    Ok(Json(
        admin_session::my_account(state.auth.pool(), &auth.session).await?,
    ))
}

#[derive(Deserialize, ToSchema)]
pub struct OwnPassword {
    #[schema(value_type = String, format = Password)]
    current_password: Zeroizing<String>,
    /// 12–128 bytes.
    #[schema(value_type = String, format = Password)]
    new_password: Zeroizing<String>,
}

/// Change the account's own password; every session of the account ends (log in again).
#[utoipa::path(post, path = "/api/me/password", request_body = OwnPassword,
    responses((status = 204), (status = 400, body = ApiError), (status = 401, body = ApiError),
              (status = 429, body = ApiError)))]
async fn my_password(
    State(state): State<AdminState>,
    auth: Authenticated,
    Json(body): Json<OwnPassword>,
) -> Result<Response, Refusal> {
    state
        .auth
        .change_own_password(
            &auth.session,
            Zeroizing::new(body.current_password.as_bytes().to_vec()),
            Zeroizing::new(body.new_password.as_bytes().to_vec()),
            auth.peer,
        )
        .await?;
    Ok((
        StatusCode::NO_CONTENT,
        [(header::SET_COOKIE, session_cookie(&state, "", 0))],
    )
        .into_response())
}

/// The current session, with its CSRF token.
#[utoipa::path(get, path = "/api/session",
    responses((status = 200, body = SessionResponse), (status = 401, body = ApiError)))]
async fn session(auth: Authenticated) -> Json<SessionResponse> {
    Json(SessionResponse {
        csrf_token: auth.token.csrf(),
        username: auth.session.username,
        role: auth.session.role,
    })
}

#[utoipa::path(post, path = "/api/session/logout",
    responses((status = 204), (status = 401, body = ApiError), (status = 403, body = ApiError)))]
async fn logout(State(state): State<AdminState>, auth: Authenticated) -> Result<Response, Refusal> {
    state
        .auth
        .logout(&auth.token, &auth.session, auth.peer)
        .await?;
    Ok((
        StatusCode::NO_CONTENT,
        [(header::SET_COOKIE, session_cookie(&state, "", 0))],
    )
        .into_response())
}

#[derive(Deserialize, IntoParams)]
#[into_params(parameter_in = Query)]
struct AuditQuery {
    /// Only events older than this id (next page).
    before_id: Option<i64>,
    action: Option<String>,
    target_kind: Option<String>,
    target_id: Option<String>,
    /// 1–200, default 50.
    limit: Option<i64>,
}

/// Audit events, newest first.
#[utoipa::path(get, path = "/api/audit", params(AuditQuery),
    responses((status = 200, body = Vec<AuditEntry>), (status = 400, body = ApiError),
              (status = 401, body = ApiError)))]
async fn audit(
    State(state): State<AdminState>,
    auth: Authenticated,
    Query(query): Query<AuditQuery>,
) -> Result<Json<Vec<AuditEntry>>, Refusal> {
    auth.require(Permission::Read)?;
    let filter = AuditFilter {
        before_id: query.before_id,
        action: query.action,
        target_kind: query.target_kind,
        target_id: query.target_id,
        limit: query.limit.unwrap_or(50),
    };
    Ok(Json(
        admin_session::audit_page(state.auth.pool(), filter).await?,
    ))
}

/// Peer address when the listener provides it (absent in in-process tests).
struct ConnectInfoOpt(Option<IpAddr>);

impl<S: Send + Sync> FromRequestParts<S> for ConnectInfoOpt {
    type Rejection = std::convert::Infallible;

    async fn from_request_parts(parts: &mut Parts, _: &S) -> Result<Self, Self::Rejection> {
        Ok(Self(peer(&parts.extensions)))
    }
}

/// Serve the panel until the listener fails or the task is aborted.
pub async fn serve(listener: tokio::net::TcpListener, app: Router) {
    let service = app.into_make_service_with_connect_info::<SocketAddr>();
    if axum::serve(listener, service).await.is_err() {
        tracing::warn!("admin panel listener stopped");
    }
}
