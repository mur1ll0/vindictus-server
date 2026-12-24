//! Ein Lacher: refusals, the start and end of a run, medals, stamps, passes and the day change.
use super::*;
use vindictus_server::{
    domain::{character_stats::Arithmetic, equal_quest::day, map_partition::OutgoingPacket},
    infrastructure::{
        character_lobby::{QueryConfig, UserKey},
        equal_quest::{self, Begin, EqualQuests},
        minimum_growth,
        minimum_mission::{self, Accept, Mission, OsMissionRandom, RelayTicket},
        minimum_mission_finish, minimum_quest, minimum_selection,
    },
    protocol::{
        equal_quest as wire,
        mission::{AcceptQuest, CombatRecord, GameInfo, ShipOption},
    },
};

const EQUAL: &str = "quest_gnoll_watchman";
const NORMAL: &str = "quest_gnoll_shadowfang";
const STAMP: &str = "synthetic_cash";
const TICKET: &str = "synthetic_gold";

fn config() -> QueryConfig {
    QueryConfig {
        max_free: 5,
        care_clock: None,
    }
}
fn system() -> EqualQuests {
    let stamp = |kind: i32, count: i32| json!({"reward_type":kind,"item":STAMP,"count":count});
    let title = |id: i32, title: i32, goal: i32| json!({"id":id,"title":title,"no_potion":false,"matched":true,"goal":goal,"account_goal":(goal > 1).then_some(1),"grade":3,"score":false});
    let profile = json!({
        "format_version":1, "ticket":TICKET,
        "phases":[{"id":28,"quest":EQUAL,"normal_quest":NORMAL,"probability":1,"boss":{"hp":423000,"attack":16400,"defence":4000,"level":90},"title_checks":[7]}],
        "stamps":[stamp(0,1),stamp(1,1),stamp(2,2),stamp(3,3)],
        // The second one counts a battle whose TitleCheckID has 8: never reached. The content does
        // not have the third.
        "titles":[title(7,410017,1),title(8,410018,2),title(7,999_999,1)],
        "weapons":[{"class":"Fiona","weapon":1,"equip_class":"no_such_class"},{"class":"Fiona","weapon":2,"equip_class":"sword"}]
    });
    EqualQuests::read(serde_json::to_vec(&profile).unwrap().as_slice()).unwrap()
}
async fn refusal(
    p: &sqlx::PgPool,
    owner: &UserKey<'_>,
    assets: &Assets,
    practice: bool,
) -> Option<&'static str> {
    minimum_quest::digest_constraint(p, owner, assets, 1, EQUAL, 2, practice, None)
        .await
        .unwrap()
}
async fn held(p: &sqlx::PgPool, class: &str) -> i64 {
    sqlx::query_scalar(
        "SELECT COALESCE(sum(count),0)::BIGINT FROM game_items WHERE owner_id=1 AND item_class_utf16=$1",
    )
    .bind(utf16(class))
    .fetch_one(p)
    .await
    .unwrap()
}
async fn count(p: &sqlx::PgPool, sql: &str) -> i64 {
    // Test-only constant queries.
    sqlx::query_scalar(sql).fetch_one(p).await.unwrap()
}
async fn play_count(p: &sqlx::PgPool) -> i32 {
    sqlx::query_scalar("SELECT play_count FROM game_quests WHERE owner_id=1 AND quest_utf16=$1")
        .bind(utf16(EQUAL))
        .fetch_one(p)
        .await
        .unwrap()
}
async fn launch(p: &sqlx::PgPool, owner: &UserKey<'_>, assets: &Assets) -> Box<Mission> {
    let accept = AcceptQuest {
        quest_id: Some(EQUAL.to_owned()),
        title: Some(String::new()),
        swear_id: -1,
        option: Some(ShipOption {
            max_member_count: 4,
            swear_member_limit: -1,
            until_force_start: -1,
            min_level: 1,
            max_level: 90,
            is_party_only: 0,
            over18_only: 0,
            difficulty: 2,
            is_season2: false,
            selected_boss_quest_ids: None,
            is_practice_mode: false,
            user_ds_mode: false,
        }),
    };
    let Accept::Started { mut mission, .. } = minimum_mission::accept_quest(
        p,
        owner,
        assets,
        1,
        &accept,
        master_party(p, owner, assets, 1, config()).await,
        |_| RelayTicket {
            address: "127.0.0.1:27016".parse().unwrap(),
            group: 7,
            sn: 3,
            key: 99,
        },
        config(),
        quest_clock(),
    )
    .await
    .unwrap() else {
        panic!("accepted expected")
    };
    minimum_mission::register_server(
        &mut mission,
        Some(GameInfo {
            name: Some("host".to_owned()),
            map: Some("01j".to_owned()),
            game_dir: None,
            description: None,
            host_id: 1,
            ds_ip: None,
            ds_port: 0,
        }),
    )
    .unwrap();
    mission
}
fn commands(packets: &[OutgoingPacket]) -> Vec<String> {
    packets
        .iter()
        .map(|p| {
            assert_eq!(p.category, wire::CLIENT_CMD);
            // Object present, then the string with its one-byte length.
            assert_eq!((p.body[0], usize::from(p.body[1])), (1, p.body.len() - 1));
            String::from_utf8(p.body[2..].to_vec()).unwrap()
        })
        .collect()
}
fn record(death: i32, hit_take: i32) -> CombatRecord {
    CombatRecord {
        player_number: 0,
        combo_max: 0,
        hit_max: 0,
        style_max: 0,
        death,
        kill: 0,
        battle_achieve: 0,
        hit_take,
        style_count: 0,
        rank_style: 0,
        rank_battle: 0,
        rank_total: 0,
    }
}
/// The Ein Lacher lines of the chat window, each with its parameters.
fn notices(packets: &[OutgoingPacket]) -> Vec<String> {
    use vindictus_server::protocol::frontend_control::{Kind, Message, decode};
    let lines = packets
        .iter()
        .filter(|p| p.category == Kind::System.category())
        .filter_map(|p| {
            let message = decode(Kind::System, &p.body, DEFAULT_MAX_BODY).unwrap();
            let Some(Message::System {
                text: Some(text), ..
            }) = message
            else {
                panic!("system message")
            };
            let key = text.format?.strip_prefix("GameUI_Heroes_EqualQuest_")?;
            let mut line = vec![key.to_owned()];
            line.extend(text.parameters?.into_iter().flatten().map(str::to_owned));
            Some(line.join(" "))
        });
    lines.collect()
}
fn is_list(p: &OutgoingPacket, id: uuid::Uuid) -> bool {
    p.category == wire::UNREGISTERED && p.body.starts_with(id.as_bytes())
}

#[tokio::test]
#[ignore = "requires disposable PostgreSQL"]
async fn equal_quest_is_absent_without_its_profile() {
    let (a, p, s) = isolated_game_pool().await;
    minimum_character::setup(&p).await;
    minimum_character::initialize(&p).await.unwrap();
    let assets = skill_assets(&p, 0)
        .await
        .with_npc_scripts(npc_profile_from(npc_export_p3(None)))
        .unwrap();
    let owner = super::super::initial_inventory::key();
    minimum_selection::select(&p, &owner, &assets, 0, config(), Arithmetic::FrameworkX64)
        .await
        .unwrap();
    let ids = vec![940_000_000_000_000_001, 940_000_000_000_000_002];
    minimum_quest::login(&p, &owner, &assets, 1, ids, quest_clock())
        .await
        .unwrap();
    // The same battle and character the other test refuses.
    assert_eq!(refusal(&p, &owner, &assets, false).await, None);
    let mut mission = launch(&p, &owner, &assets).await;
    assert!(
        equal_quest::mode_packets(&assets, &mission)
            .unwrap()
            .is_empty()
    );
    let Begin::Ready(packets) = equal_quest::begin(&p, &owner, &assets, 1, &mut mission, false)
        .await
        .unwrap()
    else {
        panic!("ready expected")
    };
    assert!(packets.is_empty() && mission.equal.is_none());
    assert!(!mission.completion.play_count_updated);
    let growth = growth();
    let (packets, left) = equal_quest::enter(&p, &owner, &assets, 1, growth, false)
        .await
        .unwrap();
    assert!(packets.is_empty() && left.is_none());
    for table in ["equal_quest_days", "equal_quest_runs", "equal_quest_medals"] {
        assert_eq!(count(&p, &format!("SELECT count(*) FROM {table}")).await, 0);
    }
    cleanup_game_pool(a, p, s).await;
}
fn growth() -> minimum_growth::GrowthContext {
    minimum_growth::GrowthContext {
        clock: quest_clock(),
        arithmetic: Arithmetic::FrameworkX64,
        config: config(),
        journal: 0,
    }
}

#[tokio::test]
#[ignore = "requires disposable PostgreSQL"]
async fn equal_quest_plays_give_medals_stamps_and_titles_once() {
    let (a, p, s) = isolated_game_pool().await;
    minimum_character::setup(&p).await;
    minimum_character::initialize(&p).await.unwrap();
    let edits = [(format!("{EQUAL}#*#0"), [40.0, 30.5, 7000.0])]
        .into_iter()
        .collect();
    let base = || async {
        let npc = npc_profile_from(npc_export_p3(None));
        skill_assets(&p, 0).await.with_npc_scripts(npc).unwrap()
    };
    let assets = base().await.with_equal_quest(
        system()
            .with_edits(&edits)
            .with_panel_messages(equal_quest::PanelMessages::TypedLogin)
            .with_title_messages(true),
    );
    // Clients that handle the lists but not the title progress.
    let lists = base()
        .await
        .with_equal_quest(system().with_panel_messages(equal_quest::PanelMessages::TypedLogin));
    // A server whose clients do not have the panel's handlers.
    let quiet = base().await.with_equal_quest(system());
    let owner = super::super::initial_inventory::key();
    minimum_selection::select(&p, &owner, &assets, 0, config(), Arithmetic::FrameworkX64)
        .await
        .unwrap();
    let ids = vec![940_000_000_000_000_001, 940_000_000_000_000_002];
    minimum_quest::login(&p, &owner, &assets, 1, ids, quest_clock())
        .await
        .unwrap();
    sqlx::query("DELETE FROM game_items WHERE item_class_utf16=ANY($1)")
        .bind(vec![utf16(STAMP), utf16(TICKET)])
        .execute(&p)
        .await
        .unwrap();

    // The normal battle comes first; practice never starts the mode.
    assert_eq!(
        refusal(&p, &owner, &assets, false).await,
        Some("EqualQuestNotCleard")
    );
    sqlx::query("UPDATE game_quests SET clear_count=1 WHERE owner_id=1 AND quest_utf16=$1")
        .bind(utf16(NORMAL))
        .execute(&p)
        .await
        .unwrap();
    assert_eq!(refusal(&p, &owner, &assets, false).await, None);
    assert_eq!(
        refusal(&p, &owner, &assets, true).await,
        Some("InvalidQuest")
    );
    // The entry draws the day's list once and sends every list.
    let (packets, left) = equal_quest::enter(&p, &owner, &assets, 1, growth(), false)
        .await
        .unwrap();
    let progress = |first: i32, bonus: bool| {
        let row = |title, progress, goal, account_goal, on_account| wire::Title {
            title,
            progress,
            goal,
            account_goal,
            on_account,
        };
        let rows = [
            row(410_017, first, 1, 0, false),
            row(410_018, 0, 2, 1, bonus),
        ];
        wire::titles(&rows, DEFAULT_MAX_BODY).unwrap()
    };
    assert_eq!(packets.len(), 3);
    assert!(is_list(&packets[0], wire::DAILY) && is_list(&packets[1], wire::MEDALS));
    assert_eq!(packets[2].body, progress(0, false));
    let (packets, _) = equal_quest::enter(&p, &owner, &lists, 1, growth(), false)
        .await
        .unwrap();
    assert_eq!(packets.len(), 2);
    assert!(packets.iter().all(|p| !is_list(p, wire::TITLES)));
    assert!((1..=86_400).contains(&left.unwrap().as_secs()));
    // A launcher player still has the published client: none of the unknown messages.
    let (none, _) = equal_quest::enter(&p, &owner, &assets, 1, growth(), true)
        .await
        .unwrap();
    assert!(none.is_empty());
    let days: Vec<(i32, Vec<i32>)> = sqlx::query_as("SELECT day,battles FROM equal_quest_days")
        .fetch_all(&p)
        .await
        .unwrap();
    let now = std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .unwrap()
        .as_secs();
    assert_eq!(days, [(day(now as i64) as i32, vec![28])]);

    // The host hears the numbers before the mode, and the mode off in another battle.
    let mut mission = launch(&p, &owner, &assets).await;
    assert_eq!(
        commands(&equal_quest::mode_packets(&assets, &mission).unwrap()),
        ["equal_quest_factor 40 30.5 7000", "equal_quest_mod 1"]
    );
    mission.quest = NORMAL.to_owned();
    assert_eq!(
        commands(&equal_quest::mode_packets(&assets, &mission).unwrap()),
        ["equal_quest_mod 0"]
    );
    mission.quest = EQUAL.to_owned();
    assert!(minimum_mission::can_start(&mission));
    mission.equipped.clear();
    macro_rules! begin {
        () => {
            equal_quest::begin(&p, &owner, &assets, 1, &mut mission, false)
                .await
                .unwrap()
        };
    }
    // Two StartGame of one ship count one play.
    for _ in 0..2 {
        assert!(matches!(begin!(), Begin::Ready(packets) if packets.is_empty()));
    }
    assert_eq!(play_count(&p).await, 1);

    // The whole battle: gold, with the stamps of the battle (1) and of the three medals (6).
    let contents = assets.mission().unwrap();
    minimum_mission::start_game(&mut mission, contents, &mut OsMissionRandom).unwrap();
    assert!(minimum_mission::move_sector(&mut mission, contents, "", 1).unwrap());
    mission
        .events
        .push((1, "kill npc_gnoll watchman attack".to_owned()));
    let ctx = minimum_mission_finish::FinishContext {
        contents,
        policy: assets.npc_policy().unwrap(),
        clock: quest_clock(),
    };
    let rc = minimum_mission_finish::RewardContext {
        pool: &p,
        owner: &owner,
        assets: &assets,
        growth: growth(),
    };
    let mut ids = 960_000_000_000_000_001_i64..960_000_000_000_001_000;
    let start = std::time::Instant::now();
    let (begun, _) = mission.completion.start.as_mut().unwrap();
    *begun = start - std::time::Duration::from_millis(95_127);
    minimum_mission_finish::drain(&mut mission, ctx, start).unwrap();
    mission.combat_record = Some(record(0, 3));
    let end = start + std::time::Duration::from_secs(31);
    let packets = minimum_mission_finish::run_jobs(&mut mission, ctx, &rc, &mut ids, end)
        .await
        .unwrap();
    assert_eq!(
        packets.iter().filter(|p| is_list(p, wire::MEDALS)).count(),
        1
    );
    let titles: Vec<_> = packets
        .iter()
        .filter(|p| is_list(p, wire::TITLES))
        .map(|p| p.body.clone())
        .collect();
    assert_eq!(titles, [progress(1, false)]);
    assert_eq!(held(&p, STAMP).await, 7);
    // The client writes the lines of the stamps from their own message.
    assert_eq!(notices(&packets), ["Medal_3 3"]);
    let rewards: Vec<_> = packets
        .iter()
        .filter(|p| is_list(p, wire::REWARD))
        .map(|p| p.body.clone())
        .collect();
    let sent = |kind, count| wire::reward(kind, STAMP, count, DEFAULT_MAX_BODY).unwrap();
    assert_eq!(rewards, [sent(0, 1), sent(1, 1), sent(2, 2), sent(3, 3)]);
    let medals = || async {
        sqlx::query_as::<_, (i32, i16, bool, i16)>(
            "SELECT equal_id,medal,no_potion,rewarded FROM equal_quest_medals WHERE cid=1",
        )
        .fetch_all(&p)
        .await
        .unwrap()
    };
    assert_eq!(medals().await, [(28, 3, true, 3)]);
    let titles: Vec<i32> = sqlx::query_scalar(
        "SELECT title_id FROM game_titles WHERE cid=1 AND acquired AND title_id=ANY('{410017,410018}')",
    )
    .fetch_all(&p)
    .await
    .unwrap();
    assert_eq!(titles, [410017]);
    // The time stops at the goal, not at the reward 31 s later, and gives the score.
    let ranked = || async {
        sqlx::query_as::<_, (Option<i16>, Option<i16>, Option<i32>, Option<i32>)>(
            "SELECT class,weapon,clear_centis,score FROM equal_quest_runs ORDER BY id DESC LIMIT 1",
        )
        .fetch_one(&p)
        .await
        .unwrap()
    };
    let class = i16::from(mission.base_character);
    assert_eq!(
        ranked().await,
        (Some(class), None, Some(9_512), Some(20_488))
    );
    // The boss kill did not count the play again.
    assert_eq!(play_count(&p).await, 1);

    // The same end again, even after a lost mission state, gives nothing.
    macro_rules! finish {
        () => {
            finish!(rc)
        };
        ($rc:expr) => {
            equal_quest::finish(&mut mission, &$rc, &mut ids, end, true)
                .await
                .unwrap()
        };
    }
    assert!(finish!().is_empty());
    mission.equal.as_mut().unwrap().finished = false;
    assert!(finish!().is_empty());
    assert_eq!(held(&p, STAMP).await, 7);

    // A worse second run: one fall of the player and a potion. The battle's stamp is new, and the
    // gold's, made owed again here, is delivered; the medal stays.
    mission.equal = None;
    mission.equipped = vec!["synthetic_bag".to_owned()];
    begin!();
    assert_eq!(ranked().await, (Some(class), Some(2), None, None));
    mission.alive = true;
    assert!(minimum_mission::player_killed(&mut mission, 0));
    mission.equal.as_mut().unwrap().potion = true;
    mission.combat_record = Some(record(0, 0));
    // Without the panel's messages every line is a system message, and nothing goes unregistered.
    let quiet_rc = minimum_mission_finish::RewardContext {
        pool: &p,
        owner: &owner,
        assets: &quiet,
        growth: growth(),
    };
    sqlx::query("UPDATE equal_quest_medals SET rewarded=2")
        .execute(&p)
        .await
        .unwrap();
    mission.equal.as_mut().unwrap().panel = false;
    let packets = finish!(quiet_rc);
    assert!(packets.iter().all(|p| p.category != wire::UNREGISTERED));
    assert_eq!(
        notices(&packets),
        ["Medal_1", "ItemReward_0", "ItemReward_3 synthetic_cash 3"]
    );
    assert_eq!(medals().await, [(28, 3, true, 3)]);
    assert_eq!(held(&p, STAMP).await, 11);
    let run: (i16, i32, i32, bool, bool) = sqlx::query_as(
        "SELECT medal,falls,hits,no_potion,stamped FROM equal_quest_runs ORDER BY id DESC LIMIT 1",
    )
    .fetch_one(&p)
    .await
    .unwrap();
    assert_eq!(run, (1, 1, 0, false, true));

    // Eight more plays use the free ones up; then a pass is needed, and spent.
    for _ in 0..8 {
        mission.equal = None;
        assert!(matches!(begin!(), Begin::Ready(_)));
    }
    mission.equal = None;
    assert!(matches!(begin!(), Begin::Refused));
    assert!(mission.equal.is_none());
    assert_eq!(play_count(&p).await, 10);
    assert_eq!(
        refusal(&p, &owner, &assets, false).await,
        Some("MaxPlayCountFail")
    );
    let connected = |on: bool| {
        sqlx::query("UPDATE game_character_info SET is_connected=$1 WHERE id=1")
            .bind(on)
            .execute(&p)
    };
    connected(false).await.unwrap();
    minimum_give::lab_grant(&p, &assets, Some(1), TICKET, 2, 9)
        .await
        .unwrap()
        .unwrap();
    connected(true).await.unwrap();
    assert_eq!(refusal(&p, &owner, &assets, false).await, None);
    assert!(matches!(begin!(), Begin::Ready(packets) if packets.len() == 1));
    assert_eq!(held(&p, TICKET).await, 1);
    assert_eq!(
        count(&p, "SELECT count(*) FROM equal_quest_runs WHERE ticket").await,
        1
    );

    // A battle out of the day's list needs the pass from the first play.
    sqlx::query("UPDATE equal_quest_days SET battles='{1}'")
        .execute(&p)
        .await
        .unwrap();
    sqlx::query("UPDATE equal_quest_runs SET day=day-1")
        .execute(&p)
        .await
        .unwrap();
    assert_eq!(refusal(&p, &owner, &assets, false).await, None);
    sqlx::query("DELETE FROM game_items WHERE item_class_utf16=$1")
        .bind(utf16(TICKET))
        .execute(&p)
        .await
        .unwrap();
    assert_eq!(
        refusal(&p, &owner, &assets, false).await,
        Some("MaxPlayCountFail")
    );
    // The new day starts the plays shown to the client again; the medals stay. Only a title of
    // another character turns the account's goal on.
    sqlx::raw_sql(
        "INSERT INTO game_characters(id) VALUES(2);
         INSERT INTO game_character_info SELECT (jsonb_populate_record(NULL::game_character_info,to_jsonb(c)||'{\"id\":2,\"character_sn\":7}')).* FROM game_character_info c WHERE id=1;
         INSERT INTO game_titles(cid,title_id,acquired) VALUES(2,410018,true);",
    )
    .execute(&p)
    .await
    .unwrap();
    let (packets, _) = equal_quest::enter(&p, &owner, &assets, 1, growth(), false)
        .await
        .unwrap();
    assert_eq!(packets.last().unwrap().body, progress(1, true));
    assert_eq!(play_count(&p).await, 0);
    assert_eq!(medals().await, [(28, 3, true, 3)]);
    cleanup_game_pool(a, p, s).await;
}

/// ATK, MATK, Balance and Critical of the last UpdateStat.
fn combat_stats(packets: &[OutgoingPacket]) -> [i32; 4] {
    use vindictus_server::protocol::minimum_map::{Kind, Message, decode};
    let sent = packets
        .iter()
        .rfind(|p| p.category == Kind::UpdateStat.category())
        .unwrap();
    let Some(Message::UpdateStat { stat: Some(stats) }) =
        decode(Kind::UpdateStat, &sent.body, DEFAULT_MAX_BODY).unwrap()
    else {
        panic!("stats expected")
    };
    pick(stats.into_iter())
}
fn pick<K: AsRef<str>>(stats: impl Iterator<Item = (K, i32)>) -> [i32; 4] {
    let mut out = [0; 4];
    for (name, value) in stats {
        let at = ["ATK", "MATK", "Balance", "Critical"]
            .iter()
            .position(|n| *n == name.as_ref());
        if let Some(at) = at {
            out[at] = value;
        }
    }
    out
}

/// TitleManager.GetTitleStats goes whole into BaseStat: a title's stats without a CharacterInfo
/// column reach the stats sent when it is acquired, at the next login, in a battle and at
/// another level.
#[tokio::test]
#[ignore = "requires disposable PostgreSQL"]
async fn a_title_with_combat_stats_changes_the_sent_stats_and_stays_after_the_login() {
    let (a, p, s) = isolated_game_pool().await;
    minimum_character::setup(&p).await;
    minimum_character::initialize(&p).await.unwrap();
    let mut export = npc_export_p3(None);
    export["progression"]["title_stats"] = json!([
        [410017, "ATK", 6],
        [410017, "matk", 5],
        [410017, "Balance", 2],
        [410017, "Critical", 1],
        [410018, "ATK", 7],
        [410018, "Balance", 1]
    ]);
    export["progression"]["title_sharing"] =
        json!([[410017, 1, false], [410018, 1, true], [410019, 9, false]]);
    let assets = skill_assets(&p, 0)
        .await
        .with_npc_scripts(npc_profile_from(export))
        .unwrap();
    let owner = super::super::initial_inventory::key();
    let login = || async {
        minimum_selection::disconnect(&p, 1).await.unwrap();
        minimum_selection::select(&p, &owner, &assets, 0, config(), Arithmetic::FrameworkX64)
            .await
            .unwrap()
            .packets
    };
    let columns = || async {
        sqlx::query_as::<_, (i32, i32, i32, i32, i32, i32, i32)>(
            "SELECT str,dex,int,will,luck,hp,stamina FROM game_character_info WHERE id=1",
        )
        .fetch_one(&p)
        .await
        .unwrap()
    };
    let more = |from: [i32; 4], by: [i32; 4]| std::array::from_fn(|i| from[i] + by[i]);
    let first = combat_stats(&login().await);
    let stored = columns().await;

    // Its two goals: the title is acquired in a battle.
    sqlx::query("INSERT INTO game_titles(cid,title_id,acquired) VALUES(1,410017,false)")
        .execute(&p)
        .await
        .unwrap();
    let mut packets = Vec::new();
    for event in [
        "kill npc_spider normal player_kick_01",
        "kill npc_gnoll chief player_attack",
    ] {
        packets = minimum_growth::proceed_titles(
            &p,
            &owner,
            &assets,
            1,
            &[1, 2],
            event,
            true,
            NORMAL,
            growth(),
        )
        .await
        .unwrap();
    }
    let titled: [i32; 4] = more(first, [6, 5, 2, 1]);
    assert_eq!(combat_stats(&packets), titled);
    assert_eq!(combat_stats(&login().await), titled);
    assert_eq!(columns().await, stored);

    // A title of the account counts at AccountTitleStatRatio (80 %), truncated: 7 → 5, 1 → 0.
    sqlx::raw_sql(
        "INSERT INTO game_characters(id) VALUES(2);
         INSERT INTO game_character_info SELECT (jsonb_populate_record(NULL::game_character_info,to_jsonb(c)||'{\"id\":2,\"character_sn\":7}')).* FROM game_character_info c WHERE id=1;
         INSERT INTO game_titles(cid,title_id,acquired) VALUES(2,410018,true);",
    )
    .execute(&p)
    .await
    .unwrap();
    let shared: [i32; 4] = more(titled, [5, 0, 0, 0]);
    assert_eq!(combat_stats(&login().await), shared);
    // The battle's member carries the same ones.
    let member = minimum_mission::member_info(
        &p,
        &owner,
        &assets,
        1,
        0,
        12345,
        None,
        &[],
        config(),
        Arithmetic::FrameworkX64,
    )
    .await
    .unwrap()
    .join;
    assert_eq!(pick(member.stats.0.unwrap().into_iter()), shared);

    // Level 2 takes its class stats from the progression table instead of the initializer.
    sqlx::query("UPDATE game_character_info SET level=2 WHERE id=1")
        .execute(&p)
        .await
        .unwrap();
    let with = combat_stats(&login().await);
    sqlx::query("UPDATE game_titles SET acquired=false")
        .execute(&p)
        .await
        .unwrap();
    let without = combat_stats(&login().await);
    assert_eq!(with, more(without, [11, 5, 2, 1]));
    cleanup_game_pool(a, p, s).await;
}

#[tokio::test]
#[ignore = "requires disposable PostgreSQL"]
async fn equal_quest_factors_are_published_and_restored_by_the_panel() {
    use uuid::Uuid;
    use vindictus_server::{
        application::{
            accounts::create_account,
            admin_session::{AdminError, PanelAuth, set_role_from_cli},
            content_admin::{EditRequest, EqualFactorValues, EqualFactorView, tuning, tuning_rows},
        },
        domain::{Username, admin::PanelRole},
        infrastructure::{
            admin_characters::EnglishNames,
            admin_store::{AuditRecord, SessionAccount},
            content_edits::{self, EditOutcome},
        },
    };
    use zeroize::Zeroizing;
    const PASSWORD: &str = "senha de teste do painel";
    type Edits = std::collections::BTreeMap<String, [f64; 3]>;

    let (a, p, s) = isolated_game_pool().await;
    let secret = || Zeroizing::new(PASSWORD.as_bytes().to_vec());
    create_account(&p, Username::parse("Chefe").unwrap(), secret())
        .await
        .unwrap();
    set_role_from_cli(&p, "Chefe", Some(PanelRole::Admin))
        .await
        .unwrap();
    let chefe = PanelAuth::new(p.clone())
        .login("chefe", secret(), None)
        .await
        .unwrap()
        .session;

    // What a live tuning does: check against the loaded content, publish, load the overlay.
    async fn save(
        p: &sqlx::PgPool,
        by: &SessionAccount,
        loaded: &Assets,
        edits: &[EditRequest],
    ) -> Edits {
        let rows = tuning_rows(loaded, edits).unwrap();
        assert!(!rows.client_refresh && !rows.relog);
        let audit = AuditRecord {
            account_id: Some(by.account_id),
            actor_name: Some("Chefe"),
            role: by.role,
            operation_id: Some(Uuid::new_v4()),
            action: "content.tuning",
            target_kind: Some("content"),
            target_id: Some("tuning"),
            before: None,
            after: None,
            peer: None,
            refused: false,
        };
        let done = content_edits::publish_now(p, by.account_id, &rows.rows, audit)
            .await
            .unwrap();
        assert!(matches!(done, EditOutcome::Done(_)));
        content_edits::loaded_overlay(p)
            .await
            .unwrap()
            .equal_factors
    }
    let load = |edits: &Edits| assets(0).with_equal_quest(system().with_edits(edits));
    // The battle's row, then one for each weapon.
    let rows = |loaded: &Assets| -> Vec<EqualFactorView> {
        tuning(&chefe, Some(loaded), &EnglishNames::default())
            .unwrap()
            .equal_factors
    };
    let values = |a, b, c| EqualFactorValues { a, b, c };
    let edit = |class: Option<&str>, factor| EditRequest::EqualFactor {
        quest: EQUAL.to_owned(),
        class: class.map(str::to_owned),
        weapon: u8::from(class.is_some()),
        factor,
    };

    let first = load(&Default::default());
    let shown = rows(&first);
    let initial = shown[0].default;
    assert_eq!((shown.len(), initial.a), (3, 39.0));
    assert!(shown.iter().all(|r| r.current == initial));

    // The battle and the class: each row shows its own numbers and what it falls back to.
    let battle = values(20.0, 10.5, 0.0);
    let class = values(55.0, 12.346, 8000.0);
    let both = [
        edit(None, Some(battle)),
        edit(Some("Fiona"), Some(values(55.0, 12.3456, 8000.0))),
    ];
    let published = save(&p, &chefe, &first, &both).await;
    assert_eq!(published.len(), 2);
    let second = load(&published);
    let shown = rows(&second);
    assert_eq!((shown[0].current, shown[0].default), (battle, initial));
    assert_eq!((shown[1].current, shown[1].default), (class, battle));

    // Restoring the class gives the battle's numbers, restoring the battle the provisional ones.
    let published = save(&p, &chefe, &second, &[edit(Some("Fiona"), None)]).await;
    let third = load(&published);
    assert_eq!(rows(&third)[1].current, battle);
    let published = save(&p, &chefe, &third, &[edit(None, None)]).await;
    assert!(published.is_empty());
    assert!(rows(&load(&published)).iter().all(|r| r.current == initial));

    // Numbers the server.dll would refuse, an unknown weapon, and the system off.
    for bad in [
        values(0.9, 1.0, 0.0),
        values(1.0, 0.0, 0.0),
        values(1.0, 1.0, -1.0),
        values(f64::NAN, 1.0, 0.0),
    ] {
        assert!(matches!(
            tuning_rows(&first, &[edit(None, Some(bad))]),
            Err(AdminError::InvalidInput)
        ));
    }
    assert!(matches!(
        tuning_rows(&first, &[edit(Some("Evy"), None)]),
        Err(AdminError::NotFound)
    ));
    assert!(matches!(
        tuning_rows(&assets(0), &[edit(None, None)]),
        Err(AdminError::ContentUnavailable)
    ));
    assert!(rows(&assets(0)).is_empty());
    cleanup_game_pool(a, p, s).await;
}
