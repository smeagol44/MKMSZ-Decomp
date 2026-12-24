#ifndef AZ_CHOICES_H
#define AZ_CHOICES_H
/* What a player can choose for a run and beside it, one row of a table each:
 * the menu, the files and the game all go by it. Values are small numbers;
 * the seed is text. */
#include "run.h"

typedef enum {
    /* Of a run. They stay as they are once it has begun. */
    CHOICE_DIFFICULTY, CHOICE_LIVES, CHOICE_CONTINUES, CHOICE_HEALTH,
    CHOICE_POWERS, CHOICE_ORDER, CHOICE_CLEARS, CHOICE_ENEMIES, CHOICE_REQUIRED, CHOICE_COMPLETE,
    CHOICE_ALL_KEYS, CHOICE_ALL_POWERS,
    RUN_CHOICES,
    /* At any time, from the next stage on. */
    CHOICE_FIGHTER = RUN_CHOICES, CHOICE_OUTFIT, CHOICE_HUE,
    CHOICE_TURN, CHOICE_ATTACK, CHOICE_SPECIALS, CHOICE_JUMP, CHOICE_RUN,
    CHOICE_MAP, CHOICE_NEWS, CHOICE_TOASTY, CHOICE_AFTER, CHOICE_STORY,
    CHOICE_COUNT
} Choice;
enum { FIGHTERS = 5, OUTFIT_OWN = 0, OUTFIT_SEED = 8, OUTFIT_RAINBOW, OUTFIT_HUE, SEED_TEXT = 24 };
typedef struct {
    int value[CHOICE_COUNT];
    char seed[SEED_TEXT + 1]; /* as typed */
} Choices;

typedef struct {
    const char *key, *label, *note, *section; /* section: above the first row of one */
    int low, high, normal;
    const char *const *names; /* NULL: the number itself */
} ChoiceInfo;
extern const ChoiceInfo choice_info[CHOICE_COUNT];

void choices_default(Choices *c);
/* direction 0 goes on to the next value and around. */
void choice_step(Choices *c, Choice which, int direction);
void choice_text(const Choices *c, Choice which, char *text, size_t size);
/* False while another choice rules it out. It then has its first value. */
bool choice_open(const Choices *c, Choice which);
void choices_run(const Choices *c, RunOptions *options);
void choices_extras(const Choices *c, Extras *extras);

/* Text files of key=value lines. A run's file holds its own choices and the
 * progress; unknown keys are skipped and damaged values refuse the file. */
size_t choices_write(const Choices *c, int from, int to, char *text, size_t size);
bool choices_read(Choices *c, int from, int to, const char *text);
size_t run_write(const Choices *c, const Progress *run, char *text, size_t size);
bool run_read(Choices *c, Progress *run, const char *text);
#endif
