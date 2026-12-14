#include "action_calls.h"
extern void temple_802EE178(void), temple_802EDFBC(void), temple_802F0AD0(void);
extern void pickup_presentation_spawn(void), func_8002B08C(void), func_8003BA64(void);
extern void func_8002B394(u16, u16, u32, u32), player_set_horizontal_velocity(byte *, u32);
extern int func_8002B1F8(void);
extern void func_8005EF5C(int, byte *, int, int, int, int), func_8002B574(void);
extern byte field_8009F988[], field_800B1318[];
extern int *scene_trigger;
extern byte *field_800C2568;
extern signed char field_801AE581, field_801AE589;
extern short field_801AE728;
extern u16 g_stage_selector;

/* Installed as the saved player action at Temple 802EE074–802EE080.
 * Stream termination here tests a complete word, including its low bytes. */
void temple_802EE1BC(void)
{
    byte *trigger;
    Actor *player;
    int sound;
    u16 side;
    int i;

    func_8002B05C(g_current_controller->actor, (int)field_8009F988);
    field_800BF308 = 1;
    field_801AE581 = 1;
    g_current_controller->action = 0x304;
    sound = func_80016008(500) != 0x8000 ? 0x37 : 0x36;
    gameplay_sfx_wrapper(sound, 0, func_80064FA4());
    g_current_controller->action = 0x30D;
    g_player_controller->field6B2 = 0;
    player_actor->y = (u32)scene_trigger[0x310 / 4] << 8;
    i = 0;
    player_actor->x = (u32)scene_trigger[0x30C / 4] << 8;
    player_actor->phase = 0;
    player_actor->step = 0;
    player_actor->field3C = (int)player_actor->y;
    player_actor->field38 = (int)player_actor->x;
    g_current_controller->floor_y = player_actor->y;
    g_current_controller->action = 0x30D;
    g_current_controller->field6B2 = 0;
    scene_trigger[0x320 / 4] = 0;
    func_8002FE54(1U, 7);
    animation_rate_init(3U);
    do {
        i += 1;
        animation_rate_advance();
        controller_wait(2);
    } while (i < 0xA);
    if (*(u32 *)g_current_controller->stream != 0) {
        do {
            animation_rate_advance();
            if (func_8002B1F8() == 2) {
                field_800BF308 = 0;
                g_current_controller->action = 0x303;
                controller_clone_alloc(0x15, temple_802EE178);
                controller_clone_alloc(0x15, temple_802EDFBC);
                gameplay_sfx_wrapper(0x2C, 0, func_80064FA4());
                func_8002B08C();
                func_8002B394(0x1A, 0x1B, 0xFFFC6667, 0xFFF9B334);
            }
            if (*g_player_controller->input & 0x2000) {
                trigger = field_800C2568;
                *(int *)((byte *)scene_trigger + 0x53C) = 0;
                *(int *)((byte *)scene_trigger + 0x668) = 0;
                field_801AE589 = 1;
                *(int *)(trigger + 0x67C) += 0x37;
                gameplay_sfx_wrapper(0x2C, 0, func_80064FA4());
                player = player_actor;
                side = (player->render & 0x10) ? 27 : 26;
                g_player_controller->action = 0x308;
                player_actor->flags &= ~0x10;
                controller_clone_alloc(0x15, temple_802F0AD0);
                g_player_controller->args[4] = (u32) &func_8002B574;
                g_player_controller->args[7] = 5;
                player_set_horizontal_velocity((byte *) player_actor, 0x19333U);
                func_800321D0(player_actor, 0xD, 0xFFF4B852, 0x7851, 2, side);
                gameplay_sfx_wrapper(0x233, 0, func_80064FA4());
                gameplay_sfx_wrapper(0x2C, 0, func_80064FA4());
                player_set_horizontal_velocity((byte *) player_actor, 0x39999U);
                func_800321D0(player_actor, 0xD, 0xFFF4B852, 0x7851, 2, -1);
                player_actor->flags |= 0x10;
                gameplay_sfx_wrapper(0x35, 0, func_80064FA4());
                func_8003BA64();
                g_current_controller->actor = 0;
                func_8005EF5C(5, field_800B1318, player_actor->x - 0x1E00, player_actor->y, 0, 0x10);
                g_current_controller->actor = 0;
                func_8005EF5C(5, field_800B1318, player_actor->x + 0x1E00, player_actor->y, 0, 0x10);
                field_800BF308 = 0;
                g_stage_selector = 2;
                g_current_controller->actor = player_actor;
                scene_trigger[0x488 / 4] = 0;
                controller_clone_alloc(0x15, pickup_presentation_spawn);
                field_801AE728 = 0;
                func_800328FC(player_actor);
            }
            controller_wait(1);
        } while (*(u32 *)g_current_controller->stream != 0);
    }
}
