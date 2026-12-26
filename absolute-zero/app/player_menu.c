/* File operations and text input for the Extras editor. Use a separate
 * folder and a new file for every export, including imported drafts. */
#include "frontend.h"
#include <SDL3/SDL.h>
#include <byward/files.h>

static size_t previous(const Front *f)
{
    size_t pos = f->caret;
    if (pos) --pos;
    while (pos && (f->draft[pos] & 0xc0) == 0x80) --pos;
    return pos;
}

static size_t following(const Front *f)
{
    size_t pos = f->caret;
    if (f->draft[pos]) ++pos;
    while ((f->draft[pos] & 0xc0) == 0x80) ++pos;
    return pos;
}

void front_text(Front *f, const char *text)
{
    if (!f->editing || !text || !*text) return;
    const size_t n = SDL_strlen(text), length = f->replace ? 0 : SDL_strlen(f->draft);
    if (n >= sizeof f->draft - length) {
        SDL_strlcpy(f->notice, "This field is too long.", sizeof f->notice);
        f->good = false;
        return;
    }
    if (f->replace) f->caret = 0;
    f->replace = false;
    SDL_memmove(f->draft + f->caret + n, f->draft + f->caret, length - f->caret);
    SDL_memcpy(f->draft + f->caret, text, n);
    f->draft[length + n] = 0;
    f->caret += n;
    f->notice[0] = 0;
}

bool front_edit_key(Front *f, const SDL_KeyboardEvent *key)
{
    if (!f->editing) return false;
    if (key->mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) {
        if (key->key == SDLK_A) f->replace = true;
        if (key->key == SDLK_C) SDL_SetClipboardText(f->draft);
        if (key->key == SDLK_V && !key->repeat) {
            char *text = SDL_GetClipboardText();
            front_text(f, text);
            SDL_free(text);
        }
        return true;
    }
    size_t start = f->caret, end = start;
    switch (key->scancode) {
    case SDL_SCANCODE_ESCAPE:
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER: return false;
    case SDL_SCANCODE_HOME: f->caret = 0; break;
    case SDL_SCANCODE_END: f->caret = SDL_strlen(f->draft); break;
    case SDL_SCANCODE_LEFT: f->caret = previous(f); break;
    case SDL_SCANCODE_RIGHT: f->caret = following(f); break;
    case SDL_SCANCODE_BACKSPACE:
    case SDL_SCANCODE_DELETE:
        if (f->replace) start = 0, end = SDL_strlen(f->draft);
        else if (key->scancode == SDL_SCANCODE_DELETE) end = following(f);
        else start = previous(f);
        SDL_memmove(f->draft + start, f->draft + end, SDL_strlen(f->draft + end) + 1);
        f->caret = start;
        f->notice[0] = 0;
        break;
    default: return true;
    }
    f->replace = false;
    return true;
}

static bool read_player(Front *f)
{
    SDL_IOStream *io = f->path ? SDL_IOFromFile(f->path, "rb") : NULL;
    Sint64 bytes = io ? SDL_GetIOSize(io) : -1;
    char *data = bytes > 0 && bytes <= PLAYER_FILE ? SDL_malloc((size_t)bytes) : NULL;
    bool ok = data && SDL_ReadIO(io, data, (size_t)bytes) == (size_t)bytes;
    if (io) SDL_CloseIO(io);
    if (ok) ok = sheet_import(f->player, data, (size_t)bytes, f->notice);
    else SDL_strlcpy(f->notice, "Choose a readable YAML file up to 64 KiB.", sizeof f->notice);
    SDL_free(data);
    if (ok) SDL_strlcpy(f->notice, "Player imported. Your source file is unchanged.", sizeof f->notice);
    return ok;
}

static bool write_player(Front *f, const char *folder)
{
    char *text = SDL_malloc(PLAYER_FILE);
    if (!text) return false;
    bool ok = sheet_export(f->player, text, f->notice);
    if (ok) {
        char name[80] = "player-", file[100];
        size_t n = SDL_strlen(name);
        for (const char *p = sheet_value(f->player, Y_NAME); *p && n + 1 < sizeof name; ++p)
            name[n++] = (*p & 0x80) || SDL_isalnum(*p) || *p == '-' ? *p : '_';
        ok = false;
        for (int i = 1; i <= 999; ++i) {
            SDL_snprintf(file, sizeof file, "%s-%03d.yaml", name, i);
            char *path = join_path(folder, file);
            if (!path) break;
            const bool free_name = !SDL_GetPathInfo(path, NULL);
            if (free_name) ok = replace_file(path, text, SDL_strlen(text));
            SDL_free(path);
            if (free_name) break;
        }
        if (ok) SDL_snprintf(f->notice, sizeof f->notice, "Saved Archipelago/%s", file);
    }
    SDL_free(text);
    return ok;
}

void player_file(Front *f, Request request, const char *folder)
{
    f->notice[0] = 0;
    if (request == REQUEST_READ_PLAYER) {
        f->good = read_player(f);
        return;
    }
    char *path = folder ? join_path(folder, "Archipelago/") : NULL;
    f->good = path && SDL_CreateDirectory(path);
    if (f->good && request == REQUEST_PLAYERS_FOLDER) {
        char *url = NULL;
        SDL_asprintf(&url, "file://%s%s", *path == '/' ? "" : "/", path);
        for (char *p = url; p && *p; ++p)
            if (*p == '\\') *p = '/';
        f->good = url && SDL_OpenURL(url);
        SDL_free(url);
    } else if (f->good) f->good = write_player(f, path);
    if (!f->good && !*f->notice) SDL_strlcpy(f->notice, "Check your Archipelago folder and permissions.", sizeof f->notice);
    SDL_free(path);
}
