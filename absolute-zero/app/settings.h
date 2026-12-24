#ifndef AZ_SETTINGS_H
#define AZ_SETTINGS_H
#include <SDL3/SDL.h>

typedef struct {
    unsigned cap;                  /* 0 = uncapped */
    bool overlay, blend, fullscreen;
    unsigned volume, difficulty;   /* percent, 0 to 4 */
} Settings;

/* One description per player-facing setting. The main menu, the pause menu
 * and the settings file all go through these functions, so a new option is
 * one row in settings.c. Diagnostics (Settings.overlay) are never saved. */
typedef enum {
    SETTING_FULLSCREEN,
    SETTING_FRAME_RATE,
    SETTING_SMOOTH_MOTION,
    SETTING_VOLUME,
    SETTING_DIFFICULTY,
    SETTING_COUNT
} Setting;

Settings defaults(void);
bool parse_cap(const char *text, unsigned *value);
unsigned next_cap(unsigned cap);
const char *setting_label(Setting which);
#ifdef __cplusplus
extern "C"
#endif
const char *setting_note(Setting which);
void setting_text(const Settings *s, Setting which, char *text, size_t size);
/* direction is -1 or 1, or 0 for the next choice and back to the first. */
void setting_step(Settings *s, Setting which, int direction);
void setting_copy(Settings *to, const Settings *from, Setting which);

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
#endif
