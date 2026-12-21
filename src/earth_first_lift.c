#include "action_calls.h"
#include "stage_sound.h"
#include "trigger_switch.h"

extern int actor_top_fixed(Actor *);
extern void controller_remove_masked(u16, u16);
extern byte field_8009F988[], field_800C2458[];
extern short field_802F5C2C[], field_802F5C58[];
extern void func_80035578(void), func_80036964(void), camera_shake_single_tick(void);
extern int scene_advance_frame(int);
extern void func_80064C18(int, int, int);
extern signed char func_800650EC(int);
extern void wess_stop_tag(int);
extern void earth_cycle_wall_spikes(void), earth_run_later_lift_sequence(void), func_802F1F00(void), earth_open_first_award_gate(void);
extern u16 g_stage_selector;
extern Trigger *scene_trigger;
extern u32 stage_awards;
/* Same pointer word as player_actor. The original reloads it inside the
 * negative-index path before clearing +E8. Keep the two reads distinct. */
extern Actor *earth_player_reload;
extern StageSound field_80111EB8;

typedef struct {
    byte pad0[0x2C];
    int x, y, z;
    u16 field38;
    byte pad3A[0xA];
    int index;
} Region;
typedef struct {
    int x, y;
    byte pad8[0x34];
} Record3C;
typedef struct {
    byte pad0[0x42];
    u16 field42;
    byte pad44[0x74];
} ViewB8;
extern Region *field_80111FF8;
extern Record3C *field_802E729C;
extern ViewB8 *field_80111FF0, D_80111530[];

#define PLATFORM field_80111FF8[0x54]
#define PLAYER_TOP ((actor_top_fixed(player_actor) >> 8) - player_actor->fieldD8 * 2)
#define OVERLAP (actor_left_fixed(player_actor) < (PLATFORM.x + 0xAE) * 256 && \
                 actor_right_fixed(player_actor) > (PLATFORM.x - 0xAE) * 256)
#define MOVE_PAIR(amount) \
    PLATFORM.y += amount; \
    field_80111FF8[0xDA].y += amount; \
    field_802E729C[20].y += amount; \
    field_802E729C[34].y += amount
#define NEXT_PHASE() \
    controller_remove_masked(0x180, 0xFFFF); \
    field_80111FF0->field42 -= 0x1356; \
    g_current_controller->args[6] = 0; \
    g_current_controller->args[7] = (u32)D_80111530; \
    controller_clone_alloc(0x180, func_80036964); \
    controller_clone_alloc(0x15, earth_run_later_lift_sequence); \
    controller_exit_current()

void earth_run_first_lift(void)
{
    int i, top, floor, gap, delta;
    field_80111FF8[0x390].index = 0;
    scene_advance_frame(0x390);
    if ((short)g_stage_selector >= 3) {
        scene_trigger[1].active = 1;
        field_802E729C[14].x = 0x370;
        PLATFORM.field38 = field_80111FF8[0x391].field38 + 1;
        scene_trigger[16].active = 1;
        MOVE_PAIR(0x14FF);
        field_80111FF8[0xBC].y = 0x73;
        field_80111FF8[0xDB].y = 0x73;
        controller_wait(4);
        NEXT_PHASE();
    }
    field_800C2458[0x22] = 0;
    while (!g_player_controller->field6B0 || PLAYER_TOP < 0) {
        if (!g_player_controller->field6B0 && OVERLAP) {
            top = PLAYER_TOP;
            if (top < PLATFORM.y + 0x67 && g_player_controller->field6B2) {
                int adjustment = top - 0x67;
                player_actor->field3C = player_actor->y;
                player_actor->y += PLATFORM.y - adjustment;
                if ((int)player_actor->phase < 0)
                    player_actor->phase = 0;
            }
        }
        controller_wait(1);
    }

    g_current_controller->args[6] = (u32)field_802F5C2C;
    g_current_controller->args[7] = 0;
    controller_clone_alloc(0x53, earth_cycle_wall_spikes);
    g_current_controller->args[6] = (u32)field_802F5C58;
    g_current_controller->args[7] = 60;
    controller_clone_alloc(0x53, earth_cycle_wall_spikes);
    controller_clone_alloc(0x15, earth_open_first_award_gate);
    field_80111EB8.params.kind = 0;
    func_80064EC8(0xA7, 10, func_800650EC(PLATFORM.x), &field_80111EB8.params);
    for (i = 0; i < 0x433 && !(stage_awards & 1); i++) {
        MOVE_PAIR(5);
        field_80111EB8.params.field5 = func_800650EC(PLATFORM.x);
        wess_queue_tag_update(10, &field_80111EB8);
        if (!g_player_controller->field6B0 && OVERLAP) {
            top = PLAYER_TOP;
            if (top < PLATFORM.y + 0x67 &&
                (g_player_controller->field6B2 || (int)player_actor->fieldE8 < 0)) {
                if ((int)player_actor->fieldE8 < 0) {
                    RecordB8 *p = &field_800C2568[~(int)player_actor->fieldE8];
                    p->field94 &= ~0x800;
                    earth_player_reload->fieldE8 = 0;
                }
                delta = top - 0x67;
                player_actor->field3C = player_actor->y;
                player_actor->y += PLATFORM.y - delta;
                if ((int)player_actor->phase < 0)
                    player_actor->phase = 0;
                floor = field_800C2568[13].field4 * 256;
                if (player_actor->y > floor) {
                    g_player_controller->floor_y = floor;
                    player_actor->y = floor;
                    g_player_controller->field6B2 = 0;
                    actor_clear_motion(player_actor);
                }
                top = PLAYER_TOP;
            }
            if (i == 0x3F0)
                field_800C2458[0x14] = 0;
            if (player_actor->y == field_800C2568[13].field4 * 256 && top < PLATFORM.y + 0x67) {
                int y = field_800C2568[13].field4 - 0x67;
                gap = (y - PLATFORM.y) >> 1;
                if (gap < 0x43)
                    g_player_controller->args[6] = 2;
                else if (gap < 0x52)
                    g_player_controller->args[6] = 3;
                else
                    g_player_controller->args[6] = 1;
                install_action(g_player_controller, func_802F1F00);
                if (i == 0x414)
                    func_80064C18(0xB8, 0, 0x3F);
                if (i == 0x421)
                    func_80064C18(0xB8, 0, 0x3F);
                if (i == 0x42E)
                    func_80064C18(0xB7, 0, 0x3F);
                if (i == 0x432) {
                    func_80064C18(0x1A, 0, 0x3F);
                    g_player_controller->field654 = 0;
                    g_player_controller->action = 0x502;
                    player_actor->flags |= 0x20;
                    actor_set_input_map(player_actor, (int)field_8009F988);
                    field_800BF308 = 1;
                }
            }
        }
        controller_wait(1);
    }
    wess_stop_tag(10);
    if (!(stage_awards & 1)) {
        func_80064C18(0xA8, 0, func_800650EC(PLATFORM.x));
        g_current_controller->args[6] = 1;
        g_current_controller->args[7] = 2;
        controller_clone_alloc(0x15, camera_shake_single_tick);
    }
    field_80111FF8[0xBC].y = 0x73;
    field_80111FF8[0xDB].y = 0x73;
    if (g_player_controller->action == 0x502)
        func_80035578();
    NEXT_PHASE();
}
