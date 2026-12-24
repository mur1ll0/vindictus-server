//! Season 3 storylines made from the NA (scripts/content/story_lines.py, BB-4 to BB-10, N95-9d, N95-10, N95-11): a character
//! plays them from S3E03 to the end of S3E09 on the private export. Skipped without it.
use std::collections::{BTreeMap, BTreeSet};
use vindictus_server::domain::{
    npc_script::{NpcScripts, Progress, QuestFinished},
    npc_talk::{Effect, Facts, Output, Session, StoryState, TalkEntity, Talker},
    progression_plan::{StoryFacts, story_plan},
    quest::QuestContents,
};
use vindictus_server::infrastructure::npc_scripts::Profile;

/// S3E03 to S3E09, main and side lines, the rift of Berbhe, and the first three of the arc after them.
const MADE: [&str; 9] = [
    "S3E03_M",
    "S3E04",
    "S3E05",
    "S3E06",
    "S3EX01",
    "S3E07",
    "S3E08",
    "S3E09",
    "SuicideSquad",
];
const FIRST: &str = "S3E03_M01_Intro";
const LAST: &str = "SuicideSquad_lv2_M03_SecondMoon";
const BRYN: &str = "S3E05_S01_Bryn";
const BRYN_SUPPORT: &str = "S3E05_S01_Bryn_Support";
const SAMPLE: &str = "storyitem_s3e05_e01_sample";

struct Hero<'a> {
    class: i32,
    bag: BTreeMap<String, i32>,
    titles: Vec<i32>,
    quests: Option<&'a QuestContents>,
}
impl Facts for Hero<'_> {
    fn class(&self) -> i32 {
        self.class
    }
    fn level(&self) -> i32 {
        95
    }
    fn title_acquired(&self, title: i32) -> bool {
        self.titles.contains(&title)
    }
    fn base_skill_rank(&self, _: &str) -> i32 {
        -1
    }
    fn items(&self) -> Vec<(String, i32)> {
        self.bag.iter().map(|(k, v)| (k.clone(), *v)).collect()
    }
    fn use_preset(&self) -> bool {
        false
    }
    fn utc_seconds(&self) -> i32 {
        1_000_000
    }
    fn item_count(&self, class: &str) -> i32 {
        self.bag.get(class).copied().unwrap_or(0)
    }
    fn manufacture(&self, _: &str) -> Option<(i32, i32)> {
        None
    }
    fn quests(&self) -> Option<&QuestContents> {
        self.quests
    }
    fn repair_price(&self) -> i32 {
        0
    }
    fn gold(&self) -> i32 {
        0
    }
    fn skill_contents(
        &self,
    ) -> Option<&BTreeMap<String, vindictus_server::domain::skill_list::SkillContent>> {
        None
    }
}

fn profile() -> Profile {
    let path = std::env::var("STORY_PROFILE")
        .unwrap_or_else(|_| ".cache/private-content/npc-scripts.json".to_owned());
    Profile::read(std::fs::File::open(path).unwrap()).unwrap()
}

/// The whole conversation, pressing the first button each time; the entities the client got.
fn converse(
    p: &Profile,
    hero: &mut Hero<'_>,
    state: &mut StoryState,
    building: &str,
    npc: &str,
    line: &str,
) -> Vec<TalkEntity> {
    converse_choosing(p, hero, state, (building, npc, line), &[])
}

/// The same, pressing the buttons of `choices` first. The character is in the storyline's form.
fn converse_choosing(
    p: &Profile,
    hero: &mut Hero<'_>,
    state: &mut StoryState,
    (building, npc, line): (&str, &str, &str),
    choices: &[i32],
) -> Vec<TalkEntity> {
    let mut choices = choices.iter();
    let mut session = Session::default();
    session.form = p.scripts.form_of(line).map(str::to_owned);
    let mut said = Vec::new();
    let mut pick = |_| 0;
    let mut pushed = Talker::new(
        &p.scripts,
        &p.policy,
        hero,
        state,
        &mut pick,
        0,
        &mut session,
    )
    .talk_to(Some(building), npc, Some(line), None)
    .unwrap_or_else(|e| panic!("{line} {npc}: {e:?}"));
    for _ in 0..200 {
        for output in &pushed.outputs {
            match output {
                Output::Talk(entities) => said.extend(entities.iter().cloned()),
                Output::Effect(Effect::GiveItem { class, count, .. }) => {
                    *hero.bag.entry(class.clone()).or_default() += count;
                }
                Output::Effect(Effect::TakeItem { class, count }) => {
                    *hero.bag.entry(class.clone()).or_default() -= count;
                }
                Output::Effect(Effect::AcquireTitle(title)) => hero.titles.push(*title),
                _ => {}
            }
        }
        state.item_delta.clear();
        let mut pick = |_| 0;
        let command = session.last_server_command.is_some();
        if !command && (session.last_button_set.is_none() || ended(p, &session)) {
            return said;
        }
        let talker = Talker::new(
            &p.scripts,
            &p.policy,
            &*hero,
            &mut *state,
            &mut pick,
            0,
            &mut session,
        );
        let next = if command {
            talker.execute_server_command()
        } else {
            talker.select_button(choices.next().copied().unwrap_or(0))
        };
        pushed = next.unwrap_or_else(|e| panic!("{line} {npc}: {e:?}"));
    }
    panic!("{line} {npc}: the conversation never ends");
}

/// The talk is at a named button set (`endtalk`, `return`): nothing left of the storyline.
fn ended(p: &Profile, session: &Session) -> bool {
    use vindictus_server::domain::npc_script::Node;
    session.last_button_set.is_some_and(|id| {
        matches!(
            &p.scripts.arena.nodes[id],
            Node::ButtonSet { id: Some(_), .. }
        )
    })
}

fn building_has(p: &Profile, progress: &[Progress], building: &str, npc: &str) -> bool {
    building_offers(p, progress, None, building, npc).is_some()
}

/// The storylines an NPC of a building offers to a character in that form.
fn building_offers(
    p: &Profile,
    progress: &[Progress],
    form: Option<&str>,
    building: &str,
    npc: &str,
) -> Option<Vec<String>> {
    p.scripts
        .building_list(progress, form, &p.policy)
        .unwrap()
        .into_iter()
        .find(|(b, _)| b == building)?
        .1
        .into_iter()
        .find(|n| n.npc == npc)
        .map(|n| n.story_lines.into_iter().map(|(line, _)| line).collect())
}

/// Plays every open storyline until nothing moves; returns the battles cleared, in order.
fn play(
    p: &Profile,
    hero: &mut Hero<'_>,
    state: &mut StoryState,
    asked: &[(&str, &str, i32)],
) -> Vec<String> {
    let mut battles = Vec::new();
    let mut absent = Vec::new();
    for _ in 0..2000 {
        let before = state.progress.clone();
        let Some(open) = state
            .progress
            .iter()
            .find(|q| {
                q.phase.is_some()
                    && q.status != 255
                    && MADE.iter().any(|m| q.story_line.starts_with(m))
            })
            .cloned()
        else {
            return battles;
        };
        let line = p.scripts.story_line(&open.story_line).unwrap();
        let id = open.phase.as_deref().unwrap();
        let phase = line
            .phase(id)
            .unwrap_or_else(|| panic!("{} has no phase {id}", open.story_line));
        if let Some(event) = phase.events.first() {
            let quest = event
                .children
                .iter()
                .find(|c| c.name == "QuestCleared")
                .unwrap()
                .text
                .trim()
                .to_owned();
            let mission = p.mission.as_ref().unwrap();
            assert!(
                mission.builder(&quest).is_some(),
                "{quest} cannot be played"
            );
            p.scripts.quest_finished(
                &mut state.progress,
                &QuestFinished {
                    quest: &quest,
                    success: true,
                    boss_killed: &[],
                    is_host: true,
                },
            );
            battles.push(quest);
        } else {
            for talk in phase.talks.iter().rev() {
                if state.progress != before {
                    break;
                }
                let (building, npc) = (&talk.key.0, &talk.key.1);
                let form = p.scripts.form_of(&open.story_line);
                let Some(offered) = building_offers(p, &state.progress, form, building, npc) else {
                    // hidden by another storyline: somebody else of the phase must take it on
                    absent.push(npc.clone());
                    continue;
                };
                assert!(
                    offered.contains(&open.story_line),
                    "{} {npc}",
                    open.story_line
                );
                let said = converse(p, hero, state, building, npc, &open.story_line);
                assert!(
                    said.iter().any(|e| e.command == "talk"),
                    "{} {id} {npc}: silent",
                    open.story_line
                );
                for e in &said {
                    assert!(
                        e.command != "Error"
                            && !e.arg1.starts_with("Error")
                            && !e.arg1.contains("!!!"),
                        "{} {id} {npc}: {e:?}",
                        open.story_line
                    );
                }
            }
        }
        if state.progress == before && open.story_line == BRYN && id == "B" {
            // the shining ground of the battle (the building colhen.3_16_sample of its map)
            assert!(building_has(
                p,
                &state.progress,
                "colhen.3_16_sample",
                "BLANK"
            ));
            converse(p, hero, state, "colhen.3_16_sample", "BLANK", BRYN_SUPPORT);
            assert_eq!(hero.item_count(SAMPLE), 1);
            continue;
        }
        if state.progress == before {
            // the phase asks for an item: without it the character stays where it was
            let item = asked
                .iter()
                .find(|(l, i, n)| *l == open.story_line && hero.item_count(i) < *n)
                .unwrap_or_else(|| {
                    panic!("{} stays at {id} (absent: {absent:?})", open.story_line)
                });
            hero.bag.insert(item.1.to_owned(), item.2);
        }
    }
    panic!("the story does not end");
}

/// What the panel's plan reads of every storyline, for a class.
fn facts(p: &Profile, class: i32) -> Vec<StoryFacts<'_>> {
    p.scripts
        .story_lines
        .iter()
        .map(|l| StoryFacts {
            id: &l.info.id,
            main: l
                .info
                .category
                .as_deref()
                .is_some_and(|c| c.starts_with("MainStream")),
            enabled: NpcScripts::is_story_enabled(&l.info, &p.policy).unwrap_or(false),
            allowed: l.info.is_allowed_to(class),
            auto_give_level: l.info.auto_give_level,
            reward_title: 0,
            reward_skill: None,
            links: &l.links,
        })
        .collect()
}

/// What the panel's "reach level 95" leaves: the story up to S3E03, whose hidden lines decide who is in
/// each town; then S3E03 opened at its beginning, to play it too.
fn arrive_at_episode_3(p: &Profile, class: i32, state: &mut StoryState) {
    let facts = facts(p, class);
    let plan = story_plan(95, &facts, &|quest| quest != "quest_s3_ep3_01");
    assert!(
        plan.complete.iter().any(|l| l == FIRST),
        "the main story does not reach {FIRST}"
    );
    // the first days in Colhen are over: their lines still hide Asher
    for q in &mut state.progress {
        if plan.complete.contains(&q.story_line) && !q.story_line.starts_with("S3E0") {
            q.phase = None;
        }
    }
    for id in &plan.open {
        if !id.starts_with("S3E0") && !state.progress.iter().any(|q| q.story_line == *id) {
            let line = p.scripts.story_line(id).unwrap();
            state
                .progress
                .push(p.scripts.open_story_line(line).unwrap());
        }
    }
    for (line, phase) in &plan.phase_changes {
        if let Some(q) = state
            .progress
            .iter_mut()
            .find(|q| q.story_line == *line && q.phase.is_some())
        {
            q.phase = Some(phase.clone());
        }
    }
    let first = p.scripts.story_line(FIRST).unwrap();
    state
        .progress
        .push(p.scripts.open_story_line(first).unwrap());
    // with every battle cleared the panel takes the character to the end: no main line waits for one nobody can play
    let all = story_plan(95, &facts, &|q| {
        p.mission.as_ref().unwrap().builder(q).is_some()
    });
    assert!(all.complete.iter().any(|l| l == LAST), "{:?}", all.open);
    // and Berbhe already has its people, even if the character never logged in with these lines
    let berbhe = "S3E06_Goodbye_Berbhe";
    assert!(all.login_given.iter().any(|l| l == berbhe));
    let last = all.phase_changes.iter().rev().find(|(l, _)| l == berbhe);
    assert_eq!(last.map(|(_, phase)| phase.as_str()), Some("F"));
}

#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn a_character_plays_the_story_from_episode_3_to_the_end_of_episode_9() {
    let p = profile();
    let asked = [
        ("S3E03_M04_Collapse", "storyitem_s3e03_lightshade", 5),
        ("S3E05_S01_Bryn", "questitem_s3e05_e01_erg", 1),
        ("S3E06_M02_Test", "questitem_s3e06_rustyshade", 1),
        ("S3E06_M05_Doubt", "questitem_s3e06_gert_potion", 1),
        ("S3E06_S01_W_Expectation", "questitem_s3e06_manes", 1),
        ("S3E06_S02_Caithlean_Request", "storyitem_s3e06_cook_3", 1),
        ("S3E06_S03_Reshau_Belief", "questitem_s3e06_cichol_1", 1),
        ("S3E06_S03_Reshau_Belief", "questitem_s3e06_cichol_2", 1),
        ("S3E06_S03_Reshau_Belief", "questitem_s3e06_cichol_3", 1),
        ("S3E06_S04_Romu_Request", "questitem_s3e06_lightshade", 1),
        ("S3E07_S02_Crystal_Eternal", "questitem_s3e07_s02_piece", 20),
        ("S3E07_S04_Two_Legions", "questitem_s3e07_s04_whole", 1),
        ("S3E08_M01_Omen", "storyitem_dullahan_01", 1),
        ("S3E08_EX_S01_Arcana", "questitem_s3e08_ex_arcana_01", 5),
    ];
    // Fiona and the last imported class
    for class in [1, 11] {
        let mut hero = Hero {
            class,
            bag: BTreeMap::new(),
            titles: Vec::new(),
            quests: p.quests.as_ref(),
        };
        let mut state = StoryState {
            progress: p.scripts.login_openings(&[], 95, class).unwrap(),
            ..Default::default()
        };
        // before the story nobody of the Royal Army is in Berbhe
        for (building, npc) in [
            ("berbe.inn", "RONAUN_BERBE"),
            ("berbe.temple", "ENOK"),
            ("berbe.store", "GERTRUD"),
            // and its people only show up in EP6: the buildings answer
            ("berbe.bs", "JORNIN"),
            ("berbe.inn", "CAITHLEANN"),
            ("berbe.store", "ROMU"),
            ("berbe.temple", "RESHAU"),
            ("berbe.store", "RESHAU_STORE"),
        ] {
            assert!(
                !building_has(&p, &state.progress, building, npc),
                "{npc} is already in Berbhe"
            );
        }
        for (building, npc) in [
            // the figure at the rift was always there
            ("berbe.squad", "BERBHE_SQUAD"),
            ("berbe.bs", "BERBHE_BLACKSMITH"),
            ("berbe.inn", "BERBHE_INN"),
            ("berbe.store", "BERBHE_STORE"),
            ("berbe.temple", "BERBHE_TEMPLE"),
        ] {
            assert!(building_has(&p, &state.progress, building, npc), "{npc}");
        }
        arrive_at_episode_3(&p, class, &mut state);
        let battles = play(&p, &mut hero, &mut state, &asked);
        let done: BTreeSet<&str> = state
            .progress
            .iter()
            .filter(|q| q.phase.is_none())
            .map(|q| q.story_line.as_str())
            .collect();
        let made: Vec<&str> = lines(&p.scripts);
        assert!(done.contains(LAST));
        let open: Vec<&&str> = made.iter().filter(|l| !done.contains(**l)).collect();
        // the hidden lines of the town end at their last phase, where everybody is there
        assert_eq!(
            open,
            [&"S3E06_Goodbye_Berbhe", &"S3E07_Goodbye_Berbhe_Knights"]
        );
        for (building, npc) in [
            ("berbe.inn", "RONAUN_BERBE"),
            ("berbe.temple", "ENOK"),
            ("berbe.store", "CEARA_BERBE"),
            ("berbe.store", "GERTRUD"),
            ("berbe.bs", "JORNIN"),
            ("berbe.inn", "CAITHLEANN"),
            ("berbe.store", "ROMU"),
            // Lechaud leaves the temple to Enok
            ("berbe.store", "RESHAU_STORE"),
        ] {
            assert!(
                building_has(&p, &state.progress, building, npc),
                "{npc} is missing in Berbhe"
            );
        }
        for (building, npc) in [
            ("berbe.bs", "BERBHE_BLACKSMITH"),
            ("berbe.temple", "BERBHE_TEMPLE"),
            ("berbe.temple", "RESHAU"),
        ] {
            assert!(!building_has(&p, &state.progress, building, npc), "{npc}");
        }
        let main: Vec<&str> = battles.iter().map(String::as_str).collect();
        for quest in [
            "quest_s3_ep3_01",
            "quest_s3_ep3_02",
            "quest_s3_ep1_01",
            "quest_s3_ep4_01",
            "quest_s3_ep4_02",
            "quest_s3_ep4_03",
            "quest_s3_ep4_04",
            "quest_s3_ep5_01",
            "quest_s3_ep5_02",
            "quest_s3_ep5_03",
            "quest_s3_ep5_04",
            "quest_s3_ep6_rock_free_battle",
            "quest_s3_ep6_doctor_free_battle",
            "quest_s3_ep6_spearman_free_battle",
            "quest_s3_ep6_special_forces_free_battle",
            "quest_s3_ep6_cook_free_battle",
            "quest_s3_ep6_sixeye_free_battle",
            "quest_s3_ep6_furymace_free_battle",
            "quest_suicidesquad_rock",
            "quest_s3_ex01_training",
            "quest_s3_ex02_spite",
            "quest_s3_ex03_coincidence",
            "quest_s3_ex04_revisitation",
            "quest_s3_ex05_beyond",
            "quest_s3_ex06_through",
            "quest_s3_ex07_nowhere",
            "quest_s3_ex08_temple",
            "quest_s3_ex09_end",
            "quest_s3_ep7_saw_free_battle",
            "quest_s3_ep7_dubanak_free_battle",
            "quest_s3_ep7_creta_ice_free_battle",
            "quest_s3_ep7_arcbard_free_battle",
            "quest_s3_ep7_ice_spell_free_battle",
            "quest_s3_ep7_johanus_free_battle",
            "quest_s3_ep7_dullahan",
        ] {
            assert!(main.contains(&quest), "the story never asks for {quest}");
        }
        // what the story gives for a while is taken back
        let left: Vec<&String> = hero
            .bag
            .iter()
            .filter(|(k, v)| {
                **v > 0
                    && (k.starts_with("storyitem_s3e0") || k.starts_with("questitem_s3e06"))
                    && *k != "storyitem_s3e06_cook_4"
            })
            .map(|(k, _)| k)
            .collect();
        assert!(left.is_empty(), "left in the bag: {left:?}");
    }
}

/// Whoever had finished EP7 before EP8 was published gets it at login, once, and plays it to its end.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn the_login_gives_episode_8_to_who_had_finished_episode_7() {
    const BEFORE: &str = "S3E07_M09_End";
    const NEXT: &str = "S3E08_M01_Omen";
    let p = profile();
    let row = |line: &str, phase: Option<&str>| Progress {
        story_line: line.to_owned(),
        phase: phase.map(str::to_owned),
        status: 1,
    };
    for class in [1, 11] {
        let names = |progress: &[Progress]| -> Vec<String> {
            let opened = p.scripts.login_openings(progress, 95, class).unwrap();
            opened.into_iter().map(|q| q.story_line).collect()
        };
        // the hidden lines of the towns, then every storyline up to EP7 completed
        let mut progress = p.scripts.login_openings(&[], 95, class).unwrap();
        assert!(progress.iter().all(|q| !q.story_line.starts_with("S3E08")));
        for q in &mut progress {
            match q.story_line.as_str() {
                "S3E06_Goodbye_Berbhe" => q.phase = Some("F".to_owned()),
                "S3E07_Goodbye_Berbhe_Knights" => q.phase = Some("E".to_owned()),
                // back at the inn since Season 1 (E10M_06_kadan)
                "S9NT_99_Sereuha" => q.phase = Some("B".to_owned()),
                _ => {}
            }
        }
        let hidden: Vec<String> = progress.iter().map(|q| q.story_line.clone()).collect();
        let played: Vec<&str> = lines(&p.scripts)
            .into_iter()
            .filter(|l| {
                !["S3E08", "S3E09", "SuicideSquad_lv2"]
                    .iter()
                    .any(|p| l.starts_with(p))
                    && !hidden.iter().any(|h| h == l)
            })
            .collect();
        assert!(played.contains(&BEFORE));
        progress.extend(played.iter().map(|l| row(l, None)));
        // still at the end of EP7: its own talk opens the next one, not the login
        let mut playing = progress.clone();
        let at = playing.iter().position(|q| q.story_line == BEFORE).unwrap();
        playing[at].phase = Some("C".to_owned());
        assert!(names(&playing).is_empty());
        playing.remove(at);
        assert!(names(&playing).is_empty());
        // finished: opened as any main storyline, and never again
        let opened = p.scripts.login_openings(&progress, 95, class).unwrap();
        let line = p.scripts.story_line(NEXT).unwrap();
        assert_eq!(opened, [p.scripts.open_story_line(line).unwrap()]);
        for phase in [Some("B"), None] {
            let mut had = progress.clone();
            had.push(row(NEXT, phase));
            assert!(names(&had).is_empty());
        }
        progress.extend(opened);
        let mut hero = Hero {
            class,
            bag: BTreeMap::new(),
            titles: Vec::new(),
            quests: p.quests.as_ref(),
        };
        let mut state = StoryState {
            progress,
            ..Default::default()
        };
        let asked = [
            (NEXT, "storyitem_dullahan_01", 1),
            ("S3E08_EX_S01_Arcana", "questitem_s3e08_ex_arcana_01", 5),
        ];
        let battles = play(&p, &mut hero, &mut state, &asked);
        for quest in [
            "quest_s3_ep8_aessidhe",
            "quest_s3_ep8_ex_story01",
            "quest_s3_ep8_extra_arcana",
            "quest_s3_ep9_rupacitus",
            "quest_s3_ep9_story03",
        ] {
            assert!(battles.iter().any(|b| b == quest), "{quest}");
        }
        let done = |id: &str| {
            state
                .progress
                .iter()
                .any(|q| q.story_line == id && q.phase.is_none())
        };
        assert!(done(LAST) && done("S3E08_EX_S01_Arcana"));
        assert!(names(&state.progress).is_empty());
        // the panel's "reach level 95" gives a row to the storyline itself: completed when the battles of
        // EP8 count as cleared, open when not. The login after it adds nothing.
        let facts = facts(&p, class);
        for ep8 in [true, false] {
            let plan = story_plan(95, &facts, &|q| {
                (ep8 || !q.starts_with("quest_s3_ep8"))
                    && p.mission.as_ref().unwrap().builder(q).is_some()
            });
            assert!(plan.complete.iter().any(|l| l == BEFORE));
            let mut rows: Vec<Progress> = plan.complete.iter().map(|l| row(l, None)).collect();
            rows.extend(
                plan.open
                    .iter()
                    .chain(&plan.login_given)
                    .map(|l| row(l, Some("A"))),
            );
            assert!(rows.iter().any(|q| q.story_line == NEXT));
            assert!(names(&rows).iter().all(|l| !l.starts_with("S3E08")));
        }
    }
}

/// Whoever had finished the extra episode before EP9 was published gets Aidan's first storyline at login, once.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn the_login_gives_episode_9_to_who_had_finished_the_extra_episode() {
    const BEFORE: &str = "S3E08_EX_M04_BehindStage";
    const NEXT: &str = "S3E09_M01_Intro";
    let p = profile();
    let row = |line: &str, phase: Option<&str>| Progress {
        story_line: line.to_owned(),
        phase: phase.map(str::to_owned),
        status: 1,
    };
    let given = |progress: &[Progress]| {
        let opened = p.scripts.login_openings(progress, 95, 1).unwrap();
        opened.iter().filter(|q| q.story_line == NEXT).count()
    };
    assert_eq!(given(&[row(BEFORE, Some("A"))]), 0);
    assert_eq!(given(&[row(BEFORE, None)]), 1);
    for phase in [Some("B"), None] {
        assert_eq!(given(&[row(BEFORE, None), row(NEXT, phase)]), 0);
    }
}

/// Whoever had finished EP6 before the rift of Berbhe was published gets its first storyline at login, once, and at the
/// end of the third the interlude they may already be in stays as it was.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn the_login_gives_the_rift_to_who_had_finished_episode_6() {
    const BEFORE: &str = "S3E06_M11_End";
    const NEXT: &str = "SuicideSquad_M01_Invisible";
    const INTERLUDE: &str = "S3EX01_M00_Interlude";
    let p = profile();
    let row = |line: &str, phase: Option<&str>| Progress {
        story_line: line.to_owned(),
        phase: phase.map(str::to_owned),
        status: 1,
    };
    let given = |progress: &[Progress]| {
        let opened = p.scripts.login_openings(progress, 95, 1).unwrap();
        opened.iter().filter(|q| q.story_line == NEXT).count()
    };
    assert_eq!(given(&[row(BEFORE, Some("A"))]), 0);
    assert_eq!(given(&[row(BEFORE, None)]), 1);
    for phase in [Some("E"), None] {
        assert_eq!(given(&[row(BEFORE, None), row(NEXT, phase)]), 0);
    }
    // everything after EP6 done, Lechaud at the store: the three storylines and their battle, nothing else moves
    let mut progress = p.scripts.login_openings(&[], 95, 1).unwrap();
    for q in &mut progress {
        match q.story_line.as_str() {
            "S3E06_Goodbye_Berbhe" => q.phase = Some("F".to_owned()),
            "S3E07_Goodbye_Berbhe_Knights" => q.phase = Some("E".to_owned()),
            _ => {}
        }
    }
    let hidden: Vec<String> = progress.iter().map(|q| q.story_line.clone()).collect();
    progress.extend(
        lines(&p.scripts)
            .into_iter()
            .filter(|l| {
                !hidden.iter().any(|h| h == l)
                    && (!l.starts_with("SuicideSquad_M0") && *l != INTERLUDE)
            })
            .map(|l| row(l, None)),
    );
    progress.push(row(INTERLUDE, None));
    progress.extend(p.scripts.login_openings(&progress, 95, 1).unwrap());
    let mut hero = Hero {
        class: 1,
        bag: BTreeMap::new(),
        titles: Vec::new(),
        quests: p.quests.as_ref(),
    };
    let mut state = StoryState {
        progress,
        ..Default::default()
    };
    assert_eq!(
        play(&p, &mut hero, &mut state, &[]),
        ["quest_suicidesquad_rock"]
    );
    for line in [
        NEXT,
        "SuicideSquad_M02_Pollution",
        "SuicideSquad_M03_Friction",
        INTERLUDE,
    ] {
        let rows: Vec<&Progress> = state
            .progress
            .iter()
            .filter(|q| q.story_line == line)
            .collect();
        assert!(rows.len() == 1 && rows[0].phase.is_none(), "{line}");
    }
}

/// S3EX01: the interlude may be skipped, and Marrec's answer gives one title or the other.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn the_choices_of_the_interlude_lead_where_the_na_leads() {
    const INTRO: &str = "S3EX01_M00_Interlude";
    const MARREC: &str = "S3EX01_M05_Persuade";
    let p = profile();
    let opened = |line: &str, phase: Option<&str>| {
        let mut row = p
            .scripts
            .open_story_line(p.scripts.story_line(line).unwrap())
            .unwrap();
        if let Some(phase) = phase {
            row.phase = Some(phase.to_owned());
        }
        StoryState {
            progress: vec![row],
            ..Default::default()
        }
    };
    let play = |line: &str, phase: Option<&str>, choices: &[i32]| {
        let mut hero = Hero {
            class: 1,
            bag: BTreeMap::new(),
            titles: Vec::new(),
            quests: p.quests.as_ref(),
        };
        let mut state = opened(line, phase);
        let id = state.progress[0].phase.clone().unwrap();
        let talk = &p
            .scripts
            .story_line(line)
            .unwrap()
            .phase(&id)
            .unwrap()
            .talks[0]
            .key;
        let at = (talk.0.as_str(), talk.1.as_str(), line);
        let said = converse_choosing(&p, &mut hero, &mut state, at, choices);
        assert!(said.iter().all(|e| e.command != "Error"), "{said:?}");
        let lines: Vec<String> = state
            .progress
            .iter()
            .map(|q| q.story_line.clone())
            .collect();
        (hero, state.progress[0].phase.clone(), lines)
    };
    const FORM: &str = "polymorph_ceara_s3ex01";
    // yes; no, then "do not skip", then yes: the item and the first chapter
    for choices in [&[0][..], &[1, 1, 0]] {
        let (hero, phase, lines) = play(INTRO, None, choices);
        assert_eq!((hero.bag.get(FORM), phase), (Some(&1), None));
        assert_eq!(lines, [INTRO, "S3EX01_M01_Voice"]);
    }
    // no, skip it all, yes: Episode 7 at once
    let (hero, phase, lines) = play(INTRO, None, &[1, 0, 0]);
    assert_eq!((hero.bag.get(FORM), &phase), (None, &None), "{lines:?}");
    assert_eq!(lines, [INTRO, "S3E07_M01_Intro"]);
    // no, skip, no: nothing happens
    let (_, phase, lines) = play(INTRO, None, &[1, 0, 1]);
    assert_eq!((phase.is_some(), lines.len()), (true, 1));
    for (choices, title) in [(&[0][..], 421_045), (&[1], 421_046)] {
        let (hero, phase, _) = play(MARREC, Some("C"), choices);
        assert_eq!((hero.titles, phase.as_deref()), (vec![title], Some("D")));
    }
    let (hero, phase, _) = play(MARREC, Some("C"), &[0, 1]);
    assert_eq!((hero.titles.len(), phase.as_deref()), (0, Some("C")));
}

/// Ein Lacher (N95-12): its storyline opens by itself at level 90 and ends with a seal in the bag; the ceremony of each
/// medal ends for who has its title.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn the_story_of_ein_lacher_ends_with_a_seal_and_each_medal_with_its_title() {
    const LINE: &str = "ADD_EqualQuest";
    let p = profile();
    let given = |level| {
        let opened = p.scripts.login_openings(&[], level, 1).unwrap();
        opened.iter().filter(|q| q.story_line == LINE).count()
    };
    assert_eq!((given(89), given(90)), (0, 1));
    // the talk of the phase the line is in; its next phase
    let talk = |line: &str, hero: &mut Hero<'_>, state: &mut StoryState| {
        let id = state.progress[0].phase.clone().unwrap();
        let script = p.scripts.story_line(line).unwrap();
        let at = &script.phase(&id).unwrap().talks[0].key;
        let said = converse(&p, hero, state, &at.0, &at.1, line);
        assert!(said.iter().any(|e| e.command == "talk"), "{line} {id}");
        assert!(said.iter().all(|e| e.command != "Error"), "{said:?}");
        state.progress[0].phase.clone()
    };
    let start = |line: &str| {
        let row = p
            .scripts
            .open_story_line(p.scripts.story_line(line).unwrap())
            .unwrap();
        let hero = Hero {
            class: 1,
            bag: BTreeMap::new(),
            titles: Vec::new(),
            quests: p.quests.as_ref(),
        };
        let state = StoryState {
            progress: vec![row],
            ..Default::default()
        };
        (hero, state)
    };
    let (mut hero, mut state) = start(LINE);
    for phase in [Some("B"), Some("C"), Some("C")] {
        assert_eq!(talk(LINE, &mut hero, &mut state).as_deref(), phase);
    }
    hero.bag.insert("equalquest_stamp".to_owned(), 1);
    assert_eq!(talk(LINE, &mut hero, &mut state), None);
    // the seal is shown, not taken
    assert_eq!(hero.titles, [420_927]);
    assert_eq!(hero.item_count("equalquest_stamp"), 1);
    for (medal, title) in [("gold", 420_872), ("silver", 420_873), ("bronze", 420_874)] {
        let line = format!("EqualQuest_{medal}");
        let emblem = format!("randomitem_pattern_equalquest_{medal}");
        let (mut hero, mut state) = start(&line);
        for phase in [Some("B"), Some("B")] {
            assert_eq!(talk(&line, &mut hero, &mut state).as_deref(), phase);
        }
        assert_eq!(hero.item_count(&emblem), 0);
        hero.titles.push(title);
        assert_eq!(talk(&line, &mut hero, &mut state), None);
        assert_eq!(hero.item_count(&emblem), 1);
    }
}

/// Transformed into Ceara, the NPCs talk to her and only offer the storylines of the interlude.
#[test]
#[ignore = "requires the private export .cache/private-content/npc-scripts.json"]
fn the_town_knows_ceara() {
    let p = profile();
    let ceara = Some("CEARA");
    let progress: Vec<Progress> = ["S3EX01_M01_Voice", "S3EX01_M08_Intersection"]
        .iter()
        .map(|l| {
            let line = p.scripts.story_line(l).unwrap();
            p.scripts.open_story_line(line).unwrap()
        })
        .collect();
    let npc = "MARREC";
    let home = &p.scripts.base.default_building(npc);
    let offered = |form| building_offers(&p, &progress, form, home, npc).unwrap();
    assert_eq!(offered(ceara), ["S3EX01_M01_Voice"]);
    assert!(offered(None).is_empty());
    for form in [None, ceara] {
        let mut session = Session::default();
        session.form = form.map(str::to_owned);
        let mut hero = Hero {
            class: 1,
            bag: BTreeMap::new(),
            titles: Vec::new(),
            quests: p.quests.as_ref(),
        };
        let mut state = StoryState::default();
        let mut pick = |_| 0;
        let hero = &mut hero;
        let pushed = Talker::new(
            &p.scripts,
            &p.policy,
            &*hero,
            &mut state,
            &mut pick,
            0,
            &mut session,
        )
        .talk_to(Some(home), npc, None, Some("greeting"))
        .unwrap();
        let said = pushed.messages()[0];
        let own = said
            .iter()
            .any(|e| e.arg1.contains("_CEARA_DEFAULT_MARREC_"));
        assert_eq!(own, form.is_some(), "{said:?}");
        assert!(said.iter().all(|e| e.command != "Error"));
    }
}

fn lines(scripts: &NpcScripts) -> Vec<&str> {
    let later = |id: &str| MADE[1..].iter().any(|p| id.starts_with(p));
    scripts
        .story_lines
        .iter()
        .map(|l| l.info.id.as_str())
        .filter(|id| later(id) || KEPT.contains(id))
        .collect()
}
const KEPT: [&str; 4] = [
    FIRST,
    "S3E03_M02_Summon",
    "S3E03_M03_Bryn",
    "S3E03_M04_Collapse",
];
