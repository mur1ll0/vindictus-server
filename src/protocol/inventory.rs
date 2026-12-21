//! Bounded inventory snapshot codec recovered from the Framework serializer.
//! No storage reads or item mutations.
use super::{
    encode_integer,
    wire::{PayloadError, Reader, Writer},
};
use thiserror::Error;
use uuid::Uuid;
use zeroize::{Zeroize, Zeroizing};
const MAX_ROWS: usize = 4096;
/// Lists the server writes (the cash shop product array holds every cash-tab class);
/// client input keeps MAX_ROWS.
const MAX_WRITE_ROWS: usize = 65536;
const MOVE_TYPE_ID: u128 = 0x7c957f24_e8d7_338f_a93c_97bc6903f320;
#[derive(Clone, Copy, PartialEq, Eq)]
pub enum Kind {
    QueryInventory,
    InventoryInfo,
    UpdateInventoryInfo,
    ItemFail,
    MoveInventoryItem,
    EquipBundle,
    QuickSlotInfo,
    QueryAp,
    Ap,
    UseInventoryItem,
    UseInventoryItemOk,
    QuerySkillList,
    SkillList,
    LearnSkill,
    SkillCompletion,
    QueryCharacterCommonInfo,
    /// QueryCharacterViewInfoMessage (a player's menu, Character Info).
    QueryCharacterViewInfo,
    LearnNewSkill,
    LearnNewSkillResult,
    QueryNpcList,
    NpcList,
    QueryNpcTalk,
    NpcTalk,
    SelectButton,
    ExecuteNpcServerCommand,
    SetStoryLineStatus,
    StoryLines,
    BuyItem,
    BuyItemResult,
    QueryShopItemInfo,
    SellItem,
    DestroyItem,
    DestroySlotItem,
    QueryBuybackList,
    BuybackListResult,
    RepairItem,
    UpdateStoryGuide,
    StoryVariables,
    QueryQuestProgress,
    QuestProgress,
    UpdateTitle,
    HideCostume,
    TitleList,
    EnhanceItem,
    EnhanceItemResult,
    QueryRestoreItemList,
    RestoreItemList,
    EnchantItem,
    EnchantItemResult,
    ManufactureInfo,
    ManufactureCraft,
    RequestItemCombination,
    ItemCombinationResult,
    RequestPartChanging,
    RequestBraceletCombination,
    RequestGemstoneRollback,
    BraceletCombinationResult,
    DecomposeItem,
    DecomposeItemResult,
    ManufactureLevelUp,
    UnequippablePartsInfo,
    MaxDurabilityRepairItem,
    UpdateStorageInfo,
    SkillEnhanceSessionStart,
    SkillEnhanceSessionEnd,
    SkillEnhanceUseErg,
    SkillEnhanceUseErgResult,
    SkillEnhance,
    SkillEnhanceResult,
    SkillEnhanceChanged,
    SkillEnhanceUseDurability,
    SkillEnhanceRestoreDurability,
    RandomItemRewardList,
    RequestCraft,
    QueryCashShopProductList,
    CashShopCategoryList,
    CashShopProductList,
    QueryCashShopBalance,
    CashShopBalance,
    QueryCashShopInventory,
    CashShopInventory,
    QueryCashShopItemPickUp,
    QueryCashShopPurchaseItem,
    CashShopFail,
    WishListSelect,
    WishListSelectResponse,
    WishListInsert,
    WishListInsertResponse,
    WishListDelete,
    WishListDeleteResponse,
    BeautyShopCustomize,
    RequestSecuredOperation,
    SecuredOperation,
    UseExtraStorage,
    StatusEffectUpdated,
    RequestSortInventory,
    HotSpringRequestInfo,
    HotSpringRequestInfoResult,
    HotSpringRequestInfoResultChannel,
    HotSpringAddPotion,
    HotSpringAddPotionResult,
    HotSpringRequestPotionEffect,
}
impl Kind {
    pub const fn category(self) -> i32 {
        match self {
            Self::QueryInventory => 529,
            Self::InventoryInfo => 468,
            Self::UpdateInventoryInfo => 617,
            Self::ItemFail => 358,
            Self::MoveInventoryItem => 502,
            Self::EquipBundle => 456,
            Self::QuickSlotInfo => 551,
            Self::QueryAp => 526,
            Self::Ap => 229,
            Self::UseInventoryItem => 629,
            Self::UseInventoryItemOk => 627,
            Self::QuerySkillList => 540,
            Self::SkillList => 583,
            Self::LearnSkill => 475,
            Self::SkillCompletion => 582,
            Self::QueryCharacterCommonInfo => 527,
            Self::QueryCharacterViewInfo => 422,
            Self::LearnNewSkill => 340,
            Self::LearnNewSkillResult => 341,
            Self::QueryNpcList => 533,
            Self::NpcList => 507,
            Self::QueryNpcTalk => 534,
            Self::NpcTalk => 508,
            Self::SelectButton => 564,
            Self::ExecuteNpcServerCommand => 459,
            Self::SetStoryLineStatus => 574,
            Self::StoryLines => 598,
            Self::BuyItem => 234,
            Self::BuyItemResult => 235,
            Self::QueryShopItemInfo => 167,
            Self::SellItem => 566,
            Self::DestroyItem => 453,
            Self::DestroySlotItem => 454,
            Self::QueryBuybackList => 293,
            Self::BuybackListResult => 294,
            Self::RepairItem => 424,
            Self::UpdateStoryGuide => 622,
            Self::StoryVariables => 599,
            Self::QueryQuestProgress => 535,
            Self::QuestProgress => 546,
            Self::UpdateTitle => 191,
            Self::HideCostume => 414,
            Self::TitleList => 610,
            Self::EnhanceItem => 354,
            Self::EnhanceItemResult => 355,
            Self::QueryRestoreItemList => 152,
            Self::RestoreItemList => 154,
            Self::EnchantItem => 352,
            Self::EnchantItemResult => 353,
            Self::ManufactureInfo => 359,
            Self::ManufactureCraft => 360,
            Self::RequestItemCombination => 30,
            Self::ItemCombinationResult => 32,
            Self::RequestPartChanging => 31,
            Self::RequestBraceletCombination => 33,
            Self::RequestGemstoneRollback => 34,
            Self::BraceletCombinationResult => 27,
            Self::DecomposeItem => 64,
            Self::DecomposeItemResult => 65,
            Self::ManufactureLevelUp => 361,
            Self::UnequippablePartsInfo => 614,
            Self::MaxDurabilityRepairItem => 342,
            Self::UpdateStorageInfo => 620,
            Self::SkillEnhanceSessionStart => 173,
            Self::SkillEnhanceSessionEnd => 174,
            Self::SkillEnhanceUseErg => 175,
            Self::SkillEnhanceUseErgResult => 176,
            Self::SkillEnhance => 177,
            Self::SkillEnhanceResult => 178,
            Self::SkillEnhanceChanged => 172,
            Self::SkillEnhanceUseDurability => 179,
            Self::SkillEnhanceRestoreDurability => 180,
            Self::RandomItemRewardList => 381,
            Self::RequestCraft => 558,
            Self::QueryCashShopProductList => 242,
            Self::CashShopCategoryList => 244,
            Self::CashShopProductList => 243,
            Self::QueryCashShopBalance => 238,
            Self::CashShopBalance => 239,
            Self::QueryCashShopInventory => 240,
            Self::CashShopInventory => 241,
            Self::QueryCashShopItemPickUp => 247,
            Self::QueryCashShopPurchaseItem => 248,
            Self::CashShopFail => 250,
            Self::WishListSelect => 213,
            Self::WishListSelectResponse => 214,
            Self::WishListInsert => 212,
            Self::WishListInsertResponse => 211,
            Self::WishListDelete => 209,
            Self::WishListDeleteResponse => 210,
            Self::BeautyShopCustomize => 233,
            Self::RequestSecuredOperation => 298,
            Self::SecuredOperation => 299,
            Self::UseExtraStorage => 626,
            Self::StatusEffectUpdated => 596,
            Self::RequestSortInventory => 401,
            Self::HotSpringRequestInfo => 20,
            Self::HotSpringRequestInfoResult => 22,
            Self::HotSpringRequestInfoResultChannel => 23,
            Self::HotSpringAddPotion => 24,
            Self::HotSpringAddPotionResult => 25,
            Self::HotSpringRequestPotionEffect => 26,
        }
    }
    pub const fn type_id(self) -> Uuid {
        Uuid::from_u128(match self {
            Self::QueryInventory => 0xefe95078_ef7e_34eb_82e1_2daf3280a576,
            Self::InventoryInfo => 0xbdc965b5_aca1_3b62_b222_279e96683d93,
            Self::UpdateInventoryInfo => 0xabacd3bc_1a84_3570_a62c_f1b0007675fb,
            Self::ItemFail => 0x2f756b90_8fba_38b8_bcb2_a51f0f132502,
            Self::MoveInventoryItem => MOVE_TYPE_ID,
            Self::EquipBundle => 0x6652c42f_bf01_3da0_9415_f390b085e456,
            Self::QuickSlotInfo => 0xedc4290e_196c_3f17_903f_d0f3317e47d9,
            Self::QueryAp => 0xf061ae98_f5c8_333d_82ca_3b217e268120,
            Self::Ap => 0x3d59ac68_6b3c_3f92_968e_b569b973f065,
            Self::UseInventoryItem => 0xc182cb18_7469_3390_a0e7_8eba31d6e45d,
            Self::UseInventoryItemOk => 0x451d459f_bb17_325c_bb10_d608f03f4c3f,
            Self::QuerySkillList => 0x860e6484_d1b5_34a9_9412_70807bbbf79c,
            Self::SkillList => 0xdd3b94a9_64da_381a_b2e7_0fad58835746,
            Self::LearnSkill => 0x3ec00564_95e3_3507_b9dc_a5a185215b19,
            Self::SkillCompletion => 0x2b5614fc_8830_3aec_a03f_c33c270de9f1,
            Self::QueryCharacterCommonInfo => 0xc9cda3f6_8b67_3c69_ba31_ba2fe827fd7b,
            Self::QueryCharacterViewInfo => 0x3c4bbf32_f36d_31b1_9ce8_613fbd61b313,
            Self::LearnNewSkill => 0x7fbd47e1_96a3_3472_9e71_f36d90f7294f,
            Self::LearnNewSkillResult => 0x0430910f_e20e_3736_850d_b619e836f14f,
            Self::QueryNpcList => 0x6d029dfe_89e5_32d0_aa79_27d298e3b87c,
            Self::NpcList => 0x35be098a_89fe_3185_a8f3_1cf91f5c07c1,
            Self::QueryNpcTalk => 0x986c6c40_c9b6_3aed_9303_0b5679aa8f53,
            Self::NpcTalk => 0x859ce7b4_cfd1_3695_9a73_b5c094d7085e,
            Self::SelectButton => 0xd5dda62d_44c1_3c6a_8906_72164e564921,
            Self::ExecuteNpcServerCommand => 0x048fdbb2_e452_3c5f_b0b2_cfc80994e365,
            Self::SetStoryLineStatus => 0x92e441fa_adce_304e_aeb2_a77fb76d2900,
            Self::StoryLines => 0x5498b052_d119_30e2_8224_1e2b990d4ef8,
            Self::BuyItem => 0x2f52e151_33c1_34dc_bd6e_9535c35ab918,
            Self::BuyItemResult => 0x64a08bdf_6762_3be2_9f6f_c7ff64a2b4a3,
            Self::QueryShopItemInfo => 0x4088bd54_bc81_3398_8386_61bdaf5917c1,
            Self::SellItem => 0x62669042_85a8_354c_9cab_ccae3c2becae,
            Self::DestroyItem => 0x3a0bd929_1610_3d12_9230_c15ff1d6156e,
            Self::DestroySlotItem => 0x3a94b5d8_d39e_3b2f_919e_fc7675997cc0,
            Self::QueryBuybackList => 0x2271100a_effc_3693_b75d_165507d49b79,
            Self::BuybackListResult => 0x88ce410b_fcb7_3794_ab5f_9cb25771ce3d,
            Self::RepairItem => 0xb83c8562_c97c_343c_b421_d3cdada26774,
            Self::UpdateStoryGuide => 0x4f661234_1161_3db9_8127_877ed7807435,
            Self::StoryVariables => 0xde76b127_f09d_369a_8008_26af3e5c8383,
            Self::QueryQuestProgress => 0x5b634b00_c047_339e_a4fe_b0ef8e3b9a2e,
            Self::QuestProgress => 0xc229a0f5_4eda_3bbc_a4be_61f3aad3f82b,
            Self::UpdateTitle => 0xbb01bf3c_8194_3f94_9480_4bf20654b7b3,
            Self::HideCostume => 0x80e685d2_1ace_3cf5_90aa_7fda984d169d,
            Self::TitleList => 0xe537b12b_c3c8_3ae2_816e_df0465b4883b,
            Self::EnhanceItem => 0x04804f38_5cec_31f6_885a_cc0fc33628eb,
            Self::EnhanceItemResult => 0x1726cb88_3409_3a2b_8923_56e0250aab6a,
            Self::QueryRestoreItemList => 0xa91b7337_2cad_3eae_8175_e1763f2413ee,
            Self::RestoreItemList => 0xb80b34de_ba17_3cef_9ae3_577cfd045708,
            Self::EnchantItem => 0xddc9fc48_e5dc_304e_bfd2_8c5fed04f83e,
            Self::EnchantItemResult => 0x0a5b1d79_7e63_32d7_9520_ab7d8bfaa7ed,
            Self::ManufactureInfo => 0x9848342d_cc2f_326e_9b4e_d30c6decd5b5,
            Self::ManufactureCraft => 0x42f64ed3_c84b_3cfb_853b_0dec85cfac07,
            Self::RequestItemCombination => 0x6f5039cc_7b68_3663_a840_7e815d473369,
            Self::ItemCombinationResult => 0xa17b6249_902f_376c_9b9b_8c37a41b6a2d,
            Self::RequestPartChanging => 0xb465a74f_e290_3d36_8e9d_6b5891caa627,
            Self::RequestBraceletCombination => 0x8a3dc6cb_742b_3512_a78b_125d6f6139c0,
            Self::RequestGemstoneRollback => 0x4a3c2168_df45_385a_bb70_e87ddd461f38,
            Self::BraceletCombinationResult => 0xb04ed2b6_4d08_3fbd_9fb7_59ba85f0a481,
            Self::DecomposeItem => 0x29250f9f_cfa7_3c3b_83e8_9d81faa58ede,
            Self::DecomposeItemResult => 0x47016df8_edc2_30cd_8769_78de2991587e,
            Self::ManufactureLevelUp => 0x4b8c26ec_6412_3016_b31e_157b18638117,
            Self::UnequippablePartsInfo => 0xd0ac3a73_85f7_38bb_ba07_68bec5d8ae21,
            Self::MaxDurabilityRepairItem => 0x66ecfcca_c35b_3005_a79c_ad9fc04da573,
            Self::UpdateStorageInfo => 0x8eeec067_48d4_3852_9e5e_6a463040bf0c,
            Self::SkillEnhanceSessionStart => 0xc48535b3_8e5e_3483_899d_0fa1c34cf886,
            Self::SkillEnhanceSessionEnd => 0x7b5daeb1_f892_36a4_92f8_f7f5ab24babe,
            Self::SkillEnhanceUseErg => 0x8a2ad99d_4c45_3e7a_8c27_38c56dc45cda,
            Self::SkillEnhanceUseErgResult => 0x5a41f49f_bf50_3f92_806c_c16778a0d731,
            Self::SkillEnhance => 0x852e561d_1231_3b4e_b53b_d8bec2c34d7e,
            Self::SkillEnhanceResult => 0x8c9bc99c_7e1f_394a_b74e_a12e4b9f4779,
            Self::SkillEnhanceChanged => 0xedfa9396_8cdf_3ccf_811f_7b68c28731a6,
            Self::SkillEnhanceUseDurability => 0x8d429b16_9c2a_37d5_9fef_1b97a60a1980,
            Self::SkillEnhanceRestoreDurability => 0x05ccc728_0129_3695_b7ca_d5978545b1b3,
            Self::RandomItemRewardList => 0x4ee2fd65_d464_3707_b876_3280b7d88f04,
            Self::RequestCraft => 0x7ba36e6f_5935_30d7_b5a6_7bbcda0acce7,
            Self::QueryCashShopProductList => 0xc60512f1_a197_3109_a28b_f89c6003d9fb,
            Self::CashShopCategoryList => 0xd5d8393b_80ea_36fb_a724_0dc9e66c1b32,
            Self::CashShopProductList => 0x43148f51_9ebf_3fb3_a2ff_ceb7fe3503f2,
            Self::QueryCashShopBalance => 0x1979a6ad_f975_3268_9ebf_19875d68756b,
            Self::CashShopBalance => 0xb5b39940_43ec_33ec_aa7b_3f786d4bd5ac,
            Self::QueryCashShopInventory => 0x12671796_6f21_3148_8097_e5f33dd30899,
            Self::CashShopInventory => 0xc99ca6d7_9067_380e_9b93_b9c3cfeab051,
            Self::QueryCashShopItemPickUp => 0xea22129f_5ff5_3a25_934c_764318735384,
            Self::QueryCashShopPurchaseItem => 0x52d58673_c69c_3976_9e4b_b57e2d9adc9e,
            Self::CashShopFail => 0x6a257038_7e65_3370_886d_bb0c30c7e1c8,
            Self::WishListSelect => 0x97389473_f994_3d1d_aaa8_df5138bdffc6,
            Self::WishListSelectResponse => 0x643c7092_008e_3780_9e30_faa5fc68b1b5,
            Self::WishListInsert => 0xa522e7d8_cc68_346c_907a_b11cd6630452,
            Self::WishListInsertResponse => 0xa48093ce_a0b9_3bcd_a52b_6738c45cf30d,
            Self::WishListDelete => 0xc4587129_aa0e_3a5d_a47d_6e17ce2550a7,
            Self::WishListDeleteResponse => 0xa72f021b_568b_3ff6_8400_3c6a64c3c2bc,
            Self::BeautyShopCustomize => 0x31e4e1d4_592f_3f80_b094_27cc6a284f97,
            Self::RequestSecuredOperation => 0xd7b15418_06ce_3d45_8e42_08179db5f5a6,
            Self::SecuredOperation => 0xe4c5c606_88ae_304e_9431_97df6b3c4419,
            Self::UseExtraStorage => 0xe9cd479d_3b6b_3d9e_850e_c228d89b7aa7,
            Self::StatusEffectUpdated => 0x66f872d1_ed92_357d_862e_d6bbc3022c7a,
            Self::RequestSortInventory => 0x984edd04_a6ed_3242_8490_613f3862d0d7,
            Self::HotSpringRequestInfo => 0x7b268fff_460d_3196_ad20_1cd3884c57d4,
            Self::HotSpringRequestInfoResult => 0x97acc617_5f41_3e3a_948d_dd1d6bb89fc9,
            Self::HotSpringRequestInfoResultChannel => 0xffa461f7_ea1f_31ea_8b38_b015b596103c,
            Self::HotSpringAddPotion => 0xf26d5bf9_e232_3b17_98b0_6122c15a518e,
            Self::HotSpringAddPotionResult => 0x10296e17_0877_3515_9f51_ff3cdb908436,
            Self::HotSpringRequestPotionEffect => 0x156a9b52_538c_3ca9_b30d_9ecc5ae1d2bc,
        })
    }
}
#[derive(Debug, Error, PartialEq, Eq)]
pub enum InventoryWireError {
    #[error("inventory message kind mismatch")]
    Kind,
    #[error("unsupported inventory category/type")]
    Type,
    #[error(transparent)]
    Payload(#[from] PayloadError),
}
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Dict<T>(pub Option<Vec<(i32, T)>>);
#[derive(Clone, PartialEq, Eq)]
pub struct Storage {
    pub id: u8,
    pub available: u8,
    pub last_seconds: i32,
    pub name: Option<String>,
    pub tag: i32,
}
#[derive(Clone, PartialEq, Eq)]
pub struct Attribute {
    pub name: Option<String>,
    pub value: Option<String>,
    pub arg: i32,
    pub arg2: i32,
}
#[derive(Clone, PartialEq, Eq)]
pub struct Slot {
    pub id: i64,
    pub class: Option<String>,
    pub count: i32,
    pub tab: i32,
    pub slot: i32,
    pub expireable: bool,
    pub expire_diff: i64,
    pub expire_ticks: i64,
    pub colors: Option<Vec<i32>>,
    pub durability: i32,
    pub maximum: i32,
    pub bonus: i32,
    pub tradable: bool,
    pub expander: Option<String>,
    pub attributes: Option<Vec<Option<Attribute>>>,
    pub prefix: Dict<bool>,
    pub suffix: Dict<bool>,
    pub min_price: i32,
    pub max_price: i32,
    pub avg_price: i32,
    pub min_up_diff: i64,
}
#[derive(Clone, PartialEq, Eq)]
pub struct QuickSlots {
    pub classes: Dict<Option<String>>,
}
#[derive(Clone, PartialEq, Eq)]
pub struct Inventory {
    pub storages: Option<Vec<Option<Storage>>>,
    pub slots: Option<Vec<Option<Slot>>>,
    pub equipment: Dict<i64>,
    pub quick_slots: Option<QuickSlots>,
    pub unequippable: Option<Vec<i32>>,
}
/// ServiceCore HeroesString: Format and Parameters (ICollection<string>).
#[derive(Clone, PartialEq, Eq)]
pub struct HeroesString {
    pub format: Option<String>,
    pub parameters: Option<Vec<Option<String>>>,
}
#[derive(Clone, PartialEq, Eq)]
pub enum Message {
    QueryInventory,
    InventoryInfo(Inventory),
    /// UpdateInventoryInfoMessage.slotInfos.
    UpdateInventoryInfo(Option<Vec<Option<Slot>>>),
    /// ItemFailMessage.Message.
    ItemFail(Option<HeroesString>),
    /// MoveInventoryItemMessage: targetItemID, targetStorage, targetSlot.
    MoveInventoryItem(Move),
    /// EquipBundleMessage: ItemClass ("" clears), QuickSlotID.
    EquipBundle(Bundle),
    /// QuickSlotInfoMessage.info.
    QuickSlotInfo(Option<QuickSlots>),
    /// QueryAPMessage (fieldless).
    QueryAp,
    /// APMessage: field declaration order nextBonusTimeTicks, ap, maxap, apBonusInterval.
    Ap(Ap),
    UseInventoryItem(UseItem),
    /// UseInventoryItemOkMessage.UseItemClass.
    UseInventoryItemOk(Option<String>),
    /// QuerySkillListMessage (fieldless).
    QuerySkillList,
    SkillList(SkillList),
    /// LearnSkillMessage: skillID, ap.
    LearnSkill(SkillAp),
    /// SkillCompletionMessage: SkillID, SkillRank.
    SkillCompletion(SkillAp),
    /// QueryCharacterCommonInfoMessage: QueryID, CID.
    QueryCharacterCommonInfo(CommonQuery),
    /// QueryCharacterViewInfoMessage: QueryID, name.
    QueryCharacterViewInfo(ViewQuery),
    /// LearnNewSkillMessage.SkillID.
    LearnNewSkill(Option<String>),
    /// LearnNewSkillResultMessage.result (LearnNewSkillResult as Int32).
    LearnNewSkillResult(i32),
    /// QueryNpcListMessage (fieldless).
    QueryNpcList,
    /// NpcListMessage.Buildings.
    NpcList(Option<Vec<Option<Building>>>),
    QueryNpcTalk(NpcQuery),
    /// NpcTalkMessage.Content.
    NpcTalk(Option<Vec<Option<TalkEntity>>>),
    /// SelectButtonMessage.ButtonIndex.
    SelectButton(i32),
    /// ExecuteNpcServerCommandMessage (fieldless).
    ExecuteNpcServerCommand,
    SetStoryLineStatus(StoryLineStatus),
    StoryLines(StoryLines),
    BuyItem(BuyItem),
    BuyItemResult(BuyItemResult),
    /// QueryShopItemInfoMessage.ShopID.
    QueryShopItemInfo(Option<String>),
    SellItem(SellItem),
    DestroyItem(DestroyItem),
    /// DestroySlotItemMessage.ItemID.
    DestroySlotItem(i64),
    /// QueryBuybackListMessage (fieldless).
    QueryBuybackList,
    /// BuybackListResultMessage.BuybackList.
    BuybackListResult(Option<Vec<Option<BuybackInfo>>>),
    RepairItem(RepairItem),
    /// UpdateStoryGuideMessage: TargetLandMark, GuideMessage.
    UpdateStoryGuide(StoryGuide),
    /// StoryVariablesMessage.StoryVariables.
    StoryVariables(Option<Vec<Option<StoryVariable>>>),
    QueryQuestProgress,
    /// QuestProgressMessage: QuestProgress, AchievedGoals.
    QuestProgress(QuestProgress),
    /// UpdateTitleMessage.Titles.
    UpdateTitle(Option<Vec<Option<TitleSlot>>>),
    HideCostume(HideCostume),
    /// TitleListMessage: AccountTitles, Titles.
    TitleList(TitleList),
    EnhanceItem(EnhanceItem),
    EnhanceItemResult(EnhanceItemResult),
    QueryRestoreItemList,
    /// RestoreItemListMessage.RestoreItemList.
    RestoreItemList(Option<Vec<Option<RestoreItemInfo>>>),
    EnchantItem(EnchantItem),
    EnchantItemResult(EnchantItemResult),
    ManufactureInfo(ManufactureInfo),
    ManufactureCraft(ManufactureCraft),
    RequestItemCombination(RequestItemCombination),
    ItemCombinationResult(ItemCombinationResult),
    RequestPartChanging(RequestPartChanging),
    RequestBraceletCombination(RequestBraceletCombination),
    /// RequestGemstoneRollbackMessage.BraceletItemID.
    RequestGemstoneRollback(i64),
    BraceletCombinationResult(BraceletCombinationResult),
    /// DecomposeItemMessage: ItemID.
    DecomposeItem(i64),
    DecomposeItemResult(DecomposeItemResult),
    ManufactureLevelUp(ManufactureLevelUp),
    /// UnequippablePartsInfoMessage.Parts (Gear.ToUnequippableParts).
    UnequippablePartsInfo(Option<Vec<i32>>),
    MaxDurabilityRepairItem(MaxDurabilityRepairItem),
    /// UpdateStorageInfoMessage.StorageInfos (ItemStorage.ToStorageInfo).
    UpdateStorageInfo(Option<Vec<Option<Storage>>>),
    SkillEnhanceSessionStart(SkillEnhanceSessionStart),
    /// SkillEnhanceSessionEndMessage.SkillName.
    SkillEnhanceSessionEnd(Option<String>),
    SkillEnhanceUseErg(SkillEnhanceUseErg),
    SkillEnhanceUseErgResult(SkillEnhanceUseErgResult),
    /// SkillEnhanceMessage.AdditionalItemIDs.
    SkillEnhance(Option<Vec<i64>>),
    SkillEnhanceResult(SkillEnhanceResult),
    /// SkillEnhanceChangedMessage.SkillEnhanceChanged.
    SkillEnhanceChanged(super::mission::StrDict<Option<SkillEnhance>>),
    SkillEnhanceUseDurability(SkillEnhanceUseDurability),
    SkillEnhanceRestoreDurability(SkillEnhanceRestoreDurability),
    RandomItemRewardList(RandomItemRewardList),
    /// RequestCraftMessage: ShopID, Order, Count (the BuyItemMessage layout).
    RequestCraft(BuyItem),
    QueryCashShopProductList,
    CashShopCategoryList(Option<Vec<Option<CashShopCategory>>>),
    CashShopProductList(Option<Vec<Option<CashShopProduct>>>),
    QueryCashShopBalance,
    CashShopBalance(CashShopBalance),
    QueryCashShopInventory,
    CashShopInventory(Option<Vec<Option<CashShopInventoryItem>>>),
    QueryCashShopItemPickUp(CashShopPickUp),
    QueryCashShopPurchaseItem(CashShopPurchase),
    CashShopFail(i32),
    WishListSelect(i64),
    WishListSelectResponse(WishListSelectResponse),
    WishListInsert(WishListChange),
    WishListInsertResponse(WishListResponse),
    WishListDelete(WishListChange),
    WishListDeleteResponse(WishListResponse),
    BeautyShopCustomize(BeautyShopCustomize),
    /// RequestSecuredOperationMessage: Operation (SecuredOperationType as Int32).
    RequestSecuredOperation(i32),
    SecuredOperation(SecuredOperation),
    UseExtraStorage(UseExtraStorage),
    StatusEffectUpdated(StatusEffectUpdated),
    /// RequestSortInventoryMessage: StorageNo.
    RequestSortInventory(i32),
    /// HotSpringRequestInfoMessage: Channel, TownID.
    HotSpringRequestInfo(HotSpringRequestInfo),
    /// HotSpringRequestInfoResultMessage: HotSpringPotionEffectInfos, TownID.
    HotSpringRequestInfoResult(HotSpringInfos),
    /// HotSpringRequestInfoResultChannelMessage (the channel broadcast).
    HotSpringRequestInfoResultChannel(HotSpringInfos),
    /// HotSpringAddPotionMessage: Channel, TownID, ItemID.
    HotSpringAddPotion(HotSpringAddPotion),
    /// HotSpringAddPotionResultMessage.
    HotSpringAddPotionResult(HotSpringAddPotionResult),
    /// HotSpringRequestPotionEffectMessage: Channel, TownID, PotionItemClass.
    HotSpringRequestPotionEffect(HotSpringRequestPotionEffect),
}
/// TitleSlotInfo: TitleID, Status (TitleState), TimeStamp, QuestID, GoalProgress,
/// IsExpireable, ExpireDateTime.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct TitleSlot {
    pub title_id: i32,
    pub status: i32,
    pub time_stamp: i64,
    pub quest_id: Option<String>,
    pub goal_progress: Option<Vec<(i32, i32)>>,
    pub is_expireable: bool,
    pub expire_date_time: i64,
}
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct QuestProgress {
    pub progress: Option<Vec<Option<QuestProgressInfo>>>,
    pub achieved_goals: Option<Vec<Option<AchieveGoal>>>,
}
/// QuestProgressInfo fields in declaration order.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct QuestProgressInfo {
    pub id: Option<String>,
    pub progress: i32,
    pub clear_count: i32,
    pub today_quest: bool,
    pub appear_named_monster: bool,
    pub available: bool,
    pub revealed: bool,
    pub max_play_count: i32,
    pub play_count: i32,
    pub clear_times: Option<Vec<Option<ClearTimeElement>>>,
}
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ClearTimeElement {
    pub difficulty: i32,
    pub member_count: i32,
    pub clear_time: i32,
    pub play_rank: i32,
    pub clear_info: i32,
    pub is_old: bool,
}
/// AchieveGoalInfo: ID, Status, ClearCount, RegenedAP, LastClearTimeDiff.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct AchieveGoal {
    pub id: i32,
    pub status: i32,
    pub clear_count: u8,
    pub regened_ap: u8,
    pub last_clear_time_diff: i32,
}
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct StoryGuide {
    pub target: Option<String>,
    pub message: Option<String>,
}
/// StoryVariableInfo: StoryLine, Key, Value.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct StoryVariable {
    pub story_line: Option<String>,
    pub key: Option<String>,
    pub value: i32,
}
/// BuyItemMessage: ShopID, Order, Count.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct BuyItem {
    pub shop_id: Option<String>,
    pub order: i32,
    pub count: i32,
}
/// BuyItemResultMessage in declaration order.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct BuyItemResult {
    pub result: i32,
    pub item_class: Option<String>,
    pub item_count: i32,
    pub price_item_class: Option<String>,
    pub price_item_count: i32,
    pub restriction_order: i32,
    pub restriction_count: i32,
}
/// SellItemMessage: ItemID, Count.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct SellItem {
    pub item_id: i64,
    pub count: i32,
}
/// DestroyItemMessage: ItemClass, Num.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct DestroyItem {
    pub item_class: Option<String>,
    pub num: i32,
}
/// BuybackInfo fields in declaration order.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct BuybackInfo {
    pub shop_id: Option<String>,
    pub order: i32,
    pub item_class: Option<String>,
    pub item_count: i32,
    pub color1: i32,
    pub color2: i32,
    pub color3: i32,
    pub price_item_class: Option<String>,
    pub price_count: i32,
}
/// TitleListMessage: the account's shared titles and the character's titles.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct TitleList {
    pub account: Option<Vec<Option<TitleSlot>>>,
    pub titles: Option<Vec<Option<TitleSlot>>>,
}
/// EnhanceItemMessage: ItemID, Material1, Material2, AdditionalMaterial,
/// IsEventEnhanceAShot.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct EnhanceItem {
    pub item_id: i64,
    pub material1: Option<String>,
    pub material2: Option<String>,
    pub additional_material: Option<String>,
    pub is_event_enhance_a_shot: bool,
}
/// EnhanceItemResultMessage: Result, ItemID, PrevItemClass, EnhancedItemClass and the
/// FailReward dictionary.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct EnhanceItemResult {
    pub result: Option<String>,
    pub item_id: i64,
    pub prev_item_class: Option<String>,
    pub enhanced_item_class: Option<String>,
    pub fail_reward: super::mission::StrDict<i32>,
}
/// EnchantItemMessage: OpenNewSession, TargetItemID, EnchantScrollItemID,
/// IndestructibleScrollItemID, DiceItemClass ("DoEnchant", "CancelEnchant" or a dice).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct EnchantItem {
    pub open_new_session: bool,
    pub target_item_id: i64,
    pub enchant_scroll_item_id: i64,
    pub indestructible_scroll_item_id: i64,
    pub dice_item_class: Option<String>,
}
/// EnchantItemResultMessage: CurrentValue, GoalValue, Result (EnchantItemResult),
/// RolledDice, CurrentSuccessRatio ((int)(ratio × 100f)).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct EnchantItemResult {
    pub current_value: i32,
    pub goal_value: i32,
    pub result: i32,
    pub rolled_dice: Option<String>,
    pub current_success_ratio: i32,
}
/// ManufactureInfoMessage: ExpDictionary, GradeDictionary (ManufactureManager.EXP order)
/// and Recipes.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ManufactureInfo {
    pub exp: super::mission::StrDict<i32>,
    pub grade: super::mission::StrDict<i32>,
    pub recipes: Option<Vec<Option<String>>>,
}
/// ManufactureCraftMessage: RecipeID, PartsIDList (Combine Craft parts).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ManufactureCraft {
    pub recipe_id: Option<String>,
    pub parts_id_list: Option<Vec<i64>>,
}
/// RequestItemCombinationMessage (ServiceCore.EndPointNetwork.Item): combinedEquipItemClass,
/// partsIDList.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct RequestItemCombination {
    pub combined_item_class: Option<String>,
    pub parts_id_list: Option<Vec<i64>>,
}
/// ItemCombinationResultMessage (ServiceCore.EndPointNetwork.Item): ResultCode,
/// ResultMessage (the ItemCombinationResultCode name), ItemClass and Color1..3.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ItemCombinationResult {
    pub result_code: i32,
    pub result_message: Option<String>,
    pub item_class: Option<String>,
    pub color1: i32,
    pub color2: i32,
    pub color3: i32,
}
/// RequestPartChangingMessage (ServiceCore.EndPointNetwork.Item): combinedEquipItemID,
/// targetIndex, partID.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct RequestPartChanging {
    pub combined_item_id: i64,
    pub target_index: i32,
    pub part_id: i64,
}
/// RequestBraceletCombinationMessage (ServiceCore.EndPointNetwork.Item): BreaceletItemID,
/// GemstoneItemID, GemstoneIndex, IsChanging.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct RequestBraceletCombination {
    pub bracelet_item_id: i64,
    pub gemstone_item_id: i64,
    pub gemstone_index: i32,
    pub is_changing: bool,
}
/// BraceletCombinationResultMessage (ServiceCore.EndPointNetwork.Item): BraceletItemID,
/// GemstoneItemID, ResultCode, ResultMessage (the BraceletCombinationResultCode name),
/// PreviousStat and newStat.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct BraceletCombinationResult {
    pub bracelet_item_id: i64,
    pub gemstone_item_id: i64,
    pub result_code: i32,
    pub result_message: Option<String>,
    pub previous_stat: super::mission::StrDict<i32>,
    pub new_stat: super::mission::StrDict<i32>,
}
/// DecomposeItemResultMessage: GiveItemClassList and ResultEXP (DecomposeItemResultEXP as
/// Int32: fail, increase, not_increase, not_increase_already_max, part_extract).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct DecomposeItemResult {
    pub give_item_class_list: Option<Vec<Option<String>>>,
    pub result_exp: i32,
}
/// SkillEnhanceSessionStartMessage: SkillName, SkillEnhanceStoneItemID.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct SkillEnhanceSessionStart {
    pub skill_name: Option<String>,
    pub stone_item_id: i64,
}
/// SkillEnhanceUseErgMessage: ErgItemID, UseCount.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct SkillEnhanceUseErg {
    pub erg_item_id: i64,
    pub use_count: i32,
}
/// SkillEnhanceUseErgResultMessage: Result, CurrentPercentage, MaxPercentage.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct SkillEnhanceUseErgResult {
    pub result: bool,
    pub current: i32,
    pub max: i32,
}
/// SkillEnhanceResultMessage in declaration order.
#[derive(Clone, PartialEq, Eq)]
pub struct SkillEnhanceResult {
    pub skill_name: Option<String>,
    pub stone_item: Option<String>,
    pub success_ratio: i32,
    pub additional_item_classes: Option<Vec<Option<String>>>,
    pub result: bool,
    pub additional_item_destroyed: bool,
    pub stone_protected: bool,
    pub enhances: Option<Vec<Option<SkillEnhance>>>,
}
/// SkillEnhanceUseDurabilityMessage: Slot, UseDurability.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct SkillEnhanceUseDurability {
    pub slot: i32,
    pub use_durability: super::mission::StrDict<i32>,
}
/// SkillEnhanceRestoreDurabilityMessage: EnhanceStoneItemID, UseCount, SkillName.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct SkillEnhanceRestoreDurability {
    pub stone_item_id: i64,
    pub use_count: i32,
    pub skill_name: Option<String>,
}
/// ColoredEquipment: ItemClass and colors.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ColoredEquipment {
    pub item_class: Option<String>,
    pub color1: i32,
    pub color2: i32,
    pub color3: i32,
}
/// CashShopCategoryListElement: CategoryNo, CategoryName, ParentCategoryNo, DisplayNo.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CashShopCategory {
    pub category_no: i32,
    pub category_name: Option<String>,
    pub parent_category_no: i32,
    pub display_no: i32,
}
/// CashShopProductListElement in declaration order (ProductStatus as Int32).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CashShopProduct {
    pub product_no: i32,
    pub product_expire: i16,
    pub product_pieces: i16,
    pub product_id: Option<String>,
    pub product_guid: Option<String>,
    pub payment_type: i32,
    pub product_type: Option<String>,
    pub sale_price: i32,
    pub category_no: i32,
    pub status: i32,
}
/// CashShopInventoryElement (an order of the cash shop inventory).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CashShopInventoryItem {
    pub order_no: i32,
    pub product_no: i32,
    pub item_class: Option<String>,
    pub item_class_ex: Option<String>,
    pub count: i16,
    pub r: Option<String>,
    pub g: Option<String>,
    pub b: Option<String>,
    pub expire: i16,
    pub is_gift: bool,
    pub sender_message: Option<String>,
    pub remain_quantity: i16,
}
/// CashShopBalanceMessage: Balance, Refundless.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CashShopBalance {
    pub balance: i32,
    pub refundless: i32,
}
/// QueryCashShopItemPickUpMessage: OrderNo, ProductNo, Quantity.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CashShopPickUp {
    pub order_no: i32,
    pub product_no: i32,
    pub quantity: i16,
}
/// QueryCashShopPurchaseItemMessage: ProductNo, Quantity, Attribute0-4, IsForCommonInven.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CashShopPurchase {
    pub product_no: i32,
    pub quantity: i16,
    pub attribute0: Option<String>,
    pub attribute1: Option<String>,
    pub attribute2: Option<String>,
    pub attribute3: Option<String>,
    pub attribute4: Option<String>,
    pub is_for_common_inven: bool,
}
/// WishItemInfo: CID, ProductNo, ProductName.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct WishItem {
    pub cid: i64,
    pub product_no: i32,
    pub product_name: Option<String>,
}
/// WishListSelectResponseMessage: Result (WishListResult as Int32), CID, ProductInfo.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct WishListSelectResponse {
    pub result: i32,
    pub cid: i64,
    pub product_info: Option<Vec<Option<WishItem>>>,
}
/// WishListInsertMessage (CID, List_Wish) and WishListDeleteMessage (CID, ProductNo).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct WishListChange {
    pub cid: i64,
    pub products: Option<Vec<i32>>,
}
/// WishListInsertResponseMessage / WishListDeleteResponseMessage: Result, CID.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct WishListResponse {
    pub result: i32,
    pub cid: i64,
}
/// CustomizeItemRequestInfo: ItemClass, Category, Color1-3, Duration, Price (a price or a
/// coupon ItemClass), CouponItemID.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct CustomizeItemRequest {
    pub item_class: Option<String>,
    pub category: Option<String>,
    pub color1: i32,
    pub color2: i32,
    pub color3: i32,
    pub duration: i32,
    pub price: Option<String>,
    pub coupon_item_id: i64,
}
/// BeautyShopCustomizeMessage in declaration order; BodyShapeInfo values are the IEEE bits
/// of the Single values.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct BeautyShopCustomize {
    pub customize_items: Option<Vec<Option<CustomizeItemRequest>>>,
    pub painting_pos_x: i32,
    pub painting_pos_y: i32,
    pub painting_size: i32,
    pub painting_rotation: i32,
    pub payment: i32,
    pub body_painting_pos_x: i32,
    pub body_painting_pos_y: i32,
    pub body_painting_size: i32,
    pub body_painting_rotation: i32,
    pub body_painting_side: i32,
    pub body_painting_clip: i32,
    pub body_painting_mode: i32,
    pub height_value: i32,
    pub bust_value: i32,
    pub shineness_value: i32,
    pub skin_color: i32,
    pub eye_color: i32,
    pub eyebrow_item_class: Option<String>,
    pub eyebrow_color: i32,
    pub look_change_item_class: Option<String>,
    pub look_change_duration: i32,
    pub look_change_price: Option<String>,
    pub body_shape_info: Dict<i32>,
}
/// SecuredOperationMessage: Operation (SecuredOperationType as Int32), LockedTimeInSeconds.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct SecuredOperation {
    pub operation: i32,
    pub locked_time_in_seconds: i32,
}
/// RandomItemRewardListMessage in declaration order.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct RandomItemRewardList {
    pub item_classes: Option<Vec<Option<ColoredEquipment>>>,
    pub item_quantities: Option<Vec<i32>>,
    pub is_user_care: bool,
    pub key_item_class: Option<String>,
    pub disable_show_pop_up: bool,
}
/// MaxDurabilityRepairItemMessage: TargetItemID, SourceItemID.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct MaxDurabilityRepairItem {
    pub target_item_id: i64,
    pub source_item_id: i64,
}
/// ManufactureLevelUpMessage: MID, Grade.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ManufactureLevelUp {
    pub mid: Option<String>,
    pub grade: i32,
}
/// RestoreItemInfo: the restore-storage SlotInfo, PriceType ("AP") and PriceValue.
#[derive(Clone, PartialEq, Eq)]
pub struct RestoreItemInfo {
    pub slot: Option<Slot>,
    pub price_type: Option<String>,
    pub price_value: i32,
}
/// HideCostumeMessage: HideHead, AvatarPart, AvatarState (the constructor sets -1/-1).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct HideCostume {
    pub hide_head: bool,
    pub avatar_part: i32,
    pub avatar_state: i32,
}
/// RepairItemMessage: ItemIDs and the three Add* flags.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct RepairItem {
    pub item_ids: Option<Vec<i64>>,
    pub all_equipped: bool,
    pub all_broken: bool,
    pub all_repairable: bool,
}
/// BriefStoryLineInfo: StoryLine, Phase, Status, PhaseText.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct BriefStoryLine {
    pub story_line: Option<String>,
    pub phase: Option<String>,
    pub status: u8,
    pub phase_text: Option<String>,
}
/// StoryLinesMessage: StoryStatus, HintCategory.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct StoryLines {
    pub status: Option<Vec<Option<BriefStoryLine>>>,
    pub hint_category: i32,
}
/// StoryInfo: StoryLineID, IsRevealing.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct StoryInfo {
    pub story_line: Option<String>,
    pub is_revealing: bool,
}
/// NpcInfo: NpcID, Feature, StoryLines.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct NpcInfo {
    pub npc: Option<String>,
    pub feature: Option<String>,
    pub story_lines: Option<Vec<Option<StoryInfo>>>,
}
/// BuildingInfo: BuildingID, Npcs.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Building {
    pub building: Option<String>,
    pub npcs: Option<Vec<Option<NpcInfo>>>,
}
/// SetStoryLineStatusMessage: StoryLineID, Status (StoryLineStatus byte).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct StoryLineStatus {
    pub story_line: Option<String>,
    pub status: u8,
}
/// QueryNpcTalkMessage: Location, NpcID, StoryLine, Command.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct NpcQuery {
    pub location: Option<String>,
    pub npc: Option<String>,
    pub story_line: Option<String>,
    pub command: Option<String>,
}
/// NpcTalkEntity: Command, Arg1, Arg2.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct TalkEntity {
    pub command: Option<String>,
    pub arg1: Option<String>,
    pub arg2: Option<String>,
}
#[derive(Clone, PartialEq, Eq)]
pub struct SkillAp {
    pub skill: Option<String>,
    pub value: i32,
}
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct CommonQuery {
    pub query_id: i64,
    pub cid: i64,
}
/// QueryCharacterViewInfoMessage in declaration order: QueryID, name.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct ViewQuery {
    pub query_id: i64,
    pub name: Option<String>,
}
/// BriefSkillEnhance in declaration order.
#[derive(Clone, PartialEq, Eq)]
pub struct SkillEnhance {
    pub group_key: i32,
    pub index_key: i32,
    pub kind: u8,
    pub reduce_durability: i32,
    pub max_durability_bonus: i32,
}
/// BriefSkillInfo in declaration order.
#[derive(Clone, PartialEq, Eq)]
pub struct BriefSkill {
    pub id: Option<String>,
    pub base_rank: i32,
    pub final_rank: i32,
    pub required_ap: i32,
    pub is_locked: u8,
    pub can_start_training: u8,
    pub current_ap: i32,
    pub reset_ap: i32,
    pub untrain_ap: i32,
    pub enhances: Option<Vec<Option<SkillEnhance>>>,
}
/// SkillListMessage: LearningSkillID, CurrentAp, SkillList, IsResetVocation.
#[derive(Clone, PartialEq, Eq)]
pub struct SkillList {
    pub learning: Option<String>,
    pub current_ap: i32,
    pub skills: Option<Vec<Option<BriefSkill>>>,
    pub reset_vocation: bool,
}
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct Ap {
    pub next_bonus_ms: i64,
    pub ap: i32,
    pub max_ap: i32,
    pub bonus_interval: i32,
}
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct UseItem {
    pub item_id: i64,
    pub target_item_id: i64,
}
#[derive(Clone, PartialEq, Eq)]
pub struct Bundle {
    pub class: Option<String>,
    pub quick_slot: i32,
}
#[derive(Clone, Copy, PartialEq, Eq)]
pub struct Move {
    pub item_id: i64,
    pub storage: u8,
    pub slot: i32,
}
impl Message {
    pub const fn kind(&self) -> Kind {
        match self {
            Self::QueryInventory => Kind::QueryInventory,
            Self::InventoryInfo(_) => Kind::InventoryInfo,
            Self::UpdateInventoryInfo(_) => Kind::UpdateInventoryInfo,
            Self::ItemFail(_) => Kind::ItemFail,
            Self::MoveInventoryItem(_) => Kind::MoveInventoryItem,
            Self::EquipBundle(_) => Kind::EquipBundle,
            Self::QuickSlotInfo(_) => Kind::QuickSlotInfo,
            Self::QueryAp => Kind::QueryAp,
            Self::Ap(_) => Kind::Ap,
            Self::UseInventoryItem(_) => Kind::UseInventoryItem,
            Self::UseInventoryItemOk(_) => Kind::UseInventoryItemOk,
            Self::QuerySkillList => Kind::QuerySkillList,
            Self::SkillList(_) => Kind::SkillList,
            Self::LearnSkill(_) => Kind::LearnSkill,
            Self::SkillCompletion(_) => Kind::SkillCompletion,
            Self::QueryCharacterCommonInfo(_) => Kind::QueryCharacterCommonInfo,
            Self::QueryCharacterViewInfo(_) => Kind::QueryCharacterViewInfo,
            Self::LearnNewSkill(_) => Kind::LearnNewSkill,
            Self::LearnNewSkillResult(_) => Kind::LearnNewSkillResult,
            Self::QueryNpcList => Kind::QueryNpcList,
            Self::NpcList(_) => Kind::NpcList,
            Self::QueryNpcTalk(_) => Kind::QueryNpcTalk,
            Self::NpcTalk(_) => Kind::NpcTalk,
            Self::SelectButton(_) => Kind::SelectButton,
            Self::ExecuteNpcServerCommand => Kind::ExecuteNpcServerCommand,
            Self::SetStoryLineStatus(_) => Kind::SetStoryLineStatus,
            Self::StoryLines(_) => Kind::StoryLines,
            Self::BuyItem(_) => Kind::BuyItem,
            Self::BuyItemResult(_) => Kind::BuyItemResult,
            Self::QueryShopItemInfo(_) => Kind::QueryShopItemInfo,
            Self::SellItem(_) => Kind::SellItem,
            Self::DestroyItem(_) => Kind::DestroyItem,
            Self::DestroySlotItem(_) => Kind::DestroySlotItem,
            Self::QueryBuybackList => Kind::QueryBuybackList,
            Self::BuybackListResult(_) => Kind::BuybackListResult,
            Self::RepairItem(_) => Kind::RepairItem,
            Self::UpdateStoryGuide(_) => Kind::UpdateStoryGuide,
            Self::StoryVariables(_) => Kind::StoryVariables,
            Self::QueryQuestProgress => Kind::QueryQuestProgress,
            Self::QuestProgress(_) => Kind::QuestProgress,
            Self::UpdateTitle(_) => Kind::UpdateTitle,
            Self::HideCostume(_) => Kind::HideCostume,
            Self::TitleList(_) => Kind::TitleList,
            Self::EnhanceItem(_) => Kind::EnhanceItem,
            Self::EnhanceItemResult(_) => Kind::EnhanceItemResult,
            Self::QueryRestoreItemList => Kind::QueryRestoreItemList,
            Self::RestoreItemList(_) => Kind::RestoreItemList,
            Self::EnchantItem(_) => Kind::EnchantItem,
            Self::EnchantItemResult(_) => Kind::EnchantItemResult,
            Self::ManufactureInfo(_) => Kind::ManufactureInfo,
            Self::ManufactureCraft(_) => Kind::ManufactureCraft,
            Self::RequestItemCombination(_) => Kind::RequestItemCombination,
            Self::ItemCombinationResult(_) => Kind::ItemCombinationResult,
            Self::RequestPartChanging(_) => Kind::RequestPartChanging,
            Self::RequestBraceletCombination(_) => Kind::RequestBraceletCombination,
            Self::RequestGemstoneRollback(_) => Kind::RequestGemstoneRollback,
            Self::BraceletCombinationResult(_) => Kind::BraceletCombinationResult,
            Self::DecomposeItem(_) => Kind::DecomposeItem,
            Self::DecomposeItemResult(_) => Kind::DecomposeItemResult,
            Self::ManufactureLevelUp(_) => Kind::ManufactureLevelUp,
            Self::UnequippablePartsInfo(_) => Kind::UnequippablePartsInfo,
            Self::MaxDurabilityRepairItem(_) => Kind::MaxDurabilityRepairItem,
            Self::UpdateStorageInfo(_) => Kind::UpdateStorageInfo,
            Self::SkillEnhanceSessionStart(_) => Kind::SkillEnhanceSessionStart,
            Self::SkillEnhanceSessionEnd(_) => Kind::SkillEnhanceSessionEnd,
            Self::SkillEnhanceUseErg(_) => Kind::SkillEnhanceUseErg,
            Self::SkillEnhanceUseErgResult(_) => Kind::SkillEnhanceUseErgResult,
            Self::SkillEnhance(_) => Kind::SkillEnhance,
            Self::SkillEnhanceResult(_) => Kind::SkillEnhanceResult,
            Self::SkillEnhanceChanged(_) => Kind::SkillEnhanceChanged,
            Self::SkillEnhanceUseDurability(_) => Kind::SkillEnhanceUseDurability,
            Self::SkillEnhanceRestoreDurability(_) => Kind::SkillEnhanceRestoreDurability,
            Self::RandomItemRewardList(_) => Kind::RandomItemRewardList,
            Self::RequestCraft(_) => Kind::RequestCraft,
            Self::QueryCashShopProductList => Kind::QueryCashShopProductList,
            Self::CashShopCategoryList(_) => Kind::CashShopCategoryList,
            Self::CashShopProductList(_) => Kind::CashShopProductList,
            Self::QueryCashShopBalance => Kind::QueryCashShopBalance,
            Self::CashShopBalance(_) => Kind::CashShopBalance,
            Self::QueryCashShopInventory => Kind::QueryCashShopInventory,
            Self::CashShopInventory(_) => Kind::CashShopInventory,
            Self::QueryCashShopItemPickUp(_) => Kind::QueryCashShopItemPickUp,
            Self::QueryCashShopPurchaseItem(_) => Kind::QueryCashShopPurchaseItem,
            Self::CashShopFail(_) => Kind::CashShopFail,
            Self::WishListSelect(_) => Kind::WishListSelect,
            Self::WishListSelectResponse(_) => Kind::WishListSelectResponse,
            Self::WishListInsert(_) => Kind::WishListInsert,
            Self::WishListInsertResponse(_) => Kind::WishListInsertResponse,
            Self::WishListDelete(_) => Kind::WishListDelete,
            Self::WishListDeleteResponse(_) => Kind::WishListDeleteResponse,
            Self::BeautyShopCustomize(_) => Kind::BeautyShopCustomize,
            Self::RequestSecuredOperation(_) => Kind::RequestSecuredOperation,
            Self::SecuredOperation(_) => Kind::SecuredOperation,
            Self::UseExtraStorage(_) => Kind::UseExtraStorage,
            Self::StatusEffectUpdated(_) => Kind::StatusEffectUpdated,
            Self::RequestSortInventory(_) => Kind::RequestSortInventory,
            Self::HotSpringRequestInfo(_) => Kind::HotSpringRequestInfo,
            Self::HotSpringRequestInfoResult(_) => Kind::HotSpringRequestInfoResult,
            Self::HotSpringRequestInfoResultChannel(_) => Kind::HotSpringRequestInfoResultChannel,
            Self::HotSpringAddPotion(_) => Kind::HotSpringAddPotion,
            Self::HotSpringAddPotionResult(_) => Kind::HotSpringAddPotionResult,
            Self::HotSpringRequestPotionEffect(_) => Kind::HotSpringRequestPotionEffect,
        }
    }
}
pub(super) trait Wire: Sized {
    fn write(&self, w: &mut Writer) -> Result<(), PayloadError>;
    fn read(r: &mut Reader<'_>) -> Result<Self, PayloadError>;
}
macro_rules! number {
    ($t:ty,$n:expr) => {
        impl Wire for $t {
            fn write(&self, w: &mut Writer) -> Result<(), PayloadError> {
                w.append(&self.to_be_bytes())
            }
            fn read(r: &mut Reader<'_>) -> Result<Self, PayloadError> {
                Ok(<$t>::from_be_bytes(r.fixed::<$n>()?))
            }
        }
    };
}
number!(i16, 2);
number!(i32, 4);
number!(i64, 8);
impl Wire for u8 {
    fn write(&self, w: &mut Writer) -> Result<(), PayloadError> {
        w.append(&[*self])
    }
    fn read(r: &mut Reader<'_>) -> Result<Self, PayloadError> {
        r.byte()
    }
}
impl Wire for bool {
    fn write(&self, w: &mut Writer) -> Result<(), PayloadError> {
        u8::from(*self).write(w)
    }
    fn read(r: &mut Reader<'_>) -> Result<Self, PayloadError> {
        Ok(r.byte()? != 0)
    }
}
impl Wire for Option<String> {
    fn write(&self, w: &mut Writer) -> Result<(), PayloadError> {
        w.nullable(self.as_ref().map(|v| v.as_bytes()))
    }
    fn read(r: &mut Reader<'_>) -> Result<Self, PayloadError> {
        Ok(r.string()?.map(str::to_owned))
    }
}
impl<T: Wire> Wire for Option<Vec<T>> {
    fn write(&self, w: &mut Writer) -> Result<(), PayloadError> {
        let Some(v) = self else { return w.append(&[0]) };
        if v.len() > MAX_WRITE_ROWS {
            return Err(PayloadError::TooLarge);
        }
        w.append(&encode_integer((v.len() + 1) as i32))?;
        for x in v {
            x.write(w)?
        }
        Ok(())
    }
    fn read(r: &mut Reader<'_>) -> Result<Self, PayloadError> {
        let Some(n) = r.count()? else { return Ok(None) };
        if n > MAX_ROWS || n > r.remaining.len() {
            return Err(PayloadError::TooLarge);
        }
        let mut v = Vec::with_capacity(n);
        for _ in 0..n {
            v.push(T::read(r)?)
        }
        Ok(Some(v))
    }
}
impl<T: Wire> Wire for (i32, T) {
    fn write(&self, w: &mut Writer) -> Result<(), PayloadError> {
        self.0.write(w)?;
        self.1.write(w)
    }
    fn read(r: &mut Reader<'_>) -> Result<Self, PayloadError> {
        Ok((i32::read(r)?, T::read(r)?))
    }
}
impl<T: Wire> Wire for Dict<T> {
    fn write(&self, w: &mut Writer) -> Result<(), PayloadError> {
        check_keys(&self.0)?;
        if self.0.as_ref().is_some_and(|d| d.len() > MAX_ROWS) {
            return Err(PayloadError::TooLarge);
        }
        self.0.write(w)
    }
    fn read(r: &mut Reader<'_>) -> Result<Self, PayloadError> {
        let v = Option::<Vec<(i32, T)>>::read(r)?;
        check_keys(&v)?;
        Ok(Self(v))
    }
}
fn check_keys<T>(v: &Option<Vec<(i32, T)>>) -> Result<(), PayloadError> {
    let mut keys = std::collections::BTreeSet::new();
    if let Some(v) = v {
        for (k, _) in v {
            if !keys.insert(*k) {
                return Err(PayloadError::DuplicateKey);
            }
        }
    }
    Ok(())
}
macro_rules! object {($t:ident {$($f:ident),*$(,)?})=>{
 impl Wire for $t{fn write(&self,w:&mut Writer)->Result<(),PayloadError>{$ (self.$f.write(w)?;)*Ok(())}fn read(r:&mut Reader<'_>)->Result<Self,PayloadError>{Ok(Self{$($f:Wire::read(r)?),*})}}
 impl Wire for Option<$t>{fn write(&self,w:&mut Writer)->Result<(),PayloadError>{match self{None=>w.append(&[0]),Some(v)=>{w.append(&[1])?;v.write(w)}}}fn read(r:&mut Reader<'_>)->Result<Self,PayloadError>{if r.byte()?==0{Ok(None)}else{Ok(Some($t::read(r)?))}}}
};}
pub(super) use object;
object!(Storage {
    id,
    available,
    last_seconds,
    name,
    tag
});
object!(Attribute {
    name,
    value,
    arg,
    arg2
});
object!(Slot {
    id,
    class,
    count,
    tab,
    slot,
    expireable,
    expire_diff,
    expire_ticks,
    colors,
    durability,
    maximum,
    bonus,
    tradable,
    expander,
    attributes,
    prefix,
    suffix,
    min_price,
    max_price,
    avg_price,
    min_up_diff
});
object!(QuickSlots { classes });
object!(HeroesString { format, parameters });
object!(Bundle { class, quick_slot });
object!(Ap {
    next_bonus_ms,
    ap,
    max_ap,
    bonus_interval
});
object!(SkillEnhance {
    group_key,
    index_key,
    kind,
    reduce_durability,
    max_durability_bonus
});
object!(BriefSkill {
    id,
    base_rank,
    final_rank,
    required_ap,
    is_locked,
    can_start_training,
    current_ap,
    reset_ap,
    untrain_ap,
    enhances
});
object!(SkillList {
    learning,
    current_ap,
    skills,
    reset_vocation
});
object!(SkillAp { skill, value });
object!(StoryInfo {
    story_line,
    is_revealing
});
object!(NpcInfo {
    npc,
    feature,
    story_lines
});
object!(Building { building, npcs });
object!(NpcQuery {
    location,
    npc,
    story_line,
    command
});
object!(BriefStoryLine {
    story_line,
    phase,
    status,
    phase_text
});
object!(StoryLines {
    status,
    hint_category
});
object!(BuyItem {
    shop_id,
    order,
    count
});
object!(BuyItemResult {
    result,
    item_class,
    item_count,
    price_item_class,
    price_item_count,
    restriction_order,
    restriction_count
});
object!(SellItem { item_id, count });
object!(DestroyItem { item_class, num });
object!(BuybackInfo {
    shop_id,
    order,
    item_class,
    item_count,
    color1,
    color2,
    color3,
    price_item_class,
    price_count
});
object!(RepairItem {
    item_ids,
    all_equipped,
    all_broken,
    all_repairable
});
object!(StoryGuide { target, message });
object!(TitleList { account, titles });
object!(EnhanceItem {
    item_id,
    material1,
    material2,
    additional_material,
    is_event_enhance_a_shot
});
object!(ManufactureInfo {
    exp,
    grade,
    recipes
});
object!(RequestItemCombination {
    combined_item_class,
    parts_id_list
});
object!(ItemCombinationResult {
    result_code,
    result_message,
    item_class,
    color1,
    color2,
    color3
});
object!(RequestPartChanging {
    combined_item_id,
    target_index,
    part_id
});
object!(RequestBraceletCombination {
    bracelet_item_id,
    gemstone_item_id,
    gemstone_index,
    is_changing
});
object!(BraceletCombinationResult {
    bracelet_item_id,
    gemstone_item_id,
    result_code,
    result_message,
    previous_stat,
    new_stat
});
object!(DecomposeItemResult {
    give_item_class_list,
    result_exp
});
object!(ManufactureCraft {
    recipe_id,
    parts_id_list
});
object!(ManufactureLevelUp { mid, grade });
object!(ColoredEquipment {
    item_class,
    color1,
    color2,
    color3
});
object!(CashShopCategory {
    category_no,
    category_name,
    parent_category_no,
    display_no
});
object!(CashShopProduct {
    product_no,
    product_expire,
    product_pieces,
    product_id,
    product_guid,
    payment_type,
    product_type,
    sale_price,
    category_no,
    status
});
object!(CashShopInventoryItem {
    order_no,
    product_no,
    item_class,
    item_class_ex,
    count,
    r,
    g,
    b,
    expire,
    is_gift,
    sender_message,
    remain_quantity
});
object!(CashShopBalance {
    balance,
    refundless
});
object!(CashShopPickUp {
    order_no,
    product_no,
    quantity
});
object!(CashShopPurchase {
    product_no,
    quantity,
    attribute0,
    attribute1,
    attribute2,
    attribute3,
    attribute4,
    is_for_common_inven
});
object!(WishItem {
    cid,
    product_no,
    product_name
});
object!(WishListSelectResponse {
    result,
    cid,
    product_info
});
object!(WishListChange { cid, products });
object!(WishListResponse { result, cid });
object!(CustomizeItemRequest {
    item_class,
    category,
    color1,
    color2,
    color3,
    duration,
    price,
    coupon_item_id
});
object!(BeautyShopCustomize {
    customize_items,
    painting_pos_x,
    painting_pos_y,
    painting_size,
    painting_rotation,
    payment,
    body_painting_pos_x,
    body_painting_pos_y,
    body_painting_size,
    body_painting_rotation,
    body_painting_side,
    body_painting_clip,
    body_painting_mode,
    height_value,
    bust_value,
    shineness_value,
    skin_color,
    eye_color,
    eyebrow_item_class,
    eyebrow_color,
    look_change_item_class,
    look_change_duration,
    look_change_price,
    body_shape_info
});
object!(SecuredOperation {
    operation,
    locked_time_in_seconds
});
/// UseExtraStorageMessage: itemID, storageID.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct UseExtraStorage {
    pub item_id: i64,
    pub storage_id: u8,
}
object!(UseExtraStorage {
    item_id,
    storage_id
});
/// HotSpringPotionEffectInfo: the channel buff of one potion (times in POSIX seconds).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct HotSpringPotionEffectInfo {
    pub potion_item_class: Option<String>,
    pub character_name: Option<String>,
    pub guild_name: Option<String>,
    pub expired_time: i32,
    pub other_potion_usable_time: i32,
}
object!(HotSpringPotionEffectInfo {
    potion_item_class,
    character_name,
    guild_name,
    expired_time,
    other_potion_usable_time
});
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct HotSpringRequestInfo {
    pub channel: i32,
    pub town_id: i32,
}
object!(HotSpringRequestInfo { channel, town_id });
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct HotSpringInfos {
    pub infos: Option<Vec<Option<HotSpringPotionEffectInfo>>>,
    pub town_id: i32,
}
object!(HotSpringInfos { infos, town_id });
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct HotSpringAddPotion {
    pub channel: i32,
    pub town_id: i32,
    pub item_id: i64,
}
object!(HotSpringAddPotion {
    channel,
    town_id,
    item_id
});
/// HotSpringAddPotionResultMessage: Result (HotSpringAddPotionResult), TownID,
/// PrevPotionItemClass, hotSpringPotionEffectInfos.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct HotSpringAddPotionResult {
    pub result: i32,
    pub town_id: i32,
    pub prev_potion_item_class: Option<String>,
    pub info: Option<HotSpringPotionEffectInfo>,
}
object!(HotSpringAddPotionResult {
    result,
    town_id,
    prev_potion_item_class,
    info
});
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct HotSpringRequestPotionEffect {
    pub channel: i32,
    pub town_id: i32,
    pub potion_item_class: Option<String>,
}
object!(HotSpringRequestPotionEffect {
    channel,
    town_id,
    potion_item_class
});
/// StatusEffectUpdated: CharacterName, StatusEffects (StatusEffectElement list).
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct StatusEffectUpdated {
    pub character_name: Option<String>,
    pub status_effects: Option<Vec<Option<super::mission::StatusEffect>>>,
}
object!(StatusEffectUpdated {
    character_name,
    status_effects
});
object!(RandomItemRewardList {
    item_classes,
    item_quantities,
    is_user_care,
    key_item_class,
    disable_show_pop_up
});
object!(SkillEnhanceSessionStart {
    skill_name,
    stone_item_id
});
object!(SkillEnhanceUseErg {
    erg_item_id,
    use_count
});
object!(SkillEnhanceUseErgResult {
    result,
    current,
    max
});
object!(SkillEnhanceResult {
    skill_name,
    stone_item,
    success_ratio,
    additional_item_classes,
    result,
    additional_item_destroyed,
    stone_protected,
    enhances
});
object!(SkillEnhanceUseDurability {
    slot,
    use_durability
});
object!(SkillEnhanceRestoreDurability {
    stone_item_id,
    use_count,
    skill_name
});
object!(MaxDurabilityRepairItem {
    target_item_id,
    source_item_id
});
object!(EnchantItem {
    open_new_session,
    target_item_id,
    enchant_scroll_item_id,
    indestructible_scroll_item_id,
    dice_item_class
});
object!(EnchantItemResult {
    current_value,
    goal_value,
    result,
    rolled_dice,
    current_success_ratio
});
object!(RestoreItemInfo {
    slot,
    price_type,
    price_value
});
object!(EnhanceItemResult {
    result,
    item_id,
    prev_item_class,
    enhanced_item_class,
    fail_reward
});
object!(HideCostume {
    hide_head,
    avatar_part,
    avatar_state
});
object!(StoryLineStatus { story_line, status });
object!(TitleSlot {
    title_id,
    status,
    time_stamp,
    quest_id,
    goal_progress,
    is_expireable,
    expire_date_time
});
object!(QuestProgress {
    progress,
    achieved_goals
});
object!(QuestProgressInfo {
    id,
    progress,
    clear_count,
    today_quest,
    appear_named_monster,
    available,
    revealed,
    max_play_count,
    play_count,
    clear_times
});
object!(ClearTimeElement {
    difficulty,
    member_count,
    clear_time,
    play_rank,
    clear_info,
    is_old
});
object!(AchieveGoal {
    id,
    status,
    clear_count,
    regened_ap,
    last_clear_time_diff
});
object!(StoryVariable {
    story_line,
    key,
    value
});
object!(TalkEntity {
    command,
    arg1,
    arg2
});
object!(CommonQuery { query_id, cid });
object!(ViewQuery { query_id, name });
object!(UseItem {
    item_id,
    target_item_id
});
object!(Move {
    item_id,
    storage,
    slot
});
object!(Inventory {
    storages,
    slots,
    equipment,
    quick_slots,
    unequippable
});
pub fn encode(
    kind: Kind,
    message: Option<&Message>,
    max_body: usize,
) -> Result<Zeroizing<Vec<u8>>, InventoryWireError> {
    let mut w = Writer {
        bytes: Vec::new(),
        limit: max_body,
    };
    let result = (|| -> Result<(), InventoryWireError> {
        let Some(m) = message else {
            w.append(&[0])?;
            return Ok(());
        };
        if kind != m.kind() {
            return Err(InventoryWireError::Kind);
        }
        w.append(&[1])?;
        match m {
            Message::QueryInventory => {}
            Message::InventoryInfo(v) => v.write(&mut w)?,
            Message::UpdateInventoryInfo(v) => v.write(&mut w)?,
            Message::ItemFail(v) => v.write(&mut w)?,
            Message::MoveInventoryItem(v) => v.write(&mut w)?,
            Message::EquipBundle(v) => v.write(&mut w)?,
            Message::QuickSlotInfo(v) => v.write(&mut w)?,
            Message::QueryAp => {}
            Message::Ap(v) => v.write(&mut w)?,
            Message::UseInventoryItem(v) => v.write(&mut w)?,
            Message::UseInventoryItemOk(v) => v.write(&mut w)?,
            Message::QuerySkillList => {}
            Message::SkillList(v) => v.write(&mut w)?,
            Message::LearnSkill(v) | Message::SkillCompletion(v) => v.write(&mut w)?,
            Message::QueryCharacterCommonInfo(v) => v.write(&mut w)?,
            Message::QueryCharacterViewInfo(v) => v.write(&mut w)?,
            Message::LearnNewSkill(v) => v.write(&mut w)?,
            Message::LearnNewSkillResult(v) => v.write(&mut w)?,
            Message::QueryNpcList | Message::ExecuteNpcServerCommand => {}
            Message::SetStoryLineStatus(v) => v.write(&mut w)?,
            Message::NpcList(v) => v.write(&mut w)?,
            Message::QueryNpcTalk(v) => v.write(&mut w)?,
            Message::NpcTalk(v) => v.write(&mut w)?,
            Message::SelectButton(v) => v.write(&mut w)?,
            Message::StoryLines(v) => v.write(&mut w)?,
            Message::BuyItem(v) => v.write(&mut w)?,
            Message::BuyItemResult(v) => v.write(&mut w)?,
            Message::QueryShopItemInfo(v) => v.write(&mut w)?,
            Message::SellItem(v) => v.write(&mut w)?,
            Message::DestroyItem(v) => v.write(&mut w)?,
            Message::DestroySlotItem(v) => v.write(&mut w)?,
            Message::QueryBuybackList => {}
            Message::BuybackListResult(v) => v.write(&mut w)?,
            Message::RepairItem(v) => v.write(&mut w)?,
            Message::UpdateStoryGuide(v) => v.write(&mut w)?,
            Message::StoryVariables(v) => v.write(&mut w)?,
            Message::QueryQuestProgress => {}
            Message::QuestProgress(v) => v.write(&mut w)?,
            Message::UpdateTitle(v) => v.write(&mut w)?,
            Message::HideCostume(v) => v.write(&mut w)?,
            Message::TitleList(v) => v.write(&mut w)?,
            Message::EnhanceItem(v) => v.write(&mut w)?,
            Message::EnhanceItemResult(v) => v.write(&mut w)?,
            Message::QueryRestoreItemList => {}
            Message::RestoreItemList(v) => v.write(&mut w)?,
            Message::EnchantItem(v) => v.write(&mut w)?,
            Message::EnchantItemResult(v) => v.write(&mut w)?,
            Message::ManufactureInfo(v) => v.write(&mut w)?,
            Message::ManufactureCraft(v) => v.write(&mut w)?,
            Message::RequestItemCombination(v) => v.write(&mut w)?,
            Message::ItemCombinationResult(v) => v.write(&mut w)?,
            Message::RequestPartChanging(v) => v.write(&mut w)?,
            Message::RequestBraceletCombination(v) => v.write(&mut w)?,
            Message::RequestGemstoneRollback(v) => v.write(&mut w)?,
            Message::BraceletCombinationResult(v) => v.write(&mut w)?,
            Message::DecomposeItem(v) => v.write(&mut w)?,
            Message::DecomposeItemResult(v) => v.write(&mut w)?,
            Message::ManufactureLevelUp(v) => v.write(&mut w)?,
            Message::UnequippablePartsInfo(v) => v.write(&mut w)?,
            Message::MaxDurabilityRepairItem(v) => v.write(&mut w)?,
            Message::UpdateStorageInfo(v) => v.write(&mut w)?,
            Message::SkillEnhanceSessionStart(v) => v.write(&mut w)?,
            Message::SkillEnhanceSessionEnd(v) => v.write(&mut w)?,
            Message::SkillEnhanceUseErg(v) => v.write(&mut w)?,
            Message::SkillEnhanceUseErgResult(v) => v.write(&mut w)?,
            Message::SkillEnhance(v) => v.write(&mut w)?,
            Message::SkillEnhanceResult(v) => v.write(&mut w)?,
            Message::SkillEnhanceChanged(v) => v.write(&mut w)?,
            Message::SkillEnhanceUseDurability(v) => v.write(&mut w)?,
            Message::SkillEnhanceRestoreDurability(v) => v.write(&mut w)?,
            Message::RandomItemRewardList(v) => v.write(&mut w)?,
            Message::RequestCraft(v) => v.write(&mut w)?,
            Message::QueryCashShopProductList => {}
            Message::CashShopCategoryList(v) => v.write(&mut w)?,
            Message::CashShopProductList(v) => v.write(&mut w)?,
            Message::QueryCashShopBalance => {}
            Message::CashShopBalance(v) => v.write(&mut w)?,
            Message::QueryCashShopInventory => {}
            Message::CashShopInventory(v) => v.write(&mut w)?,
            Message::QueryCashShopItemPickUp(v) => v.write(&mut w)?,
            Message::QueryCashShopPurchaseItem(v) => v.write(&mut w)?,
            Message::CashShopFail(v) => v.write(&mut w)?,
            Message::WishListSelect(v) => v.write(&mut w)?,
            Message::WishListSelectResponse(v) => v.write(&mut w)?,
            Message::WishListInsert(v) => v.write(&mut w)?,
            Message::WishListInsertResponse(v) => v.write(&mut w)?,
            Message::WishListDelete(v) => v.write(&mut w)?,
            Message::WishListDeleteResponse(v) => v.write(&mut w)?,
            Message::BeautyShopCustomize(v) => v.write(&mut w)?,
            Message::RequestSecuredOperation(v) => v.write(&mut w)?,
            Message::SecuredOperation(v) => v.write(&mut w)?,
            Message::UseExtraStorage(v) => v.write(&mut w)?,
            Message::StatusEffectUpdated(v) => v.write(&mut w)?,
            Message::RequestSortInventory(v) => v.write(&mut w)?,
            Message::HotSpringRequestInfo(v) => v.write(&mut w)?,
            Message::HotSpringRequestInfoResult(v) => v.write(&mut w)?,
            Message::HotSpringRequestInfoResultChannel(v) => v.write(&mut w)?,
            Message::HotSpringAddPotion(v) => v.write(&mut w)?,
            Message::HotSpringAddPotionResult(v) => v.write(&mut w)?,
            Message::HotSpringRequestPotionEffect(v) => v.write(&mut w)?,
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
/// DurabilityEquipment: MaxDurabilityBonus, DiffDurability.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct DurabilityEquipment {
    pub max_durability_bonus: i32,
    pub diff_durability: i32,
}
object!(DurabilityEquipment {
    max_durability_bonus,
    diff_durability
});
/// CharacterViewInfoMessage after its Stat dictionary: QuickSlotInfo, Equipment
/// (IDictionary<int, ColoredEquipment>), SilverCoin, PlatinumCoin and Durability
/// (IDictionary<int, DurabilityEquipment>).
#[derive(Clone, PartialEq, Eq)]
pub struct ViewInfoTail {
    pub quick_slots: Option<QuickSlots>,
    pub equipment: Dict<Option<ColoredEquipment>>,
    pub silver_coin: i32,
    pub platinum_coin: i32,
    pub durability: Dict<Option<DurabilityEquipment>>,
}
object!(ViewInfoTail {
    quick_slots,
    equipment,
    silver_coin,
    platinum_coin,
    durability
});
/// The ViewInfoTail fields, which `minimum_map` appends to CharacterViewInfoMessage.
pub fn encode_view_info_tail(
    tail: &ViewInfoTail,
    max_body: usize,
) -> Result<Vec<u8>, InventoryWireError> {
    let mut w = Writer {
        bytes: Vec::new(),
        limit: max_body,
    };
    tail.write(&mut w)?;
    Ok(w.bytes)
}
/// The inverse of [`encode_view_info_tail`]; the whole input must be consumed.
pub fn decode_view_info_tail(bytes: &[u8]) -> Result<ViewInfoTail, InventoryWireError> {
    let mut r = Reader { remaining: bytes };
    let tail = ViewInfoTail::read(&mut r)?;
    if !r.remaining.is_empty() {
        return Err(PayloadError::TrailingBytes.into());
    }
    Ok(tail)
}
/// Strict decode: the whole body must be consumed (encoder round trips and fixtures).
pub fn decode(
    kind: Kind,
    body: &[u8],
    max_body: usize,
) -> Result<Option<Message>, InventoryWireError> {
    decode_body(kind, body, max_body, true)
}
/// SerializeReader.FromBinary reads the type's fields and ignores the rest of the packet
/// body, so client ingress tolerates trailing bytes (the 1.69 EN client sends some).
fn decode_body(
    kind: Kind,
    body: &[u8],
    max_body: usize,
    strict: bool,
) -> Result<Option<Message>, InventoryWireError> {
    if body.len() > max_body {
        return Err(PayloadError::TooLarge.into());
    }
    let mut r = Reader { remaining: body };
    let result = if r.byte()? == 0 {
        None
    } else {
        Some(match kind {
            Kind::QueryInventory => Message::QueryInventory,
            Kind::InventoryInfo => Message::InventoryInfo(Inventory::read(&mut r)?),
            Kind::UpdateInventoryInfo => Message::UpdateInventoryInfo(Wire::read(&mut r)?),
            Kind::ItemFail => Message::ItemFail(Wire::read(&mut r)?),
            Kind::MoveInventoryItem => Message::MoveInventoryItem(Move::read(&mut r)?),
            Kind::EquipBundle => Message::EquipBundle(Bundle::read(&mut r)?),
            Kind::QuickSlotInfo => Message::QuickSlotInfo(Wire::read(&mut r)?),
            Kind::QueryAp => Message::QueryAp,
            Kind::Ap => Message::Ap(Ap::read(&mut r)?),
            Kind::UseInventoryItem => Message::UseInventoryItem(UseItem::read(&mut r)?),
            Kind::UseInventoryItemOk => Message::UseInventoryItemOk(Wire::read(&mut r)?),
            Kind::QuerySkillList => Message::QuerySkillList,
            Kind::SkillList => Message::SkillList(SkillList::read(&mut r)?),
            Kind::LearnSkill => Message::LearnSkill(SkillAp::read(&mut r)?),
            Kind::SkillCompletion => Message::SkillCompletion(SkillAp::read(&mut r)?),
            Kind::QueryCharacterViewInfo => {
                Message::QueryCharacterViewInfo(ViewQuery::read(&mut r)?)
            }
            Kind::QueryCharacterCommonInfo => {
                Message::QueryCharacterCommonInfo(CommonQuery::read(&mut r)?)
            }
            Kind::LearnNewSkill => Message::LearnNewSkill(Wire::read(&mut r)?),
            Kind::LearnNewSkillResult => Message::LearnNewSkillResult(Wire::read(&mut r)?),
            Kind::QueryNpcList => Message::QueryNpcList,
            Kind::NpcList => Message::NpcList(Wire::read(&mut r)?),
            Kind::QueryNpcTalk => Message::QueryNpcTalk(NpcQuery::read(&mut r)?),
            Kind::NpcTalk => Message::NpcTalk(Wire::read(&mut r)?),
            Kind::SelectButton => Message::SelectButton(Wire::read(&mut r)?),
            Kind::ExecuteNpcServerCommand => Message::ExecuteNpcServerCommand,
            Kind::SetStoryLineStatus => Message::SetStoryLineStatus(StoryLineStatus::read(&mut r)?),
            Kind::StoryLines => Message::StoryLines(StoryLines::read(&mut r)?),
            Kind::BuyItem => Message::BuyItem(BuyItem::read(&mut r)?),
            Kind::BuyItemResult => Message::BuyItemResult(BuyItemResult::read(&mut r)?),
            Kind::QueryShopItemInfo => Message::QueryShopItemInfo(Wire::read(&mut r)?),
            Kind::SellItem => Message::SellItem(SellItem::read(&mut r)?),
            Kind::DestroyItem => Message::DestroyItem(DestroyItem::read(&mut r)?),
            Kind::DestroySlotItem => Message::DestroySlotItem(Wire::read(&mut r)?),
            Kind::QueryBuybackList => Message::QueryBuybackList,
            Kind::BuybackListResult => Message::BuybackListResult(Wire::read(&mut r)?),
            Kind::RepairItem => Message::RepairItem(RepairItem::read(&mut r)?),
            Kind::UpdateStoryGuide => Message::UpdateStoryGuide(StoryGuide::read(&mut r)?),
            Kind::StoryVariables => Message::StoryVariables(Wire::read(&mut r)?),
            Kind::QueryQuestProgress => Message::QueryQuestProgress,
            Kind::QuestProgress => Message::QuestProgress(QuestProgress::read(&mut r)?),
            Kind::UpdateTitle => Message::UpdateTitle(Wire::read(&mut r)?),
            Kind::HideCostume => Message::HideCostume(HideCostume::read(&mut r)?),
            Kind::TitleList => Message::TitleList(TitleList::read(&mut r)?),
            Kind::EnhanceItem => Message::EnhanceItem(EnhanceItem::read(&mut r)?),
            Kind::EnhanceItemResult => Message::EnhanceItemResult(EnhanceItemResult::read(&mut r)?),
            Kind::QueryRestoreItemList => Message::QueryRestoreItemList,
            Kind::RestoreItemList => Message::RestoreItemList(Wire::read(&mut r)?),
            Kind::EnchantItem => Message::EnchantItem(EnchantItem::read(&mut r)?),
            Kind::EnchantItemResult => Message::EnchantItemResult(EnchantItemResult::read(&mut r)?),
            Kind::ManufactureInfo => Message::ManufactureInfo(ManufactureInfo::read(&mut r)?),
            Kind::ManufactureCraft => Message::ManufactureCraft(ManufactureCraft::read(&mut r)?),
            Kind::RequestItemCombination => {
                Message::RequestItemCombination(RequestItemCombination::read(&mut r)?)
            }
            Kind::ItemCombinationResult => {
                Message::ItemCombinationResult(ItemCombinationResult::read(&mut r)?)
            }
            Kind::RequestPartChanging => {
                Message::RequestPartChanging(RequestPartChanging::read(&mut r)?)
            }
            Kind::RequestBraceletCombination => {
                Message::RequestBraceletCombination(RequestBraceletCombination::read(&mut r)?)
            }
            Kind::RequestGemstoneRollback => Message::RequestGemstoneRollback(Wire::read(&mut r)?),
            Kind::BraceletCombinationResult => {
                Message::BraceletCombinationResult(BraceletCombinationResult::read(&mut r)?)
            }
            Kind::DecomposeItem => Message::DecomposeItem(Wire::read(&mut r)?),
            Kind::DecomposeItemResult => {
                Message::DecomposeItemResult(DecomposeItemResult::read(&mut r)?)
            }
            Kind::ManufactureLevelUp => {
                Message::ManufactureLevelUp(ManufactureLevelUp::read(&mut r)?)
            }
            Kind::UnequippablePartsInfo => Message::UnequippablePartsInfo(Wire::read(&mut r)?),
            Kind::MaxDurabilityRepairItem => {
                Message::MaxDurabilityRepairItem(MaxDurabilityRepairItem::read(&mut r)?)
            }
            Kind::UpdateStorageInfo => Message::UpdateStorageInfo(Wire::read(&mut r)?),
            Kind::SkillEnhanceSessionStart => {
                Message::SkillEnhanceSessionStart(Wire::read(&mut r)?)
            }
            Kind::SkillEnhanceSessionEnd => Message::SkillEnhanceSessionEnd(Wire::read(&mut r)?),
            Kind::SkillEnhanceUseErg => Message::SkillEnhanceUseErg(Wire::read(&mut r)?),
            Kind::SkillEnhanceUseErgResult => {
                Message::SkillEnhanceUseErgResult(Wire::read(&mut r)?)
            }
            Kind::SkillEnhance => Message::SkillEnhance(Wire::read(&mut r)?),
            Kind::SkillEnhanceResult => Message::SkillEnhanceResult(Wire::read(&mut r)?),
            Kind::SkillEnhanceChanged => Message::SkillEnhanceChanged(Wire::read(&mut r)?),
            Kind::SkillEnhanceUseDurability => {
                Message::SkillEnhanceUseDurability(Wire::read(&mut r)?)
            }
            Kind::SkillEnhanceRestoreDurability => {
                Message::SkillEnhanceRestoreDurability(Wire::read(&mut r)?)
            }
            Kind::RandomItemRewardList => Message::RandomItemRewardList(Wire::read(&mut r)?),
            Kind::RequestCraft => Message::RequestCraft(BuyItem::read(&mut r)?),
            Kind::QueryCashShopProductList => Message::QueryCashShopProductList,
            Kind::CashShopCategoryList => Message::CashShopCategoryList(Wire::read(&mut r)?),
            Kind::CashShopProductList => Message::CashShopProductList(Wire::read(&mut r)?),
            Kind::QueryCashShopBalance => Message::QueryCashShopBalance,
            Kind::CashShopBalance => Message::CashShopBalance(CashShopBalance::read(&mut r)?),
            Kind::QueryCashShopInventory => Message::QueryCashShopInventory,
            Kind::CashShopInventory => Message::CashShopInventory(Wire::read(&mut r)?),
            Kind::QueryCashShopItemPickUp => {
                Message::QueryCashShopItemPickUp(CashShopPickUp::read(&mut r)?)
            }
            Kind::QueryCashShopPurchaseItem => {
                Message::QueryCashShopPurchaseItem(CashShopPurchase::read(&mut r)?)
            }
            Kind::CashShopFail => Message::CashShopFail(Wire::read(&mut r)?),
            Kind::WishListSelect => Message::WishListSelect(Wire::read(&mut r)?),
            Kind::WishListSelectResponse => {
                Message::WishListSelectResponse(WishListSelectResponse::read(&mut r)?)
            }
            Kind::WishListInsert => Message::WishListInsert(WishListChange::read(&mut r)?),
            Kind::WishListInsertResponse => {
                Message::WishListInsertResponse(WishListResponse::read(&mut r)?)
            }
            Kind::WishListDelete => Message::WishListDelete(WishListChange::read(&mut r)?),
            Kind::WishListDeleteResponse => {
                Message::WishListDeleteResponse(WishListResponse::read(&mut r)?)
            }
            Kind::BeautyShopCustomize => {
                Message::BeautyShopCustomize(BeautyShopCustomize::read(&mut r)?)
            }
            Kind::RequestSecuredOperation => Message::RequestSecuredOperation(Wire::read(&mut r)?),
            Kind::SecuredOperation => Message::SecuredOperation(SecuredOperation::read(&mut r)?),
            Kind::UseExtraStorage => Message::UseExtraStorage(UseExtraStorage::read(&mut r)?),
            Kind::StatusEffectUpdated => {
                Message::StatusEffectUpdated(StatusEffectUpdated::read(&mut r)?)
            }
            Kind::RequestSortInventory => Message::RequestSortInventory(Wire::read(&mut r)?),
            Kind::HotSpringRequestInfo => Message::HotSpringRequestInfo(Wire::read(&mut r)?),
            Kind::HotSpringRequestInfoResult => {
                Message::HotSpringRequestInfoResult(Wire::read(&mut r)?)
            }
            Kind::HotSpringRequestInfoResultChannel => {
                Message::HotSpringRequestInfoResultChannel(Wire::read(&mut r)?)
            }
            Kind::HotSpringAddPotion => Message::HotSpringAddPotion(Wire::read(&mut r)?),
            Kind::HotSpringAddPotionResult => {
                Message::HotSpringAddPotionResult(Wire::read(&mut r)?)
            }
            Kind::HotSpringRequestPotionEffect => {
                Message::HotSpringRequestPotionEffect(Wire::read(&mut r)?)
            }
        })
    };
    if strict && !r.remaining.is_empty() {
        return Err(PayloadError::TrailingBytes.into());
    }
    Ok(result)
}
pub fn decode_ingress(
    kind: Kind,
    category: i32,
    body: &[u8],
    max_body: usize,
) -> Result<Option<Message>, InventoryWireError> {
    if category == kind.category() {
        return decode_body(kind, body, max_body, false);
    }
    if category == 0 && body.len() <= max_body && body.get(..16) == Some(kind.type_id().as_bytes())
    {
        return decode_body(kind, &body[16..], max_body.saturating_sub(16), false);
    }
    if category == 0
        && body.len() <= max_body
        && body.get(..16)
            == Some(Uuid::from_u128(0x81c5fe01_027c_3e1c_98d5_da9c9862aa21).as_bytes())
        && body.get(16..) == Some(&[0])
    {
        return Ok(None);
    }
    Err(InventoryWireError::Type)
}
