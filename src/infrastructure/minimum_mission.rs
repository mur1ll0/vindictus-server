//! Mission entry composition: the QueryMicroPlayInfo(InitItemDropEntities) answer as a
//! GameStartGranted message, from the digest and the generated sector sequence.
use super::{
    character_lobby::{QueryConfig, UserKey},
    minimum_assets::Assets,
    minimum_character::MinimumError,
};
use crate::domain::map_partition::OutgoingPacket;
use crate::domain::{
    character_stats::Arithmetic,
    mission::{
        self as domain, ItemSlotInfo, MissionContents, MissionError, MissionRandom, QuestDigest,
        SectorInfos, SlotSource,
    },
};
use crate::protocol::mission::{
    self as wire, AcceptQuest, ConnectionRequest, DropErg, DropGoldCore, Erg, EvilCoreInfo,
    GameInfo, GetItem, LaunchShipGranted, Message, PartyMember, PutErg, Ship, ShipOption,
};
use crate::protocol::{
    inventory::Dict,
    mission::{
        BattleInventory, Consumable, CostumeField, GameStartGranted, JoinMember, QuestSector,
        QuestSectors, SectorConnection, StrDict, TreasureBox, TrialFactor,
    },
};
use rand_core::{OsRng, RngCore};
use regex::{Regex, RegexBuilder};
use sqlx::PgPool;
use std::sync::atomic::{AtomicI64, Ordering};

/// Uniform operating-system randomness for the unseeded System.Random of the builder.
pub struct OsMissionRandom;
impl MissionRandom for OsMissionRandom {
    fn next(&mut self) -> i32 {
        loop {
            let v = (OsRng.next_u32() >> 1) as i32;
            if v != i32::MAX {
                return v;
            }
        }
    }
    fn next_range(&mut self, min: i32, max: i32) -> i32 {
        if max <= min {
            return min;
        }
        let span = (i64::from(max) - i64::from(min)) as u64;
        // Rejection sampling keeps the draw uniform.
        let zone = u64::MAX - (u64::MAX % span);
        loop {
            let v = OsRng.next_u64();
            if v < zone {
                return (i64::from(min) + (v % span) as i64) as i32;
            }
        }
    }
    fn next_double(&mut self) -> f64 {
        (OsRng.next_u64() >> 11) as f64 * (1.0 / (1_u64 << 53) as f64)
    }
}

/// QuestSectorInfos on the wire (empty drop dictionaries, no altar or boss list entries).
pub fn sectors_wire(infos: &SectorInfos) -> QuestSectors {
    QuestSectors {
        current_group: infos.current_group,
        starting_group: infos.starting_group,
        sectors: Some(
            infos
                .sectors
                .iter()
                .map(|s| {
                    Some(QuestSector {
                        group_id: s.group_id,
                        bsp: s.bsp.clone(),
                        entities: Some(s.entities.iter().cloned().map(Some).collect()),
                        connections: Some(
                            s.connections
                                .iter()
                                .map(|c| {
                                    Some(SectorConnection {
                                        from: c.from,
                                        from_trigger: Some(c.from_trigger.clone()),
                                        to: c.to,
                                        to_spawn: Some(c.to_spawn.clone()),
                                    })
                                })
                                .collect(),
                        ),
                        item_drop_entity: StrDict(Some(s.item_drop_entity.clone())),
                        weak_point_entity: StrDict(Some(Vec::new())),
                        trial_factors: Some(
                            s.trial_factors
                                .iter()
                                .map(|(m, g, name, sector)| {
                                    Some(TrialFactor {
                                        group_number: *g,
                                        trial_mod: *m,
                                        trial_name: name.clone(),
                                        sector_group_id: *sector,
                                    })
                                })
                                .collect(),
                        ),
                        treasure_boxes: Some(
                            s.treasure_boxes
                                .iter()
                                .map(|(g, name)| {
                                    Some(TreasureBox {
                                        group_id: *g,
                                        entity_name: name.clone(),
                                        is_visible: false,
                                        is_opened: false,
                                    })
                                })
                                .collect(),
                        ),
                        save_required: s.save_required,
                        last_used_spawn_point: None,
                    })
                })
                .collect(),
        ),
        treasure_box_max_count: 0,
        altar_status: Some(Vec::new()),
        boss_killed: Some(Vec::new()),
    }
}

/// BattleServiceProxy.StartGame (non-DS): GameStartGranted from QueryMicroPlayInfo.
pub fn game_start_granted(
    digest: &QuestDigest,
    infos: &SectorInfos,
    difficulty: i32,
    timer_decreasing: bool,
    player_count: i32,
) -> GameStartGranted {
    GameStartGranted {
        quest_level: digest.quest_level,
        quest_time: digest.time_limit,
        hard_mode: i32::from(digest.hard_mode),
        solo_sector: digest.solo_sector,
        sectors: Some(sectors_wire(infos)),
        is_hunting_quest: digest.is_hunting_quest,
        init_game_time: digest.init_game_time,
        sector_move_game_time: digest.sector_move_game_time,
        difficulty,
        is_timer_decreasing: timer_decreasing,
        quest_started_player_count: player_count,
        new_slot: -1,
        new_key: -1,
        is_user_dedicated: false,
    }
}

/// Digest, sequence and GameStartGranted of a solo start (no story drops, no today quest).
pub fn preview(
    contents: &MissionContents,
    quest: &str,
    swear_id: i32,
    difficulty: i32,
    practice: bool,
) -> Result<GameStartGranted, MissionError> {
    contents.check_supported(quest, difficulty)?;
    let mut digest = contents.digest(quest, swear_id)?;
    contents.item_limit(&mut digest, swear_id, difficulty);
    let sequence =
        contents.sector_sequence(&digest, difficulty, practice, false, &mut OsMissionRandom)?;
    let infos = contents.info(quest, &sequence, practice)?;
    Ok(game_start_granted(&digest, &infos, difficulty, true, 1))
}

fn fail() -> MinimumError {
    MinimumError::Conflict
}
fn utf16(text: &str) -> Vec<u8> {
    text.encode_utf16().flat_map(u16::to_le_bytes).collect()
}
fn text(raw: &[u8]) -> Result<String, MinimumError> {
    let (pairs, rest) = raw.as_chunks::<2>();
    if !rest.is_empty() {
        return Err(fail());
    }
    String::from_utf16(
        &pairs
            .iter()
            .map(|c| u16::from_le_bytes(*c))
            .collect::<Vec<_>>(),
    )
    .map_err(|_| fail())
}

/// MicroPlayer.MakeMemberInfo for a player admitted by AddPlayer: WhoIs (summary,
/// stats, skills, equipment maps), QueryPlayerInfo (equipped items, status-effect
/// and ability lists), the battle inventory and the current pet. Vocations, SP-skill
/// enhancements, guilds and stored status effects are outside the migrated profile and
/// refused.
#[allow(clippy::too_many_arguments)]
pub async fn member_info(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    slot: i32,
    key: i32,
    item_limit: Option<&Regex>,
    settings: &[(String, String)],
    config: QueryConfig,
    arithmetic: Arithmetic,
) -> Result<HostMember, MinimumError> {
    let mut tx = pool.begin().await?;
    let view =
        super::minimum_selection::view(&mut tx, owner, assets, cid, config, arithmetic, false, 0)
            .await?;
    let guild = super::guild::member_bonus_on(&mut tx, assets, cid).await?;
    let vocation: Option<i32> =
        sqlx::query_scalar("SELECT vocation_class FROM game_vocations WHERE cid=$1")
            .bind(cid)
            .fetch_optional(&mut *tx)
            .await?;
    // WhoIs.StatusEffects: the exported effects; other stored effects are not migrated.
    let (effects, other) = match assets.cash_shop.as_ref() {
        Some(shop) => {
            super::minimum_status_effect::load(&mut tx, &shop.customize().status_effects, cid)
                .await?
        }
        None => {
            let count: i64 =
                sqlx::query_scalar("SELECT COUNT(*) FROM game_status_effects WHERE cid=$1")
                    .bind(cid)
                    .fetch_one(&mut *tx)
                    .await?;
            (Vec::new(), count != 0)
        }
    };
    if vocation.is_some() || other {
        return Err(fail());
    }
    let status_effects = super::minimum_status_effect::elements(
        &effects,
        super::minimum_status_effect::now_ticks()?,
    );
    // MakeMemberInfo: SkillManager.GetBriefSkillEnhanceData.
    let skill_enhances = super::minimum_skill_enhance::brief_data(&mut tx, cid).await?;
    // SkillManager.ToDictionary: base ranks without item skill ranks (refused by view).
    let skills: Vec<(Vec<u8>, i32)> = sqlx::query_as(
        "SELECT skill_utf16,rank FROM game_skills WHERE cid=$1 ORDER BY row_id LIMIT 4097",
    )
    .bind(cid)
    .fetch_all(&mut *tx)
    .await?;
    let sp: Vec<(i32, Option<Vec<u8>>)> = sqlx::query_as(
        "SELECT slot_id,skill_utf16 FROM game_sp_skills WHERE cid=$1 ORDER BY row_id LIMIT 257",
    )
    .bind(cid)
    .fetch_all(&mut *tx)
    .await?;
    if skills.len() > 4096 || sp.len() > 256 {
        return Err(fail());
    }
    let skills = skills
        .into_iter()
        .map(|(id, rank)| Ok((text(&id)?, rank)))
        .collect::<Result<Vec<_>, MinimumError>>()?;
    let mut sp_skills: Vec<(i32, Option<String>)> = Vec::new();
    for (slot_id, id) in sp {
        if sp_skills.iter().any(|(s, _)| *s == slot_id) {
            return Err(fail());
        }
        sp_skills.push((slot_id, id.map(|i| text(&i)).transpose()?));
    }
    // Gear.ToEquippedItemInfos: part → ItemClass of non-empty classes.
    let mut equipped: Vec<(i32, Option<String>)> = Vec::new();
    for (part, id) in &view.equipment {
        let class: Vec<u8> = sqlx::query_scalar(
            "SELECT item_class_utf16 FROM game_items WHERE id=$1 AND owner_id=$2",
        )
        .bind(id)
        .bind(cid)
        .fetch_one(&mut *tx)
        .await?;
        let class = text(&class)?;
        if !class.is_empty() && !equipped.iter().any(|(p, _)| p == part) {
            equipped.push((*part, Some(class)));
        }
    }
    // Gear.ToAbilityInfo: the item abilities of the equipped Combine Craft parts.
    let ability_list = match assets.enhance.as_ref() {
        Some(contents) => {
            let ids: Vec<i64> = view.equipment.iter().map(|(_, id)| *id).collect();
            let mut attributes = super::minimum_inventory::load_attributes(&mut tx, &ids).await?;
            let mut items: Vec<(String, crate::domain::item_attribute::Attributes)> = Vec::new();
            for (_, id) in &view.equipment {
                let class: Vec<u8> = sqlx::query_scalar(
                    "SELECT item_class_utf16 FROM game_items WHERE id=$1 AND owner_id=$2",
                )
                .bind(id)
                .bind(cid)
                .fetch_one(&mut *tx)
                .await?;
                items.push((text(&class)?, attributes.remove(id).unwrap_or_default()));
            }
            crate::domain::combine_craft::ability_list(
                contents.combine(),
                items.iter().map(|(c, a)| (c.as_str(), a.as_slice())),
            )
        }
        None => Vec::new(),
    };
    let quick = super::minimum_quickslot::load(&mut tx, assets, cid).await?;
    let held: Vec<(Vec<u8>, i32)> = sqlx::query_as(
        "SELECT item_class_utf16,count FROM game_items WHERE owner_id=$1 ORDER BY id LIMIT 4097",
    )
    .bind(cid)
    .fetch_all(&mut *tx)
    .await?;
    tx.commit().await?;
    let contents = assets.skills.as_ref().ok_or_else(fail)?;
    let economy = assets.economy.as_ref().ok_or_else(fail)?;
    let sub_weapon = utf16("SUBWEAPON");
    let mut slots = Vec::new();
    for (part, class) in super::minimum_quickslot::info(&quick)
        .classes
        .0
        .unwrap_or_default()
    {
        let Some(class) = class else { continue };
        let source = if class.starts_with("skill_") {
            SlotSource::Skill {
                info: contents
                    .get(&class)
                    .map(|c| c.use_type.is_some_and(|u| u != 0)),
                rank: skills.iter().find(|(id, _)| *id == class).map(|(_, r)| *r),
            }
        } else {
            let bytes = utf16(&class);
            let info = match assets.stats_index.class(Some(&bytes)) {
                None => None,
                Some(indexed) => {
                    let e = economy.get(indexed.source_index).ok_or_else(fail)?;
                    Some(ItemSlotInfo {
                        class: class.clone(),
                        sub_weapon: e.category.as_ref().map(|c| c.as_bytes())
                            == Some(&sub_weapon[..]),
                        quick_slot_max_stack: e.quick_slot_max_stack,
                        draft: e.draft,
                        alchemist_box: economy.is_alchemist_box(&bytes),
                    })
                }
            };
            let usable = held
                .iter()
                .filter(|(c, _)| *c == bytes)
                .try_fold(0_i32, |n, (_, count)| n.checked_add(*count))
                .ok_or_else(fail)?;
            SlotSource::Item { info, usable }
        };
        slots.push((part, class, source));
    }
    let consumables = domain::battle_inventory(
        slots,
        domain::multiplier(settings, "QuickSlotMultiplier", "SetQuickSlotLimit")
            .map_err(|_| fail())?,
        domain::multiplier(settings, "SubWeaponMultiplier", "SetSubWeaponLimit")
            .map_err(|_| fail())?,
        item_limit,
    )
    .map_err(|_| fail())?;
    let m = view.member;
    let (is_return, is_event_jumping) = (m.is_return, m.is_event_jumping);
    let join = JoinMember {
        order: slot,
        tag: slot,
        key,
        name: m.name,
        base_class: m.base_class,
        level: m.level,
        exp: m.exp,
        level_up_exp: m.level_up_exp,
        title_id: m.title,
        title_count: m.title_count,
        stats: StrDict(Some(m.stats)),
        battle_inventory: Some(BattleInventory {
            consumables: Dict(Some(
                consumables
                    .into_iter()
                    .map(|(part, c)| {
                        (
                            part,
                            Some(Consumable {
                                item_class: Some(c.class),
                                bring: c.bring,
                                used: 0,
                                draft: c.draft,
                                inner: Some(Vec::new()),
                            }),
                        )
                    })
                    .collect(),
            )),
        }),
        costume: CostumeField(view.costume.clone()),
        // AddPlayer: PetManager.SetForceCurrentPet(WhoIs.Summary.Pet), null without
        // active time left.
        pet: view.pet.clone().filter(|p| p.remain_active_time > 0),
        skill_list: StrDict(Some(skills)),
        sp_skills: Dict(Some(sp_skills)),
        vocation_skills: StrDict(Some(Vec::new())),
        // MakeMemberInfo: TransformCoolDown is null without a vocation.
        transform_cool_down: -1,
        skill_enhances: StrDict(Some(skill_enhances)),
        def_map: Dict(Some(m.def_map.into_iter().collect())),
        armor_hp_map: Dict(Some(m.armor_hp.into_iter().collect())),
        equipped_items: Dict(Some(equipped)),
        ability_list: Some(ability_list),
        status_effect_dict: StrDict(Some(view.item_effects.clone())),
        status_effects: Some(status_effects),
        destroyed_def: m.destroyed_def,
        is_teacher: false,
        is_assist: false,
        guild_level_bonus: StrDict(Some(
            guild.bonus.iter().map(|(k, v)| (k.clone(), *v)).collect(),
        )),
        is_alive: true,
    };
    Ok(HostMember {
        guild,
        join,
        is_return,
        is_event_jumping,
    })
}

/// A host's member info plus the CharacterSummary flags of its party entry.
pub struct HostMember {
    pub join: JoinMember,
    /// WhoIs GuildLevel and GuildLevelUpBonus of the member.
    pub guild: super::guild::MemberBonus,
    pub is_return: bool,
    pub is_event_jumping: bool,
}

/// RemoteCategory of the MicroPlay connection (ConnectionRequest.Category, P2P parent).
pub const MICRO_PLAY_CATEGORY: &str = "MicroPlayServiceCore.MicroPlayService";
/// GameStartGranted bodies reach ~240 KB; 102,400 is only MessageAnalyzer's log threshold.
pub const MAX_MISSION_BODY: usize = 4 * 1024 * 1024;
/// SystemMessageCategory.Dialog.
const DIALOG: u8 = 4;
/// PartyInfoState.
pub use crate::domain::party::party_state;

pub(super) fn packet(message: &Message) -> Result<OutgoingPacket, MinimumError> {
    let kind = message.kind();
    Ok(OutgoingPacket {
        category: kind.category(),
        body: wire::encode(kind, Some(message), MAX_MISSION_BODY)
            .map_err(|_| fail())?
            .to_vec(),
    })
}
/// InGame QueryRecommendShipMessage (the boat's "Loading Battle List"). A target quest asked
/// again within 2 s of the last answered query is Ignored. Otherwise the list holds the open
/// ships the party authority recommends (`ships`); an empty list makes the client offer
/// Create Party. Quest set 2000 (DS raids) needs the DS boss service, whose failure path
/// is an empty list.
pub fn recommend_ships(
    query: &wire::QueryRecommendShip,
    ships: Vec<Ship>,
    last_answered: &mut Option<std::time::Instant>,
    now: std::time::Instant,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    const COOLDOWN: std::time::Duration = std::time::Duration::from_millis(2000);
    let restriction = query.restriction.as_ref().ok_or_else(fail)?;
    let targeted = restriction.target_quest_id.as_deref() != Some("");
    let cooling = last_answered.is_some_and(|t| now.saturating_duration_since(t) <= COOLDOWN);
    let ignored = targeted && cooling;
    if !ignored && restriction.quest_set != 2000 {
        *last_answered = Some(now);
    }
    let ships = if ignored || restriction.quest_set == 2000 {
        Vec::new()
    } else {
        ships.into_iter().map(Some).collect()
    };
    Ok(vec![packet(&Message::ShipList(wire::ShipList {
        ignored,
        ships: Some(ships),
    }))?])
}
/// BattleServiceProxy.SendErrorMessage(Dialog, key, error).
pub(super) fn general_fail(key: &str, error: &str) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let text = if error == super::minimum_quest::DURING_POLYMORPH {
        "GameUI_Heroes_Cannot_Launch_Ship_During_Polymorph".to_owned()
    } else {
        format!("GameUI_Heroes_PartyInMicroPlay_{key}_{error}")
    };
    Ok(vec![super::minimum_shop::system_message(
        DIALOG,
        &text,
        &[],
    )?])
}

/// MicroPlayService.MakeEntityID: DateTime ticks, strictly increasing in this process.
pub(super) fn entity_id() -> Result<i64, MinimumError> {
    static LAST: AtomicI64 = AtomicI64::new(0);
    let since = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map_err(|_| fail())?;
    let ticks = 621_355_968_000_000_000_i64
        .checked_add(i64::try_from(since.as_nanos() / 100).map_err(|_| fail())?)
        .ok_or_else(fail)?;
    let mut last = LAST.load(Ordering::Relaxed);
    loop {
        let next = ticks.max(last + 1);
        match LAST.compare_exchange(last, next, Ordering::Relaxed, Ordering::Relaxed) {
            Ok(_) => return Ok(next),
            Err(seen) => last = seen,
        }
    }
}

/// The party and MicroPlay of one solo host, as the MicroPlay service keeps them.
pub struct Mission {
    pub party_id: i64,
    pub group: i32,
    pub quest: String,
    pub title: Option<String>,
    pub option: ShipOption,
    pub digest: QuestDigest,
    /// QuestDigest.SwearID: the requested swear when the quest has it, else -1.
    pub swear_id: i32,
    pub settings: Vec<(String, String)>,
    pub member: PartyMember,
    /// PartyInfoState; ShipInfo exists from RegisterShipInfo on.
    pub state: u8,
    pub host_info: Option<GameInfo>,
    pub sectors: Option<SectorInfos>,
    /// SectorSequence of the started MicroPlay.
    pub sequence: Option<domain::SectorSequence>,
    /// MicroPlay.CurGameTime (hour of day in the dungeon).
    pub game_time: i32,
    /// MicroPlay.PlayState.InGame after the first sector move.
    pub in_game: bool,
    /// MicroPlayer.MonsterKillExp (given with the quest result).
    pub monster_kill_exp: i32,
    /// MicroPlayer.Alive.
    pub alive: bool,
    /// Informer events for the goal trackers, in order: actor CID (−1 none, 0 the
    /// play) and event ("kill <type> <action>", ...).
    pub events: Vec<(i64, String)>,
    /// MicroPlay.TitleTracker goals of the player (QueryPlayerInfo.TitleGoalIDs), taken
    /// before the first informer event; None until then.
    pub title_goals: Option<Vec<i32>>,
    /// Informer events of a non-practice game waiting for the title tracker.
    pub title_events: Vec<(i64, String)>,
    /// UpdateRankBasisUtility calls of this player's MicroPlay hooks (UseItem, mining,
    /// ReviveParty) waiting for the RankService: (RankID, score).
    pub rank_notes: Vec<(&'static str, i64)>,
    /// SectorSequence.BossKilledList.
    pub boss_killed: Vec<String>,
    /// MicroPlayer.Luck (Stats LUCK; no platinum, bless stone or dormant bonus).
    pub luck: i32,
    /// MicroPlayer.BaseCharacter: required-class drops need its class bit.
    pub base_character: u8,
    /// MicroPlayer.StoryDropData (QueryPlayerInfo → StoryEntity.QueryStoryDropData).
    pub story_drops: Vec<domain::StoryDropData>,
    /// MicroPlayer.AbilityList (QueryPlayerInfo: Gear.ToAbilityInfo of the equipment).
    pub abilities: Vec<i32>,
    /// Gear.ToEquippedItemInfos: the ItemClass of every equipped part.
    pub equipped: Vec<String>,
    /// The started run of an Ein Lacher battle; None in every other one.
    pub equal: Option<super::equal_quest::Run>,
    /// MicroPlayer.HasTitles: the WhoIs titles in the Acquired state.
    pub titles: Vec<i32>,
    /// MicroPlayer.GatheringExp: WhoIs ManufactureExpDic["gathering"] (-1 without it),
    /// raised by each GatherObject.
    pub gathering_exp: i32,
    /// BattleInventory: part → (ItemClass, BringNum, UsedNum, DraftNum).
    pub consumables: Vec<(i32, String, i32, i32, i32)>,
    /// MicroPlayer.actionRecord of the latest CombatRecord.
    pub combat_record: Option<wire::CombatRecord>,
    /// ReduceMinClearTime amounts applied by server-only effects.
    pub min_clear_time_reduced: i32,
    /// Slots of the play's players that are dead (MicroPlayer.Alive of every player).
    pub dead: std::collections::BTreeSet<i32>,
    /// MicroPlayer.ReservedRequiredItem (AddPlayer), paid by CheckCoinPaid.
    pub reserved_item: Option<String>,
    /// MicroPlayer.Key of the AddPlayer member info.
    pub member_key: i32,
    /// Goal tracking, rewards and the EndGame of the quest.
    pub completion: super::minimum_mission_finish::Completion,
    /// WhoIs GuildLevel and GuildLevelUpBonus (BattleExp, BattleAP of the rewards).
    pub guild: super::guild::MemberBonus,
    /// MicroPlayer.PetManager.
    pub pets: super::minimum_pet::BattlePets,
    /// The party authority that broadcasts this party's state to its members.
    pub party: std::sync::Arc<super::party_hub::PartyHub>,
    /// MicroPlayHost (the game host) rather than MicroPlayMember.
    pub host: bool,
    /// The player left with the host (Trigger_LeaveWithHost) while others play on.
    pub left_with_host: bool,
}
impl Mission {
    /// MonsterKillExpCalculator: this player's weight over the play's and the number of
    /// players counted (a solo play is 1.0 and 1).
    fn exp_share(&self) -> (f32, i32) {
        let players = self.party.players(self.party_id);
        let total: i32 = players
            .iter()
            .map(|(_, p)| domain::exp_weight(p.level))
            .sum();
        if players.is_empty() || total <= 0 {
            return (1.0, 1);
        }
        let own = domain::exp_weight(self.member.level) as f32;
        (own / total as f32, players.len() as i32)
    }
    /// MicroPlayer.Alive of the player in `slot`.
    fn alive_of(&self, slot: i32) -> bool {
        if slot == self.member.slot {
            self.alive
        } else {
            !self.dead.contains(&slot)
        }
    }
    /// The slots of the play (this player's alone outside a party play).
    fn slots(&self) -> Vec<i32> {
        let slots: Vec<i32> = self
            .party
            .players(self.party_id)
            .into_iter()
            .map(|(s, _)| s)
            .collect();
        if slots.is_empty() {
            vec![self.member.slot]
        } else {
            slots
        }
    }
    /// The play's shared sector state (no evil cores) for the other players.
    pub fn snapshot(&self) -> Option<super::party_hub::Snapshot> {
        let mut sequence = self.sequence.clone()?;
        sequence.cores.clear();
        Some(super::party_hub::Snapshot {
            sectors: self.sectors.clone()?,
            sequence,
            game_time: self.game_time,
            in_game: self.in_game,
        })
    }
    /// Party.ChangeState of the host's party.
    pub fn set_state(&mut self, state: u8) {
        self.state = state;
        self.party.change_state(self.party_id, state);
    }
    /// MicroPlay.ItemLimit: QuestDigest.ItemLimit as a case-insensitive regex.
    fn item_limit(&self) -> Result<Option<Regex>, MinimumError> {
        if self.digest.item_limit.is_empty() {
            return Ok(None);
        }
        RegexBuilder::new(&self.digest.item_limit)
            .case_insensitive(true)
            .size_limit(1 << 20)
            .build()
            .map(Some)
            .map_err(|_| fail())
    }
    /// MicroPlay.IsPetUsable: not a giant raid (no giant raid is migrated) nor a hunting
    /// quest.
    pub fn pet_usable(&self) -> bool {
        !self.digest.is_hunting_quest
    }
    /// BattleServiceProxy.IsEquipAllowed: equipment changes are refused while the party
    /// is InGame (from StartGame on); the ship before it allows them.
    pub fn equip_allowed(&self) -> bool {
        self.state != party_state::IN_GAME
    }
    /// ShipOptionInfo.MemberCountLimit.
    fn member_count_limit(&self) -> i32 {
        if self.option.swear_member_limit != -1 {
            self.option
                .swear_member_limit
                .min(self.option.max_member_count)
        } else {
            self.option.max_member_count
        }
    }
    fn max_ship_member_count(&self) -> i32 {
        self.digest.party_limit.min(self.member_count_limit())
    }
    /// Party.SetShipInfo: the ship fields the party authority refreshes on every broadcast.
    fn ship(&self) -> Ship {
        Ship {
            party_id: self.party_id,
            ship_name: self.title.clone(),
            password: Some(String::new()),
            min_level: self.option.min_level,
            max_level: self.option.max_level,
            member_count: 1,
            max_ship_member_count: self.max_ship_member_count(),
            quest_id: Some(self.quest.clone()),
            is_hunting_quest: self.digest.is_hunting_quest,
            is_giant_raid: false,
            swear_id: self.swear_id,
            rest_time: -1,
            reinforce_allowed: false,
            adult_rule: self.option.over18_only != 0,
            members: Some(vec![Some(self.member.clone())]),
            state: self.state,
            party_bonus_count: 0,
            party_bonus_ratio: 0,
            is_party_only: self.option.is_party_only != 0,
            host_ping: self.member.latest_ping,
            host_frame_rate: self.member.latest_frame_rate,
            difficulty: self.option.difficulty,
            is_return: self.member.is_return,
            is_season2: self.digest.is_season2,
            selected_boss_quest_ids: self.option.selected_boss_quest_ids.clone(),
            is_practice_mode: self.option.is_practice_mode,
            user_ds_mode: self.option.user_ds_mode,
        }
    }
    /// Party.BroadCastPartyInfo → UpdatePartyProcessor through the party authority: every
    /// member gets PartyInfo, then UpdateShip once the ship exists; nothing while
    /// EnteringShip. Returns the host's own packets.
    pub fn broadcast(&self) -> Result<Vec<OutgoingPacket>, MinimumError> {
        self.party.broadcast(self.party_id, self.completion.cid)
    }
    /// SetShipInfo's limits: MaxShipMemberCount and the level constraint.
    fn ship_limits(&self) -> crate::domain::party::ShipLimits {
        crate::domain::party::ShipLimits {
            max_members: self.max_ship_member_count(),
            min_level: self.option.min_level,
            max_level: self.option.max_level,
        }
    }
}

/// AcceptQuest of a player in the Initial state.
pub enum Accept {
    /// The party, the relay registration to send and the packets in order.
    Started {
        mission: Box<Mission>,
        packets: Vec<OutgoingPacket>,
    },
    /// GeneralFail("AcceptQuest") after LeaveParty, with any packets already sent.
    Failed(Vec<OutgoingPacket>),
}

/// Relay registration of AddPlayer: RelayServer endpoint and AddClientWaiting.
pub struct RelayTicket {
    pub address: std::net::SocketAddr,
    pub group: i32,
    pub sn: i32,
    pub key: i32,
}

/// The master's party for AcceptQuest: Initial opened it (OpenNewParty → JoinParty, whose
/// PartyInfo is `opened`), or PartyMaster already leads it.
pub struct MasterParty {
    pub hub: std::sync::Arc<super::party_hub::PartyHub>,
    pub party_id: i64,
    pub opened: Vec<OutgoingPacket>,
}

/// BattleServiceProxy Initial/PartyMaster AcceptQuest: RegisterShipInfo (QueryQuestDigest)
/// → StartMicroPlay (StartMicroPlay2) → JoinMicroPlay (AddPlayer, QueryMicroPlayInfo) →
/// ConnectionRequest + LaunchShipGranted. `relay` registers the waiting client and opens
/// the P2P group of the party; it is called once the digest and member info are admitted.
#[allow(clippy::too_many_arguments)]
pub async fn accept_quest(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    message: &AcceptQuest,
    party: MasterParty,
    relay: impl FnOnce(i64) -> RelayTicket,
    config: QueryConfig,
    clock: super::minimum_quest::QuestClock,
) -> Result<Accept, MinimumError> {
    let arithmetic = clock.arithmetic;
    let contents = assets.mission().ok_or_else(fail)?;
    let fail_with = |sent: Vec<OutgoingPacket>, error: &str| -> Result<Accept, MinimumError> {
        let mut sent = sent;
        sent.extend(general_fail("AcceptQuest", error)?);
        Ok(Accept::Failed(sent))
    };
    let (Some(quest), Some(option)) = (message.quest_id.clone(), message.option.clone()) else {
        return fail_with(Vec::new(), "InvalidQuest");
    };
    // The host is the party master in slot 0.
    let base =
        super::minimum_selection::view_member(pool, owner, assets, cid, config, arithmetic).await?;
    let MasterParty {
        hub,
        party_id,
        opened,
    } = party;
    let member = PartyMember {
        nexon_sn: owner.uid,
        character: base.base_class,
        character_id: base.name.clone(),
        slot: 0,
        level: base.level,
        state: crate::domain::party::ready_state::HOST,
        latest_ping: 0,
        latest_frame_rate: 0,
        is_return: base.is_return,
        is_event_jumping: base.is_event_jumping,
    };
    let mut packets = opened;
    // RegisterShipInfo → QueryQuestDigest(CheckDifficulty, CheckDisableUserShip, practice).
    let difficulty = option.difficulty;
    let practice = option.is_practice_mode;
    let story = contents
        .digest(&quest, -1)
        .ok()
        .and_then(|d| d.required_story_line.zip(d.required_phase));
    if let Some(error) = super::minimum_quest::digest_constraint(
        pool,
        owner,
        assets,
        cid,
        &quest,
        difficulty,
        practice,
        story.as_ref().map(|(l, p)| (l.as_str(), p.as_str())),
    )
    .await?
    {
        return fail_with(packets, error);
    }
    let Ok(mut digest) = contents.digest(&quest, message.swear_id) else {
        return fail_with(packets, "InvalidQuest");
    };
    contents.item_limit(&mut digest, message.swear_id, difficulty);
    if digest.disable_user_ship {
        return fail_with(packets, "DisableUserShip");
    }
    if digest.party_limit < 1 {
        return fail_with(packets, "TooManyPartyMembers");
    }
    // Forms this server does not migrate: fishing/hunting/tower modules and gear limits
    // (UnequipClassifiedParts).
    if contents.check_supported(&quest, difficulty).is_err() || !digest.gear_limit.is_empty() {
        return fail_with(packets, "InvalidQuest");
    }
    // AddPlayer of the host outside practice mode reserves QuestDigest.RequiredItem
    // (practice mode's ticket_training is not migrated).
    let reserved_item = digest
        .required_item
        .clone()
        .filter(|i| !i.is_empty() && !practice);
    let swear_id = if message.swear_id >= 0 && contents.has_swear(&quest, message.swear_id) {
        message.swear_id
    } else {
        -1
    };
    let mut mission = new_mission(
        assets,
        party_id,
        quest.clone(),
        message.title.clone(),
        option,
        digest,
        swear_id,
        member,
        cid,
        hub,
        true,
    )?;
    mission.reserved_item = reserved_item;
    // RegisterShipInfo → Party.SetShipInfo + ChangeState(InTownWithShipInfo), broadcast.
    let story_quest = contents
        .digest(&mission.quest, -1)
        .ok()
        .is_some_and(|d| d.required_story_line.is_some());
    mission.party.set_ship(
        party_id,
        mission.ship(),
        mission.ship_limits(),
        story_quest,
        false,
    )?;
    mission.set_state(party_state::IN_TOWN_WITH_SHIP_INFO);
    packets.extend(mission.broadcast()?);
    if let Some(class) = &mission.reserved_item
        && held(pool, cid, class).await? <= 0
    {
        // AddPlayer.FailReasonEnum.ItemRequired.
        return fail_with(packets, "ItemRequired");
    }
    // StartMicroPlay2: P2P group and EnteringShip (no broadcast while loading).
    mission.party.start_micro_play(party_id);
    mission.set_state(party_state::ENTERING_SHIP);
    // AddPlayer: the player's quest state, member info and relay registration.
    let member = add_player(
        pool,
        owner,
        assets,
        cid,
        &mut mission,
        config,
        arithmetic,
        clock,
    )
    .await?;
    let ticket = relay(party_id);
    mission.group = ticket.group;
    mission.party.set_play(
        party_id,
        super::party_hub::Play {
            quest: mission.quest.clone(),
            title: mission.title.clone(),
            option: mission.option.clone(),
            swear_id: mission.swear_id,
            group: ticket.group,
            host: cid,
            host_info: None,
            players: std::collections::BTreeMap::new(),
            snapshot: None,
            restarting: false,
            leave_with_host: None,
            followers: Vec::new(),
            bonus: std::collections::BTreeMap::new(),
            looted: Vec::new(),
        },
    );
    // BroadCastCoinInfo (no coin system: empty silver coins) and BlessStone.SendStoneInfo.
    packets.extend(
        mission
            .party
            .add_player(
                party_id,
                0,
                super::party_hub::Player {
                    cid,
                    level: mission.member.level,
                },
            )?
            .ok_or_else(fail)?,
    );
    mission.party.set_bonus(
        party_id,
        0,
        mission.abilities.clone(),
        mission.titles.clone(),
    );
    packets.push(connection_request(&ticket)?);
    packets.push(packet(&Message::LaunchShipGranted(Box::new(
        LaunchShipGranted {
            quest_id: Some(quest),
            adult_rule: u8::try_from(mission.option.over18_only).unwrap_or(0),
            is_practice_mode: u8::from(practice),
            host_info: Some(member.join),
        },
    )))?);
    Ok(Accept::Started {
        mission: Box::new(mission),
        packets,
    })
}

/// OpenPartyWithShipInfo → RegisterShipInfo(UpdateShipList): the master's party in town
/// with a listed ship (InTownWithShipInfo, not HideTownShip). The broadcast packets, or
/// the QueryQuestDigest failure name.
#[allow(clippy::too_many_arguments)]
pub async fn register_town_ship(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    message: &AcceptQuest,
    hub: std::sync::Arc<super::party_hub::PartyHub>,
    party_id: i64,
    config: QueryConfig,
    arithmetic: Arithmetic,
) -> Result<Result<Vec<OutgoingPacket>, &'static str>, MinimumError> {
    let contents = assets.mission().ok_or_else(fail)?;
    let (Some(quest), Some(option)) = (message.quest_id.clone(), message.option.clone()) else {
        return Ok(Err("InvalidQuest"));
    };
    let difficulty = option.difficulty;
    let practice = option.is_practice_mode;
    let story = contents
        .digest(&quest, -1)
        .ok()
        .and_then(|d| d.required_story_line.zip(d.required_phase));
    if let Some(error) = super::minimum_quest::digest_constraint(
        pool,
        owner,
        assets,
        cid,
        &quest,
        difficulty,
        practice,
        story.as_ref().map(|(l, p)| (l.as_str(), p.as_str())),
    )
    .await?
    {
        return Ok(Err(error));
    }
    let Ok(mut digest) = contents.digest(&quest, message.swear_id) else {
        return Ok(Err("InvalidQuest"));
    };
    contents.item_limit(&mut digest, message.swear_id, difficulty);
    if digest.disable_user_ship {
        return Ok(Err("DisableUserShip"));
    }
    if digest.party_limit < 1 {
        return Ok(Err("TooManyPartyMembers"));
    }
    if contents.check_supported(&quest, difficulty).is_err() || !digest.gear_limit.is_empty() {
        return Ok(Err("InvalidQuest"));
    }
    let base =
        super::minimum_selection::view_member(pool, owner, assets, cid, config, arithmetic).await?;
    let member = PartyMember {
        nexon_sn: owner.uid,
        character: base.base_class,
        character_id: base.name.clone(),
        slot: 0,
        level: base.level,
        state: crate::domain::party::ready_state::HOST,
        latest_ping: 0,
        latest_frame_rate: 0,
        is_return: base.is_return,
        is_event_jumping: base.is_event_jumping,
    };
    let swear_id = if message.swear_id >= 0 && contents.has_swear(&quest, message.swear_id) {
        message.swear_id
    } else {
        -1
    };
    let story_quest = digest.required_story_line.is_some();
    let mission = new_mission(
        assets,
        party_id,
        quest,
        message.title.clone(),
        option,
        digest,
        swear_id,
        member,
        cid,
        hub.clone(),
        true,
    )?;
    hub.set_ship(
        party_id,
        mission.ship(),
        mission.ship_limits(),
        story_quest,
        true,
    )?;
    hub.change_state(party_id, party_state::IN_TOWN_WITH_SHIP_INFO);
    hub.broadcast(party_id, cid).map(Ok)
}

/// ConnectionRequestMessage of AddPlayer's relay registration.
fn connection_request(ticket: &RelayTicket) -> Result<OutgoingPacket, MinimumError> {
    packet(&Message::ConnectionRequest(ConnectionRequest {
        address: Some(ticket.address.ip().to_string()),
        port: ticket.address.port(),
        posix_time: ticket.sn,
        key: ticket.key,
        category: Some(MICRO_PLAY_CATEGORY.to_owned()),
        ping_host_cid: -1,
        group_id: 0,
    }))
}

/// A MicroPlayer of the party's play (the host's or a joining member's).
#[allow(clippy::too_many_arguments)]
fn new_mission(
    assets: &Assets,
    party_id: i64,
    quest: String,
    title: Option<String>,
    option: ShipOption,
    digest: QuestDigest,
    swear_id: i32,
    member: PartyMember,
    cid: i64,
    party: std::sync::Arc<super::party_hub::PartyHub>,
    host: bool,
) -> Result<Mission, MinimumError> {
    let contents = assets.mission().ok_or_else(fail)?;
    let settings = contents
        .settings(&quest, option.difficulty)
        .map_err(|_| fail())?;
    Ok(Mission {
        guild: super::guild::MemberBonus::default(),
        party_id,
        group: 0,
        quest,
        title,
        option,
        digest,
        swear_id,
        settings,
        member,
        state: party_state::IN_TOWN_WITH_SHIP_INFO,
        host_info: None,
        sectors: None,
        sequence: None,
        game_time: 0,
        in_game: false,
        monster_kill_exp: 0,
        alive: true,
        events: Vec::new(),
        title_goals: None,
        title_events: Vec::new(),
        rank_notes: Vec::new(),
        boss_killed: Vec::new(),
        luck: 0,
        base_character: 1,
        story_drops: Vec::new(),
        abilities: Vec::new(),
        equipped: Vec::new(),
        equal: None,
        titles: Vec::new(),
        gathering_exp: -1,
        consumables: Vec::new(),
        combat_record: None,
        min_clear_time_reduced: 0,
        dead: std::collections::BTreeSet::new(),
        reserved_item: None,
        member_key: 0,
        completion: super::minimum_mission_finish::Completion::new(cid),
        pets: super::minimum_pet::BattlePets::new(assets),
        party,
        host,
        left_with_host: false,
    })
}

/// AddPlayerProcessor, the player's side: QueryQuestState and the achieved goals of
/// QueryPlayerInfo, the item limit, the member info (GameJoinMemberInfo with a fresh
/// key), MicroPlayer.Luck, the forced pet, the base character, story drops and the
/// battle inventory.
#[allow(clippy::too_many_arguments)]
async fn add_player(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    mission: &mut Mission,
    config: QueryConfig,
    arithmetic: Arithmetic,
    clock: super::minimum_quest::QuestClock,
) -> Result<HostMember, MinimumError> {
    let contents = assets.mission().ok_or_else(fail)?;
    let (achieved, today_play_count, today) =
        super::minimum_mission_finish::load_player(pool, owner, assets, cid, &mission.quest, clock)
            .await?;
    mission.completion.achieved_info = achieved;
    mission.completion.today_play_count = today_play_count;
    mission.completion.today_quest = today;
    let item_limit = mission.item_limit()?;
    let key = OsMissionRandom.next();
    mission.member_key = key;
    let member = member_info(
        pool,
        owner,
        assets,
        cid,
        mission.member.slot,
        key,
        item_limit.as_ref(),
        &mission.settings,
        config,
        arithmetic,
    )
    .await?;
    mission.luck = member
        .join
        .stats
        .0
        .as_ref()
        .and_then(|s| s.iter().find(|(k, _)| k == "LUCK"))
        .map_or(0, |(_, v)| *v);
    mission.pets.set_force_current(member.join.pet.clone());
    mission.guild = member.guild.clone();
    let class: i16 = sqlx::query_scalar("SELECT class FROM game_character_info WHERE id=$1")
        .bind(cid)
        .fetch_one(pool)
        .await?;
    mission.base_character = u8::try_from(class).map_err(|_| MinimumError::Conflict)?;
    mission.story_drops = story_drop_data(pool, contents, cid, &mission.quest).await?;
    mission.consumables = consumables(&member.join);
    mission.equipped = equipped(&member.join);
    // AbilityBonus reads MicroPlayer.AbilityList and HasTitles.
    mission.abilities = member.join.ability_list.clone().unwrap_or_default();
    mission.titles = sqlx::query_scalar(
        "SELECT title_id FROM game_titles WHERE cid=$1 AND acquired ORDER BY title_id LIMIT 4097",
    )
    .bind(cid)
    .fetch_all(pool)
    .await?;
    if mission.titles.len() > 4096 {
        return Err(fail());
    }
    let gathering: Option<i32> = sqlx::query_scalar(
        "SELECT experience_point FROM game_manufacture WHERE cid=$1 AND manufacture_utf16=$2 ORDER BY row_id LIMIT 1",
    )
    .bind(cid)
    .bind(utf16("gathering"))
    .fetch_optional(pool)
    .await?;
    mission.gathering_exp = gathering.unwrap_or(-1);
    Ok(member)
}

/// JoinShip of a party member (PartyMember → MicroPlayMember): JoinMicroPlay → AddPlayer
/// (MemberInfo to the host, relay registration, coin and stone info) → ConnectionRequest
/// → SetMemberState(InShip) → QueryMicroPlayInfo → HostInfoMessage.
pub enum Join {
    Joined {
        mission: Box<Mission>,
        packets: Vec<OutgoingPacket>,
    },
    /// AddPlayer failed with this FailReasonEnum name.
    Failed(&'static str),
}

/// The member's JoinMicroPlay into the play of `party_id`, in `slot`. `relay` registers the
/// waiting client and its join to the play's P2P group.
#[allow(clippy::too_many_arguments)]
pub async fn join_ship(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    party_id: i64,
    slot: i32,
    hub: std::sync::Arc<super::party_hub::PartyHub>,
    rejoin: bool,
    candidate: bool,
    relay: impl FnOnce(i32) -> RelayTicket,
    config: QueryConfig,
    clock: super::minimum_quest::QuestClock,
) -> Result<Join, MinimumError> {
    let arithmetic = clock.arithmetic;
    let contents = assets.mission().ok_or_else(fail)?;
    // AddPlayer: NoSuchMicroplay without a play or a host that registered its server.
    let Some(play) = hub.play(party_id) else {
        return Ok(Join::Failed("NoSuchMicroplay"));
    };
    let Some(host_info) = play.host_info.clone() else {
        return Ok(Join::Failed("NoSuchMicroplay"));
    };
    let difficulty = play.option.difficulty;
    let practice = play.option.is_practice_mode;
    // QueryQuestState of the joining player: QuestNotAvailable.
    let story = contents
        .digest(&play.quest, -1)
        .ok()
        .and_then(|d| d.required_story_line.zip(d.required_phase));
    if super::minimum_quest::digest_constraint(
        pool,
        owner,
        assets,
        cid,
        &play.quest,
        difficulty,
        practice,
        story.as_ref().map(|(l, p)| (l.as_str(), p.as_str())),
    )
    .await?
    .is_some()
    {
        return Ok(Join::Failed("QuestNotAvailable"));
    }
    let Ok(mut digest) = contents.digest(&play.quest, play.swear_id) else {
        return Ok(Join::Failed("QuestNotAvailable"));
    };
    contents.item_limit(&mut digest, play.swear_id, difficulty);
    let base =
        super::minimum_selection::view_member(pool, owner, assets, cid, config, arithmetic).await?;
    let member = PartyMember {
        nexon_sn: owner.uid,
        character: base.base_class,
        character_id: base.name.clone(),
        slot,
        level: base.level,
        state: crate::domain::party::ready_state::IN_SHIP,
        latest_ping: 0,
        latest_frame_rate: 0,
        is_return: base.is_return,
        is_event_jumping: base.is_event_jumping,
    };
    let mut mission = new_mission(
        assets,
        party_id,
        play.quest.clone(),
        play.title.clone(),
        play.option.clone(),
        digest,
        play.swear_id,
        member,
        cid,
        hub.clone(),
        false,
    )?;
    mission.state = party_state::IN_SHIP;
    mission.host_info = Some(host_info.clone());
    let joined = add_player(
        pool,
        owner,
        assets,
        cid,
        &mut mission,
        config,
        arithmetic,
        clock,
    )
    .await?;
    // A play in progress: the replica starts from the host's sector state.
    if let Some(snapshot) = hub.snapshot_of(party_id) {
        replica_join(&mut mission, contents, snapshot)?;
    }
    // AddPlayer → GameHost.GetSendMessageSync(MemberInfoMessage) to the host (a host
    // candidate has no GameHost to tell).
    if !candidate {
        hub.send(
            play.host,
            vec![packet(&Message::MemberInfo(Box::new(wire::MemberInfo {
                uid: slot,
                info: Some(joined.join),
            })))?],
        );
    }
    let ticket = relay(play.group);
    mission.group = play.group;
    // isRejoin: QuestTimerInfoMessage to the returning player.
    let timer = if rejoin {
        Some(packet(&Message::QuestTimerInfo(wire::QuestTimerInfo {
            quest_time: mission.digest.time_limit,
            is_timer_decreasing: true,
        }))?)
    } else {
        None
    };
    let player = super::party_hub::Player {
        cid,
        level: mission.member.level,
    };
    let Some(mut packets) = hub.add_player(party_id, slot, player)? else {
        return Ok(Join::Failed("SlotNotEmpty"));
    };
    hub.set_bonus(
        party_id,
        slot,
        mission.abilities.clone(),
        mission.titles.clone(),
    );
    packets.extend(timer);
    packets.push(connection_request(&ticket)?);
    if candidate {
        // JoinMicroPlay: IsHostCandidate completes without SetMemberState or HostInfo.
        return Ok(Join::Joined {
            mission: Box::new(mission),
            packets,
        });
    }
    // SetMemberState(InShip) → BroadCastPartyInfo.
    match hub.set_member_state(
        party_id,
        slot,
        crate::domain::party::ready_state::IN_SHIP,
        cid,
    )? {
        Ok(own) => packets.extend(own),
        Err(_) => return Ok(Join::Failed("SetMemberStateFail")),
    }
    // QueryMicroPlayInfo → HostInfoMessage(HostInfo, slot, key, IsNoWaitingShip, false):
    // IsNoWaitingShip only for hunting quests and giant raids.
    packets.push(packet(&Message::HostInfo(wire::HostInfo {
        game_info: Some(host_info),
        uid: slot,
        key: mission.member_key,
        skip_lobby: mission.digest.is_hunting_quest,
        is_transfer_to_ds: false,
    }))?);
    Ok(Join::Joined {
        mission: Box::new(mission),
        packets,
    })
}

fn equipped(join: &JoinMember) -> Vec<String> {
    let items = join.equipped_items.0.iter().flatten();
    items.filter_map(|(_, class)| class.clone()).collect()
}

/// MicroPlayer.BattleInventory as part → (ItemClass, BringNum, UsedNum, DraftNum).
fn consumables(join: &JoinMember) -> Vec<(i32, String, i32, i32, i32)> {
    join.battle_inventory
        .as_ref()
        .and_then(|b| b.consumables.0.as_ref())
        .map(|rows| {
            rows.iter()
                .filter_map(|(part, c)| {
                    let c = c.as_ref()?;
                    Some((
                        *part,
                        c.item_class.clone().unwrap_or_default(),
                        c.bring,
                        c.used,
                        c.draft,
                    ))
                })
                .collect()
        })
        .unwrap_or_default()
}

/// MicroPlayer.EquipmentObserver after an equipment change: while the play waits on the
/// ship (a registered GameHost, PlayState.Wait) the battle inventory is reloaded and the
/// host gets MemberInfoMessage(slot, MakeMemberInfo()). Other states send nothing (the
/// original keeps an unregistered host's info as IgnoredMemberInfo). The member info is
/// rebuilt whole, so its CostumeInfo carries the new look; the original reused the
/// summary cached by the MicroPlay observer.
#[allow(clippy::too_many_arguments)]
pub async fn refresh_member(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    mission: &mut Mission,
    config: QueryConfig,
    arithmetic: Arithmetic,
) -> Result<Option<OutgoingPacket>, MinimumError> {
    if mission.state != party_state::IN_SHIP {
        return Ok(None);
    }
    let item_limit = mission.item_limit()?;
    let member = member_info(
        pool,
        owner,
        assets,
        cid,
        0,
        mission.member_key,
        item_limit.as_ref(),
        &mission.settings,
        config,
        arithmetic,
    )
    .await?;
    mission.consumables = consumables(&member.join);
    mission.equipped = equipped(&member.join);
    // EquipmentObserver: MicroPlayer.AbilityList follows the new equipment.
    mission.abilities = member.join.ability_list.clone().unwrap_or_default();
    mission.party.set_bonus(
        mission.party_id,
        mission.member.slot,
        mission.abilities.clone(),
        mission.titles.clone(),
    );
    // QueryCurrentPet → SetForceCurrentPet before SendMemberInfoMessage.
    mission.pets.set_force_current(member.join.pet.clone());
    packet(&Message::MemberInfo(Box::new(wire::MemberInfo {
        uid: 0,
        info: Some(member.join),
    })))
    .map(Some)
}

/// ShipHost RegisterServerMessage: HostStarted (host info) and ShipLaunched (InShip).
pub fn register_server(
    mission: &mut Mission,
    info: Option<GameInfo>,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    if mission.state != party_state::ENTERING_SHIP {
        // ShipLaunched refuses a party that is not launching; nothing reaches the client.
        return Ok(Vec::new());
    }
    mission.party.set_host_info(mission.party_id, info.clone());
    mission.host_info = info;
    mission.set_state(party_state::IN_SHIP);
    mission.broadcast()
}

/// GameStartingProcessor's conditions: InShip, and every member Ready unless it is a hunting
/// quest.
pub fn can_start(mission: &Mission) -> bool {
    mission.state == party_state::IN_SHIP
        && (mission.digest.is_hunting_quest || mission.party.all_ready(mission.party_id))
}

/// ShipHost StartGameMessage: GameStarting (Starting) → CheckCoinPaid →
/// QueryMicroPlayInfo(InitItemDropEntities) → GameStartGranted → GameStarted (InGame).
pub fn start_game(
    mission: &mut Mission,
    contents: &MissionContents,
    random: &mut dyn MissionRandom,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    if !can_start(mission) {
        return general_fail("StartGame", "GameStartingFail");
    }
    mission.set_state(party_state::STARTING);
    let mut packets = mission.broadcast()?;
    let practice = mission.option.is_practice_mode;
    let built = contents
        .sector_sequence(
            &mission.digest,
            mission.option.difficulty,
            practice,
            false,
            random,
        )
        .and_then(|sequence| {
            Ok((
                contents.info(&mission.quest, &sequence, practice)?,
                sequence,
            ))
        });
    let Ok((infos, sequence)) = built else {
        // QueryMicroPlayInfo failure: LeaveParty and GeneralFail.
        packets.extend(general_fail("StartGame", "QueryMicroPlayInfoFail")?);
        return Ok(packets);
    };
    // QuestStartedPlayerCount: the players of the MicroPlay (every member is in the ship).
    let players = i32::try_from(mission.party.members(mission.party_id).len()).unwrap_or(1);
    let granted = game_start_granted(
        &mission.digest,
        &infos,
        mission.option.difficulty,
        true,
        players.max(1),
    );
    mission.sectors = Some(infos);
    mission.sequence = Some(sequence);
    packets.push(packet(&Message::GameStartGranted(granted))?);
    if let Some(snapshot) = mission.snapshot() {
        mission
            .party
            .start_play(mission.party_id, mission.completion.cid, snapshot);
    }
    mission.set_state(party_state::IN_GAME);
    packets.extend(mission.broadcast()?);
    Ok(packets)
}

/// MicroPlayHost MoveToNextSectorMessage → MoveSectorProcessor (AntiSectorSkip off):
/// the first move starts the play (InGame, CurGameTime = InitGameTime); later moves
/// advance the game time by SectorMoveGameTime modulo 24. Nothing reaches the client;
/// a refused move keeps the state.
pub fn move_sector(
    mission: &mut Mission,
    contents: &MissionContents,
    trigger: &str,
    target_group: i32,
) -> Result<bool, MinimumError> {
    let Some(sequence) = mission.sequence.as_mut() else {
        return Ok(false);
    };
    let first = sequence.current.is_none();
    let passed = sequence.passed.len();
    let game_time = if first {
        mission.digest.init_game_time
    } else {
        let t = mission.game_time + mission.digest.sector_move_game_time;
        if t >= 24 { t - 24 } else { t }
    };
    let moved = contents
        .move_next(&mission.quest, sequence, trigger, target_group)
        .map_err(|_| fail())?;
    let explored = sequence.passed.len() > passed;
    let sector = sequence.passed.last().copied();
    if !moved {
        return Ok(false);
    }
    if mission.in_game {
        // Not the Wait state: SectorCleared, Alive and PlayState.InGame again.
        mission.alive = true;
        mission.completion.finished = false;
    } else {
        let now = std::time::Instant::now();
        super::minimum_mission_finish::start(mission, contents, now)?;
        // MicroPlay StartGame: PetManager.StartBattle when IsPetUsable.
        if mission.pet_usable() {
            mission.pets.start_battle(now);
        }
    }
    mission.in_game = true;
    mission.game_time = game_time;
    // OnMoveSector: a newly passed sector of a season 2 quest is explored.
    if explored
        && mission.digest.is_season2
        && let Some(id) = sector
    {
        mission.events.push((-1, format!("explore_sector {id}")));
    }
    Ok(true)
}

/// MonsterKilledProcessor (MDRSystem anti-cheat deferred to the damage reports) and
/// Monster.MonsterKilled: dead count, MonsterKillExpCalculator, the "kill <type> <action>"
/// informer event; unless the action is "no_item", the boss list or sector kill count and,
/// for an item drop entity outside practice, MakeEvilCore with a DropGoldCore announcement
/// of the lucky cores to the host.
#[allow(clippy::too_many_arguments)]
pub fn monster_killed(
    mission: &mut Mission,
    contents: &MissionContents,
    attacker: i32,
    target: i32,
    action: &str,
    has_evil_core: bool,
    exp_rate_monster: i32,
    random: &mut dyn MissionRandom,
) -> Result<(domain::Kill, Vec<OutgoingPacket>), MinimumError> {
    let killer = if attacker == mission.member.slot {
        mission.completion.cid
    } else {
        -1
    };
    let share = mission.exp_share();
    if target < 0 {
        return Ok((domain::Kill::Unknown, Vec::new()));
    }
    let difficulty = mission.option.difficulty;
    let practice = mission.option.is_practice_mode;
    let Some(sequence) = mission.sequence.as_mut() else {
        return Ok((domain::Kill::NotInSector, Vec::new()));
    };
    let kill = contents.kill(sequence, target);
    let mut packets = Vec::new();
    if let domain::Kill::Killed {
        monster_type,
        is_boss,
        spawn_count,
        all_dead,
        key,
        drop_item,
        info,
        ..
    } = &kill
    {
        if let Some(info) = info {
            let (ratio, players) = share;
            let exp = domain::party_monster_kill_exp(
                *info,
                *spawn_count,
                exp_rate_monster,
                ratio,
                players,
            );
            mission.monster_kill_exp = mission.monster_kill_exp.saturating_add(exp);
            // GiveMonsterKillExp → PetManager.GiveExpToCurrentPet (not after GiveUp).
            if !mission.completion.give_up {
                mission.pets.give_exp(exp);
            }
        }
        mission
            .events
            .push((killer, format!("kill {monster_type} {action}")));
        if action.to_lowercase() == "no_item" {
            return Ok((kill, packets));
        }
        if *is_boss {
            // UpdateQuestPlayCount (no DirectCollectCoin) outside practice, then the
            // boss lists.
            if !practice {
                mission.completion.play_count_due = true;
            }
            mission.boss_killed.push(monster_type.clone());
            match mission
                .completion
                .boss_kills
                .iter_mut()
                .find(|(m, _)| m == monster_type)
            {
                Some((_, n)) => *n = n.saturating_add(1),
                None => mission
                    .completion
                    .boss_kills
                    .push((monster_type.clone(), 1)),
            }
        }
        if has_evil_core && !practice {
            // DateTime.UtcNow of the event drop windows.
            let now = std::time::SystemTime::now()
                .duration_since(std::time::UNIX_EPOCH)
                .map_err(|_| fail())?;
            let now = i64::try_from(now.as_secs()).map_err(|_| fail())?;
            // The party's IsTodayQuest aggregate is the solo player's flag.
            let today_quest = mission.completion.today_quest;
            let additional = contents
                .make_evil_core(
                    sequence,
                    key,
                    *drop_item,
                    *info,
                    *is_boss,
                    &mission.quest,
                    difficulty,
                    mission.luck,
                    mission.base_character,
                    (&mut mission.story_drops, monster_type),
                    (today_quest, now),
                    random,
                )
                .map_err(|_| fail())?;
            if !additional.is_empty() {
                packets.push(packet(&Message::DropGoldCore(DropGoldCore {
                    monster_entity_name: Some(key.clone()),
                    cores: Some(
                        additional
                            .iter()
                            .map(|notice| {
                                // EvilCoreInfo(key, type, -1): every player, no rare tags.
                                let winner = if notice.everyone {
                                    -1
                                } else {
                                    mission.member.slot
                                };
                                Some(EvilCoreInfo {
                                    entity_name: Some(key.clone()),
                                    core_type: notice.kind,
                                    winner,
                                    rare_core_tags: Some(if notice.rare && winner != -1 {
                                        vec![winner]
                                    } else {
                                        Vec::new()
                                    }),
                                })
                            })
                            .collect(),
                    ),
                    drop_immediately: 0,
                }))?);
            }
            if !all_dead {
                contents.clear_drop(sequence, target);
            }
        }
    }
    Ok((kill, packets))
}

/// RagdollKickedProcessor → EvilCore.Loot for the solo host: the looted ItemClassEX, or
/// None when there is nothing to loot (KickFail, logged only).
pub fn ragdoll_kicked(
    mission: &mut Mission,
    contents: &MissionContents,
    tag: i32,
    key: &str,
    core_type: i32,
    rare: bool,
) -> Option<String> {
    if tag != mission.member.slot {
        return None;
    }
    let sequence = mission.sequence.as_mut()?;
    contents.loot(sequence, key, core_type, rare).ok().flatten()
}

/// MicroPlayer.GiveItemReward: GiveItem with ForceMail (a full inventory mails the
/// leftovers, GiveFailMail console message) then the GetItemMessage broadcast with
/// ResultEnum.Success and the "get item <class> <count>" informer event. Attributes the give
/// planner does not carry are refused.
#[allow(clippy::too_many_arguments)]
pub async fn give_reward(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    mission: &mut Mission,
    cid: i64,
    class_ex: &str,
    count: i32,
    core_type: i32,
    ids: &mut (dyn FnMut() -> Result<i64, MinimumError> + Send),
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    mission
        .events
        .push((cid, format!("get item {class_ex} {count}")));
    // GiveItem(Dictionary<ItemClassEx, int>): ItemClassExBuilder.Parse per key.
    let (class, attributes) =
        crate::domain::item_attribute::parse_class_ex(class_ex).map_err(|_| fail())?;
    let key = utf16(&class);
    let request = [super::minimum_give::Request {
        class: &key,
        count,
        bound: false,
        equipment: None,
        attributes: &attributes,
    }];
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, owner, cid).await?;
    let given = super::minimum_give::apply_force_mail(
        &mut tx,
        owner,
        assets,
        cid,
        &[],
        &request,
        true,
        ids,
    )
    .await?
    .map_err(|_| fail())?;
    // GiveItem.OnComplete: UpdateRankBasis_GetItem(class, count) per requested class.
    if let Some((rank_id, score)) = crate::domain::rank::get_item(class_ex, i64::from(count)) {
        super::rank::note_in(&mut tx, assets, cid, rank_id, score).await;
    }
    tx.commit().await?;
    let mut packets = Vec::new();
    if !given.applied.slots.is_empty() {
        packets.push(inventory_packet(given.applied.slots)?);
    }
    packets.extend(given.packets);
    packets.push(packet(&Message::GetItem(GetItem {
        player_name: mission.member.character_id.clone(),
        item_class: Some(class_ex.to_owned()),
        count,
        core_type,
        lucky: false,
        luck_bonus: 0,
        give_item_result: 0,
    }))?);
    Ok(packets)
}

/// GetItemMessage(name, class, count, coreType, Lucky: false, 0, Success).
pub(super) fn get_item_packet(
    name: &str,
    class_ex: &str,
    count: i32,
    core_type: i32,
) -> Result<OutgoingPacket, MinimumError> {
    packet(&Message::GetItem(GetItem {
        player_name: Some(name.to_owned()),
        item_class: Some(class_ex.to_owned()),
        count,
        core_type,
        lucky: false,
        luck_bonus: 0,
        give_item_result: 0,
    }))
}

pub(super) fn inventory_packet(
    slots: Vec<Option<crate::protocol::inventory::Slot>>,
) -> Result<OutgoingPacket, MinimumError> {
    use crate::protocol::inventory::{self as inv, Kind as InvKind, Message as InvMessage};
    Ok(OutgoingPacket {
        category: InvKind::UpdateInventoryInfo.category(),
        body: inv::encode(
            InvKind::UpdateInventoryInfo,
            Some(&InvMessage::UpdateInventoryInfo(Some(slots))),
            crate::protocol::DEFAULT_MAX_BODY,
        )
        .map_err(|_| fail())?
        .to_vec(),
    })
}

/// PlayerKilledProcessor for the solo host (slot 0): Alive false and "player_dead".
pub fn player_killed(mission: &mut Mission, tag: i32) -> bool {
    if tag != mission.member.slot {
        // Another player of the play: its MicroPlayer.Alive.
        return mission.dead.insert(tag);
    }
    if !mission.alive {
        return false;
    }
    mission.alive = false;
    if let Some(run) = mission.equal.as_mut() {
        run.falls += 1;
    }
    mission
        .events
        .push((mission.completion.cid, "player_dead".to_owned()));
    true
}

/// ReportSectorPropsProcessor → SectorInstance.RegisterPropList.
pub fn sector_props(
    mission: &mut Mission,
    contents: &MissionContents,
    props: &[(i32, i32)],
    random: &mut dyn MissionRandom,
) -> Result<(), MinimumError> {
    let practice = mission.option.is_practice_mode;
    let Some(sequence) = mission.sequence.as_mut() else {
        return Ok(());
    };
    contents
        .register_props(&mission.quest, sequence, props, practice, random)
        .map_err(|_| fail())
}

/// PropBrokenProcessor: Prop.BreakProp ("prop<BrokenProp>") then NamedProp.BreakNamedProp
/// (EntityName), each with its "destroyprop"/"destroynamedprop" event and its DropErg
/// announcement to the host.
pub fn prop_broken(
    mission: &mut Mission,
    contents: &MissionContents,
    prop: i32,
    entity_name: Option<&str>,
    attacker: i32,
    random: &mut dyn MissionRandom,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let practice = mission.option.is_practice_mode;
    let difficulty = mission.option.difficulty;
    let own = mission.member.slot;
    // ErgInfo.Winner: PickRandomRewardingPlayer among the play's players.
    let slots = mission.slots();
    let pick = usize::try_from(random.next_range(0, slots.len() as i32)).unwrap_or(0);
    let slot = slots.get(pick).copied().unwrap_or(own);
    let Some(sequence) = mission.sequence.as_mut() else {
        return Ok(Vec::new());
    };
    // The broken prop's material group, before it is removed.
    let group = sequence.current.and_then(|g| {
        sequence
            .sectors
            .iter()
            .find(|s| s.group_id == g)
            .and_then(|s| s.props.iter().find(|p| p.id == prop))
            .and_then(|p| p.group.clone())
    });
    let mut packets = Vec::new();
    // AbilityBonus reads every player of the play: this player's own lists and give-up,
    // the others' lists as their AddPlayer left them in the party authority.
    let lists: Vec<(i32, Vec<i32>, Vec<i32>, bool)> = slots
        .iter()
        .map(|&s| {
            if s == own {
                (
                    s,
                    mission.abilities.clone(),
                    mission.titles.clone(),
                    mission.completion.give_up,
                )
            } else {
                let (abilities, titles) = mission.party.bonus_of(mission.party_id, s);
                (s, abilities, titles, false)
            }
        })
        .collect();
    let players: Vec<domain::BonusPlayer<'_>> = lists
        .iter()
        .map(|(s, abilities, titles, give_up)| domain::BonusPlayer {
            slot: *s,
            abilities,
            titles,
            give_up: *give_up,
            reward_penalty: false,
        })
        .collect();
    // CharacterSummary.CharacterID of each player, for the announcements.
    let others = mission.party.players(mission.party_id);
    let names: Vec<(i32, String)> = slots
        .iter()
        .map(|&s| {
            let name = if s == own {
                mission.member.character_id.clone()
            } else {
                others
                    .iter()
                    .find(|(o, _)| *o == s)
                    .and_then(|(_, p)| mission.party.name(p.cid))
            };
            (s, name.unwrap_or_default())
        })
        .collect();
    let mut announced = Vec::new();
    if let Some(mut ergs) =
        contents.break_prop(&mission.quest, sequence, prop, slot, practice, random)
    {
        if let Some(group) = &group {
            // Prop.BreakProp: AbilityBonus after a picked erg of the material group.
            let mut wins = contents.ability_bonus(
                domain::AbilitySource::Prop {
                    quest: &mission.quest,
                },
                &mission.quest,
                &players,
                random,
            );
            contents.place_bonus(sequence, &mut wins, practice);
            announced.extend(announce(&wins, &names)?);
            ergs.extend(wins.into_iter().map(|w| w.erg));
            if attacker == own {
                mission
                    .events
                    .push((mission.completion.cid, format!("destroyprop {group}")));
            }
        }
        packets.extend(announced.iter().cloned());
        packets.push(drop_erg(prop, ergs)?);
    }
    let Some(name) = entity_name else {
        return Ok(packets);
    };
    let Some(sequence) = mission.sequence.as_mut() else {
        return Ok(packets);
    };
    // The DropTable of the named prop (its map name before the uniqueness suffix).
    let drop_table = sequence.current.and_then(|g| {
        sequence
            .sectors
            .iter()
            .find(|s| s.group_id == g)
            .and_then(|s| s.objects.iter().find(|(t, _)| *t == "NamedProp"))
            .and_then(|(_, list)| list.iter().find(|(k, _)| k.as_deref() == Some(name)))
            .and_then(|(_, o)| match o {
                domain::SectorObject::NamedProp { drop_table, .. } => Some(drop_table.clone()),
                _ => None,
            })
    });
    if let Some(mut ergs) = contents.break_named_prop(sequence, name, slot, difficulty, random) {
        // BreakNamedProp: AbilityBonus by the EntityName after PickErg(DropTable).
        let mut wins = contents.ability_bonus(
            domain::AbilitySource::NamedProp {
                entity: name,
                difficulty,
            },
            &mission.quest,
            &players,
            random,
        );
        contents.place_bonus(sequence, &mut wins, false);
        let own_announced = announce(&wins, &names)?;
        packets.extend(own_announced.iter().cloned());
        announced.extend(own_announced);
        ergs.extend(wins.into_iter().map(|w| w.erg));
        // BreakNamedProp: UpdateRankBasis_SuccessMining for the breaker of an ore outside
        // practice.
        if attacker == own && !practice && crate::domain::rank::is_mining(name) {
            mission.rank_notes.push(("GamePlay_success_mining", 1));
        }
        if let Some(table) = drop_table
            && attacker == own
        {
            mission
                .events
                .push((mission.completion.cid, format!("destroynamedprop {table}")));
        }
        packets.push(drop_erg(prop, ergs)?);
    }
    // SendMessageAllPlayers: the other players of the play see the announcements too.
    if !announced.is_empty() {
        for other in mission
            .party
            .others(mission.party_id, mission.completion.cid)
        {
            mission.party.send(other, announced.clone());
        }
    }
    Ok(packets)
}

/// AbilityBonus: SystemMessage(System, "GameUI_Heroes_ItemAbility_Enable_Announce",
/// winner's CharacterID, "heroes_ability_suffix_<AbilityClass>") for each win, and the
/// "AbilityBonus" log of a non-INSTANT erg.
fn announce(
    wins: &[domain::AbilityWin],
    names: &[(i32, String)],
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let mut out = Vec::new();
    for win in wins {
        if win.erg.class != "INSTANT" {
            tracing::info!(slot = win.slot, "mission AbilityBonus erg; values omitted");
        }
        let name = names
            .iter()
            .find(|(s, _)| *s == win.slot)
            .map(|(_, n)| n.clone())
            .unwrap_or_default();
        out.push(super::minimum_shop::system_message(
            0,
            "GameUI_Heroes_ItemAbility_Enable_Announce",
            &[name, format!("heroes_ability_suffix_{}", win.ability_class)],
        )?);
    }
    Ok(out)
}

/// GatheringProcessor → GatheringRock.Loot decided for this player: the packets it gets
/// now (the refusal or the ability announcements), the items to give in order (the
/// GiveAbilityBonus wins, then the loot) and whether a GatherObject follows each give.
#[derive(Debug)]
pub struct Gathered {
    pub packets: Vec<OutgoingPacket>,
    pub gives: Vec<String>,
    pub gather_object: bool,
    pub required_exp: i32,
}

/// GatheringMessage of another player's tag at the host: MicroPlay.GetPlayer(tag) loots
/// for that player, whose frontend owns its inventory, story drops and gathering
/// experience, so the message reaches that player's replica alone through the party
/// authority. False when the tag is this player's (the loot runs here) or no player of
/// the play holds it (Loot answers Fail_InvaildCID without a message).
pub fn forward_gathering(mission: &Mission, gathering: &wire::Gathering) -> bool {
    gathering.gather_tag != mission.member.slot
        && mission.party.play_for(
            mission.party_id,
            gathering.gather_tag,
            &Message::Gathering(gathering.clone()),
        )
}

/// GatheringMessage(EntityName, GatherTag): Loot of the current sector's rock by this
/// player. None when the play has no such rock, the tag is another player's (see
/// `forward_gathering`) or the name is null.
pub fn gathering(
    mission: &mut Mission,
    contents: &MissionContents,
    entity_name: Option<&str>,
    tag: i32,
    random: &mut dyn MissionRandom,
) -> Result<Option<Gathered>, MinimumError> {
    let Some(entity) = entity_name else {
        return Ok(None);
    };
    if tag != mission.member.slot {
        return Ok(None);
    }
    let difficulty = mission.option.difficulty;
    let titles = mission.titles.clone();
    let abilities = mission.abilities.clone();
    let player = domain::Gatherer {
        cid: mission.completion.cid,
        bonus: domain::BonusPlayer {
            slot: mission.member.slot,
            abilities: &abilities,
            titles: &titles,
            give_up: mission.completion.give_up,
            reward_penalty: false,
        },
        gathering_exp: mission.gathering_exp,
    };
    let Some(sequence) = mission.sequence.as_mut() else {
        return Ok(None);
    };
    let group = sequence.current;
    let Some(loot) = contents.loot_gathering(
        sequence,
        &mut mission.story_drops,
        entity,
        player,
        mission.game_time,
        difficulty,
        &mission.quest,
        random,
    ) else {
        return Ok(None);
    };
    let mut packets = Vec::new();
    if loot.refused {
        // CheckLootConstraint: SystemMessage(System, "GameUI_Heroes_GATHERING_<result>").
        packets.push(super::minimum_shop::system_message(
            0,
            &format!("GameUI_Heroes_GATHERING_{}", loot.result.name()),
            &[],
        )?);
        return Ok(Some(Gathered {
            packets,
            gives: Vec::new(),
            gather_object: false,
            required_exp: loot.required_exp,
        }));
    }
    // LootedCidList: the play keeps every player's loot for the rejoin snapshot.
    if loot.result == domain::LootResult::Success
        && let Some(group) = group
    {
        mission
            .party
            .note_looted(mission.party_id, group, entity, mission.completion.cid);
    }
    // GiveAbilityBonus → AbilityBonus: the announcement reaches every player of the play.
    let names = vec![(
        mission.member.slot,
        mission.member.character_id.clone().unwrap_or_default(),
    )];
    let announced = announce(&loot.wins, &names)?;
    if !announced.is_empty() {
        for other in mission
            .party
            .others(mission.party_id, mission.completion.cid)
        {
            mission.party.send(other, announced.clone());
        }
    }
    packets.extend(announced);
    // GiveItemReward(item.ErgType) for each win, then the loot on Success.
    let mut gives: Vec<String> = loot.wins.into_iter().map(|w| w.erg.kind).collect();
    gives.extend(loot.item);
    tracing::info!(
        result = loot.result.name(),
        gives = gives.len(),
        "mission gathering looted; values omitted"
    );
    Ok(Some(Gathered {
        packets,
        gives,
        gather_object: !loot.story,
        required_exp: loot.required_exp,
    }))
}

/// The gives of a Gathered loot (GiveItemReward with SourceEnum.GatheringRock), each
/// followed by GatherObject("gathering", RequireExp) outside a story gathering.
#[allow(clippy::too_many_arguments)]
pub async fn gathering_give(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    mission: &mut Mission,
    cid: i64,
    plan: &Gathered,
    ids: &mut (dyn FnMut() -> Result<i64, MinimumError> + Send),
    random: &mut (dyn MissionRandom + Send),
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let mut packets = Vec::new();
    for class in &plan.gives {
        match give_reward(pool, owner, assets, mission, cid, class, 1, 0, ids).await {
            Ok(given) => packets.extend(given),
            Err(_) => tracing::warn!("mission gathering give refused; values omitted"),
        }
        if plan.gather_object {
            packets.extend(
                gather_object(pool, owner, assets, mission, cid, plan.required_exp, random).await?,
            );
        }
    }
    Ok(packets)
}

/// GatherObject → ManufactureManager.ProcessGatherObject("gathering"): a point of
/// gathering experience on a lucky dice, GameUI_Heroes_Manufacture_GetExperience and the
/// ManufactureInfoMessage; MicroPlayer.GatheringExp follows the IncreaseExp.
async fn gather_object(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    mission: &mut Mission,
    cid: i64,
    required: i32,
    random: &mut (dyn MissionRandom + Send),
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let Some(enhance) = assets.enhance.as_ref() else {
        return Ok(Vec::new());
    };
    let mid = "gathering";
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, owner, cid).await?;
    let row: Option<(i32, i32)> = sqlx::query_as(
        "SELECT grade,experience_point FROM game_manufacture WHERE cid=$1 AND manufacture_utf16=$2 ORDER BY row_id LIMIT 1 FOR UPDATE",
    )
    .bind(cid)
    .bind(utf16(mid))
    .fetch_optional(&mut *tx)
    .await?;
    // !EXP.ContainsKey(mid): the operation fails without a change.
    let Some((grade, experience)) = row else {
        return Ok(Vec::new());
    };
    let max = enhance.manufacture().max_exp(mid, grade);
    let Some((gained, next)) =
        crate::domain::manufacture::gather_experience(max, experience, required, || {
            random.next_range(0, 100)
        })
    else {
        return Ok(Vec::new());
    };
    let mut packets = Vec::new();
    if gained > 0 {
        sqlx::query(
            "UPDATE game_manufacture SET experience_point=$3 WHERE cid=$1 AND manufacture_utf16=$2",
        )
        .bind(cid)
        .bind(utf16(mid))
        .bind(next)
        .execute(&mut *tx)
        .await?;
        let state = super::minimum_manufacture::load(&mut tx, cid).await?;
        packets.push(super::minimum_shop::system_message(
            0,
            "GameUI_Heroes_Manufacture_GetExperience",
            &[gained.to_string(), next.to_string(), max.to_string()],
        )?);
        packets.push(super::minimum_manufacture::info_packet(&state)?);
    }
    tx.commit().await?;
    mission.gathering_exp = mission.gathering_exp.wrapping_add(gained);
    Ok(packets)
}

/// DropErgMessage(BrokenProp, ergs) for the host.
fn drop_erg(prop: i32, ergs: Vec<domain::ErgDrop>) -> Result<OutgoingPacket, MinimumError> {
    packet(&Message::DropErg(DropErg {
        broken_prop: prop,
        monster_entity_name: None,
        ergs: Some(
            ergs.into_iter()
                .map(|e| {
                    Some(Erg {
                        erg_id: e.id,
                        erg_class: Some(e.class),
                        erg_type: Some(e.kind),
                        amount: e.amount,
                        winner: e.winner,
                    })
                })
                .collect(),
        ),
    }))
}

/// PickErgProcessor → Erg.PickErg: the picked erg, to give (GiveItemReward with
/// QuestErg) and answer with PutErg.
pub fn pick_erg(
    mission: &mut Mission,
    contents: &MissionContents,
    erg_id: i32,
) -> Option<domain::ErgDrop> {
    // Erg.PickErg: the erg goes to its winner (any player of the play).
    let sequence = mission.sequence.as_mut()?;
    let group = sequence.current?;
    let winner = sequence
        .sectors
        .iter()
        .find(|s| s.group_id == group)?
        .ergs
        .iter()
        .find(|e| e.id == erg_id)?
        .winner;
    contents.pick_erg(sequence, erg_id, winner)
}

/// The replica of another player starts the host's play (QueryMicroPlayInfo of the
/// started MicroPlay): the shared sectors and the host's sequence, without cores.
pub fn replica_start(mission: &mut Mission, snapshot: super::party_hub::Snapshot) {
    mission.sectors = Some(snapshot.sectors);
    mission.sequence = Some(snapshot.sequence);
    mission.game_time = snapshot.game_time;
    mission.state = party_state::IN_GAME;
}

/// A player entering a play already in progress (rejoin, assist): the replica starts
/// from the host's current sector state and, past the first sector, its quest tracking
/// and pets start as the first MoveToNextSector would have started them.
pub fn replica_join(
    mission: &mut Mission,
    contents: &MissionContents,
    snapshot: super::party_hub::Snapshot,
) -> Result<(), MinimumError> {
    let in_game = snapshot.in_game;
    replica_start(mission, snapshot);
    if in_game {
        let now = std::time::Instant::now();
        super::minimum_mission_finish::start(mission, contents, now)?;
        if mission.pet_usable() {
            mission.pets.start_battle(now);
        }
        mission.in_game = true;
    }
    Ok(())
}

/// A play is still open for this player: in game and not finished, or given up while
/// the others play on.
pub fn play_open(mission: &Mission) -> bool {
    mission.in_game
        && (mission.completion.give_up || mission.left_with_host || !mission.completion.finished)
}

/// SendMemberInfoMessage of this player (MakeMemberInfo with its slot and key).
pub async fn member_info_packet(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    mission: &Mission,
    config: QueryConfig,
    arithmetic: Arithmetic,
) -> Result<OutgoingPacket, MinimumError> {
    let item_limit = mission.item_limit()?;
    let member = member_info(
        pool,
        owner,
        assets,
        cid,
        mission.member.slot,
        mission.member_key,
        item_limit.as_ref(),
        &mission.settings,
        config,
        arithmetic,
    )
    .await?;
    packet(&Message::MemberInfo(Box::new(wire::MemberInfo {
        uid: mission.member.slot,
        info: Some(member.join),
    })))
}

/// MicroPlay.ChangeHost for this player's replica: it becomes the game host in its new
/// slot; its own MemberInfo, then GameStartGranted from the current sector state
/// (GetInfo(isElection: true), CurGameTime, NewSlot and NewKey).
#[allow(clippy::too_many_arguments)]
pub async fn host_takeover(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    mission: &mut Mission,
    config: QueryConfig,
    arithmetic: Arithmetic,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let contents = assets.mission().ok_or_else(fail)?;
    if let Some(slot) = mission.party.slot_of(mission.party_id, cid) {
        mission.member.slot = slot;
    }
    mission.host = true;
    mission.member.state = crate::domain::party::ready_state::HOST;
    mission.state = party_state::IN_GAME;
    let mut packets =
        vec![member_info_packet(pool, owner, assets, cid, mission, config, arithmetic).await?];
    let sequence = mission.sequence.as_ref().ok_or_else(fail)?;
    let mut infos = contents
        .info(&mission.quest, sequence, mission.option.is_practice_mode)
        .map_err(|_| fail())?;
    if let Some(current) = sequence.current {
        infos.current_group = current;
    }
    let players = i32::try_from(mission.party.players(mission.party_id).len()).unwrap_or(1);
    let mut granted = game_start_granted(
        &mission.digest,
        &infos,
        mission.option.difficulty,
        true,
        players.max(1),
    );
    granted.init_game_time = mission.game_time;
    granted.new_slot = mission.member.slot;
    granted.new_key = mission.member_key;
    packets.push(packet(&Message::GameStartGranted(granted))?);
    Ok(packets)
}

/// PutErgMessage of a picked erg.
pub fn put_erg(erg_id: i32, tag: i32) -> Result<OutgoingPacket, MinimumError> {
    packet(&Message::PutErg(PutErg { erg_id, tag }))
}

/// An effect for a player slot: (slot, (MicroPlayEffectType, Amount, Argument)).
type TargetedEffect = (i32, (i32, i32, Option<String>));
/// The class to destroy (unless free) and the effect packets of a consumable use.
pub type ConsumableUse = (Option<String>, Vec<OutgoingPacket>);

/// MicroPlay.ApplyMicroPlayEffect for the solo player: Self effects go to the caster,
/// TargetDead/TargetAlive to the target by its Alive state (party targets select other
/// players, none here), None effects run on the server (ReduceMinClearTime). Revives set
/// Alive and inform "reviving"/"revived"; the list reaches the host as
/// ApplyMicroPlayEffects.
pub fn apply_effect(
    mission: &mut Mission,
    contents: &MissionContents,
    caster: i32,
    target: i32,
    source: &str,
    operation: i32,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let slot = mission.member.slot;
    let slots = mission.slots();
    let mut list: Vec<TargetedEffect> = Vec::new();
    for element in contents.effects(source) {
        if element.operation != operation {
            continue;
        }
        let add = |list: &mut Vec<TargetedEffect>, who: i32| {
            for e in &element.effects {
                list.push((who, e.clone()));
            }
        };
        match element.target {
            0 => {
                for (effect, amount, _) in &element.effects {
                    if *effect == 16 {
                        mission.min_clear_time_reduced += amount;
                    }
                }
            }
            1 if slots.contains(&caster) => add(&mut list, caster),
            2 if slots.contains(&target) && !mission.alive_of(target) => add(&mut list, target),
            3 if slots.contains(&target) && mission.alive_of(target) => add(&mut list, target),
            _ => {}
        }
    }
    if list.is_empty() {
        return Ok(Vec::new());
    }
    // ApplyMicroPlayEffect: the revives of other players count UpdateRankBasis_ReviveParty
    // for the caster (each replica credits only its own player).
    let revived_others = list
        .iter()
        .filter(|(who, (effect, _, _))| matches!(effect, 1 | 2) && *who != caster)
        .count();
    if revived_others > 0 && caster == slot {
        mission.rank_notes.push((
            "GamePlay_revive_party",
            i64::try_from(revived_others).unwrap_or(0),
        ));
    }
    for (who, (effect, _, _)) in &list {
        if !matches!(effect, 1 | 2) {
            continue;
        }
        if *who == slot {
            let cid = mission.completion.cid;
            mission.events.push((cid, "reviving".to_owned()));
            mission.events.push((cid, "revived".to_owned()));
            mission.alive = true;
        } else {
            mission.dead.remove(who);
        }
    }
    let effects_packet = packet(&Message::ApplyMicroPlayEffects(
        wire::ApplyMicroPlayEffects {
            caster,
            effect_name: Some(source.to_owned()),
            effects: Some(
                list.into_iter()
                    .map(|(who, (effect, amount, argument))| {
                        Some(wire::MicroPlayEffect {
                            player_slot_no: who,
                            effect,
                            amount,
                            argument,
                        })
                    })
                    .collect(),
            ),
        },
    ))?;
    // SendMicroPlayEffectMessage goes to the GameHost only.
    let mut packets = if mission.host {
        vec![effects_packet]
    } else {
        Vec::new()
    };
    if matches!(source, "cash_revive_party" | "cash_revive_party_exchange") {
        let name = mission.member.character_id.clone().unwrap_or_default();
        packets.push(super::minimum_shop::system_message(
            2,
            "GameUI_Heroes_PartyProtection_Done",
            &[name],
        )?);
    }
    Ok(packets)
}

/// UseConsumableProcessor for the solo host: BattleInventory.UseConsumable (no inner
/// slots), the UseConsumable effects, then the item to destroy unless the quest is
/// ConsumableFree or the consumable is of infinite use (DraftNum 0). Returns the class to
/// destroy and the effect packets; `None` when the use is refused.
pub fn use_consumable(
    mission: &mut Mission,
    contents: &MissionContents,
    tag: i32,
    part: i32,
    slot: i32,
) -> Result<Option<ConsumableUse>, MinimumError> {
    if tag != mission.member.slot || slot != 0 {
        return Ok(None);
    }
    let Some(row) = mission.consumables.iter_mut().find(|r| r.0 == part) else {
        return Ok(None);
    };
    // ConsumablesInfo.Used(1).
    let (bring, used) = (row.2, row.3);
    if bring < 1 || bring - 1 < used {
        row.3 = bring;
        return Ok(None);
    }
    row.3 += 1;
    let (class, draft) = (row.1.clone(), row.4);
    let packets = apply_effect(mission, contents, tag, 0, &class, 1)?;
    let free = mission.settings.iter().any(|(k, _)| k == "ConsumableFree") || draft == 0;
    // MicroPlayInformer.UseConsumableItem: UpdateRankBasis_UseItem outside practice.
    if !mission.option.is_practice_mode
        && let Some(rank_id) = crate::domain::rank::use_item(&class)
    {
        mission.rank_notes.push((rank_id, 1));
    }
    mission.events.push((
        mission.completion.cid,
        format!(
            "use consumable {} {class} 1",
            if part >= 100 {
                "QuickSlot"
            } else {
                "SubWeapon"
            }
        ),
    ));
    Ok(Some(((!free).then_some(class), packets)))
}

/// MicroPlayer.HoldingItems[class]: the count the character holds.
async fn held(pool: &PgPool, cid: i64, class: &str) -> Result<i64, MinimumError> {
    Ok(sqlx::query_scalar(
        "SELECT COALESCE(SUM(count),0)::BIGINT FROM game_items WHERE owner_id=$1 AND item_class_utf16=$2",
    )
    .bind(cid)
    .bind(utf16(class))
    .fetch_one(pool)
    .await?)
}

/// CheckCoinPaid for the reserved required item: DestroyItem(1, QuestToken) and its
/// inventory update; `Ok(Err(packets))` is the StartGame failure (ITEM_REQUIRED or
/// CANNOT_REMOVE_COIN → GameStartingFailed, LeaveParty, CheckCoinPaidFail).
pub async fn pay_required_item(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    mission: &mut Mission,
) -> Result<Result<Vec<OutgoingPacket>, Vec<OutgoingPacket>>, MinimumError> {
    if mission.state != party_state::IN_SHIP {
        return Ok(Ok(Vec::new()));
    }
    let Some(class) = mission.reserved_item.take() else {
        return Ok(Ok(Vec::new()));
    };
    if held(pool, cid, &class).await? <= 0 {
        return Ok(Err(general_fail("StartGame", "CheckCoinPaidFail")?));
    }
    match destroy_consumable(pool, owner, assets, cid, &class).await {
        Ok(packets) => Ok(Ok(packets)),
        Err(_) => Ok(Err(general_fail("StartGame", "CheckCoinPaidFail")?)),
    }
}

/// DestroyItem of a used consumable (one item), with its inventory update.
pub async fn destroy_consumable(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    class: &str,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let key = utf16(class);
    let request = [super::minimum_give::Request {
        class: &key,
        count: 1,
        bound: false,
        equipment: None,
        attributes: &crate::domain::item_attribute::EMPTY,
    }];
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, owner, cid).await?;
    let applied =
        super::minimum_give::apply(&mut tx, owner, assets, cid, &request, &[], &mut || {
            Err(fail())
        })
        .await?
        .map_err(|_| fail())?;
    tx.commit().await?;
    Ok(vec![inventory_packet(applied.slots)?])
}

/// StoryEntity.QueryStoryDropData for the mission: the character's story progress phases
/// and the inventory count of each candidate class. StoryDrop.TryCount is not persisted
/// yet, so every mission starts at zero tries (rows with MaxTry 1 are unaffected).
async fn story_drop_data(
    pool: &PgPool,
    contents: &domain::MissionContents,
    cid: i64,
    quest: &str,
) -> Result<Vec<domain::StoryDropData>, MinimumError> {
    let rows: Vec<(Vec<u8>, Option<Vec<u8>>)> = sqlx::query_as(
        "SELECT story_line_utf16,phase_utf16 FROM game_story_progress WHERE cid=$1 ORDER BY row_id LIMIT 4096",
    )
    .bind(cid)
    .fetch_all(pool)
    .await?;
    let text = |b: &[u8]| -> Result<String, MinimumError> {
        let units: Vec<u16> = b
            .as_chunks::<2>()
            .0
            .iter()
            .map(|a| u16::from_le_bytes(*a))
            .collect();
        String::from_utf16(&units).map_err(|_| fail())
    };
    let mut progress = Vec::with_capacity(rows.len());
    for (line, phase) in rows {
        progress.push((text(&line)?, phase.as_deref().map(text).transpose()?));
    }
    let tries = std::collections::BTreeMap::new();
    let candidates = contents.story_drop_data(&progress, quest, &|_| 0, &tries);
    let mut held = std::collections::BTreeMap::new();
    for d in &candidates {
        if held.contains_key(&d.item_class) {
            continue;
        }
        let key: Vec<u8> = d
            .item_class
            .encode_utf16()
            .flat_map(u16::to_le_bytes)
            .collect();
        let count: i64 = sqlx::query_scalar(
            "SELECT COALESCE(SUM(count),0)::BIGINT FROM game_items WHERE owner_id=$1 AND item_class_utf16=$2",
        )
        .bind(cid)
        .bind(key)
        .fetch_one(pool)
        .await?;
        held.insert(
            d.item_class.clone(),
            i32::try_from(count).unwrap_or(i32::MAX),
        );
    }
    Ok(contents.story_drop_data(
        &progress,
        quest,
        &|class| held.get(class).copied().unwrap_or(0),
        &tries,
    ))
}
