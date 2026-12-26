//! The laboratory messenger service (B5 MS3b, decision D-S1; docs/messenger-design.md): the
//! NMCO calls the lab `nmcogame.dll` tunnels to the server. This first part keeps the passports
//! of accepted game logins, so a messenger LoginAuth (0x110f, the same passport the engine got
//! on its command line) authenticates the same account; a launcher ticket is spent by the game
//! login, so the messenger can only find it here. Only the SHA-256 of a passport is kept, for
//! ten minutes, and nothing is logged.
use sha2::{Digest, Sha256};
use std::{
    collections::HashMap,
    sync::{Mutex, PoisonError},
    time::{Duration, Instant},
};

/// How long an accepted login's passport authenticates the messenger.
const PASSPORT_LIFETIME: Duration = Duration::from_secs(600);
/// The registry's bound (a lab server; older entries are dropped first).
const MAX_PASSPORTS: usize = 4096;

fn digest(passport: &str) -> [u8; 32] {
    Sha256::digest(passport.as_bytes()).into()
}

/// The account a passport belongs to.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Account {
    pub nexon_sn: i32,
    pub nexon_id: String,
}

struct Entry {
    account: Account,
    at: Instant,
}

/// Passport → account of the recent game logins.
pub struct Passports {
    entries: Mutex<HashMap<[u8; 32], Entry>>,
    /// Bumped on every accepted login: messenger sessions waiting for their launcher ticket
    /// re-check it.
    changed: tokio::sync::watch::Sender<u64>,
}
impl Default for Passports {
    fn default() -> Self {
        Self {
            entries: Mutex::default(),
            changed: tokio::sync::watch::channel(0).0,
        }
    }
}
impl Passports {
    /// Wakes when a login is remembered.
    pub fn subscribe(&self) -> tokio::sync::watch::Receiver<u64> {
        self.changed.subscribe()
    }
    /// After an accepted game login.
    pub fn remember(&self, passport: &str, account: Account, now: Instant) {
        let mut entries = self.entries.lock().unwrap_or_else(PoisonError::into_inner);
        entries.retain(|_, e| now.duration_since(e.at) < PASSPORT_LIFETIME);
        if entries.len() >= MAX_PASSPORTS
            && let Some(oldest) = entries.iter().min_by_key(|(_, e)| e.at).map(|(k, _)| *k)
        {
            entries.remove(&oldest);
        }
        entries.insert(digest(passport), Entry { account, at: now });
        drop(entries);
        self.changed.send_modify(|n| *n = n.wrapping_add(1));
    }
    /// The account of a messenger LoginAuth's passport, while it is fresh.
    pub fn account(&self, passport: &str, now: Instant) -> Option<Account> {
        let entries = self.entries.lock().unwrap_or_else(PoisonError::into_inner);
        entries
            .get(&digest(passport))
            .filter(|e| now.duration_since(e.at) < PASSPORT_LIFETIME)
            .map(|e| e.account.clone())
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn passports_authenticate_for_ten_minutes() {
        let p = Passports::default();
        let now = Instant::now();
        let account = Account {
            nexon_sn: 31,
            nexon_id: "owner".to_owned(),
        };
        p.remember("ticket-1", account.clone(), now);
        assert_eq!(
            p.account("ticket-1", now + Duration::from_secs(599)),
            Some(account)
        );
        assert_eq!(p.account("ticket-1", now + Duration::from_secs(600)), None);
        assert_eq!(p.account("other", now), None);
    }
}

/// A frame of the laboratory tunnel (docs/messenger-design.md): `u32 LE length`, `u8 kind`,
/// then the kind's payload.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Frame {
    /// 1, DLL → server: sequence, function code, the engine's call envelope.
    Call {
        seq: u32,
        code: u32,
        envelope: Vec<u8>,
    },
    /// 2, server → DLL: sequence, success, the reply envelope.
    Reply {
        seq: u32,
        ok: bool,
        envelope: Vec<u8>,
    },
    /// 3, server → DLL: the callback target (0 = the game window), event code, envelope.
    Event {
        target: u32,
        code: u32,
        envelope: Vec<u8>,
    },
    /// 4, DLL → server, once after connecting: the `-launcher_ticket` of the game's command
    /// line (ASCII). A launcher-started game logs in with `NGM_disable` and never calls
    /// LoginAuth/LoginMessenger, so its game login's ticket authenticates the messenger.
    Ticket(String),
}

/// The longest launcher ticket the tunnel accepts (tickets are 24 characters).
pub const MAX_TICKET: usize = 64;

/// The largest frame payload (an envelope of `protocol::nm::MAX_ENVELOPE` plus its fields).
pub const MAX_FRAME: usize = crate::protocol::nm::MAX_ENVELOPE + 64;

impl Frame {
    pub fn encode(&self) -> Vec<u8> {
        let mut payload = Vec::new();
        if let Self::Ticket(ticket) = self {
            payload.push(4);
            payload.extend_from_slice(ticket.as_bytes());
            let mut out = (payload.len() as u32).to_le_bytes().to_vec();
            out.extend_from_slice(&payload);
            return out;
        }
        let (kind, a, b, envelope): (u8, u32, u32, &[u8]) = match self {
            Self::Call {
                seq,
                code,
                envelope,
            } => (1, *seq, *code, envelope),
            Self::Reply { seq, ok, envelope } => (2, *seq, u32::from(*ok), envelope),
            Self::Event {
                target,
                code,
                envelope,
            } => (3, *target, *code, envelope),
            Self::Ticket(_) => return Vec::new(),
        };
        payload.push(kind);
        payload.extend_from_slice(&a.to_le_bytes());
        if kind == 2 {
            payload.push(b as u8);
        } else {
            payload.extend_from_slice(&b.to_le_bytes());
        }
        payload.extend_from_slice(envelope);
        let mut out = (payload.len() as u32).to_le_bytes().to_vec();
        out.extend_from_slice(&payload);
        out
    }
    /// A frame's payload (after its length prefix).
    pub fn decode(payload: &[u8]) -> Option<Self> {
        let (&kind, rest) = payload.split_first()?;
        if kind == 4 {
            let valid = !rest.is_empty()
                && rest.len() <= MAX_TICKET
                && rest.iter().all(u8::is_ascii_alphanumeric);
            return valid.then(|| Self::Ticket(String::from_utf8_lossy(rest).into_owned()));
        }
        let word = |b: &[u8], at: usize| {
            b.get(at..at + 4)
                .map(|w| u32::from_le_bytes([w[0], w[1], w[2], w[3]]))
        };
        let a = word(rest, 0)?;
        match kind {
            1 => Some(Self::Call {
                seq: a,
                code: word(rest, 4)?,
                envelope: rest.get(8..)?.to_vec(),
            }),
            2 => Some(Self::Reply {
                seq: a,
                ok: *rest.get(4)? != 0,
                envelope: rest.get(5..)?.to_vec(),
            }),
            3 => Some(Self::Event {
                target: a,
                code: word(rest, 4)?,
                envelope: rest.get(8..)?.to_vec(),
            }),
            _ => None,
        }
    }
}

/// NMCO function codes the service answers.
pub mod code {
    pub const REGISTER_CALLBACK: u32 = 0x1002;
    /// Virtual users (the game character in the messenger; docs/messenger-protocol.md §2.6).
    pub const LOGIN_VIRTUAL: u32 = 0x1103;
    pub const LOGOUT_VIRTUAL: u32 = 0x1104;
    pub const GET_MY_VIRTUAL_USER_LIST: u32 = 0x1105;
    pub const SEND_REFRESH_MESSAGE: u32 = 0x1107;
    pub const CHANGE_MY_LEVEL: u32 = 0x1108;
    pub const REMOVE_MY_VIRTUAL_USER: u32 = 0x1109;
    pub const LOGIN_MESSENGER: u32 = 0x110d;
    pub const LOGOUT_MESSENGER: u32 = 0x110e;
    pub const LOGIN_AUTH: u32 = 0x110f;
    pub const INITIALIZE: u32 = 0x1111;
    pub const SET_LOCALE: u32 = 0x2104;
    pub const SET_CODE_PAGE: u32 = 0x2109;
    pub const GET_FRIEND_LIST: u32 = 0x4001;
    pub const GET_MY_INFO: u32 = 0x2001;
    pub const REQUEST_NEW_FRIEND: u32 = 0x4003;
    pub const CONFIRM_NEW_FRIEND: u32 = 0x4004;
    pub const BLOCK_FRIEND: u32 = 0x4005;
    pub const ADD_FRIEND_TO_CATEGORY: u32 = 0x4007;
    pub const DELETE_FRIEND_FROM_CATEGORY: u32 = 0x4008;
    pub const MOVE_FRIEND_CATEGORY: u32 = 0x4009;
    pub const ADD_CATEGORY: u32 = 0x4101;
    pub const DELETE_CATEGORY: u32 = 0x4102;
    pub const CHANGE_CATEGORY_NAME: u32 = 0x4103;
    pub const GET_GAME_SERVER_NAME: u32 = 0x8011;
    pub const GET_GAME_SHORT_NAME: u32 = 0x800f;
    pub const REQUEST_CHAT_SESSION_EX: u32 = 0xa00b;
    pub const GS_REGISTER_CALLBACK: u32 = 0xc001;
    pub const GS_WANT_CLOSE: u32 = 0xc002;
    pub const GS_GET_SESSION_INFO: u32 = 0xc003;
    pub const GS_GET_MEMBER_LIST: u32 = 0xc005;
    pub const CS_SEND_CHAT_MESSAGE: u32 = 0xc101;
    /// Chat session events: created (to the invited's game window), established, member left,
    /// message received (to the session's window).
    pub const EVENT_GS_SESSION_CREATED: u32 = 0xa001;
    pub const EVENT_GS_SESSION_ESTABLISHED: u32 = 0xa002;
    pub const EVENT_GS_MEMBER_LEAVED: u32 = 0xa007;
    pub const EVENT_CS_CHAT_MESSAGE_RECEIVED: u32 = 0xa101;
    /// Event MessengerReply.
    pub const EVENT_MESSENGER_REPLY: u32 = 0x1001;
    /// Event Refresh: with u32 2 the game asks GetMyVirtualUserList, then GetFriendList.
    pub const EVENT_REFRESH: u32 = 0x1003;
    /// Event RequestNewFriend (CNMRequestNewFriendData).
    pub const EVENT_REQUEST_NEW_FRIEND: u32 = 0x1005;
    /// Event FriendInfoChanged (CNMFriendInfo, u8 avatar follows).
    pub const EVENT_FRIEND_INFO_CHANGED: u32 = 0x1010;
}

/// One messenger connection's state.
#[derive(Default)]
pub struct Session {
    pub account: Option<Account>,
    pub online: bool,
    /// The launcher ticket the DLL sent (kept until it authenticates).
    pub ticket: Option<zeroize::Zeroizing<String>>,
    /// Logged in by the launcher ticket: online while the game runs (the engine's own
    /// LogoutMessenger calls belong to the Nexon login it does not use).
    pub launcher: bool,
    /// LoginVirtual's "[server]Name" of the character in game (GetMyVirtualUserList).
    pub virtual_name: Option<String>,
}
impl Session {
    /// A launcher-started game: once its game login is accepted, the ticket logs the session
    /// in as LoginAuth + LoginMessenger would. True when it logged in now.
    pub fn launcher_login(&mut self, passports: &Passports, now: Instant) -> bool {
        if self.account.is_some() {
            return false;
        }
        let Some(account) = self
            .ticket
            .as_deref()
            .and_then(|t| passports.account(t, now))
        else {
            return false;
        };
        self.account = Some(account);
        self.online = true;
        self.launcher = true;
        self.ticket = None;
        true
    }
    fn waiting_for_ticket(&self) -> bool {
        self.account.is_none() && self.ticket.is_some()
    }
}

/// Event MessengerReply(result 0) to the game window: the engine then asks for its info and
/// friend list, as after LoginMessenger.
fn messenger_reply_event() -> Frame {
    let mut fields = crate::protocol::nm::Writer::default();
    fields.u32(0);
    Frame::Event {
        target: 0,
        code: code::EVENT_MESSENGER_REPLY,
        envelope: crate::protocol::nm::event(&fields),
    }
}

/// What a call does: its reply and the events to push after it.
pub struct Answer {
    pub ok: bool,
    pub envelope: Vec<u8>,
    pub events: Vec<(u32, u32, Vec<u8>)>,
}

fn answer(ok: bool) -> Answer {
    use crate::protocol::nm;
    Answer {
        ok,
        envelope: nm::reply(ok, &nm::Writer::default()),
        events: Vec::new(),
    }
}

/// The calls answered without a server-side record: callbacks, Initialize, locale, code page,
/// LoginAuth with a known passport, LoginMessenger (MessengerReply 0 to the game window) and
/// an empty friend list. Others fail (benign: the engine treats them as a failed call).
pub fn handle(
    session: &mut Session,
    passports: &Passports,
    code: u32,
    envelope: &[u8],
    now: Instant,
) -> Answer {
    use crate::protocol::nm;
    match code {
        code::REGISTER_CALLBACK | code::INITIALIZE | code::SET_LOCALE | code::SET_CODE_PAGE => {
            answer(true)
        }
        // Character select and level updates (engine glue, no server record).
        code::LOGOUT_VIRTUAL
        | code::SEND_REFRESH_MESSAGE
        | code::CHANGE_MY_LEVEL
        | code::REMOVE_MY_VIRTUAL_USER => answer(true),
        code::GET_MY_VIRTUAL_USER_LIST => {
            // No character logged in: an empty list (no GetFriendList follows).
            let mut results = nm::Writer::default();
            results.u32(0);
            Answer {
                ok: true,
                envelope: nm::reply(true, &results),
                events: Vec::new(),
            }
        }
        code::LOGIN_AUTH => {
            let passport = nm::open(envelope).ok().and_then(|body| {
                let mut call = nm::call(&body).ok()?;
                call.fields.wstring().ok()
            });
            session.account = passport.and_then(|p| passports.account(&p, now));
            answer(session.account.is_some())
        }
        code::LOGIN_MESSENGER if session.account.is_some() => {
            session.online = true;
            let mut fields = nm::Writer::default();
            fields.u32(0);
            Answer {
                ok: true,
                envelope: nm::reply(true, &nm::Writer::default()),
                events: vec![(0, code::EVENT_MESSENGER_REPLY, nm::event(&fields))],
            }
        }
        code::LOGOUT_MESSENGER => {
            if !session.launcher {
                session.online = false;
            }
            answer(true)
        }
        code::GET_FRIEND_LIST if session.online => {
            // bSuccess, no categories, no friends.
            let mut results = nm::Writer::default();
            results.u32(0).u32(0);
            Answer {
                ok: true,
                envelope: nm::reply(true, &results),
                events: Vec::new(),
            }
        }
        _ => answer(false),
    }
}

#[cfg(test)]
mod service_tests {
    use super::*;
    use crate::protocol::nm;

    fn login_auth(passport: &str) -> Vec<u8> {
        let mut fields = nm::Writer::default();
        fields
            .u32(0)
            .wstring(passport, 0x1000)
            .wstring("id", 0x100)
            .wstring("", 0x80);
        let mut body = nm::Writer::default();
        body.object(nm::FUNC, 1, &fields);
        nm::seal_v1(&body.bytes, 7)
    }

    fn func(fields: &nm::Writer) -> Vec<u8> {
        let mut body = nm::Writer::default();
        body.object(nm::FUNC, 1, fields);
        nm::open(&nm::seal_v1(&body.bytes, 7)).unwrap()
    }

    #[test]
    fn negative_nexon_sns_survive_the_id_code_round_trip() {
        for sn in [-2_143_035_269, -1, 0, 952_894_723, i32::MAX, i32::MIN] {
            assert_eq!(account_of(id_code(sn)).ok(), Some(sn));
        }
        // The old unsigned_abs id named another account.
        assert_ne!(
            account_of(u64::from((-2_143_035_269_i32).unsigned_abs())).ok(),
            Some(-2_143_035_269)
        );
        assert!(account_of(u64::from(u32::MAX) + 1).is_err());
    }

    #[test]
    fn event_builders_may_ask_the_hub_without_deadlocking() {
        // Whisper (RequestChatSessionEx) builds SessionCreated with each member's presence
        // inside send_with; the hub lock used to be held there and the messenger froze.
        let hub = std::sync::Arc::new(MessengerHub::default());
        let (outbox, mut queued) = tokio::sync::mpsc::channel(4);
        let _id = hub.join(7, outbox, std::sync::Arc::new(Context::default()));
        let (done, finished) = std::sync::mpsc::channel();
        let sender = hub.clone();
        // A detached thread: a deadlock fails the test instead of hanging it.
        std::thread::spawn(move || {
            sender.send_with(7, 1, code::EVENT_GS_SESSION_CREATED, |_| {
                vec![u8::from(sender.is_online(7))]
            });
            let _ = done.send(());
        });
        assert!(
            finished
                .recv_timeout(std::time::Duration::from_secs(5))
                .is_ok(),
            "send_with deadlocked"
        );
        assert!(queued.try_recv().is_ok());
    }

    #[test]
    fn login_virtual_keeps_the_character_id_and_lists_it() {
        let context = Context::default();
        let mut s = Session {
            online: true,
            ..Session::default()
        };
        // GetMyVirtualUserList before the character logs in: an empty list.
        let mut list = nm::Writer::default();
        list.u32(0).u32(0x0300_200b);
        let body = func(&list);
        let call = nm::call(&body).unwrap();
        let empty = virtual_user(
            &mut s,
            &context,
            code::GET_MY_VIRTUAL_USER_LIST,
            Some(&call),
        )
        .unwrap();
        assert!(empty.ok && empty.events.is_empty());
        // LoginVirtual("[Vindictus]Murael", 0, 77, "colhen"): ok, then Refresh(2) to the game.
        let mut login = nm::Writer::default();
        login
            .u32(0)
            .wstring("[Vindictus]Murael", 0x3f)
            .u32(0)
            .u32(77)
            .wstring("colhen", 0x3f);
        let body = func(&login);
        let call = nm::call(&body).unwrap();
        let logged = virtual_user(&mut s, &context, code::LOGIN_VIRTUAL, Some(&call)).unwrap();
        assert!(logged.ok);
        assert_eq!(logged.events.len(), 1);
        assert_eq!(
            (logged.events[0].0, logged.events[0].1),
            (0, code::EVENT_REFRESH)
        );
        assert_eq!(context.pair(), (0x0300_200b, 77));
        // The list now carries the character with that id; GetFriendList keys use it.
        let body = func(&list);
        let call = nm::call(&body).unwrap();
        let listed = virtual_user(
            &mut s,
            &context,
            code::GET_MY_VIRTUAL_USER_LIST,
            Some(&call),
        )
        .unwrap();
        let mut expected = nm::Writer::default();
        expected.u32(1);
        nm::objects::virtual_user(&mut expected, 0x0300_200b, 77, "[Vindictus]Murael");
        assert_eq!(listed.envelope, nm::reply(true, &expected));
        // LogoutVirtual (character select) clears it; offline sessions fall through.
        assert!(
            virtual_user(&mut s, &context, code::LOGOUT_VIRTUAL, None)
                .unwrap()
                .ok
        );
        assert_eq!(context.pair().1, 0);
        s.online = false;
        assert!(virtual_user(&mut s, &context, code::LOGIN_VIRTUAL, Some(&call)).is_none());
    }

    #[test]
    fn frames_round_trip() {
        for f in [
            Frame::Call {
                seq: 1,
                code: 0x110f,
                envelope: vec![1, 2],
            },
            Frame::Reply {
                seq: 9,
                ok: true,
                envelope: vec![],
            },
            Frame::Event {
                target: 0,
                code: 0x1001,
                envelope: vec![3],
            },
        ] {
            let bytes = f.encode();
            assert_eq!(
                u32::from_le_bytes([bytes[0], bytes[1], bytes[2], bytes[3]]) as usize,
                bytes.len() - 4
            );
            assert_eq!(Frame::decode(&bytes[4..]), Some(f));
        }
    }

    #[test]
    fn login_needs_a_known_passport_then_replies_and_lists() {
        let passports = Passports::default();
        let now = Instant::now();
        passports.remember(
            "ticket",
            Account {
                nexon_sn: 31,
                nexon_id: "owner".to_owned(),
            },
            now,
        );
        let mut s = Session::default();
        assert!(
            !handle(
                &mut s,
                &passports,
                code::LOGIN_AUTH,
                &login_auth("wrong"),
                now
            )
            .ok
        );
        assert!(!handle(&mut s, &passports, code::LOGIN_MESSENGER, &[], now).ok);
        assert!(
            handle(
                &mut s,
                &passports,
                code::LOGIN_AUTH,
                &login_auth("ticket"),
                now
            )
            .ok
        );
        let login = handle(&mut s, &passports, code::LOGIN_MESSENGER, &[], now);
        assert!(login.ok);
        assert_eq!(login.events[0].1, code::EVENT_MESSENGER_REPLY);
        let list = handle(&mut s, &passports, code::GET_FRIEND_LIST, &[], now);
        assert!(list.ok);
        assert_eq!(nm::open(&list.envelope).unwrap().len(), 8 + 12);
        assert!(!handle(&mut s, &passports, 0x6001, &[], now).ok);
    }

    #[test]
    fn a_launcher_ticket_logs_in_once_the_game_login_is_accepted() {
        let ticket = Frame::Ticket("lt0abc".to_owned());
        let bytes = ticket.encode();
        assert_eq!(bytes, [7, 0, 0, 0, 4, b'l', b't', b'0', b'a', b'b', b'c']);
        assert_eq!(Frame::decode(&bytes[4..]), Some(ticket));
        assert_eq!(Frame::decode(&[4]), None);
        assert_eq!(Frame::decode(b"\x04a b"), None);
        assert_eq!(
            Frame::decode(&[&[4u8][..], &[b'a'; MAX_TICKET + 1]].concat()),
            None
        );

        let passports = Passports::default();
        let woken = passports.subscribe();
        let now = Instant::now();
        let mut s = Session {
            ticket: Some(zeroize::Zeroizing::new("lt0abc".to_owned())),
            ..Session::default()
        };
        assert!(s.waiting_for_ticket());
        assert!(!s.launcher_login(&passports, now));
        passports.remember(
            "lt0abc",
            Account {
                nexon_sn: 31,
                nexon_id: "owner".to_owned(),
            },
            now,
        );
        assert!(woken.has_changed().unwrap());
        assert!(s.launcher_login(&passports, now));
        assert!(s.online && s.launcher && s.ticket.is_none());
        assert_eq!(s.account.as_ref().map(|a| a.nexon_sn), Some(31));
        assert!(!s.launcher_login(&passports, now));
        // The engine's startup LogoutMessenger does not end a launcher session.
        assert!(handle(&mut s, &passports, code::LOGOUT_MESSENGER, &[], now).ok);
        assert!(s.online);
        let Frame::Event { target, code, .. } = messenger_reply_event() else {
            panic!("event");
        };
        assert_eq!((target, code), (0, code::EVENT_MESSENGER_REPLY));
    }
}

/// The laboratory messenger listener (published like the relay; `nmcogame.ini` points at it).
pub const BIND: std::net::SocketAddr =
    std::net::SocketAddr::new(std::net::IpAddr::V4(std::net::Ipv4Addr::LOCALHOST), 47611);
/// Concurrent messenger connections.
const MAX_CONNECTIONS: usize = 256;
/// A connection without a frame for this long is closed. The client sends nothing while the
/// player does nothing in the messenger, and it shows "Connection to Nexon Messenger lost" when
/// the server closes it (ten minutes did, in the middle of a battle): longer than a play session.
const IDLE: Duration = Duration::from_secs(12 * 60 * 60);
/// Once a frame has begun, the rest of it arrives within this.
const FRAME: Duration = Duration::from_secs(30);

/// Accepts tunnel connections: each frame of kind Call gets its Reply, then its events.
pub async fn serve(listener: tokio::net::TcpListener, service: std::sync::Arc<Service>) {
    let limit = std::sync::Arc::new(tokio::sync::Semaphore::new(MAX_CONNECTIONS));
    loop {
        let Ok((stream, _)) = listener.accept().await else {
            continue;
        };
        let Ok(permit) = limit.clone().try_acquire_owned() else {
            continue;
        };
        let service = service.clone();
        tokio::spawn(async move {
            let _permit = permit;
            if connection(stream, &service).await.is_err() {
                tracing::info!("messenger connection closed; values omitted");
            }
        });
    }
}

async fn connection(stream: tokio::net::TcpStream, service: &Service) -> std::io::Result<()> {
    use tokio::io::AsyncWriteExt;
    let (read, mut write) = stream.into_split();
    let (outbox, mut queued) = tokio::sync::mpsc::channel::<Vec<u8>>(OUTBOX);
    let writer = tokio::spawn(async move {
        while let Some(bytes) = queued.recv().await {
            if write.write_all(&bytes).await.is_err() {
                break;
            }
        }
    });
    // Frames are read by their own task so a session waiting for its launcher ticket also wakes
    // when the game login is accepted.
    let (frames_in, mut frames) = tokio::sync::mpsc::channel::<std::io::Result<Frame>>(4);
    let reader = tokio::spawn(read_frames(read, frames_in));
    let context = std::sync::Arc::new(Context::default());
    let mut session = Session::default();
    let mut joined: Option<(i32, u64)> = None;
    let mut logins = service.passports.subscribe();
    let mut watching = true;
    let result: std::io::Result<()> = async {
        loop {
            tokio::select! {
                frame = frames.recv() => {
                    let frame = frame.unwrap_or_else(|| Err(std::io::ErrorKind::UnexpectedEof.into()))?;
                    match frame {
                        Frame::Ticket(ticket) => {
                            // Diagnostic (friends relato 09/11): whether the DLL's ticket arrives.
                            tracing::info!(
                                already_authenticated = session.account.is_some(),
                                "messenger launcher ticket frame received; values omitted"
                            );
                            session.ticket = Some(zeroize::Zeroizing::new(ticket));
                        }
                        Frame::Call { seq, code, envelope } => {
                            let a = service.call(&mut session, &context, code, &envelope).await;
                            tracing::info!(
                                code,
                                ok = a.ok,
                                authenticated = session.account.is_some(),
                                online = session.online,
                                ticket_pending = session.ticket.is_some(),
                                "messenger call processed; values omitted"
                            );
                            let mut out = Frame::Reply { seq, ok: a.ok, envelope: a.envelope }.encode();
                            for (target, code, envelope) in a.events {
                                out.extend(Frame::Event { target, code, envelope }.encode());
                            }
                            outbox
                                .send(out)
                                .await
                                .map_err(|_| std::io::Error::from(std::io::ErrorKind::BrokenPipe))?;
                        }
                        _ => return Err(std::io::ErrorKind::InvalidData.into()),
                    }
                }
                changed = logins.changed(), if watching && session.waiting_for_ticket() => {
                    watching = changed.is_ok();
                    // Diagnostic: a game login was accepted while this session waits; the log
                    // right after says whether its ticket matched.
                    if session.ticket.as_deref().is_some_and(|t| service.passports.account(t, Instant::now()).is_none()) {
                        tracing::info!("messenger ticket did not match the accepted game login; values omitted");
                    }
                }
            }
            if session.launcher_login(&service.passports, Instant::now()) {
                tracing::info!("messenger logged in by the launcher ticket; values omitted");
                outbox
                    .send(messenger_reply_event().encode())
                    .await
                    .map_err(|_| std::io::Error::from(std::io::ErrorKind::BrokenPipe))?;
            }
            let me = session.account.as_ref().map(|a| a.nexon_sn);
            match (session.online, joined, me) {
                (true, None, Some(sn)) => {
                    joined = Some((sn, service.hub.join(sn, outbox.clone(), context.clone())));
                    service.presence(sn).await;
                }
                (false, Some((sn, id)), _) => {
                    joined = None;
                    if service.hub.leave(sn, id) {
                        service.presence(sn).await;
                        if let Some(pool) = service.pool.as_ref() {
                            service.chat_left(pool, None, sn).await;
                        }
                    }
                }
                _ => {}
            }
        }
    }
    .await;
    reader.abort();
    if let Some((sn, id)) = joined
        && service.hub.leave(sn, id)
    {
        service.presence(sn).await;
        if let Some(pool) = service.pool.as_ref() {
            service.chat_left(pool, None, sn).await;
        }
    }
    drop(outbox);
    let _ = writer.await;
    result
}

/// Reads tunnel frames until the connection fails; the failure is the last item sent.
async fn read_frames(
    mut read: tokio::net::tcp::OwnedReadHalf,
    frames: tokio::sync::mpsc::Sender<std::io::Result<Frame>>,
) {
    use tokio::io::AsyncReadExt;
    loop {
        let frame = async {
            let mut len = [0u8; 4];
            tokio::time::timeout(IDLE, read.read_exact(&mut len))
                .await
                .map_err(|_| std::io::ErrorKind::TimedOut)??;
            let len = u32::from_le_bytes(len) as usize;
            if len == 0 || len > MAX_FRAME {
                return Err(std::io::ErrorKind::InvalidData.into());
            }
            let mut payload = vec![0u8; len];
            tokio::time::timeout(FRAME, read.read_exact(&mut payload))
                .await
                .map_err(|_| std::io::ErrorKind::TimedOut)??;
            Frame::decode(&payload).ok_or_else(|| std::io::ErrorKind::InvalidData.into())
        }
        .await;
        let failed = frame.is_err();
        if frames.send(frame).await.is_err() || failed {
            break;
        }
    }
}

/// What the engine of one connection reveals: its game code (the GetGameServerName argument)
/// and virtual id. Events about friends carry them; the engine drops those that do not match.
#[derive(Default)]
pub struct Context {
    pub game_code: std::sync::atomic::AtomicU32,
    pub virtual_id: std::sync::atomic::AtomicU32,
}
impl Context {
    fn pair(&self) -> (u32, u32) {
        use std::sync::atomic::Ordering::Relaxed;
        (self.game_code.load(Relaxed), self.virtual_id.load(Relaxed))
    }
}

/// The game server name GetGameServerName returns; friend names carry it as "[name]".
pub const SERVER_NAME: &str = "Vindictus";
/// The name of the default category (0).
pub const DEFAULT_CATEGORY: &str = "Amigos";
/// ConfirmNewFriend code that accepts (others refuse) [I, docs/messenger-protocol.md].
const CONFIRM_ACCEPT: u8 = 1;

type Error = super::messenger_friends::FriendError;

/// The messenger with its database and online connections.
pub struct Service {
    pub passports: std::sync::Arc<Passports>,
    pub pool: Option<sqlx::PgPool>,
    pub hub: MessengerHub,
    chats: Mutex<Chats>,
}

/// The list name of an account: "[server]" + its character (or login).
pub fn display(p: &super::messenger_friends::Profile) -> String {
    let name = if p.character.is_empty() {
        &p.login
    } else {
        &p.character
    };
    format!("[{SERVER_NAME}]{name}")
}

fn ok_with(results: &crate::protocol::nm::Writer) -> Answer {
    Answer {
        ok: true,
        envelope: crate::protocol::nm::reply(true, results),
        events: Vec::new(),
    }
}

/// The virtual-user calls of an online session (engine RE, `docs/messenger-protocol.md` §2.6):
/// LoginVirtual keeps the character's virtual id (the owner id of every friend key and event
/// the game accepts) and asks the game to refresh (event 0x1003 with 2), which runs
/// GetMyVirtualUserList and then GetFriendList for the entry with that id; LogoutVirtual
/// clears it. None: not a virtual-user call, or the session is not logged in.
fn virtual_user(
    s: &mut Session,
    context: &Context,
    code: u32,
    call: Option<&crate::protocol::nm::Call<'_>>,
) -> Option<Answer> {
    use crate::protocol::nm;
    use std::sync::atomic::Ordering::Relaxed;
    if !s.online {
        return None;
    }
    match code {
        code::LOGIN_VIRTUAL => {
            // wstr(0x40) "[server]Name", u32 0, u32 virtual id, wstr(0x40).
            let mut f = call?.fields.clone();
            let (Ok(name), Ok(_), Ok(id)) = (f.wstring(), f.u32(), f.u32()) else {
                return Some(answer(false));
            };
            if id == 0 || name.chars().count() > 0x3f {
                return Some(answer(false));
            }
            context.virtual_id.store(id, Relaxed);
            s.virtual_name = Some(name);
            tracing::info!("messenger virtual user logged in; values omitted");
            let mut refresh = nm::Writer::default();
            refresh.u32(2);
            Some(Answer {
                ok: true,
                envelope: nm::reply(true, &nm::Writer::default()),
                events: vec![(0, code::EVENT_REFRESH, nm::event(&refresh))],
            })
        }
        code::LOGOUT_VIRTUAL => {
            context.virtual_id.store(0, Relaxed);
            s.virtual_name = None;
            Some(answer(true))
        }
        code::GET_MY_VIRTUAL_USER_LIST => {
            // u32 game code: the engine's (EnvironmentMatrix), which the friend keys carry.
            if let Some(game_code) = call.and_then(|c| c.fields.clone().u32().ok()) {
                context.game_code.store(game_code, Relaxed);
            }
            let (game_code, id) = context.pair();
            let mut results = nm::Writer::default();
            match (&s.virtual_name, id) {
                (Some(name), id) if id != 0 => {
                    results.u32(1);
                    nm::objects::virtual_user(&mut results, game_code, id, name);
                }
                _ => {
                    results.u32(0);
                }
            }
            Some(ok_with(&results))
        }
        _ => None,
    }
}

/// Event Refresh {2} for the game window (target 0).
fn refresh_event() -> (u32, u32, Vec<u8>) {
    let mut w = crate::protocol::nm::Writer::default();
    w.u32(2);
    (0, code::EVENT_REFRESH, crate::protocol::nm::event(&w))
}

/// The IDCode of an account on the wire: its NexonSN's 32 bits. NexonSNs are negative for
/// many accounts; `unsigned_abs` sent another number, so a friend removed, blocked or
/// confirmed from that side named an account that does not exist (relato 09/11).
fn id_code(nexon_sn: i32) -> u64 {
    u64::from(nexon_sn.cast_unsigned())
}

/// The account an IDCode (or a request serial) names.
fn account_of(id_code: u64) -> Result<i32, Error> {
    u32::try_from(id_code)
        .map(u32::cast_signed)
        .map_err(|_| Error::Refused)
}

/// A friend entry as `owner` (game code, virtual id) sees it.
fn view<'a>(
    p: &'a super::messenger_friends::Profile,
    name: &'a str,
    memo: &'a str,
    online: bool,
    owner: (u32, u32),
) -> crate::protocol::nm::objects::FriendView<'a> {
    use crate::protocol::nm::objects::{FriendKey, FriendView, User};
    let id_code = id_code(p.nexon_sn);
    FriendView {
        user: User {
            login: &p.login,
            id_code,
            nickname: &p.character,
            online,
        },
        key: FriendKey {
            id_code,
            owner,
            friend: (owner.0, 0),
        },
        display: name,
        memo,
    }
}

impl Service {
    pub fn new(passports: std::sync::Arc<Passports>, pool: Option<sqlx::PgPool>) -> Self {
        Self {
            passports,
            pool,
            hub: MessengerHub::default(),
            chats: Mutex::default(),
        }
    }

    /// One call: the friend functions with the database, the rest by `handle`.
    pub async fn call(
        &self,
        s: &mut Session,
        context: &Context,
        code: u32,
        envelope: &[u8],
    ) -> Answer {
        use crate::protocol::nm;
        let body = nm::open(envelope).ok();
        let call = body.as_deref().and_then(|b| nm::call(b).ok());
        if code == code::GET_GAME_SHORT_NAME {
            let mut results = nm::Writer::default();
            results.wstring(SHORT_NAME, 0x7f);
            return ok_with(&results);
        }
        if code == code::GET_GAME_SERVER_NAME {
            if let Some(mut c) = call {
                let game_code = c.fields.u32().unwrap_or(c.argument);
                context
                    .game_code
                    .store(game_code, std::sync::atomic::Ordering::Relaxed);
            }
            let mut results = nm::Writer::default();
            results.wstring(SERVER_NAME, 0x7f);
            return ok_with(&results);
        }
        if let Some(answer) = virtual_user(s, context, code, call.as_ref()) {
            return answer;
        }
        let me = s.account.as_ref().filter(|_| s.online).map(|a| a.nexon_sn);
        let (Some(pool), Some(me)) = (self.pool.as_ref(), me) else {
            return handle(s, &self.passports, code, envelope, Instant::now());
        };
        let Some(mut c) = call else {
            return handle(s, &self.passports, code, envelope, Instant::now());
        };
        let outcome = match code {
            code::GET_MY_INFO => self.my_info(pool, me).await,
            code::GET_FRIEND_LIST => self.friend_list(pool, me, context).await,
            code::REQUEST_NEW_FRIEND => self.request(pool, me, &mut c.fields).await,
            code::CONFIRM_NEW_FRIEND => self.confirm(pool, me, &mut c.fields).await,
            code::BLOCK_FRIEND
            | code::ADD_FRIEND_TO_CATEGORY
            | code::DELETE_FRIEND_FROM_CATEGORY
            | code::MOVE_FRIEND_CATEGORY
            | code::ADD_CATEGORY
            | code::DELETE_CATEGORY
            | code::CHANGE_CATEGORY_NAME => self.edit(pool, me, code, &mut c.fields).await,
            code::REQUEST_CHAT_SESSION_EX
            | code::GS_REGISTER_CALLBACK
            | code::GS_WANT_CLOSE
            | code::GS_GET_SESSION_INFO
            | code::GS_GET_MEMBER_LIST
            | code::CS_SEND_CHAT_MESSAGE => self.chat_call(pool, me, context, code, &mut c).await,
            _ => return handle(s, &self.passports, code, envelope, Instant::now()),
        };
        outcome.unwrap_or_else(|_| {
            tracing::info!(code, "messenger call refused; values omitted");
            answer(false)
        })
    }

    async fn my_info(&self, pool: &sqlx::PgPool, me: i32) -> Result<Answer, Error> {
        use crate::protocol::nm::{Writer, objects};
        let p = super::messenger_friends::profile(pool, me)
            .await?
            .ok_or(Error::Refused)?;
        let mut results = Writer::default();
        let user = objects::User {
            login: &p.login,
            id_code: id_code(me),
            nickname: &p.character,
            online: true,
        };
        objects::real_user(&mut results, &user);
        results.u64(0).u64(0).u32(0).u32(0).wstring("", 0xfff);
        Ok(ok_with(&results))
    }

    /// The categories (0 first) with their friends and an empty flat list; requests waiting for
    /// an answer follow as RequestNewFriend events. NMMainManager (0x4235e900) merges the flat
    /// list (as category 0) and every category's members into one list without removing
    /// repeats, so a friend in both showed twice (relato 09/11).
    async fn friend_list(
        &self,
        pool: &sqlx::PgPool,
        me: i32,
        context: &Context,
    ) -> Result<Answer, Error> {
        use super::messenger_friends::{self as db, State};
        use crate::protocol::nm::{self, Writer, objects};
        let mine = context.pair();
        let categories = db::categories(pool, me).await?;
        let all = db::friends(pool, me).await?;
        let shown: Vec<_> = all.iter().filter(|f| f.state == State::Friend).collect();
        let names: Vec<String> = shown.iter().map(|f| display(&f.profile)).collect();
        let online: Vec<bool> = shown
            .iter()
            .map(|f| self.hub.is_online(f.profile.nexon_sn))
            .collect();
        let in_category = |id: i32| -> Vec<objects::FriendView<'_>> {
            (0..shown.len())
                .filter(|&i| shown[i].category_id == id)
                .map(|i| {
                    view(
                        &shown[i].profile,
                        &names[i],
                        &shown[i].memo,
                        online[i],
                        mine,
                    )
                })
                .collect()
        };
        let mut results = Writer::default();
        results.u32(categories.len() as u32 + 1);
        objects::category(&mut results, 0, DEFAULT_CATEGORY, &in_category(0));
        for c in &categories {
            objects::category(&mut results, c.id as u32, &c.name, &in_category(c.id));
        }
        results.u32(0);
        let mut a = ok_with(&results);
        for f in all.iter().filter(|f| f.state == State::Waiting) {
            let request = objects::Request {
                serial: f.profile.nexon_sn.cast_unsigned(),
                peer: display(&f.profile),
                from: mine,
                to: mine,
                ..objects::Request::default()
            };
            let mut fields = Writer::default();
            request.write(&mut fields);
            a.events
                .push((0, code::EVENT_REQUEST_NEW_FRIEND, nm::event(&fields)));
        }
        Ok(a)
    }

    async fn request(
        &self,
        pool: &sqlx::PgPool,
        me: i32,
        fields: &mut crate::protocol::nm::Reader<'_>,
    ) -> Result<Answer, Error> {
        use super::messenger_friends::{self as db, Requested};
        use crate::protocol::nm::{self, objects::Request};
        let call = Request::read(fields).map_err(|_| {
            tracing::info!("messenger friend request refused: call not decoded; values omitted");
            Error::Refused
        })?;
        let prefix = format!("[{SERVER_NAME}]");
        let prefixed = call.peer.starts_with(&prefix);
        let name = call.peer.strip_prefix(&prefix).unwrap_or(&call.peer);
        let target = db::find(pool, name).await?.ok_or_else(|| {
            tracing::info!(
                prefixed,
                name_chars = name.chars().count(),
                "messenger friend request refused: target not found; values omitted"
            );
            Error::Refused
        })?;
        let requested = db::request(pool, me, target).await.inspect_err(|_| {
            tracing::info!(
                same_account = me == target,
                "messenger friend request refused by the friendship state; values omitted"
            );
        })?;
        match requested {
            Requested::Sent => {
                let from = db::profile(pool, me).await?.ok_or(Error::Refused)?;
                let peer = display(&from);
                self.hub
                    .send_with(target, 0, code::EVENT_REQUEST_NEW_FRIEND, |pair| {
                        let request = Request {
                            serial: me.cast_unsigned(),
                            peer: peer.clone(),
                            from: pair,
                            to: pair,
                            message: call.message.clone(),
                            ..Request::default()
                        };
                        let mut w = nm::Writer::default();
                        request.write(&mut w);
                        nm::event(&w)
                    });
            }
            Requested::Accepted => self.friendship_changed(pool, me, target).await?,
        }
        Ok(answer(true))
    }

    async fn confirm(
        &self,
        pool: &sqlx::PgPool,
        me: i32,
        fields: &mut crate::protocol::nm::Reader<'_>,
    ) -> Result<Answer, Error> {
        let serial = fields.u32().map_err(|_| Error::Refused)?;
        let accept = fields.u8().map_err(|_| Error::Refused)? == CONFIRM_ACCEPT;
        let other = serial.cast_signed();
        super::messenger_friends::confirm(pool, me, other, accept).await?;
        if accept {
            self.friendship_changed(pool, me, other).await?;
        }
        Ok(answer(true))
    }

    /// Block, category membership and category edits. The game changes nothing on screen by
    /// itself (HeroesMessenger 0x386dc540 only returns the bool): event Refresh {2} makes it
    /// reload the list, here for the caller and, when the friendship ends or is blocked, for
    /// the other account too.
    async fn edit(
        &self,
        pool: &sqlx::PgPool,
        me: i32,
        code: u32,
        f: &mut crate::protocol::nm::Reader<'_>,
    ) -> Result<Answer, Error> {
        use super::messenger_friends as db;
        use crate::protocol::nm::{NmError, Reader, objects::FriendKey};
        fn bad(_: NmError) -> Error {
            Error::Refused
        }
        fn friend(f: &mut Reader<'_>) -> Result<i32, Error> {
            let key = FriendKey::read(f).map_err(bad)?;
            account_of(key.id_code)
        }
        fn category(f: &mut Reader<'_>) -> Result<i32, Error> {
            i32::try_from(f.u32().map_err(bad)?).map_err(|_| Error::Refused)
        }
        match code {
            code::BLOCK_FRIEND => {
                let other = friend(f)?;
                let block = f.u8().unwrap_or(1) != 0;
                db::block(pool, me, other, block).await?;
                self.refresh(other);
            }
            code::ADD_FRIEND_TO_CATEGORY => {
                let other = friend(f)?;
                db::move_friend(pool, me, other, category(f)?).await?;
            }
            code::DELETE_FRIEND_FROM_CATEGORY => {
                // A friend belongs to one category: leaving it ends the friendship.
                let other = friend(f)?;
                db::remove(pool, me, other).await?;
                self.refresh(other);
            }
            code::MOVE_FRIEND_CATEGORY => {
                let other = friend(f)?;
                category(f)?;
                db::move_friend(pool, me, other, category(f)?).await?;
            }
            code::ADD_CATEGORY => {
                f.u32().map_err(bad)?;
                f.u32().map_err(bad)?;
                let name = f.wstring().map_err(bad)?;
                db::add_category(pool, me, &name).await?;
            }
            code::DELETE_CATEGORY => db::delete_category(pool, me, category(f)?).await?,
            _ => {
                let id = category(f)?;
                let name = f.wstring().map_err(bad)?;
                db::rename_category(pool, me, id, &name).await?;
            }
        }
        let mut a = answer(true);
        a.events.push(refresh_event());
        Ok(a)
    }

    /// Event Refresh {2} to every game connection of an account: the game reloads its
    /// virtual user and friend list (HeroesMessenger slot 5).
    fn refresh(&self, nexon_sn: i32) {
        self.hub
            .send_with(nexon_sn, 0, code::EVENT_REFRESH, |_| refresh_event().2);
    }

    /// FriendInfoChanged 0x1010 to `to` about `about`, online as the hub sees it (`listed`
    /// false sends it offline, the closest the protocol has to a removal).
    async fn send_friend(
        &self,
        pool: &sqlx::PgPool,
        to: i32,
        about: i32,
        listed: bool,
    ) -> Result<(), Error> {
        use crate::protocol::nm::{self, Writer, objects};
        if !self.hub.is_online(to) {
            return Ok(());
        }
        let Some(p) = super::messenger_friends::profile(pool, about).await? else {
            return Ok(());
        };
        let online = listed && self.hub.is_online(about);
        let name = display(&p);
        self.hub
            .send_with(to, 0, code::EVENT_FRIEND_INFO_CHANGED, |pair| {
                let mut w = Writer::default();
                objects::friend(&mut w, &view(&p, &name, "", online, pair));
                w.u8(0);
                nm::event(&w)
            });
        Ok(())
    }

    /// A friendship began: both lists reload (a FriendInfoChanged would also show the game's
    /// "friend logged in" notice).
    async fn friendship_changed(&self, _pool: &sqlx::PgPool, a: i32, b: i32) -> Result<(), Error> {
        self.refresh(a);
        self.refresh(b);
        Ok(())
    }

    /// An account came online or went offline: its friends online hear it (the single point
    /// of presence).
    pub async fn presence(&self, me: i32) {
        use super::messenger_friends::{self as db, State};
        let Some(pool) = self.pool.as_ref() else {
            return;
        };
        let Ok(friends) = db::friends(pool, me).await else {
            return;
        };
        for f in friends.iter().filter(|f| f.state == State::Friend) {
            if self
                .send_friend(pool, f.profile.nexon_sn, me, true)
                .await
                .is_err()
            {
                tracing::info!("messenger presence not sent; values omitted");
            }
        }
    }
}

/// Open chat sessions (B5 MS4; docs/messenger-protocol.md §2.5). The engine only opens 1:1
/// sessions with a friend (RequestChatSessionEx 0xa00b).
#[derive(Default)]
pub struct Chats {
    next: u32,
    sessions: HashMap<u32, Chat>,
}
struct Chat {
    members: Vec<i32>,
    registered: Vec<i32>,
}
/// Open sessions on the server.
const MAX_CHATS: usize = 4096;
/// Open sessions per account.
const MAX_CHATS_PER_ACCOUNT: usize = 32;
/// Chat text kept (CNMChatMessage text is char[0x400]).
const MAX_CHAT_TEXT: usize = 0x3ff;
/// The game short name (GetGameShortName 0x800f); chat senders are "name@short name".
pub const SHORT_NAME: &str = "Vindictus";

impl Chats {
    fn open(&mut self, a: i32, b: i32) -> Option<u32> {
        let mine = self
            .sessions
            .values()
            .filter(|c| c.members.contains(&a))
            .count();
        if self.sessions.len() >= MAX_CHATS || mine >= MAX_CHATS_PER_ACCOUNT {
            return None;
        }
        self.next = self.next.wrapping_add(1).max(1);
        while self.sessions.contains_key(&self.next) {
            self.next = self.next.wrapping_add(1).max(1);
        }
        self.sessions.insert(
            self.next,
            Chat {
                members: vec![a, b],
                registered: Vec::new(),
            },
        );
        Some(self.next)
    }
    fn members(&self, key: u32, me: i32) -> Option<Vec<i32>> {
        self.sessions
            .get(&key)
            .filter(|c| c.members.contains(&me))
            .map(|c| c.members.clone())
    }
    /// Marks a member's window registered; the members when all have registered.
    fn register(&mut self, key: u32, me: i32) -> Option<Vec<i32>> {
        let chat = self
            .sessions
            .get_mut(&key)
            .filter(|c| c.members.contains(&me))?;
        if !chat.registered.contains(&me) {
            chat.registered.push(me);
        }
        (chat.registered.len() == chat.members.len()).then(|| chat.members.clone())
    }
    /// Removes a member from one session (or all with None): (key, members left) per session.
    fn leave(&mut self, key: Option<u32>, me: i32) -> Vec<(u32, Vec<i32>)> {
        let mut left = Vec::new();
        for (k, chat) in self.sessions.iter_mut() {
            if key.is_some_and(|key| key != *k) || !chat.members.contains(&me) {
                continue;
            }
            chat.members.retain(|m| *m != me);
            chat.registered.retain(|m| *m != me);
            left.push((*k, chat.members.clone()));
        }
        self.sessions.retain(|_, c| !c.members.is_empty());
        left
    }
}

impl Service {
    fn chats(&self) -> std::sync::MutexGuard<'_, Chats> {
        self.chats.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Session members as objects, built for the receiving connection's (game code, virtual id).
    async fn chat_members(
        &self,
        pool: &sqlx::PgPool,
        members: &[i32],
    ) -> Result<Vec<super::messenger_friends::Profile>, Error> {
        let mut profiles = super::messenger_friends::profiles(pool, members).await?;
        profiles.sort_by_key(|p| members.iter().position(|m| *m == p.nexon_sn));
        Ok(profiles)
    }

    fn write_members(
        w: &mut crate::protocol::nm::Writer,
        profiles: &[super::messenger_friends::Profile],
        pair: (u32, u32),
        hub: &MessengerHub,
    ) {
        use crate::protocol::nm::objects;
        w.u32(profiles.len() as u32);
        for p in profiles {
            let name = if p.character.is_empty() {
                &p.login
            } else {
                &p.character
            };
            objects::member(
                w,
                &objects::Member {
                    id_code: id_code(p.nexon_sn),
                    login: &p.login,
                    nickname: &p.character,
                    pair,
                    display: name,
                    online: hub.is_online(p.nexon_sn),
                },
            );
        }
    }

    /// The chat calls of a logged-in account.
    async fn chat_call(
        &self,
        pool: &sqlx::PgPool,
        me: i32,
        context: &Context,
        code: u32,
        call: &mut crate::protocol::nm::Call<'_>,
    ) -> Result<Answer, Error> {
        use super::messenger_friends::{self as db, State};
        use crate::protocol::nm::{self, Writer, objects};
        let key = call.argument;
        match code {
            code::REQUEST_CHAT_SESSION_EX => {
                let friend =
                    objects::FriendKey::read(&mut call.fields).map_err(|_| Error::Refused)?;
                let friend = account_of(friend.id_code)?;
                if db::state(pool, me, friend).await? != Some(State::Friend)
                    || !self.hub.is_online(friend)
                {
                    return Err(Error::Refused);
                }
                let key = self.chats().open(me, friend).ok_or(Error::Refused)?;
                let profiles = self.chat_members(pool, &[me, friend]).await?;
                let hub = &self.hub;
                let created = |pair| {
                    let mut w = Writer::default();
                    w.u32(key);
                    objects::session_info(&mut w, key, pair);
                    Self::write_members(&mut w, &profiles, pair, hub);
                    w.u8(0).u8(0);
                    nm::event(&w)
                };
                hub.send_with(friend, 0, code::EVENT_GS_SESSION_CREATED, created);
                let mut results = Writer::default();
                results.u32(key).u32(key);
                let mut a = ok_with(&results);
                // The requester's engine keeps nothing from the reply (it passes a null key
                // pointer, engine 0x42359f00): its session also starts from SessionCreated, sent
                // after the reply (Whisper relato 10/11; messenger-protocol.md §2.5).
                a.events
                    .push((0, code::EVENT_GS_SESSION_CREATED, created(context.pair())));
                Ok(a)
            }
            code::GS_REGISTER_CALLBACK => {
                let all = self.chats().register(key, me);
                if let Some(members) = all {
                    let profiles = self.chat_members(pool, &members).await?;
                    let hub = &self.hub;
                    for m in &members {
                        hub.send_with(*m, key, code::EVENT_GS_SESSION_ESTABLISHED, |pair| {
                            let mut w = Writer::default();
                            w.u32(key);
                            objects::session_info(&mut w, key, pair);
                            Self::write_members(&mut w, &profiles, pair, hub);
                            w.u8(0);
                            nm::event(&w)
                        });
                    }
                }
                Ok(answer(self.chats().members(key, me).is_some()))
            }
            code::GS_GET_SESSION_INFO | code::GS_GET_MEMBER_LIST => {
                let members = self.chats().members(key, me).ok_or(Error::Refused)?;
                let profiles = self.chat_members(pool, &members).await?;
                let mut results = Writer::default();
                if code == code::GS_GET_SESSION_INFO {
                    objects::session_info(&mut results, key, context.pair());
                }
                Self::write_members(&mut results, &profiles, context.pair(), &self.hub);
                Ok(ok_with(&results))
            }
            code::GS_WANT_CLOSE => {
                self.chat_left(pool, Some(key), me).await;
                let mut results = Writer::default();
                results.u8(0);
                Ok(ok_with(&results))
            }
            _ => {
                let message =
                    objects::ChatMessage::read(&mut call.fields).map_err(|_| Error::Refused)?;
                let members = self.chats().members(key, me).ok_or(Error::Refused)?;
                let me_profile = db::profile(pool, me).await?.ok_or(Error::Refused)?;
                let name = if me_profile.character.is_empty() {
                    &me_profile.login
                } else {
                    &me_profile.character
                };
                let sender = format!("{name}@{SHORT_NAME}");
                let text: String = message.text.chars().take(MAX_CHAT_TEXT).collect();
                for m in members.iter().filter(|m| **m != me) {
                    self.hub
                        .send_with(*m, key, code::EVENT_CS_CHAT_MESSAGE_RECEIVED, |pair| {
                            let mut w = Writer::default();
                            w.u32(key);
                            objects::ChatMessage {
                                game_code: pair.0,
                                sender: sender.clone(),
                                text: text.clone(),
                            }
                            .write(&mut w);
                            w.u8(0);
                            nm::event(&w)
                        });
                }
                Ok(answer(true))
            }
        }
    }

    /// A member leaves one session (or all of them when its last connection closes): the others
    /// get MemberLeaved 0xa007.
    pub async fn chat_left(&self, pool: &sqlx::PgPool, key: Option<u32>, me: i32) {
        use crate::protocol::nm::{self, Writer, objects};
        let left = self.chats().leave(key, me);
        if left.is_empty() {
            return;
        }
        let Ok(Some(p)) = super::messenger_friends::profile(pool, me).await else {
            return;
        };
        let name = if p.character.is_empty() {
            p.login.clone()
        } else {
            p.character.clone()
        };
        for (key, members) in left {
            for m in members {
                self.hub
                    .send_with(m, key, code::EVENT_GS_MEMBER_LEAVED, |pair| {
                        let mut w = Writer::default();
                        w.u32(key);
                        objects::member(
                            &mut w,
                            &objects::Member {
                                id_code: id_code(me),
                                login: &p.login,
                                nickname: &p.character,
                                pair,
                                display: &name,
                                online: false,
                            },
                        );
                        nm::event(&w)
                    });
            }
        }
    }
}

#[cfg(test)]
mod chat_tests {
    use super::*;

    #[test]
    fn chats_open_register_and_leave() {
        let mut c = Chats::default();
        let key = c.open(1, 2).unwrap();
        assert_eq!(c.members(key, 1), Some(vec![1, 2]));
        assert_eq!(c.members(key, 3), None);
        assert_eq!(c.register(key, 1), None);
        assert_eq!(c.register(key, 3), None);
        assert_eq!(c.register(key, 2), Some(vec![1, 2]));
        let other = c.open(1, 3).unwrap();
        assert_ne!(key, other);
        assert_eq!(c.leave(Some(key), 2), vec![(key, vec![1])]);
        let mut all = c.leave(None, 1);
        all.sort();
        assert_eq!(all, vec![(key, vec![]), (other, vec![3])]);
        assert_eq!(c.members(key, 1), None);
        for _ in 0..MAX_CHATS_PER_ACCOUNT {
            c.open(5, 6).unwrap();
        }
        assert_eq!(c.open(5, 7), None);
    }
}

#[cfg(test)]
mod listener_tests {
    use super::*;
    use tokio::io::{AsyncReadExt, AsyncWriteExt};

    #[tokio::test]
    async fn a_call_frame_gets_its_reply_frame() {
        let listener = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
        let address = listener.local_addr().unwrap();
        let service = Service::new(std::sync::Arc::new(Passports::default()), None);
        let server = tokio::spawn(serve(listener, std::sync::Arc::new(service)));
        let mut stream = tokio::net::TcpStream::connect(address).await.unwrap();
        let call = Frame::Call {
            seq: 5,
            code: code::INITIALIZE,
            envelope: Vec::new(),
        }
        .encode();
        stream.write_all(&call).await.unwrap();
        let mut len = [0u8; 4];
        stream.read_exact(&mut len).await.unwrap();
        let mut payload = vec![0u8; u32::from_le_bytes(len) as usize];
        stream.read_exact(&mut payload).await.unwrap();
        let Some(Frame::Reply { seq, ok, .. }) = Frame::decode(&payload) else {
            panic!("expected a reply");
        };
        assert_eq!((seq, ok), (5, true));
        stream.write_all(&[0, 0, 0, 0]).await.unwrap();
        assert_eq!(stream.read(&mut len).await.unwrap(), 0);
        server.abort();
    }

    #[tokio::test]
    async fn the_game_login_wakes_a_tunnel_waiting_with_its_ticket() {
        let listener = tokio::net::TcpListener::bind("127.0.0.1:0").await.unwrap();
        let address = listener.local_addr().unwrap();
        let passports = std::sync::Arc::new(Passports::default());
        let service = Service::new(passports.clone(), None);
        let server = tokio::spawn(serve(listener, std::sync::Arc::new(service)));
        let mut stream = tokio::net::TcpStream::connect(address).await.unwrap();
        stream
            .write_all(&Frame::Ticket("lt0abc".to_owned()).encode())
            .await
            .unwrap();
        // The ticket frame has no reply; a call after it still gets its own.
        stream
            .write_all(
                &Frame::Call {
                    seq: 1,
                    code: code::INITIALIZE,
                    envelope: Vec::new(),
                }
                .encode(),
            )
            .await
            .unwrap();
        let mut len = [0u8; 4];
        stream.read_exact(&mut len).await.unwrap();
        let mut payload = vec![0u8; u32::from_le_bytes(len) as usize];
        stream.read_exact(&mut payload).await.unwrap();
        assert!(matches!(
            Frame::decode(&payload),
            Some(Frame::Reply {
                seq: 1,
                ok: true,
                ..
            })
        ));
        passports.remember(
            "lt0abc",
            Account {
                nexon_sn: 31,
                nexon_id: "owner".to_owned(),
            },
            Instant::now(),
        );
        tokio::time::timeout(Duration::from_secs(5), stream.read_exact(&mut len))
            .await
            .unwrap()
            .unwrap();
        let mut payload = vec![0u8; u32::from_le_bytes(len) as usize];
        stream.read_exact(&mut payload).await.unwrap();
        assert!(matches!(
            Frame::decode(&payload),
            Some(Frame::Event {
                target: 0,
                code: code::EVENT_MESSENGER_REPLY,
                ..
            })
        ));
        server.abort();
    }
}

/// Frames queued per connection before further events to it are dropped.
const OUTBOX: usize = 256;

/// The online messenger connections per account: the single point through which a change seen
/// by other players (presence, requests, friend changes, chat) reaches them.
#[derive(Default)]
pub struct MessengerHub {
    online: Mutex<HashMap<i32, Vec<Connection>>>,
    next: std::sync::atomic::AtomicU64,
}
struct Connection {
    id: u64,
    outbox: tokio::sync::mpsc::Sender<Vec<u8>>,
    context: std::sync::Arc<Context>,
}
impl MessengerHub {
    /// A connection of `nexon_sn` came online; the returned id removes it again.
    pub fn join(
        &self,
        nexon_sn: i32,
        outbox: tokio::sync::mpsc::Sender<Vec<u8>>,
        context: std::sync::Arc<Context>,
    ) -> u64 {
        let id = self.next.fetch_add(1, std::sync::atomic::Ordering::Relaxed);
        let mut online = self.online.lock().unwrap_or_else(PoisonError::into_inner);
        online.entry(nexon_sn).or_default().push(Connection {
            id,
            outbox,
            context,
        });
        id
    }
    /// Removes a connection; true when the account has no other connection left.
    pub fn leave(&self, nexon_sn: i32, id: u64) -> bool {
        let mut online = self.online.lock().unwrap_or_else(PoisonError::into_inner);
        let Some(list) = online.get_mut(&nexon_sn) else {
            return false;
        };
        list.retain(|c| c.id != id);
        if list.is_empty() {
            online.remove(&nexon_sn);
            true
        } else {
            false
        }
    }
    pub fn is_online(&self, nexon_sn: i32) -> bool {
        let online = self.online.lock().unwrap_or_else(PoisonError::into_inner);
        online.contains_key(&nexon_sn)
    }
    /// Pushes an event to a callback target (0 = the game window, else a chat session key) of
    /// every connection of an account, built with that connection's (game code, virtual id); a
    /// full outbox drops it. The lock is released before `build` runs: builders may ask the hub
    /// again (chat members' presence), and the std mutex is not reentrant (Whisper relato 10/11).
    pub fn send_with(
        &self,
        nexon_sn: i32,
        target: u32,
        code: u32,
        build: impl Fn((u32, u32)) -> Vec<u8>,
    ) {
        let targets: Vec<_> = {
            let online = self.online.lock().unwrap_or_else(PoisonError::into_inner);
            online
                .get(&nexon_sn)
                .into_iter()
                .flatten()
                .map(|c| (c.outbox.clone(), c.context.clone()))
                .collect()
        };
        for (outbox, context) in targets {
            let envelope = build(context.pair());
            let frame = Frame::Event {
                target,
                code,
                envelope,
            }
            .encode();
            let _ = outbox.try_send(frame);
        }
    }
}
