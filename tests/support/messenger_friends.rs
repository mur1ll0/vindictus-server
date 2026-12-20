use super::{cleanup_game_pool, isolated_game_pool};
use vindictus_server::infrastructure::messenger_friends::{self as db, Requested, State};

#[tokio::test]
#[ignore = "requires disposable PostgreSQL"]
async fn messenger_friends_request_confirm_block_and_categories() {
    let (a, p, s) = isolated_game_pool().await;
    sqlx::query("INSERT INTO game_users(id,name,next_character_sn) VALUES(11,'alpha',0),(12,'Beta',0),(13,'gamma',0)")
        .execute(&p)
        .await
        .unwrap();
    assert_eq!(db::find(&p, "BETA").await.unwrap(), Some(12));
    assert_eq!(db::find(&p, "nobody").await.unwrap(), None);
    let beta = db::profile(&p, 12).await.unwrap().unwrap();
    assert_eq!((beta.login.as_str(), beta.character.as_str()), ("Beta", ""));

    // Request, refusal of a repeat, acceptance.
    assert_eq!(db::request(&p, 11, 12).await.unwrap(), Requested::Sent);
    assert!(db::request(&p, 11, 12).await.is_err());
    assert!(db::request(&p, 11, 11).await.is_err());
    assert_eq!(db::state(&p, 12, 11).await.unwrap(), Some(State::Waiting));
    assert!(db::confirm(&p, 11, 12, true).await.is_err());
    db::confirm(&p, 12, 11, true).await.unwrap();
    assert_eq!(db::state(&p, 11, 12).await.unwrap(), Some(State::Friend));
    assert_eq!(db::friends(&p, 12).await.unwrap()[0].profile.login, "alpha");

    // A refused request leaves nothing; crossing requests accept.
    db::request(&p, 13, 11).await.unwrap();
    db::confirm(&p, 11, 13, false).await.unwrap();
    assert_eq!(db::state(&p, 13, 11).await.unwrap(), None);
    db::request(&p, 13, 12).await.unwrap();
    assert_eq!(db::request(&p, 12, 13).await.unwrap(), Requested::Accepted);
    assert_eq!(db::state(&p, 13, 12).await.unwrap(), Some(State::Friend));

    // Block: only the blocker's row; the blocked cannot ask again.
    db::block(&p, 12, 13, true).await.unwrap();
    assert_eq!(db::state(&p, 12, 13).await.unwrap(), Some(State::Blocked));
    assert_eq!(db::state(&p, 13, 12).await.unwrap(), None);
    assert!(db::request(&p, 13, 12).await.is_err());
    db::block(&p, 12, 13, false).await.unwrap();
    assert_eq!(db::state(&p, 12, 13).await.unwrap(), None);

    // Categories and moves.
    let c = db::add_category(&p, 11, "  Guilda  ").await.unwrap();
    assert_eq!(c, 1);
    assert!(db::add_category(&p, 11, "   ").await.is_err());
    db::rename_category(&p, 11, c, "Raid").await.unwrap();
    db::move_friend(&p, 11, 12, c).await.unwrap();
    assert!(db::move_friend(&p, 11, 12, 9).await.is_err());
    assert_eq!(db::friends(&p, 11).await.unwrap()[0].category_id, c);
    db::delete_category(&p, 11, c).await.unwrap();
    assert_eq!(db::categories(&p, 11).await.unwrap(), vec![]);
    assert_eq!(db::friends(&p, 11).await.unwrap()[0].category_id, 0);
    assert!(db::remove(&p, 11, 12).await.unwrap());
    assert_eq!(db::state(&p, 12, 11).await.unwrap(), None);
    cleanup_game_pool(a, p, s).await;
}

/// The event code of an encoded hub frame.
fn event_code(frame: &[u8]) -> u32 {
    use vindictus_server::infrastructure::messenger::Frame;
    match Frame::decode(&frame[4..]) {
        Some(Frame::Event { code, .. }) => code,
        _ => panic!("not an event frame"),
    }
}

#[tokio::test]
#[ignore = "requires disposable PostgreSQL"]
async fn messenger_whisper_opens_the_session_on_both_sides() {
    use std::sync::{Arc, atomic::Ordering};
    use vindictus_server::infrastructure::messenger::{
        Account, Context, Passports, Service, Session, code,
    };
    use vindictus_server::protocol::nm;
    let (a, p, s) = isolated_game_pool().await;
    sqlx::query(
        "INSERT INTO game_users(id,name,next_character_sn) VALUES(11,'alpha',0),(12,'Beta',0)",
    )
    .execute(&p)
    .await
    .unwrap();
    db::request(&p, 11, 12).await.unwrap();
    db::confirm(&p, 12, 11, true).await.unwrap();
    let service = Service::new(Arc::new(Passports::default()), Some(p.clone()));
    let game = 0x0300_200b;
    let online = |sn: i32, name: &str| {
        let context = Arc::new(Context::default());
        context.game_code.store(game, Ordering::Relaxed);
        let (outbox, queued) = tokio::sync::mpsc::channel(16);
        service.hub.join(sn, outbox, context.clone());
        let session = Session {
            account: Some(Account {
                nexon_sn: sn,
                nexon_id: name.into(),
            }),
            online: true,
            ..Session::default()
        };
        (session, context, queued)
    };
    let (mut alpha, alpha_context, mut alpha_events) = online(11, "alpha");
    let (mut beta, beta_context, mut beta_events) = online(12, "Beta");
    let envelope = |fields: &nm::Writer| {
        let mut body = nm::Writer::default();
        body.object(nm::FUNC, 1, fields);
        nm::seal_v1(&body.bytes, 7)
    };

    // Alpha clicks Whisper on Beta: RequestChatSessionEx(callArg 0, FriendKey).
    let mut request = nm::Writer::default();
    request.u32(0);
    nm::objects::FriendKey {
        id_code: 12,
        owner: (game, 0),
        friend: (game, 0),
    }
    .write(&mut request);
    let asked = service
        .call(
            &mut alpha,
            &alpha_context,
            code::REQUEST_CHAT_SESSION_EX,
            &envelope(&request),
        )
        .await;
    assert!(asked.ok);
    // Both get SessionCreated: the requester after its reply (its engine keeps no key), the
    // friend on its game window.
    assert_eq!(asked.events.len(), 1);
    assert_eq!(
        (asked.events[0].0, asked.events[0].1),
        (0, code::EVENT_GS_SESSION_CREATED)
    );
    assert_eq!(
        event_code(&beta_events.try_recv().unwrap()),
        code::EVENT_GS_SESSION_CREATED
    );
    assert!(alpha_events.try_recv().is_err());

    // Each session window registers (callArg key = 1); Established goes out once both did.
    let register = || {
        let mut w = nm::Writer::default();
        w.u32(1).u32(0x1234).u32(0x8001);
        envelope(&w)
    };
    assert!(
        service
            .call(
                &mut beta,
                &beta_context,
                code::GS_REGISTER_CALLBACK,
                &register()
            )
            .await
            .ok
    );
    assert!(alpha_events.try_recv().is_err() && beta_events.try_recv().is_err());
    assert!(
        service
            .call(
                &mut alpha,
                &alpha_context,
                code::GS_REGISTER_CALLBACK,
                &register()
            )
            .await
            .ok
    );
    assert_eq!(
        event_code(&alpha_events.try_recv().unwrap()),
        code::EVENT_GS_SESSION_ESTABLISHED
    );
    assert_eq!(
        event_code(&beta_events.try_recv().unwrap()),
        code::EVENT_GS_SESSION_ESTABLISHED
    );

    // A message from Alpha reaches Beta's session.
    let mut chat = nm::Writer::default();
    chat.u32(1);
    nm::objects::ChatMessage {
        game_code: 0,
        sender: "alpha@Vindictus".into(),
        text: "oi".into(),
    }
    .write(&mut chat);
    assert!(
        service
            .call(
                &mut alpha,
                &alpha_context,
                code::CS_SEND_CHAT_MESSAGE,
                &envelope(&chat)
            )
            .await
            .ok
    );
    assert_eq!(
        event_code(&beta_events.try_recv().unwrap()),
        code::EVENT_CS_CHAT_MESSAGE_RECEIVED
    );
    assert!(alpha_events.try_recv().is_err());
    cleanup_game_pool(a, p, s).await;
}
