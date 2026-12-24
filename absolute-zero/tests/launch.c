/* Runs only inside launch.py's disposable preferences folder. */
#include "options.h"
#include "save_file.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            fprintf(stderr, "%d %s: %s\n", __LINE__, #x, SDL_GetError());                                    \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)

static bool select_mode(char **args, Options *o)
{
    int count = 0;
    while (args[count])
        ++count;
    *o = (Options){0};
    o->difficulty = 2;
    return options(count, args, o);
}

int main(void)
{
    Options o;
    char *live[] = {"absolute-zero", "--rom", "image", NULL};
    char *legacy[] = {"absolute-zero", "--rom", "image", "--temple", NULL};
    char *modified[] = {"absolute-zero", "image", "--checkpoint", "5", "--temple", "--difficulty", "4", NULL};
    char *fresh[] = {"absolute-zero", "--difficulty", "0", "image", "--checkpoint", "2", NULL};
    char *conflict[] = {"absolute-zero", "image", "--temple", "--stage", "wind", NULL};
    char *resume[] = {"absolute-zero", "image", "--stage", "temple", "--continue", NULL};
    CHECK(select_mode(live, &o) && o.campaign);
    CHECK(select_mode(legacy, &o) && o.temple && !o.campaign);
    CHECK(select_mode(modified, &o) && o.temple && !o.campaign && o.checkpoint == 5 && o.difficulty == 4);
    modified[3] = "6";
    CHECK(!select_mode(modified, &o));
    CHECK(select_mode(fresh, &o) && o.campaign && o.checkpoint == 2 && !o.difficulty);
    CHECK(!select_mode(conflict, &o));
    CHECK(!select_mode(resume, &o));

    /* Without an image: the main menu, unless a developer mode is named. */
    char *plain[] = {"absolute-zero", NULL};
    char *tuned[] = {"absolute-zero", "--fps", "60", "--gpu", "vulkan", "--mute", NULL};
    char *demo[] = {"absolute-zero", "--night-signal", "--fps", "144", NULL};
    char *script[] = {"absolute-zero", "--replay", "--log", "x.csv", NULL};
    char *mixed[] = {"absolute-zero", "--night-signal", "image", NULL};
    CHECK(select_mode(plain, &o) && o.app && !o.demo);
    CHECK(select_mode(tuned, &o) && o.app && o.prefs.cap == 60 && o.muted && !strcmp(o.gpu, "vulkan"));
    CHECK(select_mode(demo, &o) && o.demo && !o.app);
    CHECK(select_mode(script, &o) && o.demo && !o.app && o.replay);
    CHECK(select_mode(live, &o) && !o.app && !o.demo);
    CHECK(!select_mode(mixed, &o));
    char *tried[] = {"absolute-zero", "--rom", "image", "--set", "aspect=0", "--set", "key.run=Q", NULL};
    CHECK(select_mode(tried, &o) && o.prefs.aspect == ASPECT_ORIGINAL && o.prefs.controls.key[BIND_RUN] == SDL_SCANCODE_Q);
    char *picture[] = {"absolute-zero", "--rom", "image", "--stage", "fire", "--at", "400", "--capture", "x.png", NULL};
    CHECK(select_mode(picture, &o) && o.at == 400 && o.muted && !o.app);
    picture[5] = "--checkpoint", picture[6] = "1";
    CHECK(!select_mode(picture, &o));
    tried[4] = "aspekt=0";
    CHECK(!select_mode(tried, &o));

    CampaignSave file;
    uint8_t bytes[SAVE_SIZE];
    char *path = open_save_file(&file, "./");
    CHECK(path && !file.blocked && !file.present);
    for (unsigned i = 1; i <= 2; ++i) {
        memset(bytes, (int)i, sizeof(bytes));
        CHECK(file.commit(file.context, bytes));
        SDL_free(path);
        path = open_save_file(&file, "./");
        CHECK(path && file.present && !file.blocked && !memcmp(bytes, file.bytes, SAVE_SIZE));
        CHECK(!SDL_GetPathInfo("./campaign.sav.tmp", NULL));
    }
    /* A directory obstructs the temporary file even on a privileged runner. */
    CHECK(SDL_CreateDirectory("./campaign.sav.tmp"));
    bytes[0] ^= 1;
    CHECK(!file.commit(file.context, bytes));
    SDL_free(path);
    CHECK(SDL_RemovePath("./campaign.sav.tmp"));
    puts("Campaign and Temple selection, two SDL writes and a rejected replacement passed");
    return 0;
}
