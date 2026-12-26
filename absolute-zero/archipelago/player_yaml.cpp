#include "player_yaml.h"
#include "reader.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <cstring>
#include <new>
#include <set>

using player::Node;
using player::string;
using player::fail;

struct PlayerSheet {
    std::array<string, Y_COUNT> values;
    string requires_version = "0.6.7", world_version;
};

namespace {
#include "names.inc"
constexpr auto game = "Mortal Kombat Mythologies - Sub-Zero";
const char *const presets[] = {"Defaults", "First time", "Locked stages", "The long way"};

#define TOGGLE(k,t,h,d) {k,t,h,0,1,{"false","true"},d}
#define NUMBER(k,t,h,l,u,d) {k,t,h,l,u,{},d}
#define TEXT(k,t,h,d) NUMBER(k,t,h,0,0,d)
const PlayerOption options[] = {
    TEXT("name", "Player name", "Use the same name when connecting. Up to 16 characters.", "Sub-Zero"),
    TEXT("description", "Description", "A note for the host about this player.", ""),
    {"goal", "Goal", "Defeat Shinnok, or also clear the seven other stages in any order.", 0,1,{"fortress","all_stages"},"fortress"},
    NUMBER("required_powers", "Required powers", "Powers needed for the final battle, or their equivalent in experience.",0,9,"7"),
    {"stage_access", "Stage access", "Start with all stages open, or find an access item for each stage.",0,1,{"open","items"},"open"},
    NUMBER("starting_stages","Starting stages","With access items, open this many random stages at the start. Fortress is excluded.",1,7,"2"),
    {"powers","Powers","Find powers in sequence, find specific powers, or earn them from experience.",0,2,
     {"progressive","individual","experience"},"progressive"},
    TOGGLE("shuffled_power_order","Shuffle power order","Mix the order of progressive or experience powers. Individual powers ignore this.","false"),
    TOGGLE("shuffled_enemies","Shuffle enemies","Change the opponents waiting in the stages.","false"),
    {"difficulty","Difficulty","Choose the strength of your opponents.",0,4,{"very_easy","easy","medium","hard","very_hard"},"medium"},
    NUMBER("lives","Lives","Lives per continue. After the last continue, return to the map with your items.",1,10,"5"),
    NUMBER("continues","Continues","How many times you can continue at the last checkpoint.",0,5,"3"),
    TOGGLE("keep_health","Keep health","Carry your remaining health into the next stage.","true"),
    NUMBER("trap_chance","Trap chance (%)","Chance that filler becomes a trap. Relative weights below set the mix.",0,100,"0"),
    NUMBER("Reversed Controls Trap","Reversed controls","Relative weight. Swaps left and right for 20 seconds. Zero removes this trap.",0,100,"10"),
    NUMBER("Vitality Drain Trap","Vitality drain","Relative weight. Lose half your health.",0,100,"10"),
    NUMBER("Ice Loss Trap","Ice loss","Relative weight. Consume your remaining ice.",0,100,"10"),
    TOGGLE("death_link","DeathLink","Share deaths with other players who have DeathLink enabled.","false"),
    NUMBER("death_link_amnesty","DeathLink amnesty","Lives lost before a death is sent. Only applies with DeathLink.",1,20,"1"),
    NUMBER("progression_balancing","Balance progression","Higher values help this player keep pace with the rest of the group.",0,99,"50"),
    {"accessibility","Accessibility","Full makes every location reachable. Minimal only guarantees a path to victory.",0,1,{"full","minimal"},"full"},
    TEXT("local_items","Local items","Keep items or groups here. Example [Crystals, Powers]","[]"),
    TEXT("non_local_items","Non-local items","Place these in other worlds. Example [Wind Access]","[]"),
    TEXT("start_inventory","Starting inventory","Add extra starting items. Example {Potion: 2}","{}"),
    TEXT("start_inventory_from_pool","Start from pool","Move items from the pool into your inventory. Example {Potion: 1}","{}"),
    TEXT("start_hints","Item hints","Begin with hints for items. Example [Fortress Access]","[]"),
    TEXT("start_location_hints","Location hints","Begin with hints for locations. Example [Temple elevator]","[]"),
    TEXT("exclude_locations","Exclude locations","Keep progression away from these locations. Example [Wind cleared]","[]"),
    TEXT("priority_locations","Priority locations","Favor progression here. Example [Temple elevator]","[]"),
    TEXT("item_links","Item links","Share items. Example [{name: Team, item_pool: [Keys], replacement_item: Potion}]","[]"),
    TEXT("plando_items","Planned items","Local placements require host permission. Example [{item: Potion, location: Temple elevator}]","[]"),
};
static_assert(sizeof options / sizeof *options == Y_COUNT);
#undef TEXT
#undef NUMBER
#undef TOGGLE

template<class F> bool attempt(char *error, F action)
{
    *error = 0;
    try {
        action();
        return true;
    } catch (const std::exception &e) {
        std::snprintf(error, PLAYER_ERROR, "%s", e.what());
        return false;
    }
}

int number(const string &v, int low, int high)
{
    int result;
    const auto end = v.data() + v.size();
    auto read = std::from_chars(v.data(), end, result);
    if (read.ec != std::errc{} || read.ptr != end || result < low || result > high)
        fail("Use a whole number from " + std::to_string(low) + " to " + std::to_string(high) + ".");
    return result;
}

bool trap(int i) { return i >= Y_REVERSED && i <= Y_ICE; }

string single(int i, string value)
{
    const auto &o = options[i];
    if (value == "random" && !trap(i)) return value;
    if (!o.choices[0] && !trap(i)) {
        if (value == "random-low" || value == "random-middle" || value == "random-high") return value;
        for (const string prefix : {"random-range-", "random-range-low-", "random-range-middle-", "random-range-high-"}) {
            if (value.compare(0, prefix.size(), prefix)) continue;
            const auto middle = value.find('-', prefix.size());
            if (middle == string::npos || value[prefix.size()] < '0' || value[prefix.size()] > '9') continue;
            number(value.substr(prefix.size(), middle - prefix.size()), o.low, o.high);
            number(value.substr(middle + 1), o.low, o.high);
            return value;
        }
    }
    if (i == Y_BALANCE) {
        if (value == "disabled") return "0";
        if (value == "normal") return "50";
        if (value == "extreme") return "99";
    }
    if (!o.choices[0]) return std::to_string(number(value, o.low, o.high));
    if (i == Y_REACH && (value == "locations" || value == "items")) return "full";
    if (!std::strcmp(o.choices[0], "false")) {
        if (value == "on" || value == "yes" || value == "1" || value == "True") return "true";
        if (value == "off" || value == "no" || value == "0" || value == "False") return "false";
    }
    for (int k = 0; k <= o.high; ++k)
        if (value == o.choices[k]) return value;
    fail("Unknown choice for " + string(o.title) + ".");
}

template<size_t N> bool in(const string &v, const char *const (&names)[N])
{
    return std::find(std::begin(names), std::end(names), v) != std::end(names);
}

void require_list(const Node &node)
{
    if (node.kind != Node::List) fail("Use a list in square brackets.");
}

bool plain(const Node &n, const char *word)
{
    return n.kind == Node::Scalar && !n.quoted && n.text == word;
}

void object(const Node &n, const std::set<string> &keys)
{
    if (n.kind != Node::Map) fail("Each entry must be a mapping.");
    for (const auto &k : n.keys)
        if (!keys.count(k)) fail("Unsupported field " + k);
}

void flag(const Node &n)
{
    if (!plain(n, "true") && !plain(n, "false")) fail("Use true or false without quotes.");
}

void placements(const Node &entry)
{
    object(entry, {"item", "items", "location", "locations", "from_pool", "force", "percentage", "count", "world"});
    if (entry.find("world") && !plain(*entry.find("world"), "false"))
        fail("The editor supports placements in your own world only.");
    for (bool where : {false, true}) {
        auto one = entry.find(where ? "location" : "item");
        auto many = entry.find(where ? "locations" : "items");
        if ((!one && !many) || (one && many)) fail("Specify items and locations once each.");
        auto check = [where](const Node &n) {
            const auto v = n.scalar();
            if (where && !in(v, places) && !in(v, areas)) fail("Unknown location " + v);
            if (!where && !in(v, items) && !in(v, groups)) fail("Unknown item " + v);
        };
        if (one) check(*one);
        else {
            if (many->kind != Node::List || many->children.empty()) fail("Use nonempty item and location lists.");
            for (auto &v : many->children) check(v);
        }
    }
    if (auto v = entry.find("from_pool")) flag(*v);
    if (auto v = entry.find("force"); v && v->scalar() != "silent") flag(*v);
    for (auto key : {"percentage", "count"}) {
        if (auto v = entry.find(key)) {
            const bool count = key[0] == 'c';
            if (v->quoted || v->kind != Node::Scalar) fail("Use whole numbers for count and percentage.");
            const int n = number(v->text, count ? 1 : 0, count ? 92 : 100);
            if (count && n > 1 && (entry.find("item") || entry.find("location")))
                fail("A count above one needs lists of items and locations.");
        }
    }
}

using Pool = std::set<string>;
Pool expand(const Node *n)
{
    Pool result;
    if (!n) return result;
    require_list(*n);
    for (auto &v : n->children) {
        const auto name = v.scalar();
        if (in(name, items)) result.insert(name);
        else if (in(name, groups)) {
            for (const auto &member : members)
                if (name == member.group) result.insert(member.item);
        } else fail("Unknown pool item " + name);
    }
    return result;
}

void links(const Node &entry, Pool &seen)
{
    object(entry, {"name", "item_pool", "exclude", "local_items", "non_local_items", "replacement_item",
                   "link_replacement", "skip_if_solo"});
    auto name = entry.find("name"), pool = entry.find("item_pool"), replacement = entry.find("replacement_item");
    if (!name || !pool || !replacement) fail("A link needs name, item_pool and replacement_item.");
    const auto title = name->scalar();
    if (title.empty() || title.size() > 16 || title.front() == ' ' || title.back() == ' ' ||
        title.find_first_of("\r\n\t") != string::npos || !seen.insert(title).second ||
        (!name->quoted && name->flow() == title))
        fail("Use unique link names of 1 to 16 bytes.");
    if (!plain(*replacement, "null") && !in(replacement->scalar(), items))
        fail("Use a single replacement item or null.");
    for (auto key : {"link_replacement", "skip_if_solo"})
        if (auto v = entry.find(key); v && !plain(*v, "null")) flag(*v);
    Pool all = expand(pool);
    for (auto &v : expand(entry.find("exclude"))) all.erase(v);
    if (all.empty()) fail("An item link needs a nonempty pool.");
    const auto local = expand(entry.find("local_items"));
    for (auto &v : expand(entry.find("non_local_items")))
        if (all.count(v) && local.count(v)) fail("Conflicting linked preferences for " + v);
}

void structured(int i, const Node &n)
{
    if (i == Y_START || i == Y_POOL) {
        if (n.kind != Node::Map) fail("Use item counts such as {Potion: 2}.");
        for (size_t j = 0; j < n.keys.size(); ++j) {
            if (!in(n.keys[j], items)) fail("Unknown item " + n.keys[j]);
            const auto &count = n.children[j];
            if (count.quoted || (count.text.size() > 1 && count.text.front() == '0'))
                fail("Use whole numbers without quotes or leading zeros.");
            number(count.scalar(), 0, 999);
        }
        return;
    }
    require_list(n);
    Pool seen;
    for (const auto &entry : n.children) {
        if (i == Y_LINKS) links(entry, seen);
        else if (i == Y_PLANDO) placements(entry);
        else {
            auto v = entry.scalar();
            if (i >= Y_LOC_HINTS) {
                if (!in(v, places) && !in(v, areas) && v != "Everywhere") fail("Unknown location " + v);
            } else if (!in(v, items) && !in(v, groups) && v != "Everything") fail("Unknown item " + v);
        }
    }
}

string option(int i, const Node &n)
{
    if (i == Y_NAME || i == Y_DESCRIPTION) {
        auto v = n.scalar();
        if (i == Y_NAME) {
            if (v.size() >= 64) fail("Choose a shorter player name.");
            // The generator's own templates use Player{number}. Only
            // recognize its four documented substitutions.
            string name = v;
            for (const string tag : {"{number}", "{player}", "{NUMBER}", "{PLAYER}"}) {
                size_t pos;
                while ((pos = name.find(tag)) != string::npos) name.replace(pos, tag.size(), "1");
            }
            const auto chars = std::count_if(name.begin(), name.end(), [](unsigned char c) { return (c & 192) != 128; });
            if (v.empty() || chars > 16 || v.front() == ' ' || v.back() == ' ' ||
                name == "Archipelago" || name.find_first_of("\r\n\t{}%") != string::npos)
                fail("Choose a player name of 1 to 16 characters without padding or unknown codes.");
        }
        player::quote(v);
        return v;
    }
    if (sheet_structured(i)) {
        structured(i, n);
        return n.flow();
    }
    if (n.kind == Node::Scalar) return single(i, n.text);
    if (trap(i) || n.children.empty()) fail("Choose a value or nonempty weights.");
    if (n.kind == Node::List) {
        Node list = n;
        for (auto &v : list.children) v.text = single(i, v.scalar());
        return list.flow();
    }
    std::set<string> used;
    bool positive = false;
    string out;
    for (size_t k = 0; k < n.keys.size(); ++k) {
        string key = single(i, n.keys[k]);
        if (!used.insert(key).second) fail("Duplicate weight for " + key);
        int weight = number(n.children[k].scalar(), 0, 1000000);
        positive |= weight > 0;
        if (!out.empty()) out += ", ";
        out += key + ": " + std::to_string(weight);
    }
    if (!positive) fail("Give at least one choice a positive weight.");
    return "{" + out + "}";
}

void assign(PlayerSheet &s, int i, const Node &n)
{
    try {
        auto value = option(i, n);
        if (value.size() >= PLAYER_LINE) fail("This value is too long to edit.");
        s.values[i] = std::move(value);
    } catch (const std::runtime_error &e) {
        fail(string(options[i].title) + " - " + e.what());
    }
}

void validate(const PlayerSheet &s)
{
    const auto &v = s.values;
    if (v[Y_CHANCE] != "0" && v[Y_ICE] == "0" && v[Y_DRAIN] == "0" && v[Y_REVERSED] == "0")
        fail("Set a positive trap weight or turn trap chance off.");
    for (const auto &link : player::parse(v[Y_LINKS].data(), v[Y_LINKS].size()).children)
        if (link.find("name")->text == v[Y_NAME]) fail("Use a link name different from your player name.");
    for (int i : {Y_LOCAL, Y_EXCLUDE}) {
        const auto a = player::parse(v[i].data(), v[i].size());
        const auto b = player::parse(v[i+1].data(), v[i+1].size());
        for (const auto &x : a.children)
            for (const auto &y : b.children)
                if (x.text == y.text) fail("Conflicting preferences for " + x.text);
    }
}

int field(const string &key)
{
    for (int i = Y_GOAL; i < Y_COUNT; ++i)
        if (options[i].key == key) return i;
    fail("Unsupported option " + key);
}

string version(const Node &n)
{
    const string v = n.scalar();
    if (v.size() > 32 || std::count(v.begin(), v.end(), '.') != 2 || v.front() == '.' || v.back() == '.' ||
        v.find("..") != string::npos || v.find_first_not_of("0123456789.") != string::npos)
        fail("Use a three-part version such as 0.6.8.");
    return v;
}

void load(PlayerSheet &s, const Node &root)
{
    if (!root.find("game") || root.find("game")->scalar() != game || !root.find(game) || root.find(game)->kind != Node::Map)
        fail("Choose a Mythologies player YAML.");
    if (!root.find("name")) fail("Add a player name.");
    for (const auto &k : root.keys) {
        const auto &n = *root.find(k);
        if (k == "name") assign(s, Y_NAME, n);
        else if (k == "description") assign(s, Y_DESCRIPTION, n);
        else if (k == "requires") {
            object(n, {"version", "plando", "game"});
            if (n.find("plando") && n.find("plando")->scalar() != "items") fail("Only item plando is supported.");
            if (auto v = n.find("version")) s.requires_version = version(*v);
            if (auto games = n.find("game")) {
                object(*games, {game});
                if (auto v = games->find(game)) s.world_version = version(*v);
            }
        } else if (k != "game" && k != game) fail("Unsupported player key " + k);
    }
    const auto &body = *root.find(game);
    for (const auto &k : body.keys) {
        const auto &n = *body.find(k);
        if (k == "trap_weights") {
            if (n.kind != Node::Map) fail("Use a mapping for trap weights.");
            for (int i = Y_REVERSED; i <= Y_ICE; ++i) s.values[i] = "0";
            for (const auto &t : n.keys) {
                int i = field(t);
                if (!trap(i)) fail("Unknown trap " + t);
                assign(s, i, *n.find(t));
            }
        } else {
            int i = field(k);
            if (trap(i)) fail("Place trap weights under trap_weights.");
            assign(s, i, n);
        }
    }
    validate(s);
}
} // namespace

PlayerSheet *sheet_new()
{
    auto *s = new (std::nothrow) PlayerSheet;
    if (s) sheet_preset(s, 0);
    return s;
}

void sheet_delete(PlayerSheet *s) { delete s; }
const PlayerOption *sheet_option(int i) { return &options[i]; }
const char *sheet_value(const PlayerSheet *s, int i) { return s->values[i].c_str(); }
bool sheet_structured(int i) { return i >= Y_LOCAL; }
const char *sheet_preset_name(int preset) { return presets[preset]; }

void sheet_preset(PlayerSheet *s, int preset)
{
    for (int i = Y_GOAL; i < Y_COUNT; ++i) s->values[i] = options[i].initial;
    auto &v = s->values;
    if (v[Y_NAME].empty()) v[Y_NAME] = options[Y_NAME].initial;
    v[Y_DESCRIPTION] = preset ? presets[preset] : "";
    if (preset == 1) {
        v[Y_DIFFICULTY] = "easy";
        v[Y_REQUIRED] = "5";
        v[Y_LIVES] = "10";
        v[Y_CONTINUES] = "5";
        v[Y_HEALTH] = "false";
    } else if (preset == 2) {
        v[Y_ACCESS] = "items";
        v[Y_POWERS] = "individual";
    } else if (preset == 3) {
        v[Y_GOAL] = "all_stages";
        v[Y_REQUIRED] = "9";
        v[Y_ACCESS] = "items";
        v[Y_STAGES] = "1";
        v[Y_ORDER] = v[Y_ENEMIES] = "true";
        v[Y_DIFFICULTY] = "hard";
        v[Y_CHANCE] = "25";
    }
}

void sheet_step(PlayerSheet *s, int i, int direction)
{
    const auto &o = options[i];
    if (o.low == o.high) return;
    string &v = s->values[i];
    for (int k = o.low; k <= o.high; ++k) {
        if (v != (o.choices[0] ? o.choices[k] : std::to_string(k))) continue;
        const int pick = k + direction < o.low ? o.high : k + direction > o.high ? o.low : k + direction;
        v = o.choices[0] ? o.choices[pick] : std::to_string(pick);
        return;
    }
    v = o.initial;
}

bool sheet_set(PlayerSheet *s, int i, const char *value, char *error)
{
    return attempt(error, [&] {
        if (i == Y_NAME || i == Y_DESCRIPTION) {
            Node n;
            n.text = value;
            assign(*s, i, n);
        } else assign(*s, i, player::parse(value, std::strlen(value)));
    });
}

bool sheet_import(PlayerSheet *s, const char *data, size_t bytes, char *error)
{
    return attempt(error, [&] {
        PlayerSheet next;
        sheet_preset(&next, 0);
        load(next, player::parse(data, bytes));
        *s = std::move(next);
    });
}

bool sheet_export(const PlayerSheet *s, char *out, char *error)
{
    return attempt(error, [&] {
        validate(*s);
        const auto &v = s->values;
        string text = "name: " + player::quote(v[Y_NAME]) + "\ndescription: " + player::quote(v[Y_DESCRIPTION]) +
                      "\ngame: " + game + "\nrequires:\n  version: " + player::quote(s->requires_version) +
                      (s->world_version.empty() ? "" : string("\n  game:\n    ") + game + ": " + player::quote(s->world_version)) +
                      (v[Y_PLANDO] == "[]" ? "" : "\n  plando: items") + "\n\n" + game + ":\n";
        for (int i = Y_GOAL; i < Y_COUNT; ++i) {
            if (i == Y_REVERSED) text += "  trap_weights:\n";
            if (sheet_structured(i) && v[i] == options[i].initial) continue;
            text += trap(i) ? "    " : "  ";
            text += string(options[i].key) + ": " + v[i] + "\n";
        }
        if (text.size() >= PLAYER_FILE) fail("The player file exceeds 64 KiB.");
        std::memcpy(out, text.c_str(), text.size() + 1);
    });
}
