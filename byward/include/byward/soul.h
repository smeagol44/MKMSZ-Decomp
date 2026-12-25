#ifndef BYWARD_SOUL_H
#define BYWARD_SOUL_H
/* SOUL, the Scriptable Object & Unit Loader: characters as data.
 *
 * A package is a folder, or the same folder as a ZIP file with the ending
 * .soul. This part opens and checks packages, reads the pictures and sounds
 * in them, and binds their JSON definitions to a vocabulary that the game
 * supplies. What a definition means is the game's business: Byward knows
 * neither its moves nor its limits. docs/soul.md describes the format. */
#include <byward/json.h>
#include <stdint.h>

/* ---- Files and folders --------------------------------------------------- */

/* Paths are UTF-8 on every system. */
uint8_t *soul_load(const char *path, size_t most, size_t *size); /* free() it */
bool soul_save(const char *path, const void *data, size_t size);
bool soul_folder(const char *path); /* make it, and the folders above */
/* Every file below a folder, by its path from there with / between parts.
 * False if it can't be read. `visit` may be NULL. */
typedef void (*SoulVisit)(void *context, const char *name, bool folder);
bool soul_list(const char *path, bool deep, SoulVisit visit, void *context);
/* A package: a folder with everything in it, or one file with the ending
 * .soul. Refuses a folder without a manifest. */
bool soul_remove(const char *path);
bool soul_rename(const char *from, const char *to);

/* ---- Packages ------------------------------------------------------------ */

enum { SOUL_FORMAT = 1, SOUL_FILES = 4096, SOUL_LARGEST = 16 << 20, SOUL_MOST = 128 << 20, SOUL_ID = 40, SOUL_REASON = 200 };
#define SOUL_MANIFEST "soul.json"
#define SOUL_ENDING ".soul"
typedef struct {
    char id[SOUL_ID], name[SOUL_ID], game[SOUL_ID];
    int format, revision; /* the format's, and the character's own */
    char path[1024];
    JsonFile manifest;
    struct SoulStore *store;
} SoulPackage;

/* Names in a package use a to z, 0 to 9, - and _, so that they are the same
 * on every system. False: `error` says why, and nothing has to be closed. */
bool soul_open(SoulPackage *package, const char *path, char error[SOUL_REASON]);
void soul_close(SoulPackage *package);
/* NULL and a reason if it isn't there. One zero follows the data. free(). */
uint8_t *soul_read(const SoulPackage *package, const char *name, size_t *size, char error[SOUL_REASON]);
unsigned soul_count(const SoulPackage *package);
const char *soul_name(const SoulPackage *package, unsigned index); /* sorted */
/* A number for all names and contents except the file `but` (or NULL), the
 * same for a folder and for one file. 0 if something can't be read. It finds
 * changes that somebody made. It doesn't prove who made a package. */
uint64_t soul_digest(const SoulPackage *package, const char *but);
/* The same package as one file. */
bool soul_pack(const SoulPackage *package, const char *path, char error[SOUL_REASON]);

/* The packages in a folder, sorted by name, one for each id: a folder counts
 * before a file. Those that can't be opened are listed with their reason. */
typedef struct {
    char id[SOUL_ID], name[SOUL_ID], game[SOUL_ID], path[1024], error[SOUL_REASON];
} SoulEntry;
SoulEntry *soul_scan(const char *folder, unsigned *count); /* free() it */

/* ---- Pictures and sounds ------------------------------------------------- */

enum { SOUL_WIDEST = 1024 };
typedef struct {
    int width, height, colors; /* colors: 0 for four bytes for each pixel */
    uint8_t *pixels;           /* RGBA, or numbers of colors; free() */
    uint8_t palette[256][4];
} SoulPicture;
bool soul_png_read(const uint8_t *data, size_t size, SoulPicture *out, char error[SOUL_REASON]);
uint8_t *soul_png_write(const SoulPicture *picture, size_t *size);
typedef struct {
    int rate, count;
    int16_t *samples; /* one channel; free() */
    int loop, loop_end; /* loop: the first repeated sample, or -1 */
} SoulSound;
bool soul_wav_read(const uint8_t *data, size_t size, SoulSound *out, char error[SOUL_REASON]);
uint8_t *soul_wav_write(const SoulSound *sound, size_t *size);

/* ---- Definitions --------------------------------------------------------- */

/* A form lists what an object may hold and how it becomes whole numbers. A
 * number counts in units of 1 / scale. */
typedef enum {
    SOUL_NUMBER,
    SOUL_FLAG,   /* true or false */
    SOUL_CHOICE, /* one of `words`, by its place */
    SOUL_NAMED,  /* the name of something in the package, found by the game */
    SOUL_PART,   /* an object of the form `part`: the place of its values */
    SOUL_STEPS,  /* a list of steps: the place of the first; see SoulStep */
    SOUL_PARTS,  /* a list of objects of the form `part`, placed like steps */
    SOUL_MANY,   /* a list of numbers: `count` of them, one value each */
    SOUL_LIST,   /* a list of any length, read with soul_list */
    SOUL_COLOR   /* "#rrggbb" as 0xrrggbb */
} SoulKind;
typedef struct SoulForm SoulForm;
typedef struct {
    const char *name;
    uint8_t kind, place; /* of its value */
    uint8_t needed, count;
    double least, most, scale; /* 0: scale 1 */
    int other;             /* the value when it isn't there; for names, parts, steps and lists SOUL_NONE */
    const char *words;     /* SOUL_CHOICE: "one two three" */
    const SoulForm *part;
    int sort;              /* SOUL_NAMED: which names, for the game */
} SoulField;
struct SoulForm {
    const char *name; /* of a step: its "do" */
    const SoulField *fields;
    unsigned count;
};
enum { SOUL_VALUES = 32, SOUL_NONE = -1 };
/* One step of a move program or one part. A list of steps lies in one piece
 * and ends with `form` SOUL_NONE. */
typedef struct {
    int form;
    int32_t v[SOUL_VALUES];
} SoulStep;

typedef struct {
    const SoulForm *steps; /* everything that a program may do */
    unsigned steps_count;
    /* The number of a named thing, or SOUL_NONE when there is none. */
    int (*find)(void *context, int sort, const char *name);
    void *context;
    SoulStep *step; /* all of the package's, one after the other; free() */
    unsigned count, room;
    char error[SOUL_REASON];
    const char *file; /* for `error` */
} SoulBook;
/* Bind one object. Unknown names in it are errors, so that a spelling
 * mistake doesn't pass in silence. */
bool soul_bind(SoulBook *book, const Json *object, const SoulForm *form, int32_t values[SOUL_VALUES]);
/* The place of a list of steps, or SOUL_NONE with `error` set. */
int soul_steps(SoulBook *book, const Json *list);
/* How many numbers a SOUL_LIST has, and one of them. */
unsigned soul_list_count(const SoulStep *step, int32_t place);
int32_t soul_list_at(const SoulStep *step, int32_t place, unsigned index);
/* Sets `error` with the file and the line. Returns false. */
bool soul_complain(SoulBook *book, const Json *where, const char *format, ...);
/* Reads and parses a JSON file of the package. */
bool soul_json(const SoulPackage *package, const char *name, JsonFile *out, char error[SOUL_REASON]);
/* "#rrggbb" to 0xrrggbb, or -1. */
int32_t soul_color(const char *text);
#endif
