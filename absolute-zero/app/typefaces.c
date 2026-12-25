#include "typefaces.h"
#include <byward/files.h>
#include <SDL3/SDL.h>

extern const Asset face_roman, face_italic, face_block, face_plain, face_story, face_clear;
static const char *const names[FACE_COUNT] = {
    [FACE_ROMAN] = "roman", [FACE_ITALIC] = "italic", [FACE_BLOCK] = "block",
    [FACE_PLAIN] = "plain", [FACE_STORY] = "story",   [FACE_CLEAR] = "clear"};

const char *typeface_name(Typeface face) { return names[face]; }

static void read_own(Typefaces *t, Typeface face, const char *folder)
{
    static const char *const endings[] = {"ttf", "otf"};
    for (unsigned i = 0; i < SDL_arraysize(endings) && !t->own[face]; ++i) {
        char name[32];
        SDL_snprintf(name, sizeof name, "fonts/%s.%s", names[face], endings[i]);
        char *path = join_path(folder, name);
        size_t size = 0;
        void *bytes = path && SDL_GetPathInfo(path, NULL) ? SDL_LoadFile(path, &size) : NULL;
        const Asset file = {bytes, size};
        if (bytes && lettering_accepts(file)) {
            t->own[face] = bytes;
            t->faces[face] = file;
        } else if (bytes) {
            SDL_Log("Not a usable font: %s", path);
            SDL_free(bytes);
        }
        SDL_free(path);
    }
}

bool typefaces_open(Typefaces *t, const char *folder)
{
    *t = (Typefaces){.faces = {[FACE_ROMAN] = face_roman, [FACE_ITALIC] = face_italic, [FACE_BLOCK] = face_block,
                               [FACE_PLAIN] = face_plain, [FACE_STORY] = face_story, [FACE_CLEAR] = face_clear}};
    if (folder)
        for (int i = 0; i < FACE_COUNT; ++i) read_own(t, (Typeface)i, folder);
    t->letters = lettering_open(t->faces, FACE_COUNT);
    return t->letters != NULL;
}

void typefaces_close(Typefaces *t)
{
    lettering_close(t->letters);
    for (int i = 0; i < FACE_COUNT; ++i) SDL_free(t->own[i]);
    *t = (Typefaces){0};
}

RendererConfig typefaces_config(const Typefaces *t)
{
    RendererConfig c = {.clear = {0, 0, 0, 1}};
    for (int i = 0; i < FACE_COUNT; ++i) c.faces[i] = t->faces[i];
    return c;
}
