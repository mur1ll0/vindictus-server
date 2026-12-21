//! Goddess's Grace and the direct cash purchase inside a battle, recovered from the Framework
//! serializer (ServiceCore.EndPointNetwork): RequestGoddessProtection (251, ItemClass: the
//! BattleServiceProxy's UseInventoryItemInQuest of an owned revive item),
//! DirectPurchaseCashShopItem (252, ProductNo and cashType: CashShopServiceProxy buys the product
//! and uses it in the quest) and its result (253, Result and the DirectPurchaseItemFailReason enum,
//! an Int32 on the wire). The client sends the GUID envelope (category 0); the server answers with
//! the registered category.
use super::{
    inventory::{Wire, object},
    wire::{PayloadError, Reader, Writer},
};
use thiserror::Error;
use uuid::Uuid;
use zeroize::{Zeroize, Zeroizing};

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Kind {
    RequestGoddessProtection,
    DirectPurchaseCashShopItem,
    DirectPurchaseCashShopItemResult,
}
impl Kind {
    /// Messages the client sends.
    pub const INGRESS: [Kind; 2] = [
        Kind::RequestGoddessProtection,
        Kind::DirectPurchaseCashShopItem,
    ];
    pub const fn category(self) -> i32 {
        match self {
            Self::RequestGoddessProtection => 251,
            Self::DirectPurchaseCashShopItem => 252,
            Self::DirectPurchaseCashShopItemResult => 253,
        }
    }
    pub const fn type_id(self) -> Uuid {
        Uuid::from_u128(match self {
            Self::RequestGoddessProtection => 0x7d0484cf_10a6_30ab_b281_4572db100ec0,
            Self::DirectPurchaseCashShopItem => 0xd4508712_4d42_395d_9e83_7b168b79f55d,
            Self::DirectPurchaseCashShopItemResult => 0x0460ce89_d423_379f_9dbb_970bda070dd0,
        })
    }
}

#[derive(Debug, Error, PartialEq, Eq)]
pub enum GoddessProtectionWireError {
    #[error(transparent)]
    Payload(#[from] PayloadError),
    #[error("message does not match its kind")]
    Kind,
    #[error("unsupported goddess protection message category/type")]
    Type,
}

/// RequestGoddessProtectionMessage: ItemClass.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Request {
    pub item_class: Option<String>,
}
object!(Request { item_class });

/// DirectPurchaseCashShopItemMessage: ProductNo, cashType (1 credit, 2 Tir coins, else cash).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Purchase {
    pub product_no: i32,
    pub cash_type: i32,
}
object!(Purchase {
    product_no,
    cash_type
});

/// DirectPurchaseCashShopItemResultMessage.DirectPurchaseItemFailReason.
pub mod fail_reason {
    pub const EMPTY: i32 = 0;
    pub const BEGIN_PURCHASE_ITEM_FAIL: i32 = 1;
    pub const END_PURCHASE_ITEM_FAIL: i32 = 2;
    pub const GIVE_ITEM_FAIL: i32 = 3;
    pub const USE_INVENTORY_ITEM_IN_QUEST_FAIL: i32 = 4;
    pub const UNKNOWN: i32 = 5;
}

/// DirectPurchaseCashShopItemResultMessage: Result, Reason.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct PurchaseResult {
    pub result: bool,
    pub reason: i32,
}
object!(PurchaseResult { result, reason });

#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Message {
    RequestGoddessProtection(Request),
    DirectPurchaseCashShopItem(Purchase),
    DirectPurchaseCashShopItemResult(PurchaseResult),
}
impl Message {
    pub const fn kind(&self) -> Kind {
        match self {
            Self::RequestGoddessProtection(_) => Kind::RequestGoddessProtection,
            Self::DirectPurchaseCashShopItem(_) => Kind::DirectPurchaseCashShopItem,
            Self::DirectPurchaseCashShopItemResult(_) => Kind::DirectPurchaseCashShopItemResult,
        }
    }
}

pub fn encode(
    kind: Kind,
    message: Option<&Message>,
    max_body: usize,
) -> Result<Zeroizing<Vec<u8>>, GoddessProtectionWireError> {
    let mut w = Writer {
        bytes: Vec::new(),
        limit: max_body,
    };
    let result = (|| -> Result<(), GoddessProtectionWireError> {
        let Some(m) = message else {
            w.append(&[0])?;
            return Ok(());
        };
        if kind != m.kind() {
            return Err(GoddessProtectionWireError::Kind);
        }
        w.append(&[1])?;
        match m {
            Message::RequestGoddessProtection(v) => v.write(&mut w)?,
            Message::DirectPurchaseCashShopItem(v) => v.write(&mut w)?,
            Message::DirectPurchaseCashShopItemResult(v) => v.write(&mut w)?,
        }
        Ok(())
    })();
    match result {
        Ok(()) => Ok(Zeroizing::new(w.bytes)),
        Err(e) => {
            w.bytes.zeroize();
            Err(e)
        }
    }
}

/// The packet the server sends: the registered category and the typed body.
pub fn packet(
    message: &Message,
    max_body: usize,
) -> Result<(i32, Vec<u8>), GoddessProtectionWireError> {
    let kind = message.kind();
    Ok((
        kind.category(),
        encode(kind, Some(message), max_body)?.to_vec(),
    ))
}

/// Strict decode: the whole body must be consumed (encoder round trips and fixtures).
pub fn decode(
    kind: Kind,
    body: &[u8],
    max_body: usize,
) -> Result<Option<Message>, GoddessProtectionWireError> {
    decode_body(kind, body, max_body, true)
}

fn decode_body(
    kind: Kind,
    body: &[u8],
    max_body: usize,
    strict: bool,
) -> Result<Option<Message>, GoddessProtectionWireError> {
    if body.len() > max_body {
        return Err(PayloadError::TooLarge.into());
    }
    let mut r = Reader { remaining: body };
    let result = if r.byte()? == 0 {
        None
    } else {
        let r = &mut r;
        Some(match kind {
            Kind::RequestGoddessProtection => Message::RequestGoddessProtection(Wire::read(r)?),
            Kind::DirectPurchaseCashShopItem => Message::DirectPurchaseCashShopItem(Wire::read(r)?),
            Kind::DirectPurchaseCashShopItemResult => {
                Message::DirectPurchaseCashShopItemResult(Wire::read(r)?)
            }
        })
    };
    if strict && !r.remaining.is_empty() {
        return Err(PayloadError::TrailingBytes.into());
    }
    Ok(result)
}

/// The kind of an ingress body: the registered category, or category 0 with the type's GUID.
pub fn ingress_kind(category: i32, body: &[u8]) -> Option<Kind> {
    Kind::INGRESS.into_iter().find(|k| {
        category == k.category()
            || (category == 0 && body.get(..16) == Some(k.type_id().as_bytes().as_slice()))
    })
}

/// Either form; trailing bytes are ignored as SerializeReader.FromBinary does.
pub fn decode_ingress(
    kind: Kind,
    category: i32,
    body: &[u8],
    max_body: usize,
) -> Result<Option<Message>, GoddessProtectionWireError> {
    if category == kind.category() {
        return decode_body(kind, body, max_body, false);
    }
    if category == 0 && body.len() <= max_body && body.get(..16) == Some(kind.type_id().as_bytes())
    {
        return decode_body(kind, &body[16..], max_body.saturating_sub(16), false);
    }
    Err(GoddessProtectionWireError::Type)
}
