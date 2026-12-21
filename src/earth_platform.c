#include "action_calls.h"
#include "target_access.h"
#include "trigger_switch.h"
extern int D_802F5E30, D_802F5E34;
/* Same address as field_802F5BF4. The separate label preserves the
 * second rematerialization of the address on the redirect path. */
extern int D_802F5BF4[];
extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern void actor_remove_attachments(void);
extern void controller_remove_masked(u16, u16);
extern short earth_802F5E22;
extern void earth_start_flying_monk_encounter(void), enemy_command_interpret(void);
extern int field_8009A8E4, field_800EEC1C;
extern u32 field_8009A8EC;
extern byte field_8009F988[], field_801AE580[];
extern short field_8009FBE8;
extern int field_800BF298[2], field_80111E44[3];
extern int field_802C0FF0;
extern int field_802F5AC4[], field_802F5BBC[], field_802F5BF4[];
extern int field_802F5E40;
extern void func_800320A4(void), func_800604CC(void);
extern short g_stage_selector;
extern void overlay_earth_func_802F1ED8(void), pickup_presentation_spawn(void);
extern Trigger *scene_trigger;

typedef struct {
    byte pad0[0x2C];
    int x;
    byte pad30[0x18];
} Region;
typedef char check_region[sizeof(Region) == 0x48 ? 1 : -1];
extern Region *field_80111FF8;

#define SELF g_current_controller
#define PAIR (record == field_802F5BBC || record == field_802F5BF4)
#define SPEED ((int)player_actor->field14)
#define MAGNITUDE(v) ((int)(v) >= 0 ? (int)(v) : (int)(0u - (u32)(v)))
#define DELTA(a, b) ((int)((u32)(a) - (u32)(b)))
#define X (player_actor->x >> 8)
#define DISTANCE(a, b) ((a) - (b) >= 0 ? (a) - (b) : (b) - (a))
#define BOTTOM actor_bottom_fixed(player_actor)
#define HEIGHT (DELTA(SELF->args[0], BOTTOM) < 0 ? DELTA(BOTTOM, SELF->args[0]) : DELTA(SELF->args[0], BOTTOM))

void earth_player_platform_launch(void)
{
    int *record = (int *)SELF->args[6];
    int center, target, limit;
    register int delta __asm__("$4");
    Actor *steered;
    u32 facing;
    Controller *child;
    Actor *player;
    Controller *controller;

    /* Word 11 singles out 802F5A4C among the four player launch records. */
    if (record[11]) {
        controller_remove_masked(0x53, 0xFFFF);
        if (!earth_802F5E22)
            field_800EEC1C = 1;
        controller_clone_alloc(0x15, earth_start_flying_monk_encounter);
    }
    if (record == field_802F5AC4)
        scene_trigger[8].field24 = 0;
    if (record == field_802F5BF4) {
        trigger_window.x_mode = 1;
        field_80111E44[0] = trigger_window.min_x = trigger_window.max_x = -0x228000;
        trigger_window.y_mode = 1;
        field_8009FBE8 = 1;
        field_80111E44[1] = trigger_window.min_y = trigger_window.max_y =
            field_800C2568[20].field4 * 256 - field_8009A8E4;
    }
    center = field_80111FF8[record[3]].x;
    field_800BF298[0] = record[12];
    actor_set_input_map(SELF->actor, (int)field_8009F988);
    field_800BF308 = 1;
    actor_remove_attachments();
    SELF->actor->fieldE8 = 0;
    SELF->action = 0x30A;
    animation_select_stream(0, 0x16);
    SELF->stream += 4;
    animation_advance((byte *)SELF->actor);
    SELF->field6B2 = 1;
    player_actor->phase = record[13];
    player_actor->step = 0x7851;
    animation_rate_init(4);
    if (PAIR)
        player_actor->flags &= ~0x10;
    facing = field_8009A8EC;
    limit = 0x60000;
    for (;;) {
        controller_wait(1);
        /* Handle both bits in order, including both velocity clamps. */
        if (!PAIR) {
            if (facing != field_8009A8EC) {
                facing = field_8009A8EC;
                player_actor->render ^= 0x10;
            }
            if (!field_800EEC1C && (*SELF->input & 0x8000)) {
                delta = -0x8000;
                steered = player_actor;
                steered->field14 += delta;
                steered->saved_velocity_x += delta;
                if (MAGNITUDE(SPEED) > limit)
                    player_actor->saved_velocity_x = player_actor->field14 = -limit;
            }
            if (!field_800EEC1C && (*SELF->input & 0x2000)) {
                delta = 0x8000;
                steered = player_actor;
                steered->field14 += delta;
                steered->saved_velocity_x += delta;
                if (MAGNITUDE(SPEED) > limit)
                    player_actor->saved_velocity_x = player_actor->field14 = limit;
            }
        }
        target = D_802F5E30;
        if (target && (record == field_802F5BBC || record == D_802F5BF4) &&
            player_actor->y < -200000) {
            D_802F5E30 = 0;
            trigger_window.y = trigger_window.min_y = trigger_window.max_y = D_802F5E34 - field_8009A8E4;
            trigger_window.x = trigger_window.min_x = trigger_window.max_x =
                player_actor->x = player_actor->field38 = target;
            player_actor->y = player_actor->field3C = D_802F5E34 + 100000;
            player_actor->phase = -1200000;
        }
        if (record[11] && (DISTANCE(X, center) > 50 || field_802F5E40) &&
            player_actor->y > -80000) {
            field_801AE580[record[1]] = 0;
            player_actor->flags |= 0x8000;
            actor_clear_motion(player_actor);
            SELF->field6B2 = 0;
            SELF->action = 0x502;
            SELF->field654 = 0;
            player_actor->y = -40000;
            gameplay_sfx_wrapper(0x1A, 0, func_80064FA4());
            player_actor->layer = field_802C0FF0 + 1;
            SELF->args[3] = 18;
            SELF->args[2] = player_actor->z;
            SELF->arg0 = actor_left_fixed(player_actor);
            SELF->records = (struct Pickup *)actor_right_fixed(player_actor);
            SELF->args[0] = actor_top_fixed(player_actor);
            SELF->args[1] = SELF->args[0] + (HEIGHT >> 2);
            child = controller_clone_alloc(0x15, func_800604CC);
            controller = g_player_controller;
            player = player_actor;
            /* 802F3598 is the install_action call delay slot. A zero
             * clone result still issues the store before action reset. */
            TARGET_DELAY_SLOT_AT(Actor *, child, 0x6E0) = player;
            install_action(controller, overlay_earth_func_802F1ED8);
            for (;;)
                controller_wait(2);
        }
        animation_rate_advance();
        if (player_actor->y >= SELF->floor_y || !SELF->field6B2)
            break;
    }
    player_actor->step = 0;
    actor_clear_motion(player_actor);
    player_actor->y = SELF->floor_y < 30000 ? SELF->floor_y : player_actor->y;
    SELF->field6B2 = 0;
    func_800320A4();
    if (PAIR) {
        field_8009FBE8 = 0;
        if (record == field_802F5BF4) {
            controller_clone_alloc(0x70, enemy_command_interpret);
            g_stage_selector = 8;
            controller_clone_alloc(0x15, pickup_presentation_spawn);
        }
    }
    func_800328FC(player_actor);
}
