#include "action_calls.h"
#include "model_effects.h"
#include "target_access.h"

typedef struct { short angle[4]; } Rotation;
typedef struct { short index, active, size, field6; } PaletteView;

extern Rotation field_800AD720;
extern byte field_800B1808[], field_800B1A24[];
extern PaletteView actor_palette_table[];
extern u32 field_800B1448[];
extern byte *player_package;
extern volatile u16 player_buttons[];
extern Actor *encounter_actor;
extern Controller *prison_bridge_boss;
extern int prison_bridge_boss_active;
extern byte field_8009A8E0, field_802F1330;
/* Entries of the reaction table: uppercut launch and freeze. */
extern int field_800A11B0, field_800A1240;
extern Actor *actor_alloc(void);
extern int palette_acquire(byte *, short, short), texture_acquire(short, short);
extern void texture_release(int);
extern void *fill_bytes_signed_count(void *, int, int);
extern void sfx_play_panned(int, int, int), sfx_stop_descriptor(int);
extern void screen_flash_process(void), prison_bridge_boss_strong_hit(void);

enum {
    PAD_HOLD = 0x10, FACING = 0x10, ACTION_FROZEN = 0x610, TRAIT_ONLY_FREEZE = 0x200,
    BLAST_REACH = 0x13000, BOSS_REACH = 0x12D00, FORTRESS_BOSS_REACH = 0x25900
};

#define OWNER (g_current_controller->actor)
#define PLAYER (g_player_controller->actor)
/* The selector publishes through +6E0 even when no actor is free. */
#define BLAST TARGET_RECORD(Actor, blast)
#define DISTANCE(a, b) ((a) - (b) >= 0 ? (a) - (b) : (b) - (a))

/* The stores keep the order of the unpacked corners in the stock code. */
#define EACH_CORNER(face, rgb, op, value) { \
    colors[face][0][rgb] op (value); \
    colors[face][1][rgb] op (value); \
    colors[face][2][rgb] op (value); \
    colors[face][3][rgb] op (value); \
}
#define SHADE(face, op, red, green, blue) { \
    EACH_CORNER(face, 0, op, red) \
    EACH_CORNER(face, 1, op, green) \
    EACH_CORNER(face, 2, op, blue) \
}
#define SET_CHANNEL(face, rgb, value) \
    colors[face][0][rgb] = colors[face][1][rgb] = colors[face][2][rgb] = colors[face][3][rgb] = (value)
#define SIZE_SQUARE() { \
    faces[0].corners[0].x = radius; \
    faces[0].corners[0].y = -radius; \
    faces[0].corners[3].y = -radius; \
    faces[0].corners[2].y = radius; \
    faces[0].corners[1].x = radius; \
    faces[0].corners[1].y = radius; \
    faces[1].corners[0].y = -radius; \
    faces[1].corners[1].y = radius; \
    faces[1].corners[2].x = -radius; \
    faces[1].corners[2].y = radius; \
    faces[1].corners[3].x = -radius; \
    faces[1].corners[3].y = -radius; \
}
#define PLACE_SQUARE() { \
    if (OWNER->render & FACING) model.transform.x = (OWNER->x + 0x3000) >> 8; \
    else model.transform.x = (OWNER->x - 0x3000) >> 8; \
    model.transform.y = (OWNER->y - 0x7100) >> 8; \
    model.transform.z = (OWNER->z - 0x200) >> 8; \
}
#define PLACE_BLAST() { \
    if (OWNER->render & FACING) BLAST->x = PLAYER->x + 0x3200; \
    else BLAST->x = PLAYER->x - 0x3200; \
    BLAST->y = PLAYER->y + 0x6400; \
    BLAST->z = PLAYER->z - 0x100; \
}
#define FREEZE(target) { \
    image = (target)->actor->base + field_800B1448[(target)->actor->kind]; \
    (target)->actor->palette = palette_acquire(image + 4, 0x100, 0) - 0x80; \
    (target)->actor->palette_active = actor_palette_table[(short)(target)->actor->palette].active; \
    (target)->action = ACTION_FROZEN; \
    (target)->freeze_count = 1; \
}

/* The full-mana special, listed in the game as Polar Blast. A square of
 * light shrinks around the player's hands, stays while the button is held
 * and then spreads. At the sixth step of the spread the bosses in reach
 * react. Fighters of types 2 to 5 get the frozen palette. Near ones are
 * launched, the others and those with one trait freeze where they are. */
void special_polar_blast(void)
{
    EffectModel model;
    RawFace faces[2];
    FaceColors colors[2];
    Rotation rotation = field_800AD720;
    Actor *square, *blast, *saved;
    Controller *target;
    byte *image;
    int palette, texture, radius, i, j;

    g_current_controller->action = 0x1F;
    action_begin(OWNER);
    special_lock = 1;
    animation_select_stream(0, 0x24);
    animation_advance((byte *)OWNER);
    controller_wait(4);
    animation_advance((byte *)OWNER);
    controller_wait(4);
    palette = palette_acquire(field_800B1808, 0x100, 0);
    sfx_play_panned(0x4A, 0, sfx_pan_from_view());
    for (i = 0; i < 2; i++) {
        colors[i][0][3] = 0x3E;
        SET_CHANNEL(i, 0, 0);
        SET_CHANNEL(i, 1, 0x20);
        SET_CHANNEL(i, 2, 0x40);
    }

    radius = 0x80;
    faces[0].corners[0].x = radius;
    faces[0].corners[0].z = 0;
    faces[0].corners[0].y = -radius;
    faces[0].corners[3].x = 0;
    faces[0].corners[3].z = 0;
    faces[0].corners[3].y = -radius;
    faces[0].corners[2].x = 0;
    faces[0].corners[2].z = 0;
    faces[0].corners[2].y = radius;
    faces[0].corners[1].x = radius;
    faces[0].corners[1].z = 0;
    faces[0].corners[1].y = radius;
    faces[0].corners[2].value = 0;
    faces[0].uv3 = 0x1F;
    faces[0].uv2 = 0x3F1F;
    faces[0].corners[3].value = 0x3F00;
    faces[0].corners[1].value = palette - 0x80;
    faces[0].corners[0].value = 600;
    faces[1].corners[0].x = 0;
    faces[1].corners[0].z = 0;
    faces[1].corners[0].y = -radius;
    faces[1].corners[1].x = 0;
    faces[1].corners[1].z = 0;
    faces[1].corners[1].y = radius;
    faces[1].corners[2].x = -radius;
    faces[1].corners[2].z = 0;
    faces[1].corners[2].y = radius;
    faces[1].corners[3].x = -radius;
    faces[1].corners[3].z = 0;
    faces[1].corners[3].y = -radius;
    faces[1].corners[2].value = 0x1F;
    faces[1].corners[3].value = 0x3F1F;
    faces[1].uv2 = 0x3F00;
    faces[1].uv3 = 0;
    faces[1].corners[1].value = palette - 0x80;
    faces[1].corners[0].value = 600;

    fill_bytes_signed_count(&model, 0, sizeof(model));
    model.faces = faces;
    model.count = 2;
    model.colors = colors;
    transform_rotation_yxz(rotation.angle, &model.transform);
    PLACE_SQUARE()
    square = actor_alloc();
    model.layer = player_actor->layer;
    /* As in model_effects.c, both stores precede the allocation test. */
    TARGET_AT(byte *, square, 0x98) = (byte *)&model;
    TARGET_DELAY_SLOT_AT(u16, square, 0x8C) = 0x80;
    if (square) {
        actor_list_insert(square, &active_actors);
        g_current_controller->second_attachment = square;
    }
    for (i = 0; i < 13; i++) {
        radius -= 6;
        SIZE_SQUARE()
        for (j = 0; j < 2; j++) SHADE(j, +=, 7, 8, 10)
        PLACE_SQUARE()
        controller_wait(2);
    }

    palette = palette_acquire(field_800B1A24, 0x100, 0);
    saved = OWNER;
    actor_from_selector((u32 *)(player_package + 0x130), 0, player_package, 1);
    blast = OWNER;
    OWNER = saved;
    texture = texture_acquire(0x40, 0x40);
    if (texture < 0) action_exit(OWNER);
    BLAST->owned_texture = texture;
    BLAST->kind = 4;
    BLAST->texture_copy = texture;
    PLACE_BLAST()
    TARGET_AT(u32, blast, 0x64) = 2;
    BLAST->render = 0x40;
    BLAST->body_height = 0x6E;
    BLAST->palette = palette - 0x80;
    BLAST->path_id = 0;
    BLAST->velocity_x = 0;
    BLAST->velocity_y = 0;
    BLAST->acceleration_y = 0x7851;
    BLAST->flags |= 0x2000;
    actor_list_insert(blast, &active_actors);
    g_current_controller->attachment = blast;
    animation_select_stream(1, 11);

    i = 0;
    while (player_buttons[0] & PAD_HOLD) {
        animation_advance((byte *)blast);
        if (i < 5) {
            radius -= 6;
            SIZE_SQUARE()
        }
        i++;
        PLACE_BLAST()
        PLACE_SQUARE()
        controller_wait(4);
    }

    sfx_stop_descriptor(0x4A);
    for (i = 0; i < 10; i++) {
        int next;

        if (!(i & 1)) {
            sfx_play_panned(0x4B, 0, sfx_pan_from_view());
            animation_advance((byte *)blast);
        }
        next = radius + 15;
        radius = next + i * 4;
        SIZE_SQUARE()
        if (i == 5) {
            controller_clone_alloc(0x100, screen_flash_process);
            if (prison_bridge_boss_active && encounter_actor->z == 0 &&
                DISTANCE(encounter_actor->x, player_actor->x) < BOSS_REACH)
                install_action(prison_bridge_boss, prison_bridge_boss_strong_hit);
            if (field_8009A8E0 && encounter_actor->z == 0 &&
                DISTANCE(encounter_actor->x, player_actor->x) < FORTRESS_BOSS_REACH)
                field_802F1330 = 1;
            for (j = 0; j < 4; j++) {
                target = controller_find_masked(j + 2, 0xFFFF);
                if (target && (target->actor->kind != 0x1D) & (target->actor->kind != 0xC) &&
                    !(target->actor->flags & 0x100)) {
                    if (DISTANCE(target->actor->x, PLAYER->x) < BLAST_REACH) {
                        FREEZE(target)
                        if (!(target->trait_flags & TRAIT_ONLY_FREEZE)) {
                            actor_install_reaction(field_800A11B0, target);
                            continue;
                        }
                    } else {
                        FREEZE(target)
                    }
                    actor_install_reaction(field_800A1240, target);
                }
            }
        }
        for (j = 0; j < 2; j++) SHADE(j, -=, 7, 8, 10)
        PLACE_SQUARE()
        controller_wait(2);
    }

    g_current_controller->attachment = 0;
    g_current_controller->second_attachment = 0;
    texture_release(texture);
    actor_list_remove(square, &active_actors);
    actor_list_remove(blast, &active_actors);
    action_exit(OWNER);
}
