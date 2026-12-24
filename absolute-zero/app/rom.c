#include "rom.h"
#include "cartridge.h"
#include <SDL3/SDL.h>
#include <string.h>

static const char *other_order(const uint8_t *b)
{
    static const uint8_t swapped[] = {0x37, 0x80, 0x40, 0x12}, little[] = {0x40, 0x12, 0x37, 0x80};
    if (!memcmp(b, swapped, 4) || !memcmp(b, little, 4))
        return "This image has a different byte order (.v64 or .n64). Convert it to .z64 first.";
    return NULL;
}

const char *rom_problem(const char *path)
{
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(path, &info)) return "This file can't be found.";
    if (info.type == SDL_PATHTYPE_DIRECTORY) return "This is a folder. Choose the .z64 file inside it.";
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    if (!io) return "This file can't be opened.";
    uint8_t head[4] = {0};
    const char *problem = NULL;
    uint8_t *rom = NULL;
    if (SDL_ReadIO(io, head, 4) == 4 && head[0] == 'P' && head[1] == 'K')
        problem = "This is a ZIP archive. Extract it and choose the .z64 file.";
    else if (info.size != ROM_SIZE)
        problem = "This isn't a complete 16 MB cartridge image.";
    else if ((problem = other_order(head)) == NULL) {
        rom = SDL_malloc(ROM_SIZE);
        if (!rom || SDL_SeekIO(io, 0, SDL_IO_SEEK_SET) || SDL_ReadIO(io, rom, ROM_SIZE) != ROM_SIZE)
            problem = "This file can't be read completely.";
        else if (!cartridge_authentic(rom, ROM_SIZE))
            problem = memcmp(rom + 0x3b, "NMY", 3)
                          ? "This is a different game."
                          : "This is another version, or a modified image. The clean USA release is needed.";
    }
    SDL_free(rom);
    SDL_CloseIO(io);
    return problem;
}

char *rom_nearby(void)
{
    char *folders[2] = {NULL, NULL};
    const char *base = SDL_GetBasePath(), *image = SDL_getenv("APPIMAGE");
    /* Inside an AppImage the base path is a read-only mount. */
    if (image && strrchr(image, '/')) folders[0] = SDL_strndup(image, (size_t)(strrchr(image, '/') - image) + 1);
    if (base) folders[1] = SDL_strdup(base);
    char *found = NULL;
    for (int i = 0; i < 2; ++i) {
        char *path = NULL;
        if (!found && folders[i] && SDL_asprintf(&path, "%sMKMSZ.z64", folders[i]) >= 0 && !rom_problem(path))
            found = path;
        else SDL_free(path);
        SDL_free(folders[i]);
    }
    return found;
}
