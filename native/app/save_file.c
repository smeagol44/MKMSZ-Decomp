#include "save_file.h"
#include <SDL3/SDL.h>

/* Only the game's confirmed write command can replace this file. Failed
 * writes leave the prior buffer and file intact. */
static bool commit_save(void *context, const uint8_t *bytes)
{
    const char *path = context;
    char *pending;
    if (!path || SDL_asprintf(&pending, "%s.tmp", path) < 0) return false;
    bool staged = SDL_SaveFile(pending, bytes, SAVE_SIZE);
    bool ok = staged && SDL_RenamePath(pending, path);
    if (!ok) {
        SDL_Log("Campaign save failed: %s", SDL_GetError());
        if (staged) SDL_RemovePath(pending);
    }
    SDL_free(pending);
    return ok;
}

char *open_save_file(CampaignSave *save, const char *directory)
{
    *save = (CampaignSave){0};
    save->blocked = true;
    char *path = NULL;
    if (!directory || SDL_asprintf(&path, "%scampaign.sav", directory) < 0) return NULL;
    save->context = path;
    save->commit = commit_save;
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path, &info)) {
        save->blocked = false;
        return path;
    }
    if (info.type != SDL_PATHTYPE_FILE || info.size != SAVE_SIZE) return path;
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    if (!io) return path;
    bool ok = SDL_ReadIO(io, save->bytes, SAVE_SIZE) == SAVE_SIZE;
    save->present = SDL_CloseIO(io) && ok;
    save->blocked = !save->present;
    return path;
}
