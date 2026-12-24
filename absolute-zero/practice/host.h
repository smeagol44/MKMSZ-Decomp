#ifndef AURORA_HOST_H
#define AURORA_HOST_H
/* Private value projections. Never map a ROM, guest pointer or o32 offset
 * onto one of these types. Only named members are shared with the bodies. */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "media.h"
enum { MOTION_STATUS_ACTIVE = 0x8000, MOTION_STATUS_CLEAR = 0x4000 };

typedef uint8_t byte;
typedef uint16_t u16;
typedef uint32_t u32;
typedef void (*Process)(void);
typedef struct {
    byte *pixels;
    union { struct { short height, width; } pair; u32 packed; } size;
    u16 flip;
    short dx, dy;
} Bounds;
typedef struct Actor {
    struct Actor *next;
    u32 scale;
    u16 field90, red_scale, green_scale, blue_scale;
    int x, y, z, previous_x, previous_y, body_height;
    short layer;
    u32 acceleration_y, velocity_x, velocity_y, saved_velocity_x, flags, dimensions, held_floor, path_id, path_position;
    u16 kind, draw_priority, frame_pending, render, width, height;
    u16 texture, texture_copy, palette, palette_active, field6A, field6C;
    u32 *descriptor;
    byte *base;
    Bounds *bounds;
} Actor;
typedef struct Controller {
    struct Controller *next, *opponent, *rope_partner, *input_source;
    Process entry, saved_entry;
    int (*saved_advance)(u16 *, short);
    short field6A0;
    bool fresh;
    int field14;
    int64_t field628, field630;
    u16 field6DE;
    short wait_ticks;
    Actor *actor, *opponent_actor;
    u16 *input;
    u16 type, request, timer, action, animation_period, health, control_flags, trait_flags, field6C0;
    u16 hit_streak, combo_hits, incoming_action, xp_tally;
    short side_contact, rope_attached, airborne_ticks, strike_index, field6C8;
    int rope_sway, rope_grip_x, rope_distance, previous_rope_distance, sway_energy, field688, field69C, rope_cooldown;
    int arg0, floor_y, arg1, selector;
    u32 field680, field68C, field684;
    short in_updraft;
    byte *stream, *stream_start;
    uintptr_t args[8];
    /* Separate views of scratch words that have incompatible host types. */
    Process on_tick;
    byte *idle_saved;
    u32 *idle_scan;
} Controller;

#endif
