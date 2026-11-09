# Sistemas do NA sem tabela no 1.69

Gerado por `scripts/reverse/na_content_inventory.py`. Lista as tabelas do `heroes.db3` do NA que não existem no `heroes.db3` do cliente 1.69 nem no `heroesContents.db3` do servidor 1.69. Cada família é um sistema que o cliente 1.69 não lê: trazer as linhas não tem efeito sem o código do cliente e a interface (`.gfx`) correspondentes. Servem para saber o que **deixar de fora** ao converter conteúdo do NA, e como ponto de partida se um desses sistemas for desejado no futuro.

Total: 349 tabelas em 178 famílias.

| Família | Tabelas | Linhas | Tabelas (linhas) |
|---|---|---|---|
| RandomItem | 5 | 174150 | `RandomItemClassID (320)`, `RandomItemRecipe_Client (61019)`, `RandomItemV2Recipe_Client (97862)`, `RandomItemV2_Client (12797)`, `RandomItem_Client (2152)` |
| SelectGacha | 2 | 73310 | `SelectGacha (563)`, `SelectGachaRecipe_Client (72747)` |
| DressPoint | 3 | 28578 | `DressPointInfo (21381)`, `DressPointSynthesisGradeInfo (5)`, `DressPointTooltipInfo (7192)` |
| SelectPackage | 3 | 22142 | `SelectPackageHideDuplicateInfo (57)`, `SelectPackageMultipleInfo (102)`, `SelectPackageRecipe (21983)` |
| QuestGroup | 2 | 17196 | `QuestGroupComponent (16718)`, `QuestGroupInfo (478)` |
| ItemClass | 1 | 15766 | `ItemClassRarityInfo (15766)` |
| Inventory | 1 | 12764 | `InventoryAvatarInfo (12764)` |
| AttendanceRace | 3 | 10581 | `AttendanceRaceChancePrice (517)`, `AttendanceRaceReward (9978)`, `AttendanceRaceVersionInfo (86)` |
| BattlePass | 9 | 9631 | `BattlePassInfo (87)`, `BattlePassMissionInfo (308)`, `BattlePassRewardInfo (4593)`, `BattlePassV2LineInfo (126)`, `BattlePassV2LineLevelRewardInfo (3780)`, `BattlePassV2LineRepeatInfo (126)`, `BattlePassV2MainInfo (42)`, `BattlePassV2MissionEventInfo (258)`, `BattlePassV2MissionInfo (311)` |
| ExpeditionMission | 4 | 7410 | `ExpeditionMissionInfo (1803)`, `ExpeditionMissionReward (150)`, `ExpeditionMissionVariableGroup (5409)`, `ExpeditionMissionVariableInfo (48)` |
| EquipSharing | 6 | 5525 | `EquipSharingAttributePriceInfo (4085)`, `EquipSharingCharacterWeaponType (9)`, `EquipSharingCopyableAttrInfo (30)`, `EquipSharingItemClassInfo (765)`, `EquipSharingNoSyncQuestInfo (451)`, `EquipSharingPriceInfo (185)` |
| EquipGive | 4 | 5065 | `EquipGiveAttributePriceInfo (4085)`, `EquipGiveCopyableAttrInfo (30)`, `EquipGiveItemClassInfo (765)`, `EquipGivePriceInfo (185)` |
| TuningDecomposition | 2 | 3861 | `TuningDecompositionCostInfo (1470)`, `TuningDecompositionRewardInfo (2391)` |
| EqualQuest | 3 | 3710 | `EqualQuestDifficulty (3700)`, `EqualQuestGroupInfo (4)`, `EqualQuestItemReward (6)` |
| HeroPath | 8 | 3403 | `HeroPathCompleteInfo (553)`, `HeroPathPresetInfo (257)`, `HeroPathProgressInfo (29)`, `HeroPathQuestInfo (3)`, `HeroPathSelectionInfo (24)`, `HeroPathSkillRankUpInfo (1423)`, `HeroPathStatusEffectInfo (1102)`, `HeroPathStorySkipInfo (12)` |
| Emotion | 2 | 3288 | `Emotion (3241)`, `EmotionCooldownList (47)` |
| Monster | 2 | 3285 | `MonsterDropKeyItemInfo (2752)`, `MonsterRebalanceInfo (533)` |
| DressSkill | 3 | 3168 | `DressSkillAssignInfo (1056)`, `DressSkillRewardInfo (1056)`, `DressSkillUnlockInfo (1056)` |
| Open | 1 | 3040 | `OpenDialogByItem (3040)` |
| BrawlMonsters | 5 | 2950 | `BrawlMonstersAchieveRewardInfo (605)`, `BrawlMonstersAchievementInfo (599)`, `BrawlMonstersSeasonInfo (246)`, `BrawlMonstersSeasonRewardInfo (700)`, `BrawlMonstersSeasonTierInfo (800)` |
| ReforgeInfo | 1 | 2880 | `ReforgeInfo (2880)` |
| EventNotify | 4 | 2692 | `EventNotifyMainRewardInfo (336)`, `EventNotifyV2Info (1795)`, `EventNotifyV2ItemInfo (433)`, `EventNotifyV2UiDirectInfo (128)` |
| ReforgeStone | 2 | 2603 | `ReforgeStoneGroupInfo (34)`, `ReforgeStoneNumOverrideInfo (2569)` |
| VendingMachine | 4 | 2400 | `VendingMachineInfo (94)`, `VendingMachineMissionInfo (925)`, `VendingMachineMissionToolTip (427)`, `VendingMachineRewardInfo (954)` |
| DressSimulate | 1 | 2183 | `DressSimulatePromotion (2183)` |
| FeedingEvent | 4 | 2136 | `FeedingEventConditionInfo (152)`, `FeedingEventDialogueInfo (873)`, `FeedingEventGradeInfo (1021)`, `FeedingEventInfo (90)` |
| QuickBulk | 2 | 1869 | `QuickBulkRandomItemInfo (223)`, `QuickBulkRandomItemRecipeInfo_Client (1646)` |
| QuickQuest | 3 | 1783 | `QuickQuestDifficultyInfo (1437)`, `QuickQuestInfo (342)`, `QuickQuestSupportInfo (4)` |
| StoryLine | 2 | 1731 | `StoryLineReplayInfo (395)`, `StoryLineSkipGroupInfo (1336)` |
| ReforgeMaterial | 1 | 1524 | `ReforgeMaterialInfo (1524)` |
| Ability | 1 | 1403 | `AbilityChange (1403)` |
| ItemPack | 1 | 1302 | `ItemPackInfo (1302)` |
| Variable | 2 | 1169 | `VariableStatClientInfo (775)`, `VariableStatDisplayInfo (394)` |
| AccountMission | 2 | 1124 | `AccountMissionGoalInfo (960)`, `AccountMissionInfo (164)` |
| ItemTuning | 4 | 1106 | `ItemTuningGroupInfo (902)`, `ItemTuningInfo (68)`, `ItemTuningMaterialInfo (126)`, `ItemTuningTicketInfo (10)` |
| Country | 2 | 1063 | `CountryRestrictBlockAllInfo (1)`, `CountryRestrictItemInfo (1062)` |
| RelationshipKeyword | 3 | 977 | `RelationshipKeywordCategory (30)`, `RelationshipKeywordGoalInfo (474)`, `RelationshipKeywordInfo (473)` |
| HeroJump | 11 | 969 | `HeroJumpCategoryInfo (28)`, `HeroJumpChallengeInfo (49)`, `HeroJumpEndItemInfo (331)`, `HeroJumpGuideInfo (45)`, `HeroJumpInfo (7)`, `HeroJumpMissionInfo (264)`, `HeroJumpMissionNotifyInfo (15)`, `HeroJumpRecommendQuestInfo (52)`, `HeroJumpRewardInfo (87)`, `HeroJumpSmartTipInfo (50)`, `HeroJumpStepInfo (41)` |
| MateSkill | 2 | 918 | `MateSkillInfo (134)`, `MateSkillRankInfo (784)` |
| QuickCraft | 1 | 906 | `QuickCraftInfo (906)` |
| Manufacture | 2 | 891 | `ManufactureAttributeInfo (798)`, `ManufactureCraftCountGroupInfo (93)` |
| Guide | 3 | 858 | `GuideDialogText (542)`, `GuideItem (287)`, `GuideTypeInfo (29)` |
| ItemRarity | 2 | 803 | `ItemRarityUpInfo (369)`, `ItemRarityUpMaterialInfo (434)` |
| Part | 1 | 792 | `PartExtract (792)` |
| MissionGuide | 5 | 782 | `MissionGuideGroupRewardInfo (55)`, `MissionGuideInfo (6)`, `MissionGuideMissionInfo (294)`, `MissionGuideRewardInfo (297)`, `MissionGuideTipTextKey (130)` |
| Loading | 1 | 758 | `LoadingBanner (758)` |
| QuestDialogue | 1 | 746 | `QuestDialogueVoice (746)` |
| Rent | 2 | 737 | `RentItemCompareAttribute (6)`, `RentShop (731)` |
| AssignmentStory | 1 | 664 | `AssignmentStoryInfo (664)` |
| EnhanceAccessory | 2 | 648 | `EnhanceAccessoryInfo (162)`, `EnhanceAccessoryStatInfo (486)` |
| QuestCommon | 1 | 613 | `QuestCommonInfo (613)` |
| GrowthMission | 2 | 586 | `GrowthMissionInfo (306)`, `GrowthMissionReward (280)` |
| StoryTag | 1 | 555 | `StoryTagDisplayInfo (555)` |
| Pattern | 3 | 548 | `PatternCollectionGroupInfo (7)`, `PatternCollectionRecipe (77)`, `PatternInfoV2 (464)` |
| RelationshipAchieve | 3 | 528 | `RelationshipAchieveCategory (6)`, `RelationshipAchieveInfo (289)`, `RelationshipAchieveReward (233)` |
| Chain | 2 | 482 | `ChainBattleInfo (221)`, `ChainStoryInfo (261)` |
| Combination | 1 | 479 | `CombinationMaterialEnhance (479)` |
| Vocation | 3 | 414 | `VocationInfo (22)`, `VocationSkillArgumentInfo (174)`, `VocationSkillRankInfo (218)` |
| Change | 4 | 397 | `ChangeAvatarInfo (29)`, `ChangeAvatarPartInfo (208)`, `ChangeItemInfo (150)`, `ChangeToEmptyAmpleInfo (10)` |
| GiantRaid | 3 | 350 | `GiantRaidLimitInfo (114)`, `GiantRaidMinStatInfo (214)`, `GiantRaidMinStatInfoTotalWar (22)` |
| Auto | 1 | 335 | `AutoStoryBg (335)` |
| ShadowRaid | 2 | 334 | `ShadowRaidRewardInfo (200)`, `ShadowRaidUsableItemInfo (134)` |
| StorySkip | 1 | 317 | `StorySkipInfo (317)` |
| Rare | 1 | 307 | `RareCoreItemInfo (307)` |
| SuicideSquad | 6 | 307 | `SuicideSquadAbilityInfo (4)`, `SuicideSquadGoalInfo (96)`, `SuicideSquadInfo (12)`, `SuicideSquadRookieInfo (4)`, `SuicideSquadStatInfo (88)`, `SuicideSquadUsableItem (103)` |
| EnchantGroup | 1 | 282 | `EnchantGroupInfo (282)` |
| PlayGuide | 5 | 254 | `PlayGuideAddRecommandInfo (58)`, `PlayGuideRecommandDetailInfo (24)`, `PlayGuideTipCategory (4)`, `PlayGuideTipInfo (140)`, `PlayGuideWebLinkInfo (28)` |
| Today | 1 | 237 | `TodayMissionAllClearReward (237)` |
| Tutorial | 1 | 237 | `TutorialPanelInfo (237)` |
| Chaining | 3 | 231 | `ChainingQuestGroupInfo (23)`, `ChainingQuestInfo (204)`, `ChainingQuestRestrictInfo (4)` |
| ItemBonus | 2 | 212 | `ItemBonusStatGroupInfo (1)`, `ItemBonusStatInfo (211)` |
| AttendanceReturn | 4 | 207 | `AttendanceReturnCashRewardInfo (84)`, `AttendanceReturnChancePriceInfo (6)`, `AttendanceReturnFreeRewardInfo (112)`, `AttendanceReturnInfo (5)` |
| MirageTower | 3 | 206 | `MirageTowerMonsterInfo_Client (189)`, `MirageTowerRewardInfo (11)`, `MirageTowerUsableItemInfo (6)` |
| Launch | 1 | 202 | `LaunchShipEmotion (202)` |
| HelpBook | 2 | 187 | `HelpBookInfo (89)`, `HelpBookWebLinkInfo (98)` |
| Interaction | 4 | 185 | `InteractionConditionInfo (20)`, `InteractionEmotionInfo (6)`, `InteractionInfo (153)`, `InteractionRewardInfo (6)` |
| Character | 2 | 183 | `CharacterRestrictionInfo (177)`, `CharacterStatRankFormula (6)` |
| GuildHouse | 10 | 183 | `GuildHouseInfo (1)`, `GuildHouseJukeboxInfo (89)`, `GuildHouseObjectInfo (35)`, `GuildHouseRent (8)`, `GuildHouseSupperFoodInfo (9)`, `GuildHouseTeleportInfo (11)`, `GuildHouseUnsealInfo (20)`, `GuildHouseUpgradeMission (4)`, `GuildHouseUpgradePrice (4)`, `GuildHouseVendingObject (2)` |
| DressCraft | 3 | 182 | `DressCraftAmpleListAdvance (47)`, `DressCraftAmpleListQuick (47)`, `DressCraftAmpleListSpecial (88)` |
| SimulationEquip | 1 | 166 | `SimulationEquipItemInfo (166)` |
| WeeklyRaid | 7 | 159 | `WeeklyRaidInfo (4)`, `WeeklyRaidItemGroupInfo (1)`, `WeeklyRaidManaExtractionInfo (18)`, `WeeklyRaidManaInjectionInfo (21)`, `WeeklyRaidSharingRewardInfo (4)`, `WeeklyRaidTicketInfo (16)`, `WeeklyRaidUsableItem (95)` |
| Playable | 2 | 141 | `PlayableMonsterInfo (47)`, `PlayableMonsterSkillInfo (94)` |
| RelationshipExp | 1 | 140 | `RelationshipExpInfo (140)` |
| DressAmple | 1 | 135 | `DressAmpleColorTable (135)` |
| Dressr | 1 | 135 | `DressrSimulateDyePreset (135)` |
| PetConditional | 1 | 134 | `PetConditionalInfo (134)` |
| TimeShop | 3 | 133 | `TimeShopInfo (13)`, `TimeShopTicketInfo (29)`, `TimeShopWishStoreInfo (91)` |
| Doubling | 1 | 129 | `DoublingScrollQuestInfo (129)` |
| Additional | 1 | 127 | `AdditionalStat (127)` |
| AssignmentMinigame | 4 | 116 | `AssignmentMinigameCompanion (50)`, `AssignmentMinigameInfo (5)`, `AssignmentMinigamePlayer (50)`, `AssignmentMinigamePointInfo (11)` |
| MateBody | 1 | 115 | `MateBodyGroupInfo (115)` |
| Condition | 2 | 114 | `ConditionGroupInfo (33)`, `ConditionInfo (81)` |
| PetBook | 2 | 106 | `PetBookBuffInfo (75)`, `PetBookBuffWhiteListInfo (31)` |
| EnhanceFailure | 1 | 100 | `EnhanceFailureBonusInfo (100)` |
| Equipment | 1 | 100 | `EquipmentItemChangeInfo (100)` |
| QuestRestrict | 1 | 96 | `QuestRestrictInfo (96)` |
| Avatar | 2 | 92 | `AvatarAssistItemInfo (10)`, `AvatarDecompositionInfo (82)` |
| Training | 1 | 91 | `TrainingGroundUsableItemInfo (91)` |
| Connect | 2 | 89 | `ConnectCategory (55)`, `ConnectCategoryInfo (34)` |
| Mail | 1 | 87 | `MailTradeCondition (87)` |
| Coupon | 1 | 84 | `CouponAlertInfo (84)` |
| Craftable | 1 | 82 | `CraftableEquipment (82)` |
| Building | 1 | 79 | `BuildingNodeInfo (79)` |
| RGB | 1 | 78 | `RGBInfo (78)` |
| SimulationSpirit | 1 | 74 | `SimulationSpiritInjectionInfo (74)` |
| Periodic | 1 | 70 | `PeriodicMissionInfo (70)` |
| Replaceable | 1 | 70 | `ReplaceableMaterialInfo (70)` |
| Object | 3 | 63 | `ObjectInfo (51)`, `ObjectRarityRepairInfo (6)`, `ObjectRepairInfo (6)` |
| Core | 2 | 60 | `CoreBoostInfo (2)`, `CoreBoostQuestInfo (58)` |
| ExpeditionLevel | 1 | 60 | `ExpeditionLevelUpExpInfo (60)` |
| GuildMission | 1 | 59 | `GuildMissionInfo (59)` |
| RelationshipPostfix | 1 | 55 | `RelationshipPostfixNameInfo (55)` |
| Consumable | 2 | 54 | `ConsumableClassInfo (40)`, `ConsumableGroupInfo (14)` |
| PetPreschool | 2 | 53 | `PetPreschoolExpInfo (50)`, `PetPreschoolSnackInfo (3)` |
| Start | 2 | 50 | `StartMovieInfo (25)`, `StartMovieSetting (25)` |
| ExpeditionChar | 1 | 48 | `ExpeditionCharIndividualityInfo (48)` |
| SimulationGemstone | 1 | 48 | `SimulationGemstoneInfo (48)` |
| WeeklyAchievement | 2 | 48 | `WeeklyAchievementGoalInfo (12)`, `WeeklyAchievementInfo (36)` |
| RelationshipSkill | 2 | 46 | `RelationshipSkillInfo (30)`, `RelationshipSkillPartnerInfo (16)` |
| GuildSkill | 2 | 42 | `GuildSkillInfo (11)`, `GuildSkillRankInfo (31)` |
| EquipItem | 1 | 39 | `EquipItemOverrideInfo (39)` |
| Decomposition | 1 | 36 | `DecompositionItemRecipeInfo_Client (36)` |
| Guaranteed | 1 | 35 | `GuaranteedDropQuestInfo (35)` |
| Costume | 1 | 33 | `CostumeOverrideInfo (33)` |
| GuildSearch | 1 | 30 | `GuildSearchTag (30)` |
| Customize | 1 | 28 | `CustomizeBaseCostumeInfo (28)` |
| RelationshipCall | 1 | 28 | `RelationshipCallFriendinfo (28)` |
| RelationshipCharacter | 1 | 28 | `RelationshipCharacterCostume (28)` |
| Block | 1 | 27 | `BlockAttributeInfo (27)` |
| Pvp | 2 | 27 | `PvpScheduleInfo (22)`, `PvpScheduleRewardInfo (5)` |
| SynthesisRank | 2 | 27 | `SynthesisRankBonusLockCost (20)`, `SynthesisRankBonusStatInfo (7)` |
| ItemCategory | 1 | 26 | `ItemCategoryBlockInfo (26)` |
| Heroes | 1 | 25 | `HeroesPaymentInfo (25)` |
| AttendanceStamp | 1 | 24 | `AttendanceStamp (24)` |
| ItemGrowth | 2 | 24 | `ItemGrowthInfo (2)`, `ItemGrowthStatInfo (22)` |
| UI | 1 | 24 | `UIOpenCondition (24)` |
| Bless | 1 | 22 | `BlessStoneInfo (22)` |
| RelationshipGift | 1 | 22 | `RelationshipGiftInfo (22)` |
| Ranker | 1 | 21 | `RankerIconInfo (21)` |
| Title | 1 | 21 | `TitleColorInfo (21)` |
| ExpeditionMember | 1 | 20 | `ExpeditionMemberBonusInfo (20)` |
| SynthesisUpgrade | 1 | 20 | `SynthesisUpgrade (20)` |
| EnhanceJump | 1 | 19 | `EnhanceJumpToLevelInfo (19)` |
| No | 1 | 19 | `NoColorChange (19)` |
| ExpeditionSkill | 1 | 17 | `ExpeditionSkillInfo (17)` |
| SimulationExpedition | 1 | 15 | `SimulationExpeditionInfo (15)` |
| Cadet | 1 | 14 | `CadetBadgeExtendInfo (14)` |
| Notify | 1 | 14 | `NotifyPopupInfo (14)` |
| Teleport | 1 | 14 | `TeleportScrollInfo (14)` |
| Trade | 2 | 14 | `TradeMiniPopupItemInfo (12)`, `TradeRelatedItemInfo (2)` |
| AssignmentGroup | 1 | 13 | `AssignmentGroupInfo (13)` |
| Hot | 1 | 13 | `HotTimeEventInfo (13)` |
| ReforgeRune | 1 | 13 | `ReforgeRuneGroupInfo (13)` |
| Make | 1 | 12 | `MakeColorAmpleInfo (12)` |
| MateInfo | 1 | 12 | `MateInfo (12)` |
| Ornament | 2 | 12 | `OrnamentAcquireInfo (6)`, `OrnamentInfo (6)` |
| EnchantRune | 1 | 11 | `EnchantRuneInfo (11)` |
| Wallet | 1 | 11 | `WalletTradableItemInfo (11)` |
| Fatigue | 1 | 9 | `FatigueReduceInfo (9)` |
| GuildGeneral | 1 | 7 | `GuildGeneralInfo (7)` |
| SimulationEqual | 1 | 7 | `SimulationEqualQuestTitleInfo (7)` |
| GuildFarm | 2 | 6 | `GuildFarmCropInfo (4)`, `GuildFarmHelpInfo (2)` |
| QuestBonus | 1 | 6 | `QuestBonusSailingInfo (6)` |
| SimulationStatus | 1 | 6 | `SimulationStatusEffectInfo (6)` |
| Cash | 1 | 5 | `CashOutInfo (5)` |
| ExpeditionRelic | 1 | 5 | `ExpeditionRelicPointLimitInfo (5)` |
| AssignmentReward | 1 | 4 | `AssignmentRewardInfo (4)` |
| BattlePath | 1 | 4 | `BattlePathInfo (4)` |
| GuildPermission | 1 | 4 | `GuildPermission (4)` |
| QuestCount | 1 | 4 | `QuestCountSharingGroupInfo (4)` |
| Sub | 1 | 4 | `SubCharacterBuff (4)` |
| EnchantDig | 2 | 3 | `EnchantDigCouponInfo (1)`, `EnchantDigCouponTargetInfo (2)` |
| EnchantStat | 1 | 3 | `EnchantStatGroupInfo (3)` |
| EnhanceEssence | 1 | 3 | `EnhanceEssenceInfo (3)` |
| SynthesisSupport | 1 | 3 | `SynthesisSupportItem (3)` |
| Chat | 1 | 2 | `ChatUseItemWithTargetInfo (2)` |
| GuildGrade | 1 | 2 | `GuildGradeRestrictionInfo (2)` |
| Burn | 1 | 1 | `BurnExceptionItemCategory (1)` |


## Leitura

- **Reforja, afinação e raridade** (`Reforge*`, `ItemTuning*`, `ItemRarityUp*`, `EnhanceAccessory*`, `EnchantRune*`): progressão de equipamento posterior ao 1.69. As armas e armaduras novas funcionam sem elas, pelo Enhance/Enchant do B3.
- **Ein Lacher, Redeemers, raids semanais, Mirage Tower, Shadow Raid** (`EqualQuest*`, `SuicideSquad*`, `WeeklyRaid*`, `MirageTower*`, `ShadowRaid*`): modos com regras próprias de entrada e recompensa; cada um tem documento nesta pasta.
- **Passe de batalha, Hero Path/Jump, missões de crescimento, guias** (`BattlePass*`, `HeroPath*`, `HeroJump*`, `GrowthMission*`, `MissionGuide*`, `PlayGuide*`): sistemas de retenção do NA; fora do objetivo de paridade com o 1.69.
- **Relacionamento, expedição, companheiros** (`Relationship*`, `Assignment*`, `Expedition*`, `Mate*`): NPCs companheiros e missões de designação; classe nativa `CNPC_Mate`/`CNPC_Companion` só no NA.
- **Guilda** (`GuildHouse*`, `GuildFarm*`, `GuildSkill*`, `GuildMission*`): casa de guilda (`g01.bsp`) e habilidades; o 1.69 tem só o básico (B5 social).
- **Roupas e tinturas** (`Dress*`, `ChangeAvatar*`, `AvatarDecomposition*`, `InventoryAvatar*`): guarda-roupa e síntese do NA.
