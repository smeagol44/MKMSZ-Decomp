#include "model_grid.h"
#include "action_calls.h"
#include "scene_trigger.h"

typedef struct {
    /* Current position within the 0x48-byte record, as in temple_b.c. */
    byte pad0[0x2C];
    int x, y;
    byte pad34[6];
    short count;
    byte pad3C[8];
    union { int index; struct { short hi, lo; } pair; } step;
} Region;

typedef struct {
    short id, other, flag;
} RegionEntry;

/* This path writes 1 and 0, even though other callers compare the
 * same word with controller addresses. */
extern short scripted_uppercut_state;
extern int gameplay_hold;
extern int trigger_window_words[];
extern Region *scene_objects;
extern Controller *boss_controller;
extern byte *player_package;
extern int scene_advance_from_source(int id, int other);
extern int scene_reverse_from_source(int id, int other);
extern void sfx_play_panned(int slot, int arg, int value);
extern signed char sfx_pan_at_world_x(int x);
extern signed char sfx_pan_at_fixed_x(int x);
extern void wess_stop_tag(int);
extern short g_stage_selector;
extern void pickup_action(void);
extern void player_set_horizontal_velocity(byte *actor, u32 velocity);
extern Trigger *scene_trigger;
extern byte D_801AE583[];
extern short enemy_command_signals;
extern Trigger *scene_blocks;
extern RegionEntry field_802F1A5C[4];
extern byte scene_block_active[];

typedef struct {
    short value;
    byte pad[6];
} SlotView;
extern SlotView field_801AE720[];
extern Controller *field_802909E0;
extern void remove_active_opponents(void);

#define ENTRY(i) field_802F1A5C[i]
#define REC(i) scene_objects[ENTRY(i).id]
#define LIMIT(i) (scene_objects[ENTRY(i).other].count - 1)
#define GATE ENTRY(3)
#define MOVING REC(3)
#define READY (player_actor->x <= -0x177000 && \
    (g_player_controller->action == 0x303 || g_player_controller->action == 0x305 || \
     g_player_controller->action == 0x307 || g_player_controller->action == 0x30E))

/* The last entry can be reached both by a direct call and as a process. */
void temple_run_final_gate(void)
{
    Controller *controller;
    short step;
    u32 offset;

    while (g_stage_selector != 3 && !READY) {
        if (g_stage_selector == 2 && player_actor->x <= -0x177000 && !g_player_controller->airborne_ticks)
            gameplay_hold = 1;
        controller_wait(2);
    }
    gameplay_hold = 1;
    enemy_command_signals |= 8;
    scene_trigger[28].active = 0;
    g_player_controller->request = 0;
    install_action(g_player_controller, pickup_action);
    scene_blocks[21].height += 900U;
    D_801AE583[0] = 0;
    if (g_stage_selector != 3) {
        sfx_play_panned(0x3C, 10, sfx_pan_at_world_x(MOVING.x));
        step = MOVING.step.pair.lo;
        while (step >= 2) {
            step = scene_reverse_from_source(GATE.id, GATE.other);
            controller_wait(2);
        }
        wess_stop_tag(10);
        scene_block_active[GATE.flag] = 1;
        if (!(player_actor->render & 0x10)) {
            offset = ((u32 *)player_package)[3];
            g_player_controller->animation_period = 1;
            g_player_controller->timer = 1;
            g_player_controller->stream = player_package + offset;
            controller_wait(8);
        }
        offset = ((u32 *)player_package)[1];
        g_player_controller->animation_period = 3;
        g_player_controller->timer = 1;
        g_player_controller->stream = player_package + offset;
        player_set_horizontal_velocity((byte *)player_actor, -0x2ECC0U);
        while (player_actor->x > -0x1A5B00)
            controller_wait(2);
        scene_trigger[28].active = 1;
        trigger_window_words[0] = 0;
        trigger_window_words[1] = 8;
    }
    /* Reuse the address temporary for the stream offset. The stock
     * index-zero path separately reloads the base for the addition. */
    offset = (u32)player_package;
    offset = *(u32 *)offset;
    g_player_controller->animation_period = 3;
    g_player_controller->timer = 1;
    g_player_controller->stream = player_package + offset;
    player_set_horizontal_velocity((byte *)player_actor, 0);

    for (;;) {
        controller = controller_find_masked(2, 0xFFFF);
        if (controller && controller->actor->kind == 0x12)
            break;
        controller = controller_find_masked(3, 0xFFFF);
        if (controller && controller->actor->kind == 0x12)
            break;
        controller_wait(2);
    }
    boss_controller = controller;
    if (g_stage_selector != 3) {
        controller_wait(60);
        sfx_play_panned(0x44, 0, sfx_pan_at_fixed_x(controller->actor->x));
        controller_wait(180);
    }
    sfx_play_panned(0x3F, 0, 0x3F);
    controller_wait(60);
    g_stage_selector = 3;
    model_grid_gate = MODEL_GRID_INHIBIT;
    gameplay_hold = 0;
    scene_trigger[28].active = 0;
    trigger_window_words[0] = 0;
    trigger_window_words[1] = 0x40;
    while (scripted_uppercut_state)
        controller_wait(2);
    controller_wait(240);
    while (!READY)
        controller_wait(2);
    boss_controller = 0;
    gameplay_hold = 1;
    g_player_controller->request = 0;
    install_action(g_player_controller, pickup_action);
    sfx_play_panned(0x3C, 10, sfx_pan_at_world_x(MOVING.x));
    MOVING.step.index = 0;
    step = 0;
    while (step < LIMIT(3)) {
        step = scene_advance_from_source(GATE.id, GATE.other);
        controller_wait(2);
    }
    wess_stop_tag(10);
    scene_block_active[GATE.flag] = 0;
    gameplay_hold = 0;
    model_grid_gate = 0;
    controller_exit_current();
}

#define DELTA(a, b) ((int)((u32)(a) - (b)))
#define DIST(a, b) (DELTA(a, b) >= 0 ? DELTA(a, b) : DELTA(b, a))

void temple_monitor_gates(void)
{
    short i, step;
    u16 action;

    enemy_command_signals = 0;
    scripted_uppercut_state = 0;
    field_802909E0 = 0;
    REC(0).step.index = REC(1).step.index = REC(2).step.index = REC(3).step.index = 0;
    if (g_stage_selector >= 3) {
        scene_reverse_from_source(ENTRY(2).id, ENTRY(2).other);
        scene_block_active[ENTRY(2).flag] = 0;
        if (g_stage_selector >= 4) {
            scene_reverse_from_source(ENTRY(3).id, ENTRY(3).other);
            scene_block_active[ENTRY(3).flag] = 0;
            scene_trigger[28].active = 0;
            controller_exit_current();
        }
        scripted_uppercut_state = 1;
        temple_run_final_gate();
    }

    /* Slot 3 waits for the other two controllers to leave. Breaking
     * out of the scan restarts at slot 0 without the normal wait. */
    for (;;) {
        for (i = 0; i < 4; i++) {
            if (!scripted_uppercut_state && !((enemy_command_signals >> i) & 1) &&
                DIST(REC(i).x, player_actor->x >> 8) < 100 &&
                DIST(REC(i).y, player_actor->y >> 8) < 100) {
                action = g_player_controller->action;
                if (action == 0x303 || action == 0x305 || action == 0x307 || action == 0x30E) {
                    if (i == 3 && (controller_find_masked(2, 0xFFFF) || controller_find_masked(3, 0xFFFF)))
                        break;
                    sfx_play_panned(0x3C, 10, sfx_pan_at_world_x(REC(i).x));
                    gameplay_hold = 1;
                    g_player_controller->request = 0;
                    install_action(g_player_controller, pickup_action);
                    step = 0;
                    while (step < LIMIT(i)) {
                        step = scene_advance_from_source(ENTRY(i).id, ENTRY(i).other);
                        controller_wait(2);
                    }
                    wess_stop_tag(10);
                    scene_block_active[ENTRY(i).flag] = 0;
                    gameplay_hold = 0;
                    if (i == 3) {
                        controller_clone_alloc(0x15, temple_run_final_gate);
                        scripted_uppercut_state = 1;
                        /* The original reuses the scan index here. */
                        for (i = 0; i < 8; i++)
                            field_801AE720[i].value = 0;
                        remove_active_opponents();
                        controller_exit_current();
                    }
                    enemy_command_signals |= 1 << i;
                }
            }
            controller_wait(2);
        }
    }
}
