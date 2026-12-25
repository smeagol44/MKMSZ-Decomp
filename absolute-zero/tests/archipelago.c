/* Archipelago without a server or any game data: the client against messages
 * as a server writes them and against nonsense, items that come twice or in
 * any order, the file of a session whole, damaged and not written at all, and
 * its menus. Against
 * a real server it is archipelago/tests/multiworld.py. */
#include "hub.h"
#include "hud.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) \
    if (!(x)) return fprintf(stderr, "line %d: %s\n", __LINE__, #x), 1
#define HEAR(c, text) client_hear(c, text, strlen(text))

/* What lies at each place here: this world's own rewards in turn, and at
 * every fourth place something for the other player. */
enum { OTHER = 2, ME = 1, THEIRS = 9000 };
static int item_at(unsigned place) { return place % 4 == 3 ? THEIRS : (int)(place % 31) + AP_FIRST_ID; }

static const char room[] =
    "[{\"cmd\":\"RoomInfo\",\"version\":{\"major\":0,\"minor\":6,\"build\":8,\"class\":\"Version\"},\"seed_name\":\"W1\",\"hint_cost\":10,"
    "\"password\":true,\"permissions\":{\"release\":2,\"collect\":0,\"remaining\":2},\"games\":[\"" AP_GAME "\",\"Other \\u00e9\"],"
    "\"datapackage_checksums\":{\"Other \\u00e9\":\"ab12\",\"" AP_GAME "\":\"../x\"}}]";

/* The next message goes out and begins like this. */
static bool says(Client *c, const char *begin)
{
    char *text = client_next(c);
    const bool good = text && strstr(text, begin);
    if (!good) fprintf(stderr, "said %s instead of %s\n", text ? text : "nothing", begin);
    free(text);
    return good;
}

static char *packages(const char *game, bool own)
{
    char *text = malloc(8192);
    size_t n = (size_t)sprintf(text, "[{\"cmd\":\"DataPackage\",\"data\":{\"games\":{\"%s\":{\"checksum\":\"ab12\",\"item_name_to_id\":{", game);
    if (own)
        for (int i = 1; i < REWARDS; ++i) n += (size_t)sprintf(text + n, "%s\"Item %d\":%d", i > 1 ? "," : "", i, i + AP_FIRST_ID);
    else n += (size_t)sprintf(text + n, "\"Hook\\nshot\":%d", THEIRS);
    n += (size_t)sprintf(text + n, "},\"location_name_to_id\":{");
    for (int i = 0; i < (own ? PLACES_WITH_CLEARS : 1); ++i) n += (size_t)sprintf(text + n, "%s\"Place %d\":%d", i ? "," : "", i, i + AP_FIRST_ID);
    sprintf(text + n, "}}}}}]");
    return text;
}

/* The next login is to a multiworld with these. */
static const char *seed = "0123456789ABCDEF";
static int goal = AP_GOAL_FORTRESS;

static char *login(int format, int required, unsigned checked)
{
    char *text = malloc(8192);
    size_t n = (size_t)sprintf(text, "[{\"cmd\":\"Connected\",\"team\":0,\"slot\":%d,\"hint_points\":7,\"players\":[{\"team\":0,\"slot\":1,\"alias\":\"Ana\",\"name\":\"Ana\"},"
                                     "{\"team\":0,\"slot\":2,\"alias\":\"Zo\\u00eb\\u0007the 2nd\",\"name\":\"Zoe\"},{\"team\":1,\"slot\":2,\"alias\":\"Wrong\",\"name\":\"Wrong\"}],"
                                     "\"slot_info\":{\"1\":{\"game\":\"" AP_GAME "\",\"type\":1},\"2\":{\"game\":\"Other \\u00e9\",\"type\":1}},\"checked_locations\":[", ME);
    for (unsigned i = 0; i < checked; ++i) n += (size_t)sprintf(text + n, "%s%u", i ? "," : "", i + AP_FIRST_ID);
    n += (size_t)sprintf(text + n, "],\"missing_locations\":[");
    for (unsigned i = checked; i < PLACES_WITH_CLEARS; ++i) n += (size_t)sprintf(text + n, "%s%u", i > checked ? "," : "", i + AP_FIRST_ID);
    sprintf(text + n, "],\"slot_data\":{\"format\":%d,\"seed\":\"%s\",\"power_order\":[8,7,6,5,4,3,2,1,0],\"goal\":%d,\"required_powers\":%d,"
                      "\"stage_access\":1,\"powers\":0,\"shuffled_enemies\":1,\"difficulty\":2,\"lives\":5,\"continues\":3,\"keep_health\":0,\"death_link\":1,"
                      "\"death_link_amnesty\":2}}]", format, seed, goal, required);
    return text;
}

static char *scouts(void)
{
    char *text = malloc(16384);
    size_t n = (size_t)sprintf(text, "[{\"cmd\":\"LocationInfo\",\"locations\":[");
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i)
        n += (size_t)sprintf(text + n, "%s{\"item\":%d,\"location\":%u,\"player\":%d,\"flags\":%d}", i ? "," : "", item_at(i), i + AP_FIRST_ID,
                             item_at(i) == THEIRS ? OTHER : ME, item_at(i) == THEIRS && i % 8 == 3);
    sprintf(text + n, "]}]");
    return text;
}

static int greet(Client *c, const char *password)
{
    ClientLogin login = {.uuid = "id"};
    strcpy(login.name, "Ana");
    strcpy(login.password, password);
    client_open(c, &login);
    HEAR(c, "[{\"cmd\":\"ReceivedItems\",\"index\":0,\"items\":[]}]"); /* too early */
    CHECK(c->state == CLIENT_GREETING && !client_next(c));
    HEAR(c, room);
    CHECK(c->state == CLIENT_JOINING && !strcmp(c->room, "W1") && c->has_password && c->can_release && !c->can_collect);
    CHECK(says(c, "GetDataPackage") && says(c, "GetDataPackage") && says(c, "\"Connect\"") && !client_next(c));
    /* A checksum that isn't one names no file. */
    return 0;
}

static int join(Client *c, unsigned checked)
{
    if (greet(c, "say \"please\"\\")) return 1;
    char *own = packages(AP_GAME, true), *other = packages("Other \\u00e9", false), *in = login(AP_FORMAT, 3, checked), *look = scouts();
    HEAR(c, own);
    HEAR(c, in);
    CHECK(c->state == CLIENT_JOINING && says(c, "LocationScouts"));
    HEAR(c, look);
    CHECK(c->state == CLIENT_JOINING); /* a game's names are still missing */
    HEAR(c, other);
    CHECK(c->state == CLIENT_READY && c->slot == ME && c->rules.required == 3 && c->rules.locked && c->rules.amnesty == 2);
    CHECK(!strcmp(client_player(c, OTHER), "Zo\303\253 the 2nd") && !strcmp(client_player(c, 77), client_player(c, 78)));
    CHECK(strstr(client_item(c, OTHER, THEIRS), "Hook") && !strchr(client_item(c, OTHER, THEIRS), '\n') && !strcmp(client_place(c, ME, 1), "Place 0"));
    free(own);
    free(other);
    free(in);
    free(look);
    return 0;
}

static int refusals(void)
{
    static const struct {
        const char *message, *reason;
    } all[] = {{"[{\"cmd\":\"ConnectionRefused\",\"errors\":[\"InvalidSlot\"]}]", "\"Ana\""},
               {"[{\"cmd\":\"ConnectionRefused\",\"errors\":[\"InvalidPassword\"]}]", "needs a password"},
               {"[{\"cmd\":\"ConnectionRefused\",\"errors\":[\"IncompatibleVersion\"]}]", "newer version"},
               {"[{\"cmd\":\"ConnectionRefused\"}]", "refused"}};
    static Client c;
    for (size_t i = 0; i < sizeof all / sizeof *all; ++i) {
        if (greet(&c, "")) return 1;
        HEAR(&c, all[i].message);
        CHECK(c.state == CLIENT_REFUSED && strstr(c.error, all[i].reason));
        client_close(&c);
    }
    /* A newer world, and one that can't be. */
    for (int i = 0; i < 2; ++i) {
        char *in = login(i ? AP_FORMAT : AP_FORMAT + 1, i ? POWERS + 1 : 0, 0);
        if (greet(&c, "")) return 1;
        HEAR(&c, in);
        CHECK(c.state == CLIENT_REFUSED && *c.error);
        client_close(&c);
        free(in);
    }
    /* Somebody else's multiworld at the address of a session. */
    ClientLogin login = {.room = "W2"};
    client_open(&c, &login);
    HEAR(&c, room);
    CHECK(c.state == CLIENT_REFUSED && strstr(c.error, "Another multiworld"));
    client_close(&c);
    return 0;
}

static int talk(void)
{
    static Client c;
    if (join(&c, 2)) return 1;
    uint8_t collected[(PLACES_WITH_CLEARS + 7) / 8] = {0x07};
    client_check(&c, collected); /* the server knows the first two */
    CHECK(says(&c, "\"locations\":[3]") && !client_next(&c));
    client_check(&c, collected);
    CHECK(!client_next(&c));
    HEAR(&c, "[{\"cmd\":\"ReceivedItems\",\"index\":0,\"items\":[{\"item\":3,\"location\":1,\"player\":1,\"flags\":1},{\"item\":4,\"location\":9,\"player\":2,\"flags\":0}]}]");
    CHECK(c.item_count == 2 && c.items[1].player == OTHER);
    HEAR(&c, "[{\"cmd\":\"ReceivedItems\",\"index\":5,\"items\":[{\"item\":3,\"location\":1,\"player\":1,\"flags\":1}]}]");
    CHECK(c.item_count == 2 && says(&c, "Sync"));
    HEAR(&c, "[{\"cmd\":\"ReceivedItems\",\"index\":0,\"items\":[{\"item\":\"x\"},{\"item\":4,\"location\":9,\"player\":2},{\"item\":1e30,\"location\":9,\"player\":2}]}]");
    CHECK(c.item_count == 3 && client_reward(c.items[0].item) == -1 && client_reward(c.items[1].item) == 3 && client_reward(c.items[2].item) == -1);

    HEAR(&c, "[{\"cmd\":\"PrintJSON\",\"type\":\"ItemSend\",\"data\":[{\"type\":\"player_id\",\"text\":\"2\"},{\"text\":\" sent \"},"
             "{\"type\":\"item_id\",\"text\":\"2\",\"player\":1},{\"text\":\" (\"},{\"type\":\"location_id\",\"text\":\"1\",\"player\":2},{\"text\":\")\"}]}]");
    CHECK(c.line_count == 1 && !strcmp(c.line[0].text, "Zo\303\253 the 2nd sent Item 1 (Place 0)") && c.line[0].kind == LINE_ITEM);
    HEAR(&c, "[{\"cmd\":\"PrintJSON\",\"type\":\"Chat\",\"team\":0,\"slot\":2,\"data\":[{\"text\":\"Zoe: hi\\u0000\\n there\"}]}]");
    CHECK(c.line_count == 2 && c.line[1].loud && !strchr(c.line[1].text, '\n'));
    for (int i = 0; i < 3 * AP_LINES; ++i) HEAR(&c, "[{\"cmd\":\"PrintJSON\",\"type\":\"Join\",\"data\":[{\"text\":\"again\"}]}]");
    CHECK(c.line_count == 3 * AP_LINES + 2);

    HEAR(&c, "[{\"cmd\":\"Bounced\",\"tags\":[\"DeathLink\"],\"data\":{\"time\":5.0,\"source\":\"Zoe\",\"cause\":\"Fell\"}}]");
    CHECK(!c.deaths); /* not switched on */
    client_death_link(&c, true);
    CHECK(says(&c, "DeathLink"));
    client_died(&c, "Ana has fallen", 1234.5);
    CHECK(says(&c, "\"Bounce\""));
    HEAR(&c, "[{\"cmd\":\"Bounced\",\"tags\":[\"DeathLink\"],\"data\":{\"time\":1234.5,\"source\":\"Ana\"}}]");
    CHECK(!c.deaths); /* his own */
    HEAR(&c, "[{\"cmd\":\"Bounced\",\"tags\":[\"DeathLink\"],\"data\":{\"time\":5.0,\"source\":\"Zoe\",\"cause\":\"Fell\"}}]");
    CHECK(c.deaths == 1 && !strcmp(c.death_cause, "Fell"));

    HEAR(&c, "[{\"cmd\":\"Retrieved\",\"keys\":{\"_read_hints_0_1\":[{\"receiving_player\":1,\"finding_player\":2,\"location\":1,\"item\":12,\"found\":false,\"status\":0},"
             "{\"receiving_player\":2,\"finding_player\":1,\"location\":4,\"item\":9000,\"found\":true}]}}]");
    CHECK(c.hint_count == 2 && c.hints[1].status == HINT_FOUND);
    client_hint_status(&c, 0, HINT_PRIORITY);
    CHECK(says(&c, "\"status\":30") && client_hint_price(&c) == 9);
    client_won(&c);
    client_playing(&c);
    CHECK(says(&c, "\"status\":30") && !client_next(&c));
    CHECK(client_has_won(&c));
    c.status = 0; /* the server remembers it for a computer that doesn't */
    HEAR(&c, "[{\"cmd\":\"Retrieved\",\"keys\":{\"_read_client_status_0_1\":1e99}},{\"cmd\":\"Retrieved\",\"keys\":{\"_read_client_status_0_1\":20}}]");
    CHECK(!client_has_won(&c));
    HEAR(&c, "[{\"cmd\":\"Retrieved\",\"keys\":{\"_read_client_status_0_2\":30}},{\"cmd\":\"Retrieved\",\"keys\":{\"_read_client_status_0_1\":30}}]");
    CHECK(client_has_won(&c));

    /* Cut anywhere, a message changes nothing and breaks nothing. */
    char *in = login(AP_FORMAT, 3, 0);
    for (size_t n = 0; n < strlen(in); n += 7) client_hear(&c, in, n);
    for (size_t n = 0; n < strlen(room); ++n) client_hear(&c, room, n);
    static const char *const nonsense[] = {"", "{}", "[]", "[1,2]", "[[]]", "[{}]", "[{\"cmd\":5}]", "[{\"cmd\":\"ReceivedItems\"}]", "[{\"cmd\":\"RoomUpdate\",\"players\":5}]",
                                           "[{\"cmd\":\"LocationInfo\",\"locations\":[{\"item\":1,\"location\":999,\"player\":1}]}]", "[{\"cmd\":\"PrintJSON\",\"data\":[5,{}]}]",
                                           "[{\"cmd\":\"Retrieved\",\"keys\":[]}]", "[{\"cmd\":\"Bounced\",\"tags\":7}]", "[{\"cmd\":\"RoomUpdate\",\"checked_locations\":[-4,1e99,93]}]"};
    for (size_t i = 0; i < sizeof nonsense / sizeof *nonsense; ++i) HEAR(&c, nonsense[i]);
    CHECK(c.state == CLIENT_READY && c.item_count == 3 && c.player_count == 2);
    free(in);
    client_again(&c);
    CHECK(c.state == CLIENT_GREETING && !c.item_count && c.line_count > AP_LINES);
    client_close(&c);
    return 0;
}

/* Every own item is found in the stages and sent by the server, in any order
 * of the two, and counts once. */
static int once(void)
{
    static Client c;
    static Seat seat;
    if (join(&c, 0)) return 1;
    seat_new(&seat, &c, "localhost");
    RunOptions o;
    Plan plan;
    seat_options(&seat, &o);
    CHECK(plan_make(&o.plan, &plan) && plan.count == PLACES_WITH_CLEARS && plan.network);
    Progress first = {0};
    for (unsigned seed = 0; seed < 200; ++seed) {
        Progress run = seat.run;
        unsigned dice = seed * 2654435761u + 1, foreign = 0;
        for (unsigned step = 0; step < 6 * PLACES_WITH_CLEARS; ++step) {
            /* First at random, and then all that is left. */
            dice = dice * 1664525u + 1013904223u;
            const unsigned rest = step - 4 * PLACES_WITH_CLEARS, place = step < 4 * PLACES_WITH_CLEARS ? (dice >> 16) % PLACES_WITH_CLEARS : rest % PLACES_WITH_CLEARS;
            const int reward = plan.at[place];
            if (reward >= FOREIGN) foreign += run_find(&run, &plan, place);
            else if (step < 4 * PLACES_WITH_CLEARS ? dice >> 30 & 1 : rest < PLACES_WITH_CLEARS) run_receive(&run, &plan, (Reward)reward, (int)place);
            else run_find(&run, &plan, place);
        }
        CHECK(foreign == PLACES_WITH_CLEARS / 4);
        /* Which box holds what depends on the order, and what is in them doesn't. */
        unsigned count[REWARDS] = {0};
        for (int b = 0; b < BOXES; ++b)
            for (int i = 0; i < SLOTS; ++i)
                if (run.box[b][i] != NO_ITEM) ++count[reward_of_item(run.box[b][i])];
        for (int i = 0; i < FIRST_KEY; ++i) count[i] += run.share.owed[i];
        memset(run.box, 0, sizeof run.box);
        for (int i = 0; i < FIRST_KEY; ++i) run.share.owed[i] = (uint16_t)count[i];
        if (!seed) first = run;
        CHECK(!memcmp(&run, &first, sizeof run));
        CHECK(run.share.keys == ALL_KEYS && run.lives > seat.run.lives && run.powers);
    }
    /* From others the same item comes as often as they send it. */
    Progress run = seat.run;
    run_receive(&run, &plan, POWER, -1);
    run_receive(&run, &plan, POWER, -1);
    CHECK(run.powers == 2);
    client_close(&c);
    return 0;
}

static int session(void)
{
    static Client c;
    static Seat seat, again;
    static char text[SEAT_FILE], cut[SEAT_FILE];
    char folder[SEAT_FOLDER], other[SEAT_FOLDER];
    if (join(&c, 0)) return 1;
    seat_new(&seat, &c, "archipelago.gg:38281");
    seat.run.share.owed[POTION] = 7;
    seat.run.share.traps[1] = 2;
    seat.run.collected[3] = 0x5a;
    seat.played = 1234567890123;
    const size_t n = seat_write(&seat, text, sizeof text);
    CHECK(n < sizeof text && seat_read(&again, text));
    CHECK(!memcmp(&again.run, &seat.run, sizeof seat.run) && !memcmp(&again.rules, &seat.rules, sizeof seat.rules) && again.played == seat.played);
    CHECK(!memcmp(again.scout, seat.scout, sizeof seat.scout) && !strcmp(again.password, seat.password) && !strcmp(again.what[3], seat.what[3]) && !strcmp(again.whose[3], seat.whose[3]));
    seat_folder(&seat, folder);
    seat_folder(&again, other);
    CHECK(!strcmp(folder, other));
    CHECK(seat_same(&seat, &c) && seat_same(&again, &c));
    seat.slot = 2;
    seat_folder(&seat, other);
    CHECK(strcmp(folder, other) && !seat_same(&seat, &c));
    seat.slot = again.slot;
    seat.scout[5].item++; /* generated again, and something lies elsewhere */
    CHECK(!seat_same(&seat, &c));
    /* Without any one of its lines it is refused or complete, never half of it. */
    unsigned refused = 0;
    for (const char *line = text; *line;) {
        const char *next = strchr(line, '\n') + 1;
        memcpy(cut, text, (size_t)(line - text));
        strcpy(cut + (line - text), next);
        refused += !seat_read(&again, cut);
        line = next;
    }
    CHECK(refused > PLACES_WITH_CLEARS + 20);
    for (size_t at = 0; at + 200 < n; at += 97) {
        memcpy(cut, text, at);
        cut[at] = 0;
        CHECK(!seat_read(&again, cut));
    }
    client_close(&c);
    return 0;
}

/* ---- The lobby, with files and without a server --------------------------------- */

/* The connection is there, and this is what the server has. */
static int arrive(Lobby *l, unsigned checked, const char *items)
{
    link_close(&l->link, 0);
    if (join(&l->link.client, checked)) return 1;
    if (items) HEAR(&l->link.client, items);
    l->link.state = LINK_ON;
    if (!l->seated) lobby_poll(l, NULL, 1);
    return 0;
}

/* What waits to go out, and how often this is in it. */
static unsigned sent(Client *c, const char *what)
{
    unsigned n = 0;
    for (char *text; (text = client_next(c)) != NULL; free(text))
        for (const char *p = text; (p = strstr(p, what)) != NULL; p += strlen(what)) ++n;
    return n;
}

static unsigned hold(const Progress *run, Reward reward)
{
    unsigned n = run->share.owed[reward];
    for (int b = 0; b < BOXES; ++b)
        for (int i = 0; i < SLOTS; ++i) n += run->box[b][i] == reward_info[reward].item;
    return n;
}

/* A folder in the place of the file that is written first keeps it from being
 * written, on every system and for every user. */
static bool block(const Lobby *l, bool on)
{
    char folder[SEAT_FOLDER], path[600], inside[620];
    seat_folder(&l->seat, folder);
    snprintf(path, sizeof path, "%s%s/session.txt.tmp", l->folder, folder);
    snprintf(inside, sizeof inside, "%s/x", path);
    return on ? SDL_CreateDirectory(inside) : SDL_RemovePath(inside) && SDL_RemovePath(path);
}

static int lobbies(const char *home)
{
    static const char gift[] = "[{\"cmd\":\"ReceivedItems\",\"index\":0,\"items\":[{\"item\":1,\"location\":77,\"player\":2,\"flags\":0}]}]";
    static Lobby l;
    enum { PLACE = 3 }; /* what lies there is for the other player */
    char first[SEAT_FOLDER], second[SEAT_FOLDER];
    lobby_open(&l, home);
    lobby_list(&l);
    while (l.count) CHECK(lobby_delete(&l, 0)); /* of an earlier test */

    /* A disk that fails: the find and the gift are in no file, and the player
     * goes back to the menu out of an unfinished stage. */
    CHECK(!arrive(&l, 0, NULL) && l.seated && lobby_kept(&l) && l.count == 1 && !l.seat.death_link == !l.seat.rules.death_link);
    const unsigned had = hold(&l.seat.run, client_reward(1));
    CHECK(block(&l, true));
    CHECK(run_find(&l.seat.run, &l.plan, PLACE) && (int)l.plan.at[PLACE] >= FOREIGN);
    HEAR(&l.link.client, gift);
    lobby_poll(&l, NULL, 2);
    CHECK(!lobby_kept(&l) && sent(&l.link.client, "\"locations\":[4]") == 1 && hold(&l.seat.run, client_reward(1)) == had + 1);
    lobby_poll(&l, NULL, 3);
    CHECK(!lobby_kept(&l) && !lobby_save(&l)); /* it isn't taken for written */
    CHECK(block(&l, false));
    lobby_return(&l);
    CHECK(lobby_kept(&l));
    lobby_close(&l);

    /* The program starts again. The server never heard of the find, and sends
     * all of its items once more, now and after another start. */
    for (int i = 0; i < 2; ++i) {
        lobby_open(&l, home);
        lobby_list(&l);
        CHECK(l.count == 1 && lobby_sit(&l, 0, 0) && run_has(&l.seat.run, PLACE) && l.seat.run.share.received == 1 && !l.seat.run.cleared);
        CHECK(!arrive(&l, 0, gift));
        lobby_poll(&l, NULL, 4);
        CHECK(l.link.state == LINK_ON && sent(&l.link.client, "\"locations\":[4]") == 1);
        CHECK(l.seat.run.share.received == 1 && hold(&l.seat.run, client_reward(1)) == had + 1 && !run_find(&l.seat.run, &l.plan, PLACE));
        if (!i) lobby_close(&l);
    }

    /* The same room's name with another multiworld behind it, which begins
     * with nothing. That an open session keeps away from it takes a server
     * and is in multiworld.py. */
    seat_folder(&l.seat, first);
    seed = "FEDCBA9876543210";
    lobby_leave(&l);
    CHECK(!arrive(&l, 0, NULL) && l.seated && l.count == 2);
    seat_folder(&l.seat, second);
    CHECK(strcmp(first, second) && !run_has(&l.seat.run, PLACE) && !l.seat.run.share.received);
    lobby_leave(&l);
    seed = "0123456789ABCDEF";
    /* And the first one is found again at whatever address. */
    CHECK(!arrive(&l, 0, NULL) && l.count == 2 && run_has(&l.seat.run, PLACE));
    lobby_leave(&l);

    /* The goal of all stages: Shinnok first, then the last stage, and each
     * only counts from the player's own hand. */
    goal = AP_GOAL_ALL_STAGES;
    CHECK(!arrive(&l, PLACES_WITH_CLEARS, NULL) && l.count == 3); /* a !collect has emptied everything */
    lobby_poll(&l, NULL, 5);
    CHECK(run_has(&l.seat.run, CLEARS) && !l.seat.run.cleared && !seat_won(&l.seat));
    l.seat.run.cleared = 0x7f & ~0x10;
    l.seat.run.share.won = true;
    lobby_poll(&l, NULL, 6);
    CHECK(!seat_won(&l.seat) && seat_cleared(&l.seat) == CLEAR_COUNT - 1);
    char *text;
    unsigned goals = 0, stored = 0;
    while ((text = client_next(&l.link.client)) != NULL) {
        goals += strstr(text, "\"status\":30") != NULL;
        stored += strstr(text, "\"mkmsz_cleared_0_1\"") && strstr(text, "\"value\":239}"); /* 0xef: Shinnok, too */
        free(text);
    }
    CHECK(!goals && stored == 1);
    lobby_leave(&l);
    /* On another computer, which has no file of it. */
    CHECK(lobby_delete(&l, 0) && l.count == 2);
    CHECK(!arrive(&l, 0, "[{\"cmd\":\"Retrieved\",\"keys\":{\"mkmsz_cleared_0_1\":239,\"mkmsz_cleared_0_2\":255}}]"));
    CHECK(l.seat.run.cleared == 0xef && l.seat.run.share.won && !seat_won(&l.seat));
    l.seat.run.cleared |= 0x10;
    lobby_poll(&l, NULL, 7);
    lobby_poll(&l, NULL, 8);
    CHECK(seat_won(&l.seat) && sent(&l.link.client, "\"status\":30") == 1);
    goal = AP_GOAL_FORTRESS;
    while (l.count) CHECK(lobby_delete(&l, 0));
    lobby_close(&l);
    return 0;
}

/* The item that opens a stage opens the engine's stage of that name and no
 * other, wherever its number is. */
static int ways(void)
{
    static const int number[WORLD_STAGES] = {0, 1, 2, 3, 4, 5, 8, 9};
    static const char *const name[WORLD_STAGES] = {"Temple", "Wind", "Water", "Earth", "Prison", "Fire", "Bridge", "Fortress"};
    Plan plan = {.network = true};
    for (unsigned i = 0; i < WORLD_STAGES; ++i) {
        Progress run = {0};
        char text[96];
        const int reward = client_reward(51 + (int)i); /* as in items.py, for good */
        CHECK(reward == STAGE_ITEM + (int)i);
        run_receive(&run, &plan, (Reward)reward, -1);
        reward_text(&plan, (Reward)reward, 0, text, sizeof text);
        CHECK(strstr(text, name[i]) && world_stages[i].number == number[i] && !strcmp(world_stages[i].name, name[i]));
        for (unsigned j = 0; j < WORLD_STAGES; ++j) CHECK(run_enters(&run, &plan, number[j]) == (i == j));
        /* Fortress has no place of its own: its end is the goal. */
        const int place = clear_place(number[i]);
        CHECK(i < CLEAR_COUNT ? place >= CLEARS && places[place].stage == number[i] : place < 0);
    }
    return 0;
}

static void press(Hub *h, HubNav nav, int times)
{
    while (times--) hub_nav(h, nav);
}

static int menus(void)
{
    static Hub h;
    static Lobby lobby;
    char label[AP_TEXT], value[AP_TEXT];
    hub_open(&h);
    h.lobby = &lobby;
    hub_enter(&h, HUB_NET);
    CHECK(h.count == 4 && h.rows[0].item == ROW_JOIN && h.linked && !h.story);
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_JOIN && h.count == 5);
    /* The address begins with the public server's. */
    press(&h, HUB_ACCEPT, 1);
    for (const char *p = "38281"; *p; ++p) hub_type(&h, *p);
    CHECK(h.typing && !strcmp(h.server, "archipelago.gg:38281"));
    hub_paste(&h, "localhost\n");
    CHECK(!strcmp(h.server, "localhost"));
    press(&h, HUB_ACCEPT, 1);
    CHECK(!h.typing && h.selected == 1);
    press(&h, HUB_DOWN, 2);
    press(&h, HUB_ACCEPT, 1); /* not without a name */
    CHECK(h.screen == HUB_JOIN && *h.notice && h.selected == 1 && !hub_take(&h));
    press(&h, HUB_ACCEPT, 1);
    hub_type(&h, ' ');
    for (const char *p = "Zo\303\253"; *p; ++p) hub_type(&h, *p);
    hub_type(&h, '\253'); /* half a letter */
    CHECK(!strcmp(h.name, "Zo\303\253"));
    hub_type(&h, 8);
    CHECK(!strcmp(h.name, "Zo"));
    for (int i = 0; i < 2 * AP_NAME; ++i) hub_type(&h, i % 2 ? '\253' : '\303');
    CHECK(strlen(h.name) == AP_NAME - 2 + (AP_NAME % 2)); /* and no half one at the end */
    while (*h.name) hub_type(&h, 8);
    hub_paste(&h, "Ana");
    press(&h, HUB_ACCEPT, 2);
    hub_paste(&h, "a\303\253c");
    hub_row_text(&h, 2, label, sizeof label, value, sizeof value);
    CHECK(!strcmp(value, "***_"));
    press(&h, HUB_ACCEPT, 2);
    hub_refresh(&h);
    CHECK(h.screen == HUB_WAIT && hub_take(&h) == HUB_CONNECT); /* it waits for the first try */
    hub_refresh(&h);
    CHECK(h.screen == HUB_JOIN); /* the link is off, so that came to nothing */
    press(&h, HUB_DOWN, 3);
    /* A server without encryption: he is asked, and Back is the first answer. */
    for (int i = 0; i < 2; ++i) {
        press(&h, HUB_ACCEPT, 1);
        CHECK(h.screen == HUB_WAIT && hub_take(&h) == HUB_CONNECT && !strcmp(h.server, "localhost"));
        lobby.link.state = LINK_FAILED;
        lobby.link.bare = true;
        hub_refresh(&h);
        CHECK(h.screen == HUB_SURE && h.selected == 0 && h.rows[0].item == ROW_BACK && h.rows[1].item == ROW_PLAIN && !hub_take(&h));
        press(&h, HUB_DOWN, i);
        press(&h, HUB_ACCEPT, 1);
        lobby.link.bare = false;
        if (i) break;
        CHECK(h.screen == HUB_JOIN && !hub_take(&h) && h.selected == 0); /* at the address */
        press(&h, HUB_DOWN, 3);
    }
    CHECK(h.screen == HUB_WAIT && hub_take(&h) == HUB_CONNECT && !strcmp(h.server, "ws://localhost"));
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_JOIN && hub_take(&h) == HUB_LEAVE);
    press(&h, HUB_DOWN, h.count - 2 - h.selected);
    press(&h, HUB_ACCEPT, 1);
    CHECK(hub_take(&h) == HUB_CONNECT);
    lobby.link.state = LINK_TRYING;
    hub_refresh(&h);
    CHECK(h.screen == HUB_WAIT);
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_JOIN && hub_take(&h) == HUB_LEAVE && h.rows[h.selected].item == ROW_CONNECT);
    press(&h, HUB_ACCEPT, 1);
    hub_take(&h);

    /* There. */
    RunOptions o;
    if (join(&lobby.link.client, 0)) return 1;
    lobby.link.state = LINK_ON;
    lobby.seated = true;
    seat_new(&lobby.seat, &lobby.link.client, "localhost");
    lobby.seat.run.share.stages = 0x04;
    seat_options(&lobby.seat, &o);
    CHECK(plan_make(&o.plan, &lobby.plan));
    h.run = lobby.seat.run;
    h.plan = lobby.plan;
    seat_choices(&lobby.seat, &h.rules);
    hub_refresh(&h);
    CHECK(h.screen == HUB_MAP && h.stage == 2 && h.count == 4 && h.rows[0].item == ROW_ROOM);
    press(&h, HUB_ACCEPT, 1);
    CHECK(hub_take(&h) == HUB_ENTER && !hub_count(&h, 2).locked && hub_count(&h, 1).locked && !hub_count(&h, 1).open);
    press(&h, HUB_LEFT, 1);
    press(&h, HUB_ACCEPT, 1);
    CHECK(!hub_take(&h) && *h.notice);
    h.selected = 0;
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_ROOM && h.count == 6 && h.rows[4].item == ROW_RELEASE);
    /* A row more above the chosen one, which stays chosen. */
    press(&h, HUB_DOWN, 1);
    lobby.link.state = LINK_WAITING;
    hub_refresh(&h);
    CHECK(h.rows[0].item == ROW_RETRY && h.rows[h.selected].item == ROW_TALK);
    lobby.link.bare = true;
    hub_refresh(&h);
    CHECK(h.rows[1].item == ROW_PLAIN && h.rows[h.selected].item == ROW_TALK);
    press(&h, HUB_UP, 2);
    press(&h, HUB_ACCEPT, 1);
    press(&h, HUB_DOWN, 1);
    CHECK(h.screen == HUB_SURE && !hub_take(&h));
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_ROOM && hub_take(&h) == HUB_MOVE && !strcmp(h.server, "ws://localhost") && !strcmp(h.password, lobby.seat.password));
    lobby.link.bare = false;
    press(&h, HUB_DOWN, 2);
    lobby.link.state = LINK_ON;
    hub_refresh(&h);
    h.selected = 1;
    CHECK(h.rows[h.selected].item == ROW_TALK);
    press(&h, HUB_ACCEPT, 2);
    hub_paste(&h, "Hello");
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_TALK && hub_take(&h) == HUB_SAY && h.typing && !strcmp(h.say, "Hello"));
    *h.say = 0;
    press(&h, HUB_BACK, 1);
    CHECK(!h.typing && h.screen == HUB_TALK);
    press(&h, HUB_BACK, 1);
    press(&h, HUB_DOWN, 1);
    press(&h, HUB_RIGHT, 1);
    CHECK(h.rows[h.selected].item == ROW_DEATH && hub_take(&h) == HUB_DEATH);
    press(&h, HUB_DOWN, 2);
    press(&h, HUB_ACCEPT, 1); /* asks before it gives everything away */
    CHECK(h.screen == HUB_SURE && h.selected == 0 && !hub_take(&h));
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_ROOM && !hub_take(&h));
    press(&h, HUB_ACCEPT, 1);
    press(&h, HUB_DOWN, 1);
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_ROOM && hub_take(&h) == HUB_RELEASE);

    /* Hints: whatever is asked for is still missing. */
    HEAR(&lobby.link.client, "[{\"cmd\":\"Retrieved\",\"keys\":{\"_read_hints_0_1\":[{\"receiving_player\":2,\"finding_player\":1,\"location\":4,\"item\":9000,\"found\":true},"
                             "{\"receiving_player\":1,\"finding_player\":2,\"location\":1,\"item\":12,\"found\":false,\"status\":0}]}}]");
    h.run.share.keys = ALL_KEYS & ~KEY(FIRST_KEY + 2);
    h.run.powers = POWERS;
    h.run.share.stages = 0xff;
    h.selected = 0;
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_HINTS && h.count == 4 && h.wanted == FIRST_KEY + 2 && h.rows[1].choice == 1);
    press(&h, HUB_RIGHT, 1);
    CHECK(h.wanted == FIRST_KEY + 2);
    press(&h, HUB_ACCEPT, 1);
    CHECK(hub_take(&h) == HUB_ASK);
    press(&h, HUB_DOWN, 1);
    hub_detail(&h, value, sizeof value);
    CHECK(strstr(value, "Zo\303\253") && strstr(value, "Place 0"));
    press(&h, HUB_RIGHT, 1);
    CHECK(hub_take(&h) == HUB_MARK && h.hint == 1 && h.mark == HINT_PRIORITY);
    press(&h, HUB_DOWN, 1);
    press(&h, HUB_RIGHT, 1); /* found, and somebody else's */
    CHECK(!hub_take(&h));
    h.run.share.keys = ALL_KEYS;
    hub_refresh(&h);
    CHECK(h.wanted == -1 && !hub_row_open(&h, 0));

    /* The list of sessions, and out through the door. */
    lobby.count = 1;
    strcpy(lobby.entry[0].name, "Ana");
    press(&h, HUB_BACK, 3);
    CHECK(h.screen == HUB_NET && h.count == 6 && h.rows[0].item == ROW_SIT);
    press(&h, HUB_DOWN, 2);
    press(&h, HUB_ACCEPT, 2);
    CHECK(h.screen == HUB_SEAT && h.rows[1].item == ROW_DELETE);
    press(&h, HUB_DOWN, 1);
    press(&h, HUB_ACCEPT, 1);
    CHECK(h.screen == HUB_SURE && !hub_take(&h));
    press(&h, HUB_DOWN, 1);
    press(&h, HUB_ACCEPT, 1);
    CHECK(hub_take(&h) == HUB_FORGET);
    hub_enter(&h, HUB_NET);
    press(&h, HUB_BACK, 1);
    CHECK(hub_take(&h) == HUB_CLOSE);
    hub_enter(&h, HUB_HOME);
    CHECK(!h.linked && h.up[HUB_MAP] == HUB_HOME);
    client_close(&lobby.link.client);
    return 0;
}

/* The argument is a folder for the files of the sessions. */
int main(int argc, char **argv)
{
    char home[400];
    snprintf(home, sizeof home, "%s/", argc > 1 ? argv[1] : "archipelago_test_files");
    if (refusals() || talk() || once() || session() || ways() || lobbies(home) || menus()) return 1;
    puts("archipelago: every item once, and nothing from the server breaks it");
    return 0;
}
