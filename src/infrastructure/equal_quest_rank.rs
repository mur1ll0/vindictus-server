//! Rankings of Ein Lacher (EqualQuest): the current one of a battle and the total, read from the
//! runs, and the one of the start of the day, kept for the history and for the change of
//! position. docs/future/na-content/ein-lacher-desenho.md, 10.3.
use super::{
    equal_quest::EqualQuests, minimum_assets::Assets, minimum_character::MinimumError,
    minimum_party,
};
use crate::{
    domain::{
        character_class,
        equal_quest::{self as rules, HISTORY_RANKS, PHASE_RANKS, Page, PanelLevel, TOTAL_RANKS},
        map_partition::OutgoingPacket,
    },
    protocol::{
        DEFAULT_MAX_BODY,
        equal_quest::UNREGISTERED,
        equal_quest_rank::{self as wire, Group, Own, Refusal, Request, Row},
        login::PayloadError,
    },
};
use sqlx::{PgPool, Postgres, Transaction};

/// equal_quest_ranks.equal_id of the total.
const TOTAL: i32 = 0;
/// A longer name is not looked up: the client's field and the stored names are shorter.
const MAX_NAME: usize = 64;

/// The best gold run of each character in each battle and with each weapon; of two equal times,
/// the first. $1: the oldest login still ranked. Runs from before 0073 have no class or time.
const BEST: &str = "SELECT DISTINCT ON(r.class,r.weapon,r.equal_id,r.cid) \
     r.class,r.weapon,r.equal_id,r.cid,r.score,r.clear_centis,r.finished_at \
     FROM equal_quest_runs r JOIN game_character_info c ON c.id=r.cid \
     JOIN game_last_connect_info l ON l.id=r.cid \
     WHERE r.medal=3 AND r.clear_centis IS NOT NULL AND r.class IS NOT NULL AND r.weapon IS NOT NULL \
     AND c.status<>1 AND l.last_connect_date_units300>=$1";
const BEST_ORDER: &str = "ORDER BY r.class,r.weapon,r.equal_id,r.cid,r.clear_centis,r.finished_at";
/// Positions in each battle. They are never shared: the client keys its list by them.
const BY_PHASE: &str = "SELECT class,weapon,equal_id,cid,score,clear_centis::BIGINT AS clear_centis,\
     row_number() OVER(PARTITION BY class,weapon,equal_id ORDER BY clear_centis,finished_at,cid)::INTEGER AS position \
     FROM best";
/// Positions in the sum of every battle; of two equal sums, who completed it first.
const BY_TOTAL: &str = "SELECT class,weapon,0 AS equal_id,cid,sum(score)::INTEGER AS score,sum(clear_centis)::BIGINT AS clear_centis,\
     row_number() OVER(PARTITION BY class,weapon ORDER BY sum(score) DESC,max(finished_at),cid)::INTEGER AS position \
     FROM best GROUP BY class,weapon,cid";

fn fail() -> MinimumError {
    MinimumError::Conflict
}
fn packet(body: Result<Vec<u8>, PayloadError>) -> Result<OutgoingPacket, MinimumError> {
    Ok(OutgoingPacket {
        category: UNREGISTERED,
        body: body.map_err(|_| fail())?,
    })
}
/// game_last_connect_info counts 1/300 s from 1900-01-01.
fn active_since(unix: i64) -> i64 {
    (rules::active_since(unix) + 2_208_988_800) * 300
}

/// A group the profile has, with the numbers of the stored runs.
struct Asked {
    group: Group,
    class: i16,
    weapon: i16,
}
/// The group a client names, only when the profile has it.
fn asked(system: &EqualQuests, group: Group) -> Option<Asked> {
    let class = u8::try_from(group.class).ok()?;
    let name = character_class::name(class)?;
    let weapon = system
        .weapons()
        .iter()
        .find(|w| w.class == name && Some(&w.equip_class) == group.weapon.as_ref())?
        .weapon;
    Some(Asked {
        group,
        class: i16::from(class),
        weapon: i16::from(weapon),
    })
}
/// The client's name of a stored group; None once the profile no longer has it.
fn weapon_name(system: &EqualQuests, class: i16, weapon: i16) -> Option<&str> {
    let class = character_class::name(u8::try_from(class).ok()?)?;
    system
        .weapons()
        .iter()
        .find(|w| w.class == class && i16::from(w.weapon) == weapon)
        .map(|w| w.equip_class.as_str())
}

#[derive(sqlx::FromRow)]
struct Ranked {
    class: i16,
    weapon: i16,
    cid: i64,
    position: i32,
    /// The position when the day started; 0 when there was none.
    previous: i32,
    score: i32,
    clear_centis: i64,
    name_utf16: Option<Vec<u8>>,
}
impl Ranked {
    fn time(&self) -> i32 {
        i32::try_from(self.clear_centis).unwrap_or(i32::MAX)
    }
    fn name(&self) -> Result<String, MinimumError> {
        minimum_party::decode(self.name_utf16.as_deref().unwrap_or_default())
    }
    fn row(&self, weapon: &str) -> Result<Row, MinimumError> {
        Ok(Row {
            unknown: 0,
            class: i32::from(self.class),
            weapon: Some(weapon.to_owned()),
            position: self.position,
            previous: self.previous,
            score: rules::points(self.score),
            name: Some(self.name()?),
            time: self.time(),
        })
    }
    fn own(&self, weapon: &str) -> Own {
        Own {
            unknown: 0,
            weapon: Some(weapon.to_owned()),
            position: self.position,
            score: rules::points(self.score),
            time: self.time(),
        }
    }
}

/// A short transaction with the ranking of the start of the day of `now` taken.
async fn begin(pool: &PgPool, now: i64) -> Result<Transaction<'_, Postgres>, MinimumError> {
    let mut tx = pool.begin().await?;
    sqlx::query("SET LOCAL lock_timeout='2s'")
        .execute(&mut *tx)
        .await?;
    sqlx::query("SET LOCAL statement_timeout='5s'")
        .execute(&mut *tx)
        .await?;
    take(&mut tx, now).await?;
    Ok(tx)
}
fn day(now: i64) -> Result<i32, MinimumError> {
    i32::try_from(rules::day(now)).map_err(|_| fail())
}
/// Takes the ranking of the start of the day once. The first need of the day comes later than
/// 7:00 UTC, so only the runs that had ended by then count.
async fn take(tx: &mut Transaction<'_, Postgres>, now: i64) -> Result<(), MinimumError> {
    let day = day(now)?;
    // Two first needs at once: the second waits here for the first and finds the row.
    let first =
        sqlx::query("INSERT INTO equal_quest_rank_days(day) VALUES($1) ON CONFLICT DO NOTHING")
            .bind(day)
            .execute(&mut **tx)
            .await?
            .rows_affected()
            == 1;
    if !first {
        return Ok(());
    }
    let start = rules::day_end(rules::day(now) - 1);
    sqlx::query(&format!(
        "WITH best AS({BEST} AND r.finished_at<to_timestamp($3::DOUBLE PRECISION) {BEST_ORDER}) \
         INSERT INTO equal_quest_ranks(day,class,weapon,equal_id,cid,score,clear_centis,position) \
         SELECT $2::INTEGER,ranked.* FROM({BY_PHASE} UNION ALL {BY_TOTAL}) ranked"
    ))
    .bind(active_since(start))
    .bind(day)
    .bind(start)
    .execute(&mut **tx)
    .await?;
    // The latest two stay, even when nobody came for days.
    sqlx::query(
        "DELETE FROM equal_quest_rank_days WHERE day<(SELECT max(day) FROM equal_quest_rank_days WHERE day<$1)",
    )
    .bind(day)
    .execute(&mut **tx)
    .await?;
    Ok(())
}

/// The first `rows` of a battle or of the total now, and `cid` wherever it is.
async fn current(
    tx: &mut Transaction<'_, Postgres>,
    asked: &Asked,
    equal_id: i32,
    rows: i32,
    cid: i64,
    now: i64,
) -> Result<Vec<Ranked>, MinimumError> {
    let (battle, ranks) = if equal_id == TOTAL {
        ("", BY_TOTAL)
    } else {
        ("AND r.equal_id=$5", BY_PHASE)
    };
    Ok(sqlx::query_as(&format!(
        "WITH best AS({BEST} AND r.class=$2 AND r.weapon=$3 {battle} {BEST_ORDER}),ranked AS({ranks}) \
         SELECT r.class,r.weapon,r.cid,r.position,COALESCE(p.position,0) AS previous,r.score,r.clear_centis,c.name_utf16 \
         FROM ranked r JOIN game_character_info c ON c.id=r.cid \
         LEFT JOIN equal_quest_ranks p ON p.day=$4 AND p.equal_id=$5 AND p.class=r.class AND p.weapon=r.weapon AND p.cid=r.cid \
         WHERE r.position<=$6 OR r.cid=$7 ORDER BY r.position LIMIT $6+1"
    ))
    .bind(active_since(now))
    .bind(asked.class)
    .bind(asked.weapon)
    .bind(day(now)?)
    .bind(equal_id)
    .bind(rows)
    .bind(cid)
    .fetch_all(&mut **tx)
    .await?)
}

/// Positions won (positive) or lost (negative) by `cid` since the start of the day, by battle.
async fn moved(
    tx: &mut Transaction<'_, Postgres>,
    asked: &Asked,
    cid: i64,
    now: i64,
) -> Result<Vec<(i32, i32)>, MinimumError> {
    Ok(sqlx::query_as(&format!(
        "WITH best AS({BEST} AND r.class=$2 AND r.weapon=$3 {BEST_ORDER}),ranked AS({BY_PHASE}) \
         SELECT r.equal_id,p.position-r.position FROM ranked r \
         JOIN equal_quest_ranks p ON p.day=$4 AND p.equal_id=r.equal_id AND p.class=r.class AND p.weapon=r.weapon AND p.cid=r.cid \
         WHERE r.cid=$5 ORDER BY r.equal_id LIMIT 1024"
    ))
    .bind(active_since(now))
    .bind(asked.class)
    .bind(asked.weapon)
    .bind(day(now)?)
    .bind(cid)
    .fetch_all(&mut **tx)
    .await?)
}

/// The Hall of Honor: the total of every group when the day started, with the player's own
/// result with each weapon, empty or not: the client opens its rankings when it arrives. It never
/// asks for it.
pub async fn history(
    pool: &PgPool,
    assets: &Assets,
    cid: i64,
    announced: PanelLevel,
    now: i64,
) -> Result<Vec<OutgoingPacket>, MinimumError> {
    let Some(system) = assets
        .equal_quest()
        .filter(|s| s.level_for(announced) >= PanelLevel::Ranks)
    else {
        return Ok(Vec::new());
    };
    let mut tx = begin(pool, now).await?;
    // Each group's own row can come after its first ones.
    let groups = i32::try_from(system.weapons().len()).map_err(|_| fail())?;
    let ranked: Vec<Ranked> = sqlx::query_as(
        "SELECT r.class,r.weapon,r.cid,r.position,COALESCE(p.position,0) AS previous,r.score,r.clear_centis,c.name_utf16 \
         FROM equal_quest_ranks r JOIN game_character_info c ON c.id=r.cid \
         LEFT JOIN equal_quest_ranks p ON p.day=(SELECT max(day) FROM equal_quest_rank_days WHERE day<$1) \
         AND p.equal_id=r.equal_id AND p.class=r.class AND p.weapon=r.weapon AND p.cid=r.cid \
         WHERE r.day=$1 AND r.equal_id=0 AND c.status<>1 AND (r.position<=$2 OR r.cid=$3) \
         ORDER BY r.class,r.weapon,r.position LIMIT $4",
    )
    .bind(day(now)?)
    .bind(HISTORY_RANKS)
    .bind(cid)
    .bind(groups * (HISTORY_RANKS + 1))
    .fetch_all(&mut *tx)
    .await?;
    let class: i16 =
        sqlx::query_scalar("SELECT class::SMALLINT FROM game_character_info WHERE id=$1")
            .bind(cid)
            .fetch_one(&mut *tx)
            .await?;
    tx.commit().await?;
    let mut rows = Vec::new();
    for r in ranked.iter().filter(|r| r.position <= HISTORY_RANKS) {
        if let Some(weapon) = weapon_name(system, r.class, r.weapon) {
            rows.push(r.row(weapon)?);
        }
    }
    let own = (1..=2)
        .filter_map(|n| Some((n, weapon_name(system, class, n)?)))
        .map(|(n, weapon)| {
            ranked
                .iter()
                .find(|r| r.cid == cid && r.class == class && r.weapon == n)
                .map_or_else(|| Own::none(weapon), |r| r.own(weapon))
        })
        .collect();
    Ok(vec![packet(wire::history(rows, own, DEFAULT_MAX_BODY))?])
}

/// The answer to a request of the client. Its windows wait for one, so they are refused by a
/// message; only the marks of the battle list do without it.
pub async fn answer(
    pool: &PgPool,
    assets: &Assets,
    cid: i64,
    request: Request,
    now: i64,
) -> Option<OutgoingPacket> {
    let system = assets.equal_quest()?;
    let waits = !matches!(request, Request::Moved(_));
    let answered = match request {
        Request::Phase {
            equal_id,
            group,
            rows,
        } => phase(pool, system, cid, (equal_id, group, rows), now).await,
        Request::Moved(group) => changes(pool, system, cid, group, now).await,
        Request::Current { group, page, rows } => {
            let pick = Pick::Page { page, rows };
            total(pool, system, cid, group, pick, now).await
        }
        Request::ByName { group, name, rows } => {
            by_name(pool, system, cid, (group, name, rows), now).await
        }
    };
    match answered {
        Ok(Some(answer)) => return Some(answer),
        Ok(None) => tracing::info!("equal quest ranking request out of range; values omitted"),
        Err(_) => tracing::warn!("equal quest ranking request failed; values omitted"),
    }
    let refusal = || packet(wire::error(Refusal::QueryFailed, DEFAULT_MAX_BODY)).ok();
    waits.then(refusal).flatten()
}

/// None: the profile does not have the battle or the group.
async fn phase(
    pool: &PgPool,
    system: &EqualQuests,
    cid: i64,
    (equal_id, group, rows): (i32, Group, i32),
    now: i64,
) -> Result<Option<OutgoingPacket>, MinimumError> {
    let known = system.phases().iter().any(|p| p.id == equal_id);
    let Some(asked) = asked(system, group).filter(|_| known) else {
        return Ok(None);
    };
    let rows = rows.clamp(1, PHASE_RANKS);
    let mut tx = begin(pool, now).await?;
    let ranked = current(&mut tx, &asked, equal_id, rows, cid, now).await?;
    tx.commit().await?;
    let weapon = asked.group.weapon.as_deref().unwrap_or_default();
    let own = ranked
        .iter()
        .find(|r| r.cid == cid)
        .map_or_else(|| Own::none(weapon), |r| r.own(weapon));
    let list = ranked
        .iter()
        .filter(|r| r.position <= rows)
        .map(|r| r.row(weapon))
        .collect::<Result<_, _>>()?;
    let body = wire::phase(equal_id, &asked.group, list, own, DEFAULT_MAX_BODY);
    packet(body).map(Some)
}

async fn changes(
    pool: &PgPool,
    system: &EqualQuests,
    cid: i64,
    group: Group,
    now: i64,
) -> Result<Option<OutgoingPacket>, MinimumError> {
    let Some(asked) = asked(system, group) else {
        return Ok(None);
    };
    let mut tx = begin(pool, now).await?;
    let changes = moved(&mut tx, &asked, cid, now).await?;
    tx.commit().await?;
    packet(wire::moved(&asked.group, changes, DEFAULT_MAX_BODY)).map(Some)
}

/// Which page of the current total is asked, with its number of rows.
enum Pick<'a> {
    Page {
        page: i32,
        rows: i32,
    },
    /// The one with this character.
    Name {
        name: &'a str,
        rows: i32,
    },
}
impl Pick<'_> {
    /// None: the shown ranking does not have the character.
    fn page(&self, ranked: &[Ranked]) -> Option<Page> {
        let count = i32::try_from(ranked.len()).unwrap_or(TOTAL_RANKS);
        match *self {
            Self::Page { page, rows } => Some(Page::new(count, page, rows)),
            Self::Name { name, rows } => {
                let wanted = name.to_lowercase();
                let found = ranked
                    .iter()
                    .find(|r| r.name().is_ok_and(|n| n.to_lowercase() == wanted))?;
                Some(Page::with(count, found.position, rows))
            }
        }
    }
}

/// The picked page of the current total; None when the character is not in it or the profile
/// does not have the group.
async fn total(
    pool: &PgPool,
    system: &EqualQuests,
    cid: i64,
    group: Group,
    pick: Pick<'_>,
    now: i64,
) -> Result<Option<OutgoingPacket>, MinimumError> {
    let Some(asked) = asked(system, group) else {
        return Ok(None);
    };
    let mut tx = begin(pool, now).await?;
    let mut ranked = current(&mut tx, &asked, TOTAL, TOTAL_RANKS, cid, now).await?;
    tx.commit().await?;
    ranked.retain(|r| r.position <= TOTAL_RANKS);
    let Some(page) = pick.page(&ranked) else {
        return Ok(None);
    };
    let weapon = asked.group.weapon.as_deref().unwrap_or_default();
    let rows = ranked
        .iter()
        .filter(|r| (page.first..=page.last).contains(&r.position))
        .map(|r| r.row(weapon))
        .collect::<Result<_, _>>()?;
    let body = wire::current(page.number, page.ranked, rows, DEFAULT_MAX_BODY);
    packet(body).map(Some)
}

async fn by_name(
    pool: &PgPool,
    system: &EqualQuests,
    cid: i64,
    (group, name, rows): (Group, Option<String>, i32),
    now: i64,
) -> Result<Option<OutgoingPacket>, MinimumError> {
    if asked(system, group.clone()).is_none() {
        return Ok(None);
    }
    let refuse = |why| packet(wire::error(why, DEFAULT_MAX_BODY)).map(Some);
    let Some(name) = name.filter(|n| !n.is_empty() && n.len() <= MAX_NAME) else {
        return refuse(Refusal::NotExistsName);
    };
    let pick = Pick::Name { name: &name, rows };
    let found = total(pool, system, cid, group, pick, now).await?;
    if found.is_some() {
        return Ok(found);
    }
    refuse(match minimum_party::character_by_name(pool, &name).await? {
        Some(_) => Refusal::NotExistsRank,
        None => Refusal::NotExistsName,
    })
}
