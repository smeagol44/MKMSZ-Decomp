#include "shell.h"
#include "cartridge.h"
#include "rom.h"
#include "resources.h"
#include "save_file.h"
#include "starter.h"
#include <byward/diagnostics.h>
#include <byward/files.h>
#include <string.h>

enum { FIRST_REPEAT = 380, NEXT_REPEAT = 90 };
static Uint32 chosen; /* event: the file dialog closed */

/* May run on another thread. Hand the answer to the event queue. */
static void SDLCALL dialog_done(void *data, const char *const *files, int filter)
{
    (void)data;
    (void)filter;
    SDL_Event e = {0};
    e.type = chosen;
    e.user.code = files ? 0 : -1;
    e.user.data1 = files && *files ? SDL_strdup(*files) : NULL;
    if (!files) SDL_Log("File dialog: %s", SDL_GetError());
    SDL_PushEvent(&e);
}

static void open_dialog(Shell *s, bool packages)
{
    s->front.packages = packages;
    /* A system dialog can't be used with a pad. */
    if ((s->front.screen == SCREEN_HUB || front_editor(&s->front)) && s->front.input == INPUT_PAD) {
        front_browse(&s->front);
        return;
    }
    static const SDL_DialogFileFilter filters[] = {{"Nintendo 64 image", "z64;Z64;n64;v64"}, {"All files", "*"}};
    static const SDL_DialogFileFilter yaml[] = {{"Player YAML", "yaml;yml;YAML;YML"}, {"All files", "*"}};
    static const SDL_DialogFileFilter characters[] = {{"Character", "soul"}, {"All files", "*"}};
    if (s->dialog) return;
    s->dialog = true;
    SDL_ShowOpenFileDialog(dialog_done, NULL, s->window, front_editor(&s->front) ? yaml : packages ? characters : filters, SDL_arraysize(filters), NULL, false);
}

static void save(Shell *s)
{
    if (!profile_save(&s->profile)) {
        SDL_Log("Settings: %s", SDL_GetError());
        diagnostics_event("settings write failed");
    }
}

void shell_keep(Shell *s, const Settings *before)
{
    bool changed = false;
    for (int i = 0; i < SETTING_COUNT; ++i) {
        if (setting_equal(before, s->live, (Setting)i)) continue;
        setting_copy(&s->profile.prefs, s->live, (Setting)i);
        changed = true;
    }
    if (changed) save(s);
}

static MixerLevels levels(const Shell *s)
{
    const Settings *p = s->live;
    const bool silent = s->away && p->background_sound;
    return (MixerLevels){silent ? 0 : p->volume, p->music, p->effects, p->mono != 0};
}

static void set_levels(const Shell *s, Play *game)
{
    if (game) play_levels(game, levels(s));
}

static void set_controls(Shell *s)
{
    control_map(&s->keys, &s->live->controls, s->live->stick);
    control_map(&s->other, &s->live->second, s->live->stick);
    s->local[0].device.map = &s->keys.map;
    s->local[1].device.map = &s->other.map;
}

static void devices_label(Shell *s)
{
    for (int i = 0; i < 2; i++) {
        const LocalPlayer *p = s->local + i;
        char *label = s->front.device[i];
        const char *name = p->device.pad ? SDL_GetGamepadName(p->device.pad) : NULL;
        if (local_id(p)) SDL_snprintf(label, sizeof s->front.device[i], "#%u  %.20s", local_id(p), name ? name : "Gamepad");
        else SDL_strlcpy(label, p->keyboard ? "Keyboard" : "Choose device", sizeof s->front.device[i]);
    }
}

/* The initial suggestions live only for this launch. Never move a surviving
 * device to another seat when SDL reports a removal or a new arrival. */
static void devices_start(Shell *s)
{
    int count = 0;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    local_assign(s->local, 2, 0, ids && count ? ids[0] : 0, false, NULL);
    if (ids && count) local_assign(s->local, 2, 1, count > 1 ? ids[1] : 0, false, NULL);
    SDL_free(ids);
    devices_label(s);
}

static void choose_device(Shell *s)
{
    Front *f = &s->front;
    const int slot = f->device_slot;
    const LocalPlayer *p = s->local + slot;
    int count = 0, pos = p->keyboard ? 0 : -1;
    SDL_JoystickID *ids = SDL_GetGamepads(&count);
    if (!ids) count = 0;
    for (int i = 0; i < count; i++) if (ids[i] == local_id(p)) pos = i + 1;
    for (int n = 0; n <= count; n++) {
        pos = pos < 0 ? (count ? 1 : 0) : (pos + (f->device_step < 0 ? count : 1)) % (count + 1);
        if (local_assign(s->local, 2, (unsigned)slot, pos ? ids[pos - 1] : 0, true, NULL)) break;
    }
    SDL_free(ids);
    s->held = -1;
    *f->notice = 0;
    devices_label(s);
    front_refresh(f);
}

static bool devices_ready(Shell *s)
{
    Front *f = &s->front;
    f->good = false;
    for (int i = 0; i < 2; i++) {
        LocalPlayer *p = s->local + i;
        if (!p->keyboard && (!p->device.pad || !SDL_GamepadConnected(p->device.pad))) {
            SDL_snprintf(f->notice, sizeof f->notice, "Choose a device for P%d before playing.", i + 1);
            return false;
        }
    }
    if (s->local[0].keyboard && s->local[1].keyboard) {
        for (int i = 0; i < BIND_COUNT; i++) for (int j = 0; j < BIND_COUNT; j++) {
            const SDL_Scancode key = s->live->controls.key[i];
            if (key && key == s->live->second.key[j]) {
                SDL_snprintf(f->notice, sizeof f->notice, "Both players use %s. Change one binding in Controls.", SDL_GetScancodeName(key));
                return false;
            }
        }
    }
    return true;
}

static Devices *menu_pad(Shell *s, const SDL_Event *e)
{
    SDL_JoystickID id = e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION ? e->gaxis.which :
        e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e->type == SDL_EVENT_GAMEPAD_BUTTON_UP ? e->gbutton.which : 0;
    if (id) for (int i = 0; i < 2; i++)
        if (id == local_id(&s->local[i])) return &s->local[i].device;
    return &s->devices;
}

void shell_focus(Shell *s, Play *game, const SDL_Event *e)
{
    if (e->type != SDL_EVENT_WINDOW_FOCUS_LOST && e->type != SDL_EVENT_WINDOW_FOCUS_GAINED) return;
    s->away = e->type == SDL_EVENT_WINDOW_FOCUS_LOST;
    set_levels(s, game);
}

static void apply_setting(Shell *s, Play *game)
{
    Setting which = s->front.setting;
    if (which == SETTING_FULLSCREEN && !SDL_SetWindowFullscreen(s->window, s->live->fullscreen)) {
        SDL_Log("Fullscreen: %s", SDL_GetError());
        s->live->fullscreen = !s->live->fullscreen;
        front_refresh(&s->front);
        return;
    }
    set_levels(s, game);
    set_controls(s);
    renderer_sync(s->renderer, s->live->sync != 0);
    setting_copy(&s->profile.prefs, s->live, which);
    save(s);
}

static const char uncopied[] =
    "Your earlier saves couldn't be copied, so Story is on hold. Check free space and permissions.";

/* A profile may be read-only. Keep the verified source usable for that
 * session and make the difference explicit. Never discard a working set
 * for a failed replacement. */
static const char *install_game(Shell *s, const char *source)
{
    char *path = resources_install(s->profile.folder, MYTHOLOGIES, source);
    if (!path && s->rom) return "Installation failed. Check free space and permissions.";
    s->temporary = !path;
    if (!path) path = SDL_strdup(source);
    if (!path) return "No memory for the image path.";
    if (!profile_remember(&s->profile, source)) SDL_Log("The ROM location wasn't saved: %s", SDL_GetError());
    SDL_free(s->rom);
    s->rom = path;
    return NULL;
}

static const char temporary[] = "Couldn't save resources. Keep the ROM available and check free space.";

/* Picture and sound of the menus, with what the image has for them. */
static void dress(Shell *s)
{
    uint8_t *image = resources_load(s->rom, MYTHOLOGIES);
    decor_close(&s->decor);
    chime_close(&s->chime);
    if (!decor_open(&s->decor, image)) SDL_Log("The menus have no pictures: out of memory");
    s->front.decor = &s->decor;
    if (image && !s->muted && !chime_open(&s->chime, image)) {
        SDL_Log("The menus are silent: %s", SDL_GetError());
        diagnostics_event("menu audio unavailable");
    }
    SDL_free(image);
}

void shell_open(Shell *s, SDL_Window *window, Renderer *renderer, Options *o, Profile *profile)
{
    *s = (Shell){0};
    s->window = window;
    s->renderer = renderer;
    s->profile = *profile;
    *profile = (Profile){0};
    s->live = &o->prefs;
    s->muted = o->muted;
    s->held = -1;
    set_controls(s);
    if (!chosen) chosen = SDL_RegisterEvents(1);

    /* Prefer installed resources even if a source has moved or changed.
     * Only a missing or damaged set needs migration or recovery. */
    char notice[160] = "";
    s->rom = resources_find(s->profile.folder, MYTHOLOGIES);
    if (!s->rom) {
        const char *problem = s->profile.rom ? rom_problem(s->profile.rom) : NULL;
        if (problem) SDL_snprintf(notice, sizeof notice, "Your last ROM is unavailable.  %s", problem);
        char *nearby = !s->profile.rom || problem ? rom_nearby() : NULL;
        const char *source = nearby ? nearby : problem ? NULL : s->profile.rom;
        if (source && !install_game(s, source)) SDL_strlcpy(notice, s->temporary ? temporary : "", sizeof notice);
        SDL_free(nearby);
    }
    if (s->rom && s->profile.pending) SDL_strlcpy(notice, uncopied, sizeof notice);
    desk_open(&s->desk, s->profile.folder);
    /* The story's rows show the difficulty that the settings keep. */
    s->desk.hub.tale.value[CHOICE_DIFFICULTY] = (int)s->live->difficulty;
    front_open(&s->front, s->live, &s->desk.hub, s->rom != NULL, notice);
    if (s->profile.folder) s->front.gallery.folder = join_path(s->profile.folder, "replays/");
    dress(s);
    devices_start(s);
    open_pad(&s->devices);
    if (s->devices.pad) s->front.input = INPUT_PAD;
}

void shell_close(Shell *s)
{
    for (int i = 0; i < 2; i++) local_leave(s->local + i, NULL);
    close_pad(&s->devices);
    SDL_free(s->native);
    front_close(&s->front);
    desk_close(&s->desk);
    decor_close(&s->decor);
    chime_close(&s->chime);
    SDL_free(s->rom);
    profile_close(&s->profile);
}

static void enter_hub(Shell *s, HubScreen door)
{
    s->front.door = door;
    desk_enter(&s->desk, door);
    front_hub(&s->front);
}

void shell_randomizer(Shell *s)
{
    if (s->rom) enter_hub(s, HUB_HOME);
}

/* ---- Input ---- */

static const char *button_name(SDL_Gamepad *pad, SDL_GamepadButton button, const char *otherwise)
{
    switch (SDL_GetGamepadButtonLabel(pad, button)) {
    case SDL_GAMEPAD_BUTTON_LABEL_A: return "A";
    case SDL_GAMEPAD_BUTTON_LABEL_B: return "B";
    case SDL_GAMEPAD_BUTTON_LABEL_CROSS: return "Cross";
    case SDL_GAMEPAD_BUTTON_LABEL_CIRCLE: return "Circle";
    default: return otherwise;
    }
}

static void use_pad(Shell *s)
{
    s->front.input = INPUT_PAD;
    s->front.accept = button_name(s->devices.pad, SDL_GAMEPAD_BUTTON_SOUTH, "A");
    s->front.back = button_name(s->devices.pad, SDL_GAMEPAD_BUTTON_EAST, "B");
    SDL_HideCursor();
}

static void hold(Shell *s, int nav, bool down)
{
    if (!down) {
        if (s->held == nav) s->held = -1;
        return;
    }
    use_pad(s);
    s->held = nav;
    s->repeat = SDL_GetTicks() + FIRST_REPEAT;
    front_nav(&s->front, (Nav)nav);
}

static void pad_event(Shell *s, const SDL_Event *e)
{
    Devices *d = menu_pad(s, e);
    SDL_JoystickID id = d->pad ? SDL_GetGamepadID(d->pad) : 0;
    if (e->type == SDL_EVENT_GAMEPAD_ADDED) {
        open_pad(d);
    } else if (e->type == SDL_EVENT_GAMEPAD_REMOVED && id == e->gdevice.which) {
        close_pad(d);
        open_pad(d);
        s->held = -1;
        if (!d->pad) s->front.input = INPUT_KEYBOARD;
    } else if (e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION && id == e->gaxis.which) {
        int i = e->gaxis.axis, old;
        if (i != SDL_GAMEPAD_AXIS_LEFTX && i != SDL_GAMEPAD_AXIS_LEFTY) return;
        old = d->axes[i];
        int now = e->gaxis.value > 18000 ? 1 : e->gaxis.value < -18000 ? -1 : SDL_abs(e->gaxis.value) > 11000 ? old : 0;
        if (now == old) return;
        d->axes[i] = now;
        int low = i == SDL_GAMEPAD_AXIS_LEFTX ? NAV_LEFT : NAV_UP, high = low + 1;
        if (old) hold(s, old < 0 ? low : high, false);
        if (now) hold(s, now < 0 ? low : high, true);
    } else if ((e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || e->type == SDL_EVENT_GAMEPAD_BUTTON_UP) &&
               id == e->gbutton.which) {
        bool down = e->gbutton.down;
        switch (e->gbutton.button) {
        case SDL_GAMEPAD_BUTTON_DPAD_UP: hold(s, NAV_UP, down); return;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN: hold(s, NAV_DOWN, down); return;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT: hold(s, NAV_LEFT, down); return;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: hold(s, NAV_RIGHT, down); return;
        default: break;
        }
        if (!down) return;
        use_pad(s);
        bool paused = s->front.behind == SCREEN_PAUSE;
        if (e->gbutton.button == SDL_GAMEPAD_BUTTON_SOUTH) front_nav(&s->front, NAV_ACCEPT);
        if (e->gbutton.button == SDL_GAMEPAD_BUTTON_EAST) front_nav(&s->front, NAV_BACK);
        if (e->gbutton.button == SDL_GAMEPAD_BUTTON_START) front_nav(&s->front, paused ? NAV_MENU : NAV_ACCEPT);
    }
}

static bool typed(Shell *s, const SDL_KeyboardEvent *key)
{
    Hub *h = &s->desk.hub;
    if (s->front.screen != SCREEN_HUB || !h->typing) return false;
    if (key->scancode == SDL_SCANCODE_BACKSPACE) hub_type(h, 8);
    else if (key->key == SDLK_V && key->mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI) && !key->repeat) {
        char *text = SDL_GetClipboardText();
        if (text) hub_paste(h, text);
        SDL_free(text);
    } else return key->scancode == SDL_SCANCODE_SPACE || !(key->key & SDLK_SCANCODE_MASK || key->key < ' ');
    return true;
}

/* The next key or button is for a row of the assignment. Whatever else
 * happens takes its usual way. */
static bool assign(Shell *s, const SDL_Event *e)
{
    Source kind;
    const int code = pressed_input(menu_pad(s, e), e, &kind);
    if (code == PAD_NONE) return e->type == SDL_EVENT_KEY_DOWN || e->type == SDL_EVENT_GAMEPAD_AXIS_MOTION;
    if (kind == KEYS) {
        s->front.input = INPUT_KEYBOARD;
        front_assign(&s->front, false, code == SDL_SCANCODE_ESCAPE ? SDL_SCANCODE_UNKNOWN : code);
    } else {
        use_pad(s);
        front_assign(&s->front, true, code == SDL_GAMEPAD_BUTTON_START ? PAD_NONE : code);
    }
    return true;
}

static void key_event(Shell *s, const SDL_KeyboardEvent *key)
{
    int nav;
    if (front_edit_key(&s->front, key) || typed(s, key)) return;
    switch (key->scancode) {
    case SDL_SCANCODE_UP: nav = NAV_UP; break;
    case SDL_SCANCODE_DOWN: nav = NAV_DOWN; break;
    case SDL_SCANCODE_LEFT: nav = NAV_LEFT; break;
    case SDL_SCANCODE_RIGHT: nav = NAV_RIGHT; break;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_SPACE: nav = NAV_ACCEPT; break;
    case SDL_SCANCODE_ESCAPE:
    case SDL_SCANCODE_BACKSPACE: nav = NAV_BACK; break;
    case SDL_SCANCODE_F11:
        if (key->repeat) return;
        setting_step(s->live, SETTING_FULLSCREEN, 0);
        s->front.setting = SETTING_FULLSCREEN;
        front_refresh(&s->front);
        apply_setting(s, NULL);
        return;
    default: return;
    }
    if (key->repeat && nav >= NAV_ACCEPT) return;
    if ((key->mod & SDL_KMOD_ALT) && nav == NAV_ACCEPT) return;
    s->front.input = INPUT_KEYBOARD;
    front_nav(&s->front, (Nav)nav);
}

static void point(Shell *s, float x, float y, bool click)
{
    int w, h;
    if (!SDL_GetWindowSize(s->window, &w, &h) || !w || !h) return;
    float scale = SDL_min((float)w / 1280, (float)h / 720);
    s->front.input = INPUT_MOUSE;
    SDL_ShowCursor();
    front_point(&s->front, 640 + (x - (float)w / 2) / scale, 360 + (y - (float)h / 2) / scale, click);
}

/* During selection both seats listen concurrently. Re-use their gameplay
 * mappings and stick hysteresis. No selection event enters a game clock. */
static bool select_event(Shell *s, const SDL_Event *e)
{
    Front *f = &s->front;
    if (e->type == SDL_EVENT_KEY_DOWN && e->key.scancode == SDL_SCANCODE_ESCAPE) {
        front_nav(f, NAV_BACK);
        return true;
    }
    bool key = e->type == SDL_EVENT_KEY_DOWN || e->type == SDL_EVENT_KEY_UP;
    if (!key && e->type != SDL_EVENT_GAMEPAD_BUTTON_DOWN && e->type != SDL_EVENT_GAMEPAD_BUTTON_UP &&
        e->type != SDL_EVENT_GAMEPAD_AXIS_MOTION) return false;
    for (unsigned i = 0; i < 2; i++) {
        LocalPlayer *seat = s->local + i;
        Clock input;
        clock_open(&input, TICK_HZ);
        if (!local_route(seat, e, &input)) continue;
        unsigned press = 0;
        for (unsigned k = 0; k < input.count; k++) if (input.queue[k].down) press |= input.queue[k].action;
        if (seat->keyboard && e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && e->key.scancode == SDL_SCANCODE_RETURN)
            press |= LOW_PUNCH;
        if (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && local_id(seat) == e->gbutton.which &&
            e->gbutton.button == SDL_GAMEPAD_BUTTON_START) press |= LOW_PUNCH;
        if (!press) continue;
        if (key) f->input = INPUT_KEYBOARD;
        else use_pad(s);
        if (press & (LEFTWARD | RIGHTWARD | UPWARD | DOWNWARD | LOW_PUNCH | LOW_KICK))
            front_fighter(f, i, press & LEFTWARD ? NAV_LEFT : press & RIGHTWARD ? NAV_RIGHT :
                          press & UPWARD ? NAV_UP : press & DOWNWARD ? NAV_DOWN :
                          press & LOW_PUNCH ? NAV_ACCEPT : NAV_BACK);
        if (key) break;
    }
    return true;
}

static void portraits(Shell *s)
{
    Front *f = &s->front;
    const Roster *roster = s->desk.roster;
    if (!s->native) s->native = SDL_calloc(native_count, sizeof *s->native);
    for (unsigned i = 0; i < 2; i++) {
        const unsigned pick = i ? f->practice.enemy : f->practice.hero;
        f->portrait[i] = NULL;
        if (pick >= native_count) {
            if (roster && pick - native_count < roster->ready) f->portrait[i] = roster->member + (pick - native_count);
        } else if (s->native) {
            RosterMember *m = s->native + pick;
            if (!m->key && f->settled > .12f && !f->leaving) {
                m->key = 0x40000000 + pick;
                play_portrait(s->rom, natives[pick].kind, m);
            }
            f->portrait[i] = m;
        }
    }
}

static bool fighters_chosen(Shell *s, TrainingEdit *edit)
{
    const PracticeMenu *p = &s->front.practice;
    const Roster *roster = s->desk.roster;
    *edit = (TrainingEdit){.lesson = p->lesson, .drop = p->drop ? p->item + 1 : 0, .reset = p->reset};
    if (p->hero >= native_count && (!roster || p->hero - native_count >= roster->ready ||
        !clip_actor(&edit->hero, &roster->member[p->hero - native_count].file))) return false;
    if (p->enemy >= native_count && (!roster || p->enemy - native_count >= roster->ready ||
        !clip_actor(&edit->rival, &roster->member[p->enemy - native_count].file))) return false;
    return true;
}

void shell_event(Shell *s, const SDL_Event *e)
{
    if (e->type == chosen) {
        s->dialog = false;
        if (e->user.data1) front_offer(&s->front, e->user.data1);
        else if (e->user.code < 0) front_browse(&s->front);
        SDL_free(e->user.data1);
        return;
    }
    if (s->front.screen == SCREEN_SELECT && select_event(s, e)) return;
    if (e->type == SDL_EVENT_GAMEPAD_REMOVED) {
        for (int i = 0; i < 2; i++) if (local_id(s->local + i) == e->gdevice.which) {
            local_leave(s->local + i, NULL);
            if (s->front.screen == SCREEN_SELECT) front_versus(&s->front, ITEM_RULES);
            s->held = -1;
            s->front.good = false;
            SDL_snprintf(s->front.notice, sizeof s->front.notice, "P%d disconnected. Choose a device to continue.", i + 1);
        }
        devices_label(s);
        front_refresh(&s->front);
    }
    if (s->front.waiting > 0 && assign(s, e)) return;
    switch (e->type) {
    case SDL_EVENT_KEY_DOWN: key_event(s, &e->key); break;
    case SDL_EVENT_TEXT_INPUT:
        if (s->front.editing) front_text(&s->front, e->text.text);
        for (const char *c = e->text.text; s->front.screen == SCREEN_HUB && *c; ++c) hub_type(&s->desk.hub, *c);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        if (e->motion.xrel != 0 || e->motion.yrel != 0) point(s, e->motion.x, e->motion.y, false);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (e->button.button == SDL_BUTTON_LEFT) point(s, e->button.x, e->button.y, true);
        break;
    case SDL_EVENT_MOUSE_WHEEL: front_wheel(&s->front, e->wheel.integer_y); break;
    case SDL_EVENT_DROP_BEGIN:
    case SDL_EVENT_DROP_POSITION: s->front.hover = true; break;
    case SDL_EVENT_DROP_COMPLETE: s->front.hover = false; break;
    case SDL_EVENT_DROP_FILE:
        s->front.hover = false;
        if (e->drop.data) front_offer(&s->front, e->drop.data);
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST: s->held = -1; break;
    default: pad_event(s, e); break;
    }
}

/* ---- During a game ---- */

bool shell_pauses(Shell *s, const SDL_Event *e)
{
    if (e->type == SDL_EVENT_WINDOW_FOCUS_LOST && s->live->background_pause) return true;
    return (e->type == SDL_EVENT_KEY_DOWN && !e->key.repeat && e->key.scancode == SDL_SCANCODE_ESCAPE) ||
           (e->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN && e->gbutton.button == SDL_GAMEPAD_BUTTON_START);
}

void shell_pause(Shell *s, Play *game, bool pause)
{
    play_pause(game, pause);
    s->clock = SDL_GetTicksNS();
    s->held = -1;
    if (pause) {
        const Fighters *pair = play_fighters(game);
        if (pair) {
            if (s->front.versus) {
                s->front.result = pair->duel.phase == VS_FINISHED ? pair->duel.result : 0;
                for (int i = 0; i < 2; i++) s->front.score[i] = pair->duel.score[i];
            }
            s->front.practice.hits = pair->last_hits;
            s->front.practice.xp = pair->last_xp;
        }
        front_pause(&s->front);
        open_pad(&s->devices);
        SDL_zeroa(s->devices.axes);
        if (s->front.input == INPUT_MOUSE) SDL_ShowCursor();
    } else {
        s->front.screen = s->front.next = SCREEN_GAME;
        s->front.leaving = false;
        close_pad(&s->devices);
        SDL_HideCursor();
    }
}

/* Move the front end on by the time since the last call. */
static Request step(Shell *s)
{
    uint64_t now = SDL_GetTicksNS();
    if (s->held >= 0 && SDL_GetTicks() >= s->repeat) {
        s->repeat = SDL_GetTicks() + NEXT_REPEAT;
        front_nav(&s->front, (Nav)s->held);
    }
    Request pressed = front_take(&s->front);
    if (s->front.pad != s->devices.pad) {
        s->front.pad = s->devices.pad;
        front_refresh(&s->front);
    }
    front_tick(&s->front, (float)(now - s->clock) / 1e9f);
    s->clock = now;
    return pressed ? pressed : front_take(&s->front);
}

Request shell_step(Shell *s, Play *game)
{
    if (!s->front.practice.active) desk_poll(&s->desk);
    Request r = step(s);
    if (s->front.screen == SCREEN_SELECT) portraits(s);
    if (r == REQUEST_RULES) {
        s->profile.prefs.versus = s->live->versus;
        save(s);
        return REQUEST_NONE;
    }
    if (r == REQUEST_SELECT) {
        if (devices_ready(s)) {
            s->held = -1;
            for (int i = 0; i < 2; i++) local_clear(s->local + i, NULL);
            front_versus(&s->front, ITEM_SELECT);
        }
        return REQUEST_NONE;
    }
    if (r == REQUEST_TITLE && s->front.versus && s->front.after == ITEM_REMATCH && !devices_ready(s))
        return REQUEST_NONE;
    if (r == REQUEST_DEVICE) {
        choose_device(s);
        return REQUEST_NONE;
    }
    if (r == REQUEST_RESUME && s->front.practice.active) {
        PracticeMenu *p = &s->front.practice;
        if (p->lesson.behavior == PLAYER_TWO && !devices_ready(s)) return REQUEST_NONE;
        if (s->front.versus) return r;
        TrainingEdit edit;
        bool ok = fighters_chosen(s, &edit);
        p->drop = p->reset = false;
        if (!ok || !play_configure(game, edit)) {
            s->front.good = false;
            SDL_strlcpy(s->front.notice, ok ? "Collect an item or use Quick Reset." : "Character unavailable.", sizeof s->front.notice);
            return REQUEST_NONE;
        }
    }
    if (s->front.screen == SCREEN_REPLAYS && r != REQUEST_WATCH) gallery_poll(&s->front, false);
    if (r == REQUEST_SETTING) apply_setting(s, game);
    const Cue cue = front_cue(&s->front);
    if (cue) chime_play(&s->chime, cue, levels(s));
    if (r == REQUEST_CONTROLS) {
        set_controls(s);
        s->profile.prefs.controls = s->live->controls;
        s->profile.prefs.second = s->live->second;
        for (int i = 0; i < SETTING_COUNT; ++i)
            if (setting_page((Setting)i) == PAGE_CONTROLS) setting_copy(&s->profile.prefs, s->live, (Setting)i);
        save(s);
    }
    return r;
}

/* ---- Story, Randomizer, Archipelago and characters ---- */

/* The system's keyboard, on a screen or not, while something is typed. */
static void follow_typing(Shell *s)
{
    const bool now = s->front.editing || (s->front.screen == SCREEN_HUB && s->desk.hub.typing);
    if (now == s->typing) return;
    s->typing = now;
    if (now) SDL_StartTextInput(s->window);
    else SDL_StopTextInput(s->window);
}

/* What its menus ask for. True: a game is open. */
static bool serve(Shell *s, Play **game)
{
    const Hub *h = &s->desk.hub;
    const HubRequest wanted = hub_take(&s->desk.hub);
    if (s->live->difficulty != (unsigned)h->tale.value[CHOICE_DIFFICULTY]) {
        s->live->difficulty = (unsigned)h->tale.value[CHOICE_DIFFICULTY];
        setting_copy(&s->profile.prefs, s->live, SETTING_DIFFICULTY);
        save(s);
    }
    if (wanted == HUB_CLOSE) {
        if (desk_outside(&s->desk)) front_outside(&s->front);
    }
    else if (wanted == HUB_STORY) front_story(&s->front);
    else if (wanted == HUB_CACHED && s->desk.hub.installed) desk_import(&s->desk, s->desk.donor);
    else if (wanted == HUB_IMAGE || wanted == HUB_PACKAGE) open_dialog(s, wanted == HUB_PACKAGE);
    else if (desk_serve(&s->desk, wanted, s->rom, s->muted, game)) {
        s->clock = SDL_GetTicksNS();
        if (!*game) return false;
        set_levels(s, *game);
        s->hosted = true;
        s->front.leave_label = "Stage map";
        s->front.leave_text = h->linked ? "Your session is kept. The stage itself starts again." : "Your run is kept. The stage itself starts again.";
        front_game(&s->front);
        return true;
    }
    return false;
}

/* ---- Menus ---- */

static Play *load(Shell *s)
{
    Play *game = s->front.practice.active ? play_training(s->rom, s->desk.roster, s->muted)
                                          : desk_tell(&s->desk, s->rom, s->muted);
    if (!game) {
        SDL_Log("Game: %s", SDL_GetError());
        return NULL;
    }
    if (s->front.versus) {
        TrainingEdit edit;
        if (!devices_ready(s) || !fighters_chosen(s, &edit) || !play_versus(game, s->live->versus, edit)) {
            play_close(game);
            SDL_SetError("Check both players and their devices.");
            return NULL;
        }
    }
    set_levels(s, game);
    return game;
}

/* The story didn't start. Back to its menu, with the reason. */
static void explain(Shell *s, const char *text, bool good)
{
    enter_hub(s, HUB_TALE);
    hub_say(&s->desk.hub, text, good);
}

Play *shell_menu(Shell *s)
{
    Play *game = NULL;
    s->clock = SDL_GetTicksNS();
    open_pad(&s->devices);
    for (;;) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            renderer_event(&e);
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
                s->quit = true;
                play_close(game);
                return NULL;
            }
            shell_focus(s, NULL, &e);
            shell_event(s, &e);
        }
        uint64_t began = SDL_GetTicksNS();
        const Screen before = s->front.screen;
        Request r = shell_step(s, NULL);
        if (s->front.screen == SCREEN_HUB && (before == SCREEN_PLAY || before == SCREEN_EXTRAS))
            desk_enter(&s->desk, s->front.door);
        follow_typing(s);
        if (s->front.screen == SCREEN_SPLASH) SDL_HideCursor();
        if (r == REQUEST_WATCH) {
            SDL_strlcpy(s->front.notice, "Preparing replay", sizeof s->front.notice);
            s->front.good = true;
        }
        /* The requests below can take a moment, so show the frame first. */
        Frame f = {0};
        f.front = &s->front;
        Present shown = present(s->renderer, draw_frame, &f, NULL);
        if (shown == PRESENT_FAILED) {
            s->failed = true;
            diagnostics_failure("menu presentation");
            play_close(game);
            return NULL;
        }
        switch (r) {
        case REQUEST_WATCH:
            s->watch = true;
            s->held = -1;
            close_pad(&s->devices);
            return NULL;
        case REQUEST_REPLAYS_FOLDER: {
            const char *folder = s->front.gallery.folder;
            if (!folder || !SDL_CreateDirectory(folder) || !open_directory(folder)) {
                SDL_strlcpy(s->front.notice, "Could not open the replays folder", sizeof s->front.notice);
                s->front.good = false;
            }
            break;
        }
        case REQUEST_DIALOG: open_dialog(s, false); break;
        case REQUEST_DIAGNOSTICS:
            s->front.good = diagnostics_export();
            if (s->front.good) open_directory(diagnostics_directory());
            SDL_strlcpy(s->front.notice, s->front.good
                        ? "Saved diagnostics/diagnostics.txt locally. Review it before sharing."
                        : "Cannot save diagnostics. Check permissions and other running copies.",
                        sizeof s->front.notice);
            break;
        case REQUEST_READ_PLAYER:
        case REQUEST_EXPORT_PLAYER:
        case REQUEST_PLAYERS_FOLDER: player_file(&s->front, r, s->profile.folder); break;
        case REQUEST_CHECK: {
            if (s->front.trilogy) {
                front_checked(&s->front, desk_install(&s->desk, s->front.path) ? NULL :
                              "Use Trilogy USA Rev. 2 and check free space.");
            } else {
                const char *problem = rom_problem(s->front.path);
                if (!problem) problem = install_game(s, s->front.path);
                if (!problem) dress(s);
                front_checked(&s->front, problem);
                if (!problem && s->temporary) {
                    SDL_strlcpy(s->front.notice, temporary, sizeof s->front.notice);
                    s->front.good = false;
                }
            }
            break;
        }
        case REQUEST_LOAD:
            if (s->profile.pending && !s->front.practice.active) {
                /* Offer what was copied before anything new starts. */
                bool copied = profile_adopt(&s->profile);
                if (copied) save(s);
                explain(s, copied ? "Your earlier saves are here now." : uncopied, copied);
                s->clock = SDL_GetTicksNS();
                break;
            }
            game = load(s);
            if (game) s->front.loaded = true;
            else {
                char reason[sizeof s->desk.hub.notice];
                SDL_strlcpy(reason, SDL_GetError(), sizeof reason);
                diagnostics_event("story load failed");
                uint8_t *check = s->temporary ? NULL : resources_load(s->rom, MYTHOLOGIES);
                const char *problem = s->temporary ? rom_problem(s->rom) :
                                      check ? NULL : "Resources unavailable. Choose your ROM to reinstall.";
                SDL_free(check);
                if (s->front.practice.active) {
                    s->front.versus = s->front.practice.active = false;
                    s->front.leave_label = s->front.leave_text = NULL;
                    front_failed(&s->front, problem ? SCREEN_ROM : SCREEN_PLAY, problem ? problem : reason);
                } else if (problem) front_failed(&s->front, SCREEN_ROM, problem);
                /* The reason helps whoever changes a character. */
                else if (s->desk.hub.tale.value[CHOICE_FIGHTER] || *s->desk.hub.tale.absent) explain(s, reason, false);
                else explain(s, s->desk.hub.resume ? "The saved game can't be loaded. Its file was left as it is."
                                                   : "The game can't be started.", false);
            }
            s->clock = SDL_GetTicksNS();
            break;
        case REQUEST_IMPORT: desk_import(&s->desk, s->front.path); break;
        case REQUEST_START:
            close_pad(&s->devices);
            s->held = -1;
            return game;
        case REQUEST_EXIT:
            s->quit = true;
            return NULL;
        default: break;
        }
        if (s->front.screen == SCREEN_HUB && serve(s, &game)) {
            close_pad(&s->devices);
            s->held = -1;
            return game;
        }
        unsigned cap = s->live->cap ? SDL_min(s->live->cap, 120) : 120;
        uint64_t used = SDL_GetTicksNS() - began, slot = SDL_NS_PER_SECOND / cap;
        if (used < slot) SDL_DelayPrecise(slot - used);
    }
}

void shell_return(Shell *s, const char *problem)
{
    if (s->front.versus && !problem && s->front.after != ITEM_TITLE) {
        front_versus(&s->front, s->front.after);
        SDL_ShowCursor();
        return;
    }
    s->front.versus = false;
    s->front.result = 0;
    if (s->front.practice.active) {
        s->front.practice = (PracticeMenu){0};
        s->front.leave_label = s->front.leave_text = NULL;
    }
    if (s->hosted) {
        s->hosted = false;
        s->front.leave_label = s->front.leave_text = NULL;
        desk_return(&s->desk, problem);
        front_hub(&s->front);
        SDL_ShowCursor();
        return;
    }
    front_menu(&s->front);
    if (problem) front_failed(&s->front, SCREEN_MAIN, problem);
    SDL_ShowCursor();
}

/* ---- Tour ---- */

static bool settle(Renderer *renderer, Front *front, float seconds, const char *file)
{
    Frame f = {0};
    f.front = front;
    for (float t = 0; t < seconds; t += 1.f / 60) front_tick(front, 1.f / 60);
    front_take(front);
    for (int tries = 0; tries < 200; ++tries) {
        Present shown = present(renderer, draw_frame, &f, file);
        if (shown != PRESENT_SKIPPED) return shown == PRESENT_OK;
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    return SDL_SetError("The window never became visible");
}

bool shell_tour(SDL_Window *window, Renderer *renderer, const Options *o)
{
    const char *folder = o->menus;
    static const struct {
        const char *name;
        Nav moves[6];
        int count;
        float seconds;
    } stops[] = {
        {"main", {0}, 0, 2},
        {"play", {NAV_ACCEPT}, 1, 1},
        {"play-randomizer", {NAV_DOWN}, 1, 1},
        {"options", {NAV_BACK, NAV_DOWN, NAV_ACCEPT}, 3, 1},
        {"video", {NAV_ACCEPT, NAV_DOWN, NAV_DOWN}, 3, 1},
        {"video-textures", {NAV_DOWN, NAV_DOWN, NAV_DOWN}, 3, 1},
        {"audio", {NAV_BACK, NAV_DOWN, NAV_ACCEPT, NAV_LEFT}, 4, 1},
        {"controls", {NAV_BACK, NAV_DOWN, NAV_ACCEPT}, 3, 1},
        {"binds", {NAV_ACCEPT, NAV_DOWN}, 2, 1},
        {"binds-waiting", {NAV_ACCEPT}, 1, .3f},
        {"gameplay", {NAV_BACK, NAV_BACK, NAV_BACK, NAV_DOWN, NAV_ACCEPT}, 5, 1},
        {"extras", {NAV_BACK, NAV_BACK, NAV_DOWN, NAV_ACCEPT}, 4, 1},
        {"replays-empty", {NAV_DOWN, NAV_DOWN, NAV_ACCEPT}, 3, 1},
        {"player-yaml", {NAV_BACK, NAV_UP, NAV_ACCEPT}, 3, 1},
        {"player-game", {NAV_DOWN, NAV_DOWN, NAV_DOWN, NAV_ACCEPT, NAV_DOWN}, 5, 1},
        {"player-traps", {NAV_BACK, NAV_DOWN, NAV_ACCEPT, NAV_DOWN}, 4, 1},
        {"player-common", {NAV_BACK, NAV_DOWN, NAV_ACCEPT, NAV_DOWN, NAV_DOWN}, 5, 1},
    };
    (void)window;
    if (!SDL_CreateDirectory(folder)) return false;
    Settings prefs = o->prefs;
    Front front;
    char file[1024];
    uint8_t *image = resources_load(o->rom, MYTHOLOGIES);
    Decor decor = {0};
    bool ok = (!o->rom || image) && decor_open(&decor, image);
    SDL_free(image);
    Hub hub;
    hub_open(&hub);
    hub.tale.value[CHOICE_DIFFICULTY] = (int)prefs.difficulty;
#define SHOT(name, seconds)                                                                                  \
    (SDL_snprintf(file, sizeof file, "%s/%s.png", folder, name), ok = ok && settle(renderer, &front, seconds, file))
    front_open(&front, &prefs, &hub, false, NULL);
    front.decor = &decor;
    SHOT("rom", 1);
    front.hover = true;
    SHOT("rom-drop", .1f);
    front.hover = false;
    front_offer(&front, "/example/MKMSZ.v64");
    SHOT("rom-checking", .5f);
    front_checked(&front, "This image has a different byte order (.v64 or .n64). Convert it to .z64 first.");
    SHOT("rom-refused", .5f);
    front_close(&front);

    front_open(&front, &prefs, &hub, true, NULL);
    front.decor = &decor;
    for (size_t i = 0; i < SDL_arraysize(stops); ++i) {
        for (int j = 0; j < stops[i].count; ++j) {
            front_nav(&front, stops[i].moves[j]);
            for (int k = 0; k < 40; ++k) front_tick(&front, 1.f / 60);
        }
        SHOT(stops[i].name, stops[i].seconds);
    }
    front_pause(&front);
    SHOT("pause", 1);
    front_nav(&front, NAV_UP);
    front_nav(&front, NAV_ACCEPT);
    SHOT("pause-leave", 1);
    front_menu(&front);
    front.practice = (PracticeMenu){.active = true, .lesson = lesson_defaults(), .enemy = 1};
    front_pause(&front);
    SHOT("training", 1);
    front.practice.lesson.behavior = PLAYER_TWO;
    SDL_strlcpy(front.device[0], "Keyboard", sizeof front.device[0]);
    SDL_strlcpy(front.device[1], "Gamepad", sizeof front.device[1]);
    front_refresh(&front);
    SHOT("two-players", 1);
    front_versus(&front, ITEM_RULES);
    SHOT("versus", 1);
    front_versus(&front, ITEM_SELECT);
    RosterMember *preview = SDL_calloc(2, sizeof *preview);
    if (o->rom && preview) for (unsigned i = 0; i < 2; i++) {
        preview[i].key = i + 1;
        play_portrait(o->rom, natives[i].kind, preview + i);
        front.portrait[i] = preview + i;
    }
    front_fighter(&front, 0, NAV_ACCEPT);
    SHOT("versus-select", 1);
    SDL_free(preview);
    front.portrait[0] = front.portrait[1] = NULL;
    front.practice = (PracticeMenu){0};
    front_menu(&front);
    front_story(&front);
    for (int k = 0; k < 40; ++k) front_tick(&front, 1.f / 60);
    SHOT("splash", 1.8f);

    /* The story, before and after there is a save. */
    char problem[SOUL_REASON];
    Roster roster = {0};
    RunOptions rules;
#define PRESS(nav, times)                                                                                    \
    for (int i = 0; i < (times); ++i) hub_nav(&hub, nav)
    SDL_strlcpy(hub.draft.seed, "0123456789ABCDEF", sizeof hub.draft.seed);
    front_hub(&front);
    hub_enter(&hub, HUB_TALE);
    SHOT("story", 1);
    hub.saved[0] = "Earth";
    hub_enter(&hub, HUB_TALE);
    SHOT("story-saved", 1);
    PRESS(HUB_DOWN, 3);
    PRESS(HUB_ACCEPT, 1);
    SHOT("story-settings", 1);
    /* Characters, with the example as the only one. */
    hub_enter(&hub, HUB_SOUL);
    SHOT("soul", 1);
    PRESS(HUB_ACCEPT, 1);
    SHOT("soul-import", 1);
    SDL_snprintf(file, sizeof file, "%s/characters", folder);
    ok = ok && (soul_list(file, false, NULL, NULL) || starter_write(file, "example", "Example", problem));
    roster_open(&roster, file);
    hub_roster(&hub, &roster);
    ok = ok && roster.ready == 1;
    choice_step(&hub.tale, CHOICE_FIGHTER, 1);
    hub_nav(&hub, HUB_BACK);
    PRESS(HUB_DOWN, 1);
    PRESS(HUB_ACCEPT, 1);
    PRESS(HUB_DOWN, 1);
    SHOT("soul-manage", 1);
    PRESS(HUB_ACCEPT, 1);
    SHOT("soul-member", 1);
    PRESS(HUB_ACCEPT, 1);
    SHOT("soul-delete", 1);
    PRESS(HUB_ACCEPT, 1);
    PRESS(HUB_BACK, 1);
    PRESS(HUB_DOWN, 1);
    SHOT("soul-example", 1);
    hub_enter(&hub, HUB_TALE);
    PRESS(HUB_DOWN, 2);
    PRESS(HUB_ACCEPT, 1);
    SHOT("story-character", 1);

    /* The Randomizer: a new run, its rules and its map. */
    hub_enter(&hub, HUB_HOME);
    SHOT("randomizer", 1);
    PRESS(HUB_ACCEPT, 1);
    SHOT("randomizer-new", 1);
    PRESS(HUB_DOWN, 2);
    PRESS(HUB_ACCEPT, 1);
    SHOT("randomizer-rules", 1);
    choices_run(&hub.draft, &rules);
    hub.rules = hub.draft;
    hub.have_run = plan_make(&rules.plan, &hub.plan);
    run_new(&rules, &hub.run);
    ok = ok && hub.have_run;
    hub_enter(&hub, HUB_HOME);
    SHOT("randomizer-run", 1);
    PRESS(HUB_DOWN, 1);
    PRESS(HUB_ACCEPT, 2);
    SHOT("randomizer-replace", 1);
    hub_enter(&hub, HUB_MAP);
    SHOT("randomizer-map", 1);
    PRESS(HUB_DOWN, 2);
    PRESS(HUB_RIGHT, 1);
    PRESS(HUB_ACCEPT, 1);
    SHOT("randomizer-settings", 1);

    /* Archipelago, with a session as a server would have made it. */
    Lobby *lobby = SDL_calloc(1, sizeof *lobby);
    ok = ok && lobby;
    if (ok) {
        static const char *const names[] = {"", "Ana", "Ben", "Cleo"}, *const games[] = {"", AP_GAME, "APQuest", "ChecksFinder"};
        static const char *const lines[] = {"Ana (Team #1) playing " AP_GAME " has joined.", "Ben found their Sword (Overworld - Chest)",
                                            "Cleo sent Fire Access to Ana (Tile 12)", "Ben: anybody close to the lantern?",
                                            "[Hint]: Ben's Lantern is at Temple: Lower Hall in Ana's World."};
        static ApPlayer players[4];
        static ApHint hints[] = {{2, 1, HINT_PRIORITY, 900, 5, AP_OPENS, ""}, {1, 3, HINT_UNSPECIFIED, STAGE_ITEM + 5 + AP_FIRST_ID, 901, AP_OPENS, ""},
                                 {1, 2, HINT_FOUND, FIRST_KEY + AP_FIRST_ID, 902, AP_OPENS, ""}};
        Client *c = &lobby->link.client;
        for (int i = 1; i < 4; ++i) {
            players[i].slot = i;
            SDL_strlcpy(players[i].name, names[i], AP_NAME);
            SDL_strlcpy(players[i].alias, names[i], AP_NAME);
            SDL_strlcpy(players[i].game, games[i], AP_NAME);
        }
        for (size_t i = 0; i < SDL_arraysize(lines); ++i) {
            SDL_strlcpy(c->line[i].text, lines[i], AP_TEXT);
            c->line[i].kind = (ApLineKind[]){LINE_ROOM, LINE_ITEM, LINE_ITEM, LINE_CHAT, LINE_HINT}[i];
        }
        c->line_count = SDL_arraysize(lines);
        c->players = players;
        c->player_count = SDL_arraysize(players);
        c->hints = hints;
        c->hint_count = SDL_arraysize(hints);
        c->slot = 1;
        c->hint_cost = 10;
        c->place_count = PLACES_WITH_CLEARS;
        c->hint_points = 14;
        c->connected = true;
        ApRules *r = &c->rules;
        *r = (ApRules){.seed = "0123456789ABCDEF", .order = {0, 1, 2, 3, 4, 5, 6, 7, 8}, .required = 5, .difficulty = 2, .lives = 5, .continues = 3, .amnesty = 1, .locked = true, .death_link = true};
        for (int i = 0; i < PLACES_WITH_CLEARS; ++i) c->scout[i] = (ApItem){900, i + AP_FIRST_ID, 2, AP_USEFUL};
        SDL_strlcpy(c->login.name, "Ana", AP_NAME);
        lobby->count = 2;
        lobby->entry[0] = (SeatEntry){"one", "Ana", "archipelago.gg:38281", 31, 2, false, false};
        lobby->entry[1] = (SeatEntry){"two", "Ana", "localhost:38281", PLACES_WITH_CLEARS, 1, true, false};
        hub_enter(&hub, HUB_NET);
        SHOT("archipelago-new", 1);
        hub.lobby = lobby;
        hub_enter(&hub, HUB_NET);
        SHOT("archipelago", 1);
        PRESS(HUB_DOWN, 1);
        PRESS(HUB_ACCEPT, 1);
        PRESS(HUB_ACCEPT, 1);
        hub_paste(&hub, "archipelago.gg:38281");
        PRESS(HUB_ACCEPT, 1);
        SHOT("archipelago-join", 1);
        PRESS(HUB_DOWN, 2);
        PRESS(HUB_ACCEPT, 1);
        SDL_strlcpy(hub.state, "Joining the multiworld, encrypted", sizeof hub.state);
        SHOT("archipelago-wait", 1);
        lobby->link.state = LINK_FAILED;
        lobby->link.bare = true;
        hub_take(&hub);
        hub_refresh(&hub);
        SHOT("archipelago-plain", 1);
        lobby->link.state = LINK_OFF;
        lobby->link.bare = false;
        hub_enter(&hub, HUB_NET);
        PRESS(HUB_DOWN, 2);
        PRESS(HUB_ACCEPT, 1);
        SHOT("archipelago-sessions", 1);
        PRESS(HUB_ACCEPT, 1);
        SHOT("archipelago-session", 1);
        seat_new(&lobby->seat, c, "archipelago.gg:38281");
        lobby->seat.run.share.stages = 0x0b;
        run_empty(&lobby->seat.run, (uint8_t[sizeof lobby->seat.run.collected]){[0] = 0x25, [3] = 0x11});
        seat_options(&lobby->seat, &rules);
        ok = plan_make(&rules.plan, &lobby->plan);
        lobby->seated = true;
        lobby->link.state = LINK_ON;
        SDL_strlcpy(hub.state, "Online, encrypted", sizeof hub.state);
        hub.run = lobby->seat.run;
        hub.plan = lobby->plan;
        seat_choices(&lobby->seat, &hub.rules);
        hub_sit(&hub);
        SHOT("archipelago-map", 1);
        PRESS(HUB_DOWN, 2);
        PRESS(HUB_ACCEPT, 1);
        SHOT("archipelago-room", 1);
        PRESS(HUB_ACCEPT, 1);
        SHOT("archipelago-ask", 1);
        PRESS(HUB_DOWN, 1);
        SHOT("archipelago-hints", 1);
        PRESS(HUB_BACK, 1);
        PRESS(HUB_DOWN, 1);
        PRESS(HUB_ACCEPT, 2);
        hub_paste(&hub, "Hello, everybody");
        SHOT("archipelago-messages", 1);
        hub.lobby = NULL;
    }
    SDL_free(lobby);
#undef PRESS
    roster_close(&roster);
    front_close(&front);
    decor_close(&decor);
#undef SHOT
    return ok;
}
