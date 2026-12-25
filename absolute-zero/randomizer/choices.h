#ifndef AZ_CHOICES_H
#define AZ_CHOICES_H
/* What a player can choose for a run, and beside it or for the story, one row of a table each:
 * the menu, the files and the game all go by it. Values are small numbers;
 * the seed is text. */
#include "roster.h"
#include "run.h"

typedef enum {
    /* Of a run. They stay as they are once it has begun. */
    CHOICE_DIFFICULTY, CHOICE_LIVES, CHOICE_CONTINUES, CHOICE_HEALTH,
    CHOICE_POWERS, CHOICE_ORDER, CHOICE_CLEARS, CHOICE_ENEMIES, CHOICE_REQUIRED, CHOICE_COMPLETE,
    CHOICE_ALL_KEYS, CHOICE_ALL_POWERS,
    RUN_CHOICES,
    /* At any time, from the next stage on. */
    CHOICE_FIGHTER = RUN_CHOICES, CHOICE_OUTFIT, CHOICE_HUE, CHOICE_RIVAL,
    CHOICE_TURN, CHOICE_ATTACK, CHOICE_SPECIALS, CHOICE_JUMP, CHOICE_RUN,
    CHOICE_MAP, CHOICE_NEWS, CHOICE_TOASTY, CHOICE_AFTER, CHOICE_STORY, CHOICE_VOICE,
    CHOICE_COUNT
} Choice;
enum { SEED_TEXT = 24 };
typedef struct {
    int value[CHOICE_COUNT];
    char seed[SEED_TEXT + 1]; /* as typed */
    const Roster *roster; /* who can be chosen beside Sub-Zero, or NULL */
    char absent[SOUL_ID]; /* the chosen one while he can't be played, or "" */
} Choices;

typedef struct {
    const char *key, *label, *note, *section; /* section: above the first row of one */
    int low, high, normal;
    const char *const *names; /* NULL: the number itself */
} ChoiceInfo;
extern const ChoiceInfo choice_info[CHOICE_COUNT];

void choices_default(Choices *c); /* without a roster */
/* The story as the cartridge has it: Sub-Zero, his own controls and nothing on
 * top. choices_original tells whether that is still so. */
void choices_plain(Choices *c);
bool choices_original(const Choices *c);
/* The chosen package, or NULL for Sub-Zero and while the chosen one is absent. */
const RosterMember *choices_character(const Choices *c);
/* The package that stands in for Temple's Scorpion, or NULL. */
const RosterMember *choices_rival(const Choices *c);
/* The absent one's name as far as it is known, or NULL. */
const char *choices_absent(const Choices *c);
/* For another roster: the same character. While he isn't in it he is absent,
 * and stays chosen until somebody else is. A rival who is gone isn't missed:
 * Scorpion fights himself again. The old roster is still open. */
void choices_roster(Choices *c, const Roster *roster);
/* direction 0 goes on to the next value and around. */
void choice_step(Choices *c, Choice which, int direction);
void choice_text(const Choices *c, Choice which, char *text, size_t size);
/* False while another choice rules it out. It then has its first value. */
bool choice_open(const Choices *c, Choice which);
void choices_run(const Choices *c, RunOptions *options);
void choices_extras(const Choices *c, Extras *extras);

/* Text files of key=value lines. A run's file holds its own choices and the
 * progress. A character stands there by his id. Unknown keys are skipped and
 * damaged values refuse the file. */
size_t choices_write(const Choices *c, int from, int to, char *text, size_t size);
bool choices_read(Choices *c, int from, int to, const char *text);
size_t run_write(const Choices *c, const Progress *run, char *text, size_t size);
bool run_read(Choices *c, Progress *run, const char *text);
#endif
