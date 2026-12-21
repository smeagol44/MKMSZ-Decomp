#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"

extern int actor_top_fixed(Actor *);
extern byte earth_802F5520;
extern int field_8009A8E4;
extern byte field_8009F988[], field_800C2458[], field_801AE580[];
extern short field_8009FBE8, field_800BF286, field_801114EC;
extern int field_800EEC1C;
extern int field_80111E44[2];
extern void func_80035FC0(void), camera_shake_single_tick(void);
extern int scene_advance_frame(int), scene_reverse_from_source(int, int);
extern void func_80064C18(int, int, int);
extern signed char func_800650EC(int);
extern void wess_stop_tag(int), pickup_action(void);
extern u16 g_stage_selector, pickup_state;
extern Trigger *scene_trigger;
extern u32 stage_awards;
extern void func_802EF3F0(void), earth_cycle_wall_spikes(void);
extern StageSound field_80111EB8;
extern short field_802F5974[], field_802F5C2C[], field_802F5C58[];
extern int field_802F5E40;

typedef struct {
    byte pad0[0xC];
    int initialX, initialY, initialZ;
    byte pad18[0x14];
    int x, y, z;
    byte pad38[0xC];
    int index;
} Region;
typedef struct {
    int x, y;
    byte pad8[0x34];
} Record3C;
extern Region *field_80111FF8;
extern Record3C *field_802E729C;

#define START_PAIR() \
    g_current_controller->args[6] = (u32)field_802F5C2C; \
    g_current_controller->args[7] = 0; \
    controller_clone_alloc(0x53, earth_cycle_wall_spikes); \
    g_current_controller->args[6] = (u32)field_802F5C58; \
    g_current_controller->args[7] = 60; \
    controller_clone_alloc(0x53, earth_cycle_wall_spikes)
#define START_SOUND(n) \
    field_80111EB8.params.kind = 0; \
    func_80064EC8(0xA7, 10, func_800650EC(field_80111FF8[n].x), &field_80111EB8.params)
#define UPDATE_SOUND(n) \
    field_80111EB8.params.field5 = func_800650EC(field_80111FF8[n].x); \
    wess_queue_tag_update(10, &field_80111EB8)
#define END_SOUND(n) \
    wess_stop_tag(10); \
    func_80064C18(0xA8, 0, func_800650EC(field_80111FF8[n].x)); \
    g_current_controller->args[6] = 1; \
    g_current_controller->args[7] = 2; \
    controller_clone_alloc(0x15, camera_shake_single_tick)

void earth_run_later_lift_sequence(void)
{
    int i, j, oldX, oldY, top, raised;

    if ((short)g_stage_selector >= 5) {
        field_80111FF8[0x40A].index = 0;
        field_80111FF8[0x40A].initialX = field_80111FF8[0x40A].x;
        field_80111FF8[0x40A].initialY = field_80111FF8[0x40A].y;
        field_80111FF8[0x40A].initialZ = field_80111FF8[0x40A].z;
        scene_reverse_from_source(0x40A, 0x390);
        field_802E729C[32].y = 0xDE1;
        scene_trigger[12].active = 1;
        raised = (signed char)earth_802F5520;
        if (!raised)
            controller_clone_alloc(0x15, func_802EF3F0);
    }
    if ((short)g_stage_selector >= 6) {
        field_80111FF8[0xD2].y -= 15;
        field_80111FF8[0xDC].y -= 15;
        START_PAIR();
        for (i = 0; i < 15; i++) {
            for (j = 0; j < 4; j++)
                scene_advance_frame(field_802F5974[j]);
        }
        scene_trigger[11].active = 1;
        field_800C2458[0x13] = 0;
        field_801AE580[0x29] = 1;
        field_80111FF8[0x394].y = -0xE80;
        field_80111FF8[0x395].y = -0xE80;
        field_80111FF8[0xD2].y -= 5000;
        field_80111FF8[0xDC].y -= 5000;
        field_802F5E40 = 0;
        field_802E729C[35].y -= 5000;
    } else {
        field_80111FF8[0xD2].y -= 15;
        field_80111FF8[0xDC].y -= 15;
        while (!(stage_awards & 2))
            controller_wait(2);
        controller_wait(6);
        pickup_state = 0;
        g_stage_selector = 6;
        START_PAIR();
        field_800EEC1C = 1;
        actor_set_input_map(player_actor, (int)field_8009F988);
        field_800BF308 = 1;
        controller_wait(30);
        trigger_window.x_mode = 1;
        oldX = field_80111E44[0];
        field_8009FBE8 = 1;
        field_80111E44[0] = trigger_window.max_x = trigger_window.min_x = scene_trigger[11].x * 256;
        trigger_window.y_mode = 1;
        oldY = field_80111E44[1];
        field_80111E44[1] = trigger_window.min_y = trigger_window.max_y = field_800C2568[14].field4 * 256 - field_8009A8E4;
        g_player_controller->request = 0;
        install_action(g_player_controller, pickup_action);
        controller_wait(60);
        func_80064C18(0xCB, 0, 0x3F);
        for (i = 0; i < 15; i++) {
            for (j = 0; j < 4; j++)
                scene_advance_frame(field_802F5974[j]);
            controller_wait(4);
        }
        controller_wait(60);
        field_800BF286 = 1;
        field_801114EC = 1;
        field_802F5E40 = 0;
        field_8009FBE8 = 0;
        field_800EEC1C = 0;
        scene_trigger[11].active = 1;
        trigger_window.x_mode = 1;
        field_80111E44[0] = trigger_window.max_x = trigger_window.min_x = oldX;
        trigger_window.y_mode = 1;
        field_80111E44[1] = trigger_window.min_y = trigger_window.max_y = oldY;
        controller_wait(120);
        field_801AE580[0x29] = 1;
        field_800C2458[0x13] = 0;
        field_80111FF8[0x394].y = -0xE80;
        field_80111FF8[0x395].y = -0xE80;
        START_SOUND(0xD2);
        for (i = 0; i < 1000; i++) {
            field_80111FF8[0xD2].y -= 5;
            field_80111FF8[0xDC].y -= 5;
            field_802E729C[35].y -= 5;
            UPDATE_SOUND(0xD2);
            if (!g_player_controller->field6B0 &&
                player_actor->x < (field_80111FF8[0xD2].x + 0xAE) * 256 &&
                player_actor->x > (field_80111FF8[0xD2].x - 0xAE) * 256) {
                top = (actor_top_fixed(player_actor) >> 8) - player_actor->fieldD8 * 2;
                if (top < field_80111FF8[0xD2].y + 0x67) {
                    int delta = top - 0x67;
                    player_actor->field3C = player_actor->y;
                    player_actor->y += field_80111FF8[0xD2].y - delta;
                    if ((int)player_actor->phase < 0)
                        player_actor->phase = 0;
                }
            }
            controller_wait(2);
        }
        END_SOUND(0xD2);
    }
    while (!(stage_awards & 4))
        controller_wait(2);
    controller_wait(6);
    pickup_state = 0;
    func_80064C18(0xA9, 0, func_800650EC(field_80111FF8[0x394].x));
    START_SOUND(0x394);
    for (i = 0; i < 74; i++) {
        field_80111FF8[0x394].y += 5;
        field_80111FF8[0x395].y += 5;
        UPDATE_SOUND(0x394);
        controller_wait(1);
    }
    END_SOUND(0x394);
    field_800C2458[0x1E] = 0;
    while (g_player_controller->action != 0x303 ||
           (player_actor->x >> 8) < 0x1933 || (player_actor->y >> 8) != -0xD80)
        controller_wait(2);
    g_current_controller->arg0 = 1;
    func_80035FC0();
}
