// The rankings of Ein Lacher (NA client.dll): the one of a battle, beside its detail (1812b54c0, filled by 1812b8730), the total of a class
// and weapon (1808f9f30, filled by 1808fa4b0, 1808fa600 and 1808fa7d0), and the battles of the list where a position was lost (180485210).
//
// Nothing is asked and neither window opens until the server says something of the rankings: a server without them gets no message it does
// not know, and the button of the total stays off.
#include "../include/engine169.h"
#include "../include/equal_quest.h"
#include "../include/equal_quest_data.h"
#include "../include/message169.h"
#include "../include/quests.h"
#include "../include/scaleform.h"

CLIENT(388e6ac0, const char*, __cdecl, (int id));  // Name of a class
CLIENT_DATA(38c8f09c, void*);                      // The global variables of the game
CLIENT_DATA(38e82938, unsigned char);              // m_weaponType, among what the server says of a player

namespace {
using client::field;
using client::method;
using namespace scaleform;
using namespace equal_quest;
using message::Guid;
using message::Reader;

constexpr int BATTLE_COUNT = sizeof(BATTLES) / sizeof(BATTLES[0]);
constexpr int TWO = sizeof(CLASSES_WITH_TWO) / sizeof(CLASSES_WITH_TWO[0]), ONE = sizeof(CLASSES_WITH_ONE) / sizeof(CLASSES_WITH_ONE[0]);
static_assert(sizeof(WEAPONS_OF_TWO) / sizeof(WEAPONS_OF_TWO[0]) == TWO && sizeof(WEAPON_OF_ONE) / sizeof(WEAPON_OF_ONE[0]) == ONE);
constexpr int CLASS_IDS = 28;  // Of the NA; the 1.69 names the ones it has

bool said;  // The server has said something of the rankings
void* connection;

// --- The weapons, which the messages call by their type (180485c90) ---

const char* weapon_type(const char* of_class, int weapon) {
    for (int i = 0; i < TWO; ++i)
        if (same(of_class, CLASSES_WITH_TWO[i])) return weapon == 1 || weapon == 2 ? WEAPONS_OF_TWO[i][weapon - 1] : nullptr;
    for (int i = 0; i < ONE; ++i)
        if (same(of_class, CLASSES_WITH_ONE[i])) return weapon == 1 ? WEAPON_OF_ONE[i] : nullptr;
    return nullptr;
}
const char* weapon_type(int class_id, int weapon) {
    const char* name = client_388e6ac0(class_id);
    return name ? weapon_type(name, weapon) : nullptr;
}
int weapon_number(const char* type) {  // 0 when it is none of them
    for (const auto& weapons : WEAPONS_OF_TWO)
        for (int i = 0; i < 2; ++i)
            if (same(type, weapons[i])) return i + 1;
    for (const char* weapon : WEAPON_OF_ONE)
        if (same(type, weapon)) return 1;
    return 0;
}
int weapon_of(const Fighter& who) { return who.second ? 2 : 1; }

const char* character_name() {  // As 38340e30 gets it
    if (!data_38cd2f80) return "";
    const auto held = [](void* holder) { return method<void*(__fastcall*)(void*, void*)>(holder, 1)(holder, nullptr); };
    void* name = field<void*>(held(field<void*>(held(field<void*>(data_38cd2f80, 0x18)), 0x30)), 0x18);
    const char* text = method<const char*(__fastcall*)(void*, void*)>(name, 2)(name, nullptr);
    return text ? text : "";
}

// --- What the server said ---

struct Row {
    int class_id, weapon, rank, previous, score, time;
    char name[64];
};
struct Own {
    int weapon, rank, score, time;
};
void copy_rows(Row* to, const Row* from, int count) { client::copy(to, from, static_cast<unsigned>(count) * sizeof(Row)); }

constexpr int MOST_HISTORY = 512, MOST_OF_BATTLE = 15, MOST_OF_PAGE = 32, MOST_OWN = 64;
Row came[MOST_HISTORY];  // Rows of the message being read: they take their place only when the whole of it is right
int came_count;
Own own_came[MOST_OWN];
int own_came_count;

// {no reader found, class, weapon, position, position before, score, name, time} (180fa5300)
bool read_rows(Reader& reader, int most) {
    const unsigned rows = reader.count();
    came_count = 0;
    if (!reader.whole || rows > static_cast<unsigned>(most) + 1) return false;
    for (unsigned i = 1; i < rows && reader.whole; ++i) {
        if (!reader.byte()) continue;
        Row& row = came[came_count++];
        char weapon[32];
        reader.number();
        row.class_id = reader.number();
        reader.text(weapon, sizeof(weapon));
        row.weapon = weapon_number(weapon);
        row.rank = reader.number(), row.previous = reader.number(), row.score = reader.number();
        reader.text(row.name, sizeof(row.name));
        row.time = reader.number();
    }
    return reader.whole;
}
// {no reader found, weapon, position, score, time} (180fa5c70)
bool read_own(Reader& reader, Own& own) {
    own = {0, 0, 0, -1};
    if (!reader.byte()) return reader.whole;
    char weapon[32];
    reader.number();
    reader.text(weapon, sizeof(weapon));
    own.weapon = weapon_number(weapon), own.rank = reader.number(), own.score = reader.number(), own.time = reader.number();
    return reader.whole;
}

struct Key {
    int battle, class_id, weapon;
    bool operator==(const Key& other) const { return battle == other.battle && class_id == other.class_id && weapon == other.weapon; }
};

// The rankings of battles already answered. The NA keeps every one of them; the oldest gives its place here.
struct Answer {
    Key key;
    bool there;
    float when;
    int count;
    Row rows[MOST_OF_BATTLE];
    Own own;
};
constexpr int ANSWERS = 8;
Answer answers[ANSWERS];
int next_answer;
Key chosen;  // Of the window of the battle

// The total at the start of the day.
Row history[MOST_HISTORY];
int history_count;
Own own_total[MOST_OWN];
int own_count;
int history_class, history_weapon = 1;

// A page of the total as it is now.
Row current[MOST_OF_PAGE];
int current_count, current_page, current_total;

// Where a position was lost, for each weapon of the class of the character, and the battles whose ranking was seen after that.
struct Moves {
    int class_id;
    bool known, lost[BATTLE_COUNT], seen[BATTLE_COUNT];
};
Moves moves[2];
void forget(Moves& one, int class_id) {
    one.class_id = class_id, one.known = false;
    for (int i = 0; i < BATTLE_COUNT; ++i) field<volatile bool>(one.lost, i) = false, field<volatile bool>(one.seen, i) = false;
}
Moves& moves_of(int class_id, int weapon) {
    Moves& one = moves[weapon == 2];
    if (one.class_id != class_id) forget(one, class_id);
    return one;
}
int place_of(int battle) {
    for (int i = 0; i < BATTLE_COUNT; ++i)
        if (BATTLES[i].id == battle) return i;
    return -1;
}

Answer* answer_of(const Key& key) {
    for (Answer& answer : answers)
        if (answer.there && answer.key == key) return &answer;
    return nullptr;
}

// --- What is asked ---

constexpr Guid ASK_BATTLE = {0x25177b49, 0x9e5e, 0x3dfc, {0x92, 0x89, 0xc9, 0x25, 0x7f, 0x87, 0x87, 0x25}};
constexpr Guid ASK_MOVES = {0x9eb0074b, 0x86e4, 0x3d51, {0x9e, 0x9b, 0x0e, 0xc9, 0x56, 0x49, 0xb0, 0x0b}};
constexpr Guid ASK_PAGE = {0x91642a56, 0xf91e, 0x30eb, {0x8e, 0x29, 0x81, 0x73, 0x8e, 0xd2, 0x96, 0x97}};
constexpr Guid ASK_NAME = {0x2481c637, 0x2687, 0x3403, {0xaa, 0x1b, 0x4e, 0xca, 0x2d, 0x96, 0x1d, 0x9c}};

bool send(const Guid& guid, const message::Body& body) { return said && message::send(connection, guid, body); }

// 180486d70: whether the answer kept is still good; otherwise it is asked for.
bool ask_battle(const Key& key) {
    constexpr float KEPT = 10;  // EqualQuest_CacheInterval of the NA; the 1.69 has no such setting
    chosen = key;
    if (const Answer* answer = answer_of(key)) {
        const float now = field<float>(data_38c8f09c, 0xc);
        // Another map begins its clock again: an answer from later than now is an old one
        if (answer->when <= now && now < answer->when + KEPT) return true;
    }
    const char* type = weapon_type(key.class_id, key.weapon);
    if (type) send(ASK_BATTLE, message::Body().number(key.battle).number(key.class_id).text(type).number(MOST_OF_BATTLE));
    return false;
}

// --- The ranking of a battle ---

void fill_battle() {  // 1812b8730
    const Answer* answer = answer_of(chosen);
    call(answer || !said ? "EqualQuestDialog_LevelRank.UnblockRankList" : "EqualQuestDialog_LevelRank.BlockRankList");
    call("EqualQuestDialog_LevelRank.ClearLevelRankList");
    for (int i = 0; answer && i < answer->count; ++i) {
        const Row& row = answer->rows[i];
        const Value values[] = {number(row.rank), words(row.name), number(row.time), number(row.score)};
        call("EqualQuestDialog_LevelRank.AddLevelRankList", values, sizeof(values) / sizeof(values[0]));
    }
    call("EqualQuestDialog_LevelRank.RefreshScrollPane");
    const Value own[] = {number(answer ? answer->own.time : -1), number(answer ? answer->own.score : 0)};
    call("EqualQuestDialog_LevelRank.SetMyRecord", own, sizeof(own) / sizeof(own[0]));
    call("EqualQuestDialog_LevelRank.SetDisplayWeaponType", number(chosen.weapon));
}

void show_battle() {  // Its OnShow (1812b5fb0)
    const Fighter who = fighter();
    char first[256], second[256];
    const Line first_key = Line().add("#GameUI_Heroes_Weapon_1st_").add(who.name), second_key = Line().add("#GameUI_Heroes_Weapon_2nd_").add(who.name);
    const Value values[] = {words(character_name()), boolean(who.two_weapons), words(localized(first_key.text, first, sizeof(first))),
                            words(who.two_weapons ? localized(second_key.text, second, sizeof(second)) : "")};
    call("EqualQuestDialog_LevelRank.SetCharacterInfo", values, sizeof(values) / sizeof(values[0]));
    fill_battle();
}

// The number at the start of a text, which goes on after it and the dot that follows; -1 when there is none.
int number_in(const char*& text) {
    int value = 0, digits = 0;
    for (; *text >= '0' && *text <= '9' && digits < 9; ++text, ++digits) value = value * 10 + (*text - '0');
    if (!digits || (*text && *text != '.')) return -1;
    if (*text) ++text;
    return value;
}

void __fastcall on_battle(void*, void*, void*, const char*, const char* command) {
    if (same(command, "OnShow")) {
        show_battle();
    } else if (const char* weapon = after(command, "ShowRankByWeaponType.")) {
        const int wanted = number_in(weapon);
        if (!weapon_type(chosen.class_id, wanted)) return;
        if (ask_battle({chosen.battle, chosen.class_id, wanted}) || !said) return fill_battle();
        call("EqualQuestDialog_LevelRank.BlockRankList");
    }
}

// --- The total ---

int medal_of_rank(int rank) {  // RankerIconInfo of the NA, EqualQuestRank: 3 is gold
    return rank < 1 || rank > 10 ? 0 : rank <= 2 ? 3 : rank <= 5 ? 2 : 1;
}

void add_category(int class_id, int weapon, const char* text) {
    const Value values[] = {number(class_id), number(weapon), words(text)};
    call("EqualQuestTotalRankDialog.AddCharacterCategory", values, sizeof(values) / sizeof(values[0]));
}

void fill_categories() {  // 1808f9a80
    call("EqualQuestTotalRankDialog.ClearCharacterCategory");
    for (int id = 0; id < CLASS_IDS; ++id) {
        const char* name = client_388e6ac0(id);
        if (!name || !weapon_type(name, 1)) continue;
        char of_class[256], of_weapon[256];
        const char* title = localized(Line().add("#GameUI_").add(name).text, of_class, sizeof(of_class));
        if (!weapon_type(name, 2)) {
            add_category(id, 1, title);
            continue;
        }
        for (int weapon = 1; weapon <= 2; ++weapon) {
            const Line key = Line().add(weapon == 2 ? "#GameUI_Heroes_Weapon_2nd_" : "#GameUI_Heroes_Weapon_1st_").add(name);
            add_category(id, weapon, Line().add(title).add(" (").add(localized(key.text, of_weapon, sizeof(of_weapon))).add(")").text);
        }
    }
    const Fighter who = fighter();
    history_class = who.id, history_weapon = weapon_of(who);
    const Value values[] = {number(history_class), number(history_weapon)};
    call("EqualQuestTotalRankDialog.ArrangeCharacterCategory", values, sizeof(values) / sizeof(values[0]));
}

void fill_own() {  // 1808fa600
    const Fighter who = fighter();
    const int weapon = weapon_of(who);
    int rank = 0, score = 0;
    for (int i = 0; i < own_count; ++i)
        if (own_total[i].weapon == weapon) rank = own_total[i].rank, score = own_total[i].score;
    const Value values[] = {number(who.id), number(weapon), words(character_name()), number(rank), number(score)};
    call("EqualQuestTotalRankDialog.SetMyCharacterInfo", values, sizeof(values) / sizeof(values[0]));
}

void fill_history() {  // 1808fa4b0
    call("EqualQuestTotalRankDialog.ClearHistoryRankItem");
    for (int i = 0; i < history_count; ++i) {
        const Row& row = history[i];
        if (row.class_id != history_class || row.weapon != history_weapon) continue;
        const Value values[] = {number(row.rank), words(row.name), number(medal_of_rank(row.rank)), number(row.score)};
        call("EqualQuestTotalRankDialog.AddHistoryRankItem", values, sizeof(values) / sizeof(values[0]));
    }
    call("EqualQuestTotalRankDialog.ArrangeHistoryRankItem");
    call("EqualQuestTotalRankDialog.UnblockRankList");
}

void fill_current() {  // 1808fa7d0
    call("EqualQuestTotalRankDialog.ClearRealtimeRankItem");
    for (int i = 0; i < current_count; ++i) {
        const Row& row = current[i];
        const Value values[] = {number(row.rank), number(row.previous), words(row.name), number(row.score)};
        call("EqualQuestTotalRankDialog.AddRealtimeRankItem", values, sizeof(values) / sizeof(values[0]));
    }
    const Value page[] = {number(current_page), number(current_total)};  // The film makes the pages from how many rows there are
    call("EqualQuestTotalRankDialog.ArrangeRealtimeRankItem", page, sizeof(page) / sizeof(page[0]));
    call("EqualQuestTotalRankDialog.UnblockRankList");
}

bool ask_page(const char* what) {  // 180486b00
    const int class_id = number_in(what), weapon = number_in(what), page = number_in(what), size = number_in(what);
    const char* type = class_id < 0 ? nullptr : weapon_type(class_id, weapon);
    return type && page >= 0 && size > 0 && send(ASK_PAGE, message::Body().number(class_id).text(type).number(page + 1).number(size));
}

bool ask_name(const char* what) {  // 1804867c0
    char name[64];
    unsigned used = 0;
    for (; *what && *what != '.'; ++what) {
        if (used == sizeof(name) - 1) return false;
        field<volatile char>(name, used++) = *what;
    }
    name[used] = 0;
    if (!used || !*what++) return false;
    const int class_id = number_in(what), weapon = number_in(what), size = number_in(what);
    const char* type = class_id < 0 ? nullptr : weapon_type(class_id, weapon);
    return type && size > 0 && send(ASK_NAME, message::Body().number(class_id).text(type).text(name).number(size));
}

// Its film also sends ShowInventory.<name>, which the NA leaves without an answer: it wants a third piece the film does not send.
void __fastcall on_total(void*, void*, void*, const char*, const char* command) {
    if (same(command, "OnShow")) {
        fill_categories(), fill_own(), fill_history();
    } else if (const char* what = after(command, "QeuryHistoryRank.")) {
        const int class_id = number_in(what), weapon = number_in(what);
        if (class_id >= 0 && weapon > 0) history_class = class_id, history_weapon = weapon;
        fill_history();
    } else if (const char* page = after(command, "QeuryRealtimeRank.")) {
        // The film waits with its buttons off: what is not asked has no answer to turn them on
        if (!ask_page(page)) call("EqualQuestTotalRankDialog.UnblockRankList");
    } else if (const char* name = after(command, "QeuryRankByName.")) {
        if (!ask_name(name)) call("EqualQuestTotalRankDialog.UnblockRankList");
    } else if (same(command, "ShowMessageBoxNotFound")) {
        scaleform::message("GameUI_Heroes_System", "GameUI_Heroes_EqualQuestTotalRank_MessageBox_RankNotFound");
    }
}

// --- The messages ---

void heard() {
    if (said) return;
    said = true;
    if (shown(ACHIEVEMENT_PANEL)) show_ranking_button();
}

void __cdecl on_battle_ranks(void* packet, void*) {  // 180fa3b50
    Reader reader;
    if (!message::open(reader, packet)) return;
    Key key;
    char weapon[32];
    key.battle = reader.number(), key.class_id = reader.number();
    reader.text(weapon, sizeof(weapon));
    key.weapon = weapon_number(weapon);
    reader.number();
    Own own;
    if (!read_rows(reader, MOST_OF_BATTLE) || !read_own(reader, own) || !key.weapon) return;
    Answer* answer = answer_of(key);
    if (!answer) answer = &answers[next_answer], next_answer = (next_answer + 1) % ANSWERS;
    answer->key = key, answer->there = true, answer->when = field<float>(data_38c8f09c, 0xc), answer->own = own;
    answer->count = came_count, copy_rows(answer->rows, came, came_count);
    heard();
    if (shown(RANK_PANEL)) fill_battle();
}

// 180fa3d40. The server sends it by itself, when the character comes in and when the day changes: what was known of the battles is old.
void __cdecl on_history(void* packet, void*) {
    Reader reader;
    if (!message::open(reader, packet) || !read_rows(reader, MOST_HISTORY)) return;
    const unsigned rows = reader.count();
    if (!reader.whole || rows > MOST_OWN + 1) return;
    own_came_count = 0;
    for (unsigned i = 1; i < rows; ++i) {
        Own own;
        if (!read_own(reader, own)) return;
        if (own.weapon) own_came[own_came_count++] = own;
    }
    copy_rows(history, came, came_count), history_count = came_count;
    client::copy(own_total, own_came, static_cast<unsigned>(own_came_count) * sizeof(Own)), own_count = own_came_count;
    for (Answer& answer : answers) answer.there = false;
    for (Moves& one : moves) forget(one, one.class_id);
    heard();
    if (shown(TOTAL_PANEL)) fill_own(), fill_history();
}

void __cdecl on_current(void* packet, void*) {  // 180fa4330
    Reader reader;
    if (!message::open(reader, packet)) return;
    const int page = reader.number(), total = reader.number();
    if (!read_rows(reader, MOST_OF_PAGE)) return;
    current_page = page > 0 ? page - 1 : 0, current_total = total > 0 ? total : 0;
    copy_rows(current, came, came_count), current_count = came_count;
    heard();
    if (shown(TOTAL_PANEL)) fill_current();
}

void __cdecl on_moves(void* packet, void*) {  // 180fa41e0
    static bool lost[BATTLE_COUNT];
    Reader reader;
    if (!message::open(reader, packet)) return;
    const int class_id = reader.number();
    char weapon[32];
    reader.text(weapon, sizeof(weapon));
    const int number = weapon_number(weapon);
    const unsigned rows = reader.count();
    if (!reader.whole || rows > 256 || !number) return;
    for (int i = 0; i < BATTLE_COUNT; ++i) field<volatile bool>(lost, i) = false;
    for (unsigned i = 1; i < rows; ++i) {
        const int place = place_of(reader.number()), change = reader.number();
        if (place >= 0) lost[place] = change < 0;
    }
    if (!reader.whole) return;
    Moves& one = moves_of(class_id, number);
    one.known = true;
    for (int i = 0; i < BATTLE_COUNT; ++i) field<volatile bool>(one.lost, i) = lost[i];
    heard();
    refresh_list();
}

void __cdecl on_refusal(void* packet, void*) {  // 180fa3f20
    Reader reader;
    char why[64];
    if (!message::open(reader, packet) || !reader.text(why, sizeof(why)) || !why[0]) return;
    heard();
    call("EqualQuestTotalRankDialog.UnblockRankList");
    if (shown(RANK_PANEL)) call("EqualQuestDialog_LevelRank.UnblockRankList");  // The NA leaves it waiting
    scaleform::message("GameUI_Heroes_System", Line().add("GameUI_Heroes_EqaulQuestRank_").add(why).text);
}

constexpr Guid BATTLE_RANKS = {0x40c7404d, 0xecef, 0x3a92, {0x84, 0x38, 0x79, 0x49, 0xd3, 0x96, 0x7d, 0x3a}};
constexpr Guid HISTORY = {0xab757ab9, 0x5db5, 0x32d2, {0x87, 0x88, 0xd7, 0x09, 0x6c, 0xaf, 0x8b, 0xed}};
constexpr Guid CURRENT = {0x8cdbb305, 0xd307, 0x306b, {0x8f, 0xab, 0x01, 0x40, 0xa0, 0x6d, 0x49, 0x9e}};
constexpr Guid MOVES = {0x99ab3c76, 0xb8b3, 0x3127, {0xa2, 0x8c, 0x11, 0x1b, 0xc6, 0x8d, 0x10, 0x91}};
constexpr Guid REFUSAL = {0x014e0aba, 0x6377, 0x3e0c, {0xa4, 0x1e, 0xce, 0x73, 0x5f, 0x97, 0x8b, 0x03}};

// --- The weapon of a player changed (180add070) ---

constexpr unsigned PROXY = 0x20;  // Of a property the client receives
using Proxy = void(__cdecl*)(const void* data, void* entity, int* out);
Proxy old_weapon_proxy;
void __cdecl weapon_proxy(const void* data, void* entity, int* out) {
    const int before = *out;
    old_weapon_proxy(data, entity, out);
    if (*out == before) return;
    refresh_list();
    if (shown(TOTAL_PANEL)) fill_own();
}

Dialog battle_dialog, total_dialog;
}  // namespace

bool equal_quest::has_ranking() { return said; }

void equal_quest::show_ranking_button() {
    call("EqualQuestDialog_Achievement.InitTotalRankState", boolean(said && quests::state_is(quests::IN_GAME)));
}

void equal_quest::ask_moves() {  // 180486f40
    const Fighter who = fighter();
    const char* type = weapon_type(who.name, weapon_of(who));
    if (type && !moves_of(who.id, weapon_of(who)).known) send(ASK_MOVES, message::Body().number(who.id).text(type));
}

bool equal_quest::lost_position(const Fighter& who, int battle) {
    const Moves& one = moves_of(who.id, weapon_of(who));
    const int place = place_of(battle);
    return place >= 0 && one.known && one.lost[place] && !one.seen[place];
}

void equal_quest::open_ranking(const char* quest) {  // 1812b5da0 and cc_equalqueset_relay_show
    int place = 0;
    while (place < BATTLE_COUNT && !same(BATTLES[place].quest, quest)) ++place;
    if (!said || place == BATTLE_COUNT) return;
    const Fighter who = fighter();
    if (!weapon_type(who.name, weapon_of(who))) return;
    ask_battle({BATTLES[place].id, who.id, weapon_of(who)});
    moves_of(who.id, weapon_of(who)).seen[place] = true;
    call("EqualQuestDialog_List.MarkQuestRankDownIcon", words(quest));
    if (!quests::state_is(quests::IN_GAME)) return;
    // The NA hides it and shows it again, for its OnShow to come
    if (shown(RANK_PANEL)) show_battle();
    else show(RANK_PANEL, true);
}

void equal_quest::add_ranking(void* dialogs) {
    battle_dialog.add(dialogs, RANK_PANEL, on_battle);
    total_dialog.add(dialogs, TOTAL_PANEL, on_total);
}

void equal_quest::take_ranking(void* network, void* handlers) {
    connection = network;  // The facade keeps it the same way
    client_3895de5d(handlers, nullptr, &BATTLE_RANKS, reinterpret_cast<void*>(on_battle_ranks));
    client_3895de5d(handlers, nullptr, &HISTORY, reinterpret_cast<void*>(on_history));
    client_3895de5d(handlers, nullptr, &CURRENT, reinterpret_cast<void*>(on_current));
    client_3895de5d(handlers, nullptr, &MOVES, reinterpret_cast<void*>(on_moves));
    client_3895de5d(handlers, nullptr, &REFUSAL, reinterpret_cast<void*>(on_refusal));
    Proxy& proxy = field<Proxy>(&data_38e82938, PROXY);
    if (proxy && proxy != weapon_proxy) old_weapon_proxy = proxy, proxy = weapon_proxy;
}
