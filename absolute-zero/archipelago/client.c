#include "client.h"
#include <byward/json.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST_PLAYERS = 4096, MOST_ITEMS = 1 << 20, MOST_HINTS = 4096, HANDLES_EVERYTHING = 7, STATUS_GOAL = 30 };
#define CLEARED "mkmsz_cleared_%d_%d" /* in the server's data storage, by team and slot */

typedef struct {
    int64_t id;
    const char *name;
} Name;
struct ApGame {
    char name[AP_NAME], checksum[AP_NAME];
    bool known;
    Name *items, *places;
    unsigned item_count, place_count;
    char *letters; /* of all of its names */
};

/* ---- Text ----------------------------------------------------------------- */

void client_clean(char *to, size_t size, const char *from)
{
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)from; *p && size;) {
        size_t letter = 1;
        while ((p[letter] & 0xc0) == 0x80 && letter < 4 && *p >= 0xc0) ++letter;
        if (n + letter >= size) break;
        /* A line break or a tab still separates two words. */
        if (*p < 0x20 || *p == 0x7f) to[n++] = ' ';
        /* The control characters behind ASCII, and those that turn the
         * direction of a line around. */
        else if ((*p == 0xc2 && p[1] < 0xa0) || (*p == 0xe2 && p[1] == 0x80 && (p[2] == 0x8b || (p[2] >= 0x8e && p[2] <= 0x8f) || (p[2] >= 0xa8 && p[2] <= 0xae)))) ;
        else
            for (size_t i = 0; i < letter; ++i) to[n++] = (char)p[i];
        p += letter;
    }
    if (size) to[n] = 0;
}

typedef struct {
    char *text;
    size_t length, room;
    bool failed;
} Message;

static bool widen(Message *m, size_t more)
{
    if (m->failed) return false;
    if (m->length + more + 1 <= m->room) return true;
    const size_t room = (m->length + more + 1) * 2;
    char *text = realloc(m->text, room);
    m->failed = !text;
    if (!text) return false;
    m->text = text;
    m->room = room;
    return true;
}

static void put(Message *m, const char *format, ...)
{
    va_list list, again;
    va_start(list, format);
    va_copy(again, list);
    const int n = vsnprintf(NULL, 0, format, list);
    if (n >= 0 && widen(m, (size_t)n)) m->length += (size_t)vsnprintf(m->text + m->length, (size_t)n + 1, format, again);
    va_end(again);
    va_end(list);
}

static void put_text(Message *m, const char *text)
{
    const size_t n = json_quote(NULL, 0, text);
    if (widen(m, n)) m->length += json_quote(m->text + m->length, n + 1, text);
}

static void send(Client *c, Message *m)
{
    if (!m->failed && c->out_count == c->out_room) {
        const unsigned room = c->out_room ? 2 * c->out_room : 8;
        char **out = realloc(c->out, room * sizeof *out);
        if (out) {
            c->out = out;
            c->out_room = room;
        }
    }
    if (m->failed || c->out_count == c->out_room) free(m->text);
    else c->out[c->out_count++] = m->text;
}

static void say(Client *c, ApLineKind kind, bool loud, const char *text)
{
    ApLine *l = &c->line[c->line_count++ % AP_LINES];
    client_clean(l->text, sizeof l->text, text);
    l->kind = kind;
    l->loud = loud;
}

static void refuse(Client *c, const char *format, ...)
{
    va_list list;
    va_start(list, format);
    vsnprintf(c->error, sizeof c->error, format, list);
    va_end(list);
    c->state = CLIENT_REFUSED;
}

/* ---- Values ---------------------------------------------------------------- */

static bool whole(const Json *j, int64_t low, int64_t high, int64_t *to)
{
    if (!j || j->kind != JSON_NUMBER || !(j->number >= (double)low && j->number <= (double)high) || j->number != floor(j->number)) return false;
    *to = (int64_t)j->number;
    return true;
}
static const int64_t FAR = (int64_t)1 << 53;

static int64_t number(const Json *object, const char *key, int64_t low, int64_t high, int64_t other)
{
    int64_t n;
    return whole(json_get(object, key), low, high, &n) ? n : other;
}

static bool truth(const Json *object, const char *key)
{
    const Json *j = json_get(object, key);
    return j && (j->kind == JSON_BOOL || j->kind == JSON_NUMBER) && j->number != 0;
}

/* An option's value is a number, or true and false for a switch. */
static bool setting(const Json *data, const char *key, int low, int high, int *to)
{
    const Json *j = json_get(data, key);
    if (!j || (j->kind != JSON_NUMBER && j->kind != JSON_BOOL) || j->number < low || j->number > high) return false;
    *to = (int)j->number;
    return true;
}

static bool place_of(int64_t id, unsigned *place)
{
    if (id < AP_FIRST_ID || id >= AP_FIRST_ID + PLACES_WITH_CLEARS) return false;
    *place = (unsigned)(id - AP_FIRST_ID);
    return true;
}

int client_reward(int64_t item)
{
    return item >= AP_FIRST_ID && item < AP_FIRST_ID + FOREIGN && reward_known((int)(item - AP_FIRST_ID)) ? (int)(item - AP_FIRST_ID) : -1;
}

static bool has(const uint8_t *bits, unsigned place)
{
    return bits[place / 8] >> place % 8 & 1;
}
static void set(uint8_t *bits, unsigned place)
{
    bits[place / 8] |= (uint8_t)(1u << place % 8);
}

static bool read_item(const Json *j, ApItem *item)
{
    int64_t player, flags = number(j, "flags", 0, 0x7fffffff, 0);
    if (!whole(json_get(j, "item"), -FAR, FAR, &item->item) || !whole(json_get(j, "location"), -FAR, FAR, &item->place) ||
        !whole(json_get(j, "player"), 0, 0x7fffffff, &player)) return false;
    item->player = (int)player;
    item->flags = (unsigned)flags;
    return true;
}

/* ---- Names ----------------------------------------------------------------- */

static const ApPlayer *player_of(const Client *c, int slot)
{
    /* The server lists them by slot, but doesn't promise to. */
    if (slot >= 1 && (unsigned)slot <= c->player_count && c->players[slot - 1].slot == slot) return &c->players[slot - 1];
    for (unsigned i = 0; i < c->player_count; ++i)
        if (c->players[i].slot == slot) return &c->players[i];
    return NULL;
}

static ApGame *game_of(const Client *c, const char *name)
{
    for (unsigned i = 0; i < c->game_count; ++i)
        if (!strcmp(c->games[i].name, name)) return &c->games[i];
    return NULL;
}

const char *client_player(const Client *c, int slot)
{
    const ApPlayer *p = player_of(c, slot);
    return !slot ? "the server" : !p ? "somebody" : *p->alias ? p->alias : p->name;
}

static int by_id(const void *a, const void *b)
{
    const int64_t x = ((const Name *)a)->id, y = ((const Name *)b)->id;
    return (x > y) - (x < y);
}

static const char *name_of(const Client *c, int slot, int64_t id, bool item)
{
    const ApPlayer *p = player_of(c, slot);
    const ApGame *g = p ? game_of(c, p->game) : NULL;
    const Name key = {id, NULL};
    const Name *n = !g || !g->known ? NULL : item ? bsearch(&key, g->items, g->item_count, sizeof key, by_id) : bsearch(&key, g->places, g->place_count, sizeof key, by_id);
    /* This game's own items are known without a server. */
    if (!n && item && p && !strcmp(p->game, AP_GAME) && client_reward(id) >= 0) return reward_name((Reward)client_reward(id));
    if (!n && id <= 0) return item ? "Nothing" : id == -1 ? "the console" : "the start"; /* the protocol's own ids */
    return n ? n->name : item ? "an unknown item" : "an unknown place";
}

const char *client_item(const Client *c, int slot, int64_t item) { return name_of(c, slot, item, true); }
const char *client_place(const Client *c, int slot, int64_t place) { return name_of(c, slot, place, false); }

/* {"name": id, ...} sorted by id. The names go into `letters`. */
static Name *read_names(const Json *list, char **letters, unsigned *count)
{
    Name *names = list && list->kind == JSON_OBJECT ? malloc((list->count + 1) * sizeof *names) : NULL;
    *count = 0;
    if (!names) return NULL;
    for (const Json *j = list->first; j; j = j->next) {
        Name n = {0, *letters};
        if (!whole(j, -FAR, FAR, &n.id)) continue;
        client_clean(*letters, strlen(j->key) + 1, j->key);
        *letters += strlen(*letters) + 1;
        names[(*count)++] = n;
    }
    qsort(names, *count, sizeof *names, by_id);
    return names;
}

static size_t letters_in(const Json *list)
{
    size_t n = 0;
    for (const Json *j = list && list->kind == JSON_OBJECT ? list->first : NULL; j; j = j->next) n += strlen(j->key) + 1;
    return n;
}

static bool read_package(ApGame *g, const Json *package)
{
    const Json *items = json_get(package, "item_name_to_id"), *places = json_get(package, "location_name_to_id");
    char *letters = items && places && !g->known ? malloc(letters_in(items) + letters_in(places) + 1) : NULL, *at = letters;
    if (!letters) return false;
    g->items = read_names(items, &at, &g->item_count);
    g->places = read_names(places, &at, &g->place_count);
    g->letters = letters;
    g->known = g->items && g->places;
    return g->known;
}

/* {"games": {"A game": {...}}}, as a file or in the server's message. */
static void read_packages(Client *c, const Json *data)
{
    const Json *games = json_get(data, "games");
    for (const Json *j = games && games->kind == JSON_OBJECT ? games->first : NULL; j; j = j->next) {
        ApGame *g = game_of(c, j->key);
        if (g && read_package(g, j) && c->games_missing) --c->games_missing;
    }
}

/* A checksum becomes part of a file's name, so it has to look like one. */
static bool hexadecimal(const char *text)
{
    return *text && strspn(text, "0123456789abcdefABCDEF") == strlen(text);
}

static void forget_games(Client *c)
{
    for (unsigned i = 0; i < c->game_count; ++i) {
        free(c->games[i].items);
        free(c->games[i].places);
        free(c->games[i].letters);
    }
    free(c->games);
    c->games = NULL;
    c->game_count = c->games_missing = 0;
}

static void learn_games(Client *c, const Json *room)
{
    const Json *games = json_get(room, "games"), *sums = json_get(room, "datapackage_checksums");
    forget_games(c);
    if (!games || games->kind != JSON_LIST || games->count > AP_PACKAGES) return;
    c->games = calloc(games->count + 1u, sizeof *c->games);
    for (const Json *j = games->first; c->games && j; j = j->next) {
        if (j->kind != JSON_TEXT || strlen(j->text) >= AP_NAME || game_of(c, j->text)) continue;
        ApGame *g = &c->games[c->game_count++];
        const char *sum = json_text(sums, j->text, "");
        snprintf(g->name, sizeof g->name, "%s", j->text);
        if (strlen(sum) < sizeof g->checksum && hexadecimal(sum)) snprintf(g->checksum, sizeof g->checksum, "%s", sum);
    }
    c->games_missing = c->game_count;
    for (unsigned i = 0; i < c->game_count; ++i) {
        ApGame *g = &c->games[i];
        size_t size = 0;
        char *kept = *g->checksum && c->login.load ? c->login.load(c->login.context, g->name, g->checksum, &size) : NULL;
        if (kept) {
            JsonFile f = json_read(kept, size);
            read_packages(c, json_get(json_at(f.root, 0), "data"));
            json_free(&f);
            free(kept);
        }
        if (g->known) continue;
        /* One at a time: a large room's names would be a message of many megabytes. */
        Message m = {0};
        put(&m, "[{\"cmd\":\"GetDataPackage\",\"games\":[");
        put_text(&m, g->name);
        put(&m, "]}]");
        send(c, &m);
    }
}

static void hear_package(Client *c, const Json *command, const char *text, size_t size)
{
    const Json *data = json_get(command, "data"), *games = json_get(data, "games");
    read_packages(c, data);
    ApGame *g = games && games->kind == JSON_OBJECT && games->count == 1 ? game_of(c, games->first->key) : NULL;
    if (g && g->known && *g->checksum && !strcmp(json_text(games->first, "checksum", ""), g->checksum) && c->login.store)
        c->login.store(c->login.context, g->name, g->checksum, text, size);
}

/* ---- Coming in -------------------------------------------------------------- */

static void login(Client *c)
{
    const ClientLogin *l = &c->login;
    Message m = {0};
    put(&m, "[{\"cmd\":\"Connect\",\"game\":\"%s\",\"name\":", AP_GAME);
    put_text(&m, l->name);
    put(&m, ",\"password\":");
    if (*l->password) put_text(&m, l->password);
    else put(&m, "null");
    put(&m, ",\"uuid\":");
    put_text(&m, l->uuid);
    put(&m, ",\"version\":{\"major\":0,\"minor\":6,\"build\":8,\"class\":\"Version\"},\"items_handling\":%d,\"tags\":[\"AP\"%s],\"slot_data\":true}]",
        HANDLES_EVERYTHING, l->death_link ? ",\"DeathLink\"" : "");
    send(c, &m);
}

static void hear_room(Client *c, const Json *j)
{
    const Json *version = json_get(j, "version"), *may = json_get(j, "permissions");
    char room[sizeof c->room];
    client_clean(room, sizeof room, json_text(j, "seed_name", ""));
    if (*c->login.room && strcmp(room, c->login.room)) {
        refuse(c, "Another multiworld is running at this address now. Your session stays as it is.");
        return;
    }
    memcpy(c->room, room, sizeof room);
    snprintf(c->server, sizeof c->server, "%d.%d.%d", (int)number(version, "major", 0, 999, 0), (int)number(version, "minor", 0, 999, 0),
             (int)number(version, "build", 0, 999, 0));
    c->hint_cost = (int)number(j, "hint_cost", 0, 1000, 0);
    c->has_password = truth(j, "password");
    /* 1: at any time, 2: after the goal, and 6 of itself at the goal */
    c->can_release = number(may, "release", 0, 7, 0) != 0;
    c->can_collect = number(may, "collect", 0, 7, 0) != 0;
    if (c->state != CLIENT_GREETING) return;
    c->state = CLIENT_JOINING;
    learn_games(c, j);
    login(c);
}

static void hear_refusal(Client *c, const Json *j)
{
    static const struct {
        const char *code, *reason;
    } known[] = {
        {"InvalidSlot", "Nobody in this multiworld has the name \"%s\". Capital letters count."},
        {"InvalidGame", "\"%s\" plays another game in this multiworld."},
        {"IncompatibleVersion", "This server asks for a newer version of Absolute Zero."},
        {"InvalidPassword", "The password is wrong."},
        {"InvalidItemsHandling", "The server doesn't accept this way of playing."}};
    const Json *errors = json_get(j, "errors");
    for (const Json *e = errors && errors->kind == JSON_LIST ? errors->first : NULL; e; e = e->next)
        for (unsigned i = 0; e->kind == JSON_TEXT && i < sizeof known / sizeof *known; ++i) {
            if (strcmp(e->text, known[i].code)) continue;
            c->wrong_password = i == 3;
            c->wrong_name = i < 2;
            if (i == 3 && !*c->login.password) refuse(c, "This multiworld needs a password.");
            else if (i < 2) refuse(c, known[i].reason, c->login.name);
            else refuse(c, "%s", known[i].reason);
            return;
        }
    refuse(c, "The server refused the connection.");
}

static void read_players(Client *c, const Json *list)
{
    if (!list || list->kind != JSON_LIST || list->count > MOST_PLAYERS) return;
    ApPlayer *players = calloc(list->count + 1u, sizeof *players);
    unsigned count = 0;
    if (!players) return;
    for (const Json *j = list->first; j; j = j->next) {
        ApPlayer *p = &players[count];
        const int64_t slot = number(j, "slot", 0, 0x7fffffff, -1);
        if (slot < 0 || number(j, "team", 0, 0x7fffffff, 0) != c->team) continue;
        const ApPlayer *before = player_of(c, (int)slot);
        if (before) *p = *before;
        p->slot = (int)slot;
        p->team = c->team;
        client_clean(p->name, sizeof p->name, json_text(j, "name", ""));
        client_clean(p->alias, sizeof p->alias, json_text(j, "alias", ""));
        ++count;
    }
    free(c->players);
    c->players = players;
    c->player_count = count;
}

static void read_slots(Client *c, const Json *slots)
{
    for (const Json *j = slots && slots->kind == JSON_OBJECT ? slots->first : NULL; j; j = j->next) {
        ApPlayer *p = (ApPlayer *)(uintptr_t)player_of(c, atoi(j->key));
        const char *game = json_text(j, "game", "");
        const Json *members = json_get(j, "group_members");
        if (!p) continue;
        if (strlen(game) < sizeof p->game) snprintf(p->game, sizeof p->game, "%s", game);
        p->group = number(j, "type", 0, 7, 0) == 2;
        for (const Json *m = members && members->kind == JSON_LIST ? members->first : NULL; m; m = m->next)
            p->mine |= m->kind == JSON_NUMBER && (int)m->number == c->slot;
    }
}

static bool read_rules(const Json *data, ApRules *r)
{
    int locked, enemies, keep, link;
    const Json *order = json_get(data, "power_order");
    const char *seed = json_text(data, "seed", "");
    unsigned seen = 0;
    if (strlen(seed) != SEED_LENGTH || strspn(seed, "0123456789ABCDEF") != SEED_LENGTH || !order || order->count != POWERS) return false;
    memcpy(r->seed, seed, sizeof r->seed);
    for (unsigned i = 0; i < POWERS; ++i) {
        int64_t power;
        if (!whole(json_at(order, i), 0, POWERS - 1, &power)) return false;
        r->order[i] = (uint8_t)power;
        seen |= 1u << power;
    }
    const bool good = seen == (1u << POWERS) - 1 && setting(data, "goal", 0, 1, &r->goal) && setting(data, "required_powers", 0, POWERS, &r->required) &&
                      setting(data, "stage_access", 0, 1, &locked) && setting(data, "powers", 0, 2, &r->powers) &&
                      setting(data, "shuffled_enemies", 0, 1, &enemies) && setting(data, "difficulty", 0, 4, &r->difficulty) &&
                      setting(data, "lives", 1, 10, &r->lives) && setting(data, "continues", 0, 5, &r->continues) &&
                      setting(data, "keep_health", 0, 1, &keep) && setting(data, "death_link", 0, 1, &link) &&
                      setting(data, "death_link_amnesty", 1, 99, &r->amnesty);
    if (!good) return false;
    r->locked = locked;
    r->enemies = enemies;
    r->keep_health = keep;
    r->death_link = link;
    return true;
}

static void read_checked(Client *c, const Json *list)
{
    unsigned place;
    int64_t id;
    for (const Json *j = list && list->kind == JSON_LIST ? list->first : NULL; j; j = j->next)
        if (whole(j, 1, FAR, &id) && place_of(id, &place)) set(c->checked, place);
}

static void hear_login(Client *c, const Json *j)
{
    const Json *data = json_get(j, "slot_data"), *missing = json_get(j, "missing_locations"), *checked = json_get(j, "checked_locations");
    c->team = (int)number(j, "team", 0, 0x7fffffff, 0);
    c->slot = (int)number(j, "slot", 0, 0x7fffffff, 0);
    c->hint_points = (int)number(j, "hint_points", 0, 0x7fffffff, 0);
    c->place_count = (int)((missing ? missing->count : 0) + (checked ? checked->count : 0));
    if (number(data, "format", 1, 99, 0) != AP_FORMAT) {
        refuse(c, "This multiworld was made with a newer mkmsz.apworld. It needs a newer Absolute Zero.");
        return;
    }
    if (c->slot < 1 || !read_rules(data, &c->rules) || c->place_count != PLACES_WITH_CLEARS) {
        refuse(c, "The server's data for this game can't be understood.");
        return;
    }
    read_players(c, json_get(j, "players"));
    read_slots(c, json_get(j, "slot_info"));
    read_checked(c, checked);
    memcpy(c->told, c->checked, sizeof c->told);
    c->connected = true;

    Message m = {0};
    put(&m, "[{\"cmd\":\"LocationScouts\",\"create_as_hint\":0,\"locations\":[");
    for (int i = 0; i < PLACES_WITH_CLEARS; ++i) put(&m, i ? ",%d" : "%d", i + AP_FIRST_ID);
    put(&m, "]},{\"cmd\":\"Get\",\"keys\":[\"_read_hints_%d_%d\",\"_read_client_status_%d_%d\",\"" CLEARED "\"]},{\"cmd\":\"SetNotify\",\"keys\":[\"_read_hints_%d_%d\"]}]",
        c->team, c->slot, c->team, c->slot, c->team, c->slot, c->team, c->slot);
    send(c, &m);
}

static void hear_scouts(Client *c, const Json *j)
{
    const Json *list = json_get(j, "locations");
    uint8_t seen[sizeof c->checked] = {0};
    unsigned place, count = 0;
    ApItem item;
    for (const Json *e = list && list->kind == JSON_LIST ? list->first : NULL; e; e = e->next) {
        if (!read_item(e, &item) || !place_of(item.place, &place) || has(seen, place)) continue;
        set(seen, place);
        c->scout[place] = item;
        ++count;
    }
    c->scouted |= count == PLACES_WITH_CLEARS;
}

static void hear_items(Client *c, const Json *j)
{
    const Json *list = json_get(j, "items");
    const int64_t index = number(j, "index", 0, MOST_ITEMS, -1);
    if (index < 0 || !list || list->kind != JSON_LIST || list->count > MOST_ITEMS) return;
    if (!index) c->item_count = 0;
    if ((unsigned)index != c->item_count) {
        /* Something was missed. The server then sends all of them again. */
        Message m = {0};
        put(&m, "[{\"cmd\":\"Sync\"}]");
        send(c, &m);
        return;
    }
    if (c->item_count + list->count > c->item_room) {
        const unsigned room = 2 * (c->item_count + list->count) + 64;
        ApItem *items = realloc(c->items, room * sizeof *items);
        if (!items) return;
        c->items = items;
        c->item_room = room;
    }
    for (const Json *e = list->first; e; e = e->next) {
        /* One that makes no sense still counts, so that the numbers stay the server's. */
        ApItem item = {.item = -FAR, .place = -FAR};
        read_item(e, &item);
        c->items[c->item_count++] = item;
    }
}

static void read_hints(Client *c, const Json *list)
{
    if (!list || list->kind != JSON_LIST) return;
    const unsigned most = list->count < MOST_HINTS ? list->count : MOST_HINTS;
    ApHint *hints = calloc(most + 1u, sizeof *hints);
    unsigned count = 0;
    if (!hints) return;
    for (const Json *j = list->first; j && count < most; j = j->next) {
        ApHint *h = &hints[count];
        if (!whole(json_get(j, "item"), -FAR, FAR, &h->item) || !whole(json_get(j, "location"), -FAR, FAR, &h->place)) continue;
        h->receiver = (int)number(j, "receiving_player", 0, 0x7fffffff, 0);
        h->finder = (int)number(j, "finding_player", 0, 0x7fffffff, 0);
        h->flags = (unsigned)number(j, "item_flags", 0, 0x7fffffff, 0);
        h->status = truth(j, "found") ? HINT_FOUND : (int)number(j, "status", 0, 99, HINT_UNSPECIFIED);
        client_clean(h->entrance, sizeof h->entrance, json_text(j, "entrance", ""));
        ++count;
    }
    free(c->hints);
    c->hints = hints;
    c->hint_count = count;
}

/* `form` of a key, for this player. */
static bool is_mine(const Client *c, const char *key, const char *form)
{
    char mine[64];
    snprintf(mine, sizeof mine, form, c->team, c->slot);
    return !strcmp(key, mine);
}

/* Parts of a line. Numbers in them stand for names. */
static void hear_line(Client *c, const Json *j)
{
    static const struct {
        const char *type;
        ApLineKind kind;
        bool loud;
    } kinds[] = {{"ItemSend", LINE_ITEM, false}, {"ItemCheat", LINE_ITEM, false}, {"Hint", LINE_HINT, false}, {"Chat", LINE_CHAT, true},
                 {"ServerChat", LINE_CHAT, true}, {"CommandResult", LINE_ANSWER, false}, {"AdminCommandResult", LINE_ANSWER, false},
                 {"Goal", LINE_GOAL, true}, {"Release", LINE_GOAL, true}, {"Collect", LINE_GOAL, true}, {"Countdown", LINE_COUNTDOWN, true}};
    const Json *parts = json_get(j, "data");
    const char *type = json_text(j, "type", "");
    char text[2 * AP_TEXT] = "";
    size_t n = 0;
    for (const Json *p = parts && parts->kind == JSON_LIST ? parts->first : NULL; p; p = p->next) {
        const char *what = json_text(p, "type", "text"), *word = json_text(p, "text", "");
        const int slot = (int)number(p, "player", 0, 0x7fffffff, 0);
        char name[AP_TEXT];
        if (!strcmp(what, "player_id")) word = client_player(c, atoi(word));
        else if (!strcmp(what, "item_id")) word = client_item(c, slot, strtoll(word, NULL, 10));
        else if (!strcmp(what, "location_id")) word = client_place(c, slot, strtoll(word, NULL, 10));
        client_clean(name, sizeof name, word);
        n += (size_t)snprintf(text + n, sizeof text - n, "%s", name);
        if (n >= sizeof text) break;
    }
    if (!*text) return;
    ApLineKind kind = LINE_ROOM;
    bool loud = false;
    for (unsigned i = 0; i < sizeof kinds / sizeof *kinds; ++i)
        if (!strcmp(type, kinds[i].type)) {
            kind = kinds[i].kind;
            loud = kinds[i].loud;
        }
    /* What he wrote himself is no news to him. */
    if (!strcmp(type, "Chat") && number(j, "slot", 0, 0x7fffffff, -1) == c->slot && number(j, "team", 0, 0x7fffffff, 0) == c->team) loud = false;
    say(c, kind, loud, text);
}

static void hear_bounce(Client *c, const Json *j)
{
    const Json *tags = json_get(j, "tags"), *data = json_get(j, "data"), *time = json_get(data, "time");
    bool death = false;
    for (const Json *t = tags && tags->kind == JSON_LIST ? tags->first : NULL; t; t = t->next) death |= t->kind == JSON_TEXT && !strcmp(t->text, "DeathLink");
    if (!death || !c->login.death_link) return;
    /* The server sends it to everybody, and that includes who sent it. */
    if (time && time->kind == JSON_NUMBER && fabs(time->number - c->death_time) < .001) return;
    client_clean(c->death_by, sizeof c->death_by, json_text(data, "source", "somebody"));
    client_clean(c->death_cause, sizeof c->death_cause, json_text(data, "cause", ""));
    ++c->deaths;
}

static void hear_update(Client *c, const Json *j)
{
    const Json *may = json_get(j, "permissions");
    c->hint_points = (int)number(j, "hint_points", 0, 0x7fffffff, c->hint_points);
    c->hint_cost = (int)number(j, "hint_cost", 0, 1000, c->hint_cost);
    if (may) {
        c->can_release = number(may, "release", 0, 7, 0) != 0;
        c->can_collect = number(may, "collect", 0, 7, 0) != 0;
    }
    read_checked(c, json_get(j, "checked_locations"));
    read_players(c, json_get(j, "players"));
}

static void hear_command(Client *c, const Json *j, const char *text, size_t size)
{
    const char *cmd = json_text(j, "cmd", "");
    if (!strcmp(cmd, "RoomInfo")) hear_room(c, j);
    else if (c->state == CLIENT_GREETING) return;
    else if (!strcmp(cmd, "DataPackage")) hear_package(c, j, text, size);
    else if (!strcmp(cmd, "ConnectionRefused")) hear_refusal(c, j);
    else if (!strcmp(cmd, "Connected") && !c->connected) hear_login(c, j);
    else if (!strcmp(cmd, "PrintJSON")) hear_line(c, j);
    else if (!strcmp(cmd, "InvalidPacket")) say(c, LINE_ROOM, false, json_text(j, "text", "The server didn't understand something."));
    else if (!c->connected) return;
    else if (!strcmp(cmd, "LocationInfo")) hear_scouts(c, j);
    else if (!strcmp(cmd, "ReceivedItems")) hear_items(c, j);
    else if (!strcmp(cmd, "RoomUpdate")) hear_update(c, j);
    else if (!strcmp(cmd, "Bounced")) hear_bounce(c, j);
    else if (!strcmp(cmd, "Retrieved")) {
        const Json *keys = json_get(j, "keys");
        int64_t bits;
        for (const Json *k = keys && keys->kind == JSON_OBJECT ? keys->first : NULL; k; k = k->next)
            if (is_mine(c, k->key, "_read_hints_%d_%d")) read_hints(c, k);
            else if (is_mine(c, k->key, "_read_client_status_%d_%d") && k->kind == JSON_NUMBER && k->number == STATUS_GOAL) c->status = STATUS_GOAL;
            else if (is_mine(c, k->key, CLEARED) && whole(k, 0, 255, &bits)) c->cleared |= (uint8_t)bits;
    } else if (!strcmp(cmd, "SetReply") && is_mine(c, json_text(j, "key", ""), "_read_hints_%d_%d")) read_hints(c, json_get(j, "value"));
}

/* A text with a zero in it is allowed to a server and not to json_read.
 * Somebody's name could keep everybody out with that, so it becomes a space.
 * NULL if there is none, which is nearly always. */
static char *without_zeros(const char *text, size_t size)
{
    for (size_t i = 0; i + 6 <= size; ++i) {
        if (text[i] != '\\') continue;
        if (!memcmp(text + i, "\\u0000", 6)) {
            char *copy = malloc(size + 1);
            if (!copy) return NULL;
            memcpy(copy, text, size);
            copy[size] = 0;
            for (; i + 6 <= size; ++i) {
                if (copy[i] != '\\') continue;
                if (!memcmp(copy + i, "\\u0000", 6)) copy[i + 4] = '2';
                ++i;
            }
            return copy;
        }
        ++i; /* whatever is escaped */
    }
    return NULL;
}

void client_hear(Client *c, const char *text, size_t size)
{
    char *plain = without_zeros(text, size);
    if (plain) text = plain;
    JsonFile f = json_read(text, size);
    if (f.root && f.root->kind == JSON_LIST)
        for (const Json *j = f.root->first; j && c->state != CLIENT_REFUSED; j = j->next)
            if (j->kind == JSON_OBJECT) hear_command(c, j, text, size);
    json_free(&f);
    free(plain);
    if (c->state == CLIENT_JOINING && c->connected && c->scouted && !c->games_missing) c->state = CLIENT_READY;
}

/* ---- Going out ------------------------------------------------------------- */

void client_open(Client *c, const ClientLogin *login)
{
    memset(c, 0, sizeof *c);
    c->login = *login;
}

void client_close(Client *c)
{
    forget_games(c);
    free(c->players);
    free(c->items);
    free(c->hints);
    for (unsigned i = 0; i < c->out_count; ++i) free(c->out[i]);
    free(c->out);
    memset(c, 0, sizeof *c);
}

void client_again(Client *c)
{
    const ClientLogin login = c->login;
    const unsigned lines = c->line_count;
    ApLine *kept = malloc(sizeof c->line);
    if (kept) memcpy(kept, c->line, sizeof c->line);
    client_close(c);
    c->login = login;
    if (!kept) return;
    memcpy(c->line, kept, sizeof c->line);
    c->line_count = lines;
    free(kept);
}

char *client_next(Client *c)
{
    if (!c->out_count) return NULL;
    char *first = c->out[0];
    memmove(c->out, c->out + 1, --c->out_count * sizeof *c->out);
    return first;
}

void client_check(Client *c, const uint8_t *collected)
{
    Message m = {0};
    unsigned count = 0;
    if (!c->connected) return;
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i) {
        if (!has(collected, i) || has(c->told, i)) continue;
        if (!count) put(&m, "[{\"cmd\":\"LocationChecks\",\"locations\":[");
        put(&m, count++ ? ",%u" : "%u", i + AP_FIRST_ID);
        set(c->told, i);
    }
    if (!count) return;
    put(&m, "]}]");
    send(c, &m);
}

void client_cleared(Client *c, uint8_t stages)
{
    if (!c->connected || !(stages & ~c->cleared)) return;
    Message m = {0};
    /* It adds to what is there, whoever comes first. */
    put(&m, "[{\"cmd\":\"Set\",\"key\":\"" CLEARED "\",\"default\":0,\"want_reply\":false,\"operations\":[{\"operation\":\"or\",\"value\":%u}]}]", c->team, c->slot, stages);
    send(c, &m);
    c->cleared |= stages;
}

static void report(Client *c, int status)
{
    if (!c->connected || c->status == status || c->status == STATUS_GOAL) return;
    Message m = {0};
    put(&m, "[{\"cmd\":\"StatusUpdate\",\"status\":%d}]", status);
    send(c, &m);
    c->status = status;
}

void client_playing(Client *c) { report(c, 20); }
void client_won(Client *c) { report(c, STATUS_GOAL); }
bool client_has_won(const Client *c) { return c->status == STATUS_GOAL; }

void client_died(Client *c, const char *cause, double now)
{
    if (!c->connected || !c->login.death_link) return;
    Message m = {0};
    put(&m, "[{\"cmd\":\"Bounce\",\"tags\":[\"DeathLink\"],\"data\":{\"time\":%.3f,\"source\":", now);
    put_text(&m, client_player(c, c->slot));
    put(&m, ",\"cause\":");
    put_text(&m, cause);
    put(&m, "}}]");
    send(c, &m);
    c->death_time = now;
}

void client_death_link(Client *c, bool on)
{
    if (c->login.death_link == on) return;
    c->login.death_link = on;
    if (!on) c->deaths = 0;
    if (!c->connected) return;
    Message m = {0};
    put(&m, "[{\"cmd\":\"ConnectUpdate\",\"items_handling\":%d,\"tags\":[\"AP\"%s]}]", HANDLES_EVERYTHING, on ? ",\"DeathLink\"" : "");
    send(c, &m);
}

void client_say(Client *c, const char *text)
{
    if (!c->connected || !*text) return;
    Message m = {0};
    put(&m, "[{\"cmd\":\"Say\",\"text\":");
    put_text(&m, text);
    put(&m, "}]");
    send(c, &m);
}

void client_hint_status(Client *c, unsigned hint, ApHintStatus status)
{
    if (!c->connected || hint >= c->hint_count) return;
    const ApHint *h = &c->hints[hint];
    Message m = {0};
    put(&m, "[{\"cmd\":\"UpdateHint\",\"player\":%d,\"location\":%lld,\"status\":%d}]", h->finder, (long long)h->place, (int)status);
    send(c, &m);
}

int client_hint_price(const Client *c)
{
    const int price = c->hint_cost * c->place_count / 100;
    return c->hint_cost && !price ? 1 : price;
}
