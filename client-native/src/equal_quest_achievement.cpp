// The medals and the titles of Ein Lacher (NA client.dll): the panel beside the list of the battles (1812b5350, filled by 1812b6ef0) and the
// list of the titles its button opens (181215460, filled by 180fad940 and 180fb96c0). Both show what one message says (180fa4500): how far
// the character is from each title of the medals. The names, the texts and the stats of the titles are those of the content.
//
// Without the message both open empty.
#include "../include/equal_quest.h"
#include "../include/equal_quest_data.h"
#include "../include/message169.h"
#include "../include/quests.h"
#include "../include/scaleform.h"

CLIENT(38386ff0, unsigned short, __fastcall, (void* self, void*));                     // Stats of a title: the first one
CLIENT(383870c0, unsigned short, __fastcall, (void* self, void*, unsigned previous));  // The next one
CLIENT(383cc310, unsigned short, __fastcall, (void* self, void*));                     // Titles of the character: the first one
CLIENT(383cc3e0, unsigned short, __fastcall, (void* self, void*, unsigned previous));  // The next one

namespace {
using client::field;
using client::method;
using namespace scaleform;
using namespace equal_quest;

constexpr int BATTLES_FOR_GOLD = 4;  // EqualQuest_Hit of the NA; the film shows one less
constexpr unsigned NONE = 0xffff;    // Of the maps of the client

// --- What the server said ---

struct Progress {
    int title, reached, goal, account_goal;
    bool account;  // Another character of the account has the title: the smaller goal is enough
};
constexpr int MOST = 256;
Progress progress[MOST];
int progress_count;

// The titles of one group, up to one for each medal: bronze, silver and gold.
constexpr int MEDALS = 3;
struct Row {
    int group, battles, best;  // best: the highest medal with the whole goal reached, or -1
    const Reward* rewards[MEDALS];
    int reached[MEDALS], goal[MEDALS], account_goal[MEDALS];
    bool account[MEDALS];
};
constexpr int MOST_ROWS = sizeof(REWARDS) / sizeof(REWARDS[0]);
Row rows[MOST_ROWS];
int row_count;

const Reward* reward_of(int title) {
    for (const Reward& reward : REWARDS)
        if (reward.title == title) return &reward;
    return nullptr;
}

Row& row_of(const Reward& reward) {
    for (int i = 0; i < row_count; ++i)
        if (rows[i].group == reward.group) return rows[i];
    Row& row = rows[row_count++];
    row.group = reward.group, row.battles = reward.battles, row.best = -1;
    for (int i = 0; i < MEDALS; ++i) row.rewards[i] = nullptr, row.reached[i] = row.goal[i] = row.account_goal[i] = 0, row.account[i] = false;
    return row;
}

void make_rows() {  // 180fad5d0
    row_count = 0;
    for (int i = 0; i < progress_count; ++i) {
        const Progress& said = progress[i];
        const Reward* reward = said.goal > 0 ? reward_of(said.title) : nullptr;
        if (!reward) continue;
        Row& row = row_of(*reward);
        const int medal = reward->medal - 1;
        row.rewards[medal] = reward, row.goal[medal] = said.goal, row.account_goal[medal] = said.account_goal, row.account[medal] = said.account;
        row.reached[medal] = said.reached < said.goal ? said.reached : said.goal;
        if (said.reached >= said.goal && row.best < medal) row.best = medal;
    }
}

bool done(const Row& row, int medal) {
    return row.goal[medal] > 0 && (row.reached[medal] >= row.goal[medal] || (row.account[medal] && row.reached[medal] >= row.account_goal[medal]));
}

// --- The titles of the content (422ba718 of the engine.dll reads them) and of the character ---

constexpr int FIND_TITLE = 47;
constexpr unsigned NAME = 4, GOAL = 0x14, STATS = 0x4c;
unsigned char* title_of(const Reward* reward) {
    return reward && data_38cd2f7c ? method<unsigned char*(__fastcall*)(void*, void*, int)>(data_38cd2f7c, FIND_TITLE)(data_38cd2f7c, nullptr, reward->title) : nullptr;
}

// The stats of a title, in the order of the content. The nodes of the map have the stat at +0xc.
struct Stat {
    void* map = nullptr;
    unsigned at = NONE;

    explicit Stat(const Reward* reward) {
        if (unsigned char* title = title_of(reward)) map = title + STATS, at = client_38386ff0(map, nullptr);
    }
    bool there() const { return at != NONE; }
    void next() { at = client_383870c0(map, nullptr, at); }
    unsigned char* node() const { return field<unsigned char*>(map, 4) + at * 0x28 + 0xc; }
    const char* name() const { return read(node() + 8); }
    int amount() const { return field<int>(node(), 0x18); }
};

bool has_title(int title) {  // HeroesGFxUpdateManager of the NA, virtual 62; the titles as 385e82f0 finds them
    constexpr int EARNED = 2;
    if (!data_38cd2f80) return false;
    const auto held = [](void* holder) { return method<void*(__fastcall*)(void*, void*)>(holder, 1)(holder, nullptr); };
    void* titles = held(field<void*>(held(field<void*>(data_38cd2f80, 0x18)), 0x48));
    if (!titles) return false;
    for (unsigned at = client_383cc310(titles, nullptr); at != NONE; at = client_383cc3e0(titles, nullptr, at)) {
        const int* one = field<const int*>(field<unsigned char*>(titles, 4) + at * 0x10, 0xc);
        if (one && one[0] == title) return one[1] == EARNED;
    }
    return false;
}

// --- The panel beside the list ---

constexpr const char* GAUGES[] = {"STR", "DEX", "INT", "WILL", "HP", "ATK", "MATK", "ATK_Speed", "Balance", "Critical"};
constexpr int GAUGE_COUNT = sizeof(GAUGES) / sizeof(GAUGES[0]);

void add_stats(int (&sums)[GAUGE_COUNT], const Reward* reward) {
    for (Stat stat(reward); stat.there(); stat.next())
        for (int i = 0; i < GAUGE_COUNT; ++i)
            if (same(stat.name(), GAUGES[i])) sums[i] += stat.amount();
}

void fill_achievement() {  // 1812b6ef0, with the sums of 180fb3270
    int won[MEDALS] = {}, all[MEDALS] = {}, now[GAUGE_COUNT] = {}, most[GAUGE_COUNT] = {};
    for (int i = 0; i < row_count; ++i) {
        const Row& row = rows[i];
        const Reward *highest = nullptr, *reached = nullptr;  // Of a group only the stats of the highest title count
        for (int medal = 0; medal < MEDALS; ++medal) {
            all[medal] += row.goal[medal] > 0, won[medal] += done(row, medal);
            if (!Stat(row.rewards[medal]).there()) continue;
            highest = row.rewards[medal];
            if (done(row, medal) || has_title(highest->title)) reached = highest;
        }
        add_stats(most, highest), add_stats(now, reached);
    }
    const Value medals[] = {number(won[2]), number(won[1]), number(won[0]), number(all[2]), number(all[1]), number(all[0])};
    call("EqualQuestDialog_Achievement.SetMedalAchievement", medals, sizeof(medals) / sizeof(medals[0]));
    // The NA leaves out the stats no title gives; said as zero they do not keep what another character had.
    for (int i = 0; i < GAUGE_COUNT; ++i) {
        const Value gauge[] = {number(i), number(now[i]), number(most[i])};
        call("EqualQuestDialog_Achievement.SetStatGauge", gauge, sizeof(gauge) / sizeof(gauge[0]));
    }
}

// --- The list of the titles ---

enum Sort { ALL, BATTLES_OF_GROUP, GOLD, SILVER, BRONZE, SORTS };  // As its film sends them
int sorted_by = ALL;
bool low_first;

double sort_key(const Row& row) {
    if (sorted_by == BATTLES_OF_GROUP) return row.battles;
    double reached = 0, goal = 0;
    for (int medal = 0; medal < MEDALS; ++medal)
        if (sorted_by == ALL || medal == BRONZE - sorted_by) reached += row.reached[medal], goal += row.goal[medal];
    return goal > 0 ? reached * 100 / goal : 0;
}

bool before(const Row& a, const Row& b) {  // The ten functions of 181fa44a0
    if (sorted_by >= GOLD && a.best != b.best) {
        const int medal = BRONZE - sorted_by;
        const Row &first = low_first ? b : a, &second = low_first ? a : b;
        return second.best != medal && (first.best == medal || second.best < first.best);
    }
    constexpr double SAME = 0.0001;
    const double more = sort_key(a) - sort_key(b);
    if (more > -SAME && more < SAME) return !low_first && sorted_by < GOLD ? a.group > b.group : a.group < b.group;
    return low_first ? more < 0 : more > 0;
}

// The text of a mark of the language; nothing when the language does not have it.
const char* mark(const char* name, char* out, int size) {
    const char* text = localized(name, out, size);
    return text == name ? "" : text;
}

struct Digits {
    char text[12];
    const char* start;
    explicit Digits(int amount) {
        int at = sizeof(text) - 1;
        unsigned left = static_cast<unsigned>(amount);
        text[at] = 0;
        do text[--at] = static_cast<char>('0' + left % 10), left /= 10;
        while (left);
        start = text + at;
    }
    Digits(const Digits&) = delete;
};

void add_stat(Line& line, const Stat& stat) {
    char name[128];
    const Line key = Line().add("GameUI_Heroes_CharacterInfo_").add(stat.name());
    line.add(localized(key.text, name, sizeof(name))).add(" +").add(Digits(stat.amount()).start);
}

Line stats_of(const Reward* reward) {
    Line line;
    for (Stat stat(reward); stat.there(); stat.next()) {
        if (line.used) line.add(", ");
        add_stat(line, stat);
    }
    return line;
}

void append(const char* id, const char* text) {
    const Value values[] = {words(id), words(text)};
    call("AchievementDialog.appendAchieveStatText", values, sizeof(values) / sizeof(values[0]));
}

// 180fad940: the stats of the highest title, each with the colour of how much of it the character has.
void say_stats(const Row& row, const char* id) {
    constexpr const char *COLOURS[] = {"#GameUI_Heroes_AchievementDialog_FontColor_None", "#GameUI_Heroes_AchievementDialog_FontColor_InProgress",
                                       "#GameUI_Heroes_AchievementDialog_FontColor_Complete"},
                         *CLOSE = "#GameUI_Heroes_AchievementDialog_FontClose";
    const Reward *highest = nullptr, *reached = nullptr;
    for (int medal = 0; medal < MEDALS; ++medal) {
        if (!Stat(row.rewards[medal]).there()) continue;
        highest = row.rewards[medal];
        if (done(row, medal)) reached = highest;
    }
    call("AchievementDialog.clearAchieveStatText", words(id));
    char tag[128];
    int colour = -1;
    for (Stat stat(highest); stat.there();) {
        Line text;
        int wanted = 0;
        for (Stat had(reached); had.there() && !wanted; had.next())
            if (same(had.name(), stat.name())) wanted = had.amount() == stat.amount() ? 2 : 1;
        if (wanted != colour) {
            if (colour >= 0) text.add(mark(CLOSE, tag, sizeof(tag)));
            text.add(mark(COLOURS[wanted], tag, sizeof(tag)));
            colour = wanted;
        }
        add_stat(text, stat), stat.next();
        if (stat.there()) text.add(", ");
        append(id, text.text);  // The film puts the pieces together
    }
    if (colour >= 0) append(id, mark(CLOSE, tag, sizeof(tag)));
}

void say_title(const Row& row) {
    const Digits id(row.group);
    say_stats(row, id.start);
    char notice[256];
    const char *name = "", *goal = "", *preview = "";
    for (const Reward* reward : row.rewards) {
        unsigned char* title = title_of(reward);
        if (!title) continue;
        name = read(title + NAME), goal = read(title + GOAL);
        preview = mark(Line().add("#HEROES_TITLE_PREVIEW_").add(reward->name).text, notice, sizeof(notice));
    }
    const Line stats[MEDALS] = {stats_of(row.rewards[0]), stats_of(row.rewards[1]), stats_of(row.rewards[2])};
    Value values[4 + MEDALS * 5] = {words(id.start), words(name), words(preview), words(goal)};
    for (int medal = 0; medal < MEDALS; ++medal) {
        Value* of = values + 4 + medal * 5;
        of[0] = number(row.reached[medal]), of[1] = number(row.goal[medal]), of[2] = number(row.account_goal[medal]);
        of[3] = words(stats[medal].text), of[4] = boolean(row.account[medal]);
    }
    call("AchievementDialog.updateAchieveInfo", values, sizeof(values) / sizeof(values[0]));
}

void fill_titles() {  // 180fb96c0
    static const Row* order[MOST_ROWS];
    for (int i = 0; i < row_count; ++i) {
        int place = i;
        for (; place > 0 && before(rows[i], *order[place - 1]); --place) order[place] = order[place - 1];
        order[place] = &rows[i];
    }
    call("AchievementDialog.clear");
    for (int i = 0; i < row_count; ++i) say_title(*order[i]);
    call("AchievementDialog.arrange");
}

// --- The message ---

constexpr message::Guid TITLES = {0xe3844a8c, 0xd77b, 0x34c6, {0xbd, 0x7a, 0x9c, 0xc3, 0x15, 0x3e, 0x66, 0xe4}};

// Rows {title, how far, goal, goal of the account, whether that one is enough}. As with the medals, the list replaces the one before.
void __cdecl on_titles(void* packet, void*) {
    static Progress came[MOST];
    message::Reader reader;
    if (!message::open(reader, packet)) return;
    const unsigned count = reader.count();
    int kept = 0;
    if (!reader.whole || count > MOST) return;
    for (unsigned i = 1; i < count; ++i) {
        if (!reader.byte()) continue;
        Progress& row = came[kept++];
        row.title = reader.number(), row.reached = reader.number(), row.goal = reader.number(), row.account_goal = reader.number();
        row.account = reader.byte() != 0;
    }
    if (!reader.whole) return;
    for (int i = 0; i < kept; ++i) progress[i] = came[i];
    progress_count = kept;
    make_rows();
    if (shown(ACHIEVEMENT_PANEL)) fill_achievement();
    if (shown(TITLES_PANEL)) fill_titles();
}

// --- What the films send ---

void __fastcall on_achievement(void*, void*, void*, const char*, const char* command) {
    if (same(command, "OnShow")) {
        show("MyQuestDetailDialog", false), show(RANK_PANEL, false);
        call("EqualQuestDialog_Achievement.SetAchieveMission_Gold", number(BATTLES_FOR_GOLD));
        show_ranking_button();
        fill_achievement();
    } else if (same(command, "ShowAchievementDialog")) {
        show(LIST_PANEL, false), show(TITLES_PANEL, true);
    } else if (same(command, "ShowRankingDialog")) {
        if (has_ranking()) show(TOTAL_PANEL, true);
    }
}

// The number at the end of a command, within its limits.
int choice(const char* text, int limit) {
    const int value = *text >= '0' && *text <= '9' ? *text - '0' : 0;
    return value < limit ? value : limit - 1;
}

// Its film also sends QuestList.<group>; the NA does nothing with it.
void __fastcall on_title_list(void*, void*, void*, const char*, const char* command) {
    if (same(command, "OnShow")) {
        show(LIST_PANEL, false);
        fill_titles();
    } else if (const char* type = after(command, "SortType.")) {
        sorted_by = choice(type, SORTS), fill_titles();
    } else if (const char* order = after(command, "SortOrder.")) {
        low_first = choice(order, 2) == 1, fill_titles();
    }
}

Dialog achievement_dialog, titles_dialog;
}  // namespace

void equal_quest::add_achievement(void* dialogs) {
    achievement_dialog.add(dialogs, ACHIEVEMENT_PANEL, on_achievement);
    titles_dialog.add(dialogs, TITLES_PANEL, on_title_list);
}
void equal_quest::take_titles(void* handlers) { client_3895de5d(handlers, nullptr, &TITLES, reinterpret_cast<void*>(on_titles)); }
