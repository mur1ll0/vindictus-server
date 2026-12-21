use serde_json::Value;
use vindictus_server::protocol::{
    DEFAULT_MAX_BODY,
    goddess_protection::{self as wire, Kind, Message},
};

fn bytes(v: &Value) -> Vec<u8> {
    v.as_array()
        .unwrap()
        .iter()
        .map(|v| v.as_u64().unwrap() as u8)
        .collect()
}

fn kind(name: &str) -> Kind {
    match name {
        "request_goddess_protection" => Kind::RequestGoddessProtection,
        "direct_purchase_cash_shop_item" => Kind::DirectPurchaseCashShopItem,
        "direct_purchase_cash_shop_item_result" => Kind::DirectPurchaseCashShopItemResult,
        _ => panic!("unknown fixture type"),
    }
}

/// System.Object's GUID: the envelope of a null unregistered message.
const NULL_OBJECT: u128 = 0x81c5fe01_027c_3e1c_98d5_da9c9862aa21;

/// The fields the oracle captured, as the Rust message reads them.
fn fields(m: &Message) -> Value {
    match m {
        Message::RequestGoddessProtection(r) => serde_json::json!({ "ItemClass": r.item_class }),
        Message::DirectPurchaseCashShopItem(p) => {
            serde_json::json!({ "ProductNo": p.product_no, "cashType": p.cash_type })
        }
        Message::DirectPurchaseCashShopItemResult(r) => {
            serde_json::json!({ "Result": r.result, "Reason": r.reason })
        }
    }
}

#[test]
fn framework_goddess_protection_messages_match_x86_x64() {
    let fixture: Value = serde_json::from_str(include_str!(
        "fixtures/framework-goddess-protection-wire.json"
    ))
    .unwrap();
    assert_eq!(fixture["original_services_executed"], false);
    let profiles = fixture["profiles"].as_array().unwrap();
    assert_eq!(profiles[0]["wire_cases"], profiles[1]["wire_cases"]);
    let cases = profiles[0]["wire_cases"].as_array().unwrap();
    assert_eq!(cases.len(), 48);
    for (n, case) in cases.iter().enumerate() {
        let kind = kind(case["kind"].as_str().unwrap());
        let typed = bytes(&case["typed_body"]);
        let body = bytes(&case["body"]);
        let category = case["category"].as_i64().unwrap() as i32;
        if case["mode"] == "registered-typed" {
            assert_eq!(category, kind.category(), "case {n}");
        }
        let decoded = wire::decode(kind, &typed, DEFAULT_MAX_BODY)
            .unwrap_or_else(|e| panic!("case {n} {:?}: {e:?}", case["kind"]));
        assert_eq!(decoded.is_none(), case["fields"].is_null(), "case {n}");
        assert_eq!(
            &*wire::encode(kind, decoded.as_ref(), DEFAULT_MAX_BODY).unwrap(),
            typed.as_slice(),
            "case {n}"
        );
        if let Some(m) = &decoded {
            assert_eq!(fields(m), case["fields"], "case {n}");
            // The server sends the registered category with the typed body.
            assert_eq!(
                wire::packet(m, DEFAULT_MAX_BODY).unwrap(),
                (kind.category(), typed.clone()),
                "case {n}"
            );
        }
        // A null message sent generically carries System.Object's GUID, not the type's.
        if category == 0
            && body.get(..16) == Some(uuid::Uuid::from_u128(NULL_OBJECT).as_bytes().as_slice())
        {
            assert_eq!(
                (&body[16..], case["is_null"].as_bool()),
                (&[0u8][..], Some(true)),
                "case {n}"
            );
            continue;
        }
        if Kind::INGRESS.contains(&kind) {
            // Every form the client may use: the registered category or the GUID envelope.
            assert_eq!(wire::ingress_kind(category, &body), Some(kind), "case {n}");
            let message = if category == 0 { &body } else { &typed };
            assert_eq!(
                wire::decode_ingress(kind, category, message, DEFAULT_MAX_BODY).unwrap(),
                decoded,
                "case {n}"
            );
        } else {
            assert_eq!(wire::ingress_kind(category, &body), None, "case {n}");
        }
    }
}

#[test]
fn the_logged_envelope_of_the_operator_run_is_recognized() {
    // 2026-12-21 03:45: category 0 with the GUIDs of 251 and 252 ("message has no implemented handler").
    let mut request = Kind::RequestGoddessProtection.type_id().as_bytes().to_vec();
    request.extend([1, 17]);
    request.extend(b"cash_revive_solo");
    assert_eq!(
        wire::ingress_kind(0, &request),
        Some(Kind::RequestGoddessProtection)
    );
    let decoded = wire::decode_ingress(
        Kind::RequestGoddessProtection,
        0,
        &request,
        DEFAULT_MAX_BODY,
    )
    .unwrap();
    assert_eq!(
        decoded,
        Some(Message::RequestGoddessProtection(wire::Request {
            item_class: Some("cash_revive_solo".into())
        }))
    );
    let mut purchase = Kind::DirectPurchaseCashShopItem
        .type_id()
        .as_bytes()
        .to_vec();
    purchase.extend([1, 0, 0, 0, 7, 0, 0, 0, 0]);
    assert_eq!(
        wire::ingress_kind(0, &purchase),
        Some(Kind::DirectPurchaseCashShopItem)
    );
    assert_eq!(
        wire::decode_ingress(
            Kind::DirectPurchaseCashShopItem,
            0,
            &purchase,
            DEFAULT_MAX_BODY
        )
        .unwrap(),
        Some(Message::DirectPurchaseCashShopItem(wire::Purchase {
            product_no: 7,
            cash_type: 0
        }))
    );
}
