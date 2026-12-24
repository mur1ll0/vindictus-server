//! Ranking messages of Ein Lacher (EqualQuest): four requests of the client panel and five
//! answers. All are NA classes the 1.69 does not register, in the unregistered form of
//! [`super::equal_quest`]; the addresses are of the NA client.dll that writes or reads them.
use super::{
    equal_quest::{UNREGISTERED, unregistered},
    inventory::{Dict, Wire, object},
    wire::{PayloadError, Reader, Writer},
};
use uuid::Uuid;

/// The ranking of a battle (180f95d80).
pub const PHASE: Uuid = Uuid::from_u128(0x40c7404d_ecef_3a92_8438_7949d3967d3a);
/// The total at the start of the day, for every class and weapon (180f95f80).
pub const HISTORY: Uuid = Uuid::from_u128(0xab757ab9_5db5_32d2_8788_d7096caf8bed);
/// A page of the current total (180f96360).
pub const CURRENT: Uuid = Uuid::from_u128(0x8cdbb305_d307_306b_8fab_0140a06d499e);
/// The battles whose position changed (180f96160).
pub const MOVED: Uuid = Uuid::from_u128(0x99ab3c76_b8b3_3127_a28c_111bc68d1091);
/// A refusal, which also frees the total ranking list (180fa3f20).
pub const ERROR: Uuid = Uuid::from_u128(0x014e0aba_6377_3e0c_a41e_ce735f978b03);

const QUERY_PHASE: Uuid = Uuid::from_u128(0x25177b49_9e5e_3dfc_9289_c9257f878725);
const QUERY_MOVED: Uuid = Uuid::from_u128(0x9eb0074b_86e4_3d51_9e9b_0ec95649b00b);
const QUERY_CURRENT: Uuid = Uuid::from_u128(0x91642a56_f91e_30eb_8e29_81738ed29697);
const QUERY_NAME: Uuid = Uuid::from_u128(0x2481c637_2687_3403_aa1b_4eca2d961d9c);

/// Every request is shorter: a weapon type and a character name at most.
const MAX_REQUEST: usize = 1024;

/// A class and one of its weapon types, as the client names them.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Group {
    /// The character class (domain::character_class).
    pub class: i32,
    /// ItemClassInfo.TradeCategorySub of the weapon, such as LONGSWORD.
    pub weapon: Option<String>,
}

/// What the client asks. Nothing in it is trusted: the numbers and texts are as received.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Request {
    /// EqualQuestDialog_LevelRank (180483680).
    Phase {
        equal_id: i32,
        group: Group,
        rows: i32,
    },
    /// The marks of the battle list (1804865d0).
    Moved(Group),
    /// QeuryRealtimeRank (180483810); the first page is 1.
    Current { group: Group, page: i32, rows: i32 },
    /// QeuryRankByName (1804867c0).
    ByName {
        group: Group,
        name: Option<String>,
        rows: i32,
    },
}

/// Whether the message is one of the requests.
pub fn is_request(category: i32, body: &[u8]) -> bool {
    category == UNREGISTERED
        && body.get(..16).is_some_and(|id| {
            [QUERY_PHASE, QUERY_MOVED, QUERY_CURRENT, QUERY_NAME]
                .iter()
                .any(|known| known.as_bytes() == id)
        })
}

/// The request in `body`, from the type GUID on; None for a null object or another message.
pub fn decode(body: &[u8]) -> Result<Option<Request>, PayloadError> {
    if body.len() > MAX_REQUEST {
        return Err(PayloadError::TooLarge);
    }
    let r = &mut Reader { remaining: body };
    let type_id = Uuid::from_bytes(r.fixed::<16>()?);
    if r.byte()? == 0 {
        return Ok(None);
    }
    let request = match type_id {
        QUERY_PHASE => Request::Phase {
            equal_id: Wire::read(r)?,
            group: Wire::read(r)?,
            rows: Wire::read(r)?,
        },
        QUERY_MOVED => Request::Moved(Wire::read(r)?),
        QUERY_CURRENT => Request::Current {
            group: Wire::read(r)?,
            page: Wire::read(r)?,
            rows: Wire::read(r)?,
        },
        QUERY_NAME => Request::ByName {
            group: Wire::read(r)?,
            name: Wire::read(r)?,
            rows: Wire::read(r)?,
        },
        _ => return Ok(None),
    };
    if r.remaining.is_empty() {
        Ok(Some(request))
    } else {
        Err(PayloadError::TrailingBytes)
    }
}

/// One character of a ranking (180fa5300).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Row {
    /// No reader was found; sent as 0.
    pub unknown: i32,
    pub class: i32,
    pub weapon: Option<String>,
    /// The client keys its list by it: never shared by two rows.
    pub position: i32,
    /// 0 is shown as new, without an arrow.
    pub previous: i32,
    /// Whole points.
    pub score: i32,
    pub name: Option<String>,
    /// Hundredths of a second.
    pub time: i32,
}
object!(Row {
    unknown,
    class,
    weapon,
    position,
    previous,
    score,
    name,
    time
});

/// The player's own result (180fa5c70). The client reads the one of a battle without looking at
/// the presence byte, so a player without a result gets [`Own::none`].
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Own {
    /// No reader was found; sent as 0.
    pub unknown: i32,
    pub weapon: Option<String>,
    pub position: i32,
    pub score: i32,
    pub time: i32,
}
object!(Own {
    unknown,
    weapon,
    position,
    score,
    time
});
impl Own {
    /// The client's own values for "no record", which it shows as "-".
    pub fn none(weapon: &str) -> Self {
        Self {
            unknown: 0,
            weapon: Some(weapon.to_owned()),
            position: 0,
            score: 0,
            time: -1,
        }
    }
}

/// The end of the client text `GameUI_Heroes_EqaulQuestRank_<name>` (the NA spelling).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Refusal {
    NotExistsName,
    NotExistsRank,
    QueryFailed,
}
impl Refusal {
    fn name(self) -> &'static str {
        match self {
            Self::NotExistsName => "NotExistsName",
            Self::NotExistsRank => "NotExistsRank",
            Self::QueryFailed => "QueryFailed",
        }
    }
}

impl Wire for Group {
    fn write(&self, w: &mut Writer) -> Result<(), PayloadError> {
        self.class.write(w)?;
        self.weapon.write(w)
    }
    fn read(r: &mut Reader<'_>) -> Result<Self, PayloadError> {
        Ok(Self {
            class: Wire::read(r)?,
            weapon: Wire::read(r)?,
        })
    }
}

fn present<T>(rows: Vec<T>) -> Option<Vec<Option<T>>> {
    Some(rows.into_iter().map(Some).collect())
}

/// The body of the ranking of a battle; the battle and the group are the request's.
pub fn phase(
    equal_id: i32,
    group: &Group,
    rows: Vec<Row>,
    own: Own,
    limit: usize,
) -> Result<Vec<u8>, PayloadError> {
    let asked = i32::try_from(rows.len()).map_err(|_| PayloadError::TooLarge)?;
    let (rows, own) = (present(rows), Some(own));
    let fields = |w: &mut Writer| {
        equal_id.write(w)?;
        group.write(w)?;
        // Read and not used by the client: the number of rows.
        asked.write(w)?;
        rows.write(w)?;
        own.write(w)
    };
    unregistered(PHASE, &fields, limit)
}

/// The body of the total at the start of the day: the rows of every group, and the player's own
/// result with each weapon.
pub fn history(rows: Vec<Row>, own: Vec<Own>, limit: usize) -> Result<Vec<u8>, PayloadError> {
    let (rows, own) = (present(rows), present(own));
    let fields = |w: &mut Writer| {
        rows.write(w)?;
        own.write(w)
    };
    unregistered(HISTORY, &fields, limit)
}

/// The body of a page of the current total. `ranked` counts the rows of every page: the film
/// makes the number of pages from it.
pub fn current(
    page: i32,
    ranked: i32,
    rows: Vec<Row>,
    limit: usize,
) -> Result<Vec<u8>, PayloadError> {
    let rows = present(rows);
    let fields = |w: &mut Writer| {
        page.write(w)?;
        ranked.write(w)?;
        rows.write(w)
    };
    unregistered(CURRENT, &fields, limit)
}

/// The body of the changes of position by battle; negative is a lost position.
pub fn moved(
    group: &Group,
    changes: Vec<(i32, i32)>,
    limit: usize,
) -> Result<Vec<u8>, PayloadError> {
    let changes = Dict(Some(changes));
    let fields = |w: &mut Writer| {
        group.write(w)?;
        changes.write(w)
    };
    unregistered(MOVED, &fields, limit)
}

/// The body of a refusal.
pub fn error(refusal: Refusal, limit: usize) -> Result<Vec<u8>, PayloadError> {
    let name = refusal.name().as_bytes();
    unregistered(ERROR, &|w| w.nullable(Some(name)), limit)
}

#[cfg(test)]
mod tests {
    use super::*;

    const LIMIT: usize = 4096;

    fn group() -> Group {
        Group {
            class: 1,
            weapon: Some("AX".to_owned()),
        }
    }
    fn row() -> Row {
        Row {
            unknown: 0,
            class: 1,
            weapon: Some("AX".to_owned()),
            position: 2,
            previous: 3,
            score: 204,
            name: Some("Zé".to_owned()),
            time: 9_512,
        }
    }
    #[rustfmt::skip]
    const ROW: [u8; 32] = [
        // Present, unknown, class, weapon, position, previous, score, name, time.
        1, 0, 0, 0, 0, 0, 0, 0, 1, 3, b'A', b'X', 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 204,
        4, b'Z', 0xc3, 0xa9, 0, 0, 0x25, 0x28,
    ];
    const NO_RESULT: [u8; 20] = [
        1, 0, 0, 0, 0, 3, b'A', b'X', 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff, 0xff, 0xff,
    ];
    fn expected(type_id: Uuid, fields: &[&[u8]]) -> Vec<u8> {
        [&type_id.as_bytes()[..], &[1], &fields.concat()].concat()
    }

    #[test]
    fn a_battle_ranking_echoes_the_request_and_always_has_the_own_row() {
        let body = phase(28, &group(), vec![row()], Own::none("AX"), LIMIT).unwrap();
        // Battle, class, weapon, number of rows, then one row (count + 1).
        let head = [0, 0, 0, 28, 0, 0, 0, 1, 3, b'A', b'X', 0, 0, 0, 1, 2];
        assert_eq!(body, expected(PHASE, &[&head, &ROW, &NO_RESULT]));
        assert_eq!(
            body[..16],
            [
                0x40, 0xc7, 0x40, 0x4d, 0xec, 0xef, 0x3a, 0x92, 0x84, 0x38, 0x79, 0x49, 0xd3, 0x96,
                0x7d, 0x3a
            ]
        );
        assert_eq!(
            phase(28, &group(), vec![row()], Own::none("AX"), 40),
            Err(PayloadError::TooLarge)
        );
    }

    #[test]
    fn the_totals_are_lists_of_rows() {
        let body = history(vec![row()], vec![Own::none("AX")], LIMIT).unwrap();
        assert_eq!(body, expected(HISTORY, &[&[2], &ROW, &[2], &NO_RESULT]));
        let body = current(2, 30, vec![row()], LIMIT).unwrap();
        let head = [0, 0, 0, 2, 0, 0, 0, 30, 2];
        assert_eq!(body, expected(CURRENT, &[&head, &ROW]));
        assert_eq!(
            current(1, 0, Vec::new(), LIMIT).unwrap()[17..],
            [0, 0, 0, 1, 0, 0, 0, 0, 1]
        );
    }

    #[test]
    fn changes_are_a_dictionary_and_a_refusal_is_a_text() {
        let body = moved(&group(), vec![(28, -2), (29, 1)], LIMIT).unwrap();
        #[rustfmt::skip]
        let fields = [
            0, 0, 0, 1, 3, b'A', b'X', 3,
            0, 0, 0, 28, 0xff, 0xff, 0xff, 0xfe,
            0, 0, 0, 29, 0, 0, 0, 1,
        ];
        assert_eq!(body, expected(MOVED, &[&fields]));
        let body = error(Refusal::NotExistsRank, LIMIT).unwrap();
        assert_eq!(body, expected(ERROR, &[&[14], b"NotExistsRank"]));
    }

    #[test]
    fn requests_are_read_whole_or_refused() {
        let group_bytes = [0, 0, 0, 1, 3, b'A', b'X'];
        let query = |id: Uuid, fields: &[&[u8]]| decode(&expected(id, fields));
        assert_eq!(
            query(QUERY_PHASE, &[&[0, 0, 0, 28], &group_bytes, &[0, 0, 0, 15]]),
            Ok(Some(Request::Phase {
                equal_id: 28,
                group: group(),
                rows: 15
            }))
        );
        assert_eq!(
            query(QUERY_MOVED, &[&group_bytes]),
            Ok(Some(Request::Moved(group())))
        );
        let page = [0xff, 0xff, 0xff, 0xff, 0, 0, 0, 7];
        assert_eq!(
            query(QUERY_CURRENT, &[&group_bytes, &page]),
            Ok(Some(Request::Current {
                group: group(),
                page: -1,
                rows: 7
            }))
        );
        assert_eq!(
            query(QUERY_NAME, &[&group_bytes, &[2, b'Z', 0, 0, 0, 7]]),
            Ok(Some(Request::ByName {
                group: group(),
                name: Some("Z".to_owned()),
                rows: 7
            }))
        );
        // A null object, another message, a short, a long and an endless one.
        let null = [&QUERY_MOVED.as_bytes()[..], &[0]].concat();
        assert_eq!(decode(&null), Ok(None));
        assert_eq!(query(MOVED, &[&group_bytes]), Ok(None));
        assert!(!is_request(UNREGISTERED, &expected(MOVED, &[])));
        assert!(is_request(UNREGISTERED, &null) && !is_request(406, &null));
        assert_eq!(
            query(QUERY_MOVED, &[&group_bytes[..6]]),
            Err(PayloadError::Truncated)
        );
        assert_eq!(
            query(QUERY_MOVED, &[&group_bytes, &[0]]),
            Err(PayloadError::TrailingBytes)
        );
        assert_eq!(
            query(QUERY_NAME, &[&[0; MAX_REQUEST]]),
            Err(PayloadError::TooLarge)
        );
        assert_eq!(decode(&[1; 10]), Err(PayloadError::Truncated));
    }
}
