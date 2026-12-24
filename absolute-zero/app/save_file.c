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

static uint32_t word(const CampaignSave *save, unsigned at)
{
    const uint8_t *b = save->bytes + at;
    return (uint32_t)b[0] << 24 | (uint32_t)b[1] << 16 | (uint32_t)b[2] << 8 | b[3];
}

/* SaveFields in src/n64/include/save_buffer.h, in the order that
 * resume_latest in temple/stage.c uses. */
const char *saved_stage(const char *folder)
{
    static const char *const names[] = {NULL,   "Wind", "Water", "Earth",  "Prison",
                                        "Fire", NULL,   NULL,    "Bridge", "Fortress"};
    CampaignSave save;
    SDL_free(open_save_file(&save, folder));
    const char *stage = NULL;
    uint32_t newest = 0;
    for (unsigned i = 0; save.present && i < 14; ++i) {
        unsigned record = 0x5c + 0x7c * i;
        uint32_t sequence = word(&save, record), number = word(&save, record + 4);
        if (word(&save, 4 + 4 * i) || number >= SDL_arraysize(names) || (stage && sequence <= newest)) continue;
        stage = names[number];
        newest = sequence;
    }
    return stage;
}
