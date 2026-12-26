#include "frontend.h"
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

/* Splash clock, in seconds. The game loads once the logo stands still. */
#define SPLASH_IN 0.9
#define SPLASH_HOLD 2.4
#define SPLASH_OUT 3.2
#define SPLASH_END 3.45
/* Seconds to press the key or button to assign. */
#define WAIT 6

static const char *const page_names[PAGE_COUNT] = {"Video", "Audio", "Controls", "Gameplay"};

static void add(Front *f, Item item, const char *label)
{
    f->rows[f->count++] = (Row){.item = item, .label = label};
}

static void add_setting(Front *f, Item item, const char *label, Setting which)
{
    Row *row = &f->rows[f->count];
    add(f, item, label);
    row->setting = which;
    row->steps = true;
    setting_text(f->prefs, which, row->value, sizeof row->value);
}

static void add_number(Front *f, Item item, const char *label, int number)
{
    add(f, item, label);
    f->rows[f->count - 1].number = number;
}

static void add_page(Front *f, Page page)
{
    if (page == PAGE_CONTROLS) {
        add_number(f, ITEM_BINDS, "P1 keys and buttons", 0);
        add_number(f, ITEM_BINDS, "P2 keys and buttons", 1);
    }
    for (int i = 0; i < SETTING_COUNT; ++i) {
        if (setting_page((Setting)i) != page) continue;
        add_setting(f, ITEM_SETTING, setting_label((Setting)i), (Setting)i);
    }
    if (page == PAGE_CONTROLS) add(f, ITEM_DEFAULTS, "Restore defaults");
}

bool front_editor(const Front *f)
{
    return f->screen >= SCREEN_YAML && f->screen <= SCREEN_YAML_COMMON;
}

static void fields(Front *f, int first, int end)
{
    for (int i = first; i < end; ++i) {
        const PlayerOption *o = sheet_option(i);
        add_number(f, ITEM_FIELD, o->title, i);
        f->rows[f->count - 1].steps = o->low != o->high;
    }
}

static void say(Front *f, const char *text, bool good);

enum { HUMAN, OPPONENT, BEHAVIOR, ENEMY_HP, HUMAN_HP, ENERGY_MODE, SPEED, LOOT, SECOND_ENERGY };

static void practice_defaults(Front *f)
{
    f->practice = (PracticeMenu){.active = true, .lesson = lesson_defaults(), .enemy = 1};
}

static const char *fighter_name(const Front *f, unsigned row)
{
    if (row < native_count) return natives[row].name;
    const Roster *r = f->hub->tale.roster;
    return r && row - native_count < r->ready ? r->member[row - native_count].file.name : "Unavailable";
}

static void command_row(Front *f, const char *label, const char *keys)
{
    add(f, ITEM_BACK, label);
    SDL_strlcpy(f->rows[f->count - 1].value, keys, sizeof f->rows[0].value);
}

static void command_rows(Front *f)
{
    static const char *const keys[NATIVE_COMMANDS] = {
        "Run + HP", "Run + LP", "Run + HK", "Run + LK", "Forward + Run + HP", "Forward + Run + LP"
    };
    const unsigned pick = f->practice.second_moves ? f->practice.enemy : f->practice.hero;
    if (pick >= native_count) {
        const Roster *r = f->hub->tale.roster;
        if (r && pick - native_count < r->ready) {
            const RosterMember *member = r->member + (pick - native_count);
            for (unsigned i = 0; i < member->guides && i < 10; i++)
                command_row(f, member->guide[i].title, member->guide[i].command);
        }
        add(f, ITEM_BACK, "Back");
        return;
    }
    const unsigned kind = f->practice.second_moves ? f->practice.lesson.enemy : f->practice.lesson.hero;
    for (unsigned i = 0; i < native_count_moves(kind, false); ++i)
        command_row(f, native_move(kind, i)->name, keys[i]);
    if (!native_count_moves(kind, false)) {
        command_row(f, "Turn", "Turn button");
        command_row(f, "Uppercut", "Down + HP");
        command_row(f, "Sweep", "Back + LK");
        if (kind == SUB_ZERO) command_row(f, "Ice blast", "Down, forward, LP");
    }
    switch (kind) {
    case 9:
        command_row(f, "Close combo", "HK, HK");
        command_row(f, "Close combo", "HP, HP, LP, LK, HK");
        break;
    case 0x11:
        command_row(f, "Close combo", "HK, HP, HP, HP");
        break;
    case 0x1b:
        command_row(f, "Close combo", "HP, HP, Back + HP");
        command_row(f, "Close combo", "HK, HP");
        break;
    case 0x1c:
        command_row(f, "Close combo", "HP, Down + HP, HP, HP");
        command_row(f, "Close combo", "HK, HP, HP");
        break;
    }
    add(f, ITEM_BACK, "Back");
}

static void device_rows(Front *f)
{
    for (int i = 0; i < 2; i++) {
        add_number(f, ITEM_DEVICE, i ? "P2 device" : "P1 device", i);
        Row *row = &f->rows[f->count - 1];
        row->steps = true;
        SDL_strlcpy(row->value, *f->device[i] ? f->device[i] : "Choose device", sizeof row->value);
    }
}

static void versus_rows(Front *f)
{
    static const char *const labels[V_COUNT] = {
        "Arena", "Format", "Rounds to win", "Stocks", "Time limit", "Health", "Damage",
        "Energy", "Hazards", "Falling", "Items", "Item pool", "Starting items", "Speed", "Hazard impact"
    };
    static const char *const values[V_COUNT][5] = {
        {NULL}, {"Rounds", "Stocks", "Timed"}, {"1","2","3","4","5"}, {"1","2","3","4","5"},
        {"Unlimited","30 s","60 s","90 s","180 s"}, {"83","166","250","332"}, {"75%","100%","125%"},
        {"Infinite","Normal","Recharge"}, {"Off","Slow","Normal","Fast"}, {"Ring out","40 HP"},
        {"Off","Every 12 s","Every 7 s","Every 4 s"}, {"All","Recovery","Power-ups"},
        {"None","Herbs","Armor","Herbs + Fury"}, {"0.5x","1x","2x"}, {"Authentic","Damage only"}
    };
    const Ruleset *rules = &f->prefs->versus;
    add(f, ITEM_SELECT, "Choose fighters");
    device_rows(f);
    for (int n = 0; n < V_COUNT; n++) {
        const int i = n == V_FALL ? V_IMPACT : n > V_FALL ? n - 1 : n;
        if (!rule_visible(rules, (Rule)i)) continue;
        add_number(f, ITEM_RULE, labels[i], i);
        Row *row = &f->rows[f->count - 1];
        const unsigned choice = rules->value[i];
        row->steps = true;
        SDL_strlcpy(row->value, i == V_ARENA ? arenas[choice].name : values[i][choice], sizeof row->value);
    }
    add(f, ITEM_CONTROLS, "Controls");
    add(f, ITEM_STANDARD, "Restore match defaults");
    add(f, ITEM_BACK, "Back");
}

static void versus_pause(Front *f)
{
    if (f->result) add(f, ITEM_REMATCH, "Rematch");
    else add(f, ITEM_RESUME, "Resume");
    add(f, ITEM_SAVE_REPLAY, "Save Replay");
    add(f, ITEM_CHANGE, "Choose fighters");
    add(f, ITEM_RULES, "Arena and rules");
    device_rows(f);
    if (!f->result) {
        add_number(f, ITEM_NATIVE_MOVES, "P1 moves", 0);
        add_number(f, ITEM_NATIVE_MOVES, "P2 moves", 1);
    }
    add(f, ITEM_CONTROLS, "Controls");
    add(f, ITEM_TITLE, "Main menu");
}

static void practice_rows(Front *f)
{
    const PracticeMenu *p = &f->practice;
    const Lesson t = p->lesson;
    const char *const modes[] = {"Static", "Jump", "Block", "Follow", "Attack", "Player 2"};
    const char *const meters[] = {"Infinite", "Normal", "Recharge"};
    const char *const rates[] = {"0.5x", "1x", "2x"};
    const char *const names[] = {"Character", "Enemy", "Enemy behavior", "Enemy health", "Player health",
                                 "Player energy", "Simulation speed", "Spawn item"};
    const char *const values[] = {fighter_name(f, p->hero), fighter_name(f, p->enemy), modes[t.behavior],
                                  meters[t.enemy_health], meters[t.player_health], meters[t.energy], rates[t.speed],
                                  t.behavior == PLAYER_TWO ? pickup_name[1 + p->item % VS_PICKUPS] : reward_info[p->item].name};
    for (int i = 0; i <= LOOT; i++) {
        add_number(f, i == LOOT ? ITEM_DROP : ITEM_LESSON, names[i], i);
        Row *row = &f->rows[f->count - 1];
        row->steps = true;
        SDL_strlcpy(row->value, values[i], sizeof row->value);
    }
    if (t.behavior == PLAYER_TWO) {
        add_number(f, ITEM_LESSON, "P2 energy", SECOND_ENERGY);
        Row *row = &f->rows[f->count - 1];
        row->steps = true;
        SDL_strlcpy(row->value, meters[t.second_energy], sizeof row->value);
        device_rows(f);
    }
    add(f, ITEM_SAVE_REPLAY, "Save Replay");
    add(f, ITEM_QUICK, "Quick Reset");
    add(f, ITEM_DEFAULT_TRAINING, "Reset Training");
    if (t.behavior == PLAYER_TWO || (p->hero < native_count && native_count_moves(t.hero, false)))
        add_number(f, ITEM_NATIVE_MOVES, t.behavior == PLAYER_TWO ? "P1 move list" : "Move list", 0);
    if (t.behavior == PLAYER_TWO)
        add_number(f, ITEM_NATIVE_MOVES, "P2 move list", 1);
    add(f, ITEM_CONTROLS, "Controls");
    add(f, ITEM_TITLE, "Quit Training");
}

static unsigned cycle(unsigned n, unsigned count, int direction)
{
    return (n + (direction < 0 ? count - 1 : 1)) % count;
}

static void practice_change(Front *f, int field, int direction)
{
    PracticeMenu *p = &f->practice;
    Lesson *t = &p->lesson;
    const Roster *r = f->hub->tale.roster;
    const unsigned count = native_count + (r ? r->ready : 0);
    switch (field) {
    case HUMAN:
        do p->hero = cycle(p->hero, count, direction);
        while (p->hero < native_count && !natives[p->hero].human);
        t->hero = p->hero < native_count ? natives[p->hero].kind : SUB_ZERO;
        break;
    case OPPONENT:
        do p->enemy = cycle(p->enemy, count, direction);
        while (t->behavior == PLAYER_TWO && p->enemy < native_count && !natives[p->enemy].human);
        t->enemy = p->enemy < native_count ? natives[p->enemy].kind : SCORPION;
        break;
    case BEHAVIOR:
        if (t->behavior == PLAYER_TWO) p->item = 0;
        t->behavior = (uint8_t)cycle(t->behavior, BEHAVIORS, direction);
        if (t->behavior == PLAYER_TWO) p->item = 0;
        if (t->behavior == PLAYER_TWO && p->enemy < native_count && !natives[p->enemy].human) {
            p->enemy = 0;
            t->enemy = SUB_ZERO;
        }
        break;
    case SECOND_ENERGY: t->second_energy = (uint8_t)cycle(t->second_energy, METERS, direction); break;
    case ENEMY_HP: t->enemy_health = (uint8_t)cycle(t->enemy_health, METERS, direction); break;
    case HUMAN_HP: t->player_health = (uint8_t)cycle(t->player_health, METERS, direction); break;
    case ENERGY_MODE: t->energy = (uint8_t)cycle(t->energy, METERS, direction); break;
    case SPEED: t->speed = (uint8_t)cycle(t->speed, RATES, direction); break;
    case LOOT:
        if (t->behavior == PLAYER_TWO) p->item = cycle(p->item, VS_PICKUPS, direction);
        else do p->item = cycle(p->item, REWARDS, direction); while (p->item == POWER);
        break;
    }
    say(f, NULL, false);
    front_refresh(f);
}

static Controls *bindings(Front *f)
{
    return f->second_bindings ? &f->prefs->second : &f->prefs->controls;
}

void front_refresh(Front *f)
{
    f->count = 0;
    switch (f->screen) {
    case SCREEN_ROM:
        add(f, ITEM_BROWSE, "Browse");
        if (f->first) add(f, ITEM_EXIT, "Quit");
        else add(f, ITEM_BACK, "Back");
        break;
    case SCREEN_MAIN:
        add(f, ITEM_PLAY, "Play");
        add(f, ITEM_OPTIONS, "Options");
        add(f, ITEM_EXTRAS, "Extras");
        add(f, ITEM_EXIT, "Quit");
        break;
    case SCREEN_PLAY:
        add(f, ITEM_STORY, "Story");
        add(f, ITEM_RANDOMIZER, "Randomizer");
        add(f, ITEM_ARCHIPELAGO, "Archipelago");
        add(f, ITEM_TRAINING, "Training");
        add(f, ITEM_VERSUS, "Versus");
        add(f, ITEM_BACK, "Back");
        break;
    case SCREEN_VERSUS: versus_rows(f); break;
    case SCREEN_SELECT: break;
    case SCREEN_REPLAYS:
        bind_name(&f->prefs->controls, BIND_REPLAY, false, NULL, f->gallery.key, sizeof f->gallery.key);
        bind_name(&f->prefs->controls, BIND_REPLAY, true, f->pad, f->gallery.pad, sizeof f->gallery.pad);
        break;
    case SCREEN_EXTRAS:
        add(f, ITEM_SOUL, "S.O.U.L.");
        add(f, ITEM_YAML, "Archipelago");
        add(f, ITEM_REPLAYS, "Replays");
        add(f, ITEM_BACK, "Back");
        break;
    case SCREEN_YAML:
        fields(f, Y_NAME, Y_GOAL);
        add(f, ITEM_PRESET, "Apply preset");
        f->rows[f->count - 1].steps = true;
        add_number(f, ITEM_GROUP, "Game settings", SCREEN_YAML_GAME);
        add_number(f, ITEM_GROUP, "Traps and DeathLink", SCREEN_YAML_TRAPS);
        add_number(f, ITEM_GROUP, "Shared options", SCREEN_YAML_COMMON);
        add(f, ITEM_READ_PLAYER, "Import YAML");
        add(f, ITEM_EXPORT_PLAYER, "Export YAML");
        add(f, ITEM_PLAYERS_FOLDER, "Open player folder");
        add(f, ITEM_BACK, "Back");
        break;
    case SCREEN_YAML_GAME:
    case SCREEN_YAML_TRAPS:
    case SCREEN_YAML_COMMON:
        if (f->screen == SCREEN_YAML_GAME) fields(f, Y_GOAL, Y_CHANCE);
        if (f->screen == SCREEN_YAML_TRAPS) fields(f, Y_CHANCE, Y_BALANCE);
        if (f->screen == SCREEN_YAML_COMMON) fields(f, Y_BALANCE, Y_COUNT);
        add(f, ITEM_BACK, "Back");
        break;
    case SCREEN_OPTIONS:
        for (int i = 0; i < PAGE_COUNT; ++i) add_number(f, ITEM_PAGE, page_names[i], i);
        if (f->behind != SCREEN_PAUSE) {
            add(f, ITEM_ROM, "Reinstall Mythologies");
            add(f, ITEM_TRILOGY, f->hub->installed ? "Reinstall Trilogy" : "Install Trilogy");
            add(f, ITEM_DIAGNOSTICS, "Export diagnostics");
        }
        add(f, ITEM_BACK, "Back");
        break;
    case SCREEN_BINDS:
        for (int i = 0; i < BIND_COUNT; ++i) {
            add_number(f, ITEM_BIND, bind_label((Bind)i), i);
            Row *row = &f->rows[f->count - 1];
            bind_name(bindings(f), (Bind)i, false, NULL, row->value, sizeof row->value);
            bind_name(bindings(f), (Bind)i, true, f->pad, row->button, sizeof row->button);
        }
        add(f, ITEM_BACK, "Back");
        break;
    case SCREEN_PAUSE:
        if (f->practice.active && f->practice.moves) { command_rows(f); break; }
        if (f->versus) { versus_pause(f); break; }
        add(f, ITEM_RESUME, "Resume");
        if (f->practice.active) { practice_rows(f); break; }
        add(f, ITEM_CONTROLS, "Controls");
        add(f, ITEM_OPTIONS, "Options");
        add(f, ITEM_SAVE_REPLAY, "Save Replay");
        add(f, ITEM_TITLE, f->leave_label ? f->leave_label : "Main menu");
        break;
    case SCREEN_LEAVE:
        add(f, ITEM_BACK, "Keep playing");
        add(f, ITEM_TITLE, f->leave_label ? f->leave_label : "Main menu");
        break;
    default:
        if (f->screen < SCREEN_PAGE || f->screen >= SCREEN_BINDS) break;
        add_page(f, (Page)(f->screen - SCREEN_PAGE));
        add(f, ITEM_BACK, "Back");
        break;
    }
}

int front_rows(const Front *f)
{
    return f->screen == SCREEN_BROWSE ? f->entry_count : f->count;
}

static void open_folder(Front *f, const char *folder, const char *came_from);

static void enter(Front *f, Screen screen)
{
    f->screen = f->next = screen;
    f->leaving = f->picked = false;
    f->shown = f->waiting = f->settled = 0;
    if (screen == SCREEN_SPLASH) {
        f->splash_time = 0;
        f->asked = f->loaded = false;
    }
    if (screen == SCREEN_BROWSE) open_folder(f, NULL, NULL);
    else f->selected = f->last[screen];
    front_refresh(f);
    if (f->selected >= front_rows(f)) f->selected = 0;
}

static void go(Front *f, Screen screen)
{
    f->last[f->screen] = f->selected;
    f->next = screen;
    f->leaving = true;
}

static void say(Front *f, const char *text, bool good)
{
    SDL_strlcpy(f->notice, text ? text : "", sizeof f->notice);
    f->good = good;
}

const char *front_note(const Front *f)
{
    if (f->screen == SCREEN_BROWSE || !f->count) return "";
    switch (f->rows[f->selected].item) {
    case ITEM_VERSUS: return "Two local players. Choose fighters, an arena and your own rules";
    case ITEM_TRAINING: return "Practice moves and combos in Temple. Pause to change fighters and rules";
    case ITEM_STORY: return "The original campaign, with any character you have";
    case ITEM_RANDOMIZER: return "Eight open stages. Keys, powers and items lie somewhere else each time";
    case ITEM_ARCHIPELAGO: return "The Randomizer with others over the net, each in a game of their own";
    case ITEM_REPLAYS: return "Watch and manage your saved gameplay";
    case ITEM_YAML: return "Prepare a player YAML for the host. Connect under Play, Archipelago";
    case ITEM_FIELD: return sheet_option(f->rows[f->selected].number)->help;
    case ITEM_GROUP: return f->rows[f->selected].number == SCREEN_YAML_GAME ? "Choose how to win, open stages and earn powers." :
                            f->rows[f->selected].number == SCREEN_YAML_TRAPS ? "Set trap frequency and decide whether to share deaths." :
                            "Balance progression, choose items and locations, and plan placements.";
    case ITEM_PRESET: return "Choose with left and right. Apply to reset all options while keeping your player name.";
    case ITEM_READ_PLAYER: return "Open or drop a single player file to replace this draft. The original file stays untouched.";
    case ITEM_EXPORT_PLAYER: return "Write a new file in your Archipelago folder. Give that YAML to the host before generation.";
    case ITEM_DIAGNOSTICS: return "Save a local report. No upload.";
    case ITEM_PLAYERS_FOLDER: return "Find exported YAML files in your AbsoluteZero data folder, under Archipelago.";
    case ITEM_SOUL: return "Scriptable Object & Unit Loader: import characters and manage them";
    case ITEM_SETTING: return setting_note(f->prefs, f->rows[f->selected].setting);
    default: return "";
    }
}

void front_open(Front *f, Settings *prefs, Hub *hub, bool have_rom, const char *notice)
{
    *f = (Front){0};
    f->prefs = prefs;
    f->hub = hub;
    f->first = !have_rom;
    f->accept = "A";
    f->back = "B";
    f->behind = SCREEN_MAIN;
    f->picker = SCREEN_ROM;
    enter(f, have_rom ? SCREEN_MAIN : SCREEN_ROM);
    say(f, notice, false);
}

static void forget_entries(Front *f)
{
    for (int i = 0; i < f->entry_count; ++i) {
        SDL_free(f->entries[i].name);
        SDL_free(f->entries[i].path);
    }
    SDL_free(f->entries);
    f->entries = NULL;
    f->entry_count = 0;
}

void front_close(Front *f)
{
    forget_entries(f);
    SDL_free(f->folder);
    SDL_free(f->path);
    sheet_delete(f->player);
    gallery_close(&f->gallery);
    *f = (Front){0};
}

/* ---- Built-in file list ---- */

static bool put_entry(Front *f, const char *name, const char *path, bool folder)
{
    Entry *grown = SDL_realloc(f->entries, sizeof(Entry) * (size_t)(f->entry_count + 1));
    if (!grown) return false;
    f->entries = grown;
    f->entries[f->entry_count++] = (Entry){SDL_strdup(name), path ? SDL_strdup(path) : NULL, folder};
    return true;
}

/* A cartridge's image or a character. */
static bool wanted(const Front *f, const char *name)
{
    const char *dot = strrchr(name, '.');
    if (f->picker == SCREEN_YAML) return dot && (!SDL_strcasecmp(dot, ".yaml") || !SDL_strcasecmp(dot, ".yml"));
    if (f->picker == SCREEN_HUB && f->packages) return dot && !SDL_strcasecmp(dot, SOUL_ENDING);
    return dot && (!SDL_strcasecmp(dot, ".z64") || !SDL_strcasecmp(dot, ".n64") || !SDL_strcasecmp(dot, ".v64"));
}

static SDL_EnumerationResult SDLCALL found(void *data, const char *folder, const char *name)
{
    char *path = NULL;
    SDL_PathInfo info;
    if (*name == '.' || SDL_asprintf(&path, "%s%s", folder, name) < 0) return SDL_ENUM_CONTINUE;
    if (SDL_GetPathInfo(path, &info) && (info.type == SDL_PATHTYPE_DIRECTORY || wanted(data, name)))
        put_entry(data, name, path, info.type == SDL_PATHTYPE_DIRECTORY);
    SDL_free(path);
    return SDL_ENUM_CONTINUE;
}

static int SDLCALL order(const void *a, const void *b)
{
    const Entry *p = a, *q = b;
    /* Images first: they are what the player is looking for. */
    if (p->folder != q->folder) return p->folder ? 1 : -1;
    return SDL_strcasecmp(p->name, q->name);
}

static void list_places(Front *f)
{
    static const struct {
        SDL_Folder which;
        const char *name;
    } known[] = {{SDL_FOLDER_DOWNLOADS, "Downloads"},
                 {SDL_FOLDER_DOCUMENTS, "Documents"},
                 {SDL_FOLDER_DESKTOP, "Desktop"},
                 {SDL_FOLDER_HOME, "Home"}};
    put_entry(f, "Back", NULL, true);
    for (size_t i = 0; i < SDL_arraysize(known); ++i) {
        const char *path = SDL_GetUserFolder(known[i].which);
        if (path && SDL_GetPathInfo(path, NULL)) put_entry(f, known[i].name, path, true);
    }
#ifdef _WIN32
    DWORD drives = GetLogicalDrives();
    for (char letter = 'A'; letter <= 'Z'; ++letter) {
        char path[] = {letter, ':', '\\', 0}, name[] = "Drive ?";
        name[6] = letter;
        if (drives & (1u << (letter - 'A'))) put_entry(f, name, path, true);
    }
#else
    if (SDL_GetPathInfo("/run/media", NULL)) put_entry(f, "Removable drives", "/run/media", true);
    else if (SDL_GetPathInfo("/media", NULL)) put_entry(f, "Removable drives", "/media", true);
    put_entry(f, "Computer", "/", true);
#endif
}

/* Show a folder, or the list of places for NULL. came_from is reselected. */
static void open_folder(Front *f, const char *folder, const char *came_from)
{
    char *path = folder ? SDL_strdup(folder) : NULL, *from = came_from ? SDL_strdup(came_from) : NULL;
    forget_entries(f);
    say(f, NULL, false);
    if (path) {
        if (!SDL_EnumerateDirectory(path, found, f)) say(f, "This folder can't be opened.", false);
        if (f->entry_count) SDL_qsort(f->entries, (size_t)f->entry_count, sizeof(Entry), order);
        put_entry(f, "Up one level", NULL, true);
        /* Keep the way out on top of the list. */
        Entry up = f->entries[f->entry_count - 1];
        memmove(f->entries + 1, f->entries, sizeof(Entry) * (size_t)(f->entry_count - 1));
        f->entries[0] = up;
    } else list_places(f);
    f->selected = f->entry_count > 1 ? 1 : 0;
    for (int i = 0; from && i < f->entry_count; ++i)
        if (f->entries[i].path && !strcmp(f->entries[i].path, from)) f->selected = i;
    f->top = SDL_max(0, f->selected - LIST_VISIBLE + 1);
    SDL_free(f->folder);
    f->folder = path;
    SDL_free(from);
}

static void open_parent(Front *f)
{
    char *up = SDL_strdup(f->folder);
    size_t n = up ? strlen(up) : 0;
    while (n && (up[n - 1] == '/' || up[n - 1] == '\\')) up[--n] = 0;
    char *from = n ? SDL_strdup(up) : NULL;
    while (n && up[n - 1] != '/' && up[n - 1] != '\\') up[--n] = 0;
    /* A user folder or a drive has the list of places above it. */
    bool place = !n;
    for (int i = 0; !place && i < SDL_FOLDER_COUNT; ++i) {
        const char *known = SDL_GetUserFolder((SDL_Folder)i);
        size_t length = known ? strlen(known) : 0;
        while (length && (known[length - 1] == '/' || known[length - 1] == '\\')) --length;
        place = from && length && length == strlen(from) && !strncmp(known, from, length);
    }
    open_folder(f, place ? NULL : up, from);
    SDL_free(from);
    SDL_free(up);
}

void front_browse(Front *f)
{
    if (f->screen != SCREEN_ROM && f->screen != SCREEN_HUB && f->screen != SCREEN_YAML) return;
    f->picker = f->screen;
    go(f, SCREEN_BROWSE);
}

void front_offer(Front *f, const char *path)
{
    if (f->checking || f->editing || f->screen >= SCREEN_PAUSE) return;
    char *copy = SDL_strdup(path);
    if (!copy) return;
    SDL_free(f->path);
    f->path = copy;
    if (front_editor(f) || (f->screen == SCREEN_BROWSE && f->picker == SCREEN_YAML)) {
        f->request = REQUEST_READ_PLAYER;
        if (f->screen != SCREEN_YAML) go(f, SCREEN_YAML);
        return;
    }
    if (f->screen == SCREEN_HUB || (f->screen == SCREEN_BROWSE && f->picker == SCREEN_HUB)) {
        f->request = REQUEST_IMPORT;
        if (f->screen == SCREEN_BROWSE) go(f, SCREEN_HUB);
        return;
    }
    f->checking = true;
    f->check_frames = 2;
    say(f, NULL, false);
}

static const char *base_name(const char *path)
{
    const char *name = path;
    for (; *path; ++path)
        if (*path == '/' || *path == '\\') name = path + 1;
    return name;
}

void front_checked(Front *f, const char *problem)
{
    f->checking = false;
    if (!problem) {
        if (f->trilogy) {
            f->trilogy = false;
            say(f, "Trilogy installed. Import characters in Extras, S.O.U.L.", true);
            go(f, SCREEN_OPTIONS);
            return;
        }
        bool changed = !f->first;
        f->first = false;
        f->last[SCREEN_MAIN] = 0;
        say(f, changed ? "Mythologies reinstalled." : "Installed. The original ROM can be moved.", true);
        go(f, SCREEN_MAIN);
        return;
    }
    char text[sizeof f->notice];
    SDL_snprintf(text, sizeof text, "%.60s:  %s", base_name(f->path), problem);
    say(f, text, false);
    if (f->screen != SCREEN_ROM && f->screen != SCREEN_BROWSE) go(f, SCREEN_ROM);
}

void front_failed(Front *f, Screen screen, const char *problem)
{
    say(f, problem, false);
    f->trilogy = false;
    f->first = screen == SCREEN_ROM;
    f->last[screen] = 0;
    enter(f, screen);
}

void front_pause(Front *f)
{
    f->practice.moves = false;
    f->last[SCREEN_PAUSE] = f->last[SCREEN_LEAVE] = 0;
    f->behind = SCREEN_PAUSE;
    say(f, NULL, false);
    enter(f, SCREEN_PAUSE);
}

static void setup_match(Front *f)
{
    f->result = 0;
    f->after = ITEM_TITLE;
    f->practice.active = f->versus = true;
    f->practice.lesson.behavior = PLAYER_TWO;
    f->leave_label = "Main menu";
    f->leave_text = "Leave this match?";
    f->behind = SCREEN_MAIN;
    say(f, NULL, false);
    front_story(f);
}

void front_versus(Front *f, Item action)
{
    f->behind = SCREEN_MAIN;
    f->result = 0;
    f->practice.moves = false;
    f->versus = f->practice.active = false;
    f->ready[0] = f->ready[1] = false;
    f->leave_label = f->leave_text = NULL;
    f->last[SCREEN_VERSUS] = f->last[SCREEN_SELECT] = 0;
    say(f, NULL, false);
    if (action == ITEM_REMATCH) setup_match(f);
    else enter(f, action == ITEM_SELECT || action == ITEM_CHANGE ? SCREEN_SELECT : SCREEN_VERSUS);
}

void front_fighter(Front *f, unsigned side, Nav nav)
{
    if (f->screen != SCREEN_SELECT || f->leaving || side > 1) return;
    if (nav == NAV_BACK) {
        if (f->ready[side]) f->ready[side] = false;
        else go(f, SCREEN_VERSUS);
        f->cue = CUE_BACK;
    } else if (nav == NAV_ACCEPT) {
        f->ready[side] = true;
        f->cue = CUE_PICK;
        if (f->ready[0] && f->ready[1]) setup_match(f);
    } else if (!f->ready[side] && nav <= NAV_RIGHT) {
        int n = nav == NAV_UP || nav == NAV_DOWN ? 5 : 1;
        while (n--) practice_change(f, side ? OPPONENT : HUMAN, nav == NAV_UP || nav == NAV_LEFT ? -1 : 1);
        f->cue = CUE_MOVE;
        f->settled = 0;
    }
}

void front_menu(Front *f)
{
    f->behind = SCREEN_MAIN;
    f->last[SCREEN_MAIN] = f->last[SCREEN_PLAY] = f->last[SCREEN_EXTRAS] = f->last[SCREEN_OPTIONS] = 0;
    say(f, NULL, false);
    enter(f, SCREEN_MAIN);
}

void front_hub(Front *f)
{
    f->behind = SCREEN_MAIN;
    say(f, NULL, false);
    enter(f, SCREEN_HUB);
}

void front_outside(Front *f)
{
    f->behind = SCREEN_MAIN;
    say(f, NULL, false);
    f->last[SCREEN_PLAY] = f->door == HUB_HOME ? 1 : f->door == HUB_NET ? 2 : 0; /* the row that leads back in */
    enter(f, f->door == HUB_SOUL ? SCREEN_EXTRAS : SCREEN_PLAY);
}

void front_game(Front *f)
{
    enter(f, SCREEN_GAME);
    f->curtain = 1;
}

void front_story(Front *f)
{
    go(f, SCREEN_SPLASH);
}

/* ---- Input ---- */

static void leave(Front *f)
{
    switch (f->screen) {
    case SCREEN_ROM:
        f->trilogy = false;
        if (f->first) f->request = REQUEST_EXIT;
        else go(f, SCREEN_OPTIONS);
        break;
    case SCREEN_BROWSE:
        if (f->folder) open_parent(f);
        else go(f, f->picker);
        break;
    case SCREEN_YAML: say(f, NULL, false); go(f, SCREEN_EXTRAS); break;
    case SCREEN_YAML_GAME:
    case SCREEN_YAML_TRAPS:
    case SCREEN_YAML_COMMON: say(f, NULL, false); go(f, SCREEN_YAML); break;
    case SCREEN_VERSUS: f->practice = (PracticeMenu){0}; go(f, SCREEN_PLAY); break;
    case SCREEN_SELECT: go(f, SCREEN_VERSUS); break;
    case SCREEN_PLAY:
    case SCREEN_EXTRAS: go(f, SCREEN_MAIN); break;
    case SCREEN_OPTIONS:
        f->last[SCREEN_OPTIONS] = 0;
        f->selected = 0;
        go(f, f->behind);
        break;
    case SCREEN_CONTROLS: go(f, f->reader); break;
    case SCREEN_BINDS: go(f, SCREEN_CONTROLS); break;
    case SCREEN_PAUSE:
        if (f->practice.moves) {
            f->practice.moves = false;
            f->selected = f->last[SCREEN_PAUSE];
            front_refresh(f);
        } else if (!f->result) f->request = REQUEST_RESUME;
        break;
    case SCREEN_LEAVE: go(f, SCREEN_PAUSE); break;
    default:
        if (f->screen > SCREEN_OPTIONS && f->screen < SCREEN_BINDS) go(f, SCREEN_OPTIONS);
        break;
    }
}

void front_assign(Front *f, bool on_pad, int code)
{
    if (f->waiting <= 0) return;
    f->waiting = 0;
    say(f, NULL, false);
    if (on_pad ? code == PAD_NONE : code == SDL_SCANCODE_UNKNOWN) {
        f->cue = CUE_BACK;
        return;
    }
    f->cue = CUE_PICK;
    if (!bind_set(bindings(f), (Bind)f->rows[f->selected].number, on_pad, code)) {
        say(f, on_pad ? "That button opens the menu." : "The program itself uses that key.", false);
        return;
    }
    f->request = REQUEST_CONTROLS;
    front_refresh(f);
}

static void change(Front *f, const Row *row, int direction)
{
    if (front_editor(f)) {
        if (row->item == ITEM_PRESET) f->preset = (f->preset + direction + PLAYER_PRESETS) % PLAYER_PRESETS;
        else sheet_step(f->player, row->number, direction);
        say(f, NULL, false);
        return;
    }
    if (row->item == ITEM_RULE) {
        int key = row->number;
        rule_change(&f->prefs->versus, (Rule)key, direction);
        f->request = REQUEST_RULES;
        say(f, NULL, false);
        front_refresh(f);
        for (int i = 0; i < f->count; i++)
            if (f->rows[i].item == ITEM_RULE && f->rows[i].number == key) f->selected = i;
        return;
    }
    if (row->item == ITEM_DEVICE) {
        f->device_slot = row->number;
        f->device_step = direction;
        f->request = REQUEST_DEVICE;
        return;
    }
    if (row->item == ITEM_LESSON || row->item == ITEM_DROP) {
        practice_change(f, row->number, direction);
        return;
    }
    f->setting = row->setting;
    setting_step(f->prefs, row->setting, direction);
    f->request = REQUEST_SETTING;
    front_refresh(f);
}

static void go_in(Front *f, HubScreen door)
{
    f->door = door;
    say(f, NULL, false);
    go(f, SCREEN_HUB);
}

static void activate(Front *f)
{
    if (f->screen == SCREEN_BROWSE) {
        if (!f->entry_count) return;
        const Entry *e = &f->entries[f->selected];
        if (!e->path) leave(f);
        else if (e->folder) open_folder(f, e->path, NULL);
        else front_offer(f, e->path);
        return;
    }
    if (!f->count) return;
    const Row *row = &f->rows[f->selected];
    switch (row->item) {
    case ITEM_BROWSE:
        /* A system dialog can't be used with a pad. */
        if (f->input == INPUT_PAD) front_browse(f);
        else f->request = REQUEST_DIALOG;
        break;
    case ITEM_EXIT: f->request = REQUEST_EXIT; break;
    case ITEM_PLAY:
        say(f, NULL, false);
        go(f, SCREEN_PLAY);
        break;
    case ITEM_VERSUS:
        practice_defaults(f);
        f->practice.active = false;
        f->practice.lesson.behavior = PLAYER_TWO;
        f->last[SCREEN_VERSUS] = 0;
        go(f, SCREEN_VERSUS);
        break;
    case ITEM_RULE: change(f, row, 1); break;
    case ITEM_SELECT: f->request = REQUEST_SELECT; break;
    case ITEM_STANDARD:
        f->prefs->versus = rules_default();
        f->request = REQUEST_RULES;
        f->selected = 0;
        front_refresh(f);
        say(f, "Match defaults restored.", true);
        break;
    case ITEM_CHANGE:
    case ITEM_RULES:
    case ITEM_REMATCH:
        f->after = row->item;
        f->request = REQUEST_TITLE;
        break;
    case ITEM_TRAINING:
        practice_defaults(f);
        f->leave_label = "Quit Training";
        f->leave_text = "Unsaved attempts will be lost.";
        front_story(f);
        break;
    case ITEM_DEVICE:
    case ITEM_LESSON: change(f, row, 1); break;
    case ITEM_DROP:
        f->practice.drop = true;
        f->request = REQUEST_RESUME;
        break;
    case ITEM_NATIVE_MOVES:
        f->last[SCREEN_PAUSE] = f->selected;
        f->selected = 0;
        f->practice.second_moves = row->number != 0;
        f->practice.moves = true;
        front_refresh(f);
        break;
    case ITEM_DEFAULT_TRAINING:
        practice_defaults(f);
        /* fall through */
    case ITEM_QUICK:
        f->practice.reset = true;
        f->request = REQUEST_RESUME;
        break;
    case ITEM_STORY: go_in(f, HUB_TALE); break;
    case ITEM_RANDOMIZER: go_in(f, HUB_HOME); break;
    case ITEM_ARCHIPELAGO: go_in(f, HUB_NET); break;
    case ITEM_YAML:
        if (!f->player) f->player = sheet_new();
        if (f->player) {
            say(f, NULL, false);
            go(f, SCREEN_YAML);
        } else say(f, "Unable to allocate a new player.", false);
        break;
    case ITEM_GROUP: say(f, NULL, false); go(f, (Screen)row->number); break;
    case ITEM_PRESET:
        sheet_preset(f->player, f->preset);
        say(f, "Preset applied. Check your player name before exporting.", true);
        break;
    case ITEM_FIELD:
        SDL_strlcpy(f->draft, sheet_value(f->player, row->number), sizeof f->draft);
        f->caret = SDL_strlen(f->draft);
        f->editing = f->replace = true;
        say(f, NULL, false);
        break;
    case ITEM_READ_PLAYER:
        if (f->input == INPUT_PAD) front_browse(f);
        else f->request = REQUEST_DIALOG;
        break;
    case ITEM_EXPORT_PLAYER: f->request = REQUEST_EXPORT_PLAYER; break;
    case ITEM_DIAGNOSTICS: f->request = REQUEST_DIAGNOSTICS; break;
    case ITEM_PLAYERS_FOLDER: f->request = REQUEST_PLAYERS_FOLDER; break;
    case ITEM_REPLAYS:
        say(f, NULL, false);
        f->gallery.refresh = true;
        f->gallery.dialog = BROWSE_CLIPS;
        f->gallery.focus = SHELF;
        go(f, SCREEN_REPLAYS);
        break;
    case ITEM_SOUL: go_in(f, HUB_SOUL); break;
    case ITEM_EXTRAS:
        say(f, NULL, false);
        go(f, SCREEN_EXTRAS);
        break;
    case ITEM_OPTIONS:
        say(f, NULL, false);
        go(f, SCREEN_OPTIONS);
        break;
    case ITEM_CONTROLS:
        f->reader = f->screen;
        f->last[SCREEN_CONTROLS] = 0;
        go(f, SCREEN_CONTROLS);
        break;
    case ITEM_PAGE:
        if (row->number == PAGE_CONTROLS) f->reader = f->screen;
        f->last[SCREEN_PAGE + row->number] = 0;
        go(f, (Screen)(SCREEN_PAGE + row->number));
        break;
    case ITEM_BINDS:
        f->second_bindings = row->number != 0;
        f->last[SCREEN_BINDS] = 0;
        say(f, NULL, false);
        go(f, SCREEN_BINDS);
        break;
    case ITEM_BIND:
        say(f, NULL, false);
        f->waiting = WAIT;
        break;
    case ITEM_DEFAULTS: {
        const Settings standard = defaults();
        f->prefs->controls = standard.controls;
        f->prefs->second = standard.second;
        for (int i = 0; i < SETTING_COUNT; ++i)
            if (setting_page((Setting)i) == PAGE_CONTROLS) setting_copy(f->prefs, &standard, (Setting)i);
        f->request = REQUEST_CONTROLS;
        say(f, "The original assignment is back.", true);
        front_refresh(f);
        break;
    }
    case ITEM_SETTING: change(f, row, 0); break;
    case ITEM_TRILOGY:
    case ITEM_ROM:
        f->trilogy = row->item == ITEM_TRILOGY;
        say(f, NULL, false);
        go(f, SCREEN_ROM);
        break;
    case ITEM_BACK: leave(f); break;
    case ITEM_SAVE_REPLAY: f->request = REQUEST_SAVE_REPLAY; break;
    case ITEM_RESUME: f->request = REQUEST_RESUME; break;
    case ITEM_TITLE:
        f->after = ITEM_TITLE;
        if (f->screen == SCREEN_LEAVE || f->result) f->request = REQUEST_TITLE;
        else go(f, SCREEN_LEAVE);
        break;
    }
}

static void pick(Front *f)
{
    bool back = f->screen == SCREEN_BROWSE ? f->entry_count && !f->entries[f->selected].path
                                           : f->count && f->rows[f->selected].item == ITEM_BACK;
    f->cue = back ? CUE_BACK : CUE_PICK;
    activate(f);
    f->picked = f->leaving;
}

static void choose(Front *f, int row)
{
    const int before = f->selected;
    f->selected = SDL_clamp(row, 0, SDL_max(front_rows(f) - 1, 0));
    if (f->selected != before) {
        if (front_editor(f)) say(f, NULL, false);
        f->settled = 0;
        f->cue = CUE_MOVE;
    }
    if (f->screen != SCREEN_BROWSE) return;
    if (f->selected < f->top) f->top = f->selected;
    if (f->selected >= f->top + LIST_VISIBLE) f->top = f->selected - LIST_VISIBLE + 1;
}

void front_nav(Front *f, Nav nav)
{
    if (f->editing) {
        if (nav == NAV_ACCEPT) {
            f->good = sheet_set(f->player, f->rows[f->selected].number, f->draft, f->notice);
            if (f->good) f->editing = false;
            f->cue = f->good ? CUE_PICK : CUE_BACK;
        } else if (nav == NAV_BACK) {
            f->editing = false;
            say(f, NULL, false);
            f->cue = CUE_BACK;
        }
        return;
    }
    if (f->screen == SCREEN_SPLASH) {
        /* Skip, but never past the loading or out of the fade. */
        if (nav >= NAV_ACCEPT && f->loaded && f->splash_time < SPLASH_HOLD) f->splash_time = SPLASH_HOLD;
        return;
    }
    if (f->waiting > 0) {
        if (nav >= NAV_BACK) front_assign(f, false, SDL_SCANCODE_UNKNOWN);
        return;
    }
    if (f->leaving || f->checking || f->screen == SCREEN_GAME) return;
    if (f->screen == SCREEN_REPLAYS) {
        if (!gallery_nav(f, nav)) go(f, SCREEN_EXTRAS);
        return;
    }
    if (f->screen == SCREEN_HUB) {
        /* The first six are the same. */
        if (nav > NAV_BACK) return;
        const int before = f->hub->selected;
        const bool steps = before >= 0 && hub_row_steps(f->hub, before) && !f->hub->typing;
        const bool back = nav == NAV_BACK || (before >= 0 && before < f->hub->count && !f->hub->typing &&
                                               f->hub->rows[before].item == ROW_BACK);
        hub_nav(f->hub, (HubNav)nav);
        if (nav >= NAV_ACCEPT) f->cue = back ? CUE_BACK : CUE_PICK;
        else if (f->hub->selected != before || (nav >= NAV_LEFT && steps)) f->cue = CUE_MOVE;
        return;
    }
    int count = front_rows(f);
    const Row *row = f->screen != SCREEN_BROWSE && f->count ? &f->rows[f->selected] : NULL;
    switch (nav) {
    case NAV_UP:
    case NAV_DOWN: {
        int to = f->selected + (nav == NAV_UP ? -1 : 1);
        if (f->screen != SCREEN_BROWSE && count) to = (to + count) % count;
        choose(f, to);
        break;
    }
    case NAV_LEFT:
    case NAV_RIGHT:
        if (row && row->steps) {
            change(f, row, nav == NAV_LEFT ? -1 : 1);
            f->cue = CUE_MOVE;
        } else if (f->screen == SCREEN_BROWSE) choose(f, f->selected + (nav == NAV_LEFT ? -LIST_VISIBLE : LIST_VISIBLE));
        break;
    case NAV_ACCEPT: pick(f); break;
    case NAV_BACK:
        if (f->screen != SCREEN_MAIN) f->cue = CUE_BACK;
        leave(f);
        break;
    case NAV_MENU:
        if (f->behind == SCREEN_PAUSE && !f->result) {
            f->cue = CUE_BACK;
            f->request = REQUEST_RESUME;
        }
        break;
    }
}

Box front_box(const Front *f, int row)
{
    const float y = (float)row;
    switch (f->screen) {
    case SCREEN_ROM: return (Box){500, 412 + 56 * y + (y > 0 ? 104 : 0), 280, 50};
    case SCREEN_BROWSE: return (Box){236, 168 + 44 * (y - (float)f->top), 792, 42};
    case SCREEN_YAML:
    case SCREEN_YAML_GAME:
    case SCREEN_YAML_TRAPS:
    case SCREEN_YAML_COMMON: {
        const float pitch = SDL_min(49.f, 492.f / (float)f->count);
        return (Box){78, 106 + pitch * y, 674, pitch - 3};
    }
    case SCREEN_VERSUS: {
        float pitch = 505.f / (float)f->count;
        return (Box){76, 100 + pitch * y, 652, pitch - 1};
    }
    case SCREEN_OPTIONS: return (Box){80, 190 + 52 * y, 470, 48};
    case SCREEN_BINDS: return (Box){184, 109 + 30.f * y, 912, 30};
    case SCREEN_PAUSE:
        if (f->practice.moves) return (Box){206, 117 + 43 * y, 868, 41};
        if (f->versus) return (Box){310, 144 + 44 * y, 660, 41};
        if (f->practice.active && f->count > 15) {
            float pitch = 514.f / (float)f->count;
            return (Box){310, 96 + pitch * y, 660, pitch - 1};
        }
        if (f->practice.active && f->count > 14) return (Box){310, 96 + 34 * y, 660, 33};
        if (f->practice.active) return (Box){310, 96 + 37 * y, 660, 35};
        /* fall through */
    case SCREEN_LEAVE: return (Box){424, 308 + 58 * y, 432, 50};
    case SCREEN_MAIN:
    case SCREEN_PLAY:
        if (f->screen == SCREEN_PLAY) return (Box){70, 343 + 44 * y, 470, 42};
        /* fall through */
    case SCREEN_EXTRAS: return (Box){70, 362 + 58 * y, 470, 50};
    default: { /* a page of settings, closer together the more it has */
        const float pitch = SDL_min(50.f, 476.f / (float)SDL_max(f->count, 1));
        return (Box){166, 110 + pitch * y, 948, pitch - 3};
    }
    }
}

void front_point(Front *f, float x, float y, bool click)
{
    if (f->editing) {
        if (click) front_nav(f, NAV_ACCEPT);
        return;
    }
    if (f->screen == SCREEN_SPLASH) {
        if (click) front_nav(f, NAV_ACCEPT);
        return;
    }
    if (f->waiting > 0) {
        if (click) front_assign(f, false, SDL_SCANCODE_UNKNOWN);
        return;
    }
    if (f->leaving || f->checking || f->screen == SCREEN_GAME) return;
    if (f->screen == SCREEN_REPLAYS) {
        gallery_point(f, x, y, click);
        return;
    }
    if (f->screen == SCREEN_HUB) {
        const int before = f->hub->selected;
        bool back = false;
        const bool hit = hub_point(f->hub, x, y, click, &back);
        if (hit && click) f->cue = back ? CUE_BACK : CUE_PICK;
        else if (f->hub->selected != before) f->cue = CUE_MOVE;
        return;
    }
    for (int i = 0; i < front_rows(f); ++i) {
        if (f->screen == SCREEN_BROWSE && (i < f->top || i >= f->top + LIST_VISIBLE)) continue;
        Box b = front_box(f, i);
        if (x < b.x || x >= b.x + b.w || y < b.y || y >= b.y + b.h) continue;
        choose(f, i);
        if (!click) return;
        const Row *row = &f->rows[i];
        /* The value takes the right part of its row, with an arrow at each end. */
        if (f->screen != SCREEN_BROWSE && row->steps && x > b.x + b.w * .5f) {
            change(f, row, x < b.x + b.w * .75f ? -1 : 1);
            f->cue = CUE_MOVE;
        } else pick(f);
        return;
    }
}

void front_wheel(Front *f, int rows)
{
    if (f->screen == SCREEN_REPLAYS && f->gallery.dialog == BROWSE_CLIPS && rows)
        front_nav(f, rows > 0 ? NAV_LEFT : NAV_RIGHT);
    if (front_editor(f) && !f->editing && !f->leaving) choose(f, f->selected - rows);
    if (f->screen == SCREEN_HUB && !f->leaving) hub_wheel(f->hub, rows);
    if (f->screen != SCREEN_BROWSE || f->leaving || f->checking) return;
    f->top = SDL_clamp(f->top - rows, 0, SDL_max(0, f->entry_count - LIST_VISIBLE));
    f->selected = SDL_clamp(f->selected, f->top, SDL_min(f->top + LIST_VISIBLE, f->entry_count) - 1);
}

Request front_take(Front *f)
{
    Request r = f->request;
    f->request = REQUEST_NONE;
    return r;
}

Cue front_cue(Front *f)
{
    const Cue c = f->cue;
    f->cue = CUE_NONE;
    return c;
}

/* ---- Time ---- */

static float toward(float from, float to, float amount)
{
    return from < to ? SDL_min(from + amount, to) : SDL_max(from - amount, to);
}

static float smooth(double x)
{
    float t = (float)SDL_clamp(x, 0.0, 1.0);
    return t * t * (3 - 2 * t);
}

void front_tick(Front *f, float seconds)
{
    /* Loading must not eat the splash. */
    float dt = SDL_clamp(seconds, 0.0f, 0.05f);
    f->time += dt;
    if (f->screen == SCREEN_REPLAYS) f->gallery.slide = toward(f->gallery.slide, 0, dt * 6);
    if (f->screen == SCREEN_HUB) hub_tick(f->hub, dt);
    if (f->waiting > 0 && (f->waiting -= dt) <= 0) f->waiting = 0;
    f->settled += dt;
    /* Cuts rather than fades: a choice blinks for a moment, a step back
     * takes none, and the next screen comes up from the dark at once. */
    if (f->leaving) {
        f->shown = toward(f->shown, 0, dt / (f->picked ? .13f : .04f));
        bool dark = f->next != SCREEN_SPLASH || f->backdrop <= 0;
        if (f->shown <= 0 && dark) enter(f, f->next);
    } else f->shown = toward(f->shown, 1, dt / .1f);

    Screen to = f->leaving ? f->next : f->screen;
    bool branded = to == SCREEN_MAIN || to == SCREEN_PLAY || to == SCREEN_EXTRAS;
    f->brand = toward(f->brand, branded, dt / .1f);
    f->backdrop = toward(f->backdrop, to < SCREEN_PAUSE && f->behind != SCREEN_PAUSE, dt / .2f);
    f->curtain = f->screen == SCREEN_SPLASH ? 1 : toward(f->curtain, 0, dt / .6f);

    if (f->checking && f->check_frames && !--f->check_frames) f->request = REQUEST_CHECK;
    if (f->screen != SCREEN_SPLASH) return;
    if (!f->asked && f->splash_time >= SPLASH_IN) {
        f->asked = true;
        f->splash = 1;
        f->request = REQUEST_LOAD;
        return;
    }
    if (!f->asked || f->loaded) f->splash_time += dt;
    f->splash = f->splash_time < SPLASH_HOLD ? smooth(f->splash_time / SPLASH_IN)
                                             : 1 - smooth((f->splash_time - SPLASH_HOLD) / (SPLASH_OUT - SPLASH_HOLD));
    if (f->splash_time >= SPLASH_END) {
        enter(f, SCREEN_GAME);
        f->request = REQUEST_START;
    }
}
