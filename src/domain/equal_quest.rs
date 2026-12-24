//! Rules of Ein Lacher (EqualQuest): the day and its drawn battles, the medal of a run, the
//! stamps and titles it earns, and the three numbers of the equalized damage.
//! docs/future/na-content/ein-lacher-desenho.md has the evidence. The factor criterion is ours
//! and PROVISIONAL: the operator confirms it after playing.
use serde::Deserialize;
use std::collections::{BTreeMap, BTreeSet};

/// Battles drawn for each day (the NA help text).
pub const DAILY_BATTLES: usize = 10;
/// EqualQuest_PlayCountLimit (EN-US): plays of a listed battle per day without a pass.
pub const FREE_PLAYS: i64 = 10;
/// Battles per day that give the stamp of reward type 0 (the NA help text).
pub const DAILY_STAMPS: i64 = 20;
/// The day changes at 7:00 UTC.
const DAY_START: i64 = 7 * 3600;
const DAY: i64 = 86_400;
/// EqualQuest_OverDeathCount (EN-US): the falls that lose every medal.
const OVER_DEATH_COUNT: i32 = 4;
/// EqualQuestRankCondition (EN-US): the hits that lose the gold.
pub const RANK_CONDITION: i32 = 4;
/// 300 points, in hundredths.
const MAX_SCORE: i32 = 30_000;

/// The Ein Lacher day of a Unix time, in seconds.
pub fn day(unix: i64) -> i64 {
    (unix - DAY_START).div_euclid(DAY)
}
/// The Unix time the day `day` ends.
pub fn day_end(day: i64) -> i64 {
    (day + 1) * DAY + DAY_START
}

/// One battle of the private profile.
#[derive(Clone, Debug, PartialEq, Eq, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Phase {
    /// EqualQuestInfo.EqualQuestID.
    pub id: i32,
    /// EqualQuestInfo.QuestID (`…_equal`).
    pub quest: String,
    /// The same battle outside the mode, which must be cleared first.
    pub normal_quest: String,
    /// EqualQuestInfo.Probability: the weight of the draw (0 never enters the list).
    pub probability: i32,
    pub boss: Boss,
    /// EqualQuestSettingClient.TitleCheckID: the `match` title rewards the battle counts for.
    pub title_checks: Vec<i32>,
}
/// MonsterInfo of the battle's boss at difficulty 999.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Boss {
    pub hp: i32,
    pub attack: i32,
    pub defence: i32,
    pub level: i32,
}
/// EqualQuestItemReward: 0 for each completed battle, 1 to 3 for the first medal of that type.
#[derive(Clone, Debug, PartialEq, Eq, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Stamp {
    pub reward_type: i16,
    pub item: String,
    pub count: i32,
}
/// EqualQuestTitleReward.
#[derive(Clone, Debug, PartialEq, Eq, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct TitleReward {
    pub id: i32,
    pub title: i32,
    /// GoalCondition `no_potion`.
    pub no_potion: bool,
    /// MatchType `match`: only the battles whose TitleCheckID has `id`; otherwise any.
    pub matched: bool,
    pub goal: i64,
    /// AccountBonusMatchValue: the goal once another character of the account has the title.
    pub account_goal: Option<i64>,
    /// The lowest medal that counts.
    pub grade: i16,
    /// IsScoreCondition: the goal is a sum of medal points.
    pub score: bool,
}
/// EquipItemInfo.EquipClass of a class's first or second weapon.
#[derive(Clone, Debug, PartialEq, Eq, Deserialize)]
#[serde(deny_unknown_fields)]
pub struct Weapon {
    pub class: String,
    /// 1 (IsFirstWeapon) or 2 (IsSecondWeapon).
    pub weapon: u8,
    pub equip_class: String,
}

/// The battles of a day: up to [`DAILY_BATTLES`] different ones, each pick weighted by
/// Probability. `dice(n)` answers a uniform number in `0..n`.
pub fn draw(phases: &[Phase], mut dice: impl FnMut(u32) -> u32) -> Vec<i32> {
    let mut left: Vec<(i32, u32)> = phases
        .iter()
        .filter_map(|p| {
            let weight = u32::try_from(p.probability).ok().filter(|w| *w > 0)?;
            Some((p.id, weight))
        })
        .collect();
    let mut out = Vec::new();
    while out.len() < DAILY_BATTLES && !left.is_empty() {
        let total = left.iter().fold(0_u32, |a, (_, w)| a.saturating_add(*w));
        let mut roll = dice(total);
        let at = left
            .iter()
            .position(|(_, w)| match roll.checked_sub(*w) {
                Some(rest) => {
                    roll = rest;
                    false
                }
                None => true,
            })
            .unwrap_or(left.len() - 1);
        out.push(left.remove(at).0);
    }
    out.sort_unstable();
    out
}

/// What a run needs to start.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Entry {
    Free,
    /// One pass (`ticket_equalquest`) is spent.
    Ticket,
}
/// A battle of the list goes out free up to [`FREE_PLAYS`] times a day; any other run costs a
/// pass (client.dll 180574090 and 1812b7cb0). None refuses it.
pub fn entry(listed: bool, plays: i64, has_ticket: bool) -> Option<Entry> {
    if listed && plays < FREE_PLAYS {
        Some(Entry::Free)
    } else {
        has_ticket.then_some(Entry::Ticket)
    }
}

/// The medal of a completed run: 3 gold (no fall, up to three hits), 2 silver (no fall), 1
/// bronze (up to three falls), 0 none. An unknown number of hits never gives the gold.
pub fn medal(falls: i32, hits: Option<i32>) -> i16 {
    if falls >= OVER_DEATH_COUNT {
        0
    } else if falls > 0 {
        1
    } else if hits.is_some_and(|h| h < RANK_CONDITION) {
        3
    } else {
        2
    }
}

/// The score of a cleared battle in hundredths of a point, from its time in hundredths of a
/// second: 300 less the seconds (the NA help text, which records two decimals). A longer time
/// scores 0; the NA text does not say.
pub fn score(clear_centis: i32) -> i32 {
    MAX_SCORE.saturating_sub(clear_centis).clamp(0, MAX_SCORE)
}

/// The messages of the mode a client.dll handles, each level with the ones before it. The client
/// says its own in a message of ours: one it does not know makes it throw.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, PartialOrd, Ord)]
pub enum PanelLevel {
    /// It announced nothing.
    #[default]
    None,
    /// The day's list, the medals and the notice of a stamp.
    Lists,
    /// The title progress.
    Titles,
    /// The rankings.
    Ranks,
}
impl PanelLevel {
    /// The announced number: a later client's is taken as the last one known here, and one below
    /// the first is not a level.
    pub fn announced(value: i32) -> Option<Self> {
        match value {
            ..=0 => None,
            1 => Some(Self::Lists),
            2 => Some(Self::Titles),
            3.. => Some(Self::Ranks),
        }
    }
}

/// Rows of the ranking of a battle (the NA help text).
pub const PHASE_RANKS: i32 = 15;
/// Rows of the current total ranking of a weapon (the NA help text).
pub const TOTAL_RANKS: i32 = 30;
/// Rows of the Hall of Honor, the total at the start of the day, of a weapon (the NA help text).
pub const HISTORY_RANKS: i32 = 10;
/// The rankings show who logged in within these days (the NA notice).
const ACTIVE_DAYS: i64 = 30;

/// The Unix time of the oldest login still ranked at `unix`.
pub fn active_since(unix: i64) -> i64 {
    unix - ACTIVE_DAYS * DAY
}
/// The points the client shows: the decimals are kept but not displayed (the NA help text).
pub fn points(score: i32) -> i32 {
    score / 100
}
/// One page of the total ranking.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Page {
    /// From 1 on.
    pub number: i32,
    /// Rows of all the pages.
    pub ranked: i32,
    /// Positions `first..=last`; none when `last < first`.
    pub first: i32,
    pub last: i32,
}
impl Page {
    /// The page `number` of `size` rows out of `ranked`, both taken from a client and brought into
    /// range. An empty ranking has one empty page.
    pub fn new(ranked: i32, number: i32, size: i32) -> Self {
        let ranked = ranked.clamp(0, TOTAL_RANKS);
        let size = size.clamp(1, TOTAL_RANKS);
        let pages = ((ranked + size - 1) / size).max(1);
        let number = number.clamp(1, pages);
        Self {
            number,
            ranked,
            first: (number - 1) * size + 1,
            last: (number * size).min(ranked),
        }
    }
    /// The page with `position`, which the ranking has.
    pub fn with(ranked: i32, position: i32, size: i32) -> Self {
        let size = size.clamp(1, TOTAL_RANKS);
        Self::new(ranked, (position - 1).max(0) / size + 1, size)
    }
}

/// The best results of one character in one battle.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Record {
    /// The highest medal; EqualQuestScore gives it 1, 2 or 3 points.
    pub medal: i16,
    /// The battle was once completed without a potion.
    pub no_potion: bool,
}

/// How far the records are from one title reward.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct TitleProgress {
    pub title: i32,
    /// Battles counted, or points for a score reward. It goes past the goal.
    pub reached: i64,
    pub goal: i64,
    pub account_goal: Option<i64>,
    /// Another character of the account has the title, so `account_goal` is enough.
    pub on_account: bool,
}
impl TitleProgress {
    pub fn is_reached(&self) -> bool {
        let goal = self.account_goal.filter(|_| self.on_account);
        self.reached >= goal.unwrap_or(self.goal)
    }
}

/// The progress of every title reward, in their order; `on_account` has the titles of the
/// account's other characters.
pub fn title_progress(
    rewards: &[TitleReward],
    phases: &[Phase],
    records: &BTreeMap<i32, Record>,
    on_account: &BTreeSet<i32>,
) -> Vec<TitleProgress> {
    let checks: BTreeMap<i32, &[i32]> = phases
        .iter()
        .map(|p| (p.id, p.title_checks.as_slice()))
        .collect();
    rewards
        .iter()
        .map(|r| {
            let counted = records.iter().filter(|(id, record)| {
                record.medal > 0
                    && record.medal >= if r.score { 1 } else { r.grade }
                    && (record.no_potion || !r.no_potion)
                    && (!r.matched || checks.get(id).is_some_and(|c| c.contains(&r.id)))
            });
            let reached: i64 = if r.score {
                counted.map(|(_, record)| i64::from(record.medal)).sum()
            } else {
                counted.map(|_| 1).sum()
            };
            TitleProgress {
                title: r.title,
                reached,
                goal: r.goal,
                account_goal: r.account_goal,
                on_account: on_account.contains(&r.title),
            }
        })
        .collect()
}

/// The three numbers of the equalized damage (`equal_quest_factor a b c`).
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Factor {
    /// The player's whole damage coefficient when no effect raises the attack. server.dll uses
    /// the integer part, so it is never below 1.
    pub a: f64,
    /// The base of the damage coefficient of the monster's hits.
    pub b: f64,
    /// The reference health of the damage taken; 0 turns the health scale off.
    pub c: f64,
}

/// PROVISIONAL reference constants of [`Factor::initial`]: every estimate of ours is here.
mod reference {
    /// The boss falls in this time (the criterion of 03-meta-ate-o-nivel-95.md, 3.1).
    pub const BATTLE_SECONDS: f64 = 180.0;
    /// ESTIMATE: damage per second each coefficient point yields, to be calibrated in game. It
    /// comes from one case: a level 95 solo run of a normal boss (595,000 health, 15,000
    /// defence) in about 420 s at attack 20,000, whose coefficient is 23.6. There is no
    /// measurement per class or weapon yet, so all of them share it.
    pub const YIELD: f64 = 60.0;
    /// `a` stays between 1 (0 would make the boss immune) and 100, a little over twice the 43.6
    /// where the 1.69 formula stops: past that the estimate is wrong, not the boss strong.
    pub const A_RANGE: (f64, f64) = (1.0, 100.0);
    /// ESTIMATE: defence of a level 95 character: 9,495 of the unenhanced armour set plus
    /// about 2,500 of enhancement, scrolls and shield.
    pub const DEFENCE: f64 = 12_000.0;
    /// The NA potion heals `maximum health x value x 0.00014` in the mode instead of `value`:
    /// the same amount at this health.
    pub const HEALTH: f64 = 7_143.0;
}

fn milli(v: f64) -> f64 {
    (v * 1000.0).round() / 1000.0
}

impl Factor {
    /// The values the panel and the server accept.
    pub const MAX_A: f64 = 1_000.0;
    pub const MAX_B: f64 = 1_000.0;
    pub const MAX_C: f64 = 1_000_000.0;

    /// PROVISIONAL numbers of a battle before calibration, the same for every class and weapon.
    /// The boss defence takes no part: the mode ignores it when the player's attack is 0.
    pub fn initial(boss: &Boss) -> Self {
        let a = f64::from(boss.hp) / (reference::BATTLE_SECONDS * reference::YIELD);
        // server.dll 408a1210: the normal coefficient of a monster's hit in the 1.69.
        let level = (f64::from(boss.level) * 0.125).powf(1.6);
        let reach = (f64::from(boss.attack) - reference::DEFENCE).max(0.0);
        let b = (level + 0.023 * reach) * 0.22 + 3.5;
        Self {
            a: a.round().clamp(reference::A_RANGE.0, reference::A_RANGE.1),
            b: milli(b),
            c: reference::HEALTH,
        }
    }
    /// Finite, `a` >= 1, `b` > 0 and `c` >= 0 once written with three decimals.
    pub fn valid(&self) -> bool {
        (1.0..=Self::MAX_A).contains(&self.a)
            && (0.001..=Self::MAX_B).contains(&self.b)
            && (0.0..=Self::MAX_C).contains(&self.c)
    }
    /// The three decimals the panel stores and the console line carries.
    pub fn rounded(&self) -> Self {
        Self {
            a: milli(self.a),
            b: milli(self.b),
            c: milli(self.c),
        }
    }
    /// The console line: three plain decimal numbers (f64's Display has no exponent).
    pub fn command(&self) -> String {
        let Self { a, b, c } = self.rounded();
        format!("equal_quest_factor {a} {b} {c}")
    }
}

/// The key of a panel edit: `<quest>#<class>#<weapon>`, or `<quest>#*#0` for every class.
pub fn factor_key(quest: &str, weapon: Option<(&str, u8)>) -> String {
    let (class, weapon) = weapon.unwrap_or(("*", 0));
    format!("{quest}#{class}#{weapon}")
}
/// Whether `key` is a [`factor_key`].
pub fn is_factor_key(key: &str) -> bool {
    let mut parts = key.split('#');
    let (Some(quest), Some(class), Some(weapon), None) =
        (parts.next(), parts.next(), parts.next(), parts.next())
    else {
        return false;
    };
    !quest.is_empty()
        && match weapon {
            "0" => class == "*",
            "1" | "2" => super::character_class::NAMES.contains(&class),
            _ => false,
        }
}
/// The numbers of one run: the edit of its class and weapon, the edit of the whole battle, or
/// the provisional ones.
pub fn factor(
    edits: &BTreeMap<String, [f64; 3]>,
    phase: &Phase,
    weapon: Option<(&str, u8)>,
) -> Factor {
    weapon
        .and_then(|w| edits.get(&factor_key(&phase.quest, Some(w))))
        .or_else(|| edits.get(&factor_key(&phase.quest, None)))
        .map(|[a, b, c]| Factor {
            a: *a,
            b: *b,
            c: *c,
        })
        .unwrap_or_else(|| Factor::initial(&phase.boss))
}

#[cfg(test)]
mod tests {
    use super::*;

    fn phase(id: i32, probability: i32, title_checks: &[i32]) -> Phase {
        Phase {
            id,
            quest: format!("quest_{id}_equal"),
            normal_quest: format!("quest_{id}"),
            probability,
            boss: Boss {
                hp: 423_000,
                attack: 15_000,
                defence: 4_000,
                level: 95,
            },
            title_checks: title_checks.to_vec(),
        }
    }

    #[test]
    fn the_day_changes_at_seven_utc() {
        // 2026-12-24T07:00:00Z.
        let change = 1_782_284_400 + 183 * DAY;
        assert_eq!(change % DAY, DAY_START);
        assert_eq!(day(change) - day(change - 1), 1);
        assert_eq!(day_end(day(change - 1)), change);
        assert_eq!(day_end(day(change)), change + DAY);
    }

    #[test]
    fn the_draw_takes_ten_different_battles_with_a_weight() {
        let mut phases: Vec<Phase> = (1..=28).map(|id| phase(id, 1, &[])).collect();
        phases[0].probability = 0;
        let mut seed = 7_u32;
        for _ in 0..200 {
            let list = draw(&phases, |n| {
                seed = seed.wrapping_mul(1_664_525).wrapping_add(1_013_904_223);
                (seed >> 8) % n
            });
            assert_eq!(list.len(), DAILY_BATTLES);
            assert_eq!(list.iter().collect::<BTreeSet<_>>().len(), DAILY_BATTLES);
            assert!(!list.contains(&1));
        }
        // Fewer battles than the list: all of them, once.
        assert_eq!(draw(&phases[..4], |_| 0), [2, 3, 4]);
        // The weight decides the pick: 9 of 10 rolls fall on the heavier battle.
        let two = [phase(1, 1, &[]), phase(2, 9, &[])];
        let first = |roll: u32| {
            let mut dice = vec![0, roll];
            let mut totals = Vec::new();
            let list = draw(&two, |n| {
                totals.push(n);
                dice.pop().unwrap()
            });
            assert_eq!(list, [1, 2]);
            totals[1]
        };
        // The second total is the weight that was left over.
        assert_eq!((first(0), first(1), first(9)), (9, 1, 1));
        assert!(draw(&[], |_| 0).is_empty());
    }

    #[test]
    fn a_listed_battle_is_free_ten_times_then_needs_the_pass() {
        assert_eq!(entry(true, 0, false), Some(Entry::Free));
        assert_eq!(entry(true, 9, true), Some(Entry::Free));
        assert_eq!(entry(true, 10, true), Some(Entry::Ticket));
        assert_eq!(entry(true, 10, false), None);
        assert_eq!(entry(false, 0, true), Some(Entry::Ticket));
        assert_eq!(entry(false, 0, false), None);
    }

    #[test]
    fn medals_follow_falls_then_hits() {
        assert_eq!(medal(0, Some(0)), 3);
        assert_eq!(medal(0, Some(3)), 3);
        assert_eq!(medal(0, Some(4)), 2);
        assert_eq!(medal(0, None), 2);
        assert_eq!(medal(1, Some(0)), 1);
        assert_eq!(medal(3, Some(90)), 1);
        assert_eq!(medal(4, Some(0)), 0);
    }

    #[test]
    fn titles_count_battles_or_points_and_the_account_lowers_the_goal() {
        let reward = |id, title, goal| TitleReward {
            id,
            title,
            no_potion: false,
            matched: false,
            goal,
            account_goal: None,
            grade: 1,
            score: false,
        };
        let phases = [phase(1, 1, &[7, 8]), phase(2, 1, &[8]), phase(3, 1, &[])];
        let rewards = [
            reward(1, 101, 3),
            TitleReward {
                grade: 3,
                ..reward(2, 102, 1)
            },
            TitleReward {
                matched: true,
                ..reward(7, 107, 1)
            },
            TitleReward {
                matched: true,
                score: true,
                account_goal: Some(3),
                ..reward(8, 108, 5)
            },
            TitleReward {
                no_potion: true,
                grade: 2,
                ..reward(9, 109, 1)
            },
        ];
        let progress = |rows: &[(i32, i16, bool)], account: &[i32]| {
            let records = rows
                .iter()
                .map(|(id, medal, no_potion)| {
                    (
                        *id,
                        Record {
                            medal: *medal,
                            no_potion: *no_potion,
                        },
                    )
                })
                .collect();
            title_progress(
                &rewards,
                &phases,
                &records,
                &account.iter().copied().collect(),
            )
        };
        let reached = |rows: &[(i32, i16, bool)], account: &[i32]| -> Vec<i32> {
            progress(rows, account)
                .iter()
                .filter(|p| p.is_reached())
                .map(|p| p.title)
                .collect()
        };
        assert!(reached(&[], &[]).is_empty());
        assert_eq!(reached(&[(1, 1, true)], &[]), [107]);
        // Three points of battles 1 and 2 are enough only with the account's bonus.
        assert_eq!(reached(&[(1, 1, false), (2, 2, false)], &[]), [107]);
        assert_eq!(reached(&[(1, 1, false), (2, 2, false)], &[108]), [107, 108]);
        assert_eq!(
            reached(&[(1, 3, false), (2, 2, true), (3, 1, false)], &[]),
            [101, 102, 107, 108, 109]
        );
        // The progress counts battles, or points for a score reward, and both goals stay.
        let rows = progress(&[(1, 1, false), (2, 2, false)], &[108]);
        let counts: Vec<_> = rows.iter().map(|p| (p.title, p.reached, p.goal)).collect();
        assert_eq!(
            counts,
            [
                (101, 2, 3),
                (102, 0, 1),
                (107, 1, 1),
                (108, 3, 5),
                (109, 0, 1)
            ]
        );
        assert_eq!((rows[3].account_goal, rows[3].on_account), (Some(3), true));
        // Without a goal of the account the full one is needed.
        assert!(!progress(&[(1, 1, true)], &[101])[0].is_reached());
    }

    #[test]
    fn the_score_is_300_less_the_seconds_with_two_decimals() {
        assert_eq!(score(0), 30_000);
        assert_eq!(score(9_512), 20_488);
        assert_eq!((score(30_000), score(i32::MAX)), (0, 0));
        assert_eq!((points(20_488), points(99)), (204, 0));
    }

    #[test]
    fn a_page_is_always_inside_the_ranking() {
        let page = |number, ranked, first, last| Page {
            number,
            ranked,
            first,
            last,
        };
        assert_eq!(Page::new(16, 1, 7), page(1, 16, 1, 7));
        assert_eq!(Page::new(16, 3, 7), page(3, 16, 15, 16));
        // Past both ends, a size out of range, more than the ranking shows, and nobody ranked.
        assert_eq!(Page::new(16, i32::MAX, 7), page(3, 16, 15, 16));
        assert_eq!(Page::new(16, i32::MIN, 7), page(1, 16, 1, 7));
        assert_eq!(Page::new(16, 1, i32::MAX), page(1, 16, 1, 16));
        assert_eq!(Page::new(3, 2, i32::MIN), page(2, 3, 2, 2));
        assert_eq!(Page::new(500, 9, 7), page(5, 30, 29, 30));
        assert_eq!(Page::new(0, 4, 7), page(1, 0, 1, 0));
        assert_eq!(Page::with(16, 8, 7), page(2, 16, 8, 14));
        assert_eq!(Page::with(16, 7, 0), page(7, 16, 7, 7));
    }

    #[test]
    fn the_provisional_factor_is_sane_and_written_without_exponent() {
        let boss = phase(1, 1, &[]).boss;
        let f = Factor::initial(&boss);
        assert_eq!((f.a, f.c), (39.0, 7143.0));
        // Close to the normal hit of the same boss: 3.5 + level + attack over the defence.
        assert!((29.0..31.0).contains(&f.b), "{}", f.b);
        assert!(f.valid());
        for hp in [1, i32::MAX] {
            let f = Factor::initial(&Boss { hp, ..boss });
            assert!(f.valid() && (1.0..=100.0).contains(&f.a));
        }
        let line = |a, b, c| Factor { a, b, c }.command();
        assert_eq!(line(39.0, 29.8, 7143.0), "equal_quest_factor 39 29.8 7143");
        assert_eq!(
            line(1.23456, 0.001, 1_000_000.0),
            "equal_quest_factor 1.235 0.001 1000000"
        );
        for (a, b, c) in [
            (0.5, 1.0, 0.0),
            (1.0, 0.0, 0.0),
            (1.0, 1.0, -1.0),
            (f64::NAN, 1.0, 0.0),
            (1.0, f64::INFINITY, 0.0),
            (1.0, 1.0, f64::NAN),
        ] {
            assert!(!Factor { a, b, c }.valid());
        }
    }

    #[test]
    fn the_nearest_edit_wins() {
        let p = phase(1, 1, &[]);
        let mut edits = BTreeMap::new();
        let fiona = Some(("Fiona", 2));
        assert_eq!(factor(&edits, &p, fiona), Factor::initial(&p.boss));
        edits.insert(factor_key(&p.quest, None), [2.0, 3.0, 4.0]);
        assert_eq!(factor(&edits, &p, fiona).a, 2.0);
        edits.insert(factor_key(&p.quest, fiona), [5.0, 6.0, 7.0]);
        assert_eq!(factor(&edits, &p, fiona).a, 5.0);
        assert_eq!(factor(&edits, &p, Some(("Fiona", 1))).a, 2.0);
        assert_eq!(factor(&edits, &p, None).a, 2.0);
        assert!(edits.keys().all(|k| is_factor_key(k)));
        for bad in [
            "q",
            "q#*#1",
            "q#Fiona#0",
            "q#Fiona#3",
            "q#Nobody#1",
            "#*#0",
            "q#*#0#1",
        ] {
            assert!(!is_factor_key(bad), "{bad}");
        }
    }
}
