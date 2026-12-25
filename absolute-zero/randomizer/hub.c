#include "hub.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static void add(Hub *h, HubItem item, int choice, const char *section)
{
    if (h->count < HUB_ROWS) h->rows[h->count++] = (HubRow){item, choice, section};
}

static Choices *mine(Hub *h) { return h->story ? &h->tale : &h->draft; }
static const Choices *chosen(const Hub *h) { return h->story ? &h->tale : &h->draft; }

bool hub_manages(const Hub *h)
{
    return h->screen == HUB_ROSTER && h->up[HUB_ROSTER] == HUB_SOUL;
}

static void fill_settings(Hub *h)
{
    if (h->story) {
        add(h, ROW_CHOICE, CHOICE_DIFFICULTY, "Game");
        add(h, ROW_SLOT, 0, NULL);
    } else add(h, ROW_RULES, 0, "Run");
    for (int i = RUN_CHOICES; i < CHOICE_COUNT; ++i) {
        if (i == CHOICE_FIGHTER || (i == CHOICE_HUE && !choice_open(chosen(h), CHOICE_HUE))) continue;
        if (h->story && (i == CHOICE_AFTER || i == CHOICE_STORY)) continue;
        add(h, ROW_CHOICE, i, choice_info[i].section);
    }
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
    case HUB_MAP:
        add(h, ROW_ROSTER, CHOICE_FIGHTER, NULL);
        add(h, ROW_SETTINGS, 0, NULL);
        add(h, ROW_LIST, 0, NULL);
        break;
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
        add(h, h->sure == HUB_DELETE ? ROW_DELETE : ROW_AGAIN, 0, NULL);
        return;
    case HUB_IMPORT:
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
    h->marker = (float)h->selected;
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
    show(h, HUB_HOME);
}

void hub_enter(Hub *h, HubScreen screen)
{
    h->story = screen == HUB_TALE;
    h->up[HUB_MAP] = HUB_HOME;
    h->last[HUB_HOME] = 0;
    show(h, screen);
}

bool hub_imports(const Hub *h)
{
    return h->screen == HUB_SOUL || h->screen == HUB_IMPORT || h->screen == HUB_MEMBER || hub_manages(h);
}

bool hub_scrolls(const Hub *h)
{
    return h->screen == HUB_RULES || h->screen == HUB_SETTINGS || h->screen == HUB_ROSTER;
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
    if ((h->screen == HUB_MEMBER || h->screen == HUB_SURE) && h->target < 0) {
        /* He is gone: back to the list, to the one after him. */
        show(h, HUB_ROSTER);
        choose(h, h->last[HUB_ROSTER]);
        h->marker = (float)h->selected;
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
    if (h->screen <= HUB_SOUL) {
        h->request = HUB_CLOSE;
        return;
    }
    const HubScreen to = h->up[h->screen];
    show(h, to);
    choose(h, h->last[to]);
    h->marker = (float)h->selected;
}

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
        hub_say(h, "Sub-Zero is always there. Choose who plays under Play: Story or Randomizer, then Character.", true);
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
    if (!asked && (what == HUB_DELETE || roster_guarded(hub_target(h)))) {
        h->sure = what;
        go(h, HUB_SURE);
        return;
    }
    if (asked) leave(h);
    h->request = what;
}

static void activate(Hub *h)
{
    if (h->selected < 0) {
        h->stage = h->selected + WORLD_STAGES;
        if (h->run.over) hub_say(h, "This run is over. A new one starts from the first screen.", false);
        else h->request = HUB_ENTER;
        return;
    }
    switch (h->rows[h->selected].item) {
    case ROW_CHOICE:
    case ROW_SLOT: change(h, 0); break;
    case ROW_SEED: h->typing = h->fresh = true; break;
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
    case ROW_IMAGE: h->request = HUB_IMAGE; break;
    case ROW_PACKAGE: h->request = HUB_PACKAGE; break;
    case ROW_EXAMPLE: h->request = HUB_EXAMPLE; break;
    case ROW_FOLDER: h->request = HUB_FOLDER; break;
    case ROW_UPDATE: h->request = HUB_UPDATE; break;
    case ROW_AGAIN: act(h, HUB_AGAIN); break;
    case ROW_DELETE: act(h, HUB_DELETE); break;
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
        h->typing = false;
        if (!h->draft.seed[0]) h->request = HUB_SEED;
        if (nav == HUB_ACCEPT || nav == HUB_BACK) return;
    }
    if (nav == HUB_ACCEPT) activate(h);
    else if (nav == HUB_BACK) leave(h);
    else if (h->screen == HUB_MAP) map_nav(h, nav);
    else if (nav == HUB_UP) choose(h, (h->selected + h->count - 1) % h->count);
    else if (nav == HUB_DOWN) choose(h, (h->selected + 1) % h->count);
    else change(h, nav == HUB_LEFT ? -1 : 1);
}

HubBox hub_card(int stage)
{
    return (HubBox){100 + 275 * (float)(stage % 4), 136 + 172 * (float)(stage / 4), 255, 152};
}

HubBox hub_box(const Hub *h, int row)
{
    const float y = (float)row;
    switch (h->screen) {
    case HUB_MAP: return row < 0 ? hub_card(row + WORLD_STAGES) : (HubBox){100 + 275 * y, 586, 255, 48};
    case HUB_RULES:
    case HUB_SETTINGS: return (HubBox){290, 126 + 46 * (y - (float)h->top), 700, 42};
    case HUB_ROSTER: return (HubBox){90, 126 + 46 * (y - (float)h->top), 500, 42};
    case HUB_SURE:
    case HUB_REPLACE: return (HubBox){440, 340 + 56 * y, 400, 48};
    case HUB_NEW: return (HubBox){290, 270 + 56 * y, 700, 48}; /* room for a seed */
    default: return (HubBox){360, 270 + 56 * y, 560, 48};
    }
}

void hub_point(Hub *h, float x, float y, bool click)
{
    for (int i = first(h); i < h->count; ++i) {
        if (hub_scrolls(h) && (i < h->top || i >= h->top + HUB_VISIBLE)) continue;
        const HubBox b = hub_box(h, i);
        if (x < b.x || x >= b.x + b.w || y < b.y || y >= b.y + b.h) continue;
        if (h->typing && i != h->selected) {
            h->typing = false;
            if (!h->draft.seed[0]) h->request = HUB_SEED;
        }
        h->selected = i;
        if (i < 0) h->stage = i + WORLD_STAGES;
        if (!click) return;
        if (i >= 0 && hub_row_steps(h, i) && x > b.x + b.w * .5f) change(h, x < b.x + b.w * .75f ? -1 : 1);
        else activate(h);
        return;
    }
}

void hub_wheel(Hub *h, int rows)
{
    if (!hub_scrolls(h)) return;
    int top = h->top - rows, most = h->count - HUB_VISIBLE;
    if (top > most) top = most;
    if (top < 0) top = 0;
    h->top = top;
    if (h->selected < top) h->selected = top;
    if (h->selected >= top + HUB_VISIBLE) h->selected = top + HUB_VISIBLE - 1;
}

void hub_type(Hub *h, char c)
{
    if (!h->typing) return;
    if (h->fresh) h->draft.seed[0] = 0;
    h->fresh = false;
    const size_t n = strlen(h->draft.seed);
    if (c == 8) {
        if (n) h->draft.seed[n - 1] = 0;
    } else if (n < SEED_TEXT && c >= ' ' && c < 127 && (n || c != ' ')) {
        h->draft.seed[n] = c;
        h->draft.seed[n + 1] = 0;
    }
}

void hub_tick(Hub *h, float seconds)
{
    const float dt = seconds < 0 ? 0 : seconds > .05f ? .05f : seconds;
    h->shown = h->shown + dt / .22f > 1 ? 1 : h->shown + dt / .22f;
    h->marker += ((float)h->selected - h->marker) * (1 - expf(-22 * dt));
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
    n.open = run_open_places(&h->run, &h->plan, stage);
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
    if (item == ROW_ROSTER) return h->screen == HUB_HOME || h->screen == HUB_TALE;
    return item == ROW_CHOICE || item == ROW_FRESH || item == ROW_SEED || item == ROW_SLOT;
}

const RosterMember *hub_member(const Hub *h, int row)
{
    return row >= 0 && h->rows[row].item == ROW_MEMBER && h->rows[row].choice >= 0 ? &h->draft.roster->member[h->rows[row].choice] : NULL;
}

bool hub_row_open(const Hub *h, int row)
{
    const RosterMember *m = hub_member(h, row);
    if (m) return !*m->file.error || hub_manages(h);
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
    const bool story = plays(&h->tale, member) || plays(&h->parked, member), run = plays(&h->draft, member);
    return story && run ? "In both modes" : story ? "In the story" : run ? "In the Randomizer" : m ? "Installed" : "Built in";
}

const char *hub_loss(const Hub *h)
{
    const bool story = plays(&h->tale, h->target) || plays(&h->parked, h->target), run = plays(&h->draft, h->target);
    return story && run ? "Your story and your run go on with Sub-Zero." : story ? "Your story goes on with Sub-Zero."
         : run ? "Your run goes on with Sub-Zero." : "";
}

void hub_row_text(const Hub *h, int row, char *label, size_t label_size, char *value, size_t value_size)
{
    static const char *const labels[] = {
        [ROW_SEED] = "Seed", [ROW_BEGIN] = "Start this run", [ROW_CONTINUE] = "Continue", [ROW_NEW] = "New run",
        [ROW_RULES] = "Rules", [ROW_SETTINGS] = "Settings", [ROW_ROSTER] = "Character", [ROW_LIST] = "Spoiler list",
        [ROW_BACK] = "Back", [ROW_REPLACE] = "Start the new run", [ROW_RESUME] = "Continue", [ROW_FRESH] = "New game",
        [ROW_SLOT] = "Save slot", [ROW_MEMBER] = "Sub-Zero", [ROW_IMPORT] = "Import character", [ROW_IMAGE] = "From ROM",
        [ROW_PACKAGE] = "From package", [ROW_EXAMPLE] = "Add an example", [ROW_FOLDER] = "Open their folder",
        [ROW_AGAIN] = "Import again", [ROW_DELETE] = "Delete", [ROW_UPDATE] = "Update characters"};
    const RosterMember *m = hub_member(h, row);
    const HubRow *r = &h->rows[row];
    const char *text = r->item == ROW_CHOICE ? choice_info[r->choice].label : labels[r->item];
    if (h->screen == HUB_SOUL && r->item == ROW_ROSTER) text = "Manage characters";
    if (h->screen == HUB_REPLACE && r->item == ROW_BACK) text = "Keep my run";
    if (h->screen == HUB_SURE && r->item == ROW_BACK) text = "Leave it as it is";
    if (h->screen == HUB_SETTINGS && r->item == ROW_RULES) text = "Rules of new runs";
    if (r->item == ROW_FRESH && !h->saved[h->slot]) text = "Start";
    if (m) text = m->file.name;
    snprintf(label, label_size, "%s", text);
    *value = 0;
    switch (r->item) {
    case ROW_RESUME: snprintf(value, value_size, "%s", h->saved[h->slot]); break;
    case ROW_CHOICE:
    case ROW_FRESH: choice_text(chosen(h), (Choice)r->choice, value, value_size); break;
    case ROW_SEED: snprintf(value, value_size, "%s%s", h->draft.seed, h->typing ? "_" : ""); break;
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
    switch (item) {
    case ROW_CHOICE: return choice_info[h->rows[h->selected].choice].note;
    case ROW_RESUME: return choices_original(&h->tale) ? "The original game, from the last save" : "From the last save, with your character and settings";
    case ROW_FRESH: return choices_original(&h->tale) ? "The original game. Left and right: difficulty" : "With your character and settings. Left and right: difficulty";
    case ROW_SLOT: return "Two stories side by side, each with its own save, character and settings";
    case ROW_SEED: return h->typing ? "Type any text. The same text gives the same run" : "Left and right: another one. Enter: type your own";
    case ROW_CONTINUE: return "The stage map of your run";
    case ROW_NEW: return "Choose a seed and the rules";
    case ROW_RULES: return "What a run asks of you and what lies where. It keeps them once it has begun";
    case ROW_SETTINGS: return h->story ? "Difficulty, save slot, controls and what is shown. Only for the story" : "Rules, controls and what is shown. Only for the Randomizer";
    case ROW_ROSTER: return h->screen == HUB_SOUL ? "Who is installed and what they can do. Delete them, import them again, or start your own"
                                                  : "Who you play. More of them: main menu, Extras, S.O.U.L.";
    case ROW_IMPORT: return "From your own Mortal Kombat Trilogy, or a character that somebody made";
    case ROW_IMAGE: return "Mortal Kombat Trilogy for Nintendo 64, USA Rev. 2. Needed once, then its fighters are your own files";
    case ROW_PACKAGE: return "A character that somebody made. It can also be dropped on this window";
    case ROW_EXAMPLE: return "A drawn figure with two moves, to change into a character of your own";
    case ROW_UPDATE: return "Imports them again from your Trilogy image. Those that you changed stay as they are";
    case ROW_AGAIN: return "A fresh copy from your Trilogy image";
    case ROW_DELETE: return hub_target(h) && roster_guarded(hub_target(h)) ? "Out of the list. The package itself is kept" : "An import from ROM brings the fighter back";
    case ROW_FOLDER: return "Put packages there or change them. Come back to this screen to see them";
    case ROW_MEMBER: return hub_manages(h) && h->rows[h->selected].choice >= 0 ? "Import again or delete" : "";
    case ROW_LIST: return "Writes where everything is into a text file. For when you are stuck";
    default: return "";
    }
}
