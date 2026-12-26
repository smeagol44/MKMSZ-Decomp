#ifndef AZ_PLAYER_YAML_H
#define AZ_PLAYER_YAML_H
#include <stdbool.h>
#include <stddef.h>

/* A player file has no session, address, password, or gameplay state. */
typedef enum {
    Y_NAME, Y_DESCRIPTION, Y_GOAL, Y_REQUIRED, Y_ACCESS, Y_STAGES, Y_POWERS, Y_ORDER, Y_ENEMIES,
    Y_DIFFICULTY, Y_LIVES, Y_CONTINUES, Y_HEALTH, Y_CHANCE, Y_REVERSED, Y_DRAIN, Y_ICE,
    Y_LINK, Y_AMNESTY, Y_BALANCE, Y_REACH, Y_LOCAL, Y_REMOTE, Y_START, Y_POOL, Y_HINTS,
    Y_LOC_HINTS, Y_EXCLUDE, Y_PRIORITY, Y_LINKS, Y_PLANDO, Y_COUNT
} PlayerField;
enum { PLAYER_LINE = 4096, PLAYER_FILE = 65536, PLAYER_ERROR = 192, PLAYER_PRESETS = 4 };
typedef struct PlayerSheet PlayerSheet;
typedef struct {
    const char *key, *title, *help;
    int low, high;
    const char *choices[6];
    const char *initial;
} PlayerOption;

#ifdef __cplusplus
extern "C" {
#endif

PlayerSheet *sheet_new(void);
void sheet_delete(PlayerSheet *s);
const PlayerOption *sheet_option(int field);
const char *sheet_value(const PlayerSheet *s, int field);
const char *sheet_preset_name(int preset);
void sheet_preset(PlayerSheet *s, int preset);
void sheet_step(PlayerSheet *s, int field, int direction);
bool sheet_set(PlayerSheet *s, int field, const char *value, char error[PLAYER_ERROR]);
bool sheet_import(PlayerSheet *s, const char *data, size_t bytes, char error[PLAYER_ERROR]);
bool sheet_export(const PlayerSheet *s, char out[PLAYER_FILE], char error[PLAYER_ERROR]);
/* A set, counter or list is edited in compact YAML. */
bool sheet_structured(int field);

#ifdef __cplusplus
}
#endif
#endif
