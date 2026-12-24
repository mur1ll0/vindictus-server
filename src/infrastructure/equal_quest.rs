//! Ein Lacher (EqualQuest): the private profile (scripts/content/export_equal_quest.py), the
//! day's battles, the entry and end of a run, its medals, stamps and titles, and the packets of
//! the mode and of the client panel. Without the profile nothing here runs.
use super::{
    character_lobby::UserKey, minimum_assets::Assets, minimum_character::MinimumError,
    minimum_growth::GrowthContext, minimum_mission::Mission, minimum_mission_finish::RewardContext,
};
use crate::{
    domain::{
        character_class,
        equal_quest::{
            self as rules, Entry, Factor, PanelLevel, Phase, Record, Stamp, TitleProgress,
            TitleReward, Weapon,
        },
        map_partition::OutgoingPacket,
        quest::QuestOwner,
    },
    protocol::{DEFAULT_MAX_BODY, equal_quest as wire},
};
use rand_core::{OsRng, RngCore};
use serde::Deserialize;
use sqlx::{PgPool, Postgres, Transaction};
use std::{
    collections::{BTreeMap, BTreeSet},
    io::Read,
    time::{Duration, Instant},
};

const FORMAT_VERSION: u32 = 1;
const MAX_PROFILE_BYTES: u64 = 4 * 1024 * 1024;

/// QuestConstraintResult names of the refusals; both texts are in the 1.69 client.
const NOT_CLEARED: &str = "EqualQuestNotCleard";
const NO_PLAYS: &str = "MaxPlayCountFail";
const INVALID: &str = "InvalidQuest";

fn fail() -> MinimumError {
    MinimumError::Conflict
}
fn utf16(s: &str) -> Vec<u8> {
    s.encode_utf16().flat_map(u16::to_le_bytes).collect()
}
pub(super) fn unix_now() -> Result<i64, MinimumError> {
    let now = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map_err(|_| fail())?;
    i64::try_from(now.as_secs()).map_err(|_| fail())
}
fn day_number(unix: i64) -> Result<i32, MinimumError> {
    i32::try_from(rules::day(unix)).map_err(|_| fail())
}

#[derive(Deserialize)]
#[serde(deny_unknown_fields)]
struct File {
    format_version: u32,
    ticket: String,
    phases: Vec<Phase>,
    stamps: Vec<Stamp>,
    titles: Vec<TitleReward>,
    weapons: Vec<Weapon>,
}

/// Which connections get the messages of the client's Ein Lacher windows. A client whose DLL does
/// not handle them throws on the unknown message, and every client comes in by the launcher.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, Deserialize)]
#[serde(rename_all = "snake_case")]
pub enum PanelMessages {
    #[default]
    Off,
    /// Who announced it, up to the announced level.
    Announced,
    /// The first level even to who announced nothing: only to diagnose, with clients that are
    /// known to handle it.
    All,
}

/// A repeated announcement gets the lists again no sooner than this after the last time.
const RESEND: Duration = Duration::from_secs(30);

/// What the client of a connection announced and what it got. It belongs to the connection, not
/// to the character: another one entered by the same client gets the same messages.
#[derive(Clone, Copy, Debug, Default)]
pub struct Announcement {
    level: PanelLevel,
    /// The highest level the lists went out with, and the last time they did.
    sent: Option<(PanelLevel, Instant)>,
}
impl Announcement {
    pub fn level(&self) -> PanelLevel {
        self.level
    }
    /// Takes the announced number. None when it is not a level; otherwise how long an entered
    /// character waits for its lists: a level not sent yet goes out at once, a repeated one does
    /// not make the server send at the client's pace.
    pub fn receive(&mut self, value: i32, now: Instant) -> Option<Duration> {
        self.level = PanelLevel::announced(value)?;
        Some(match self.sent {
            Some((highest, at)) if self.level <= highest => {
                (at + RESEND).saturating_duration_since(now)
            }
            _ => Duration::ZERO,
        })
    }
    /// The lists of `level` go out at `now`.
    pub fn sending(&mut self, level: PanelLevel, now: Instant) {
        if level > PanelLevel::None {
            let highest = self.sent.map_or(level, |(highest, _)| highest.max(level));
            self.sent = Some((highest, now));
        }
    }
}

/// The loaded system: the profile, the panel's factor edits and who gets the client panel's
/// messages (`equal_quest_panel_messages` of the private configuration).
#[derive(Clone, Debug)]
pub struct EqualQuests {
    /// ItemClass of the pass of a battle outside the day's list or past its free plays.
    ticket: String,
    phases: Vec<Phase>,
    stamps: Vec<Stamp>,
    titles: Vec<TitleReward>,
    weapons: Vec<Weapon>,
    edits: BTreeMap<String, [f64; 3]>,
    panel_messages: PanelMessages,
}

impl EqualQuests {
    pub fn read(reader: impl Read) -> Result<Self, MinimumError> {
        let file: File =
            serde_json::from_reader(reader.take(MAX_PROFILE_BYTES)).map_err(|_| fail())?;
        let name = |s: &str| !s.is_empty() && s.len() <= 50 && s.is_ascii() && !s.contains('#');
        let phases_ok = !file.phases.is_empty()
            && file.phases.len() <= 1024
            && file.phases.iter().all(|p| {
                p.id > 0
                    && name(&p.quest)
                    && name(&p.normal_quest)
                    && p.quest != p.normal_quest
                    && p.probability >= 0
                    && [p.boss.hp, p.boss.attack, p.boss.level]
                        .iter()
                        .all(|v| *v > 0)
                    && p.boss.defence >= 0
                    && Factor::initial(&p.boss).valid()
            });
        let ids: BTreeSet<i32> = file.phases.iter().map(|p| p.id).collect();
        let quests: BTreeSet<&str> = file.phases.iter().map(|p| p.quest.as_str()).collect();
        // One row for each reward type, so a medal never pays twice.
        let types: BTreeSet<i16> = file.stamps.iter().map(|s| s.reward_type).collect();
        let rewards_ok = types.len() == file.stamps.len()
            && types.iter().all(|t| (0..=3).contains(t))
            && file
                .stamps
                .iter()
                .all(|s| name(&s.item) && (1..=9999).contains(&s.count))
            && file.titles.len() <= 4096
            && file.titles.iter().all(|t| {
                t.title > 0
                    && t.goal > 0
                    && t.account_goal.is_none_or(|g| g > 0)
                    && (1..=3).contains(&t.grade)
            });
        let weapons_ok = file.weapons.len() <= 256
            && file.weapons.iter().all(|w| {
                character_class::NAMES.contains(&w.class.as_str())
                    && (1..=2).contains(&w.weapon)
                    && name(&w.equip_class)
            });
        if file.format_version != FORMAT_VERSION
            || !phases_ok
            || ids.len() != file.phases.len()
            || quests.len() != file.phases.len()
            || !rewards_ok
            || !weapons_ok
            || !name(&file.ticket)
        {
            return Err(fail());
        }
        Ok(Self {
            ticket: file.ticket,
            phases: file.phases,
            stamps: file.stamps,
            titles: file.titles,
            weapons: file.weapons,
            edits: BTreeMap::new(),
            panel_messages: PanelMessages::Off,
        })
    }
    /// The published `equal_factor` edits of the panel.
    pub fn with_edits(mut self, edits: &BTreeMap<String, [f64; 3]>) -> Self {
        self.edits = edits.clone();
        self
    }
    pub fn with_panel_messages(mut self, who: PanelMessages) -> Self {
        self.panel_messages = who;
        self
    }
    fn stamp(&self, reward_type: i16) -> Option<&Stamp> {
        self.stamps.iter().find(|s| s.reward_type == reward_type)
    }
    /// The messages a connection gets, from the level its client announced.
    pub fn level_for(&self, announced: PanelLevel) -> PanelLevel {
        match self.panel_messages {
            PanelMessages::Off => PanelLevel::None,
            PanelMessages::Announced => announced,
            PanelMessages::All => announced.max(PanelLevel::Lists),
        }
    }
    pub fn phases(&self) -> &[Phase] {
        &self.phases
    }
    pub fn weapons(&self) -> &[Weapon] {
        &self.weapons
    }
    pub fn phase(&self, quest: &str) -> Option<&Phase> {
        self.phases.iter().find(|p| p.quest == quest)
    }
    /// The numbers of a run of `phase` with that class and weapon.
    pub fn factor(&self, phase: &Phase, weapon: Option<(&str, u8)>) -> Factor {
        rules::factor(&self.edits, phase, weapon)
    }
    /// The numbers the same run has without its own panel edit.
    pub fn inherited(&self, phase: &Phase, weapon: Option<(&str, u8)>) -> Factor {
        match weapon {
            Some(_) => rules::factor(&self.edits, phase, None),
            None => Factor::initial(&phase.boss),
        }
    }
    /// The class of the mission's player and which of its two weapons is equipped.
    fn weapon_in(&self, assets: &Assets, mission: &Mission) -> Option<(&'static str, u8)> {
        let class = character_class::name(mission.base_character)?;
        let held: BTreeSet<&str> = mission
            .equipped
            .iter()
            .filter_map(|item| assets.equip_class.get(&utf16(item))?.as_deref())
            .collect();
        self.weapons
            .iter()
            .find(|w| w.class == class && held.contains(w.equip_class.as_str()))
            .map(|w| (class, w.weapon))
    }
}

/// The started run of an Ein Lacher battle, kept in the mission.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Run {
    /// equal_quest_runs.id: the key that makes the end idempotent.
    pub id: i64,
    pub equal_id: i32,
    /// PlayerKilled of the own player: the host's counters do not survive a respawn.
    pub falls: i32,
    pub potion: bool,
    /// The moment the goal was met: the scene and the reward after it are not in the time.
    pub cleared: Option<Instant>,
    pub finished: bool,
    /// The messages the player's connection gets (EqualQuests::level_for).
    pub panel: PanelLevel,
}

fn client_cmd(command: &str) -> Result<OutgoingPacket, MinimumError> {
    Ok(OutgoingPacket {
        category: wire::CLIENT_CMD,
        body: wire::client_cmd(command, DEFAULT_MAX_BODY).map_err(|_| fail())?,
    })
}

/// The host's answer to RegisterServer: the numbers and then the mode for an Ein Lacher battle,
/// and the mode off for every other one, so that it never leaks into the next battle. They go
/// out here because GameStartGranted changes the map at once, before the console queue runs. A
/// weapon changed on the ship sends them again.
pub fn mode_packets(
    assets: &Assets,
    mission: &Mission,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let Some(system) = assets.equal_quest.as_ref().filter(|_| mission.host) else {
        return Ok(Vec::new());
    };
    let Some(phase) = system.phase(&mission.quest) else {
        return Ok(vec![client_cmd("equal_quest_mod 0")?]);
    };
    let weapon = system.weapon_in(assets, mission);
    if weapon.is_none() {
        tracing::warn!("equal quest weapon unknown; the battle's common factor is used");
    }
    Ok(vec![
        client_cmd(&system.factor(phase, weapon).command())?,
        client_cmd("equal_quest_mod 1")?,
    ])
}

/// The battles of `day`, drawn by the first request of the day.
async fn day_battles(
    tx: &mut Transaction<'_, Postgres>,
    system: &EqualQuests,
    day: i32,
) -> Result<Vec<i32>, MinimumError> {
    const READ: &str = "SELECT battles FROM equal_quest_days WHERE day=$1";
    if let Some(battles) = sqlx::query_scalar(READ)
        .bind(day)
        .fetch_optional(&mut **tx)
        .await?
    {
        return Ok(battles);
    }
    let drawn = rules::draw(&system.phases, |n| {
        // Rejection sampling keeps the draw uniform.
        let n = n.max(1);
        let zone = u32::MAX - (u32::MAX % n);
        loop {
            let v = OsRng.next_u32();
            if v < zone {
                return v % n;
            }
        }
    });
    if drawn.is_empty() {
        return Ok(drawn);
    }
    // Two first requests at once: the second waits for the first and keeps its list.
    sqlx::query(
        "INSERT INTO equal_quest_days(day,battles) VALUES($1,$2) ON CONFLICT(day) DO NOTHING",
    )
    .bind(day)
    .bind(&drawn)
    .execute(&mut **tx)
    .await?;
    Ok(sqlx::query_scalar(READ)
        .bind(day)
        .fetch_one(&mut **tx)
        .await?)
}

async fn plays(
    tx: &mut Transaction<'_, Postgres>,
    cid: i64,
    day: i32,
    equal_id: i32,
) -> Result<i64, MinimumError> {
    Ok(sqlx::query_scalar(
        "SELECT count(*) FROM equal_quest_runs WHERE cid=$1 AND day=$2 AND equal_id=$3",
    )
    .bind(cid)
    .bind(day)
    .bind(equal_id)
    .fetch_one(&mut **tx)
    .await?)
}

async fn has_ticket(
    tx: &mut Transaction<'_, Postgres>,
    system: &EqualQuests,
    cid: i64,
) -> Result<bool, MinimumError> {
    Ok(sqlx::query_scalar(
        "SELECT EXISTS(SELECT 1 FROM game_items WHERE owner_id=$1 AND item_class_utf16=$2)",
    )
    .bind(cid)
    .bind(utf16(&system.ticket))
    .fetch_one(&mut **tx)
    .await?)
}

/// Why the character cannot launch an Ein Lacher battle now, as a QuestConstraintResult name;
/// None when it can or when `quest` is not one.
pub(super) async fn refusal(
    tx: &mut Transaction<'_, Postgres>,
    assets: &Assets,
    cid: i64,
    quest: &str,
    practice: bool,
    owner: &QuestOwner,
) -> Result<Option<&'static str>, MinimumError> {
    let Some((system, phase)) = assets
        .equal_quest
        .as_ref()
        .and_then(|s| Some((s, s.phase(quest)?)))
    else {
        return Ok(None);
    };
    if practice {
        return Ok(Some(INVALID));
    }
    if owner
        .owned(&phase.normal_quest)
        .is_none_or(|q| q.clear_count <= 0)
    {
        return Ok(Some(NOT_CLEARED));
    }
    let day = day_number(unix_now()?)?;
    let listed = day_battles(tx, system, day).await?.contains(&phase.id);
    let plays = plays(tx, cid, day, phase.id).await?;
    let ticket = has_ticket(tx, system, cid).await?;
    Ok(rules::entry(listed, plays, ticket)
        .is_none()
        .then_some(NO_PLAYS))
}

/// QuestProgressInfo.PlayCount of the Ein Lacher battles is the plays of the day, which the
/// client panel compares with its limit.
async fn sync_play_counts(
    tx: &mut Transaction<'_, Postgres>,
    system: &EqualQuests,
    cid: i64,
    day: i32,
) -> Result<(), MinimumError> {
    let ids: Vec<i32> = system.phases.iter().map(|p| p.id).collect();
    let quests: Vec<Vec<u8>> = system.phases.iter().map(|p| utf16(&p.quest)).collect();
    sqlx::query(
        "UPDATE game_quests q SET play_count=c.plays
         FROM (SELECT p.quest, count(r.id)::INTEGER AS plays
               FROM unnest($2::INTEGER[],$3::BYTEA[]) AS p(equal_id,quest)
               LEFT JOIN equal_quest_runs r ON r.cid=$1 AND r.day=$4 AND r.equal_id=p.equal_id
               GROUP BY p.quest) c
         WHERE q.owner_id=$1 AND q.quest_utf16=c.quest AND q.play_count<>c.plays",
    )
    .bind(cid)
    .bind(&ids)
    .bind(&quests)
    .bind(day)
    .execute(&mut **tx)
    .await?;
    Ok(())
}

/// What StartGame does with the mission's battle.
pub enum Begin {
    /// Not an Ein Lacher battle, or its run started; the packets of the spent pass.
    Ready(Vec<OutgoingPacket>),
    /// Neither a free play nor a pass is left.
    Refused,
}

/// Counts the play of an Ein Lacher battle, and spends a pass when it is not free. Called once
/// the ship can start; a run that is left before the end is not given back.
pub async fn begin(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    mission: &mut Mission,
    announced: PanelLevel,
) -> Result<Begin, MinimumError> {
    let Some((system, phase)) = assets
        .equal_quest
        .as_ref()
        .and_then(|s| Some((s, s.phase(&mission.quest)?)))
    else {
        return Ok(Begin::Ready(Vec::new()));
    };
    if mission.equal.is_some() {
        return Ok(Begin::Ready(Vec::new()));
    }
    let day = day_number(unix_now()?)?;
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, owner, cid).await?;
    let listed = day_battles(&mut tx, system, day).await?.contains(&phase.id);
    let count = plays(&mut tx, cid, day, phase.id).await?;
    let ticket = has_ticket(&mut tx, system, cid).await?;
    let Some(entry) = rules::entry(listed, count, ticket) else {
        return Ok(Begin::Refused);
    };
    let id: i64 = sqlx::query_scalar(
        "INSERT INTO equal_quest_runs(cid,day,equal_id,ticket,class,weapon) VALUES($1,$2,$3,$4,$5,$6) RETURNING id",
    )
    .bind(cid)
    .bind(day)
    .bind(phase.id)
    .bind(entry == Entry::Ticket)
    .bind(i16::from(mission.base_character))
    .bind(
        system
            .weapon_in(assets, mission)
            .map(|(_, weapon)| i16::from(weapon)),
    )
    .fetch_one(&mut *tx)
    .await?;
    let mut packets = Vec::new();
    if entry == Entry::Ticket {
        let class = utf16(&system.ticket);
        let pass = [super::minimum_give::Request {
            class: &class,
            count: 1,
            bound: false,
            equipment: None,
            attributes: &crate::domain::item_attribute::EMPTY,
        }];
        match super::minimum_give::apply(&mut tx, owner, assets, cid, &pass, &[], &mut || {
            Err(fail())
        })
        .await?
        {
            Ok(applied) => packets.push(super::minimum_mission::inventory_packet(applied.slots)?),
            Err(_) => return Ok(Begin::Refused),
        }
    }
    sync_play_counts(&mut tx, system, cid, day).await?;
    tx.commit().await?;
    mission.equal = Some(Run {
        id,
        equal_id: phase.id,
        falls: 0,
        potion: false,
        cleared: None,
        finished: false,
        panel: system.level_for(announced),
    });
    // The play is already counted: a boss kill does not count it again.
    mission.completion.play_count_updated = true;
    Ok(Begin::Ready(packets))
}

/// A consumable of the battle: any class of the POTION category loses the "no potion" mark.
pub fn note_consumable(assets: &Assets, mission: &mut Mission, class: &str) {
    let Some(run) = mission.equal.as_mut() else {
        return;
    };
    let potion = assets
        .stats_index
        .class(Some(&utf16(class)))
        .and_then(|c| {
            assets
                .economy
                .as_ref()?
                .get(c.source_index)?
                .category
                .as_ref()
        })
        .is_some_and(|c| c.as_bytes() == utf16("POTION"));
    run.potion |= potion;
}

async fn records(
    tx: &mut Transaction<'_, Postgres>,
    cid: i64,
) -> Result<BTreeMap<i32, Record>, MinimumError> {
    let rows: Vec<(i32, i16, bool)> =
        sqlx::query_as("SELECT equal_id,medal,no_potion FROM equal_quest_medals WHERE cid=$1")
            .bind(cid)
            .fetch_all(&mut **tx)
            .await?;
    Ok(rows
        .into_iter()
        .map(|(id, medal, no_potion)| (id, Record { medal, no_potion }))
        .collect())
}

/// EqualQuestTitleReward: the titles the medals reach and the character does not have yet, and
/// the progress of all of them.
async fn give_titles(
    tx: &mut Transaction<'_, Postgres>,
    owner: &UserKey<'_>,
    assets: &Assets,
    system: &EqualQuests,
    cid: i64,
    growth: GrowthContext,
) -> Result<(Vec<OutgoingPacket>, Vec<TitleProgress>), MinimumError> {
    let records = records(tx, cid).await?;
    let titles: Vec<i32> = system.titles.iter().map(|t| t.title).collect();
    let held: Vec<(i32, bool, bool)> = sqlx::query_as(
        "SELECT t.title_id, bool_or(t.cid=$1), bool_or(t.cid<>$1)
         FROM game_titles t JOIN game_character_info c ON c.id=t.cid
         WHERE c.uid=$2 AND t.acquired AND t.title_id=ANY($3) GROUP BY t.title_id",
    )
    .bind(cid)
    .bind(owner.uid)
    .bind(&titles)
    .fetch_all(&mut **tx)
    .await?;
    let own: BTreeSet<i32> = held
        .iter()
        .filter(|(_, own, _)| *own)
        .map(|(t, ..)| *t)
        .collect();
    let on_account: BTreeSet<i32> = held
        .iter()
        .filter(|(.., other)| *other)
        .map(|(t, ..)| *t)
        .collect();
    let progress = rules::title_progress(&system.titles, &system.phases, &records, &on_account);
    let mut packets = Vec::new();
    for p in progress.iter().filter(|p| p.is_reached()) {
        if !own.contains(&p.title) {
            packets.extend(
                super::minimum_growth::acquire_title(tx, owner, assets, cid, p.title, growth)
                    .await?,
            );
        }
    }
    Ok((packets, progress))
}

/// The title progress of the client's achievement panel. The panel counts every title it gets, so
/// the ones the content does not have stay out.
fn title_packet(
    assets: &Assets,
    progress: &[TitleProgress],
) -> Result<OutgoingPacket, MinimumError> {
    let npc = assets.npc.as_ref().ok_or_else(fail)?;
    let progression = npc.progression.as_ref().ok_or_else(fail)?;
    let int = |v: i64| i32::try_from(v).unwrap_or(i32::MAX);
    let rows: Vec<wire::Title> = progress
        .iter()
        .filter(|p| progression.has_title(p.title))
        .map(|p| wire::Title {
            title: p.title,
            progress: int(p.reached),
            goal: int(p.goal),
            account_goal: p.account_goal.map_or(0, int),
            // The client takes a goal of 0 as reached once the bonus is on.
            on_account: p.on_account && p.account_goal.is_some(),
        })
        .collect();
    Ok(OutgoingPacket {
        category: wire::UNREGISTERED,
        body: wire::titles(&rows, DEFAULT_MAX_BODY).map_err(|_| fail())?,
    })
}

/// A line of the NA texts in the chat window (the staged content `ein-lacher` carries them).
fn notice(text: &str, parameters: &[String]) -> Result<OutgoingPacket, MinimumError> {
    let key = format!("GameUI_Heroes_EqualQuest_{text}");
    super::minimum_shop::system_message(super::minimum_shop::SYSTEM, &key, parameters)
}

/// The notice of a delivered stamp. To a client that handles it, the NA message, whose text the
/// client writes; otherwise the same text as a system message.
fn stamp_notice(panel: PanelLevel, stamp: &Stamp) -> Result<OutgoingPacket, MinimumError> {
    let kind = stamp.reward_type;
    if panel >= PanelLevel::Lists {
        return Ok(OutgoingPacket {
            category: wire::UNREGISTERED,
            body: wire::reward(i32::from(kind), &stamp.item, stamp.count, DEFAULT_MAX_BODY)
                .map_err(|_| fail())?,
        });
    }
    // The text of type 0 has no parameters.
    let parameters = if kind == 0 {
        Vec::new()
    } else {
        vec![stamp.item.clone(), stamp.count.to_string()]
    };
    notice(&format!("ItemReward_{kind}"), &parameters)
}

/// EqualQuestItemReward of `reward_type`. False when the catalog cannot give it: the reward
/// stays owed.
async fn give_stamp(
    tx: &mut Transaction<'_, Postgres>,
    rc: &RewardContext<'_>,
    stamp: Option<&Stamp>,
    panel: PanelLevel,
    cid: i64,
    ids: &mut (dyn Iterator<Item = i64> + Send),
    packets: &mut Vec<OutgoingPacket>,
) -> Result<bool, MinimumError> {
    let Some(stamp) = stamp else {
        return Ok(true);
    };
    if !rc.assets.has_item_class(&stamp.item) {
        tracing::warn!("equal quest stamp is not in the item catalog; kept as owed");
        return Ok(false);
    }
    let class = utf16(&stamp.item);
    let gives = [super::minimum_give::Request {
        class: &class,
        count: stamp.count,
        bound: false,
        equipment: None,
        attributes: &crate::domain::item_attribute::EMPTY,
    }];
    let mut next = || ids.next().ok_or_else(fail);
    match super::minimum_give::apply_force_mail(
        tx,
        rc.owner,
        rc.assets,
        cid,
        &[],
        &gives,
        true,
        &mut next,
    )
    .await?
    {
        Ok(given) => {
            packets.push(super::minimum_mission::inventory_packet(
                given.applied.slots,
            )?);
            packets.extend(given.packets);
            packets.push(stamp_notice(panel, stamp)?);
            Ok(true)
        }
        Err(_) => {
            tracing::warn!("equal quest stamp refused by the give planner; kept as owed");
            Ok(false)
        }
    }
}

/// The successful end of a run: its result, the medal, the stamps and the titles, in one
/// transaction. `last` is the final reward; an earlier one (the main goal) waits for the host's
/// combat record. A repeated end finds the run finished and gives nothing.
pub async fn finish(
    mission: &mut Mission,
    rc: &RewardContext<'_>,
    ids: &mut (dyn Iterator<Item = i64> + Send),
    now: Instant,
    last: bool,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let (Some(system), Some(run)) = (rc.assets.equal_quest.as_ref(), mission.equal) else {
        return Ok(Vec::new());
    };
    let record = mission.combat_record.as_ref();
    if run.finished || (record.is_none() && !last) {
        return Ok(Vec::new());
    }
    let cid = mission.completion.cid;
    // The two sources count the same falls: the larger one, never the sum.
    let falls = run.falls.max(record.map_or(0, |r| r.death));
    let hits = record.map(|r| r.hit_take);
    let medal = rules::medal(falls, hits);
    let seconds = mission.completion.start.map(|(start, _)| {
        i32::try_from(now.saturating_duration_since(start).as_secs()).unwrap_or(i32::MAX)
    });
    let clear_centis = mission
        .completion
        .start
        .zip(run.cleared)
        .map(|((start, _), end)| {
            i32::try_from(end.saturating_duration_since(start).as_millis() / 10).unwrap_or(i32::MAX)
        });
    let mut packets = Vec::new();
    let mut tx = super::fiona_character_state::owned_first_fiona(rc.pool, rc.owner, cid).await?;
    let day: Option<i32> = sqlx::query_scalar(
        "UPDATE equal_quest_runs SET finished_at=CURRENT_TIMESTAMP,medal=$3,falls=$4,hits=$5,no_potion=$6,seconds=$7,clear_centis=$8,score=$9
         WHERE id=$1 AND cid=$2 AND finished_at IS NULL RETURNING day",
    )
    .bind(run.id)
    .bind(cid)
    .bind(medal)
    .bind(falls)
    .bind(hits)
    .bind(!run.potion)
    .bind(seconds)
    .bind(clear_centis)
    .bind(clear_centis.map(rules::score))
    .fetch_optional(&mut *tx)
    .await?;
    if let Some(day) = day {
        if medal > 0 {
            sqlx::query(
                "INSERT INTO equal_quest_medals(cid,equal_id,medal,no_potion) VALUES($1,$2,$3,$4)
                 ON CONFLICT(cid,equal_id) DO UPDATE SET medal=GREATEST(equal_quest_medals.medal,excluded.medal),no_potion=equal_quest_medals.no_potion OR excluded.no_potion",
            )
            .bind(cid)
            .bind(run.equal_id)
            .bind(medal)
            .bind(!run.potion)
            .execute(&mut *tx)
            .await?;
            let hits = [(rules::RANK_CONDITION - 1).to_string()];
            let parameters = if medal == 3 { &hits[..] } else { &[] };
            packets.push(notice(&format!("Medal_{medal}"), parameters)?);
        }
        let stamped: i64 = sqlx::query_scalar(
            "SELECT count(*) FROM equal_quest_runs WHERE cid=$1 AND day=$2 AND stamped",
        )
        .bind(cid)
        .bind(day)
        .fetch_one(&mut *tx)
        .await?;
        if stamped < rules::DAILY_STAMPS
            && give_stamp(
                &mut tx,
                rc,
                system.stamp(0),
                run.panel,
                cid,
                ids,
                &mut packets,
            )
            .await?
        {
            sqlx::query("UPDATE equal_quest_runs SET stamped=true WHERE id=$1")
                .bind(run.id)
                .execute(&mut *tx)
                .await?;
        }
        // The greater medal gives the lesser ones' stamps too, each type once per battle.
        let owed: Option<(i16, i16)> = sqlx::query_as(
            "SELECT medal,rewarded FROM equal_quest_medals WHERE cid=$1 AND equal_id=$2",
        )
        .bind(cid)
        .bind(run.equal_id)
        .fetch_optional(&mut *tx)
        .await?;
        if let Some((best, rewarded)) = owed {
            let mut paid = rewarded;
            for reward_type in rewarded + 1..=best {
                if !give_stamp(
                    &mut tx,
                    rc,
                    system.stamp(reward_type),
                    run.panel,
                    cid,
                    ids,
                    &mut packets,
                )
                .await?
                {
                    break;
                }
                paid = reward_type;
            }
            if paid != rewarded {
                sqlx::query(
                    "UPDATE equal_quest_medals SET rewarded=$3 WHERE cid=$1 AND equal_id=$2",
                )
                .bind(cid)
                .bind(run.equal_id)
                .bind(paid)
                .execute(&mut *tx)
                .await?;
            }
        }
        let (given, progress) =
            give_titles(&mut tx, rc.owner, rc.assets, system, cid, rc.growth).await?;
        packets.extend(given);
        if run.panel >= PanelLevel::Lists {
            packets.extend(medal_packets(&mut tx, cid).await?);
        }
        if run.panel >= PanelLevel::Titles {
            packets.push(title_packet(rc.assets, &progress)?);
        }
        tracing::info!(medal, "equal quest finished; other values omitted");
    }
    tx.commit().await?;
    if let Some(run) = mission.equal.as_mut() {
        run.finished = true;
    }
    Ok(packets)
}

/// The medal list of the client panel.
async fn medal_packets(
    tx: &mut Transaction<'_, Postgres>,
    cid: i64,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let rows: Vec<wire::Medal> = records(tx, cid)
        .await?
        .into_iter()
        .map(|(equal_id, r)| wire::Medal {
            equal_id,
            medal: i32::from(r.medal),
            no_potion: r.no_potion,
        })
        .collect();
    Ok(vec![OutgoingPacket {
        category: wire::UNREGISTERED,
        body: wire::medals(&rows, DEFAULT_MAX_BODY).map_err(|_| fail())?,
    }])
}

/// The character entered, its client announced itself, or the day changed: the day's list and the
/// plays shown to the client, the titles another character's medals brought within reach and the
/// lists the client handles. The second value is the time left of the day.
pub async fn enter(
    pool: &PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    cid: i64,
    growth: GrowthContext,
    announced: PanelLevel,
) -> Result<(Vec<OutgoingPacket>, Option<std::time::Duration>), MinimumError> {
    let Some(system) = assets.equal_quest.as_ref() else {
        return Ok((Vec::new(), None));
    };
    let now = unix_now()?;
    let day = day_number(now)?;
    let left = u64::try_from(rules::day_end(rules::day(now)) - now).map_err(|_| fail())?;
    let mut tx = super::fiona_character_state::owned_first_fiona(pool, owner, cid).await?;
    let battles = day_battles(&mut tx, system, day).await?;
    sync_play_counts(&mut tx, system, cid, day).await?;
    let (mut packets, progress) = give_titles(&mut tx, owner, assets, system, cid, growth).await?;
    let level = system.level_for(announced);
    if level >= PanelLevel::Lists {
        let rows: Vec<(i32, wire::Daily)> = system
            .phases
            .iter()
            .map(|p| {
                (
                    p.id,
                    wire::Daily {
                        unknown: false,
                        today: battles.contains(&p.id),
                    },
                )
            })
            .collect();
        packets.push(OutgoingPacket {
            category: wire::UNREGISTERED,
            body: wire::daily(&rows, DEFAULT_MAX_BODY).map_err(|_| fail())?,
        });
        packets.extend(medal_packets(&mut tx, cid).await?);
    }
    if level >= PanelLevel::Titles {
        packets.push(title_packet(assets, &progress)?);
    }
    tx.commit().await?;
    Ok((packets, Some(std::time::Duration::from_secs(left))))
}

#[cfg(test)]
mod tests {
    use super::*;
    use serde_json::{Value, json};

    fn profile() -> Value {
        json!({
            "format_version":1, "ticket":"ticket_equalquest",
            "phases":[
                {"id":28,"quest":"quest_a_equal","normal_quest":"quest_a","probability":1,"boss":{"hp":423000,"attack":16400,"defence":4000,"level":90},"title_checks":[7]},
                {"id":29,"quest":"quest_b_equal","normal_quest":"quest_b","probability":0,"boss":{"hp":1080000,"attack":1,"defence":0,"level":1},"title_checks":[]}
            ],
            "stamps":[{"reward_type":0,"item":"equalquest_stamp","count":1},{"reward_type":3,"item":"equalquest_stamp","count":3}],
            "titles":[{"id":7,"title":420726,"no_potion":false,"matched":true,"goal":50,"account_goal":25,"grade":3,"score":true}],
            "weapons":[{"class":"Fiona","weapon":2,"equip_class":"HAMMER"}]
        })
    }
    fn read(profile: &Value) -> Result<EqualQuests, MinimumError> {
        EqualQuests::read(profile.to_string().as_bytes())
    }

    #[test]
    fn reads_the_exported_profile_and_keeps_the_client_messages_off() {
        let system = read(&profile()).unwrap();
        let levels = [
            PanelLevel::None,
            PanelLevel::Lists,
            PanelLevel::Titles,
            PanelLevel::Ranks,
        ];
        let read_as = |who: PanelMessages| {
            let system = system.clone().with_panel_messages(who);
            levels.map(|announced| system.level_for(announced))
        };
        assert_eq!(levels.map(|l| system.level_for(l)), [PanelLevel::None; 4]);
        assert_eq!(read_as(PanelMessages::Announced), levels);
        let mut all = levels;
        all[0] = PanelLevel::Lists;
        assert_eq!(read_as(PanelMessages::All), all);
        let key = |name: &str| serde_json::from_value::<PanelMessages>(json!(name));
        assert_eq!(key("announced").unwrap(), PanelMessages::Announced);
        assert!(key("typed_login").is_err());
        assert_eq!(system.phase("quest_a_equal").map(|p| p.id), Some(28));
        assert!(system.phase("quest_a").is_none());
        let phase = &system.phases()[1];
        assert_eq!(system.factor(phase, None).a, 100.0);
        // A class row inherits the battle's edit; the battle row inherits the initial numbers.
        let edits = [("quest_b_equal#*#0".to_owned(), [2.0, 3.0, 0.0])].into();
        let system = system.with_edits(&edits);
        let phase = &system.phases()[1];
        assert_eq!(system.factor(phase, Some(("Fiona", 2))).a, 2.0);
        assert_eq!(system.inherited(phase, Some(("Fiona", 2))).a, 2.0);
        assert_eq!(system.inherited(phase, None).a, 100.0);
    }

    #[test]
    fn an_announcement_brings_the_lists_once_and_repeats_slowly() {
        let start = Instant::now();
        let after = |seconds| start + Duration::from_secs(seconds);
        let now = Some(Duration::ZERO);

        // Before the character enters nothing went out; the entry then sends with its level.
        let mut before = Announcement::default();
        assert_eq!(before.receive(2, start), now);
        assert_eq!(before.level(), PanelLevel::Titles);
        before.sending(before.level(), after(5));
        assert_eq!(before.receive(2, after(6)), Some(Duration::from_secs(29)));

        // After it: the entry of a silent client sent nothing, so the lists go out at once.
        let mut late = Announcement::default();
        late.sending(late.level(), start);
        assert_eq!(late.receive(1, after(1)), now);
        late.sending(late.level(), after(1));
        // A higher level is news; the same, or a lower one, waits, however often it comes.
        assert_eq!(late.receive(i32::MAX, after(2)), now);
        assert_eq!(late.level(), PanelLevel::Ranks);
        late.sending(late.level(), after(2));
        for value in [3, 1, 3, 2, 3] {
            assert_eq!(late.receive(value, after(2)), Some(RESEND));
        }
        assert_eq!(late.receive(3, after(40)), now);
        // What is not a level changes nothing.
        for value in [0, -1, i32::MIN] {
            assert_eq!(late.receive(value, after(41)), None);
        }
        assert_eq!(late.level(), PanelLevel::Ranks);
    }

    #[test]
    fn refuses_a_profile_it_cannot_trust() {
        for (path, value) in [
            ("/format_version", json!(2)),
            ("/ticket", json!("")),
            ("/phases", json!([])),
            ("/phases/1/id", json!(28)),
            ("/phases/1/quest", json!("quest_a_equal")),
            ("/phases/0/quest", json!("quest#a")),
            ("/phases/0/normal_quest", json!("quest_a_equal")),
            ("/phases/0/probability", json!(-1)),
            ("/phases/0/boss/hp", json!(0)),
            ("/phases/0/boss/extra", json!(1)),
            ("/stamps/1/reward_type", json!(0)),
            ("/stamps/1/reward_type", json!(4)),
            ("/stamps/0/count", json!(0)),
            ("/titles/0/goal", json!(0)),
            ("/titles/0/grade", json!(4)),
            ("/weapons/0/class", json!("Nobody")),
            ("/weapons/0/weapon", json!(3)),
        ] {
            let mut changed = profile();
            let (parent, key) = path.rsplit_once('/').unwrap();
            let parent = changed.pointer_mut(parent).unwrap();
            match key.parse::<usize>() {
                Ok(n) => parent[n] = value,
                Err(_) => parent[key] = value,
            }
            assert!(read(&changed).is_err(), "{path}");
        }
        assert!(EqualQuests::read(&b"{}"[..]).is_err());
    }
}
