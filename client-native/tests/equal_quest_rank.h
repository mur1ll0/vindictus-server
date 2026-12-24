// The rankings of Ein Lacher in the patched client: what is asked of the server byte by byte, its five messages, and the two windows. Part of
// equal_quest.h, whose windows, language and character it uses.
#pragma once

namespace lacher {
using Bytes = std::vector<unsigned char>;
static std::vector<Bytes> asked;
static bool linked = true;
static bool __fastcall is_linked(void* self, void*) { return self == &network_table && linked; }
static size_t taken_when_asked;
static void __fastcall send_packet(void* self, void*, unsigned char*** packet) {
    asked.push_back(self == &network_table ? Bytes((*packet)[0], (*packet)[1]) : Bytes{}), taken_when_asked = taken.size();
}
static const char* __fastcall name_of_character(void*, void*) { return "Me"; }
static void* name_methods[3] = {nullptr, nullptr, reinterpret_cast<void*>(name_of_character)};
static void** name_holder = name_methods;
static void* identity[0x10];
static void* __fastcall the_identity(void*, void*) { return identity; }
static void* identity_methods[2] = {nullptr, reinterpret_cast<void*>(the_identity)};
static void** identity_holder = identity_methods;
static struct { int unused[3]; float now; } clock_of_game;

// The fields of a message, as the server writes them
struct Fields {
    Bytes bytes;
    Fields& byte(int value) { return bytes.push_back(static_cast<unsigned char>(value)), *this; }
    Fields& number(int value) { for (int shift = 24; shift >= 0; shift -= 8) byte(value >> shift); return *this; }
    Fields& count(size_t value) { return value < 0x80 ? byte(int(value)) : value < 0x800 ? byte(0xc0 | int(value >> 6)).byte(0x80 | (value & 0x3f)) : byte(0xe0).byte(0x80 | int(value >> 6)).byte(0x80 | (value & 0x3f)); }
    Fields& text(const std::string& value) { count(value.size() + 1); for (char letter : value) byte(letter); return *this; }
    Fields& row(int id, const char* weapon, int rank, int previous, int score, const std::string& name, int time) {
        return byte(1).number(77).number(id).text(weapon).number(rank).number(previous).number(score).text(name).number(time);
    }
    Fields& own(const char* weapon, int rank, int score, int time) { return byte(1).number(77).text(weapon).number(rank).number(score).number(time); }
};

template <class Check, class Named, class Put>
static void rankings(unsigned char* dll, Check&& check, Named&& dialog_named, Put&& put) {
    using Lines = std::vector<std::string>;
    const std::string R = "EqualQuestDialog_LevelRank.", T = "EqualQuestTotalRankDialog.", L = "EqualQuestDialog_List.", A = "EqualQuestDialog_Achievement.";
    const Bytes BATTLE = {0x40, 0xc7, 0x40, 0x4d, 0xec, 0xef, 0x3a, 0x92, 0x84, 0x38, 0x79, 0x49, 0xd3, 0x96, 0x7d, 0x3a};
    const Bytes HISTORY = {0xab, 0x75, 0x7a, 0xb9, 0x5d, 0xb5, 0x32, 0xd2, 0x87, 0x88, 0xd7, 0x09, 0x6c, 0xaf, 0x8b, 0xed};
    const Bytes CURRENT = {0x8c, 0xdb, 0xb3, 0x05, 0xd3, 0x07, 0x30, 0x6b, 0x8f, 0xab, 0x01, 0x40, 0xa0, 0x6d, 0x49, 0x9e};
    const Bytes MOVES = {0x99, 0xab, 0x3c, 0x76, 0xb8, 0xb3, 0x31, 0x27, 0xa2, 0x8c, 0x11, 0x1b, 0xc6, 0x8d, 0x10, 0x91};
    const Bytes REFUSAL = {0x01, 0x4e, 0x0a, 0xba, 0x63, 0x77, 0x3e, 0x0c, 0xa4, 0x1e, 0xce, 0x73, 0x5f, 0x97, 0x8b, 0x03};
    const Bytes ASK_BATTLE = {0x25, 0x17, 0x7b, 0x49, 0x9e, 0x5e, 0x3d, 0xfc, 0x92, 0x89, 0xc9, 0x25, 0x7f, 0x87, 0x87, 0x25};
    const Bytes ASK_MOVES = {0x9e, 0xb0, 0x07, 0x4b, 0x86, 0xe4, 0x3d, 0x51, 0x9e, 0x9b, 0x0e, 0xc9, 0x56, 0x49, 0xb0, 0x0b};
    const Bytes ASK_PAGE = {0x91, 0x64, 0x2a, 0x56, 0xf9, 0x1e, 0x30, 0xeb, 0x8e, 0x29, 0x81, 0x73, 0x8e, 0xd2, 0x96, 0x97};
    const Bytes ASK_NAME = {0x24, 0x81, 0xc6, 0x37, 0x26, 0x87, 0x34, 0x03, 0xaa, 0x1b, 0x4e, 0xca, 0x2d, 0x96, 0x1d, 0x9c};
    const auto handler_of = [&](const Bytes& guid) -> void* {
        const unsigned char kept[] = {guid[3], guid[2], guid[1], guid[0], guid[5], guid[4], guid[7], guid[6]};
        for (auto& one : taken) if (one.where == &handlers_map && !std::memcmp(one.guid, kept, 8) && !std::memcmp(one.guid + 8, guid.data() + 8, 8)) return one.handler;
        return nullptr;
    };
    void *const battle_ranks = handler_of(BATTLE), *const history = handler_of(HISTORY), *const current = handler_of(CURRENT), *const moves = handler_of(MOVES), *const refusal = handler_of(REFUSAL);
    void *const list_panel = dialog_named("EqualQuestDialog_List"), *const medal_panel = dialog_named("EqualQuestDialog_Achievement"), *const detail = dialog_named("MyQuestDetailDialog");
    void *const battle_panel = dialog_named("EqualQuestDialog_LevelRank"), *const total_panel = dialog_named("EqualQuestTotalRankDialog");
    check(battle_ranks && history && current && moves && refusal, "the five messages of the rankings are taken");
    check(battle_panel && total_panel && detail, "the two windows of the rankings answer to their films");
    if (!battle_ranks || !history || !current || !moves || !refusal || !battle_panel || !total_panel || !detail) return;
    const auto body = [](Bytes guid, const Bytes& rest) { return guid.push_back(1), guid.insert(guid.end(), rest.begin(), rest.end()), guid; };
    const auto packet = [&](const Bytes& guid, const Bytes& rest) {  // What goes to the server: header, category 0, length, and the message
        const Bytes whole = body(guid, rest);
        Bytes all(10, 0);
        return all[9] = static_cast<unsigned char>(whole.size()), all.insert(all.end(), whole.begin(), whole.end()), all;
    };
    const auto tell = [&](void* handler, const Bytes& guid, const Fields& fields) { told.clear(), deliver(handler, body(guid, fields.bytes)); };
    const auto command = [&](void* panel, const char* name, const char* text) { told.clear(), asked.clear(), send(panel, name, text); };
    const auto of_list = [&](const char* text) { command(list_panel, "EqualQuestDialog_List", text); };
    const auto of_battle = [&](const char* text) { command(battle_panel, "EqualQuestDialog_LevelRank", text); };
    const auto of_total = [&](const char* text) { command(total_panel, "EqualQuestTotalRankDialog", text); };
    const auto of_medals = [&](const char* text) { command(medal_panel, "EqualQuestDialog_Achievement", text); };
    const auto of_detail = [&](const char* text) { command(detail, "MyQuestDetailDialog", text); };
    // The header is not ours to write: only what follows it is looked at
    const auto one_asked = [&](const Bytes& wanted) { return asked.size() == 1 && asked[0].size() == wanted.size() && std::equal(wanted.begin() + 8, wanted.end(), asked[0].begin() + 8); };

    network_methods[17] = reinterpret_cast<void*>(send_packet);
    parts[12] = &identity_holder, identity[6] = &name_holder;
    put(0x38c8f09c, &clock_of_game), clock_of_game.now = 100;
    auto& weapon = *reinterpret_cast<int*>(player + 0x4b68);
    weapon = 2, class_name = "Vella", quest_set = 4000, game_state = 0x11, open_panels.clear();
    const Bytes days_guid = {0x07, 0x8e, 0x7e, 0xe3, 0x91, 0x4f, 0x3f, 0x88, 0x8c, 0xd6, 0x8a, 0x81, 0x86, 0xe7, 0x2c, 0xdf};
    deliver(handler_of(days_guid), body(days_guid, {3, 0, 0, 0, 12, 1, 0, 1, 0, 0, 0, 2, 1, 0, 1}));
    const auto list_of = [&](bool bear, bool mankind) {
        Lines rows;
        for (auto& line : told) if (line.find(L + "AddEqualQuestList") == 0) rows.push_back(line);
        const auto lost = [](const std::string& row) { return row.substr(row.size() - 5, 3) == "yes"; };  // The eighth of nine values
        return rows.size() == 2 && lost(rows[0]) == bear && lost(rows[1]) == mankind;
    };

    // --- A server without rankings ---
    open_panels = {"EqualQuestDialog_List"}, of_list("ShowQuestDetail.quest_bear_return_equal");
    check(told == Lines{"MyQuestDetailDialog on", "detail quest_bear_return_equal 0"} && asked.empty(), "without rankings a battle has only its detail, and nothing is asked");
    of_list("ResetFilter"), check(asked.empty() && list_of(false, false), "nor by the list");
    of_medals("OnShow"), check(told[1] == A + "InitTotalRankState no", "the button of the ranking is off");
    of_total("QeuryRealtimeRank.5.2.0.7"), check(told == Lines{T + "UnblockRankList"} && asked.empty(), "a window opened by another way is not left waiting");
    of_total("QeuryRankByName.Me.5.2.7"), check(told == Lines{T + "UnblockRankList"} && asked.empty(), "nor by a name");
    of_battle("OnShow"), check(told.size() == 6 && told[1] == R + "UnblockRankList" && told[4] == R + "SetMyRecord -1 0", "nor the one of a battle");
    open_panels = {"EqualQuestDialog_List"}, of_detail("OnShow"), check(told.empty(), "the detail opens as before");
    of_detail("OnHide"), check(told == Lines{"EqualQuestDialog_Achievement on"}, "the medals come back when the detail closes");
    open_panels = {"EqualQuestDialog_List", "CreateShipDialog"}, of_detail("OnHide"), check(told.empty(), "not over a ship being made");
    open_panels.clear(), of_detail("OnHide"), check(told.empty(), "nor without the list");

    // --- The total at the start of the day turns them on ---
    Fields total;
    total.count(6).row(5, "DUALBLADE", 1, 0, 900, "Ann", 0).row(5, "DUALSWORD", 1, 0, 800, "Bob", 0).row(5, "DUALBLADE", 3, 0, 700, "Me", 0).row(9, "PHANTOMDAGGER", 6, 0, 600, "Cid", 0).row(5, "DUALBLADE", 11, 0, 500, "Dan", 0);
    total.count(3).own("DUALSWORD", 4, 321, 0).own("DUALBLADE", 3, 700, 0);
    for (size_t size = 0; size < total.bytes.size(); ++size) tell(history, HISTORY, {Bytes(total.bytes.begin(), total.bytes.begin() + size)});
    open_panels = {"EqualQuestDialog_Achievement"};
    of_medals("OnShow"), check(told[1] == A + "InitTotalRankState no", "a message that is not whole does not turn them on");
    tell(history, HISTORY, total), check(told == Lines{A + "InitTotalRankState yes"}, "the button of the ranking goes on");
    tell(history, HISTORY, total), check(told.empty(), "once");
    of_medals("OnShow"), check(told[1] == A + "InitTotalRankState yes", "and is on when the medals open");
    game_state = 1, of_medals("OnShow"), check(told[1] == A + "InitTotalRankState no", "but not out of the game"), game_state = 0x11;
    open_panels = {"EqualQuestDialog_List", "EqualQuestDialog_LevelRank"}, of_medals("OnShow"), check(told[0] == "EqualQuestDialog_LevelRank off", "the medals take the place of the ranking of a battle");
    of_medals("ShowRankingDialog"), check(told == Lines{"EqualQuestTotalRankDialog on"}, "its button");

    // --- The window of the total ---
    const Lines of_blade = {T + "ClearHistoryRankItem", T + "AddHistoryRankItem 1 'Ann' 3 900", T + "AddHistoryRankItem 3 'Me' 2 700", T + "AddHistoryRankItem 11 'Dan' 0 500", T + "ArrangeHistoryRankItem", T + "UnblockRankList"};
    Lines opened = {T + "ClearCharacterCategory", T + "AddCharacterCategory 5 1 'Vella! (#GameUI_Heroes_Weapon_1st_Vella)'", T + "AddCharacterCategory 5 2 'Vella! (Chain Blades)'",
                    T + "AddCharacterCategory 9 1 'Hagie!'", T + "ArrangeCharacterCategory 5 2", T + "SetMyCharacterInfo 5 2 'Me' 3 700"};
    opened.insert(opened.end(), of_blade.begin(), of_blade.end());
    of_total("OnShow"), check(told == opened && asked.empty(), "the classes, the own place and the start of the day");
    of_total("QeuryHistoryRank.5.1"), check(told == Lines{T + "ClearHistoryRankItem", T + "AddHistoryRankItem 1 'Bob' 3 800", T + "ArrangeHistoryRankItem", T + "UnblockRankList"} && asked.empty(), "the other weapon");
    of_total("QeuryHistoryRank.9.1"), check(told.size() == 4 && told[1] == T + "AddHistoryRankItem 6 'Cid' 1 600", "another class");
    of_total("QeuryHistoryRank.x"), check(told.size() == 4 && told[1] == T + "AddHistoryRankItem 6 'Cid' 1 600", "a command that is not right keeps the one there was");
    open_panels = {"EqualQuestTotalRankDialog"}, of_total("QeuryHistoryRank.5.2"), tell(history, HISTORY, Fields().count(2).row(5, "DUALBLADE", 2, 0, 1, "New", 0).count(1));
    check(told == Lines{T + "SetMyCharacterInfo 5 2 'Me' 0 0", T + "ClearHistoryRankItem", T + "AddHistoryRankItem 2 'New' 3 1", T + "ArrangeHistoryRankItem", T + "UnblockRankList"}, "an open window shows the day that begins, and nothing stays");
    tell(history, HISTORY, total), told.clear();

    of_total("QeuryRealtimeRank.5.2.0.7");
    check(told.empty() && one_asked(packet(ASK_PAGE, Fields().number(5).text("DUALBLADE").number(1).number(7).bytes)), "the first page is asked as 1");
    linked = false, of_total("QeuryRealtimeRank.5.2.0.7"), check(told == Lines{T + "UnblockRankList"} && asked.empty(), "without a connection nothing is asked, and the window does not wait"), linked = true;
    of_total("QeuryRealtimeRank.5.1.12.7"), check(one_asked(packet(ASK_PAGE, Fields().number(5).text("DUALSWORD").number(13).number(7).bytes)), "another page");
    for (const char* wrong : {"QeuryRealtimeRank.5.3.0.7", "QeuryRealtimeRank.7.1.0.7", "QeuryRealtimeRank.9.2.0.7", "QeuryRealtimeRank.5.2.0", "QeuryRealtimeRank.5.2.-1.7", "QeuryRealtimeRank."})
        of_total(wrong), check(told == Lines{T + "UnblockRankList"} && asked.empty(), wrong);
    of_total("QeuryRankByName.Z\xc3\xa9.9.1.7"), check(told.empty() && one_asked(packet(ASK_NAME, Fields().number(9).text("PHANTOMDAGGER").text("Z\xc3\xa9").number(7).bytes)), "a name");
    for (const std::string& wrong : {std::string("QeuryRankByName..5.2.7"), std::string("QeuryRankByName.Me"), "QeuryRankByName." + std::string(64, 'x') + ".5.2.7"})
        of_total(wrong.c_str()), check(told == Lines{T + "UnblockRankList"} && asked.empty(), wrong.c_str());
    of_total(("QeuryRankByName." + std::string(63, 'x') + ".5.2.7").c_str());
    check(one_asked(packet(ASK_NAME, Fields().number(5).text("DUALBLADE").text(std::string(63, 'x')).number(7).bytes)), "the longest name");
    of_total("ShowInventory.Ann"), check(told.empty() && asked.empty(), "a button the NA does not answer either");
    of_total("ShowMessageBoxNotFound"), check(told == Lines{"message GameUI_Heroes_System GameUI_Heroes_EqualQuestTotalRank_MessageBox_RankNotFound 1 1"}, "a name that is not there");

    const Fields page = Fields().number(2).number(30).count(3).row(5, "DUALBLADE", 8, 9, 70, "Eve", 0).row(5, "DUALBLADE", 9, 0, 60, std::string(63, 'n'), 0);
    const Lines of_page = {T + "ClearRealtimeRankItem", T + "AddRealtimeRankItem 8 9 'Eve' 70", T + "AddRealtimeRankItem 9 0 '" + std::string(63, 'n') + "' 60", T + "ArrangeRealtimeRankItem 1 30", T + "UnblockRankList"};
    tell(current, CURRENT, page), check(told == of_page, "a page: from 0 for the film, and how many rows there are in all");
    open_panels.clear(), tell(current, CURRENT, page), check(told.empty(), "with the window closed nothing is shown"), open_panels = {"EqualQuestTotalRankDialog"};
    for (size_t size = 0; size < page.bytes.size(); ++size) tell(current, CURRENT, {Bytes(page.bytes.begin(), page.bytes.begin() + size)}), check(told.empty(), "a page that is not whole is thrown away");
    tell(current, CURRENT, Fields().number(1).number(1).count(2).row(5, "DUALBLADE", 1, 0, 1, std::string(64, 'n'), 0)), check(told.empty(), "and one with a name too long");
    Fields many = Fields().number(1).number(33).count(33), more = Fields().number(1).number(33).count(34);
    for (int i = 0; i < 33; ++i) { if (i < 32) many.row(5, "DUALBLADE", i + 1, 0, 1, "n", 0); more.row(5, "DUALBLADE", i + 1, 0, 1, "n", 0); }
    tell(current, CURRENT, many), check(told.size() == 35, "the longest page"), tell(current, CURRENT, more), check(told.empty(), "one more row is refused");
    tell(current, CURRENT, Fields().number(1).number(0).count(1)), check(told == Lines{T + "ClearRealtimeRankItem", T + "ArrangeRealtimeRankItem 0 0", T + "UnblockRankList"}, "a ranking without anyone");

    {
        Fields most = Fields().count(513), over = Fields().count(514);
        for (int i = 0; i < 513; ++i) { if (i < 512) most.row(5, "DUALBLADE", i + 1, 0, 1, "n", 0); over.row(5, "DUALBLADE", i + 1, 0, 1, "n", 0); }
        tell(history, HISTORY, over.count(1)), check(told.empty(), "too many rows of the day are refused");
        tell(history, HISTORY, most.count(1)), check(told.size() == 516, "the most of them");
        Fields owns = Fields().count(1).count(66);
        for (int i = 0; i < 65; ++i) owns.own("DUALBLADE", 1, 1, 1);
        tell(history, HISTORY, owns), check(told.empty(), "too many own places too"), tell(history, HISTORY, total);
    }

    // --- The weapon changes ---
    using Proxy = void(__cdecl*)(const void*, void*, int*);
    const Proxy proxy = *reinterpret_cast<Proxy*>(dll + 0xe82938 + 0x20);
    const int first[] = {0, 1}, second[] = {0, 2};
    open_panels = {"EqualQuestTotalRankDialog"}, told.clear(), proxy(first, player, &weapon);
    check(weapon == 1 && told == Lines{T + "SetMyCharacterInfo 5 1 'Me' 4 321"}, "the own place is the one of the weapon");
    told.clear(), proxy(first, player, &weapon), check(told.empty(), "the same weapon changes nothing");
    open_panels = {"EqualQuestDialog_List"}, proxy(second, player, &weapon);
    check(weapon == 2 && told.size() == 5 && told[0] == L + "SetDisplayName 'Vella! (Chain Blades)'" && told[1] == L + "ClearEqualQuestList", "the list has the stars of the weapon");
    open_panels.clear(), told.clear(), proxy(first, player, &weapon), proxy(second, player, &weapon), check(told.empty() && weapon == 2, "with the panels closed it only changes");

    // --- The battles where a position was lost ---
    open_panels = {"EqualQuestDialog_List"};
    const Bytes moves_asked = packet(ASK_MOVES, Fields().number(5).text("DUALBLADE").bytes);
    of_list("OnShow"), check(one_asked(moves_asked), "the list asks for them");
    of_list("ResetFilter"), check(one_asked(moves_asked), "and again while there is no answer");
    const Fields lost = Fields().number(5).text("DUALBLADE").count(4).number(2).number(-1).number(12).number(3).number(999).number(-4);
    for (size_t size = 0; size < lost.bytes.size(); ++size) tell(moves, MOVES, {Bytes(lost.bytes.begin(), lost.bytes.begin() + size)}), check(told.empty(), "an answer that is not whole is thrown away");
    tell(moves, MOVES, Fields().number(5).text("SPOON").count(1)), check(told.empty(), "and one of an unknown weapon");
    tell(moves, MOVES, lost), check(list_of(true, false), "a position lost, and one gained");
    of_list("ResetFilter"), check(asked.empty() && list_of(true, false), "what is known is not asked");
    weapon = 1, of_list("ResetFilter"), check(one_asked(packet(ASK_MOVES, Fields().number(5).text("DUALSWORD").bytes)) && list_of(false, false), "the other weapon has its own"), weapon = 2;
    class_name = "Nobody", of_list("ResetFilter"), check(asked.empty(), "a class without a ranking"), class_name = "Vella";

    // --- The ranking of a battle ---
    const auto level_asked = [&](const char* type) { return packet(ASK_BATTLE, Fields().number(2).number(5).text(type).number(15).bytes); };
    const Lines shown_first = {"MyQuestDetailDialog on", "detail quest_bear_return_equal 0", L + "MarkQuestRankDownIcon 'quest_bear_return_equal'", "EqualQuestDialog_LevelRank on"};
    of_list("ShowQuestDetail.quest_bear_return_equal"), check(told == shown_first && one_asked(level_asked("DUALBLADE")), "a battle opens with its ranking");
    const auto character = R + "SetCharacterInfo 'Me' yes '#GameUI_Heroes_Weapon_1st_Vella' 'Chain Blades'";
    const Lines waiting = {R + "BlockRankList", R + "ClearLevelRankList", R + "RefreshScrollPane", R + "SetMyRecord -1 0", R + "SetDisplayWeaponType 2"};
    const auto after_character = [&](const Lines& rest) { Lines all = {character}; return all.insert(all.end(), rest.begin(), rest.end()), all; };
    of_battle("OnShow"), check(told == after_character(waiting), "it waits for the answer");
    told.clear(), of_list("ResetFilter"), check(list_of(false, false), "its mark goes away once it was seen"), open_panels = {"EqualQuestDialog_List", "EqualQuestDialog_LevelRank", "MyQuestDetailDialog"};
    const Fields ranks = Fields().number(2).number(5).text("DUALBLADE").number(15).count(3).row(5, "DUALBLADE", 1, 2, 990, "Ann", 1234).row(5, "DUALBLADE", 2, 1, 980, "Me", 2345).own("DUALBLADE", 2, 980, 2345);
    for (size_t size = 0; size < ranks.bytes.size(); ++size) tell(battle_ranks, BATTLE, {Bytes(ranks.bytes.begin(), ranks.bytes.begin() + size)}), check(told.empty(), "a ranking that is not whole is thrown away");
    const Lines filled = {R + "UnblockRankList", R + "ClearLevelRankList", R + "AddLevelRankList 1 'Ann' 1234 990", R + "AddLevelRankList 2 'Me' 2345 980", R + "RefreshScrollPane", R + "SetMyRecord 2345 980", R + "SetDisplayWeaponType 2"};
    tell(battle_ranks, BATTLE, ranks), check(told == filled, "the answer fills it");
    of_battle("ShowRankByWeaponType.2"), check(told == filled && asked.empty(), "a fresh answer is not asked again");
    of_battle("ShowRankByWeaponType.1"), check(told == Lines{R + "BlockRankList"} && one_asked(level_asked("DUALSWORD")), "the other weapon");
    tell(battle_ranks, BATTLE, ranks), check(told.size() == 5 && told[0] == R + "BlockRankList", "the answer of another choice does not take its place");
    tell(battle_ranks, BATTLE, Fields().number(2).number(5).text("DUALSWORD").number(15).count(1).byte(0));
    check(told == Lines{R + "UnblockRankList", R + "ClearLevelRankList", R + "RefreshScrollPane", R + "SetMyRecord -1 0", R + "SetDisplayWeaponType 1"}, "a ranking without anyone, nor the own place");
    of_battle("ShowRankByWeaponType.3"), check(told.empty() && asked.empty(), "a weapon the class does not have");
    clock_of_game.now = 109, of_battle("ShowRankByWeaponType.2"), check(told == filled && asked.empty(), "nine seconds later it is still good");
    clock_of_game.now = 110, of_battle("ShowRankByWeaponType.2"), check(told == Lines{R + "BlockRankList"} && one_asked(level_asked("DUALBLADE")), "ten seconds later it is asked again");
    clock_of_game.now = 5, of_battle("ShowRankByWeaponType.2"), check(one_asked(level_asked("DUALBLADE")), "and when the clock began again");
    Fields fifteen = Fields().number(2).number(5).text("DUALBLADE").number(15).count(16), sixteen = Fields().number(2).number(5).text("DUALBLADE").number(15).count(17);
    for (int i = 0; i < 16; ++i) { if (i < 15) fifteen.row(5, "DUALBLADE", i + 1, 0, 1, "n", 1); sixteen.row(5, "DUALBLADE", i + 1, 0, 1, "n", 1); }
    tell(battle_ranks, BATTLE, sixteen.byte(0)), check(told.empty(), "more rows than were asked are refused"), tell(battle_ranks, BATTLE, fifteen.byte(0)), check(told.size() == 20, "as many as were asked");
    // The oldest answer gives its place: two are there, and seven more come
    for (int i = 0; i < 7; ++i) tell(battle_ranks, BATTLE, Fields().number(100 + i).number(5).text("DUALBLADE").number(15).count(1).byte(0));
    clock_of_game.now = 105, of_battle("ShowRankByWeaponType.1"), check(told[0] == R + "UnblockRankList" && asked.empty(), "the second to come is still there");
    of_battle("ShowRankByWeaponType.2"), check(told == Lines{R + "BlockRankList"} && asked.size() == 1, "the first is not");

    of_list("ShowQuestDetail.quest_mankind_ingkells_equal");
    check(told.size() == 8 && told[0] == "detail quest_mankind_ingkells_equal 0" && told[2] == character && told[3] == R + "BlockRankList" && asked.size() == 1, "another battle in the open window");
    game_state = 1, open_panels = {"EqualQuestDialog_List"}, of_list("ShowQuestDetail.quest_bear_return_equal"), check(told.back().find(L + "MarkQuestRankDownIcon") == 0, "out of the game the window does not open"), game_state = 0x11;
    open_panels = {"EqualQuestDialog_List", "EqualQuestDialog_LevelRank"}, of_detail("OnHide"), check(told == Lines{"EqualQuestDialog_LevelRank off", "EqualQuestDialog_Achievement on"}, "it goes with the detail");
    open_panels = {"EqualQuestDialog_List", "EqualQuestDialog_LevelRank"}, of_list("ResetFilter"), check(told[0] == "EqualQuestDialog_Achievement on" && told[1] == "EqualQuestDialog_LevelRank off", "and with the filter");
    // As the film of the detail does when it is hidden: it must not bring the medals back over a list that is closing
    static void* closing_detail;
    closing_detail = detail, on_hide = [](const char* name) { if (!std::strcmp(name, "MyQuestDetailDialog")) send(closing_detail, name, "OnHide"); };
    open_panels = {"EqualQuestDialog_List", "EqualQuestDialog_LevelRank", "EqualQuestDialog_Achievement", "MyQuestDetailDialog"}, of_list("OnHide");
    check(told == Lines{"EqualQuestDialog_LevelRank off", "EqualQuestDialog_Achievement off", "MyQuestDetailDialog off"}, "everything goes with the list"), on_hide = nullptr;

    open_panels.clear(), tell(battle_ranks, BATTLE, ranks), of_battle("ShowRankByWeaponType.2"), check(told == filled && asked.empty(), "a ranking kept with the window closed");
    tell(history, HISTORY, total), of_battle("ShowRankByWeaponType.2"), check(told == Lines{R + "BlockRankList"} && one_asked(level_asked("DUALBLADE")), "a new day: the ranking of a battle is asked again");
    tell(history, HISTORY, total), open_panels = {"EqualQuestDialog_List"}, of_list("ResetFilter"), check(one_asked(moves_asked) && list_of(false, false), "a new day: the positions are asked again");
    tell(moves, MOVES, lost), check(list_of(true, false), "and nothing was seen yet");

    // --- A refusal ---
    open_panels = {"EqualQuestTotalRankDialog"}, tell(refusal, REFUSAL, Fields().text("NotExistsName"));
    check(told == Lines{T + "UnblockRankList", "message GameUI_Heroes_System GameUI_Heroes_EqaulQuestRank_NotExistsName 1 1"}, "why there is no answer");
    open_panels = {"EqualQuestDialog_LevelRank"}, tell(refusal, REFUSAL, Fields().text("QueryFailed")), check(told.size() == 3 && told[1] == R + "UnblockRankList", "the window of a battle does not wait either");
    tell(refusal, REFUSAL, Fields().text("")), check(told.empty(), "a refusal without a reason"), tell(refusal, REFUSAL, Fields().text(std::string(64, 'x'))), check(told.empty(), "nor with one too long");
    open_panels.clear();
}

// --- The character comes in ---
static unsigned char* entered_dll;
static bool makes_facade;
static void* __fastcall itself(void* self, void*) { return self; }
static void* __fastcall with_one(void* self, void*, int) { return self; }
static bool __fastcall no_feature(void*, void*, const char*) { return false; }
static void* __fastcall with_two(void* self, void*, const char*, int) { return self; }
static void __fastcall with_four(void*, void*, const char*, int, int, int) {}
static void* entry_methods[100];
static void** entry_table = entry_methods;
static void* feature_methods[7];
static void** feature_table = feature_methods;
static void* film_methods[5];
static void** film_table = film_methods;
static void* __cdecl entry_facade() {  // As 38224cd0: what it makes takes the handlers, only once
    if (makes_facade) makes_facade = false, reinterpret_cast<void*(__fastcall*)(void*, void*, void*)>(entered_dll + 0x3aaae0)(std::calloc(1, 0x400), nullptr, &network_table);
    return &entry_table;
}
static void* __cdecl entry_films() { return &film_table; }
static void __cdecl nothing() {}
static const char* __cdecl town_name() { return "colhen"; }
static int __cdecl same_name(const char* a, const char* b) { return _stricmp(a, b); }

template <class Check, class Stand, class Put>
static void entering(unsigned char* dll, Check&& check, Stand&& stand, Put&& put) {
    static int town[12];
    entered_dll = dll, town[11] = 1;
    for (void*& one : entry_methods) one = reinterpret_cast<void*>(itself);
    entry_methods[0] = reinterpret_cast<void*>(with_one), entry_methods[16] = reinterpret_cast<void*>(with_two);
    feature_methods[6] = reinterpret_cast<void*>(no_feature), film_methods[4] = reinterpret_cast<void*>(with_four);
    static void* engine_methods[8];
    static void** engine_table = engine_methods;
    engine_methods[7] = reinterpret_cast<void*>(with_one);
    put(0x38cd2f90, &feature_table), put(0x38cd2f0c, &engine_table), put(0x38e5d5d0, town);
    stand(0x38224cd0, entry_facade), stand(0x385f7ef0, entry_films), stand(0x382ba570, town_name), stand(0x38a5dfc6, same_name);
    for (unsigned address : {0x38242720, 0x3823ff60, 0x382f82a0, 0x382f7930, 0x382f5e10, 0x382f5cb0}) stand(address, nothing);
    network_methods[11] = reinterpret_cast<void*>(is_linked), network_methods[17] = reinterpret_cast<void*>(send_packet);
    const auto selected = reinterpret_cast<int(__cdecl*)()>(dll + 0x522140), created = reinterpret_cast<int(__cdecl*)()>(dll + 0x522040);
    const Bytes level = {0, 21, 0x5b, 0x0c, 0x6a, 0x1e, 0x3d, 0x7f, 0x4c, 0x52, 0x9a, 0x64, 0xe1, 0xf0, 0xb7, 0xc2, 0xd8, 0x93, 1, 0, 0, 0, 3};
    const auto announced = [&] { return asked.size() == 1 && asked[0].size() == 8 + level.size() && std::equal(level.begin(), level.end(), asked[0].begin() + 8); };

    taken.clear(), asked.clear();
    check(created() == 0xe && asked.empty(), "without the handlers nothing is announced");
    makes_facade = true;
    check(selected() == 0x11 && !makes_facade && announced(), "the character comes in: what this client understands is said once");
    check(!taken.empty() && taken_when_asked == taken.size(), "after every handler was taken");
    asked.clear(), check(selected() == 0x11 && announced(), "another character: again");
    asked.clear(), check(created() == 0xe && announced(), "and one that was just made");
    asked.clear(), linked = false, check(selected() == 0x11 && created() == 0xe && asked.empty(), "without a connection it goes on, and nothing is sent");
    linked = true, check(selected() == 0x11 && announced(), "the next time it is");
    asked.clear(), makes_facade = true, entry_facade(), check(asked.empty(), "taking the handlers does not send by itself: there may be no connection yet");
    taken.clear(), told.clear();
}
}  // namespace lacher
