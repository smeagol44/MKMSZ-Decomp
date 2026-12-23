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
    char *live[] = {"aurora", "--rom", "image", NULL};
    char *legacy[] = {"aurora", "--rom", "image", "--temple", NULL};
    char *modified[] = {"aurora", "image", "--checkpoint", "5", "--temple", "--difficulty", "4", NULL};
    char *fresh[] = {"aurora", "--difficulty", "0", "image", "--checkpoint", "2", NULL};
    char *conflict[] = {"aurora", "image", "--temple", "--stage", "wind", NULL};
    char *resume[] = {"aurora", "image", "--stage", "temple", "--continue", NULL};
    CHECK(select_mode(live, &o) && o.campaign);
    CHECK(select_mode(legacy, &o) && o.temple && !o.campaign);
    CHECK(select_mode(modified, &o) && o.temple && !o.campaign && o.checkpoint == 5 && o.difficulty == 4);
    modified[3] = "6";
    CHECK(!select_mode(modified, &o));
    CHECK(select_mode(fresh, &o) && o.campaign && o.checkpoint == 2 && !o.difficulty);
    CHECK(!select_mode(conflict, &o));
    CHECK(!select_mode(resume, &o));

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
