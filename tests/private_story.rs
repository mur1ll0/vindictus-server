//! Season 3 storylines made from the NA (scripts/content/story_lines.py, BB-4 to BB-6): a character
//! plays them from S3E03 to the end of S3E07 on the private export. Skipped without it.
use std::collections::{BTreeMap, BTreeSet};
use vindictus_server::domain::{
    npc_script::{NpcScripts, Progress, QuestFinished},
    npc_talk::{Effect, Facts, Output, Session, StoryState, TalkEntity, Talker},
    progression_plan::{StoryFacts, story_plan},
    quest::QuestContents,
};
use vindictus_server::infrastructure::npc_scripts::Profile;

/// S3E03 to S3E07, main and side lines.
const MADE: [&str; 5] = ["S3E03_M", "S3E04", "S3E05", "S3E06", "S3E07"];
const FIRST: &str = "S3E03_M01_Intro";
const LAST: &str = "S3E07_M09_End";
const BRYN: &str = "S3E05_S01_Bryn";
const BRYN_SUPPORT: &str = "S3E05_S01_Bryn_Support";
const SAMPLE: &str = "storyitem_s3e05_e01_sample";

struct Hero<'a> {
    class: i32,
    bag: BTreeMap<String, i32>,
    quests: Option<&'a QuestContents>,
}
impl Facts for Hero<'_> {
    fn class(&self) -> i32 {
        self.class
    }
    fn level(&self) -> i32 {
        95
    }
    fn title_acquired(&self, _: i32) -> bool {
        false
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

/// The whole conversation, pressing the only button each time; the entities the client got.
fn converse(
    p: &Profile,
    hero: &mut Hero<'_>,
    state: &mut StoryState,
    building: &str,
    npc: &str,
    line: &str,
) -> Vec<TalkEntity> {
    let mut session = Session::default();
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
            talker.select_button(0)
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
    p.scripts
        .building_list(progress, &p.policy)
        .unwrap()
        .iter()
        .any(|(b, npcs)| b == building && npcs.iter().any(|n| n.npc == npc))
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
                if !building_has(p, &state.progress, building, npc) {
                    // hidden by another storyline: somebody else of the phase must take it on
                    absent.push(npc.clone());
                    continue;
                }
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

/// What the panel's "reach level 95" leaves: the story up to S3E03, whose hidden lines decide who is in
/// each town; then S3E03 opened at its beginning, to play it too.
fn arrive_at_episode_3(p: &Profile, class: i32, state: &mut StoryState) {
    let facts: Vec<StoryFacts<'_>> = p
        .scripts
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
        .collect();
    let plan = story_plan(95, &facts, &|quest| quest != "quest_s3_ep3_01");
    assert!(
        plan.complete.iter().any(|l| l == FIRST),
        "the main story does not reach {FIRST}"
    );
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
fn a_character_plays_the_story_from_episode_3_to_the_end_of_episode_7() {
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
    ];
    // Fiona and the last imported class
    for class in [1, 11] {
        let mut hero = Hero {
            class,
            bag: BTreeMap::new(),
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

fn lines(scripts: &NpcScripts) -> Vec<&str> {
    let later = |id: &str| {
        ["S3E04", "S3E05", "S3E06", "S3E07"]
            .iter()
            .any(|p| id.starts_with(p))
    };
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
