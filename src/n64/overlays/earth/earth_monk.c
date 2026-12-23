#include "earth_monk.h"
#include "palette_slots.h"
#include "stage_sound.h"

extern int front_layer;
extern u32 flying_monk_file;
extern short field_802F5E38;
extern int random_spread(int limit);
extern void sfx_play_panned(int slot, int arg, int value);
extern short g_stage_selector;
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);
extern void wess_stop_tag(int tag);
extern void earth_monk_strike_effect(void);
extern void earth_finish_flying_monk(u32 *, int, int, int);
extern int field_802E83D8;

#define MONK (g_current_controller->actor)
#define ABS(x) ((x) < 0 ? (int)(0u - (u32)(x)) : (x))
#define DELTA(a, b) ((int)((u32)(a) - (u32)(b)))
#define DISTANCE(a, b) (DELTA(a, b) < 0 ? DELTA(b, a) : DELTA(a, b))
#define NEAR_PLAYER (DISTANCE(player_actor->x, MONK->x) < 217600 && \
                     DISTANCE(player_actor->y, MONK->y) < 64000)

#define FLIGHT_STEP() { \
    earth_check_flying_monk_contact(); \
    MONK->velocity_y += MONK->acceleration_y; \
    if (ABS((int)MONK->velocity_y) == 51200) \
        MONK->acceleration_y = -MONK->acceleration_y; \
}

void earth_run_flying_monk(void)
{
    int palette, fade_palette, texture;
    byte *normal, *faded, *flight;
    u32 *table;
    int variant;
    u16 flight_frames;
    u16 transition_frames, fade_frames, attack_frame;
    int origin, radius;
    int motion, dx, dy, previous;
    u32 offset;
    short i, j, sounding;
    StageSound sound;

    /* Clone arguments are variant, raw X, Y in pixels and horizontal radius. */
    variant = g_current_controller->arg0;
    origin = (int)g_current_controller->arg1;
    radius = g_current_controller->args[1];
    if (!variant) {
        flight_frames = 15;
        transition_frames = 8;
        fade_frames = 7;
        attack_frame = 12;
        normal = (byte *)flying_monk_file + 0x1D8;
        faded = (byte *)flying_monk_file + 0x25C;
        table = (u32 *)flying_monk_file;
    } else {
        flight_frames = 16;
        transition_frames = 7;
        fade_frames = 6;
        attack_frame = 13;
        normal = (byte *)flying_monk_file + 0x2E0;
        faded = (byte *)flying_monk_file + 0x364;
        table = (u32 *)(flying_monk_file + 0x14);
    }
    palette = palette_acquire(normal + 4, 256, 0);
    if (palette < 0)
        controller_exit_current();
    fade_palette = palette_acquire(faded + 4, 256, 0);
    if (fade_palette < 0) {
        palette_release(palette);
        controller_exit_current();
    }
    if (!variant)
        texture = texture_acquire(97, 89);
    else
        texture = texture_acquire(117, 86);
    if (texture < 0) {
        palette_release(palette);
        palette_release(fade_palette);
        controller_exit_current();
    }
    /* First the selector address, then the offset fetched from that address. */
    offset = (u32)table;
    if (!actor_from_selector((u32 *)offset, 0, (byte *)flying_monk_file, 1)) {
        palette_release(palette);
        palette_release(fade_palette);
        texture_release(texture);
        controller_exit_current();
    }

    MONK->texture_copy = texture;
    MONK->x = origin;
    MONK->y = g_current_controller->args[0] << 8;
    MONK->layer = front_layer;
    MONK->body_height = 0x6C;
    MONK->render = 0x40;
    MONK->flags = 2;
    field_802F5E38++;
    MONK->palette = palette - PALETTE_BIAS;
    offset = *(u32 *)offset;
    flight = g_current_controller->stream = (byte *)(flying_monk_file + offset);
    actor_list_insert(MONK, &active_actors);
    animation_rate_init(2);
    MONK->kind = 0x19;
    g_current_controller->action = 0x700;
    g_current_controller->health = MONK_FLIGHT_HEALTH;
    MONK->y = g_current_controller->args[0] << 8;
    MONK->velocity_y = 0;
    MONK->acceleration_y = 0x1400;
    motion = 0;
    g_current_controller->args[4] = 0;

    /* Both variants have positive flight lengths. Each pass computes dx. */
    for (;;) {
        sounding = 0;
        previous = motion;
        do {
            g_current_controller->stream = flight;
            for (i = 0; i < flight_frames * 2; i++) {
                if (NEAR_PLAYER) {
                    if (sounding <= 0) {
                        int slot;
                        signed char pan;
                        sound.trigger.flags = 0;
                        pan = sfx_pan_from_view();
                        slot = variant + 0xB4;
                        sfx_play_tagged(sounding + slot, variant + 3,
                                      pan, &sound.trigger);
                        sounding++;
                    } else {
                        sound.trigger.pan = sfx_pan_from_view();
                        wess_queue_tag_update(variant + 3, &sound);
                    }
                } else if (sounding) {
                    sounding = 0;
                    wess_stop_tag(variant + 3);
                }

                dx = DELTA(MONK->x, player_actor->x);
                dy = (int)((g_current_controller->args[0] << 8) - actor_bottom_fixed(player_actor));
                /* A nonzero motion word enables pursuit. XOR 1 maps the
                 * stopped value to zero and changes the low bit at speed. */
                if (motion) {
                    motion = dx > 0 ? -100000 : 100000;
                    if (DISTANCE(origin, (u32)MONK->x + ((motion >> 7) + (motion >> 8))) > radius ||
                        (u32)dy + 70000 > 80000)
                        motion = 1;
                    MONK->velocity_x = motion ^ 1;
                } else if ((DISTANCE(origin, player_actor->x) < radius &&
                            (u32)dy + 70000 <= 80000) || g_current_controller->args[4]) {
                    motion = 1;
                }

                if (random_permille((difficulty + 2) * 125) == 0x8000 &&
                    ((i == attack_frame * 2 - 1 && dx > 0 && dx < 64000) ||
                     (i == 9 && dx < 0 && dx > -64000)) &&
                    (u32)dy + 70000 <= 80000) {
                    field_802E83D8 = player_actor->x;
                    MONK->velocity_x = 0;
                    MONK_START_REACTION(0);
                    /* This is the list successor even when the clone fails. */
                    g_current_controller->args[4] = (u32)g_current_controller->next;
                    controller_clone_alloc(0x15, earth_monk_strike_effect);
                    for (j = 0; j < 18; j++) {
                        FLIGHT_STEP();
                        if (j == 0)
                            animation_rate_advance();
                        controller_wait(2);
                    }
                } else {
                    FLIGHT_STEP();
                    animation_rate_advance();
                    controller_wait(2);
                }
            }
            /* GCC discards this conditional store but keeps the observed
             * read of the prior word at sp+0x74. Both paths replace it. */
            if (motion && previous)
                previous = motion;
            previous = motion;
        } while ((ABS(dx) > radius && g_stage_selector < 7) ||
                 !motion || random_permille(500) == 0x8000);

        MONK->velocity_x = 0;
        offset = table[1];
        g_current_controller->stream = (byte *)(flying_monk_file + offset);
        for (i = 0; i < transition_frames * 2; i++) {
            FLIGHT_STEP();
            animation_rate_advance();
            controller_wait(2);
        }

        /* During the fade, a change in health triggers the death sequence. */
        MONK->palette = fade_palette - PALETTE_BIAS;
        MONK->flags |= 0x2000;
        MONK->velocity_y = 0;
        MONK->acceleration_y = 0;
        wess_stop_tag(variant + 3);
        if (NEAR_PLAYER)
            sfx_play_panned(0xB3, variant + 3, sfx_pan_from_view());
        offset = table[2];
        g_current_controller->stream = (byte *)(flying_monk_file + offset);
        for (i = 0; i < fade_frames * 2; i++) {
            if (g_current_controller->health != MONK_FLIGHT_HEALTH)
                earth_finish_flying_monk(table, 1, palette, fade_palette);
            animation_rate_advance();
            controller_wait(2);
        }
        if (g_current_controller->health != MONK_FLIGHT_HEALTH)
            earth_finish_flying_monk(table, 1, palette, fade_palette);
        MONK->flags |= 0x20;
        g_current_controller->action = 0x502;
        /* Keep the single wait in its own loop block for GCC 2.7.2. */
        do {
            controller_wait(120);
        } while (0);
        MONK->flags &= ~0x20;
        g_current_controller->action = 0x700;
        MONK->x = (u32)origin + random_spread(radius);
        MONK->y = g_current_controller->args[0] << 8;
        if (NEAR_PLAYER)
            sfx_play_panned(0xB3, variant + 3, sfx_pan_from_view());

        offset = table[3];
        g_current_controller->stream = (byte *)(flying_monk_file + offset);
        for (i = 0; i < fade_frames * 2; i++) {
            animation_rate_advance();
            controller_wait(2);
        }
        if (g_current_controller->health != MONK_FLIGHT_HEALTH)
            earth_finish_flying_monk(table, 0, palette, fade_palette);

        MONK->palette = palette - PALETTE_BIAS;
        MONK->flags &= ~0x2000;
        MONK->velocity_y = 0;
        MONK->acceleration_y = 0x1400;
        offset = table[4];
        g_current_controller->stream = (byte *)(flying_monk_file + offset);
        for (i = 0; i < transition_frames * 2; i++) {
            FLIGHT_STEP();
            animation_rate_advance();
            controller_wait(2);
        }
    }
}
