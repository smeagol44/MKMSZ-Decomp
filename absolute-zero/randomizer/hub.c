#include "hub.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static void add(Hub *h, HubItem item, int choice, const char *section)
{
    if (h->count < HUB_ROWS) h->rows[h->count++] = (HubRow){item, choice, section};
}

static void fill(Hub *h)
{
    h->count = 0;
    switch (h->screen) {
    case HUB_HOME:
        if (h->have_run) add(h, ROW_CONTINUE, 0, NULL);
        add(h, ROW_NEW, 0, NULL);
        add(h, ROW_EXTRAS, 0, NULL);
        add(h, ROW_STORY, 0, NULL);
        add(h, ROW_BACK, 0, NULL);
        break;
    case HUB_MAP:
        add(h, ROW_EXTRAS, 0, NULL);
        add(h, ROW_LIST, 0, NULL);
        add(h, ROW_BACK, 0, NULL);
        break;
    case HUB_NEW:
        add(h, ROW_BEGIN, 0, NULL);
        add(h, ROW_SEED, 0, NULL);
        for (int i = 0; i < RUN_CHOICES; ++i) add(h, ROW_CHOICE, i, choice_info[i].section);
        add(h, ROW_BACK, 0, NULL);
        break;
    case HUB_EXTRAS:
        for (int i = RUN_CHOICES; i < CHOICE_COUNT; ++i) {
            if (i == CHOICE_HUE && !choice_open(&h->draft, CHOICE_HUE)) continue;
            add(h, ROW_CHOICE, i, choice_info[i].section);
            if (i == CHOICE_FIGHTER) add(h, ROW_ROSTER, 0, NULL);
        }
        add(h, ROW_BACK, 0, NULL);
        break;
    case HUB_REPLACE:
        add(h, ROW_BACK, 0, NULL);
        add(h, ROW_REPLACE, 0, NULL);
        break;
    case HUB_TALE:
        if (h->saved) add(h, ROW_RESUME, 0, NULL);
        add(h, ROW_FRESH, CHOICE_DIFFICULTY, NULL);
        add(h, ROW_BACK, 0, NULL);
        break;
    case HUB_ROSTER:
        for (int i = -1; i < (h->draft.roster ? (int)h->draft.roster->count : 0); ++i) add(h, ROW_MEMBER, i, NULL);
        if (h->list == HUB_SOUL) {
            add(h, ROW_EXAMPLE, 0, NULL);
            add(h, ROW_FOLDER, 0, NULL);
        }
        add(h, ROW_BACK, 0, NULL);
        break;
    case HUB_SOUL:
        add(h, ROW_IMAGE, 0, NULL);
        add(h, ROW_PACKAGE, 0, NULL);
        add(h, ROW_ROSTER, 0, NULL);
        add(h, ROW_BACK, 0, NULL);
        break;
    }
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

void hub_say(Hub *h, const char *text, bool good)
{
    snprintf(h->notice, sizeof h->notice, "%s", text ? text : "");
    h->good = good;
}

void hub_open(Hub *h)
{
    memset(h, 0, sizeof *h);
    choices_default(&h->draft);
    show(h, HUB_HOME);
}

void hub_enter(Hub *h)
{
    show(h, h->have_run ? HUB_MAP : HUB_HOME);
}

void hub_soul(Hub *h)
{
    show(h, HUB_SOUL);
}

static bool scrolls(const Hub *h)
{
    return h->screen == HUB_NEW || h->screen == HUB_EXTRAS || h->screen == HUB_ROSTER;
}

static void choose(Hub *h, int row)
{
    h->selected = row;
    if (!scrolls(h)) return;
    if (row < h->top) h->top = row;
    if (row >= h->top + HUB_VISIBLE) h->top = row - HUB_VISIBLE + 1;
}

void hub_roster(Hub *h, const Roster *roster)
{
    choices_roster(&h->draft, roster);
    choices_roster(&h->rules, roster);
    fill(h);
    if (h->screen != HUB_ROSTER) return;
    h->top = 0;
    choose(h, h->draft.value[CHOICE_FIGHTER]);
}

void hub_seek(Hub *h, const char *id)
{
    const int at = roster_find(h->draft.roster, id);
    if (h->screen == HUB_ROSTER && at >= 0) choose(h, at + 1);
}

static void leave(Hub *h)
{
    const int from = h->from;
    hub_say(h, NULL, false);
    switch (h->screen) {
    case HUB_HOME:
    case HUB_SOUL: h->request = HUB_CLOSE; break;
    case HUB_EXTRAS: show(h, h->back); break;
    case HUB_REPLACE: show(h, HUB_NEW); break;
    case HUB_ROSTER:
        show(h, h->list);
        choose(h, from);
        break;
    default: show(h, HUB_HOME); break;
    }
}

static void change(Hub *h, int direction)
{
    const HubRow *row = &h->rows[h->selected];
    if (row->item == ROW_SEED) {
        h->request = HUB_SEED;
        return;
    }
    if (row->item != ROW_CHOICE && row->item != ROW_FRESH) return;
    if (!choice_open(&h->draft, (Choice)row->choice)) return;
    if (row->choice == CHOICE_FIGHTER && !*h->draft.absent && !(h->draft.roster && h->draft.roster->ready)) {
        hub_say(h, "Nobody else is here yet. Import characters on the main menu: Extras, S.O.U.L.", false);
        return;
    }
    hub_say(h, NULL, false);
    choice_step(&h->draft, (Choice)row->choice, direction);
    if (h->screen == HUB_EXTRAS) h->request = HUB_SAVE;
    fill(h);
}

/* The one that is played from the next stage on. */
static void pick(Hub *h)
{
    const RosterMember *m = hub_member(h, h->selected);
    char text[SOUL_ID + 32];
    if (m && *m->file.error) {
        hub_say(h, "This package can't be used. The reason is on the right.", false);
        return;
    }
    h->draft.value[CHOICE_FIGHTER] = h->rows[h->selected].choice + 1;
    *h->draft.absent = 0;
    choices_roster(&h->draft, h->draft.roster); /* closes what doesn't go with him */
    snprintf(text, sizeof text, "You play %s.", m ? m->file.name : "Sub-Zero");
    hub_say(h, text, true);
    h->request = HUB_SAVE;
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
    case ROW_CHOICE: change(h, 0); break;
    case ROW_SEED: h->typing = h->fresh = true; break;
    case ROW_BEGIN:
        if (h->have_run && !h->run.over && !h->run.won) show(h, HUB_REPLACE);
        else h->request = HUB_BEGIN;
        break;
    case ROW_REPLACE: h->request = HUB_BEGIN; break;
    case ROW_CONTINUE: hub_say(h, NULL, false); show(h, HUB_MAP); break;
    case ROW_NEW:
        hub_say(h, NULL, false);
        if (!h->draft.seed[0]) h->request = HUB_SEED;
        show(h, HUB_NEW);
        break;
    case ROW_EXTRAS:
        hub_say(h, NULL, false);
        h->back = h->screen;
        show(h, HUB_EXTRAS);
        break;
    case ROW_STORY: hub_say(h, NULL, false); show(h, HUB_TALE); break;
    case ROW_RESUME:
    case ROW_FRESH:
        h->resume = h->rows[h->selected].item == ROW_RESUME;
        h->request = HUB_STORY;
        break;
    case ROW_ROSTER:
        hub_say(h, NULL, false);
        h->from = h->selected;
        h->list = h->screen;
        show(h, HUB_ROSTER);
        choose(h, h->draft.value[CHOICE_FIGHTER]);
        h->request = HUB_LOOK;
        break;
    case ROW_MEMBER: pick(h); break;
    case ROW_IMAGE: h->request = HUB_IMAGE; break;
    case ROW_PACKAGE: h->request = HUB_PACKAGE; break;
    case ROW_EXAMPLE: h->request = HUB_EXAMPLE; break;
    case ROW_FOLDER: h->request = HUB_FOLDER; break;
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
    case HUB_MAP: return row < 0 ? hub_card(row + WORLD_STAGES) : (HubBox){190 + 310 * y, 586, 280, 48};
    case HUB_NEW:
    case HUB_EXTRAS: return (HubBox){290, 126 + 46 * (y - (float)h->top), 700, 42};
    case HUB_ROSTER: return (HubBox){90, 126 + 46 * (y - (float)h->top), 500, 42};
    case HUB_REPLACE: return (HubBox){440, 340 + 56 * y, 400, 48};
    default: return (HubBox){400, 270 + 56 * y, 480, 48};
    }
}

void hub_point(Hub *h, float x, float y, bool click)
{
    for (int i = first(h); i < h->count; ++i) {
        if (scrolls(h) && (i < h->top || i >= h->top + HUB_VISIBLE)) continue;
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
    if (!scrolls(h)) return;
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
    return item == ROW_CHOICE || item == ROW_FRESH || item == ROW_SEED;
}

const RosterMember *hub_member(const Hub *h, int row)
{
    return row >= 0 && h->rows[row].item == ROW_MEMBER && h->rows[row].choice >= 0 ? &h->draft.roster->member[h->rows[row].choice] : NULL;
}

bool hub_row_open(const Hub *h, int row)
{
    const RosterMember *m = hub_member(h, row);
    if (m) return !*m->file.error;
    return h->rows[row].item != ROW_CHOICE || choice_open(&h->draft, (Choice)h->rows[row].choice);
}

void hub_row_text(const Hub *h, int row, char *label, size_t label_size, char *value, size_t value_size)
{
    static const char *const labels[] = {
        [ROW_SEED] = "Seed", [ROW_BEGIN] = "Start this run", [ROW_CONTINUE] = "Continue", [ROW_NEW] = "New run",
        [ROW_EXTRAS] = "Fighter and extras", [ROW_STORY] = "Play the story", [ROW_ROSTER] = "Characters",
        [ROW_LIST] = "Write a spoiler list", [ROW_BACK] = "Back", [ROW_REPLACE] = "Start the new run",
        [ROW_RESUME] = "Continue", [ROW_FRESH] = "New game", [ROW_MEMBER] = "Sub-Zero", [ROW_IMAGE] = "Import from ROM",
        [ROW_PACKAGE] = "Import from package",
        [ROW_EXAMPLE] = "Add an example",
        [ROW_FOLDER] = "Open their folder"};
    const RosterMember *m = hub_member(h, row);
    const HubRow *r = &h->rows[row];
    const char *text = r->item == ROW_CHOICE ? choice_info[r->choice].label : labels[r->item];
    if (h->screen == HUB_SOUL && r->item == ROW_ROSTER) text = "Manage characters";
    if (h->screen == HUB_REPLACE && r->item == ROW_BACK) text = "Keep my run";
    if (m) text = m->file.name;
    snprintf(label, label_size, "%s", text);
    *value = 0;
    if (r->item == ROW_RESUME) snprintf(value, value_size, "%s", h->saved);
    if (r->item == ROW_CHOICE || r->item == ROW_FRESH) choice_text(&h->draft, (Choice)r->choice, value, value_size);
    if (r->item == ROW_SEED) snprintf(value, value_size, "%s%s", h->draft.seed, h->typing ? "_" : "");
    if (r->item == ROW_ROSTER && h->screen == HUB_SOUL)
        snprintf(value, value_size, "%u installed", h->draft.roster ? h->draft.roster->count : 0);
    else if (r->item == ROW_ROSTER) snprintf(value, value_size, "Choose");
    if (r->item == ROW_MEMBER) snprintf(value, value_size, "%s", m && *m->file.error ? "Damaged" : r->choice + 1 == h->draft.value[CHOICE_FIGHTER] && !*h->draft.absent ? "In play" : "Choose");
    if (r->item == ROW_IMAGE) snprintf(value, value_size, "Trilogy");
    if (r->item == ROW_PACKAGE) snprintf(value, value_size, ".soul");
    if (r->item == ROW_CONTINUE) snprintf(value, value_size, "%s", h->run.won ? "Finished" : h->run.over ? "Over" : h->rules.seed);
}

const char *hub_note(const Hub *h)
{
    if (h->selected < 0) return "";
    switch (h->rows[h->selected].item) {
    case ROW_CHOICE: return choice_info[h->rows[h->selected].choice].note;
    case ROW_FRESH: return "Has its own save, beside the one of the main menu";
    case ROW_SEED: return h->typing ? "Type any text. The same text gives the same run" : "Left and right: another one. Enter: type your own";
    case ROW_NEW: return "Choose a seed and the rules";
    case ROW_STORY: return "The original game with your fighter, controls and display";
    case ROW_EXTRAS: return "Who you play, how it controls and what it shows";
    case ROW_ROSTER: return h->screen == HUB_SOUL ? "Who is installed and what they can do, an example to change, and their folder"
                                                  : "Who is installed and what they can do. More of them: main menu, Extras, S.O.U.L.";
    case ROW_IMAGE: return "Mortal Kombat Trilogy for Nintendo 64, USA Rev. 2. Needed once, then its fighters are your own files";
    case ROW_PACKAGE: return "A character that somebody made. It can also be dropped on this window";
    case ROW_EXAMPLE: return "A drawn figure with two moves, to change into a character of your own";
    case ROW_FOLDER: return "Put packages there or change them. Come back to this screen to see them";
    case ROW_LIST: return "Where everything is, as a text file. For when you are stuck";
    default: return "";
    }
}
