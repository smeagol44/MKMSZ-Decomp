#include <SDL3/SDL.h>
#include <byward/files.h>

char *join_path(const char *folder, const char *name)
{
    char *path = NULL;
    return SDL_asprintf(&path, "%s%s", folder, name) < 0 ? NULL : path;
}

bool open_directory(const char *path)
{
    char *url = NULL;
    SDL_asprintf(&url, "file://%s%s", *path == '/' ? "" : "/", path);
    for (char *p = url; p && *p; ++p)
        if (*p == '\\') *p = '/';
    bool ok = url && SDL_OpenURL(url);
    SDL_free(url);
    return ok;
}

bool replace_file(const char *path, const void *data, size_t size)
{
    char *pending = join_path(path, ".tmp");
    if (!pending) return false;
    bool ok = SDL_SaveFile(pending, data, size) && SDL_RenamePath(pending, path);
    if (!ok) {
        /* Keep the reason, not what the clean-up says. */
        char why[256];
        SDL_strlcpy(why, SDL_GetError(), sizeof why);
        SDL_RemovePath(pending);
        SDL_SetError("%s", why);
    }
    SDL_free(pending);
    return ok;
}
