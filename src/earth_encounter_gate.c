#include "action_calls.h"
#include "scene_trigger.h"

typedef struct {
    byte pad[0xC];
    int fieldC, field10, field14;
    int frame[8];
    short field38, count;
    int *frames;
    int field40, index;
} Region;

typedef struct {
    int field0, field4;
    byte pad8[0x34];
} Record3C;

extern Region *field_80111FF8;
extern Record3C *field_802E729C;
extern int field_800EEC1C;
extern byte field_802C1870[];
extern short field_802F5E38;
extern void camera_shake_single_tick(void);
extern int scene_advance_from_source(int, int), scene_reverse_from_source(int, int);
extern void func_80064C18(int, int, int);
extern signed char func_800650EC(int);
extern void func_8006A9C8(void);
extern void wess_play_tagged_event_with_params(int, int, int);
extern void wess_stop_tag(int);
extern void func_802EF3F0(void);
extern short g_stage_selector;
extern void pickup_action(void);
extern Trigger *scene_trigger;

#define RESET() \
    field_80111FF8[0x40A].index = 0; \
    field_80111FF8[0x40A].fieldC = field_80111FF8[0x40A].frame[5]; \
    field_80111FF8[0x40A].field10 = field_80111FF8[0x40A].frame[6]; \
    field_80111FF8[0x40A].field14 = field_80111FF8[0x40A].frame[7]

void earth_run_encounter_gate(void)
{
    int saved0, saved4;
    int i, frame;
    register int previous __asm__("$17");

    if (g_stage_selector != 4) {
        /* A count <= 2 skips every write to s1 before the reverse loop. */
        __asm__("" : "=r"(previous));
        frame = previous;
        RESET();
        scene_advance_from_source(0x40A, 0x390);
        do {
            controller_wait(4);
        } while (field_802F5E38);
        controller_wait(120);
        saved0 = field_802E729C[32].field0;
        saved4 = field_802E729C[32].field4;
        i = 1;
        func_80064C18(0xCA, 0, func_800650EC(field_80111FF8[0x40A].frame[5]));
        for (; i < field_80111FF8[0x390].count - 1; i++) {
            frame = scene_advance_from_source(0x40A, 0x390);
            if (frame < 18)
                field_802E729C[32].field0 += 5;
            if (frame == 18) {
                field_802E729C[32].field0 -= 90;
                field_802E729C[32].field4 -= 287;
            }
            controller_wait(4);
        }
        while (player_actor->x <= 0x1B2777 ||
               (((g_player_controller->action != 0x303) & (g_player_controller->action != 0x305)) &&
                ((g_player_controller->action != 0x307) & (g_player_controller->action != 0x30E))))
            controller_wait(2);
        field_800EEC1C = 1;
        g_player_controller->request = 0;
        install_action(g_player_controller, pickup_action);
        func_80064C18(0xCA, 0, func_800650EC(field_80111FF8[0x40A].frame[5]));
        while (frame >= 2) {
            frame = scene_reverse_from_source(0x40A, 0x390);
            controller_wait(2);
        }
        g_current_controller->args[6] = 1;
        g_current_controller->args[7] = 1;
        controller_clone_alloc(0x15, camera_shake_single_tick);
        field_800BF308 = 0;
        field_800EEC1C = 0;
        field_802E729C[32].field0 = saved0;
        field_802E729C[32].field4 = saved4;
    } else {
        RESET();
    }
    wess_stop_tag(1);
    wess_play_tagged_event_with_params(0x21F, 1, (int)field_802C1870);
    controller_clone_alloc(0x15, func_8006A9C8);
    controller_clone_alloc(0x15, func_802EF3F0);
    scene_trigger[12].active = 1;
    controller_exit_current();
}
