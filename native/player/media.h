#ifndef AURORA_MEDIA_H
#define AURORA_MEDIA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { ROM_SIZE = 0x1000000, FIGHTER_SIZE = 0x459e0, KIND = 4, MAX_SIDE = 256 };
typedef struct {
    short period, speed;
} Locomotion;

/* Logical values, not an emulated address space. Each pointer is host-owned. */
typedef struct {
    int x, y, z, width, height, field14;
    uint32_t flags;
} Block;
typedef struct {
    int16_t x, y, w, h;
    uint16_t reaction, damage, flags, xp;
} Strike;

typedef struct FighterMedia {
    struct FighterMedia *opponent;
    uint32_t size, model_offset;
    struct Temple *temple;
    Block walls[2];
    int xp_scale, xp_cap;
    int floor_min, floor_max, standing_height;
    uint32_t *words;
    void *models;
    uint32_t palette[64];
    const uint32_t *bound_colors;
    uint8_t idle_rate;
    uint16_t sweep_ticks;
    Locomotion forward, backward;
    uint16_t maps[6][12];
    uint32_t moves[8], near_actions[4];
    int strikes[16];
    Strike records[16];
    uint8_t close_punch;
} FighterMedia;

bool media_authentic(const uint8_t *rom, size_t size);
bool media_open(FighterMedia *media, const uint8_t *rom, size_t size);
void media_close(FighterMedia *media);
bool media_frame(const FighterMedia *media, uint32_t offset, int w, int h, uint32_t *rgba);
#endif
