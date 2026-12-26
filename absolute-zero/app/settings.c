#include "settings.h"
#include <byward/files.h>
#include <stddef.h>
#include <string.h>

#define COUNT(a) (unsigned)(sizeof(a) / sizeof *(a))
static const unsigned caps[] = {30, 60, 90, 120, 144, 165, 240, 360, 0};
static const unsigned percents[] = {0, 10, 20, 30, 40, 50, 60, 70, 80, 90, 100};
static const unsigned lines[] = {1, 2, 3, 4, 0};
static const unsigned samples[] = {1, 2, 4, 8};
static const unsigned reaches[] = {15, 20, 25, 30, 40, 50, 60, 70, 80};
static const unsigned plain[] = {0, 1, 2, 3, 4};
static const char *const switches[] = {"Off", "On"};
static const char *const rates[] = {"30 FPS", "60 FPS", "90 FPS", "120 FPS", "144 FPS",
                                    "165 FPS", "240 FPS", "360 FPS", "Unlimited"};
static const char *const pictures[] = {"Original", "Enhanced", "Custom"};
static const char *const aspects[] = {"Original 4:3", "Wide 16:9", "Fill window"};
static const char *const huds[] = {"Original", "Screen edges"};
static const char *const sizes[] = {"Original 240p", "480p", "720p", "960p", "Window"};
static const char *const filters[] = {"Original", "Sharp pixels", "Smooth", "Clean pixels"};
static const char *const scalings[] = {"Clean pixels", "Smooth", "Sharp pixels"};
static const char *const texts[] = {"Original", "Enhanced", "Accessible"};
static const char *const smoothing[] = {"Off", "2x", "4x", "8x"};
static const char *const speakers[] = {"Stereo", "Mono"};
static const char *const away[] = {"Keep playing", "Mute"};
static const char *const levels[] = {"Very easy", "Easy", "Medium", "Hard", "Very hard"};

/* values are what the member and the file hold for each choice, names what
 * the screen shows. Without names it shows percent. */
static const struct {
    const char *key, *label, *note;
    Page page;
    size_t member;
    const unsigned *values;
    const char *const *names;
    unsigned count, standard;
    bool wraps;
} table[SETTING_COUNT] = {
#define VALUES(member, values, names, standard, wraps) offsetof(Settings, member), values, names, COUNT(values), standard, wraps
#define CHOICE(member, names, standard) offsetof(Settings, member), plain, names, COUNT(names), standard, true
    [SETTING_PICTURE] = {NULL, "Picture", NULL, PAGE_VIDEO, 0, plain, pictures, 2, 0, true},
    [SETTING_FULLSCREEN] = {"fullscreen", "Fullscreen", "F11 switches at any time", PAGE_VIDEO,
                            CHOICE(fullscreen, switches, 0)},
    [SETTING_ASPECT] = {"aspect", "Aspect ratio", "Wide shows more of the stage. The game itself plays the same", PAGE_VIDEO,
                        CHOICE(aspect, aspects, ASPECT_WIDE)},
    [SETTING_HUD] = {"hud", "Status display", "Where a wide picture has the health and ice bars", PAGE_VIDEO,
                     CHOICE(hud, huds, HUD_EDGES)},
    [SETTING_RESOLUTION] = {"resolution", "Resolution", "Of the stage. Enhanced text and menus always use the whole window", PAGE_VIDEO,
                            VALUES(resolution, lines, sizes, 0, false)},
    [SETTING_SCALING] = {"scaling", "Scaling", NULL, PAGE_VIDEO, CHOICE(scaling, scalings, SCALING_PIXELS)},
    [SETTING_FILTER] = {"texture_filter", "Textures", NULL, PAGE_VIDEO, CHOICE(filter, filters, FILTER_PIXELS)},
    [SETTING_SAMPLES] = {"antialiasing", "Antialiasing", "Smooths the edges of the scenery", PAGE_VIDEO,
                         VALUES(samples, samples, smoothing, 4, false)},
    [SETTING_TEXT] = {"text", "Game text", NULL, PAGE_VIDEO, CHOICE(text, texts, 1)},
    [SETTING_FRAME_RATE] = {"frame_rate", "Frame rate", "Game speed stays the same at any rate", PAGE_VIDEO,
                            VALUES(cap, caps, rates, 120, false)},
    [SETTING_SYNC] = {"vsync", "V-Sync", "Waits for the display. Off reacts sooner", PAGE_VIDEO, CHOICE(sync, switches, 0)},
    [SETTING_SMOOTH_MOTION] = {"smooth_motion", "Smooth motion", "Blends the original 30 steps per second", PAGE_VIDEO,
                               CHOICE(blend, switches, 1)},
    [SETTING_VOLUME] = {"volume", "Volume", "Everything together", PAGE_AUDIO, VALUES(volume, percents, NULL, 100, false)},
    [SETTING_MUSIC] = {"music", "Music", "On top of the volume above", PAGE_AUDIO, VALUES(music, percents, NULL, 100, false)},
    [SETTING_EFFECTS] = {"effects", "Effects", "Voices included", PAGE_AUDIO, VALUES(effects, percents, NULL, 100, false)},
    [SETTING_SPEAKERS] = {"mono", "Speakers", "Mono plays both sides on each speaker", PAGE_AUDIO, CHOICE(mono, speakers, 0)},
    [SETTING_BACKGROUND_SOUND] = {"background_mute", "In the background", "While another window is in use", PAGE_AUDIO,
                                  CHOICE(background_sound, away, 0)},
    [SETTING_STICK] = {"stick_threshold", "Stick threshold", "How far the stick has to move. The original counts from 25%",
                       PAGE_CONTROLS, VALUES(stick, reaches, NULL, 50, false)},
    [SETTING_RUMBLE] = {"vibration", "Vibration", "Where the original used the Rumble Pak", PAGE_CONTROLS,
                        CHOICE(rumble, switches, 1)},
    [SETTING_DIFFICULTY] = {"difficulty", "Difficulty", "For new games. A saved game keeps its own", PAGE_COUNT,
                            VALUES(difficulty, plain, levels, 2, false)},
    [SETTING_BACKGROUND_PAUSE] = {"background_pause", "Pause in the background", "When another window gets the focus", PAGE_GAME,
                                  CHOICE(background_pause, switches, 1)},
#undef VALUES
#undef CHOICE
};

/* The two looks that SETTING_PICTURE chooses between. */
static const struct {
    Setting which;
    unsigned value[2];
} looks[] = {{SETTING_ASPECT, {ASPECT_ORIGINAL, ASPECT_WIDE}},    {SETTING_HUD, {HUD_CENTER, HUD_EDGES}},
             {SETTING_RESOLUTION, {1, 0}},                        {SETTING_FILTER, {FILTER_ORIGINAL, FILTER_PIXELS}},
             {SETTING_SAMPLES, {1, 4}},                           {SETTING_TEXT, {0, 1}},
             {SETTING_SMOOTH_MOTION, {0, 1}}};

static const char *const filter_notes[] = {
    "As the console drew each texture", "Every texel with hard edges", "Blends neighboring texels",
    "Square texels with smooth borders, so that nothing shimmers"};
static const char *const scaling_notes[] = {
    "Square pixels with smooth borders, so that all look equally wide", "Blends the pixels of a lower resolution",
    "Pixels with hard edges, some wider than others"};
static const char *const text_notes[] = {
    "The game's own bitmaps", "The game's lettering, drawn anew for this window", "One clear typeface, with outlines and strong colors"};
static const char *const picture_notes[] = {
    "The console's own 240 lines, 4:3 and 30 pictures per second", "Wide, sharp and smooth", "Your own choices below"};

static unsigned *member(Settings *s, Setting which) { return (unsigned *)(void *)((char *)s + table[which].member); }
static unsigned value_of(const Settings *s, Setting which)
{
    unsigned value;
    memcpy(&value, (const char *)s + table[which].member, sizeof value);
    return value;
}

static unsigned picture_of(const Settings *s)
{
    for (unsigned look = 0; look < 2; ++look) {
        unsigned same = 0;
        for (unsigned i = 0; i < COUNT(looks); ++i) same += value_of(s, looks[i].which) == looks[i].value[look];
        if (same == COUNT(looks)) return look;
    }
    return PICTURE_CUSTOM;
}

/* The number of the choice, or the count of choices for no such value. */
static unsigned index_of(Setting which, unsigned value)
{
    unsigned i = 0;
    while (i < table[which].count && table[which].values[i] != value) ++i;
    return i;
}

static void put(Settings *s, Setting which, unsigned value)
{
    if (which != SETTING_PICTURE) *member(s, which) = value;
    else if (value != PICTURE_CUSTOM)
        for (unsigned i = 0; i < COUNT(looks); ++i) *member(s, looks[i].which) = looks[i].value[value];
}

static unsigned get(const Settings *s, Setting which)
{
    return which == SETTING_PICTURE ? picture_of(s) : value_of(s, which);
}

Settings defaults(void)
{
    Settings s = {0};
    for (int i = 0; i < SETTING_COUNT; ++i) put(&s, (Setting)i, i == SETTING_PICTURE ? PICTURE_CUSTOM : table[i].standard);
    s.versus = rules_default();
    s.controls = s.second = standard_controls();
    /* Two distinct keyboard layouts. Buttons are per physical pad. */
    const SDL_Scancode second[BIND_COUNT] = {
        SDL_SCANCODE_F, SDL_SCANCODE_H, SDL_SCANCODE_T, SDL_SCANCODE_G,
        SDL_SCANCODE_RSHIFT, SDL_SCANCODE_Y, SDL_SCANCODE_N,
        SDL_SCANCODE_U, SDL_SCANCODE_J, SDL_SCANCODE_O, SDL_SCANCODE_K,
        SDL_SCANCODE_L, SDL_SCANCODE_P, SDL_SCANCODE_F7, SDL_SCANCODE_B
    };
    SDL_memcpy(s.second.key, second, sizeof second);
    s.overlay = true;
    return s;
}

unsigned next_cap(unsigned cap)
{
    unsigned i = index_of(SETTING_FRAME_RATE, cap);
    return i < COUNT(caps) ? caps[(i + 1) % COUNT(caps)] : 120;
}

bool parse_cap(const char *text, unsigned *value)
{
    for (size_t i = 0; i < COUNT(caps); ++i) {
        char token[8];
        SDL_snprintf(token, sizeof token, "%u", caps[i]);
        if (!SDL_strcmp(token, text)) {
            *value = caps[i];
            return true;
        }
    }
    return false;
}

const char *setting_label(Setting which) { return table[which].label; }
Page setting_page(Setting which) { return table[which].page; }

const char *setting_note(const Settings *s, Setting which)
{
    if (which == SETTING_FILTER) return filter_notes[s->filter];
    if (which == SETTING_SCALING) return scaling_notes[s->scaling];
    if (which == SETTING_TEXT) return text_notes[s->text];
    if (which == SETTING_PICTURE) return picture_notes[picture_of(s)];
    return table[which].note;
}

void setting_text(const Settings *s, Setting which, char *text, size_t size)
{
    unsigned value = get(s, which);
    if (which == SETTING_PICTURE) SDL_strlcpy(text, pictures[value], size);
    else if (table[which].names) SDL_strlcpy(text, table[which].names[index_of(which, value)], size);
    else SDL_snprintf(text, size, "%u%%", value);
}

void setting_step(Settings *s, Setting which, int direction)
{
    int count = (int)table[which].count, value = (int)index_of(which, get(s, which)) + (direction ? direction : 1);
    /* From Custom either way leads to one of the two looks. */
    if (which == SETTING_PICTURE && picture_of(s) == PICTURE_CUSTOM) value = direction < 0 ? 0 : 1;
    if (table[which].wraps || !direction) value = (value + count) % count;
    put(s, which, table[which].values[SDL_clamp(value, 0, count - 1)]);
}

void setting_copy(Settings *to, const Settings *from, Setting which)
{
    if (which != SETTING_PICTURE) put(to, which, get(from, which));
    else for (unsigned i = 0; i < COUNT(looks); ++i) setting_copy(to, from, looks[i].which);
}

bool setting_equal(const Settings *a, const Settings *b, Setting which)
{
    return get(a, which) == get(b, which);
}

/* key.jump=Up, pad.jump=dpup. The names are SDL's and don't depend on the
 * keyboard layout or the language. */
static bool read_control(Controls *c, const char *line, const char *value)
{
    const bool pad = !strncmp(line, "pad.", 4);
    if (!pad && strncmp(line, "key.", 4)) return false;
    line += 4;
    for (int i = 0; i < BIND_COUNT; ++i) {
        const char *key = bind_key((Bind)i);
        if (strlen(key) != (size_t)(value - 1 - line) || strncmp(line, key, strlen(key))) continue;
        int code = pad ? pad_code(value) : (int)SDL_GetScancodeFromName(value);
        /* As they are, without the exchange of bind_set: the file has all. */
        if (!strcmp(value, "none")) code = pad ? PAD_NONE : SDL_SCANCODE_UNKNOWN;
        else if (!bind_allowed(pad, code)) return true;
        if (pad) c->pad[i] = code;
        else c->key[i] = (SDL_Scancode)code;
        return true;
    }
    return false;
}

static const char *const versus_key[V_COUNT] = {
    "arena", "format", "wins", "stocks", "time", "health", "damage",
    "energy", "hazards", "fall", "items", "pool", "kit", "rate", "impact"
};

bool setting_read(Settings *s, const char *line)
{
    const char *value = strchr(line, '=');
    if (!value) return false;
    size_t length = (size_t)(value++ - line);
    for (int i = 0; i < SETTING_COUNT; ++i) {
        if (!table[i].key || strlen(table[i].key) != length || strncmp(line, table[i].key, length)) continue;
        char *end;
        unsigned long n = SDL_strtoul(value, &end, 10);
        /* A damaged value costs that one setting its default. */
        if (end != value && !*end && n <= 1000 && index_of((Setting)i, (unsigned)n) < table[i].count)
            put(s, (Setting)i, (unsigned)n);
        return true;
    }
    if (length > 7 && !strncmp(line, "versus.", 7)) for (unsigned i = 0; i < V_COUNT; i++) {
        if (strlen(versus_key[i]) != length - 7 || strncmp(line + 7, versus_key[i], length - 7)) continue;
        if (value[0] >= '0' && value[0] < '0' + (int)rule_limit((Rule)i) && !value[1])
            s->versus.value[i] = (uint8_t)(value[0] - '0');
        if (!rule_valid(&s->versus)) s->versus.value[V_TIMER] = 2;
        return true;
    }
    if (!strncmp(line, "p2.", 3)) return read_control(&s->second, line + 3, value);
    return read_control(&s->controls, line, value);
}

static bool have(const char *folder, const char *name)
{
    char *path = join_path(folder, name);
    bool found = path && SDL_GetPathInfo(path, NULL);
    SDL_free(path);
    return found;
}

char *data_folder(void)
{
    return SDL_GetPrefPath(NULL, "AbsoluteZero");
}

/* The development builds kept their files in a folder named Aurora, inside
 * the one used now. It is only ever read. */
bool adopt_save(const char *folder)
{
    if (!folder || have(folder, "settings.ini") || have(folder, "campaign.sav") || !have(folder, "Aurora")) return true;
    char *old = join_path(folder, "Aurora"), *from = join_path(folder, "Aurora/campaign.sav"), *to = join_path(folder, "campaign.sav");
    int count = 0;
    size_t size;
    /* A folder that can't be listed is a failure, not an empty one. */
    char **names = old ? SDL_GlobDirectory(old, "campaign.sav", 0, &count) : NULL;
    bool ok = names && from && to;
    if (ok && count) {
        void *data = SDL_LoadFile(from, &size);
        ok = data && replace_file(to, data, size);
        SDL_free(data);
    }
    SDL_free(names);
    SDL_free(old);
    SDL_free(from);
    SDL_free(to);
    return ok;
}

bool profile_adopt(Profile *p)
{
    p->pending = !adopt_save(p->folder);
    if (p->pending) SDL_Log("The earlier saves weren't copied: %s", SDL_GetError());
    return !p->pending;
}

/* The 8-byte preferences of the development builds. */
static void read_legacy(Profile *p)
{
    char *path = join_path(p->folder, "Aurora/settings.dat");
    size_t size = 0;
    unsigned char *b = path ? SDL_LoadFile(path, &size) : NULL;
    if (b && size == 8 && !memcmp(b, "AUR1", 4) && b[4] < COUNT(caps) && b[5] < 2 && b[6] < 2 && b[7] < 2) {
        p->prefs.cap = caps[b[4]];
        p->prefs.blend = b[6] != 0;
        p->prefs.fullscreen = b[7] != 0;
    }
    SDL_free(b);
    SDL_free(path);
}

static bool read_line(Profile *p, const char *line)
{
    if (strncmp(line, "rom=", 4)) return setting_read(&p->prefs, line);
    SDL_free(p->rom);
    p->rom = line[4] ? SDL_strdup(line + 4) : NULL;
    return true;
}

void profile_open(Profile *p, char *folder)
{
    *p = (Profile){0};
    p->prefs = defaults();
    p->prefs.overlay = false;
    p->folder = folder;
    profile_adopt(p);
    char *path = folder ? join_path(folder, "settings.ini") : NULL;
    char *text = path ? SDL_LoadFile(path, NULL) : NULL;
    SDL_free(path);
    if (!text) {
        if (folder) read_legacy(p);
        return;
    }
    char *rest = text, *line;
    bool lettered = false;
    while ((line = SDL_strtok_r(rest, "\r\n", &rest)) != NULL) {
        lettered = lettered || !strncmp(line, "text=", 5);
        if (*line == '#' || read_line(p, line)) continue;
        char *more = NULL;
        if (SDL_asprintf(&more, "%s%s\n", p->extra ? p->extra : "", line) < 0) continue;
        SDL_free(p->extra);
        p->extra = more;
    }
    SDL_free(text);
    /* Keep old custom bindings if the new defaults were in use. */
    Controls *keys = &p->prefs.controls;
    for (int added = BIND_REPLAY; added <= BIND_RESET; ++added) for (int i = 0; i < added; ++i) {
        if (keys->key[i] == keys->key[added]) keys->key[added] = SDL_SCANCODE_UNKNOWN;
        if (keys->pad[i] == keys->pad[added]) keys->pad[added] = PAD_NONE;
    }
    /* Files from before this setting: the original picture stays one. */
    if (!lettered) {
        Settings original = p->prefs;
        original.text = 0;
        if (!picture_of(&original)) p->prefs.text = 0;
    }
}

bool profile_save(const Profile *p)
{
    if (!p->folder) return SDL_SetError("No folder for settings");
    /* This file also marks the copy as finished. */
    if (p->pending) return SDL_SetError("The earlier saves have to be copied first");
    char *path = join_path(p->folder, "settings.ini");
    SDL_IOStream *text = SDL_IOFromDynamicMem();
    bool ok = path && text && SDL_IOprintf(text, "# Absolute Zero settings\n");
    for (int i = 0; i < SETTING_COUNT; ++i)
        if (table[i].key) ok = ok && SDL_IOprintf(text, "%s=%u\n", table[i].key, value_of(&p->prefs, (Setting)i));
    for (unsigned i = 0; i < V_COUNT; i++)
        ok = ok && SDL_IOprintf(text, "versus.%s=%u\n", versus_key[i], (unsigned)p->prefs.versus.value[i]);
    for (int side = 0; side < 2; side++) for (int i = 0; i < BIND_COUNT; ++i) {
        const Controls *c = side ? &p->prefs.second : &p->prefs.controls;
        const char *prefix = side ? "p2." : "";
        const char *key = bind_key((Bind)i);
        ok = ok && SDL_IOprintf(text, "%skey.%s=%s\n", prefix, key, c->key[i] ? SDL_GetScancodeName(c->key[i]) : "none") &&
             SDL_IOprintf(text, "%spad.%s=%s\n", prefix, key, pad_token(c->pad[i]));
    }
    ok = ok && SDL_IOprintf(text, "rom=%s\n%s", p->rom ? p->rom : "", p->extra ? p->extra : "");
    if (ok) {
        const void *bytes = SDL_GetPointerProperty(SDL_GetIOProperties(text), SDL_PROP_IOSTREAM_DYNAMIC_MEMORY_POINTER, NULL);
        ok = bytes && replace_file(path, bytes, (size_t)SDL_TellIO(text));
    }
    if (text) SDL_CloseIO(text);
    SDL_free(path);
    return ok;
}

bool profile_remember(Profile *p, const char *rom)
{
    if (p->rom && !strcmp(p->rom, rom)) return true;
    /* One line per setting. Such a path still plays, it just isn't kept. */
    char *copy = strpbrk(rom, "\r\n") ? NULL : SDL_strdup(rom);
    SDL_free(p->rom);
    p->rom = copy;
    return copy && profile_save(p);
}

void profile_close(Profile *p)
{
    SDL_free(p->rom);
    SDL_free(p->extra);
    SDL_free(p->folder);
    *p = (Profile){0};
}

Shape picture_shape(const Settings *s, float window_width, float window_height)
{
    enum { WIDEST = 8 }; /* thirds of the height. Beyond that enemies would come out of nowhere */
    float ratio = s->aspect == ASPECT_ORIGINAL ? 4 / 3.f : 16 / 9.f;
    if (s->aspect == ASPECT_WINDOW) ratio = SDL_clamp(window_width / window_height, 4 / 3.f, WIDEST / 3.f);
    Shape p = {.height = SDL_min(window_height, window_width / ratio)};
    p.width = p.height * ratio;
    p.left = (window_width - p.width) / 2;
    p.top = (window_height - p.height) / 2;
    p.reach = 120 * ratio;
    return p;
}
