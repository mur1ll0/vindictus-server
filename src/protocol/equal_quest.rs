//! Messages of Ein Lacher (EqualQuest), all sent by the server.
//!
//! `ClientCmdMessage` (406, string Command) is a 1.69 class: engine.dll runs its text as a
//! console command. The others are NA classes the 1.69 does not register, so they travel in the
//! unregistered form (category 0, type GUID, then the object). A client without a handler for a
//! GUID throws on it: they are sent only when the private configuration asks for it.
use super::{
    inventory::{Dict, Wire, object},
    wire::{PayloadError, Reader, Writer},
};
use uuid::Uuid;

/// ServiceCore.EndPointNetwork.ClientCmdMessage.
pub const CLIENT_CMD: i32 = 406;
/// Category of a class the 1.69 type converter does not know.
pub const UNREGISTERED: i32 = 0;
/// The NA medal list (client.dll 180fa35e0).
pub const MEDALS: Uuid = Uuid::from_u128(0x6bbc5cd3_776e_3776_a19d_86d774dc0dfb);
/// The NA daily list (client.dll 180fa4880).
pub const DAILY: Uuid = Uuid::from_u128(0x078e7ee3_914f_3f88_8cd6_8a8186e72cdf);
/// The NA reward notice (client.dll 180fa39d0).
pub const REWARD: Uuid = Uuid::from_u128(0x9dc0a58f_17d8_3585_bd53_4bbe0e2db29f);
/// The NA title progress (client.dll 180fa4500).
pub const TITLES: Uuid = Uuid::from_u128(0xe3844a8c_d77b_34c6_bd7a_9cc3153e66e4);
/// The console queue drops a longer line without a warning.
pub const MAX_COMMAND: usize = 1023;

/// One battle of the medal list.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Medal {
    pub equal_id: i32,
    /// 1 bronze, 2 silver, 3 gold.
    pub medal: i32,
    /// isNoPotionClear.
    pub no_potion: bool,
}
object!(Medal {
    equal_id,
    medal,
    no_potion
});

/// One battle of the daily list, keyed by its EqualQuestID.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Daily {
    /// No reader of this byte was found in the list panel; sent as false.
    pub unknown: bool,
    /// The battle is one of the day's.
    pub today: bool,
}
object!(Daily { unknown, today });

/// One title of the achievement panel (client.dll 180fa5500).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Title {
    /// EqualQuestTitleReward.TitleID.
    pub title: i32,
    /// It may go past the goal: the client cuts it.
    pub progress: i32,
    /// MatchValue, even while the account's goal applies.
    pub goal: i32,
    /// AccountBonusMatchValue; 0 when there is none.
    pub account_goal: i32,
    /// Another character of the account has the title.
    pub on_account: bool,
}
object!(Title {
    title,
    progress,
    goal,
    account_goal,
    on_account
});

fn unregistered(
    type_id: Uuid,
    fields: &dyn Fn(&mut Writer) -> Result<(), PayloadError>,
    limit: usize,
) -> Result<Vec<u8>, PayloadError> {
    let mut w = Writer {
        bytes: Vec::new(),
        limit,
    };
    w.append(type_id.as_bytes())?;
    // Object present.
    w.append(&[1])?;
    fields(&mut w)?;
    Ok(w.bytes)
}

/// The body of a ClientCmdMessage (category [`CLIENT_CMD`]).
pub fn client_cmd(command: &str, limit: usize) -> Result<Vec<u8>, PayloadError> {
    if command.len() > MAX_COMMAND {
        return Err(PayloadError::TooLarge);
    }
    let mut w = Writer {
        bytes: Vec::new(),
        limit,
    };
    w.append(&[1])?;
    w.nullable(Some(command.as_bytes()))?;
    Ok(w.bytes)
}

/// The body of the medal list (category [`UNREGISTERED`]).
pub fn medals(rows: &[Medal], limit: usize) -> Result<Vec<u8>, PayloadError> {
    let rows: Option<Vec<Option<Medal>>> = Some(rows.iter().copied().map(Some).collect());
    unregistered(MEDALS, &|w| rows.write(w), limit)
}

/// The body of the title progress (category [`UNREGISTERED`]).
pub fn titles(rows: &[Title], limit: usize) -> Result<Vec<u8>, PayloadError> {
    let rows: Option<Vec<Option<Title>>> = Some(rows.iter().copied().map(Some).collect());
    unregistered(TITLES, &|w| rows.write(w), limit)
}

/// The body of the daily list (category [`UNREGISTERED`]).
pub fn daily(rows: &[(i32, Daily)], limit: usize) -> Result<Vec<u8>, PayloadError> {
    let rows = Dict(Some(rows.iter().map(|(id, d)| (*id, Some(*d))).collect()));
    unregistered(DAILY, &|w| rows.write(w), limit)
}

/// The body of the notice of one delivered reward (category [`UNREGISTERED`]): the reward type
/// and a dictionary of ItemClass to count.
pub fn reward(kind: i32, item: &str, count: i32, limit: usize) -> Result<Vec<u8>, PayloadError> {
    let fields = |w: &mut Writer| {
        w.append(&kind.to_be_bytes())?;
        // One entry (count + 1).
        w.append(&[2])?;
        w.nullable(Some(item.as_bytes()))?;
        w.append(&count.to_be_bytes())
    };
    unregistered(REWARD, &fields, limit)
}

#[cfg(test)]
mod tests {
    use super::*;

    const LIMIT: usize = 4096;

    #[test]
    fn client_cmd_is_a_present_object_with_one_string() {
        assert_eq!(
            client_cmd("equal_quest_mod 1", LIMIT).unwrap(),
            [&[1, 18][..], b"equal_quest_mod 1"].concat()
        );
        assert_eq!(
            crate::protocol::server_profile::REGISTERED_CLASSES
                .iter()
                .find(|c| c.category_id == CLIENT_CMD)
                .map(|c| c.type_id),
            Some(Uuid::from_u128(0x0d55ead4_71fc_3e69_9ce7_c7a2addf029f))
        );
        assert_eq!(
            client_cmd(&"x".repeat(MAX_COMMAND + 1), LIMIT),
            Err(PayloadError::TooLarge)
        );
    }

    #[test]
    fn medals_are_nullable_rows_after_the_type_guid() {
        let rows = [
            Medal {
                equal_id: 28,
                medal: 3,
                no_potion: true,
            },
            Medal {
                equal_id: 0x0102,
                medal: 1,
                no_potion: false,
            },
        ];
        let body = medals(&rows, LIMIT).unwrap();
        #[rustfmt::skip]
        let expected = [
            // The GUID in the byte order the frontend compares, then the object.
            0x6b, 0xbc, 0x5c, 0xd3, 0x77, 0x6e, 0x37, 0x76, 0xa1, 0x9d, 0x86, 0xd7, 0x74, 0xdc, 0x0d, 0xfb, 1,
            // Two rows (count + 1): present, id, medal, without potion.
            3,
            1, 0, 0, 0, 28, 0, 0, 0, 3, 1,
            1, 0, 0, 1, 2, 0, 0, 0, 1, 0,
        ];
        assert_eq!(body, expected);
        assert_eq!(medals(&[], LIMIT).unwrap()[16..], [1, 1]);
        assert_eq!(medals(&rows, 20), Err(PayloadError::TooLarge));
    }

    #[test]
    fn titles_carry_the_progress_and_both_goals() {
        let row = Title {
            title: 420_726,
            progress: 30,
            goal: 50,
            account_goal: 25,
            on_account: true,
        };
        #[rustfmt::skip]
        let expected = [
            0xe3, 0x84, 0x4a, 0x8c, 0xd7, 0x7b, 0x34, 0xc6, 0xbd, 0x7a, 0x9c, 0xc3, 0x15, 0x3e, 0x66, 0xe4, 1,
            // One row (count + 1): present, title, progress, the two goals, the account's bonus.
            2,
            1, 0, 6, 0x6b, 0x76, 0, 0, 0, 30, 0, 0, 0, 50, 0, 0, 0, 25, 1,
        ];
        assert_eq!(titles(&[row], LIMIT).unwrap(), expected);
        assert_eq!(titles(&[], LIMIT).unwrap()[16..], [1, 1]);
        assert_eq!(titles(&[row], 20), Err(PayloadError::TooLarge));
    }

    #[test]
    fn a_reward_is_its_type_and_a_dictionary_of_items() {
        #[rustfmt::skip]
        let expected = [
            0x9d, 0xc0, 0xa5, 0x8f, 0x17, 0xd8, 0x35, 0x85, 0xbd, 0x53, 0x4b, 0xbe, 0x0e, 0x2d, 0xb2, 0x9f, 1,
            0, 0, 0, 0, 2, 4, b'a', b'_', b'b', 0, 0, 1, 4,
        ];
        assert_eq!(reward(0, "a_b", 260, LIMIT).unwrap(), expected);
        assert_eq!(reward(0, "a_b", 260, 20), Err(PayloadError::TooLarge));
    }

    #[test]
    fn daily_is_a_dictionary_of_two_flags() {
        let state = |today| Daily {
            unknown: false,
            today,
        };
        let body = daily(&[(28, state(true)), (126, state(false))], LIMIT).unwrap();
        #[rustfmt::skip]
        let expected = [
            0x07, 0x8e, 0x7e, 0xe3, 0x91, 0x4f, 0x3f, 0x88, 0x8c, 0xd6, 0x8a, 0x81, 0x86, 0xe7, 0x2c, 0xdf, 1,
            // Two entries (count + 1): id, present, the two flags.
            3,
            0, 0, 0, 28, 1, 0, 1,
            0, 0, 0, 126, 1, 0, 0,
        ];
        assert_eq!(body, expected);
        assert_eq!(
            daily(&[(1, state(true)), (1, state(true))], LIMIT),
            Err(PayloadError::DuplicateKey)
        );
    }
}
