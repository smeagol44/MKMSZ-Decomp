/* Installation is the only translation between cartridge layout and the
 * local archive. Offsets are for the in-memory guest view, never instructions
 * supplied by the archive. Keep v1 readable when adding another format. */
#include "resources.h"
#include "cartridge.h"
#include "donor.h"
#include <SDL3/SDL.h>
#include <byward/deflate.h>
#include <byward/sha256.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t id, start, end;
} Part;

typedef struct {
    SDL_IOStream *io;
    uint8_t *data;
    uint32_t size;
    bool writing;
} Archive;

static uint32_t big(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

/* id, expanded size, stored size (zero for verbatim), payload. Only use
 * deflate when it saves space. Most game files already have a codec. */
static bool part(Archive *a, Part p)
{
    if (p.start >= p.end || p.end > a->size) return false;
    uint8_t *where = a->data + p.start;
    const uint32_t n = p.end - p.start;
    SDL_IOStream *io = a->io;
    if (a->writing) {
        size_t size = 0;
        uint8_t *z = deflate_bytes(where, n, &size);
        const bool smaller = z && size < n;
        const bool ok = SDL_WriteU32LE(io, p.id) && SDL_WriteU32LE(io, n) &&
                        SDL_WriteU32LE(io, smaller ? (uint32_t)size : 0) &&
                        (smaller ? SDL_WriteIO(io, z, size) == size : SDL_WriteIO(io, where, n) == n);
        free(z);
        return ok;
    }
    uint32_t id, bytes, stored;
    if (!SDL_ReadU32LE(io, &id) || id != p.id || !SDL_ReadU32LE(io, &bytes) || bytes != n ||
        !SDL_ReadU32LE(io, &stored) || stored >= n) return false;
    if (!stored) return SDL_ReadIO(io, where, n) == n;
    uint8_t *z = SDL_malloc(stored);
    bool ok = z && SDL_ReadIO(io, z, stored) == stored && inflate_bytes(z, stored, where, n) == n;
    SDL_free(z);
    return ok;
}

static bool records(Archive *a, ResourceSet set)
{
    /* config/layout.tsv. Keep the guest CPU fallback, resident tables,
     * WESS metadata and sample pool. Skip startup, boot, RSP and filler. */
    static const Part game[] = {
        {1, 0x1050, 0x98e70}, {2, 0x9b140, 0xaa0d0}, {3, 0xaab90, 0xb4fc0},
        {4, 0x947c80, 0x9b0650}, {5, 0x9b0650, 0xd2da50}
    };
    /* Fighter directories, palettes, shared effects, Toasty, bank and
     * samples, and the contiguous fighter picture and pixel-pair banks.
     * No Trilogy program, stages or other gameplay code. */
    static const Part donor[] = {
        {1, 0xa247c, 0xa267c}, {2, 0xb9000, 0xc0400}, {3, 0xcc840, 0xd9000},
        {4, 0xf0b18, 0xf0c18}, {5, 0xf2fc0, 0xf3a65}, {6, 0xa8f588, 0xab4370},
        {7, 0xab4370, DONOR_SIZE}, {8, 0x36f0b0, 0xa81190}
    };
    if (set == TRILOGY) {
        for (unsigned i = 0; i < SDL_arraysize(donor); ++i)
            if (!part(a, donor[i])) return false;
        return true;
    }
    for (unsigned i = 0; i < SDL_arraysize(game); ++i)
        if (!part(a, game[i])) return false;

    /* In file-ID order, including all eight overlays. Bound the total
     * work and reject overlapping records even before checking the digest. */
    enum { FIRST = 0x1c, LAST = 0xab, TABLE = 0xa5010 };
    Part files[LAST + 1] = {0};
    for (unsigned i = FIRST; i <= LAST; ++i) {
        if (i == 0x92) continue; /* empty */
        const uint8_t *row = a->data + TABLE + 12 * i;
        Part p = {0x100 + i, big(row), big(row + 4)};
        if (!((p.start >= 0xb4fc0 && p.end <= 0x947c80) || (p.start >= 0xd2da50 && p.end <= 0xef6b60))) return false;
        for (unsigned j = FIRST; j < i; ++j)
            if (files[j].start < p.end && files[j].end > p.start) return false;
        files[i] = p;
        if (!part(a, p)) return false;
    }
    if (!a->writing) memset(a->data + 0xef6b60, 0xff, ROM_SIZE - 0xef6b60);
    return true;
}

static bool checked(const Archive *a, ResourceSet set)
{
    if (set == MYTHOLOGIES) return cartridge_playable(a->data, a->size);
    static const uint8_t expected[32] = {
        0x32, 0x2d, 0x03, 0x78, 0x06, 0x61, 0xe2, 0x44,
        0xaf, 0x41, 0x3d, 0x32, 0x2c, 0xcc, 0xee, 0x55,
        0xa2, 0x1c, 0x4f, 0xb1, 0x2b, 0x50, 0x07, 0x80,
        0xef, 0x63, 0x5a, 0x6c, 0xcc, 0x14, 0xd5, 0x99
    };
    Sha sha;
    uint8_t digest[32];
    sha_init(&sha);
    sha_add(&sha, a->data, a->size);
    sha_end(&sha, digest);
    return !memcmp(digest, expected, sizeof expected);
}

static const char *magic(ResourceSet set)
{
    return set == MYTHOLOGIES ? "AZR1GAME" : "AZR1CAST";
}

static uint8_t *read_data(const char *path, ResourceSet set, bool source, bool installed)
{
    SDL_IOStream *io = path ? SDL_IOFromFile(path, "rb") : NULL;
    if (!io) return NULL;
    const Sint64 size = SDL_GetIOSize(io);
    Archive a = {io, NULL, set == MYTHOLOGIES ? ROM_SIZE : DONOR_SIZE, false};
    char header[8];
    bool ok = false;
    if (installed && SDL_ReadIO(io, header, 8) == 8 && !memcmp(header, magic(set), 8)) {
        a.data = SDL_calloc(1, a.size);
        ok = a.data && records(&a, set) && SDL_TellIO(io) == size && checked(&a, set);
    } else if (source && size == a.size && SDL_SeekIO(io, 0, SDL_IO_SEEK_SET) == 0) {
        a.data = SDL_malloc(a.size);
        if (a.data && SDL_ReadIO(io, a.data, a.size) == a.size) {
            if (set == TRILOGY) donor_order(a.data, a.size);
            ok = set == TRILOGY ? !donor_check(a.data, a.size) : cartridge_authentic(a.data, a.size);
        }
    }
    SDL_CloseIO(io);
    if (ok) return a.data;
    SDL_free(a.data);
    SDL_SetError("Invalid or incomplete %s resources", set == MYTHOLOGIES ? "Mythologies" : "Trilogy");
    return NULL;
}

uint8_t *resources_load(const char *path, ResourceSet set)
{
    return read_data(path, set, true, true);
}

static char *location(const char *folder, ResourceSet set)
{
    char *path = NULL;
    if (folder) SDL_asprintf(&path, "%s%s.azr", folder, set == MYTHOLOGIES ? "mythologies" : "trilogy");
    return path;
}

char *resources_find(const char *folder, ResourceSet set)
{
    char *path = location(folder, set);
    uint8_t *data = read_data(path, set, false, true);
    if (data) {
        SDL_free(data);
        return path;
    }
    SDL_free(path);
    return NULL;
}

char *resources_install(const char *folder, ResourceSet set, const char *source)
{
    uint8_t *data = read_data(source, set, true, false);
    if (!data) return NULL;
    char *path = location(folder, set), *temp = NULL;
    SDL_PathInfo info;
    bool ok = path && SDL_strcasecmp(path, source) &&
              (!SDL_GetPathInfo(path, &info) || (info.size != ROM_SIZE && info.size != DONOR_SIZE)) &&
              SDL_asprintf(&temp, "%s.%" SDL_PRIu64 ".tmp", path, SDL_GetTicksNS()) > 0;
    Archive a = {ok ? SDL_IOFromFile(temp, "wb") : NULL, data, set == MYTHOLOGIES ? ROM_SIZE : DONOR_SIZE, true};
    ok = a.io && SDL_WriteIO(a.io, magic(set), 8) == 8 && records(&a, set);
    if (a.io && !SDL_CloseIO(a.io)) ok = false;
    SDL_free(data);
    /* Never retire the last working set until a cold read succeeds. An
     * interrupted preparation has no active name and can safely be ignored. */
    uint8_t *test = ok ? read_data(temp, set, false, true) : NULL;
    ok = test && SDL_RenamePath(temp, path);
    SDL_free(test);
    if (!ok) {
        if (a.io) SDL_RemovePath(temp);
        SDL_free(path);
        path = NULL;
        SDL_SetError("Could not install resources. Check free space and permissions.");
    }
    SDL_free(temp);
    return path;
}
