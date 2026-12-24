#include "settings.h"
#include <string.h>

static const unsigned caps[] = {30, 60, 90, 120, 144, 165, 240, 360, 0};
static const char *const switches[] = {"Off", "On"};
static const char *const levels[] = {"Very easy", "Easy", "Medium", "Hard", "Very hard"};

/* A setting is an index into its choices, in the file as on screen. The
 * frame rate and the volume store the number itself. */
static const struct {
    const char *key, *label, *note;
    unsigned count;
    bool wraps;
} table[SETTING_COUNT] = {
    {"fullscreen", "Fullscreen", "F11 switches at any time", 2, true},
    {"frame_rate", "Frame rate", "Game speed stays the same at any rate", SDL_arraysize(caps), false},
    {"smooth_motion", "Smooth motion", "Blends the original 30 steps per second", 2, true},
    {"volume", "Volume", "Music and effects", 11, false},
    {"difficulty", "Difficulty", "For new games. A saved game keeps its own", SDL_arraysize(levels), false},
};

Settings defaults(void)
{
    Settings s = {120, true, true, false, 100, 2};
    return s;
}

static unsigned cap_index(unsigned cap)
{
    unsigned i = 0;
    while (i < SDL_arraysize(caps) && caps[i] != cap) ++i;
    return i;
}

unsigned next_cap(unsigned cap)
{
    unsigned i = cap_index(cap);
    return i < SDL_arraysize(caps) ? caps[(i + 1) % SDL_arraysize(caps)] : 120;
}

bool parse_cap(const char *text, unsigned *value)
{
    for (size_t i = 0; i < SDL_arraysize(caps); ++i) {
        char token[8];
        SDL_snprintf(token, sizeof token, "%u", caps[i]);
        if (!SDL_strcmp(token, text)) {
            *value = caps[i];
            return true;
        }
    }
    return false;
}

static unsigned get(const Settings *s, Setting which)
{
    switch (which) {
    case SETTING_FULLSCREEN: return s->fullscreen;
    case SETTING_FRAME_RATE: return cap_index(s->cap);
    case SETTING_SMOOTH_MOTION: return s->blend;
    case SETTING_VOLUME: return s->volume / 10;
    default: return s->difficulty;
    }
}

static void put(Settings *s, Setting which, unsigned value)
{
    switch (which) {
    case SETTING_FULLSCREEN: s->fullscreen = value != 0; break;
    case SETTING_FRAME_RATE: s->cap = caps[value]; break;
    case SETTING_SMOOTH_MOTION: s->blend = value != 0; break;
    case SETTING_VOLUME: s->volume = value * 10; break;
    default: s->difficulty = value; break;
    }
}

const char *setting_label(Setting which)
{
    return table[which].label;
}

const char *setting_note(Setting which)
{
    return table[which].note;
}

void setting_text(const Settings *s, Setting which, char *text, size_t size)
{
    switch (which) {
    case SETTING_FRAME_RATE:
        if (s->cap) SDL_snprintf(text, size, "%u FPS", s->cap);
        else SDL_strlcpy(text, "Unlimited", size);
        break;
    case SETTING_VOLUME: SDL_snprintf(text, size, "%u%%", s->volume); break;
    case SETTING_DIFFICULTY: SDL_strlcpy(text, levels[s->difficulty], size); break;
    default: SDL_strlcpy(text, switches[get(s, which)], size); break;
    }
}

void setting_step(Settings *s, Setting which, int direction)
{
    int count = (int)table[which].count, value = (int)get(s, which) + (direction ? direction : 1);
    if (table[which].wraps || !direction) value = (value + count) % count;
    put(s, which, (unsigned)SDL_clamp(value, 0, count - 1));
}

void setting_copy(Settings *to, const Settings *from, Setting which)
{
    put(to, which, get(from, which));
}

static char *join(const char *folder, const char *name)
{
    char *path = NULL;
    return SDL_asprintf(&path, "%s%s", folder, name) < 0 ? NULL : path;
}

/* Replace the file in one step. A failed write leaves the old one alone. */
static bool replace_file(const char *path, const void *data, size_t size)
{
    char *pending = join(path, ".tmp");
    if (!pending) return false;
    bool ok = SDL_SaveFile(pending, data, size) && SDL_RenamePath(pending, path);
    if (!ok) {
        /* Keep the reason, not what the clean-up says. */
        char why[256];
        SDL_strlcpy(why, SDL_GetError(), sizeof why);
        SDL_RemovePath(pending);
        SDL_SetError("%s", why);
    }
    SDL_free(pending);
    return ok;
}

static bool have(const char *folder, const char *name)
{
    char *path = join(folder, name);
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
    char *old = join(folder, "Aurora"), *from = join(folder, "Aurora/campaign.sav"), *to = join(folder, "campaign.sav");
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
    char *path = join(p->folder, "Aurora/settings.dat");
    size_t size = 0;
    unsigned char *b = path ? SDL_LoadFile(path, &size) : NULL;
    if (b && size == 8 && !memcmp(b, "AUR1", 4) && b[4] < SDL_arraysize(caps) && b[5] < 2 && b[6] < 2 && b[7] < 2) {
        p->prefs.cap = caps[b[4]];
        p->prefs.blend = b[6] != 0;
        p->prefs.fullscreen = b[7] != 0;
    }
    SDL_free(b);
    SDL_free(path);
}

static bool read_line(Profile *p, char *line)
{
    char *value = strchr(line, '=');
    if (!value) return false;
    size_t length = (size_t)(value++ - line);
    if (length == 3 && !strncmp(line, "rom", 3)) {
        SDL_free(p->rom);
        p->rom = *value ? SDL_strdup(value) : NULL;
        return true;
    }
    for (int i = 0; i < SETTING_COUNT; ++i) {
        if (strlen(table[i].key) != length || strncmp(line, table[i].key, length)) continue;
        char *end;
        unsigned long n = SDL_strtoul(value, &end, 10);
        if (end == value || *end || n > 1000) return true;
        unsigned index = (unsigned)n;
        if (i == SETTING_FRAME_RATE) index = cap_index(index);
        if (i == SETTING_VOLUME) index /= 10;
        /* A damaged value costs that one setting its default. */
        if (index < table[i].count) put(&p->prefs, (Setting)i, index);
        return true;
    }
    return false;
}

void profile_open(Profile *p, char *folder)
{
    *p = (Profile){0};
    p->prefs = defaults();
    p->prefs.overlay = false;
    p->folder = folder;
    profile_adopt(p);
    char *path = folder ? join(folder, "settings.ini") : NULL;
    char *text = path ? SDL_LoadFile(path, NULL) : NULL;
    SDL_free(path);
    if (!text) {
        if (folder) read_legacy(p);
        return;
    }
    char *rest = text, *line;
    while ((line = SDL_strtok_r(rest, "\r\n", &rest)) != NULL) {
        if (*line == '#' || read_line(p, line)) continue;
        char *more = NULL;
        if (SDL_asprintf(&more, "%s%s\n", p->extra ? p->extra : "", line) < 0) continue;
        SDL_free(p->extra);
        p->extra = more;
    }
    SDL_free(text);
}

bool profile_save(const Profile *p)
{
    if (!p->folder) return SDL_SetError("No folder for settings");
    /* This file also marks the copy as finished. */
    if (p->pending) return SDL_SetError("The earlier saves have to be copied first");
    char *path = join(p->folder, "settings.ini"), *text = NULL;
    const Settings *s = &p->prefs;
    int size = SDL_asprintf(&text,
                            "# Absolute Zero settings\n%s=%u\n%s=%u\n%s=%u\n%s=%u\n%s=%u\nrom=%s\n%s",
                            table[SETTING_FULLSCREEN].key, s->fullscreen, table[SETTING_FRAME_RATE].key, s->cap,
                            table[SETTING_SMOOTH_MOTION].key, s->blend, table[SETTING_VOLUME].key, s->volume,
                            table[SETTING_DIFFICULTY].key, s->difficulty, p->rom ? p->rom : "",
                            p->extra ? p->extra : "");
    bool ok = path && size >= 0 && replace_file(path, text, (size_t)size);
    SDL_free(text);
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
