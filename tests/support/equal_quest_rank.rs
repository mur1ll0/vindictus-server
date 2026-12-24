//! Ein Lacher rankings: who is ranked and in which order, the day's snapshot, the change since
//! it, the last connection that keeps a character ranked, and requests out of range.
use super::*;
use vindictus_server::{
    domain::{
        equal_quest::{PanelLevel, day_end},
        map_partition::OutgoingPacket,
    },
    infrastructure::{
        characters::record_connection,
        equal_quest::{EqualQuests, PanelMessages},
        equal_quest_rank::{answer, history},
    },
    protocol::equal_quest_rank::{self as wire, Group, Own, Refusal, Request, Row},
};

const DAY: i32 = 20_800;
const FIONA: i32 = 1;

/// 7:00 UTC of `DAY`.
fn start() -> i64 {
    day_end(i64::from(DAY) - 1)
}
fn ranked_assets() -> Assets {
    let phase = |id: i32| json!({"id":id,"quest":format!("q{id}_equal"),"normal_quest":format!("q{id}"),"probability":1,"boss":{"hp":1,"attack":1,"defence":0,"level":1},"title_checks":[]});
    let profile = json!({
        "format_version":1, "ticket":"ticket", "phases":[phase(28),phase(29)], "stamps":[], "titles":[],
        "weapons":[
            {"class":"Fiona","weapon":1,"equip_class":"LONGSWORD"},
            {"class":"Fiona","weapon":2,"equip_class":"HAMMER"},
            {"class":"Evy","weapon":1,"equip_class":"STAFF"}
        ]
    });
    let system = EqualQuests::read(profile.to_string().as_bytes()).unwrap();
    assets(0).with_equal_quest(system.with_panel_messages(PanelMessages::Announced))
}
/// The characters 1 to `last`, named N1, N2…, all connected at the start of the day.
async fn characters(p: &sqlx::PgPool, last: i64) {
    minimum_character::setup(p).await;
    minimum_character::initialize(p).await.unwrap();
    sqlx::query("INSERT INTO game_characters(id) SELECT generate_series(2,$1::BIGINT)")
        .bind(last)
        .execute(p)
        .await
        .unwrap();
    sqlx::query("INSERT INTO game_character_info SELECT (jsonb_populate_record(NULL::game_character_info,to_jsonb(c)||jsonb_build_object('id',n,'character_sn',n+100))).* FROM game_character_info c,generate_series(2,$1::BIGINT) n WHERE c.id=1")
        .bind(last)
        .execute(p)
        .await
        .unwrap();
    for id in 1..=last {
        sqlx::query("UPDATE game_character_info SET name_utf16=$2 WHERE id=$1")
            .bind(id)
            .bind(utf16(&format!("N{id}")))
            .execute(p)
            .await
            .unwrap();
        connected(p, id, start()).await;
    }
}
async fn connected(p: &sqlx::PgPool, cid: i64, unix: i64) {
    sqlx::query("INSERT INTO game_last_connect_info(id,last_connect_date_units300) VALUES($1,$2) ON CONFLICT(id) DO UPDATE SET last_connect_date_units300=excluded.last_connect_date_units300")
        .bind(cid)
        .bind((unix + 2_208_988_800) * 300)
        .execute(p)
        .await
        .unwrap();
}
/// A finished run: character, battle, weapon, medal, hundredths of a second, and seconds after
/// the start of the day.
async fn run(
    p: &sqlx::PgPool,
    cid: i64,
    equal_id: i32,
    weapon: i16,
    medal: i16,
    centis: i32,
    at: i64,
) {
    sqlx::query("INSERT INTO equal_quest_runs(cid,day,equal_id,ticket,finished_at,medal,class,weapon,clear_centis,score) VALUES($1,$2,$3,false,to_timestamp($4::BIGINT),$5,$6,$7,$8,30000-$8)")
        .bind(cid)
        .bind(DAY)
        .bind(equal_id)
        .bind(start() + at)
        .bind(medal)
        .bind(FIONA as i16)
        .bind(weapon)
        .bind(centis)
        .execute(p)
        .await
        .unwrap();
}
fn group(weapon: &str) -> Group {
    Group {
        class: FIONA,
        weapon: Some(weapon.to_owned()),
    }
}
/// Position, previous position, character, points and time.
fn row(weapon: &str, (position, previous, cid, score, time): (i32, i32, i64, i32, i32)) -> Row {
    Row {
        unknown: 0,
        class: FIONA,
        weapon: Some(weapon.to_owned()),
        position,
        previous,
        score,
        name: Some(format!("N{cid}")),
        time,
    }
}
fn own(weapon: &str, position: i32, score: i32, time: i32) -> Own {
    Own {
        unknown: 0,
        weapon: Some(weapon.to_owned()),
        position,
        score,
        time,
    }
}
fn swords(rows: &[(i32, i32, i64, i32, i32)]) -> Vec<Row> {
    rows.iter().map(|r| row("LONGSWORD", *r)).collect()
}
fn body(packet: Option<OutgoingPacket>) -> Vec<u8> {
    let packet = packet.unwrap();
    assert_eq!(packet.category, 0);
    packet.body
}
fn only(packets: Vec<OutgoingPacket>) -> Vec<u8> {
    assert_eq!(packets.len(), 1);
    body(packets.into_iter().next())
}
async fn snapshot_days(p: &sqlx::PgPool) -> Vec<i32> {
    sqlx::query_scalar("SELECT day FROM equal_quest_rank_days ORDER BY day")
        .fetch_all(p)
        .await
        .unwrap()
}

#[tokio::test]
#[ignore = "requires disposable PostgreSQL"]
async fn rankings_order_the_gold_runs_and_compare_them_with_the_start_of_the_day() {
    let (a, p, s) = isolated_game_pool().await;
    characters(&p, 5).await;
    let assets = ranked_assets();
    let ask = |request: Request, now: i64| answer(&p, &assets, 1, request, now);
    let phase = |rows: i32| Request::Phase {
        equal_id: 28,
        group: group("LONGSWORD"),
        rows,
    };

    // Equal times: the first to win is ahead. A character's worse run does not count.
    run(&p, 1, 28, 1, 3, 9_000, -7_200).await;
    run(&p, 1, 28, 1, 3, 9_500, -7_400).await;
    run(&p, 2, 28, 1, 3, 9_000, -7_300).await;
    run(&p, 1, 29, 1, 3, 5_000, -100).await;
    // A faster silver, another weapon, and who has been away for more than 30 days.
    run(&p, 3, 28, 1, 2, 8_000, -90).await;
    run(&p, 3, 28, 2, 3, 100, -50).await;
    run(&p, 4, 28, 1, 3, 7_000, -90).await;
    connected(&p, 4, start() - 31 * 86_400).await;
    // Gold runs from before the columns, or whose weapon is unknown.
    for columns in [
        "NULL,NULL,NULL,NULL",
        "1,NULL,100,29900",
        "NULL,NULL,100,29900",
    ] {
        sqlx::query(&format!("INSERT INTO equal_quest_runs(cid,day,equal_id,ticket,finished_at,medal,class,weapon,clear_centis,score) VALUES(5,1,28,false,to_timestamp(1),3,{columns})"))
            .execute(&p)
            .await
            .unwrap();
    }
    // After 7:00, and before anyone asks: in the current ranking, not in the day's.
    run(&p, 3, 28, 1, 3, 8_500, 60).await;

    let now = start() + 3_600;
    let expected = swords(&[
        (1, 0, 3, 215, 8_500),
        (2, 1, 2, 210, 9_000),
        (3, 2, 1, 210, 9_000),
    ]);
    let mine = own("LONGSWORD", 3, 210, 9_000);
    let sent = |rows: Vec<Row>, own: Own| {
        wire::phase(28, &group("LONGSWORD"), rows, own, DEFAULT_MAX_BODY).unwrap()
    };
    assert_eq!(
        body(ask(phase(15), now).await),
        sent(expected.clone(), mine.clone())
    );
    // The own row comes even when the list does not reach it.
    assert_eq!(
        body(ask(phase(1), now).await),
        sent(expected[..1].to_vec(), mine)
    );
    // One position lost in 28, none in 29.
    assert_eq!(
        body(ask(Request::Moved(group("LONGSWORD")), now).await),
        wire::moved(
            &group("LONGSWORD"),
            vec![(28, -1), (29, 0)],
            DEFAULT_MAX_BODY
        )
        .unwrap()
    );
    // The total is the sum of the best runs.
    let total = Request::Current {
        group: group("LONGSWORD"),
        page: 1,
        rows: 7,
    };
    let rows = swords(&[
        (1, 1, 1, 460, 14_000),
        (2, 0, 3, 215, 8_500),
        (3, 2, 2, 210, 9_000),
    ]);
    assert_eq!(
        body(ask(total, now).await),
        wire::current(1, 3, rows, DEFAULT_MAX_BODY).unwrap()
    );

    // The history is the start of the day, in every group.
    let hammer = |previous| row("HAMMER", (1, previous, 3, 299, 100));
    let mut rows = swords(&[(1, 0, 1, 460, 14_000), (2, 0, 2, 210, 9_000)]);
    rows.push(hammer(0));
    let mine = || vec![own("LONGSWORD", 1, 460, 14_000), Own::none("HAMMER")];
    assert_eq!(
        only(
            history(&p, &assets, 1, PanelLevel::Ranks, now)
                .await
                .unwrap()
        ),
        wire::history(rows, mine(), DEFAULT_MAX_BODY).unwrap()
    );
    // The last second of the day is still the same day; the next one compares with it.
    history(&p, &assets, 1, PanelLevel::Ranks, start() + 86_399)
        .await
        .unwrap();
    assert_eq!(snapshot_days(&p).await, [DAY]);
    let mut rows = swords(&[
        (1, 1, 1, 460, 14_000),
        (2, 0, 3, 215, 8_500),
        (3, 2, 2, 210, 9_000),
    ]);
    rows.push(hammer(1));
    let next = start() + 86_400;
    assert_eq!(
        only(
            history(&p, &assets, 1, PanelLevel::Ranks, next)
                .await
                .unwrap()
        ),
        wire::history(rows, mine(), DEFAULT_MAX_BODY).unwrap()
    );
    // Days without anyone: the one before is the last that was taken. Two first needs at once
    // take it once.
    let later = start() + 5 * 86_400;
    let (one, two) = tokio::join!(
        history(&p, &assets, 1, PanelLevel::Ranks, later),
        history(&p, &assets, 2, PanelLevel::Ranks, later)
    );
    assert!(one.is_ok() && two.is_ok());
    assert_eq!(snapshot_days(&p).await, [DAY + 1, DAY + 5]);

    // Exactly 30 days still count; a deleted character does not.
    let first = |request| async {
        let sent = body(ask(request, now).await);
        ["N2", "N3", "N4"].map(|name| sent.windows(2).any(|w| w == name.as_bytes()))
    };
    connected(&p, 4, now - 30 * 86_400).await;
    sqlx::query("UPDATE game_character_info SET status=1 WHERE id=2")
        .execute(&p)
        .await
        .unwrap();
    assert_eq!(first(phase(15)).await, [false, true, true]);
    connected(&p, 4, now - 30 * 86_400 - 1).await;
    assert_eq!(first(phase(15)).await, [false, true, false]);
    cleanup_game_pool(a, p, s).await;
}

#[tokio::test]
#[ignore = "requires disposable PostgreSQL"]
async fn ranking_requests_are_bounded_and_the_history_needs_its_level() {
    let (a, p, s) = isolated_game_pool().await;
    characters(&p, 41).await;
    let assets = ranked_assets();
    let now = start() + 60;
    // N1 is the last of 40; N41 never played.
    for cid in 1..=40_i32 {
        let centis = if cid == 1 { 9_000 } else { cid * 100 };
        run(&p, i64::from(cid), 28, 1, 3, centis, -60).await;
    }
    for level in [PanelLevel::None, PanelLevel::Lists, PanelLevel::Titles] {
        assert!(
            history(&p, &assets, 1, level, now)
                .await
                .unwrap()
                .is_empty()
        );
    }
    assert_eq!(snapshot_days(&p).await, [0_i32; 0]);

    let place = |position: i32| {
        let cid = position + 1;
        (position, position, i64::from(cid), 300 - cid, cid * 100)
    };
    let places = |range: std::ops::RangeInclusive<i32>| {
        let rows: Vec<_> = range.map(place).collect();
        swords(&rows)
    };
    let ask = |request: Request| answer(&p, &assets, 1, request, now);
    let mine = || own("LONGSWORD", 40, 210, 9_000);
    let phase = |equal_id, group, rows| Request::Phase {
        equal_id,
        group,
        rows,
    };
    for (rows, shown) in [(i32::MAX, 15), (i32::MIN, 1)] {
        let sent = wire::phase(
            28,
            &group("LONGSWORD"),
            places(1..=shown),
            mine(),
            DEFAULT_MAX_BODY,
        );
        assert_eq!(
            body(ask(phase(28, group("LONGSWORD"), rows)).await),
            sent.unwrap()
        );
    }
    // Nobody ranked: an empty list, and the own row present all the same.
    assert_eq!(
        body(ask(phase(29, group("LONGSWORD"), 15)).await),
        wire::phase(
            29,
            &group("LONGSWORD"),
            Vec::new(),
            Own::none("LONGSWORD"),
            DEFAULT_MAX_BODY
        )
        .unwrap()
    );
    let named = |class, weapon: Option<&str>| Group {
        class,
        weapon: weapon.map(str::to_owned),
    };
    let strangers = || {
        [
            named(-1, Some("LONGSWORD")),
            named(257, Some("LONGSWORD")),
            named(2, Some("LONGSWORD")),
            named(FIONA, Some("longsword' OR 1=1")),
            named(FIONA, None),
        ]
    };
    let refused = |why| wire::error(why, DEFAULT_MAX_BODY).unwrap();
    for equal_id in [0, 27, i32::MIN] {
        let request = phase(equal_id, group("LONGSWORD"), 15);
        assert_eq!(body(ask(request).await), refused(Refusal::QueryFailed));
    }
    let current = |group, page, rows| Request::Current { group, page, rows };
    let by_name = |group, name: &str| Request::ByName {
        group,
        name: Some(name.to_owned()),
        rows: 7,
    };
    for group in strangers() {
        assert!(ask(Request::Moved(group.clone())).await.is_none());
        for request in [
            phase(28, group.clone(), 15),
            current(group.clone(), 1, 7),
            by_name(group, "N2"),
        ] {
            assert_eq!(body(ask(request).await), refused(Refusal::QueryFailed));
        }
    }

    // Thirty of the forty, in five pages.
    for (page, number, shown) in [(1, 1, 1..=7), (5, 5, 29..=30), (i32::MAX, 5, 29..=30)] {
        assert_eq!(
            body(ask(current(group("LONGSWORD"), page, 7)).await),
            wire::current(number, 30, places(shown), DEFAULT_MAX_BODY).unwrap()
        );
    }
    assert_eq!(
        body(ask(current(group("HAMMER"), 3, 7)).await),
        wire::current(1, 0, Vec::new(), DEFAULT_MAX_BODY).unwrap()
    );
    // By name: the page of the character, whatever the case; past the thirty, and nobody.
    assert_eq!(
        body(ask(by_name(group("LONGSWORD"), "n10")).await),
        wire::current(2, 30, places(8..=14), DEFAULT_MAX_BODY).unwrap()
    );
    for (name, why) in [
        ("N1", Refusal::NotExistsRank),
        ("N41", Refusal::NotExistsRank),
        ("N99", Refusal::NotExistsName),
        ("", Refusal::NotExistsName),
        (&"N".repeat(65), Refusal::NotExistsName),
    ] {
        let request = by_name(group("LONGSWORD"), name);
        assert_eq!(body(ask(request).await), refused(why), "{name}");
    }

    // Nobody was ranked two days before: the history goes out all the same.
    let empty = start() - 2 * 86_400;
    assert_eq!(
        only(
            history(&p, &assets, 1, PanelLevel::Ranks, empty)
                .await
                .unwrap()
        ),
        wire::history(
            Vec::new(),
            vec![Own::none("LONGSWORD"), Own::none("HAMMER")],
            DEFAULT_MAX_BODY
        )
        .unwrap()
    );
    // Ten in the history, and the own result after them.
    let rows = (1..=10).map(|n| {
        let (position, _, cid, score, time) = place(n);
        row("LONGSWORD", (position, 0, cid, score, time))
    });
    assert_eq!(
        only(
            history(&p, &assets, 1, PanelLevel::Ranks, now)
                .await
                .unwrap()
        ),
        wire::history(
            rows.collect(),
            vec![mine(), Own::none("HAMMER")],
            DEFAULT_MAX_BODY
        )
        .unwrap()
    );
    cleanup_game_pool(a, p, s).await;
}

/// DailyItemController.OnLogIn → UpdateLastConnectInfo(utcNow): only the connection date, or a
/// new row with the others at 2000-01-01.
#[tokio::test]
#[ignore = "requires disposable PostgreSQL"]
async fn a_login_records_only_the_last_connection() {
    let (a, p, s) = isolated_game_pool().await;
    characters(&p, 2).await;
    let read = |cid: i64| {
        sqlx::query_as::<_, (bool, Option<i64>, Option<i64>)>(
            "SELECT abs(last_connect_date_units300-(extract(epoch FROM now())+2208988800)*300)<300*60,last_logout_units300,last_cafe_bonus_units300 FROM game_last_connect_info WHERE id=$1",
        )
        .bind(cid)
        .fetch_one(&p)
    };
    sqlx::query("UPDATE game_last_connect_info SET last_connect_date_units300=0,last_logout_units300=7,last_cafe_bonus_units300=NULL WHERE id=1")
        .execute(&p)
        .await
        .unwrap();
    sqlx::query("DELETE FROM game_last_connect_info WHERE id=2")
        .execute(&p)
        .await
        .unwrap();
    for cid in [1, 2] {
        record_connection(&p, cid).await.unwrap();
    }
    assert_eq!(read(1).await.unwrap(), (true, Some(7), None));
    let created = Some(946_702_080_000);
    assert_eq!(read(2).await.unwrap(), (true, created, created));
    cleanup_game_pool(a, p, s).await;
}
