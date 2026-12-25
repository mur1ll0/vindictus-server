//! Selection for the explicit initialized first-Fiona laboratory profile.
use super::{
    character_lobby::{QueryConfig, UserKey},
    minimum_assets::Assets,
    minimum_character::MinimumError,
};
use crate::domain::character_costume::CostumeSet;
use crate::{
    domain::{
        character_load::{EmptyGear, State},
        character_stats::{self, Arithmetic, Stats},
        map_partition::{self, Channel, OutgoingPacket},
        skill_runtime::Cache,
    },
    protocol::{
        DEFAULT_MAX_BODY, character_list,
        minimum_map::{self as wire, Message},
    },
};
use sqlx::{PgPool, Row};

pub struct Selected {
    pub cid: i64,
    pub packets: Vec<OutgoingPacket>,
    pub look: OutgoingPacket,
    /// StoryEntity query state of the entered character.
    pub story: crate::domain::npc_talk::Session,
    /// ItemOwner.BuybackList (in memory for the entered character).
    pub buyback: Vec<super::minimum_shop::BuybackEntry>,
    /// ItemOwner.EnchantSession (in memory).
    pub enchant: Option<super::minimum_enchant::Session>,
    /// ItemOwner.DyeAmpleSession (in memory).
    pub dye: Option<crate::domain::dye_ample::Session>,
    /// SkillEnhanceSession and SkillManager.UpdatedEnhances.
    pub skill_enhance: super::minimum_skill_enhance::State,
    /// CharacterEntity.LogJournalID (OpenLog; 0 until opened or when it failed).
    pub log_journal: i64,
}
fn packet(message: Message<'_>) -> Result<OutgoingPacket, MinimumError> {
    Ok(OutgoingPacket {
        category: message.kind().category(),
        body: wire::encode(message.kind(), Some(&message), DEFAULT_MAX_BODY)
            .map_err(|_| MinimumError::Conflict)?
            .to_vec(),
    })
}
/// Logs which selection step refused and the error kind (no values), then passes the result
/// on: the client only sees the connection close (C4 MI6, Murael and Tsuko).
fn traced<T>(step: &'static str, result: Result<T, MinimumError>) -> Result<T, MinimumError> {
    if let Err(e) = &result {
        let kind = match e {
            MinimumError::State(_) => "state",
            MinimumError::Managers(_) => "managers",
            MinimumError::Customization(_) => "customization",
            MinimumError::Content(_) => "content",
            MinimumError::Database(_) => "database",
            MinimumError::Conflict => "conflict",
        };
        tracing::warn!(step, kind, "minimum selection step refused; values omitted");
    }
    result
}
/// Password/session admission is checked by the frontend before this storage boundary.
/// Stat arithmetic follows the explicit CLR profile, independently of body quantization.
pub async fn select(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    index: i32,
    config: QueryConfig,
    arithmetic: Arithmetic,
) -> Result<Selected, MinimumError> {
    // The list row the client chose (GetCharacters order, as the list sends it). A character
    // waiting for deletion is not selectable (the frontend ignores it before this boundary).
    let ids = super::minimum_character_list::characters(pool, owner).await?;
    let cid = usize::try_from(index)
        .ok()
        .and_then(|i| ids.get(i))
        .filter(|c| !c.deleting())
        .ok_or(MinimumError::Conflict)?
        .cid;
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, owner, cid).await?;
    let row = sqlx::query(
        "SELECT dirty,region_code,map_state_info,is_connected,level,class::integer AS class FROM game_character_info WHERE id=$1",
    )
    .bind(cid)
    .fetch_one(&mut *tx)
    .await?;
    if row.try_get::<bool, _>("dirty")? || row.try_get::<bool, _>("is_connected")? {
        return traced("flags", Err(MinimumError::Conflict));
    }
    if let Some(shop) = assets.cash_shop.as_ref() {
        let contents = &shop.customize().status_effects;
        super::minimum_status_effect::log_in(&mut tx, contents, cid).await?;
    }
    // StatManager.CalculateBaseStat on load: the stored stats are a copy of the class stats of the
    // level plus the character's and the account's acquired titles, so another character of the
    // account acquiring a title changes them (C4 MI7: Murael and Tsuko were refused after DeliaLab
    // gained titles). The copy is written again before the stats are checked and projected.
    traced(
        "stats.recalculate",
        super::minimum_growth::calculate_base_stat(&mut tx, assets, cid).await,
    )?;
    // CafeManager.OnLogIn (HomeCafeBonus) before the entry state is projected.
    let level: i32 = row.try_get("level")?;
    let cafe = traced(
        "cafe",
        super::minimum_home_cafe::login(&mut tx, assets, owner, cid, level).await,
    )?;
    let user_cafe_type = super::minimum_home_cafe::account_cafe_type(&mut tx, owner.uid).await?;
    let view = traced(
        "view",
        view(&mut tx, owner, assets, cid, config, arithmetic, false, 0).await,
    )?;
    let look = view.look;
    let equipment = view.equipment;
    let mut packets = vec![
        packet(Message::LoginOk {
            region_code: map_partition::login_ok_region_code(row.try_get("region_code")?),
            time: map_partition::utility_epoch_seconds(
                super::lab_clock::utc_now().map_err(|_| MinimumError::Conflict)?,
            ),
            limited: 0,
            facebook_token: Some(""),
            // UserInfo defaults / UserCareType.Nothing / UserCareState.Nothing.
            // Zero means CareUser + Promise and incorrectly enters the event lobby.
            user_care_type: -1,
            user_care_next_state: -1,
            map_state_info: u8::try_from(row.try_get::<i16, _>("map_state_info")?)
                .map_err(|_| MinimumError::Conflict)?,
        })?,
        packet(Message::NoticeGameEnvironment {
            // UserInfo.CafeType: the account-level HomeCafeBonus type of the login.
            cafe_type: user_cafe_type,
            is_otp: false,
        })?,
        view.common,
        view.stat,
    ];
    // InGame.OnEnter: the Title observer (TitleListMessage) after the Stat observer.
    if let Some(titles) = traced(
        "titles",
        super::minimum_growth::title_list_packet(&mut tx, assets, cid, &[]).await,
    )? {
        packets.push(titles);
    }
    // InGame.OnEnter forces the Skill observer (SkillListMessage) and QueryAP
    // (APMessage) after the Stat observer, without a client query.
    if assets.skills.is_some() {
        let (level, class): (i32, i32) = (row.try_get("level")?, row.try_get("class")?);
        packets.push(traced(
            "skills",
            super::minimum_skills::packet(&mut tx, owner, assets, cid, level, class).await,
        )?);
        packets.push(super::minimum_ap::packet(traced(
            "ap",
            super::minimum_ap::current(&mut tx, owner, assets, cid, arithmetic).await,
        )?)?);
    }
    // ItemServiceProxy.Open: QueryManufactureInfo before the item observer syncs (sent
    // when the manufacture contents are loaded).
    if assets.enhance.is_some() {
        packets.push(super::minimum_manufacture::query(&mut tx, cid).await?);
    }
    packets.push(traced(
        "inventory",
        super::minimum_inventory::load(&mut tx, owner, assets, cid, Some(equipment)).await,
    )?);
    packets.extend(cafe.packets);
    sqlx::query("INSERT INTO game_user_info(nexon_sn,last_login_cid,prologue_played) VALUES($1,$2,false) ON CONFLICT(nexon_sn) DO UPDATE SET last_login_cid=EXCLUDED.last_login_cid").bind(owner.uid).bind(cid).execute(&mut *tx).await?;
    sqlx::query("UPDATE game_character_info SET is_connected=true WHERE id=$1")
        .bind(cid)
        .execute(&mut *tx)
        .await?;
    sqlx::query("UPDATE game_micro_play_status SET current_quest_utf16=NULL WHERE cid=$1")
        .bind(cid)
        .execute(&mut *tx)
        .await?;
    tx.commit().await?;
    Ok(Selected {
        cid,
        packets,
        look,
        story: Default::default(),
        buyback: Vec::new(),
        enchant: None,
        dye: None,
        skill_enhance: Default::default(),
        log_journal: 0,
    })
}
/// StatusEffectManager.StatusEffectStat: the StatAdder of the stored exported effects.
pub(super) async fn status_stats(
    tx: &mut sqlx::Transaction<'_, sqlx::Postgres>,
    assets: &Assets,
    cid: i64,
) -> Result<Stats, MinimumError> {
    let Some(shop) = assets.cash_shop.as_ref() else {
        return Ok(Stats::default());
    };
    let (active, _) =
        super::minimum_status_effect::load(tx, &shop.customize().status_effects, cid).await?;
    Ok(Stats::from_named(
        &crate::domain::status_effect::stat_adder(&active),
    ))
}
/// StatManager FinalStat[INT] (CalculateItemStat, then ApplyStatSkills) for
/// SkillEffect.CalculateAPTime, with the stored status effects' stats.
pub(super) async fn final_int(
    tx: &mut sqlx::Transaction<'_, sqlx::Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    cache: &Cache,
    arithmetic: Arithmetic,
) -> Result<i32, MinimumError> {
    let base = super::minimum_growth::base_stats(tx, assets, cid).await?;
    let gear = super::minimum_equipment::load(tx, owner, assets, cid).await?;
    if !gear.bonus.skills.is_empty() {
        return Err(MinimumError::Conflict);
    }
    let items = gear
        .projection
        .item_stats(&gear.bonus.stats, cache)
        .map_err(|_| MinimumError::Conflict)?;
    // BaseStat + ItemStat + StatusEffect.StatusEffectStat (the exported effects).
    let total = Stats::from_base(&base)
        .add(&items.stats)
        .add(&status_stats(tx, assets, cid).await?);
    let stats = character_stats::apply_skills(&total, &items.armor_def, cache, false, arithmetic)
        .map_err(|_| MinimumError::Conflict)?;
    Ok(stats.stats.get(character_stats::Field::Int))
}
/// The initializer that created the character, from its initialization marker. The class
/// row can name a class without an initializer (class 10 in the Delia client test).
pub(super) async fn creating_initializer<'a>(
    tx: &mut sqlx::Transaction<'_, sqlx::Postgres>,
    assets: &'a Assets,
    cid: i64,
) -> Result<&'a super::fiona_initializer_profile::Profile, MinimumError> {
    let fingerprint: Vec<u8> = sqlx::query_scalar(
        "SELECT profile_sha256 FROM game_minimum_character_initialization WHERE cid=$1 AND initialized FOR SHARE",
    )
    .bind(cid)
    .fetch_optional(&mut **tx)
    .await?
    .ok_or(MinimumError::Conflict)?;
    assets
        .initializers()
        .by_fingerprint(&fingerprint)
        .ok_or(MinimumError::Conflict)
}
/// Skill runtime cache of the initialized first Fiona: the initializer's skills come
/// first (in row order), followed by skills learned later (LearnNewSkill).
pub(super) async fn skill_cache(
    tx: &mut sqlx::Transaction<'_, sqlx::Postgres>,
    assets: &Assets,
    cid: i64,
) -> Result<Cache, MinimumError> {
    let skills: Vec<(Vec<u8>, i32)> = sqlx::query_as(
        "SELECT skill_utf16,rank FROM game_skills WHERE cid=$1 ORDER BY row_id FOR SHARE",
    )
    .bind(cid)
    .fetch_all(&mut **tx)
    .await?;
    let initial = creating_initializer(tx, assets, cid).await?.skills();
    if skills.len() < initial.len() || skills.len() > 4096 {
        return Err(MinimumError::Conflict);
    }
    let mut cache = Cache::default();
    for (index, (key, rank)) in skills.iter().enumerate() {
        if let Some(expected) = initial.get(index) {
            if key != expected.key() {
                return Err(MinimumError::Conflict);
            }
            if *rank == expected.rank() {
                cache
                    .load_base(key, *rank, Some(expected.arguments()))
                    .map_err(|_| MinimumError::Conflict)?;
                continue;
            }
        }
        // A trained rank or a learned skill: SkillEffect.UpdateSkillArgument reads
        // SkillArgumentInfo of the final rank (set-bonus ranks are refused by the Gear
        // loader); no rank info removes the arguments.
        let contents = assets.skills.as_ref().ok_or(MinimumError::Conflict)?;
        let id = String::from_utf16(
            &key.as_chunks::<2>()
                .0
                .iter()
                .map(|a| u16::from_le_bytes(*a))
                .collect::<Vec<_>>(),
        )
        .map_err(|_| MinimumError::Conflict)?;
        let content = contents.get(&id).ok_or(MinimumError::Conflict)?;
        if !content.ranks.contains_key(rank) {
            cache
                .load_base(key, *rank, None)
                .map_err(|_| MinimumError::Conflict)?;
            continue;
        }
        let rows = content
            .arguments
            .get(rank)
            .map(|rows| {
                rows.iter()
                    .map(|(k, v)| {
                        crate::domain::skill_runtime::Argument::new(Some(k.clone()), *v)
                            .map_err(|_| MinimumError::Conflict)
                    })
                    .collect::<Result<Vec<_>, _>>()
            })
            .transpose()?
            .unwrap_or_default();
        cache
            .load_base(key, *rank, Some(&rows))
            .map_err(|_| MinimumError::Conflict)?;
    }
    Ok(cache)
}
pub(super) struct View {
    /// CharacterCommonInfo with the summary used by the lobby list.
    pub common: OutgoingPacket,
    /// UpdateStat after CalculateItemStat/CalculateFinalStat.
    pub stat: OutgoingPacket,
    pub look: OutgoingPacket,
    /// CostumeManager.CostumeInfo for CostumeUpdate.
    pub costume: Option<character_list::Costume>,
    /// Stored rows and rows after LoadItemCostumes, when projected.
    pub costumes: Option<(CostumeSet, CostumeSet)>,
    pub equipment: Vec<(i32, i64)>,
    /// QueryPlayerInfo.StatusEffectDict: the status effects of the equipped enchants.
    pub item_effects: Vec<(String, i32)>,
    /// WhoIs(Stat|Equipment) values for GameJoinMemberInfo.
    pub member: MemberBase,
    /// CharacterSummary.Pet: PetManager.CurrentPetStatusInfo.
    pub pet: Option<crate::protocol::pet::PetStatusInfo>,
}
/// CharacterSummary, Stats.GetDictionary, ArmorDefMap, ArmorHPMap and DestroyedDef.
pub(super) struct MemberBase {
    pub name: Option<String>,
    pub base_class: u8,
    pub level: i32,
    pub exp: i32,
    pub level_up_exp: i32,
    pub title: i32,
    pub title_count: i32,
    pub is_return: bool,
    pub is_event_jumping: bool,
    pub stats: Vec<(String, i32)>,
    pub def_map: std::collections::BTreeMap<i32, i32>,
    pub armor_hp: std::collections::BTreeMap<i32, i32>,
    pub destroyed_def: i32,
}
/// The selected character's member values (CharacterSummary and stats) in their own
/// read transaction.
pub(super) async fn view_member(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    config: QueryConfig,
    arithmetic: Arithmetic,
) -> Result<MemberBase, MinimumError> {
    let mut tx = pool.begin().await?;
    let v = view(&mut tx, owner, assets, cid, config, arithmetic, false, 0).await?;
    tx.commit().await?;
    Ok(v.member)
}
/// StatManager after CalculateBaseStat/CalculateItemStat/CalculateFinalStat for the
/// stored state (skill masteries enter through the skill cache).
struct Computed {
    gear: super::minimum_equipment::Loaded,
    stats: character_stats::FinalResult,
    dictionary: Vec<(&'static str, i32)>,
    armor_hp: std::collections::BTreeMap<i32, i32>,
}
async fn compute_stats(
    tx: &mut sqlx::Transaction<'_, sqlx::Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    arithmetic: Arithmetic,
) -> Result<Computed, MinimumError> {
    let row = sqlx::query(
        "SELECT dirty,level,class::integer AS class,str,dex,int,will,luck,hp,stamina FROM game_character_info WHERE id=$1",
    )
    .bind(cid)
    .fetch_one(&mut **tx)
    .await?;
    // StatManager.CalculateItemStat: GetMediumLoadWeight(Class, Level) of the character
    // itself (the initializer's level-1 value only for exports without the table).
    let base_load = {
        let class =
            u8::try_from(row.try_get::<i32, _>("class")?).map_err(|_| MinimumError::Conflict)?;
        let level: i32 = row.try_get("level")?;
        let table = assets
            .npc
            .as_ref()
            .and_then(|n| n.progression.as_ref())
            .and_then(|p| p.medium_load_weight(class, level));
        match table {
            Some(value) => crate::domain::character_load::BaseLoad::from_bits(value.to_bits())
                .map_err(|_| MinimumError::Conflict)?,
            None => assets.initializer.base_load(),
        }
    };
    let mut values = [0; 7];
    for (i, key) in ["str", "dex", "int", "will", "luck", "hp", "stamina"]
        .iter()
        .enumerate()
    {
        values[i] = row.try_get(*key)?;
    }
    // StatManager.CalculateBaseStat: class stats of the level (level 1 from the
    // initializer profile) plus the acquired and account titles' stats.
    let base = traced(
        "stats.base",
        super::minimum_growth::base_stats(tx, assets, cid).await,
    )?;
    if row.try_get::<bool, _>("dirty")? || values != *base.values() {
        return traced("stats.values", Err(MinimumError::Conflict));
    }
    let cache = traced("stats.skills", skill_cache(tx, assets, cid).await)?;
    let gear = traced(
        "stats.gear",
        super::minimum_equipment::load(tx, owner, assets, cid).await,
    )?;
    if !gear.bonus.skills.is_empty() {
        return traced("stats.gear_skills", Err(MinimumError::Conflict));
    }
    let items = gear
        .projection
        .item_stats(&gear.bonus.stats, &cache)
        .map_err(|_| MinimumError::Conflict)?;
    // BaseStat + ItemStat + StatusEffect.StatusEffectStat (the exported effects).
    let total = Stats::from_base(&base)
        .add(&items.stats)
        .add(&status_stats(tx, assets, cid).await?);
    let armor_hp = items.armor_hp.clone();
    let armor_def = items.armor_def.clone();
    let weight = items.weight;
    let l = if gear.projection.equipment.is_empty() {
        let mut load = State::new(gear.bonus.stats.clone());
        load.recalculate(
            Some(gear.bonus.stats.clone()),
            Some(EmptyGear),
            &cache,
            arithmetic,
            || Ok::<_, MinimumError>(base_load),
        )?;
        load.snapshot().clone()
    } else {
        crate::domain::character_load::equipped_x64(
            items,
            gear.bonus.stats.clone(),
            &cache,
            base_load,
            arithmetic,
        )
        .map_err(|_| MinimumError::Conflict)?
    };
    let stats = character_stats::apply_skills(&total, &armor_def, &cache, false, arithmetic)
        .map_err(|_| MinimumError::Conflict)?;
    let dictionary =
        character_stats::stat_dictionary(&stats.stats, weight, l.medium, l.heavy, l.penalty);
    Ok(Computed {
        gear,
        stats,
        dictionary,
        armor_hp,
    })
}
/// StatManager.OnSkillRankChanged/TitleChanged → CalculateFinalStat → PushUpdateStat:
/// the UpdateStat packet of the stored state and its FinalStat[INT].
pub(super) async fn update_stat(
    tx: &mut sqlx::Transaction<'_, sqlx::Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    arithmetic: Arithmetic,
) -> Result<(OutgoingPacket, i32), MinimumError> {
    let c = compute_stats(tx, owner, assets, cid, arithmetic).await?;
    let int = c.stats.stats.get(character_stats::Field::Int);
    Ok((
        packet(Message::UpdateStat {
            stat: Some(c.dictionary),
        })?,
        int,
    ))
}
/// Character state derived from persisted base stats, skills, Gear and costumes.
/// `project` applies LoadItemCostumes even for an empty Gear (UpdateItemStat path).
#[allow(clippy::too_many_arguments)]
pub(super) async fn view(
    tx: &mut sqlx::Transaction<'_, sqlx::Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    config: QueryConfig,
    arithmetic: Arithmetic,
    project: bool,
    query_id: i64,
) -> Result<View, MinimumError> {
    let bytes = super::minimum_character_list::load(
        tx,
        owner,
        assets.initializers(),
        assets.npc.as_ref().and_then(|n| n.progression.as_ref()),
        config,
        assets
            .initializer
            .policy()
            .get_integer("DeleteCharacterDelay")?,
        || super::lab_clock::utc_now().map_err(|_| MinimumError::Conflict),
        cid,
    )
    .await;
    let bytes = traced("view.summary", bytes)?;
    let Computed {
        gear,
        stats,
        dictionary,
        armor_hp,
    } = traced(
        "view.stats",
        compute_stats(tx, owner, assets, cid, arithmetic).await,
    )?;
    let mut summary = character_list::decode(&bytes, DEFAULT_MAX_BODY)
        .map_err(|_| MinimumError::Conflict)?
        .and_then(|m| m.characters)
        .and_then(|mut c| c.pop())
        .flatten()
        .ok_or(MinimumError::Conflict)?;
    // CharacterEntity.Summary: titles with TitleState.Acquired, except 999999.
    let acquired: i64 = sqlx::query_scalar(
        "SELECT count(*) FROM game_titles WHERE cid=$1 AND acquired AND title_id<>999999",
    )
    .bind(cid)
    .fetch_one(&mut **tx)
    .await?;
    summary.title_count = i32::try_from(acquired).map_err(|_| MinimumError::Conflict)?;
    // CharacterEntity.MakeSummary: Character.GuildId and GuildName (regular members).
    let (guild_id, guild_name, _) = super::guild::brief_on(tx, cid).await?;
    summary.guild_id = guild_id;
    summary.guild_name = Some(guild_name.as_str());
    // CharacterEntity.CafeType: the HomeCafeBonus type set by HomeCafeBonus.OnLogIn.
    summary.cafe_type = super::minimum_home_cafe::cafe_type(tx, owner.uid, cid).await?;
    // CharacterEntity.MakeSummary: Pets.CurrentPetStatusInfo (the town look shows the pet).
    summary.pet = traced(
        "view.pet",
        super::minimum_pet::current_info(tx, owner.uid, assets).await,
    )?;
    let mut costumes = None;
    if project || !gear.projection.equipment.is_empty() {
        let before = super::character_costumes::load_for_constructor(tx, cid)
            .await
            .map_err(|_| MinimumError::Conflict)?;
        let mut after = before.clone();
        gear.projection
            .load_costumes_x64(&mut after)
            .map_err(|_| MinimumError::Conflict)?;
        summary.costume = Some(
            crate::application::lobby_costume::project(&after)
                .map_err(|_| MinimumError::Conflict)?,
        );
        costumes = Some((before, after));
    }
    let look =
        Channel::encode_look_summary(cid, Some(&summary)).map_err(|_| MinimumError::Conflict)?;
    let member = MemberBase {
        name: summary.character_id.map(str::to_owned),
        base_class: summary.base_character,
        level: summary.level,
        exp: summary.exp,
        level_up_exp: summary.level_up_exp,
        title: summary.title,
        title_count: summary.title_count,
        is_return: summary.is_return,
        is_event_jumping: summary.is_event_jumping,
        stats: dictionary
            .iter()
            .map(|(k, v)| ((*k).to_owned(), *v))
            .collect(),
        def_map: stats.armor_def.clone(),
        armor_hp,
        destroyed_def: stats.destroyed_def,
    };
    Ok(View {
        common: packet(Message::CharacterCommonInfo {
            query_id,
            info: Some(summary.clone()),
        })?,
        stat: packet(Message::UpdateStat {
            stat: Some(dictionary),
        })?,
        look,
        pet: summary.pet.clone(),
        costume: summary.costume,
        costumes,
        equipment: gear.projection.equipment,
        item_effects: gear.effects,
        member,
    })
}
/// InGame QueryCharacterCommonInfoMessage for the selected character's own CID:
/// WhoIs(Costume) → CharacterCommonInfoMessage with the request QueryID.
pub async fn common_info(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    query_id: i64,
    config: QueryConfig,
    arithmetic: Arithmetic,
) -> Result<OutgoingPacket, MinimumError> {
    tokio::time::timeout(std::time::Duration::from_secs(15), async {
        let mut tx = super::fiona_character_state::owned_first_fiona(pool, owner, cid).await?;
        let connected: bool =
            sqlx::query_scalar("SELECT is_connected FROM game_character_info WHERE id=$1")
                .bind(cid)
                .fetch_one(&mut *tx)
                .await?;
        if !connected {
            return Err(MinimumError::Conflict);
        }
        let view = view(
            &mut tx, owner, assets, cid, config, arithmetic, false, query_id,
        )
        .await?;
        tx.commit().await?;
        Ok(view.common)
    })
    .await
    .map_err(|_| MinimumError::Conflict)?
}
/// Clears every connection mark when the game frontend starts: no connection survives a
/// restart, and a mark left by a stopped process refused the next selection (step "flags").
/// Returns how many characters were still marked.
pub async fn disconnect_all(pool: &PgPool) -> Result<u64, MinimumError> {
    Ok(sqlx::query(
        "UPDATE game_character_info SET is_connected=false,channel=NULL WHERE is_connected",
    )
    .execute(pool)
    .await?
    .rows_affected())
}
pub async fn disconnect(pool: &PgPool, cid: i64) -> Result<(), MinimumError> {
    sqlx::query("UPDATE game_character_info SET is_connected=false,channel=NULL WHERE id=$1")
        .bind(cid)
        .execute(pool)
        .await?;
    Ok(())
}
