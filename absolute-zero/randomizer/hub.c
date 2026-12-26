#include "hub.h"
#include <stdio.h>
#include <string.h>

static void add(Hub *h, HubItem item, int choice, const char *section)
{
    if (h->count < HUB_ROWS) h->rows[h->count++] = (HubRow){item, choice, section};
}

static Choices *mine(Hub *h) { return h->story ? &h->tale : h->linked ? &h->net : &h->draft; }
static const Choices *chosen(const Hub *h) { return h->story ? &h->tale : h->linked ? &h->net : &h->draft; }

/* The other side of an open session, or NULL. After the connection was lost
 * it still knows what it learned. */
static const Client *client(const Hub *h) { return h->lobby && h->lobby->seated ? &h->lobby->link.client : NULL; }
bool hub_online(const Hub *h) { return h->lobby && h->lobby->link.state == LINK_ON; }
static bool moves(const Hub *h) { return h->screen == HUB_JOIN && h->up[HUB_JOIN] == HUB_ROOM; }

bool hub_manages(const Hub *h)
{
    return h->screen == HUB_ROSTER && h->up[HUB_ROSTER] == HUB_SOUL;
}

static void fill_settings(Hub *h)
{
    if (h->story) {
        add(h, ROW_CHOICE, CHOICE_DIFFICULTY, "Game");
        add(h, ROW_SLOT, 0, NULL);
    } else if (!h->linked) add(h, ROW_RULES, 0, "Run");
    for (int i = RUN_CHOICES; i < CHOICE_COUNT; ++i) {
        if (i == CHOICE_FIGHTER || (i == CHOICE_HUE && !choice_open(chosen(h), CHOICE_HUE))) continue;
        if (h->story && (i == CHOICE_AFTER || i == CHOICE_STORY)) continue;
        add(h, ROW_CHOICE, i, choice_info[i].section);
    }
}

/* Those that are still to be found first. */
static void fill_hints(Hub *h)
{
    const Client *c = client(h);
    for (int found = 0; c && found < 2; ++found)
        for (unsigned i = 0; i < c->hint_count && h->count <= HUB_HINTS_MOST; ++i)
            if ((c->hints[i].status == HINT_FOUND) == found) add(h, ROW_HINT, (int)i, NULL);
}

static void fill_room(Hub *h)
{
    const Client *c = client(h);
    if (!hub_online(h)) add(h, ROW_RETRY, 0, NULL);
    if (!hub_online(h) && h->lobby && h->lobby->link.bare) add(h, ROW_PLAIN, 0, NULL);
    add(h, ROW_HINTS, 0, NULL);
    add(h, ROW_TALK, 0, NULL);
    add(h, ROW_DEATH, 0, NULL);
    add(h, ROW_JOIN, 0, NULL);
    if (hub_online(h) && c && c->can_release) add(h, ROW_RELEASE, 0, NULL);
    if (hub_online(h) && c && c->can_collect) add(h, ROW_COLLECT, 0, NULL);
}

/* Every screen ends with the way back. */
static void fill(Hub *h)
{
    h->count = 0;
    switch (h->screen) {
    case HUB_HOME:
        if (h->have_run) add(h, ROW_CONTINUE, 0, NULL);
        add(h, ROW_NEW, 0, NULL);
        add(h, ROW_ROSTER, CHOICE_FIGHTER, NULL);
        add(h, ROW_SETTINGS, 0, NULL);
        break;
    case HUB_TALE:
        if (h->saved[h->slot]) add(h, ROW_RESUME, 0, NULL);
        add(h, ROW_FRESH, CHOICE_DIFFICULTY, NULL);
        add(h, ROW_ROSTER, CHOICE_FIGHTER, NULL);
        add(h, ROW_SETTINGS, 0, NULL);
        break;
    case HUB_NET:
        if (h->lobby && (h->lobby->seated || h->lobby->count)) add(h, ROW_SIT, 0, NULL);
        add(h, ROW_JOIN, 0, NULL);
        if (h->lobby && h->lobby->count) add(h, ROW_SEATS, 0, NULL);
        add(h, ROW_ROSTER, CHOICE_FIGHTER, NULL);
        add(h, ROW_SETTINGS, 0, NULL);
        break;
    case HUB_MAP:
        if (h->linked) add(h, ROW_ROOM, 0, NULL);
        add(h, ROW_ROSTER, CHOICE_FIGHTER, NULL);
        add(h, ROW_SETTINGS, 0, NULL);
        if (!h->linked) add(h, ROW_LIST, 0, NULL);
        break;
    case HUB_JOIN:
        add(h, ROW_TEXT, FIELD_SERVER, NULL);
        if (!moves(h)) add(h, ROW_TEXT, FIELD_NAME, NULL);
        add(h, ROW_TEXT, FIELD_PASSWORD, NULL);
        add(h, ROW_CONNECT, 0, NULL);
        break;
    case HUB_WAIT: break;
    case HUB_SEATS:
        for (unsigned i = 0; h->lobby && i < h->lobby->count; ++i) add(h, ROW_SEAT, (int)i, NULL);
        break;
    case HUB_SEAT:
        if (h->lobby && h->seat < (int)h->lobby->count && !h->lobby->entry[h->seat].damaged) add(h, ROW_SIT, 0, NULL);
        add(h, ROW_DELETE, 0, NULL);
        break;
    case HUB_ROOM: fill_room(h); break;
    case HUB_HINTS:
        add(h, ROW_ASK, 0, NULL);
        fill_hints(h);
        break;
    case HUB_TALK: add(h, ROW_TEXT, FIELD_SAY, NULL); break;
    case HUB_NEW:
        add(h, ROW_BEGIN, 0, NULL);
        add(h, ROW_SEED, 0, NULL);
        add(h, ROW_RULES, 0, NULL);
        break;
    case HUB_RULES:
        for (int i = 0; i < RUN_CHOICES; ++i) add(h, ROW_CHOICE, i, choice_info[i].section);
        break;
    case HUB_SETTINGS: fill_settings(h); break;
    case HUB_REPLACE:
        /* The safe answer first. */
        add(h, ROW_BACK, 0, NULL);
        add(h, ROW_REPLACE, 0, NULL);
        return;
    case HUB_ROSTER:
        for (int i = -1; i < (h->draft.roster ? (int)h->draft.roster->count : 0); ++i) add(h, ROW_MEMBER, i, NULL);
        if (!hub_manages(h)) break;
        add(h, ROW_EXAMPLE, 0, NULL);
        add(h, ROW_FOLDER, 0, NULL);
        break;
    case HUB_SOUL:
        add(h, ROW_IMPORT, 0, NULL);
        add(h, ROW_ROSTER, 0, NULL);
        if (roster_older(h->draft.roster)) add(h, ROW_UPDATE, 0, NULL);
        break;
    case HUB_MEMBER:
        if (hub_target(h) && hub_target(h)->origin.fighter >= 0) add(h, ROW_AGAIN, 0, NULL);
        add(h, ROW_DELETE, 0, NULL);
        break;
    case HUB_SURE:
        add(h, ROW_BACK, 0, NULL);
        add(h, h->sure == HUB_AGAIN ? ROW_AGAIN : h->sure == HUB_RELEASE ? ROW_RELEASE : h->sure == HUB_COLLECT ? ROW_COLLECT : h->sure == HUB_PLAIN ? ROW_PLAIN : ROW_DELETE, 0, NULL);
        return;
    case HUB_IMPORT:
        if (h->installed) add(h, ROW_CACHED, 0, NULL);
        add(h, ROW_IMAGE, 0, NULL);
        add(h, ROW_PACKAGE, 0, NULL);
        break;
    case HUB_SCREENS: break;
    }
    add(h, ROW_BACK, 0, NULL);
}

/* The map's stages are chosen like rows in front of the first one. */
static int first(const Hub *h)
{
    return h->screen == HUB_MAP ? -WORLD_STAGES : 0;
}

static void show(Hub *h, HubScreen screen)
{
    h->screen = screen;
    h->top = 0;
    h->typing = false;
    h->shown = 0;
    fill(h);
    h->selected = screen == HUB_MAP ? h->stage - WORLD_STAGES : 0;
    h->seen = h->selected;
    h->settled = 0;
}

/* Each save goes with the character and the settings it was played with. The
 * difficulty is one for both: it is of new games, a save has its own. */
void hub_swap(Hub *h)
{
    const Choices other = h->parked;
    h->parked = h->tale;
    h->tale = other;
    h->tale.value[CHOICE_DIFFICULTY] = h->parked.value[CHOICE_DIFFICULTY];
    h->slot = !h->slot;
}

/* Forward to a screen that leads back here. */
static void go(Hub *h, HubScreen screen)
{
    hub_say(h, NULL, false);
    h->last[h->screen] = h->selected;
    h->up[screen] = h->screen;
    show(h, screen);
}

void hub_say(Hub *h, const char *text, bool good)
{
    snprintf(h->notice, sizeof h->notice, "%s", text ? text : "");
    h->good = good;
}

void hub_open(Hub *h)
{
    memset(h, 0, sizeof *h);
    h->target = -1;
    choices_default(&h->draft);
    choices_plain(&h->tale);
    choices_plain(&h->parked);
    choices_default(&h->net);
    h->wanted = -1;
    snprintf(h->server, sizeof h->server, "archipelago.gg:");
    show(h, HUB_HOME);
}

void hub_enter(Hub *h, HubScreen screen)
{
    h->story = screen == HUB_TALE;
    if (screen != HUB_MAP) h->linked = screen == HUB_NET;
    h->up[HUB_MAP] = h->linked ? HUB_NET : HUB_HOME;
    h->last[h->up[HUB_MAP]] = 0;
    show(h, screen);
}

bool hub_imports(const Hub *h)
{
    return h->screen == HUB_SOUL || h->screen == HUB_IMPORT || h->screen == HUB_MEMBER || hub_manages(h);
}

bool hub_scrolls(const Hub *h)
{
    return h->screen == HUB_RULES || h->screen == HUB_SETTINGS || h->screen == HUB_ROSTER || h->screen == HUB_SEATS || h->screen == HUB_HINTS;
}

static void choose(Hub *h, int row)
{
    if (row >= h->count) row = h->count - 1;
    if (row < first(h)) row = first(h);
    h->selected = row;
    if (!hub_scrolls(h)) return;
    if (row < h->top) h->top = row;
    if (row >= h->top + HUB_VISIBLE) h->top = row - HUB_VISIBLE + 1;
}

const RosterMember *hub_target(const Hub *h)
{
    const Roster *r = h->draft.roster;
    return r && h->target >= 0 && h->target < (int)r->count ? &r->member[h->target] : NULL;
}

/* Where the target is in another roster. A damaged package has no id. */
static int follow(const Hub *h, const Roster *roster)
{
    const RosterMember *was = hub_target(h);
    for (int i = 0; was && roster && i < (int)roster->count; ++i) {
        const RosterMember *m = &roster->member[i];
        if (!strcmp(m->file.path, was->file.path) || (*was->file.id && !strcmp(m->file.id, was->file.id)) ||
            (was->origin.fighter >= 0 && m->origin.fighter == was->origin.fighter))
            return i;
    }
    return -1;
}

void hub_roster(Hub *h, const Roster *roster)
{
    const int row = h->selected;
    h->target = follow(h, roster);
    choices_roster(&h->draft, roster);
    choices_roster(&h->rules, roster);
    choices_roster(&h->tale, roster);
    choices_roster(&h->parked, roster);
    choices_roster(&h->net, roster);
    if ((h->screen == HUB_MEMBER || (h->screen == HUB_SURE && h->up[HUB_SURE] == HUB_MEMBER)) && h->target < 0) {
        /* He is gone: back to the list, to the one after him. */
        show(h, HUB_ROSTER);
        choose(h, h->last[HUB_ROSTER]);
        h->seen = h->selected;
        h->settled = 0;
        return;
    }
    fill(h);
    if (h->screen == HUB_ROSTER) h->top = 0;
    choose(h, h->screen == HUB_ROSTER && !hub_manages(h) ? chosen(h)->value[CHOICE_FIGHTER] : row);
}

void hub_seek(Hub *h, const char *id)
{
    const int at = roster_find(h->draft.roster, id);
    if (h->screen == HUB_ROSTER && at >= 0) choose(h, at + 1);
}

static void leave(Hub *h)
{
    hub_say(h, NULL, false);
    if (h->screen <= HUB_NET) {
        h->request = HUB_CLOSE;
        return;
    }
    const HubScreen to = h->up[h->screen];
    if (h->screen == HUB_WAIT) h->request = HUB_LEAVE;
    show(h, to);
    choose(h, h->last[to]);
    h->seen = h->selected;
    h->settled = 0;
}

/* ---- Text ----------------------------------------------------------------- */

static char *field(Hub *h, size_t *size)
{
    switch (h->field) {
    case FIELD_SERVER: *size = sizeof h->server; return h->server;
    case FIELD_NAME: *size = sizeof h->name; return h->name;
    case FIELD_PASSWORD: *size = sizeof h->password; return h->password;
    case FIELD_SAY: *size = sizeof h->say; return h->say;
    case FIELD_SEED: break;
    }
    *size = SEED_TEXT + 1;
    return h->draft.seed;
}

static void begin_typing(Hub *h, HubField what)
{
    h->field = what;
    h->typing = true;
    h->fresh = what == FIELD_SEED;
}

static void end_typing(Hub *h)
{
    h->typing = false;
    if (h->field == FIELD_SEED && !h->draft.seed[0]) h->request = HUB_SEED;
}

/* UTF-8: bytes that belong to a letter that begins with this one. */
static size_t letter(unsigned char c) { return c < 0x80 ? 1 : c < 0xe0 ? 2 : c < 0xf0 ? 3 : 4; }

void hub_type(Hub *h, char c)
{
    size_t size;
    if (!h->typing) return;
    char *text = field(h, &size);
    if (h->fresh) *text = 0;
    h->fresh = false;
    size_t n = strlen(text), start = n;
    while (start && ((unsigned char)text[start - 1] & 0xc0) == 0x80) --start;
    if (start) --start; /* the last letter, which may still lack bytes */
    const unsigned char byte = (unsigned char)c;
    const bool goes_on = (byte & 0xc0) == 0x80, plain = byte < 0x80;
    if (c == 8) text[start] = 0;
    else if (byte < ' ' || byte == 127 || (!n && c == ' ') || (!plain && h->field == FIELD_SEED)) return;
    else if (goes_on ? n && n - start < letter((unsigned char)text[start]) : n + letter(byte) < size) {
        text[n] = c;
        text[n + 1] = 0;
    }
}

/* An address or a password is pasted as a whole. */
void hub_paste(Hub *h, const char *text)
{
    size_t size;
    if (!h->typing) return;
    if (h->field == FIELD_SERVER || h->field == FIELD_PASSWORD) *field(h, &size) = 0;
    for (; *text; ++text)
        if (*text != 8) hub_type(h, *text);
}

/* ---- Archipelago ------------------------------------------------------------ */

/* What can be asked for: whatever opens something and isn't here yet. */
static bool askable(const Hub *h, int reward)
{
    const Share *share = &h->run.share;
    const Client *c = client(h);
    if (!c || reward < 0) return false;
    if (reward >= FIRST_KEY && reward < REWARDS) return !(share->keys & KEY(reward));
    if (reward == POWER) return h->lobby->seat.rules.powers == AP_POWERS_PROGRESSIVE && h->run.powers < POWERS;
    if (reward >= POWER_ITEM && reward < POWER_ITEM + POWERS) return h->lobby->seat.rules.powers == AP_POWERS_SINGLE && !(share->have >> (reward - POWER_ITEM) & 1);
    if (reward >= STAGE_ITEM && reward < STAGE_ITEM + WORLD_STAGES) return h->lobby->seat.rules.locked && !(share->stages >> (reward - STAGE_ITEM) & 1);
    return false;
}

static void step_wanted(Hub *h, int direction)
{
    int at = h->wanted;
    for (int i = 0; i < FOREIGN; ++i) {
        at = (at + direction + FOREIGN) % FOREIGN;
        if (!askable(h, at)) continue;
        h->wanted = at;
        return;
    }
    h->wanted = -1;
}

const ApHint *hub_hint(const Hub *h, int row)
{
    const Client *c = client(h);
    return c && row >= 0 && row < h->count && h->rows[row].item == ROW_HINT && h->rows[row].choice < (int)c->hint_count ? &c->hints[h->rows[row].choice] : NULL;
}

static bool receives(const Client *c, const ApHint *hint)
{
    if (hint->receiver == c->slot) return true;
    for (unsigned i = 0; i < c->player_count; ++i)
        if (c->players[i].slot == hint->receiver) return c->players[i].mine;
    return false;
}

void hub_detail(const Hub *h, char *text, size_t size)
{
    const ApHint *hint = hub_hint(h, h->selected);
    const Client *c = client(h);
    snprintf(text, size, "%s", hub_note(h));
    if (c && h->selected >= 0 && h->rows[h->selected].item == ROW_ASK) {
        const int price = client_hint_price(c);
        if (!hub_online(h)) snprintf(text, size, "Hints come from the server, and you are offline");
        else if (price) snprintf(text, size, "Left and right: what to ask for.  A hint costs %d points, you have %d. Each place you empty gives points", price, c->hint_points);
        else snprintf(text, size, "Left and right: what to ask for.  Hints are free here");
    }
    if (!hint) return;
    const bool here = hint->finder == c->slot;
    snprintf(text, size, "%s %s%s%s%s%s%s", hint->status == HINT_FOUND ? "Was at" : "Lies at", client_place(c, hint->finder, hint->place), here ? " in your world" : " in the world of ",
             here ? "" : client_player(c, hint->finder), *hint->entrance ? " (" : "", hint->entrance, *hint->entrance ? ")" : "");
}

static const char *status_name(int status)
{
    return status == HINT_FOUND ? "Found" : status == HINT_PRIORITY ? "Needed" : status == HINT_AVOID ? "Better not" : status == HINT_NO_PRIORITY ? "Not urgent" : "Open";
}

/* For the finder: whether the player waits for it. */
static void mark_hint(Hub *h, int direction)
{
    static const int all[] = {HINT_PRIORITY, HINT_NO_PRIORITY, HINT_AVOID};
    const ApHint *hint = hub_hint(h, h->selected);
    int at = 0;
    if (!hint || hint->status == HINT_FOUND || !receives(client(h), hint)) return;
    while (at < 3 && all[at] != hint->status) ++at;
    h->hint = h->rows[h->selected].choice;
    h->mark = all[at == 3 ? 0 : (at + (direction < 0 ? 2 : 1)) % 3];
    h->request = HUB_MARK;
}

static void scroll(Hub *h, int lines)
{
    const Client *c = client(h);
    const int all = c ? (int)(c->line_count < AP_LINES ? c->line_count : AP_LINES) : 0, most = all > HUB_LINES ? all - HUB_LINES : 0;
    const int back = (int)h->back + lines;
    h->back = (unsigned)(back < 0 ? 0 : back > most ? most : back);
}

void hub_sit(Hub *h)
{
    h->last[HUB_NET] = 0;
    h->up[HUB_MAP] = HUB_NET;
    h->stage = 0;
    for (int i = 0; i < WORLD_STAGES; ++i)
        if (world_stages[i].number == h->run.stage) h->stage = i;
    for (int i = 0; i < WORLD_STAGES && !run_enters(&h->run, &h->plan, world_stages[h->stage].number); ++i) h->stage = i;
    show(h, HUB_MAP);
    hub_say(h, NULL, false);
}

void hub_refresh(Hub *h)
{
    if (!h->linked || !h->lobby) return;
    const LinkState state = h->lobby->link.state;
    if (h->screen == HUB_WAIT) {
        if (h->request == HUB_CONNECT) return; /* nobody has tried yet */
        if (h->lobby->seated) hub_sit(h);
        else if (state == LINK_FAILED || state == LINK_OFF) {
            const Client *c = &h->lobby->link.client;
            const HubField wrong = c->wrong_password ? FIELD_PASSWORD : c->wrong_name ? FIELD_NAME : FIELD_SERVER;
            show(h, h->up[HUB_WAIT]);
            for (int i = 0; i < h->count; ++i)
                if (h->rows[i].item == ROW_TEXT && h->rows[i].choice == (int)wrong) choose(h, i);
            if (h->lobby->link.bare) {
                h->sure = HUB_PLAIN;
                go(h, HUB_SURE);
            } else hub_say(h, h->state, false);
        }
        return;
    }
    if (h->screen != HUB_NET && h->screen != HUB_ROOM && h->screen != HUB_HINTS) return;
    /* The rows can move under the chosen one. */
    const HubRow was = h->selected >= 0 && h->selected < h->count ? h->rows[h->selected] : (HubRow){ROW_BACK, 0, NULL};
    const int before = h->count;
    fill(h);
    if (h->screen == HUB_HINTS && (h->wanted < 0 || !askable(h, h->wanted))) step_wanted(h, 1);
    int at = h->selected < h->count ? h->selected : h->count - 1;
    for (int i = 0; i < h->count; ++i)
        if (h->rows[i].item == was.item && h->rows[i].choice == was.choice) at = i;
    if (at == h->selected && before == h->count) return;
    const float settled = h->settled;
    choose(h, at);
    h->seen = h->selected;
    h->settled = settled;
}

/* ---- Choosing --------------------------------------------------------------- */

/* Left and right, or accepting a row that has nothing else to do. */
static void change(Hub *h, int direction)
{
    const HubRow *row = &h->rows[h->selected];
    Choices *c = mine(h);
    if (!hub_row_steps(h, h->selected)) return;
    if (row->item == ROW_SEED) {
        h->request = HUB_SEED;
        return;
    }
    if (row->item == ROW_DEATH) {
        h->request = HUB_DEATH;
        return;
    }
    if (row->item == ROW_ASK) {
        step_wanted(h, direction < 0 ? -1 : 1);
        return;
    }
    if (row->item == ROW_HINT) {
        mark_hint(h, direction);
        return;
    }
    if (row->item == ROW_SLOT) hub_swap(h);
    else {
        if (!choice_open(c, (Choice)row->choice)) return;
        if (((row->choice == CHOICE_FIGHTER && !*c->absent) || row->choice == CHOICE_RIVAL) && !(c->roster && c->roster->ready)) {
            hub_say(h, "Nobody else is here yet. Import characters on the main menu: Extras, S.O.U.L.", false);
            return;
        }
        choice_step(c, (Choice)row->choice, direction);
    }
    hub_say(h, NULL, false);
    h->request = HUB_SAVE;
    fill(h);
}

/* The one that is played from the next stage on. */
static void pick(Hub *h)
{
    const RosterMember *m = hub_member(h, h->selected);
    Choices *c = mine(h);
    char text[SOUL_ID + 32];
    if (hub_manages(h) && m) {
        h->target = h->rows[h->selected].choice;
        go(h, HUB_MEMBER);
        return;
    }
    if (m && *m->file.error) {
        hub_say(h, "This package can't be used. The reason is on the right.", false);
        return;
    }
    if (hub_manages(h)) {
        hub_say(h, "Sub-Zero is always there. Choose who plays under Play: one of the modes, then Character.", true);
        return;
    }
    c->value[CHOICE_FIGHTER] = h->rows[h->selected].choice + 1;
    *c->absent = 0;
    choices_roster(c, c->roster); /* closes what doesn't go with him */
    snprintf(text, sizeof text, "You play %s.", m ? m->file.name : "Sub-Zero");
    hub_say(h, text, true);
    h->request = HUB_SAVE;
}

/* At once, or after a question if something of the player's is in the way. */
static void act(Hub *h, HubRequest what)
{
    const bool asked = h->screen == HUB_SURE;
    if (!asked && (what != HUB_AGAIN || roster_guarded(hub_target(h)))) {
        h->sure = what;
        go(h, HUB_SURE);
        return;
    }
    if (asked) leave(h);
    h->request = what;
}

/* The address says it from now on, so that this is asked once for a session. */
static void go_plain(Hub *h)
{
    char bare[sizeof h->server];
    if (h->screen == HUB_ROOM) {
        snprintf(h->server, sizeof h->server, "%s", h->lobby->seat.server);
        snprintf(h->password, sizeof h->password, "%s", h->lobby->seat.password);
    }
    snprintf(bare, sizeof bare, "%s", h->server);
    snprintf(h->server, sizeof h->server, "ws://%.*s", (int)sizeof h->server - 6, bare);
    if (h->screen == HUB_ROOM) h->request = HUB_MOVE;
    else {
        go(h, HUB_WAIT);
        h->request = HUB_CONNECT;
    }
}

static void activate(Hub *h)
{
    if (h->selected < 0) {
        h->stage = h->selected + WORLD_STAGES;
        if (h->run.over && !h->linked) hub_say(h, "This run is over. A new one starts from the first screen.", false);
        else if (h->linked && !run_enters(&h->run, &h->plan, world_stages[h->stage].number)) hub_say(h, "This stage is locked. The item that opens it lies somewhere in the multiworld.", false);
        else h->request = HUB_ENTER;
        return;
    }
    switch (h->rows[h->selected].item) {
    case ROW_CHOICE:
    case ROW_SLOT: change(h, 0); break;
    case ROW_SEED: begin_typing(h, FIELD_SEED); break;
    case ROW_BEGIN:
        if (h->have_run && !h->run.over && !h->run.won) go(h, HUB_REPLACE);
        else h->request = HUB_BEGIN;
        break;
    case ROW_REPLACE: h->request = HUB_BEGIN; break;
    case ROW_CONTINUE: go(h, HUB_MAP); break;
    case ROW_NEW:
        if (!h->draft.seed[0]) h->request = HUB_SEED;
        go(h, HUB_NEW);
        break;
    case ROW_RULES: go(h, HUB_RULES); break;
    case ROW_SETTINGS: go(h, HUB_SETTINGS); break;
    case ROW_RESUME:
    case ROW_FRESH:
        h->resume = h->rows[h->selected].item == ROW_RESUME;
        h->request = HUB_STORY;
        break;
    case ROW_ROSTER:
        go(h, HUB_ROSTER);
        if (!hub_manages(h)) choose(h, chosen(h)->value[CHOICE_FIGHTER]);
        h->request = HUB_LOOK;
        break;
    case ROW_MEMBER: pick(h); break;
    case ROW_IMPORT: go(h, HUB_IMPORT); break;
    case ROW_CACHED: h->request = HUB_CACHED; break;
    case ROW_IMAGE: h->request = HUB_IMAGE; break;
    case ROW_PACKAGE: h->request = HUB_PACKAGE; break;
    case ROW_EXAMPLE: h->request = HUB_EXAMPLE; break;
    case ROW_FOLDER: h->request = HUB_FOLDER; break;
    case ROW_UPDATE: h->request = HUB_UPDATE; break;
    case ROW_AGAIN: act(h, HUB_AGAIN); break;
    case ROW_DELETE: act(h, h->screen == HUB_SEAT || (h->screen == HUB_SURE && h->up[HUB_SURE] == HUB_SEAT) ? HUB_FORGET : HUB_DELETE); break;
    case ROW_RELEASE: act(h, HUB_RELEASE); break;
    case ROW_COLLECT: act(h, HUB_COLLECT); break;
    case ROW_PLAIN:
        act(h, HUB_PLAIN);
        if (h->request != HUB_PLAIN) break; /* asked first */
        h->request = HUB_NOTHING;
        go_plain(h);
        break;
    case ROW_TEXT: begin_typing(h, (HubField)h->rows[h->selected].choice); break;
    case ROW_SIT:
        if (h->screen == HUB_NET && h->lobby->seated) hub_sit(h);
        else {
            if (h->screen == HUB_NET) h->seat = 0;
            h->request = HUB_SIT;
        }
        break;
    case ROW_JOIN:
        if (h->screen == HUB_ROOM) {
            snprintf(h->server, sizeof h->server, "%s", h->lobby->seat.server);
            snprintf(h->password, sizeof h->password, "%s", h->lobby->seat.password);
        } else {
            *h->password = 0;
            if (!*h->name && h->lobby && h->lobby->count) snprintf(h->name, sizeof h->name, "%s", h->lobby->entry[0].name);
        }
        go(h, HUB_JOIN);
        break;
    case ROW_CONNECT:
        if (moves(h)) {
            leave(h);
            h->request = HUB_MOVE;
        } else if (!*h->name) {
            choose(h, 1);
            hub_say(h, "The slot name is the one in your YAML file.", false);
        } else {
            go(h, HUB_WAIT);
            h->request = HUB_CONNECT;
        }
        break;
    case ROW_SEATS: go(h, HUB_SEATS); break;
    case ROW_SEAT:
        h->seat = h->rows[h->selected].choice;
        go(h, HUB_SEAT);
        break;
    case ROW_ROOM: go(h, HUB_ROOM); break;
    case ROW_RETRY: h->request = HUB_RETRY; break;
    case ROW_HINTS:
        go(h, HUB_HINTS);
        hub_refresh(h);
        break;
    case ROW_TALK:
        h->back = 0;
        go(h, HUB_TALK);
        break;
    case ROW_ASK:
        if (h->wanted >= 0) h->request = HUB_ASK;
        break;
    case ROW_HINT:
    case ROW_DEATH: change(h, 1); break;
    case ROW_LIST: h->request = HUB_LIST; break;
    case ROW_BACK: leave(h); break;
    }
}

/* Two rows of four stages above the rows, which stand side by side. */
static void map_nav(Hub *h, HubNav nav)
{
    enum { COLUMNS = 4 };
    int at = h->selected + WORLD_STAGES;
    if (at >= WORLD_STAGES) {
        int row = h->selected;
        if (nav == HUB_LEFT) row = (row + h->count - 1) % h->count;
        if (nav == HUB_RIGHT) row = (row + 1) % h->count;
        if (nav == HUB_UP || nav == HUB_DOWN) row = h->stage % COLUMNS + (nav == HUB_UP ? COLUMNS : 0) - WORLD_STAGES;
        h->selected = row;
        if (row < 0) h->stage = row + WORLD_STAGES;
        return;
    }
    const int column = at % COLUMNS;
    if (nav == HUB_LEFT) at += column ? -1 : COLUMNS - 1;
    if (nav == HUB_RIGHT) at += column < COLUMNS - 1 ? 1 : 1 - COLUMNS;
    h->stage = at;
    if (nav == HUB_UP) at -= COLUMNS;
    if (nav == HUB_DOWN) at += COLUMNS;
    if (at < 0 || at >= WORLD_STAGES) {
        h->selected = 0;
        return;
    }
    h->stage = at;
    h->selected = at - WORLD_STAGES;
}

void hub_nav(Hub *h, HubNav nav)
{
    if (h->typing) {
        if (nav == HUB_LEFT || nav == HUB_RIGHT) return;
        if (nav == HUB_ACCEPT && h->field == FIELD_SAY && *h->say) {
            h->request = HUB_SAY; /* and on to the next line */
            return;
        }
        end_typing(h);
        if (nav == HUB_ACCEPT && h->screen == HUB_JOIN) choose(h, h->selected + 1);
        if (nav == HUB_ACCEPT || nav == HUB_BACK) return;
    }
    if (nav == HUB_ACCEPT) activate(h);
    else if (nav == HUB_BACK) leave(h);
    else if (h->screen == HUB_TALK && nav >= HUB_LEFT) scroll(h, nav == HUB_LEFT ? HUB_LINES - 2 : 2 - HUB_LINES);
    else if (h->screen == HUB_MAP) map_nav(h, nav);
    else if (nav == HUB_UP) choose(h, (h->selected + h->count - 1) % h->count);
    else if (nav == HUB_DOWN) choose(h, (h->selected + 1) % h->count);
    else change(h, nav == HUB_LEFT ? -1 : 1);
}

HubBox hub_card(int stage)
{
    return (HubBox){100 + 275 * (float)(stage % 4), 104 + 164 * (float)(stage / 4), 255, 150};
}

HubBox hub_box(const Hub *h, int row)
{
    const float y = (float)row;
    switch (h->screen) {
    case HUB_MAP: return row < 0 ? hub_card(row + WORLD_STAGES) : (HubBox){100 + 275 * y, 522, 255, 46};
    case HUB_RULES:
    case HUB_SETTINGS: return (HubBox){330, 126 + 46 * (y - (float)h->top), 790, 43};
    case HUB_SEATS:
    case HUB_HINTS: return (HubBox){142, 126 + 46 * (y - (float)h->top), 978, 43};
    case HUB_ROOM: return (HubBox){80, 206 + 58 * y, 560, 50};
    case HUB_TALK: return (HubBox){100, 526 + 44 * y, 1080, 42};
    case HUB_ROSTER: return (HubBox){84, 126 + 46 * (y - (float)h->top), 510, 43};
    case HUB_SURE:
    case HUB_REPLACE: return (HubBox){80, 290 + 58 * y, 560, 50};
    default: return (HubBox){80, 262 + 58 * y, 600, 50}; /* room for a seed */
    }
}

bool hub_point(Hub *h, float x, float y, bool click, bool *back)
{
    for (int i = first(h); i < h->count; ++i) {
        if (hub_scrolls(h) && (i < h->top || i >= h->top + HUB_VISIBLE)) continue;
        const HubBox b = hub_box(h, i);
        if (x < b.x || x >= b.x + b.w || y < b.y || y >= b.y + b.h) continue;
        if (h->typing && i != h->selected) {
            if (!click) return true; /* a mouse that is only in the way */
            end_typing(h);
        }
        h->selected = i;
        if (i < 0) h->stage = i + WORLD_STAGES;
        if (!click) return true;
        *back = i >= 0 && h->rows[i].item == ROW_BACK;
        if (i >= 0 && hub_row_steps(h, i) && x > b.x + b.w * .5f) change(h, x < b.x + b.w * .75f ? -1 : 1);
        else activate(h);
        return true;
    }
    return false;
}

void hub_wheel(Hub *h, int rows)
{
    if (h->screen == HUB_TALK) scroll(h, 3 * rows);
    if (!hub_scrolls(h)) return;
    int top = h->top - rows, most = h->count - HUB_VISIBLE;
    if (top > most) top = most;
    if (top < 0) top = 0;
    h->top = top;
    if (h->selected < top) h->selected = top;
    if (h->selected >= top + HUB_VISIBLE) h->selected = top + HUB_VISIBLE - 1;
}

void hub_tick(Hub *h, float seconds)
{
    const float dt = seconds < 0 ? 0 : seconds > .05f ? .05f : seconds;
    h->shown = h->shown + dt / .1f > 1 ? 1 : h->shown + dt / .1f;
    h->settled = h->seen == h->selected ? h->settled + dt : 0;
    h->seen = h->selected;
}

HubRequest hub_take(Hub *h)
{
    const HubRequest r = h->request;
    h->request = HUB_NOTHING;
    return r;
}

/* ---- For the drawing ------------------------------------------------------ */

StageCount hub_count(const Hub *h, int index)
{
    StageCount n = {0};
    const int stage = world_stages[index].number;
    const uint32_t keys = run_keys(&h->run, &h->plan);
    for (unsigned i = 0; i < h->plan.count; ++i) {
        if (places[i].stage != stage) continue;
        ++n.places;
        n.found += run_has(&h->run, i);
    }
    n.locked = !run_enters(&h->run, &h->plan, stage);
    n.open = n.locked ? 0 : run_open_places(&h->run, &h->plan, stage);
    for (int k = FIRST_KEY; k < REWARDS; ++k) {
        if (reward_info[k].stage != stage) continue;
        ++n.all_keys;
        n.keys += (keys & KEY(k)) != 0;
    }
    n.cleared = h->run.cleared >> index & 1;
    return n;
}

unsigned hub_found(const Hub *h)
{
    unsigned n = 0;
    for (unsigned i = 0; i < h->plan.count; ++i) n += run_has(&h->run, i);
    return n;
}

bool hub_row_steps(const Hub *h, int row)
{
    const HubItem item = h->rows[row].item;
    /* The rows of the map stand side by side, so left and right go along them. */
    if (item == ROW_ROSTER) return h->screen == HUB_HOME || h->screen == HUB_TALE || h->screen == HUB_NET;
    if (item == ROW_HINT) {
        const ApHint *hint = hub_hint(h, row);
        return hint && hint->status != HINT_FOUND && receives(client(h), hint);
    }
    return item == ROW_CHOICE || item == ROW_FRESH || item == ROW_SEED || item == ROW_SLOT || item == ROW_ASK || item == ROW_DEATH;
}

const RosterMember *hub_member(const Hub *h, int row)
{
    return row >= 0 && h->rows[row].item == ROW_MEMBER && h->rows[row].choice >= 0 ? &h->draft.roster->member[h->rows[row].choice] : NULL;
}

bool hub_row_open(const Hub *h, int row)
{
    const RosterMember *m = hub_member(h, row);
    if (m) return !*m->file.error || hub_manages(h);
    if (h->rows[row].item == ROW_ASK) return h->wanted >= 0 && hub_online(h);
    if (h->rows[row].item == ROW_HINT) return hub_hint(h, row) && hub_hint(h, row)->status != HINT_FOUND;
    return h->rows[row].item != ROW_CHOICE || choice_open(chosen(h), (Choice)h->rows[row].choice);
}

static bool plays(const Choices *c, int member)
{
    return !*c->absent && c->value[CHOICE_FIGHTER] == member + 1;
}

static const char *member_text(const Hub *h, const RosterMember *m, int member)
{
    if (m && *m->file.error) return "Damaged";
    if (!hub_manages(h)) return plays(chosen(h), member) ? "In play" : "Choose";
    if (m && m->origin.older) return "Older version";
    const bool story = plays(&h->tale, member) || plays(&h->parked, member), run = plays(&h->draft, member), net = plays(&h->net, member);
    return story + run + net > 1 ? "In several modes" : story ? "In the story" : run ? "In the Randomizer" : net ? "In Archipelago" : m ? "Installed" : "Built in";
}

const char *hub_loss(const Hub *h)
{
    static const char *const all[] = {"", "Your story goes on with Sub-Zero.", "Your run goes on with Sub-Zero.",
                                      "Your story and your run go on with Sub-Zero.", "Archipelago goes on with Sub-Zero.",
                                      "Your story and Archipelago go on with Sub-Zero.", "Your run and Archipelago go on with Sub-Zero.",
                                      "Your story, your run and Archipelago go on with Sub-Zero."};
    return all[(plays(&h->tale, h->target) || plays(&h->parked, h->target)) + 2 * plays(&h->draft, h->target) + 4 * plays(&h->net, h->target)];
}

void hub_row_text(const Hub *h, int row, char *label, size_t label_size, char *value, size_t value_size)
{
    static const char *const labels[] = {
        [ROW_SEED] = "Seed", [ROW_BEGIN] = "Start this run", [ROW_CONTINUE] = "Continue", [ROW_NEW] = "New run",
        [ROW_RULES] = "Rules", [ROW_SETTINGS] = "Settings", [ROW_ROSTER] = "Character", [ROW_LIST] = "Spoiler list",
        [ROW_BACK] = "Back", [ROW_REPLACE] = "Start the new run", [ROW_RESUME] = "Continue", [ROW_FRESH] = "New game",
        [ROW_SLOT] = "Save slot", [ROW_MEMBER] = "Sub-Zero", [ROW_IMPORT] = "Import character", [ROW_IMAGE] = "From ROM",
        [ROW_CACHED] = "From installed Trilogy",
        [ROW_PACKAGE] = "From package", [ROW_EXAMPLE] = "Add an example", [ROW_FOLDER] = "Open their folder",
        [ROW_AGAIN] = "Import again", [ROW_DELETE] = "Delete", [ROW_UPDATE] = "Update characters",
        [ROW_SIT] = "Continue", [ROW_JOIN] = "New connection", [ROW_SEATS] = "Sessions", [ROW_SEAT] = "Damaged session", [ROW_TEXT] = "",
        [ROW_CONNECT] = "Connect", [ROW_ROOM] = "Multiworld", [ROW_RETRY] = "Connect now", [ROW_HINTS] = "Hints", [ROW_TALK] = "Messages",
        [ROW_ASK] = "Ask for a hint", [ROW_HINT] = "", [ROW_RELEASE] = "Release", [ROW_COLLECT] = "Collect", [ROW_DEATH] = "DeathLink",
        [ROW_PLAIN] = "Go on without encryption"};
    static const char *const fields[] = {"Seed", "Server", "Slot name", "Password", "Say"};
    const Client *c = client(h);
    const ApHint *hint = hub_hint(h, row);
    const SeatEntry *seat = h->rows[row].item == ROW_SEAT && h->lobby && h->rows[row].choice < (int)h->lobby->count ? &h->lobby->entry[h->rows[row].choice] : NULL;
    const RosterMember *m = hub_member(h, row);
    const HubRow *r = &h->rows[row];
    const char *text = r->item == ROW_CHOICE ? choice_info[r->choice].label : labels[r->item];
    if (h->screen == HUB_SOUL && r->item == ROW_ROSTER) text = "Manage characters";
    if (h->screen == HUB_REPLACE && r->item == ROW_BACK) text = "Keep my run";
    if (h->screen == HUB_SURE && r->item == ROW_BACK) text = h->sure == HUB_PLAIN ? "Don't connect" : "Leave it as it is";
    if (h->screen == HUB_SETTINGS && r->item == ROW_RULES) text = "Rules of new runs";
    if (h->screen == HUB_WAIT) text = "Cancel";
    if (h->screen == HUB_ROOM && r->item == ROW_JOIN) text = "Server address";
    if (r->item == ROW_TEXT) text = fields[r->choice];
    if (seat && !seat->damaged) text = seat->name;
    if (r->item == ROW_FRESH && !h->saved[h->slot]) text = "Start";
    if (m) text = m->file.name;
    snprintf(label, label_size, "%s", text);
    if (hint) snprintf(label, label_size, "%s%s%s", client_item(c, hint->receiver, hint->item), receives(c, hint) ? "" : " for ", receives(c, hint) ? "" : client_player(c, hint->receiver));
    *value = 0;
    switch (r->item) {
    case ROW_RESUME: snprintf(value, value_size, "%s", h->saved[h->slot]); break;
    case ROW_CHOICE:
    case ROW_FRESH: choice_text(chosen(h), (Choice)r->choice, value, value_size); break;
    case ROW_SEED: snprintf(value, value_size, "%s%s", h->draft.seed, h->typing ? "_" : ""); break;
    case ROW_SIT:
        if (h->screen == HUB_NET) snprintf(value, value_size, "%s", h->lobby->seated ? h->lobby->seat.name : h->lobby->entry[0].damaged ? "Damaged" : h->lobby->entry[0].name);
        break;
    case ROW_SEATS: snprintf(value, value_size, "%u", h->lobby->count); break;
    case ROW_SEAT:
        if (!seat) break;
        if (seat->damaged) snprintf(value, value_size, "%s", seat->folder);
        else snprintf(value, value_size, "%s   %s", seat->won ? "Goal reached" : "On the way", seat->server);
        break;
    case ROW_TEXT: {
        char stars[AP_NAME] = "";
        for (const char *p = h->password; *p; ++p)
            if (((unsigned char)*p & 0xc0) != 0x80) stars[strlen(stars)] = '*';
        snprintf(value, value_size, "%s%s", r->choice == FIELD_SERVER ? h->server : r->choice == FIELD_NAME ? h->name : r->choice == FIELD_PASSWORD ? stars : h->say,
                 h->typing && h->field == (HubField)r->choice ? "_" : "");
        break;
    }
    case ROW_HINTS: snprintf(value, value_size, "%u", c ? c->hint_count : 0); break;
    case ROW_ASK: snprintf(value, value_size, "%s", h->wanted < 0 || !c ? "Nothing is missing" : client_item(c, c->slot, h->wanted + AP_FIRST_ID)); break;
    case ROW_HINT: snprintf(value, value_size, "%s", hint ? status_name(hint->status) : ""); break;
    case ROW_DEATH: snprintf(value, value_size, "%s", h->lobby && h->lobby->seat.death_link ? "On" : "Off"); break;
    case ROW_SLOT: snprintf(value, value_size, "%d:  %s", h->slot + 1, h->saved[h->slot] ? h->saved[h->slot] : "Empty"); break;
    case ROW_ROSTER:
        if (h->screen == HUB_SOUL) snprintf(value, value_size, "%u installed", h->draft.roster ? h->draft.roster->count : 0);
        /* The map has no room for both. */
        else if (h->screen != HUB_MAP) choice_text(chosen(h), CHOICE_FIGHTER, value, value_size);
        break;
    case ROW_RULES: snprintf(value, value_size, "Choose"); break;
    case ROW_MEMBER: snprintf(value, value_size, "%s", member_text(h, m, r->choice)); break;
    case ROW_UPDATE: snprintf(value, value_size, "%u older", roster_older(h->draft.roster)); break;
    case ROW_IMAGE: snprintf(value, value_size, "Trilogy"); break;
    case ROW_PACKAGE: snprintf(value, value_size, ".soul"); break;
    case ROW_CONTINUE: snprintf(value, value_size, "%s", h->run.won ? "Finished" : h->run.over ? "Over" : h->rules.seed); break;
    default: break;
    }
}

const char *hub_note(const Hub *h)
{
    if (h->selected < 0) return "";
    const HubItem item = h->rows[h->selected].item;
    if (h->screen == HUB_SURE) return h->sure == HUB_DELETE ? hub_loss(h) : "";
    if (h->screen == HUB_WAIT) return "";
    switch (item) {
    case ROW_CHOICE: return choice_info[h->rows[h->selected].choice].note;
    case ROW_RESUME: return choices_original(&h->tale) ? "The original game, from the last save" : "From the last save, with your character and settings";
    case ROW_FRESH: return choices_original(&h->tale) ? "The original game. Left and right: difficulty" : "With your character and settings. Left and right: difficulty";
    case ROW_SLOT: return "Two stories side by side, each with its own save, character and settings";
    case ROW_SIT: return "Goes on where you were, also while the server is away";
    case ROW_JOIN: return h->screen == HUB_ROOM ? "For a room that has moved, or that has another password now" : "With the address of a room and your slot name";
    case ROW_SEATS: return "Your multiworlds. Each has its own save";
    case ROW_SEAT: return "Continue or delete";
    case ROW_TEXT:
        switch (h->rows[h->selected].choice) {
        case FIELD_SERVER: return "As the room's page shows it, such as archipelago.gg:38281. ws:// before it: not encrypted";
        case FIELD_NAME: return "The name in your YAML file";
        case FIELD_PASSWORD: return "Only if the room asks for one. It is kept in the session's file, where it can be read";
        default: return h->typing ? "Enter: send it to everybody. A command begins with !" : "Enter: write to everybody.  Left and right: earlier and later messages";
        }
    case ROW_ROOM: return "The connection, hints and messages";
    case ROW_RETRY: return "Without it you play on, and everything is sent later";
    case ROW_HINTS: return "Where items lie, for you and for others";
    case ROW_TALK: return "What happened, and a line to the other players";
    case ROW_DEATH: return h->lobby && h->lobby->seat.death_link ? "When somebody with DeathLink falls, so do you, and the other way round" : "Falls are nobody else's business";
    case ROW_RELEASE: return "Sends out everything that still lies in your world";
    case ROW_PLAIN: return "This server offers no encrypted connection. You are asked first";
    case ROW_COLLECT: return "Brings everything of yours from the other worlds";
    case ROW_HINT: return hub_row_steps(h, h->selected) ? "Left and right: tell the finder whether you need it" : "";
    case ROW_SEED: return h->typing ? "Type any text. The same text gives the same run" : "Left and right: another one. Enter: type your own";
    case ROW_CONTINUE: return "The stage map of your run";
    case ROW_NEW: return "Choose a seed and the rules";
    case ROW_RULES: return "What a run asks of you and what lies where. It keeps them once it has begun";
    case ROW_SETTINGS: return h->story ? "Difficulty, save slot, controls and what is shown. Only for the story" : h->linked ? "Controls and what is shown. Only for Archipelago" : "Rules, controls and what is shown. Only for the Randomizer";
    case ROW_ROSTER: return h->screen == HUB_SOUL ? "Who is installed and what they can do. Delete them, import them again, or start your own"
                                                  : "Who you play. More of them: main menu, Extras, S.O.U.L.";
    case ROW_IMPORT: return "From your own Mortal Kombat Trilogy, or a character that somebody made";
    case ROW_CACHED: return "Import from this installation. You can also choose another ROM below";
    case ROW_IMAGE: return "Mortal Kombat Trilogy for Nintendo 64, USA Rev. 2. Needed once, then its fighters are your own files";
    case ROW_PACKAGE: return "A character that somebody made. It can also be dropped on this window";
    case ROW_EXAMPLE: return "A drawn figure with two moves, to change into a character of your own";
    case ROW_UPDATE: return "Imports them again from your Trilogy image. Those that you changed stay as they are";
    case ROW_AGAIN: return "A fresh copy from your Trilogy image";
    case ROW_DELETE: return h->screen == HUB_SEAT ? "Only your save. The multiworld stays on its server" : hub_target(h) && roster_guarded(hub_target(h)) ? "Out of the list. The package itself is kept" : "An import from ROM brings the fighter back";
    case ROW_FOLDER: return "Put packages there or change them. Come back to this screen to see them";
    case ROW_MEMBER: return hub_manages(h) && h->rows[h->selected].choice >= 0 ? "Import again or delete" : "";
    case ROW_LIST: return "Writes where everything is into a text file. For when you are stuck";
    default: return "";
    }
}
