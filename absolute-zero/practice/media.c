#include "image.h"
#include <stdlib.h>
#include <string.h>
#include "../rules/sha256.h"

typedef uint8_t byte;
typedef uint16_t u16;
typedef uint32_t u32;
#include "decoder.inc"

/* Global addresses alone have this mapping. Fighter references are relative. */
static const byte *resident(const byte *rom, u32 address, size_t n)
{
    if (address < 0x80000400 || address > 0x800b43c0 || n > 0x800b43c0 - address)
        return NULL;
    return rom + (address - 0x7ffff400);
}

static Locomotion locomotion(const byte *p)
{
    Locomotion result = {(short)be16(p), (short)be16(p + 2)};
    return result;
}

void media_close(FighterMedia *m)
{
    if (m->opponent) {
        media_close(m->opponent);
        free(m->opponent);
    }
    free(m->temple);
    free(m->words);
    free(m->models);
    memset(m, 0, sizeof(*m));
}

bool media_images(FighterMedia *m, const byte *file, u32 size, u32 offset)
{
    m->size = size;
    m->model_offset = offset;
    const byte *raw = file + offset;
    if (be16(raw)!=2 || !be16(raw+2) || 4+sizeof(Model)*be16(raw+2)>size-offset) return false;
    m->words = malloc(size);
    m->models = malloc(size - offset);
    if (!m->words || !m->models) {
        media_close(m);
        return false;
    }
    for (u32 i = 0; i < size/4; i++) m->words[i] = be32(file + i*4);
    Table *t = m->models;
    t->rows = be16(raw);
    t->count = be16(raw+2);
    for (int i = 0; i < t->count; i++) {
        Model *v = &t->models[i];
        const byte *p = raw + 4 + i*sizeof(Model);
        v->pattern = (int)be32(p);
        v->depth = be16(p+4);
        for (int j = 0; j < 13; j++) {
            v->pattern_widths[j] = be16(p+6+j*2);
            v->pattern_base[j] = (int)be32(p+40+j*4);
        }
        for (int j = 0; j < 3; j++) {
            v->run_widths[j] = be16(p+32+j*2);
            v->run_base[j] = (int)be32(p+92+j*4);
        }
    }
    size_t header = 4 + sizeof(Model)*t->count;
    memcpy((byte *)t + header, raw + header, size - offset - header);
    return true;
}

static bool load_bank(FighterMedia *m, const byte *rom, int kind, const byte *file,
                      u32 size, u32 offset, int models)
{
    u32 palette = be32(resident(rom, 0x800b13d0 + 4*kind, 4));
    const byte *strikes = resident(rom, be32(resident(rom, 0x800af340 + 4*kind, 4)), 64);
    if (!strikes || palette > size - 132 || be32(file + palette) != 64 ||
        be16(file+offset+2) != models || !media_images(m,file,size,offset)) return false;
    /* File 88 has varying control bits. Use a host color key for that
     * bank only, preserving the player bank's original alpha path. */
    for (int i = 0; i < 64; i++) {
        m->palette[i] = color(be16(file + palette + 4 + i*2));
        if (!kind && i) m->palette[i] |= 0xff000000u;
    }
    m->idle_rate = *resident(rom, 0x8009f84c + kind, 1);
    m->sweep_ticks = be16(resident(rom, 0x8009fb8c + 2*kind, 2));
    m->forward = locomotion(resident(rom, 0x8009f86c + 4*kind, 4));
    m->backward = locomotion(resident(rom, 0x8009f8e4 + 4*kind, 4));
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 12; j++)
            m->maps[i][j] = be16(resident(rom, 0x8009f988 + i*24 + j*2, 2));
    for (int i = 0; i < 8; i++)
        m->moves[i] = be32(resident(rom, 0x8009fb08 + (i+16)*4, 4));
    if (kind == 0) {
        const byte *actions = resident(rom, be32(resident(rom, 0x800a370c, 4)), 20);
        if (!actions || be32(actions) != 4) return false;
        for (int i = 0; i < 4; ++i) m->near_actions[i] = be32(actions + 4*(i+1));
    }
    m->xp_cap = be16(resident(rom, 0x800a63fc, 2));
    m->xp_scale = be32(resident(rom, 0x8009f7c0 + 4*kind, 4));
    m->close_punch = *resident(rom, 0x800a1150 + kind, 1);
    for (int i = 0; i < 16; i++) {
        u32 address = be32(strikes + i*4);
        const byte *p = resident(rom, address, 16);
        if (!p) return false;
        m->strikes[i] = (int)address;
        m->records[i] = (Strike){
            (short)be16(p), (short)be16(p+2), (short)be16(p+4), (short)be16(p+6),
            be16(p+8), be16(p+10), be16(p+12), be16(p+14)
        };
    }

    m->standing_height = (int)be32(resident(rom, 0x8009f748 + 4*kind, 4));
    return true;
}

/* This is deliberately a single revision reader. No image or extracted
 * file is ever written. The decoder is entered only with authenticated
 * streams and dictionary bytes from the same in-memory snapshot. */
bool media_authentic(const byte *rom, size_t size)
{
    static const byte stock[32] = {
        0x9c,0x18,0x25,0x4a,0xbf,0x67,0x22,0xb9,0x5a,0xa7,0x82,0xfc,0xd3,0x10,0xbd,0x95,
        0xf6,0xbc,0xf1,0x47,0xda,0x66,0xbe,0xb7,0x7c,0xe3,0x2c,0xa9,0x06,0x73,0xff,0xc6
    };
    Sha sha;
    byte digest[32];
    if (!rom || size != ROM_SIZE) return false;
    sha_init(&sha);
    sha_add(&sha, rom, ROM_SIZE);
    sha_end(&sha, digest);
    return !memcmp(stock,digest,sizeof(stock));
}

bool media_open(FighterMedia *m, const byte *rom, size_t size)
{
    memset(m, 0, sizeof(*m));
    if (!media_authentic(rom,size)) return false;

    /* File 87 (kind 4) and file 88 (kind 0). Keep independent bases,
     * dictionaries and palettes even when descriptor offsets coincide. */
    m->opponent = calloc(1, sizeof(*m));
    if (!m->opponent ||
        !load_bank(m, rom, KIND, rom + 0x748920, FIGHTER_SIZE, 0x14ac, 4) ||
        !load_bank(m->opponent, rom, 0, rom + 0x6baec0, 0x225b0, 0x4c8, 2) ||
        !temple_load(m, rom)) {
        media_close(m);
        return false;
    }
    return true;
}

bool media_frame(const FighterMedia *m, u32 off, int w, int h, u32 *rgba)
{
    if ((off & 3) || m->size < 20 || off > m->size - 20 || w <= 0 || h <= 0 ||
        w > MAX_SIDE || h > MAX_SIDE || !m->words || !rgba) return false;
    u32 *image = m->words + off/4;
    int pitch = (w+3)&~3;
    if (image[0] != 0x05000000 || off + image[1] != m->model_offset ||
        image[2] != ((u32)((h+1)&~1) << 16 | (u32)pitch) || (image[3] >> 26) >= (u32)((Table *)m->models)->count)
        return false;
    /* The original loop advances both row cursors after the last tile. */
    u32 indices[MAX_SIDE*(MAX_SIDE+2)/4];
    decode_fighter_image_blocks(m->models, image+3, (int)image[2], indices);
    const uint32_t *colors = m->bound_colors ? m->bound_colors : m->palette;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            u32 word = indices[(y*pitch+x)/4];
            unsigned index = (word >> (24 - (x&3)*8)) & 255;
            if (index >= 64) return false;
            rgba[y*w+x] = colors[index];
        }
    return true;
}
