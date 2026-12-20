#include "action_calls.h"
#include "stage_sound.h"

typedef struct { byte pad[0x44]; int frame; } Pose;
extern Pose *field_8010BCA0;
extern Actor *field_802C1900;
extern byte *field_802E829C;
extern void pad_schedule_pulses(short priority, short b, short c, short d, u16 e, u16 f, u16 g, u16 h);
extern void camera_shake_single_tick(void);
extern void func_8004E6A8(void);
extern signed char func_80065200(int x);
extern int func_800672B0(void);
extern void func_80067CD0(byte *base, int index);
extern void func_8006BCD0(void);
/* The resident call selects the Earth overlay's proximity test on the
 * documented Earth encounter route. */
extern int overlay_target_802EF288(void);
extern int view_scale;
extern StageSound D_802C1188;
extern int field_8009FC54;
extern short field_800ED938;

extern int actor_top_fixed(Actor *a);
extern int func_80015F80(unsigned int n);
extern int func_80015FD8(int limit);
extern int func_8002E1FC(Controller *c, u16 *damage);
extern void func_80053988(void);
extern void func_80057980(void);
extern int func_8005F368(int index, byte *source, int x, int y, int layer, int flags);
extern void func_80064C18(int slot, int arg, int value);
extern void func_80068D14(void);
extern void palette_release(short id);
extern byte *pickup_resources;
extern void texture_release(int id);

void func_80068DC4(void)
{
    u16 damage;
    short hit = 0;
    int sound;

    controller_wait((func_80015F80(15) * 4) & 0xFFFC);
    /* 8005F368 binds the new actor on success. The failure path exits
     * the current process via the non-returning scheduler handoff. */
    if (!func_8005F368(11, pickup_resources + 0x1B48,
                        player_actor->x + func_80015FD8(50) * 0xA00,
                        player_actor->y - 0x1B800, 0, 0))
        controller_exit_current();

    g_current_controller->actor->field4C = func_80015F80(0x1000) - 1;
    g_current_controller->actor->field50 = 0;
    g_current_controller->actor->field54 = 0;
    g_current_controller->actor->phase = 100000;
    while (g_current_controller->actor->y < 0xF0000) {
        if (g_current_controller->actor->y + 0xD800 > actor_top_fixed(player_actor) &&
            g_current_controller->actor->x > actor_left_fixed(player_actor) &&
            g_current_controller->actor->x < actor_right_fixed(player_actor) &&
            g_player_controller->action != 0x502) {
            hit = 1;
            if (g_player_controller->action == 0x700 || g_player_controller->action == 0x701) {
                int amount = difficulty + 2;
                damage = amount;
            } else {
                damage = (difficulty + 2) * 2;
            }
            /* 8002E1FC may change the halfword before the comparison. */
            func_8002E1FC(g_player_controller, &damage);
            if (g_player_controller->field6B2) {
                player_actor->phase += 0x2D1EB;
                func_80064C18(0x11, 0, func_80064FA4());
                func_80057980();
            } else if ((short)damage == 4) {
                g_player_controller->saved_entry = func_80053988;
                actor_install_reaction((int)func_80053988, g_player_controller);
            } else {
                g_player_controller->saved_entry = func_80068D14;
                actor_install_reaction((int)func_80068D14, g_player_controller);
            }
            break;
        }
        g_current_controller->actor->phase += 50000;
        animation_advance((byte *)g_current_controller->actor);
        controller_wait(4);
    }
    g_current_controller->actor->phase = 0;
    if (!hit) g_current_controller->actor->y = 0xF0000;
    sound = func_80015F80(4) + 0xBB;
    func_80064C18(sound, 0, func_80064FA4());
    g_current_controller->stream = pickup_resources + ((u32 *)pickup_resources)[12];
    animation_play_phase(4);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release((short)g_current_controller->actor->texture_copy);
    palette_release(g_current_controller->actor->palette + 0x80);
    controller_exit_current();
}

void func_80069164(void)
{
    int i, frame;
    u32 *stream, word;

    func_80067CD0(field_802E829C, 4);
    stream = (u32 *)g_current_controller->stream;
    field_800ED938 = 1;
    field_8010BCA0->frame = 0;
    do {
        frame = func_800672B0();
        if (frame == 28) {
            /* 80037CA0 uses this word as a sentinel. Restore the scene
             * actor before taking the next animation step. */
            g_current_controller->actor = (Actor *)1;
            g_current_controller->args[6] = 2;
            g_current_controller->args[7] = 2;
            controller_clone_alloc(0x15, camera_shake_single_tick);
            D_802C1188.params.kind = 0x100;
            D_802C1188.message[11] = 1;
            func_80064EC8(0xBA, 0, func_80065200(field_802C1900->x), &D_802C1188.params);
            if (!overlay_target_802EF288() && view_scale == 0x200) {
                for (i = 0; i < 15; i++)
                    controller_clone_alloc(0x15, func_80068DC4);
            }
            g_current_controller->args[6] = 6;
            controller_clone_alloc(0x15, func_8006BCD0);
            g_current_controller->args[6] = 11;
            controller_clone_alloc(0x15, func_8006BCD0);
            pad_schedule_pulses(5, 60, 6, 3, 0, 6, 5, 2);
            g_current_controller->actor = field_802C1900;
        }
        if (frame >= 28 && field_8009FC54 && g_player_controller->action != 0x503 &&
            overlay_target_802EF288() && !g_player_controller->field6B2) {
            g_player_controller->args[6] = player_actor->x;
            g_player_controller->saved_entry = func_8004E6A8;
            actor_install_reaction((int)func_8004E6A8, g_player_controller);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xFF00) |
                            ((word << 8) & 0xFF0000) | (word << 24)) - 1) ||
             overlay_target_802EF288());
    field_800ED938 = 0;
}
