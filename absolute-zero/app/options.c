#include "options.h"
#include "stage.h"
#include <string.h>

bool options(int argc, char **argv, Options *o)
{
    bool placed = false;
    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--replay"))
            o->replay = true;
        else if (!strcmp(arg, "--night-signal"))
            o->demo = true;
        else if (!strcmp(arg, "--randomizer"))
            o->randomizer = true;
        else if (!strcmp(arg, "--menu-tour") && i + 1 < argc)
            o->menus = argv[++i];
        else if (!strcmp(arg, "--temple"))
            o->temple = true;
        else if (!strcmp(arg, "--campaign"))
            o->campaign = true;
        else if (!strcmp(arg, "--continue"))
            o->resume = o->campaign = true;
        else if (!strcmp(arg, "--tour"))
            o->tour = o->replay = o->muted = o->campaign = true;
        else if (!strcmp(arg, "--stage") && i + 1 < argc) {
            static const char *names[] = {"temple", "wind", "water", "earth",  "prison",
                                          "fire",   NULL,   NULL,    "bridge", "fortress", NULL, "ending"};
            const char *name = argv[++i];
            unsigned i_stage = 0;
            while (i_stage < SDL_arraysize(names) && (!names[i_stage] || strcmp(name, names[i_stage])))
                ++i_stage;
            if (i_stage == SDL_arraysize(names)) return false;
            placed = true;
            o->stage = i_stage;
            o->campaign = true;
        } else if ((!strcmp(arg, "--checkpoint") || !strcmp(arg, "--difficulty")) && i + 1 < argc) {
            bool checkpoint = !strcmp(arg, "--checkpoint");
            const char *v = argv[++i];
            if (checkpoint && !strcmp(v, "10"))
                o->checkpoint = 10;
            else {
                if (v[0] < '0' || v[0] > (checkpoint ? '9' : '4') || v[1]) return false;
                if (checkpoint)
                    o->checkpoint = (unsigned)(v[0] - '0');
                else
                    o->difficulty = (unsigned)(v[0] - '0');
            }
            placed = true;
        } else if (!strcmp(arg, "--mute"))
            o->muted = true;
        else if (!strcmp(arg, "--gpu") && i + 1 < argc) {
            o->gpu = argv[++i];
            if (!strcmp(o->gpu, "d3d12")) o->gpu = "direct3d12";
            if (strcmp(o->gpu, "auto") && strcmp(o->gpu, "vulkan") && strcmp(o->gpu, "direct3d12"))
                return false;
        } else if (!strcmp(arg, "--duel"))
            o->duel = true;
        else if (!strcmp(arg, "--solo"))
            o->solo = true;
        else if (!strcmp(arg, "--rom") && i + 1 < argc && !o->rom)
            o->rom = argv[++i];
        else if (!strcmp(arg, "--verify"))
            o->verify = true;
        else if (arg[0] != '-' && !o->rom)
            o->rom = arg;
        else if (!strcmp(arg, "--compact"))
            o->width = 640, o->height = 360;
        else if (!strcmp(arg, "--size") && i + 1 < argc) {
            char rest;
            if (SDL_sscanf(argv[++i], "%dx%d%c", &o->width, &o->height, &rest) != 2 || o->width < 320 || o->height < 200 ||
                o->width > 16384 || o->height > 16384)
                return false;
        }
        else if (!strcmp(arg, "--no-overlay"))
            o->prefs.overlay = false;
        else if (!strcmp(arg, "--latest"))
            o->prefs.blend = false;
        else if (!strcmp(arg, "--log") && i + 1 < argc)
            o->log = argv[++i];
        else if (!strcmp(arg, "--capture") && i + 1 < argc)
            o->capture = argv[++i];
        else if (!strcmp(arg, "--at") && i + 1 < argc) {
            char *end;
            o->at = (unsigned)SDL_strtoul(argv[++i], &end, 10);
            if (!o->at || *end) return false;
        } else if (!strcmp(arg, "--set") && i + 1 < argc) {
            if (!setting_read(&o->prefs, argv[++i])) return false;
        } else if (!strcmp(arg, "--fps") && i + 1 < argc && parse_cap(argv[i + 1], &o->prefs.cap))
            ++i;
        else
            return false;
    }
    /* Resolve the requested mode once, after all modifiers. Explicit
     * --temple always means the original Aurora IV regression. */
    if (o->temple && (o->campaign || o->checkpoint > 5)) return false;
    if (placed && (!o->rom || o->solo || o->duel || o->resume || o->verify || o->replay)) return false;
    if (o->resume && (o->replay || o->verify)) return false;
    if (o->rom && !o->temple && !o->solo && !o->duel && !o->verify && !o->replay && !o->menus) o->campaign = true;
    if (o->campaign) o->temple = true;
    if ((o->verify || o->solo || o->duel || o->temple) && !o->rom) return false;
    if (o->solo + o->duel + o->temple > 1) return false;
    if (o->rom && (o->log || (o->capture && !o->at))) return false;
    if (o->at && (!o->temple || !o->capture || o->verify || o->tour || (o->replay && o->at > (o->campaign ? CAMPAIGN_LENGTH : TAPE_LENGTH))))
        return false;
    if (o->at) o->muted = true;
    if (o->log && o->capture && !strcmp(o->log, o->capture)) return false;
    /* The scripted replay and its records have always meant Night Signal. */
    if (!o->rom && (o->replay || o->log || o->capture)) o->demo = true;
    if (o->demo && (o->rom || o->menus)) return false;
    if (o->menus && (o->temple || o->solo || o->duel || o->verify)) return false;
    o->app = !o->rom && !o->demo && !o->menus;
    if (o->randomizer && !o->app) return false;
    return true;
}
