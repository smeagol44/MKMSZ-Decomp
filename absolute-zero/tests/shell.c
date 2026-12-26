/* Drives app/shell.c with SDL's own events and a virtual gamepad. The
 * renderer and the game are stand-ins, so no display or image is needed.
 *   shell_test [MKT]  in an empty folder. With the owner's Trilogy image the
 *                     choice of an older version is imported from it, privately. */
#include "extract.h"
#include "rom.h"
#include "save_file.h"
#include "shell.h"
#include "starter.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            fprintf(stderr, "%d %s: %s\n", __LINE__, #x, SDL_GetError());                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

/* What to press, each once the front end has settled on its screen. */
typedef enum { KEY, BUTTON, STICK_DOWN, TRIGGER, DROP, TEXT } Kind;
typedef struct {
    Screen on;
    Kind kind;
    int value;
    const char *file;
} Act;

static Shell shell;
static const Act *script;
static unsigned acts, done, opened, closed, volume;
static bool open_fails, resumed, fault;
static int hard;
static SDL_Joystick *pad;
static char rom_seen[64], folder_seen[64];

struct Play {
    int unused;
};
static Play stand_in;

Play *campaign_open(const char *path, const char *folder, bool replay, bool muted, unsigned number, unsigned retry, unsigned difficulty,
                    bool resume)
{
    (void)replay;
    (void)muted;
    if (number || retry) fault = true;
    SDL_strlcpy(rom_seen, path, sizeof rom_seen);
    SDL_strlcpy(folder_seen, folder, sizeof folder_seen);
    hard = (int)difficulty;
    resumed = resume;
    ++opened;
    return open_fails ? NULL : &stand_in;
}
Play *play_from(const char *path, const char *folder, const PlaySource *source, bool muted)
{
    (void)path;
    (void)folder;
    (void)source;
    (void)muted;
    return NULL;
}
Play *play_training(const char *path, const Roster *roster, bool muted)
{
    (void)path;
    (void)roster;
    (void)muted;
    return &stand_in;
}
const Fighters *play_fighters(const Play *p) { (void)p; return NULL; }
void play_portrait(const char *path, unsigned kind, RosterMember *m) { (void)path; (void)kind; (void)m; }
bool play_versus(Play *p, Ruleset rules, TrainingEdit edit) { (void)p; (void)rules; (void)edit; return true; }
bool play_configure(Play *p, TrainingEdit edit) { (void)p; (void)edit; return true; }
void play_close(Play *p) { closed += p != NULL; }
void play_pause(Play *p, bool pause) { (void)p; (void)pause; }
void play_levels(Play *p, MixerLevels levels) { (void)p; volume = levels.master; }
void draw_frame(Canvas *canvas, const void *frame) { (void)canvas; (void)frame; }
void renderer_event(const SDL_Event *e) { (void)e; }
void renderer_sync(Renderer *r, bool sync) { (void)r; (void)sync; }
char *rom_nearby(void) { return NULL; }
const char *rom_problem(const char *path) { return strstr(path, "good") ? NULL : "Not this one."; }

static void push_key(SDL_Scancode code)
{
    SDL_Event e = {0};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.scancode = code;
    e.key.down = true;
    SDL_PushEvent(&e);
}

/* Called once per frame in place of the GPU. */
Present present(Renderer *r, Picture draw, const void *frame, const char *capture)
{
    const Frame *f = frame;
    if (draw != draw_frame) fault = true;
    static bool pressed;
    static uint64_t still;
    (void)r;
    (void)capture;
    const Front *front = f->front;
    static unsigned frames, waited;
    if (done < acts) waited = 0;
    if (++frames > 6000) { /* since the last step */
        fprintf(stderr, "Stuck on screen %d\n", front->screen);
        exit(1);
    }
    if (pressed) {
        for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; ++i) SDL_SetJoystickVirtualButton(pad, i, false);
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTY, 0);
        SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0);
        pressed = false;
        return PRESENT_OK;
    }
    if (front->leaving || front->checking || front->shown < 1 || front->screen == SCREEN_SPLASH || done == acts) {
        still = SDL_GetTicks();
        /* Out of steps on the first screen: leave the program. */
        if (done == acts && front->screen == SCREEN_ROM) push_key(SDL_SCANCODE_ESCAPE);
        if (done == acts && front->screen == SCREEN_HUB && !front->leaving && ++waited > 40) {
            SDL_Event e = {.type = SDL_EVENT_QUIT};
            SDL_PushEvent(&e);
        }
        return PRESENT_OK;
    }
    if (SDL_GetTicks() - still < 30) return PRESENT_OK;
    const Act *a = &script[done++];
    frames = 0;
    if (front->screen != a->on) {
        fprintf(stderr, "Step %u expected screen %d, found %d\n", done, a->on, front->screen);
        fault = true;
    }
    if (a->kind == KEY) push_key((SDL_Scancode)a->value);
    if (a->kind == BUTTON) SDL_SetJoystickVirtualButton(pad, a->value, true);
    if (a->kind == STICK_DOWN) SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTY, 32000);
    if (a->kind == TRIGGER) SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_JOYSTICK_AXIS_MAX);
    pressed = a->kind == BUTTON || a->kind == STICK_DOWN || a->kind == TRIGGER;
    if (a->kind == DROP) {
        SDL_Event e = {0};
        e.type = SDL_EVENT_DROP_FILE;
        e.drop.data = a->file;
        SDL_PushEvent(&e);
    }
    if (a->kind == TEXT) {
        SDL_Event e = {0};
        e.type = SDL_EVENT_TEXT_INPUT;
        e.text.text = a->file;
        SDL_PushEvent(&e);
    }
    still = SDL_GetTicks();
    return PRESENT_OK;
}

static Play *follow(const Act *acts_now, unsigned count)
{
    script = acts_now;
    acts = count;
    done = 0;
    return shell_menu(&shell);
}
#define FOLLOW(...) follow((const Act[]){__VA_ARGS__}, SDL_arraysize(((const Act[]){__VA_ARGS__})))

#define PRESS(key) {SCREEN_HUB, KEY, SDL_SCANCODE_##key, NULL}

static void launch_in(const char *folder, SDL_Window *window, Options *o)
{
    Profile profile;
    profile_open(&profile, SDL_strdup(folder));
    *o = (Options){0};
    o->prefs = profile.prefs;
    shell_open(&shell, window, NULL, o, &profile);
}

static void launch(SDL_Window *window, Options *o) { launch_in("./", window, o); }

/* Saves of a development build that can't be copied at first. No game may
 * start, and nothing may be written over or beside the originals. */
/* A run from the menus: its seed typed, its file written and read again. The
 * stage itself needs an image, which isn't there. */
static int randomizer(SDL_Window *window)
{
    Options o;
    launch(window, &o);
    CHECK(shell.rom && shell.front.screen == SCREEN_MAIN);
    opened = 0;
    CHECK(!FOLLOW({SCREEN_MAIN, KEY, SDL_SCANCODE_RETURN, NULL}, {SCREEN_PLAY, KEY, SDL_SCANCODE_DOWN, NULL},
                  {SCREEN_PLAY, KEY, SDL_SCANCODE_RETURN, NULL}, PRESS(RETURN), PRESS(DOWN), PRESS(RETURN), {SCREEN_HUB, TEXT, 0, "Kuai Lianx"}, PRESS(SPACE),
                  PRESS(BACKSPACE), {SCREEN_HUB, TEXT, 0, "g"}, PRESS(RETURN), PRESS(UP), PRESS(RETURN)));
    const Hub *h = &shell.desk.hub;
    CHECK(!fault && h->screen == HUB_MAP && h->have_run && !strcmp(h->rules.seed, "Kuai Liang"));
    CHECK(SDL_GetPathInfo("randomizer/run.txt", NULL) && SDL_GetPathInfo("randomizer/extras.txt", NULL));
    char seed[SEED_TEXT + 1];
    SDL_strlcpy(seed, h->rules.seed, sizeof seed);
    CHECK(!SDL_TextInputActive(window));
    shell_close(&shell);

    /* The next launch finds it. Without a readable image the stage says so. */
    launch(window, &o);
    shell_randomizer(&shell);
    CHECK(h->screen == HUB_HOME && h->rows[0].item == ROW_CONTINUE && !strcmp(h->rules.seed, seed));
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(RETURN), PRESS(RIGHT), PRESS(RETURN)));
    CHECK(!fault && !opened && h->screen == HUB_MAP && h->stage == 1 && strstr(h->notice, "can't be opened"));

    /* If the last run can't be kept, or the new one not written, the last one
     * stays, on the disk and in the menus. The same screen tries again. */
    static const char *const blocked[] = {"randomizer/previous-run.txt.tmp", "randomizer/run.txt.tmp"};
    size_t size, copied;
    char *before = SDL_LoadFile("randomizer/run.txt", &size);
    CHECK(before && size);
    for (unsigned i = 0; i < SDL_arraysize(blocked); ++i) {
        char inside[64];
        SDL_snprintf(inside, sizeof inside, "%s/file", blocked[i]);
        CHECK(SDL_CreateDirectory(inside));
        const Progress run = h->run;
        const Choices rules = h->rules;
        const Plan plan = h->plan;
        shell.quit = false;
        if (!i)
            CHECK(!FOLLOW(PRESS(ESCAPE), PRESS(DOWN), PRESS(RETURN), PRESS(DOWN), PRESS(RETURN), {SCREEN_HUB, TEXT, 0, "Bi-Han"},
                          PRESS(RETURN), PRESS(UP), PRESS(RETURN), PRESS(DOWN), PRESS(RETURN)));
        else CHECK(!FOLLOW(PRESS(RETURN)));
        CHECK(!fault && h->screen == HUB_REPLACE && !h->good && strstr(h->notice, "the last one stays"));
        CHECK(h->have_run && !strcmp(h->rules.seed, seed) && !memcmp(&run, &h->run, sizeof run) &&
              !memcmp(&rules, &h->rules, sizeof rules) && !memcmp(&plan, &h->plan, sizeof plan));
        char *now = SDL_LoadFile("randomizer/run.txt", &copied);
        CHECK(now && copied == size && !memcmp(now, before, size));
        SDL_free(now);
        CHECK((SDL_GetPathInfo("randomizer/previous-run.txt", NULL) != 0) == (i != 0));
        CHECK(SDL_RemovePath(inside) && SDL_RemovePath(blocked[i]));
    }
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(RETURN)));
    CHECK(!fault && h->screen == HUB_MAP && !strcmp(h->rules.seed, "Bi-Han"));
    char *kept = SDL_LoadFile("randomizer/previous-run.txt", &copied), *begun = SDL_LoadFile("randomizer/run.txt", NULL);
    CHECK(kept && copied == size && !memcmp(kept, before, size) && begun && strstr(begun, "seed=Bi-Han"));
    SDL_free(kept);
    SDL_free(begun);
    SDL_free(before);
    shell_close(&shell);

    /* A damaged file stays, and a new run keeps a copy. */
    CHECK(SDL_SaveFile("randomizer/run.txt", "version=1\n", 10));
    launch(window, &o);
    shell_randomizer(&shell);
    CHECK(h->screen == HUB_HOME && !h->have_run && strstr(h->notice, "damaged"));
    shell_close(&shell);

    /* The example is written, a dropped package goes into the folder, and a
     * damaged one says why. Both ways to play choose from what is there. */
    launch(window, &o);
    shell.quit = false;
    CHECK(!h->draft.roster->count && shell.front.rows[2].item == ITEM_EXTRAS);
    CHECK(!FOLLOW({SCREEN_MAIN, KEY, SDL_SCANCODE_DOWN, NULL}, {SCREEN_MAIN, KEY, SDL_SCANCODE_DOWN, NULL},
                  {SCREEN_MAIN, KEY, SDL_SCANCODE_RETURN, NULL}, {SCREEN_EXTRAS, KEY, SDL_SCANCODE_RETURN, NULL},
                  PRESS(ESCAPE), {SCREEN_EXTRAS, KEY, SDL_SCANCODE_RETURN, NULL},
                  PRESS(DOWN), PRESS(RETURN), PRESS(DOWN), PRESS(RETURN)));
    CHECK(!fault && hub_manages(h) && h->draft.roster->ready == 1 && h->selected == 1 && h->good);
    CHECK(!h->draft.value[CHOICE_FIGHTER] && choices_original(&h->tale));
    char error[SOUL_REASON];
    CHECK(starter_write("made", "zoe", "Zoe", error) && SDL_SaveFile("wrong.soul", "junk", 4));
    shell.quit = false;
    CHECK(!FOLLOW({SCREEN_HUB, DROP, 0, "wrong.soul"}));
    CHECK(!fault && h->draft.roster->count == 1 && !h->good && *h->notice);
    shell.quit = false;
    CHECK(!FOLLOW({SCREEN_HUB, DROP, 0, "made/zoe"}));
    CHECK(!fault && h->draft.roster->ready == 2 && h->good && SDL_GetPathInfo("characters/zoe.soul", NULL));
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(ESCAPE), PRESS(ESCAPE), {SCREEN_EXTRAS, KEY, SDL_SCANCODE_ESCAPE, NULL},
                  {SCREEN_MAIN, KEY, SDL_SCANCODE_UP, NULL}, {SCREEN_MAIN, KEY, SDL_SCANCODE_UP, NULL},
                  {SCREEN_MAIN, KEY, SDL_SCANCODE_RETURN, NULL}, {SCREEN_PLAY, KEY, SDL_SCANCODE_DOWN, NULL},
                  {SCREEN_PLAY, KEY, SDL_SCANCODE_RETURN, NULL}, PRESS(DOWN), PRESS(RETURN), PRESS(DOWN), PRESS(RETURN),
                  /* The import has its own place. */
                  {SCREEN_HUB, DROP, 0, "good.z64"}));
    CHECK(!fault && h->screen == HUB_ROSTER && !h->story && !strcmp(choices_character(&h->draft)->file.id, "example"));
    CHECK(!h->good && strstr(h->notice, "Extras, S.O.U.L.") && choices_original(&h->tale) && !shell.desk.donor);
    opened = 0;
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(ESCAPE), PRESS(ESCAPE), {SCREEN_PLAY, KEY, SDL_SCANCODE_UP, NULL}, {SCREEN_PLAY, KEY, SDL_SCANCODE_RETURN, NULL},
                  PRESS(DOWN), PRESS(LEFT), PRESS(RIGHT), PRESS(RIGHT), PRESS(UP), PRESS(RETURN)));
    /* With him it isn't the plain campaign, and that needs the image. */
    CHECK(!fault && !opened && h->screen == HUB_TALE && !strcmp(choices_character(&h->tale)->file.id, "zoe"));
    CHECK(!h->good && strstr(h->notice, "can't be read"));
    char *story = SDL_LoadFile("story.txt", NULL);
    CHECK(story && strstr(story, "fighter=zoe\n") && strstr(story, "slot=1\n"));
    SDL_free(story);
    shell_close(&shell);
    CHECK(SDL_SaveFile("characters/example/animations.json", "{}", 2));
    launch(window, &o); /* the chosen one can't be read any more */
    CHECK(h->draft.roster->ready == 1 && h->draft.roster->count == 2 && !h->draft.value[CHOICE_FIGHTER]);
    CHECK(!strcmp(h->draft.absent, "example"));
    CHECK(!strcmp(choices_character(&h->tale)->file.id, "zoe"));
    shell_randomizer(&shell);
    CHECK(strstr(h->notice, "is damaged") && !h->good);

    /* Deleting asks first, with the safe answer in front. The package is
     * somebody's own, so it is kept, and the story goes on with Sub-Zero. */
    desk_enter(&shell.desk, HUB_SOUL);
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(DOWN), PRESS(RETURN), PRESS(DOWN), PRESS(RETURN), PRESS(RETURN), PRESS(RETURN)));
    CHECK(!fault && h->screen == HUB_MEMBER && !strcmp(hub_target(h)->file.id, "zoe") && h->draft.roster->count == 2);
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(RETURN)));
    CHECK(!fault && h->screen == HUB_SURE && strstr(hub_loss(h), "story"));
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(DOWN), PRESS(RETURN)));
    CHECK(!fault && hub_manages(h) && h->draft.roster->count == 1 && h->good && strstr(h->notice, "characters-kept/zoe.soul"));
    CHECK(!SDL_GetPathInfo("characters/zoe.soul", NULL) && SDL_GetPathInfo("characters-kept/zoe.soul", NULL));
    CHECK(!h->tale.value[CHOICE_FIGHTER] && !*h->tale.absent && !strcmp(h->draft.absent, "example"));
    story = SDL_LoadFile("story.txt", NULL);
    CHECK(story && !strstr(story, "zoe"));
    SDL_free(story);
    /* A damaged one can go as well. */
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(UP), PRESS(DOWN), PRESS(RETURN), PRESS(RETURN), PRESS(DOWN), PRESS(RETURN)));
    CHECK(!fault && !h->draft.roster->count && SDL_GetPathInfo("characters-kept/example", NULL) && !*h->draft.absent);
    shell_close(&shell);
    return 0;
}

static bool copy_file(const char *from, const char *to)
{
    size_t size;
    void *data = SDL_LoadFile(from, &size);
    const bool good = data && SDL_SaveFile(to, data, size);
    SDL_free(data);
    return good;
}

/* What a version with four built-in fighters left behind, next to a character
 * that is installed already. `donor` is NULL in CI. */
static int older_choice(SDL_Window *window, const char *donor)
{
    static const char seed[] = "Review First Seed";
    const Hub *h = &shell.desk.hub;
    char text[1200], error[SOUL_REASON];
    Options o;
    CHECK(SDL_CreateDirectory("older/randomizer") && starter_write("older/characters", "example", "Example", error));
    SDL_snprintf(text, sizeof text, "fighter=4\nmap=0\nseed=%s\ndonor=%s\n", seed, donor ? donor : "gone.z64");
    CHECK(SDL_SaveFile("older/randomizer/extras.txt", text, strlen(text)));
    CHECK(copy_file("randomizer/previous-run.txt", "older/randomizer/run.txt"));
    char *run = SDL_LoadFile("older/randomizer/run.txt", NULL);
    launch_in("older/", window, &o);
    shell.rom = SDL_strdup("good.z64");
    shell_randomizer(&shell);
    unsigned fighters = 0;
    if (donor) while (extract_id(fighters)) ++fighters;
    CHECK(run && h->have_run && !strcmp(h->draft.seed, seed) && h->draft.roster->count == 1 + fighters);
    if (donor) {
        CHECK(h->installed && !*h->draft.absent && choices_character(&h->draft) &&
              !strcmp(choices_character(&h->draft)->file.id, "cyber-smoke") && !*h->notice);
        shell_close(&shell);
        /* The old numeric choice must survive when the donor goes away. */
        SDL_snprintf(text, sizeof text, "fighter=4\nmap=0\nseed=%s\ndonor=gone.z64\n", seed);
        CHECK(SDL_SaveFile("older/randomizer/extras.txt", text, strlen(text)));
        launch_in("older/", window, &o);
        shell.rom = SDL_strdup("good.z64");
        shell_randomizer(&shell);
        CHECK(h->installed && h->have_run && !strcmp(h->draft.seed, seed) &&
              h->draft.roster->ready == 1 + fighters && !*h->draft.absent && choices_character(&h->draft) &&
              !strcmp(choices_character(&h->draft)->file.id, "cyber-smoke") && !*h->notice);
        shell_close(&shell);
        SDL_free(run);
        return 0;
    }
    /* He stays chosen, the reason is on the screen, and nobody plays in his place. */
    CHECK(!strcmp(h->draft.absent, "cyber-smoke") && strstr(h->notice, "Cyber Smoke isn't installed") && !h->good);
    opened = 0;
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(RETURN), PRESS(RIGHT), PRESS(RETURN)));
    CHECK(!fault && !opened && h->screen == HUB_MAP && strstr(h->notice, "Cyber Smoke isn't installed"));
    /* Another extra changes and is written. */
    shell.quit = false;
    CHECK(!FOLLOW(PRESS(DOWN), PRESS(DOWN), PRESS(RIGHT), PRESS(RETURN), PRESS(DOWN), PRESS(RIGHT)));
    CHECK(!fault && h->screen == HUB_SETTINGS && h->draft.value[CHOICE_OUTFIT] == 1 && !h->draft.value[CHOICE_MAP]);
    shell_close(&shell);
    char *extras = SDL_LoadFile("older/randomizer/extras.txt", NULL), *after = SDL_LoadFile("older/randomizer/run.txt", NULL);
    CHECK(extras && strstr(extras, "fighter=cyber-smoke\n") && strstr(extras, "donor=gone.z64\n") && strstr(extras, seed));
    CHECK(after && !strcmp(run, after));
    SDL_free(extras);
    SDL_free(after);
    SDL_free(run);
    /* He is back as soon as his package is. */
    CHECK(starter_write("older/characters", "cyber-smoke", "Cyber Smoke", error));
    launch_in("older/", window, &o);
    shell.rom = SDL_strdup("good.z64");
    shell_randomizer(&shell);
    CHECK(!*h->draft.absent && !strcmp(choices_character(&h->draft)->file.id, "cyber-smoke") && !*h->notice);
    shell_close(&shell);
    return 0;
}

/* One record, of this stage. */
static void make_save(uint8_t save[SAVE_SIZE], uint8_t stage)
{
    memset(save, 0, SAVE_SIZE);
    for (int i = 1; i < 14; ++i) save[4 + 4 * i + 3] = 1;
    save[0x5c + 3] = 1;
    save[0x60 + 3] = stage;
}

/* An older version had a second story, in the Randomizer's menu and with its
 * extras. Both saves stay where they are and can be continued as they were. */
static int second_story(SDL_Window *window)
{
    static const char extras[] = "fighter=example\nturn=1\nmap=0\n", other[] = "fighter=sub-zero\nturn=0\nmap=1\n", plain[] = "fighter=sub-zero\n";
    static uint8_t second[SAVE_SIZE], first[SAVE_SIZE];
    const Hub *h = &shell.desk.hub;
    char error[SOUL_REASON];
    Options o;
    make_save(second, 5);
    make_save(first, 1);
#define AS_IT_WAS(c) (choices_character(c) && !strcmp(choices_character(c)->file.id, "example") && (c)->value[CHOICE_TURN] && \
                      (c)->value[CHOICE_NEWS] && !(c)->value[CHOICE_MAP])
    /* Only that one: the story goes on with it. */
    CHECK(starter_write("two/characters", "example", "Example", error) && SDL_CreateDirectory("two/randomizer"));
    CHECK(SDL_SaveFile("two/randomizer/campaign.sav", second, SAVE_SIZE) && SDL_SaveFile("two/randomizer/extras.txt", extras, sizeof extras - 1));
    launch_in("two/", window, &o);
    CHECK(h->slot == 1 && !strcmp(h->saved[1], "Fire") && AS_IT_WAS(&h->tale) && choices_original(&h->parked));
    shell_close(&shell);

    /* Both: the main one comes first and stays the original game. */
    CHECK(starter_write("both/characters", "example", "Example", error) && SDL_CreateDirectory("both/randomizer"));
    CHECK(SDL_SaveFile("both/campaign.sav", first, SAVE_SIZE) && SDL_SaveFile("both/randomizer/campaign.sav", second, SAVE_SIZE));
    CHECK(SDL_SaveFile("both/randomizer/extras.txt", extras, sizeof extras - 1));
    launch_in("both/", window, &o);
    CHECK(!h->slot && !strcmp(h->saved[0], "Wind") && choices_original(&h->tale) && AS_IT_WAS(&h->draft) && AS_IT_WAS(&h->parked));
    shell_close(&shell);
    /* The Randomizer's choices change before the other slot is ever used. */
    CHECK(SDL_SaveFile("both/randomizer/extras.txt", other, sizeof other - 1));
    launch_in("both/", window, &o);
    CHECK(!h->slot && choices_original(&h->tale) && !h->draft.value[CHOICE_FIGHTER] && AS_IT_WAS(&h->parked));
    shell.rom = SDL_strdup("good.z64");
    front_menu(&shell.front);
    opened = 0;
    open_fails = false;
    CHECK(FOLLOW({SCREEN_MAIN, KEY, SDL_SCANCODE_RETURN, NULL}, {SCREEN_PLAY, KEY, SDL_SCANCODE_RETURN, NULL}, PRESS(RETURN)) == &stand_in);
    CHECK(!fault && opened == 1 && resumed && !strcmp(folder_seen, "both/"));
    shell_return(&shell, NULL);
    /* The other slot, in the settings, and Continue. With its fighter it needs
     * the image, which the stand-in isn't: the plain campaign doesn't start. */
    shell.quit = false;
#define OTHER_SLOT {SCREEN_MAIN, KEY, SDL_SCANCODE_RETURN, NULL}, {SCREEN_PLAY, KEY, SDL_SCANCODE_RETURN, NULL}, PRESS(UP), PRESS(UP), \
                   PRESS(RETURN), PRESS(DOWN), PRESS(RIGHT), PRESS(ESCAPE), PRESS(DOWN), PRESS(DOWN), PRESS(RETURN)
    CHECK(!FOLLOW(OTHER_SLOT));
    CHECK(!fault && opened == 1 && h->screen == HUB_TALE && h->slot == 1 && h->resume && AS_IT_WAS(&h->tale) && choices_original(&h->parked));
    shell_close(&shell);
    launch_in("both/", window, &o);
    CHECK(h->slot == 1 && AS_IT_WAS(&h->tale) && choices_original(&h->parked));
    shell_close(&shell);
#undef AS_IT_WAS
    /* The second slot's save lies in its own folder. */
    CHECK(SDL_SaveFile("both/story.txt", plain, sizeof plain - 1) && SDL_SaveFile("both/randomizer/story.txt", plain, sizeof plain - 1));
    launch_in("both/", window, &o);
    CHECK(!h->slot && choices_original(&h->parked));
    shell.rom = SDL_strdup("good.z64");
    front_menu(&shell.front);
    CHECK(FOLLOW(OTHER_SLOT) == &stand_in);
    CHECK(!fault && opened == 2 && resumed && !strcmp(folder_seen, "both/randomizer/"));
#undef OTHER_SLOT
    shell_close(&shell);
    size_t size;
    uint8_t *now = SDL_LoadFile("both/campaign.sav", &size), *kept = SDL_LoadFile("both/randomizer/campaign.sav", NULL);
    CHECK(now && size == SAVE_SIZE && !memcmp(now, first, size) && kept && !memcmp(kept, second, size));
    SDL_free(now);
    SDL_free(kept);
    return 0;
}

static int earlier_saves(SDL_Window *window)
{
    static uint8_t save[SAVE_SIZE];
    Options o;
    make_save(save, 3);
    CHECK(SDL_CreateDirectory("kept/Aurora") && SDL_SaveFile("kept/Aurora/campaign.sav", save, sizeof save));
    CHECK(SDL_CreateDirectory("kept/campaign.sav.tmp/blocked"));
    open_fails = false;
    opened = 0;
    launch_in("kept/", window, &o);
    CHECK(!FOLLOW({SCREEN_ROM, DROP, 0, "good.z64"}, {SCREEN_MAIN, KEY, SDL_SCANCODE_RETURN, NULL},
                  {SCREEN_PLAY, KEY, SDL_SCANCODE_RETURN, NULL}, PRESS(RETURN), PRESS(F11), PRESS(RETURN)));
    CHECK(!fault && !opened && shell.profile.pending && shell.desk.hub.screen == HUB_TALE && strstr(shell.desk.hub.notice, "on hold"));
    int count = 0;
    SDL_free(SDL_GlobDirectory("kept", NULL, 0, &count));
    CHECK(count == 4); /* Aurora, its save, the obstacle and its folder */

    /* The obstacle goes while the program runs. Play first shows the saves,
     * then continues from the copy in the folder that the settings use. */
    CHECK(SDL_RemovePath("kept/campaign.sav.tmp/blocked") && SDL_RemovePath("kept/campaign.sav.tmp"));
    shell.quit = false;
    front_menu(&shell.front);
    CHECK(FOLLOW({SCREEN_MAIN, KEY, SDL_SCANCODE_RETURN, NULL}, {SCREEN_PLAY, KEY, SDL_SCANCODE_RETURN, NULL},
                 PRESS(RETURN), PRESS(RETURN)) == &stand_in);
    CHECK(!fault && opened == 1 && resumed && !strcmp(folder_seen, "kept/") && !strcmp(shell.profile.folder, "kept/"));
    size_t size = 0;
    void *now = SDL_LoadFile("kept/Aurora/campaign.sav", &size);
    CHECK(now && size == sizeof save && !memcmp(now, save, size));
    SDL_free(now);
    CHECK(SDL_GetPathInfo("kept/campaign.sav", NULL) && SDL_GetPathInfo("kept/settings.ini", NULL));
    shell_close(&shell);
    return 0;
}

int main(int argc, char **argv)
{
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    CHECK(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMEPAD));
    SDL_Window *window = SDL_CreateWindow("test", 1280, 720, 0);
    CHECK(window);
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
    pad = SDL_OpenJoystick(id);
    CHECK(id && pad);
    Options o;

    /* First launch with a pad only: the built-in list replaces the dialog. */
    launch(window, &o);
    CHECK(shell.front.screen == SCREEN_ROM && !*shell.front.notice);
    CHECK(!FOLLOW({SCREEN_ROM, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL}, {SCREEN_BROWSE, BUTTON, SDL_GAMEPAD_BUTTON_EAST, NULL},
                  {SCREEN_ROM, DROP, 0, "bad.z64"}, {SCREEN_ROM, STICK_DOWN, 0, NULL},
                  {SCREEN_ROM, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL}));
    CHECK(!fault && shell.quit && !shell.failed && !opened && strstr(shell.front.notice, "bad.z64"));
    shell_close(&shell);

    /* A good image is kept, and pad and stick reach the game. */
    launch(window, &o);
    CHECK(FOLLOW({SCREEN_ROM, DROP, 0, "good.z64"}, {SCREEN_MAIN, STICK_DOWN, 0, NULL},
                 {SCREEN_MAIN, BUTTON, SDL_GAMEPAD_BUTTON_DPAD_DOWN, NULL},
                 {SCREEN_MAIN, BUTTON, SDL_GAMEPAD_BUTTON_DPAD_UP, NULL},
                 {SCREEN_MAIN, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL}, {SCREEN_OPTIONS, STICK_DOWN, 0, NULL},
                 {SCREEN_OPTIONS, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL},
                 {SCREEN_PAGE + PAGE_AUDIO, BUTTON, SDL_GAMEPAD_BUTTON_DPAD_LEFT, NULL},
                 {SCREEN_PAGE + PAGE_AUDIO, BUTTON, SDL_GAMEPAD_BUTTON_EAST, NULL},
                 /* Assign the left trigger, then the space bar, to the run row. */
                 {SCREEN_OPTIONS, STICK_DOWN, 0, NULL}, {SCREEN_OPTIONS, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL},
                 {SCREEN_CONTROLS, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL}, {SCREEN_BINDS, STICK_DOWN, 0, NULL},
                 {SCREEN_BINDS, STICK_DOWN, 0, NULL}, {SCREEN_BINDS, STICK_DOWN, 0, NULL},
                 {SCREEN_BINDS, STICK_DOWN, 0, NULL}, {SCREEN_BINDS, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL},
                 {SCREEN_BINDS, TRIGGER, 0, NULL}, {SCREEN_BINDS, KEY, SDL_SCANCODE_RETURN, NULL},
                 {SCREEN_BINDS, KEY, SDL_SCANCODE_SPACE, NULL}, {SCREEN_BINDS, KEY, SDL_SCANCODE_ESCAPE, NULL},
                 {SCREEN_CONTROLS, KEY, SDL_SCANCODE_ESCAPE, NULL},
                 {SCREEN_OPTIONS, BUTTON, SDL_GAMEPAD_BUTTON_EAST, NULL},
                 {SCREEN_MAIN, BUTTON, SDL_GAMEPAD_BUTTON_DPAD_UP, NULL},
                 {SCREEN_MAIN, BUTTON, SDL_GAMEPAD_BUTTON_START, NULL}, {SCREEN_PLAY, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL},
                 {SCREEN_HUB, BUTTON, SDL_GAMEPAD_BUTTON_EAST, NULL}, {SCREEN_PLAY, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL},
                 {SCREEN_HUB, BUTTON, SDL_GAMEPAD_BUTTON_DPAD_RIGHT, NULL},
                 {SCREEN_HUB, BUTTON, SDL_GAMEPAD_BUTTON_SOUTH, NULL}) == &stand_in);
    CHECK(!fault && opened == 1 && !resumed && hard == 3 && volume == 90 && !strcmp(rom_seen, "good.z64"));
    CHECK(shell.front.input == INPUT_PAD);
    const Controls *mine = &o.prefs.controls;
    CHECK(mine->pad[BIND_RUN] == PAD_LEFT_TRIGGER && mine->pad[BIND_TURN] == SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    CHECK(mine->key[BIND_RUN] == SDL_SCANCODE_SPACE && mine->key[BIND_BLOCK] == SDL_SCANCODE_LSHIFT);
    CHECK(shell.keys.button[BIND_RUN].pad == PAD_LEFT_TRIGGER && shell.keys.button[BIND_RUN].key == SDL_SCANCODE_SPACE);

    /* Pausing takes Start or Escape. The one-touch restart stays out. */
    SDL_Event e = {0};
    e.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN;
    e.gbutton.button = SDL_GAMEPAD_BUTTON_START;
    CHECK(shell_pauses(&shell, &e));
    e.gbutton.button = SDL_GAMEPAD_BUTTON_MISC1;
    CHECK(!shell_pauses(&shell, &e));
    for (size_t i = 0; i < shell.keys.map.buttons; ++i)
        CHECK(shell.keys.map.button[i].action != RESTART_BUTTON);
    /* The game goes quiet in the background if asked to, and pauses unless
     * asked not to. */
    e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    CHECK(shell_pauses(&shell, &e));
    o.prefs.background_pause = 0;
    o.prefs.background_sound = 1;
    CHECK(!shell_pauses(&shell, &e));
    shell_focus(&shell, &stand_in, &e);
    CHECK(volume == 0);
    e.type = SDL_EVENT_WINDOW_FOCUS_GAINED;
    shell_focus(&shell, &stand_in, &e);
    CHECK(volume == 90);
    o.prefs.background_pause = 1;
    shell_pause(&shell, &stand_in, true);
    CHECK(shell_step(&shell, &stand_in) == REQUEST_NONE);
    SDL_Delay(300);
    for (int i = 0; i < 12; ++i) shell_step(&shell, &stand_in);
    push_key(SDL_SCANCODE_ESCAPE);
    Request got = REQUEST_NONE;
    for (int i = 0; i < 60 && !got; ++i) {
        while (SDL_PollEvent(&e)) shell_event(&shell, &e);
        got = shell_step(&shell, &stand_in);
        SDL_Delay(5);
    }
    CHECK(got == REQUEST_RESUME);
    shell_pause(&shell, &stand_in, false);
    CHECK(shell.front.screen == SCREEN_GAME);
    shell_return(&shell, NULL);
    SDL_Event quit = {.type = SDL_EVENT_QUIT};
    SDL_PushEvent(&quit);
    CHECK(!shell_menu(&shell) && shell.quit);
    shell_close(&shell);

    /* Second launch: straight to the menu, settings kept. */
    launch(window, &o);
    CHECK(shell.front.screen == SCREEN_MAIN && o.prefs.volume == 90 && o.prefs.difficulty == 3 && o.prefs.controls.key[BIND_RUN] == SDL_SCANCODE_SPACE);
    open_fails = true;
    CHECK(!FOLLOW({SCREEN_MAIN, KEY, SDL_SCANCODE_RETURN, NULL}, {SCREEN_PLAY, KEY, SDL_SCANCODE_RETURN, NULL}, PRESS(RETURN)));
    CHECK(!fault && opened == 2 && strstr(shell.desk.hub.notice, "can't be started"));
    shell_close(&shell);
    if (randomizer(window) || older_choice(window, argc > 1 ? argv[1] : NULL)) return 1;
    launch(window, &o);
    /* A remembered image that no longer passes leads back to the choice. */
    CHECK(profile_remember(&shell.profile, "gone.z64"));
    shell_close(&shell);
    launch(window, &o);
    CHECK(shell.front.screen == SCREEN_ROM && strstr(shell.front.notice, "unavailable"));
    shell_close(&shell);

    if (second_story(window) || earlier_saves(window)) return 1;

    SDL_CloseJoystick(pad);
    SDL_DestroyWindow(window);
    SDL_Quit();
    puts("Pad and keyboard menus, hand-over, pause, relaunch and blocked save copy passed");
    return 0;
}
