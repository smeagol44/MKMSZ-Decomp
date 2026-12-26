#ifndef AZ_SETTINGS_H
#define AZ_SETTINGS_H
#include "controls.h"
#include "arena.h"

/* Whatever the player can set. Each unsigned holds the value itself, as in
 * the file: percent, frames per second, or the number of a choice below. */
typedef struct {
    unsigned fullscreen, aspect, hud, resolution, scaling, filter, samples, text, cap, sync, blend;
    unsigned volume, music, effects, mono, background_sound;
    unsigned stick, rumble;
    unsigned difficulty, background_pause;
    Controls controls, second;
    Ruleset versus;
    bool overlay; /* diagnostics, never saved */
} Settings;

enum { ASPECT_ORIGINAL, ASPECT_WIDE, ASPECT_WINDOW };
enum { HUD_CENTER, HUD_EDGES };
/* In the order of SceneFilter and SceneScaling of byward/scene.h. */
enum { FILTER_ORIGINAL, FILTER_SHARP, FILTER_SMOOTH, FILTER_PIXELS };
enum { SCALING_PIXELS, SCALING_SMOOTH, SCALING_SHARP };
/* The words of the game are in the order of TextLook of letters.h. */
enum { PICTURE_ORIGINAL, PICTURE_ENHANCED, PICTURE_CUSTOM };

/* One description per setting. The menus, before and during a game, and the
 * settings file all go through these functions, so a new option is a member
 * above, a name here and a row in settings.c. */
typedef enum {
    SETTING_PICTURE, /* several of those below at once, not saved itself */
    SETTING_FULLSCREEN,
    SETTING_ASPECT,
    SETTING_HUD,
    SETTING_RESOLUTION,
    SETTING_SCALING,
    SETTING_FILTER,
    SETTING_SAMPLES,
    SETTING_TEXT,
    SETTING_FRAME_RATE,
    SETTING_SYNC,
    SETTING_SMOOTH_MOTION,
    SETTING_VOLUME,
    SETTING_MUSIC,
    SETTING_EFFECTS,
    SETTING_SPEAKERS,
    SETTING_BACKGROUND_SOUND,
    SETTING_STICK,
    SETTING_RUMBLE,
    SETTING_DIFFICULTY,
    SETTING_BACKGROUND_PAUSE,
    SETTING_COUNT
} Setting;
/* The pages of Options. PAGE_COUNT stands for none of them: the difficulty
 * belongs to the story, whose own Settings show it. */
typedef enum { PAGE_VIDEO, PAGE_AUDIO, PAGE_CONTROLS, PAGE_GAME, PAGE_COUNT } Page;

#ifdef __cplusplus
extern "C" {
#endif
Settings defaults(void);
bool parse_cap(const char *text, unsigned *value);
unsigned next_cap(unsigned cap);
const char *setting_label(Setting which);
Page setting_page(Setting which);
const char *setting_note(const Settings *s, Setting which);
void setting_text(const Settings *s, Setting which, char *text, size_t size);
/* direction is -1 or 1, or 0 for the next choice and back to the first. */
void setting_step(Settings *s, Setting which, int direction);
void setting_copy(Settings *to, const Settings *from, Setting which);
bool setting_equal(const Settings *a, const Settings *b, Setting which);
/* "key=value" as in the file. False if there is no such key. A value out of
 * range changes nothing. */
bool setting_read(Settings *s, const char *line);

/* The part of a window that shows the game, in the window's own units, and
 * how far it reaches to both sides of the middle where the original reaches
 * 160 and its height is 240. */
typedef struct {
    float left, top, width, height, reach;
} Shape;
Shape picture_shape(const Settings *s, float window_width, float window_height);

/* The interactive application's state between launches. */
typedef struct {
    Settings prefs;
    char *rom;                     /* last accepted image, or NULL */
    char *extra;                   /* lines written by a newer version */
    char *folder;                  /* ends in a separator, or NULL */
    bool pending;                  /* earlier saves exist but weren't copied */
} Profile;

/* The one folder for saves and settings, to be released with SDL_free. */
char *data_folder(void);
/* Copy the campaign save of the development builds into folder, once. Their
 * own files are never written. False means that saves exist but could not be
 * copied: then no game may start, or a new save would hide the earlier ones. */
bool adopt_save(const char *folder);
void profile_open(Profile *p, char *folder);
bool profile_adopt(Profile *p);     /* try a pending copy again */
bool profile_save(const Profile *p);
bool profile_remember(Profile *p, const char *rom);
void profile_close(Profile *p);
#ifdef __cplusplus
}
#endif
#endif
