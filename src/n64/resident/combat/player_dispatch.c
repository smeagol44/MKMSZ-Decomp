/*
 * Main player process, global 80028F3C. See docs/campaigns/omega/12/omega12-dispatch.md.
 * Names describe recovered behavior. The 25 slots at 8009FA18 include
 * re-entry points in longer paths. In particular, only the ungated
 * non-attached entry consumes and clears request. Like stock, this
 * computed goto requires a request in [0,24] on that path.
 */
#include "player_input.h"
#include "animation_frames.h"
#include "moving_record.h"
#include "restart.h"

extern void controller_wait(int), actor_clear_motion(Actor *), action_exit(Actor *);
extern void actor_set_input_map(Actor *, int);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern byte *animation_select_stream(u16, short);
extern void animation_select_second_phase(short), animation_play_phase(u16);
extern void animation_rate_init(u16), animation_rate_advance(void);
extern int animation_advance(byte *);
extern void fighter_vertical_jump(u32), sfx_play_kind_sound(int, int, int, int);
extern signed char sfx_pan_from_view(void);
extern short special_lock;
extern int gameplay_hold;
extern short field_800EEC20, gameplay_started, field_802ECCC8, field_800C11B4, field_800C1F68;
extern int earth_boss_active, prison_bridge_boss_active, front_layer;
extern int field_802E7DFC;
extern int *strike_lists_by_kind[];
extern byte input_map_empty[], input_map_somersault[], input_map_attached[];
extern byte input_map_crouching[], input_map_standing[], input_map_vertical_jump[];
extern u16 pickup_state;

extern void sfx_play_player_2_or_1d(void), fighter_wait_for_gameplay(void), input_count_rapid_jumps(void);
extern int player_test_block_input(void), player_read_jump_direction(void);
extern void player_rise_from_crouch(void), player_enter_crouch(void), player_enter_crouch_block(void);
extern void player_directional_jump(u16, u16, int, int);
extern int controller_test_back_input(Controller *);
extern void fighter_show_in_front(void);
extern u16 strike_query(int, u16);
extern int player_opponent_in_close_range(void), player_opponent_in_close_range_b(void), throw_find_target(Actor *, int);
extern void throw_action_process(void);
extern void fighter_loop_idle(void);
extern void fighter_turn_in_place(void), fighter_play_primary_5(void);
extern Controller *player_find_nearest_opponent(void);
extern void fighter_land_vertical_jump(void), player_leave_block(void), fighter_enter_block(void);
extern void actor_release_attachment(Controller *);
extern void player_move_high_kick(void), player_move_sweep(void), player_move_uppercut(void), player_move_crouch_low_kick(void);
extern void player_move_crouch_high_kick(void), player_move_crouch_punch(void), player_move_roundhouse(void), player_move_low_kick(void);
extern void action_run_recovery(u16, u16), player_vertical_jump_attack(int), player_somersault_kick(void), player_somersault_punch(void);
extern void animation_step_back_two_frames(int), continue_panel_run(void);
extern void player_kick_combo(void), player_punch_combo(void);
extern void monk_drop_weapon(Actor *), grunt_drop_weapon(Actor *);
extern void sfx_play_random_kind_sound(int, u32, int, int, int);
extern void sfx_play_panned(int, int, int);
extern void actor_flip_facing(byte *);
extern int actor_prepare_backward_step(void), actor_prepare_forward_step(void);
extern void actor_setup_0(u16, short), actor_start_run(void);
extern int animation_find_cursor_word(Controller *, u16, short, short);
extern void animation_seek_before_terminator(void), animation_skip_phase(void);
extern void animation_start_primary(short);
extern void player_set_horizontal_velocity(byte *, u32);

/* Semantic direction bits at controller +638, distinct from the
 * 0x4000/0x8000 result pair used by the input tests. */
enum {
    TURN = 1,
    UP = 0x1000,
    RIGHT = 0x2000,
    DOWN = 0x4000,
    LEFT = 0x8000
};

#define CUR g_current_controller

/* Address differences wrap at 32 bits before the signed word shift.
 * The two cursors need not belong to the same animation stream. */
#define DELTA(a, b) ((int)((u32)(a) - (u32)(b)))
#define AXIS_DISTANCE(a, b) (DELTA(a, b) < 0 ? DELTA(b, a) : DELTA(a, b))
#define WORDS(c) (DELTA((c)->stream_start, (c)->stream) >> 2)
#define STREAM_DISTANCE(c) (WORDS(c) < 0 ? -WORDS(c) : WORDS(c))

/* Consume even the zero terminator. The byte cursor advances by four
 * before testing the old word, as in animation_select_second_phase. */
#define NEXT_WORD(c) (*(u32 *)(((c)->stream += 4) - 4))

#define CHECK_LUNGE() {                       \
    int direction = player_read_jump_direction();          \
    if (direction == 1) goto lunge_1;         \
    if (direction == 2) goto lunge_2;         \
}

/* During attachment, +644 supplies the partner controller and +668
 * its vertical position relative to the first point (rope_contact.c).
 * Each step saves the old position before updating the partner. */
#define MOVE_ATTACHED(delta) {                                              \
    CUR->rope_partner->previous_rope_distance = CUR->rope_partner->rope_distance;                      \
    CUR->rope_partner->rope_distance = (u32)CUR->rope_partner->rope_distance + (delta);       \
}

/* Three more ticks follow each initial step. These tests require the
 * entire input word to equal RIGHT or LEFT. Do not mask off other bits. */
#define CONTINUE_ATTACHED_STEP(delta) {               \
    controller_wait(1);                               \
    if (*CUR->input == RIGHT) goto lunge_1;           \
    if (*CUR->input == LEFT) goto lunge_2;            \
    if (!step_turn && (*CUR->input & TURN)) goto flip; \
    MOVE_ATTACHED(delta);                             \
}

void player_process(void)
{
    static void *actions[] = {
        &&slot0, &&slot1, &&slot2, &&slot3, &&slot4,
        &&slot5, &&slot6, &&slot7, &&slot8, &&slot9,
        &&slot10, &&slot11, &&slot12, &&slot13, &&slot14,
        &&slot15, &&slot16, &&slot17, &&slot18, &&slot19,
        &&slot20, &&slot21, &&slot22, &&slot23, &&slot24,
    };
    Actor *actor;
    int turn_latch, previous_turn, phase;
    u16 request, delay_selector;
    int input_bits, i;
    int turn_held, step_turn;
    register int turn_test __asm__("$2");
    int attachment_stream;
    /* A shared int keeps each masked result distinct from the constant in v0. */
    int sample_result;
    Controller *other, *cursor_owner;
    byte *first_frame;

    /* The actor is saved once, even though many operations below
     * explicitly refetch the current controller or its actor. */
    actor = CUR->actor;
    request = CUR->request;
    turn_latch = 0;
    if (gameplay_hold == 0) {
        if (CUR->rope_attached != 0)
            goto attached;
        CUR->request = 0;
        goto *actions[request];
    }
slot0:
    actor_set_input_map(actor, (int)input_map_standing);
    CUR->control_flags |= 1;
    if (gameplay_hold == 0)
        controller_wait(1);
restart:
    fighter_wait_for_gameplay();
slot1:
    if (CUR->action == 0x502)
        for (;;)
            controller_wait(1);
    actor_set_input_map(CUR->actor, (int)input_map_standing);
    /* GCC tests +6B0 and +6B2 together as a single word here. */
    if (CUR->health == 0 && CUR->rope_attached == 0 && CUR->airborne_ticks == 0) {
        if (CUR->action != 0x509) {
            monk_drop_weapon(CUR->actor);
            grunt_drop_weapon(CUR->actor);
            CUR->action = 0x502;
            actor_clear_motion(actor);
            CUR->args[3] = (u32)CUR->stream;
            animation_select_stream(0, 0x2A);
            animation_play_phase(5);
            animation_play_phase(5);
            sfx_play_panned(0x10, 0, sfx_pan_from_view());
            sfx_play_kind_sound(0xA, 0, sfx_pan_from_view(), CUR->actor->kind);
        }
        CUR->action = 0x502;
        if (CUR == g_player_controller)
            continue_panel_run();
        for (;;)
            controller_wait(1);
    }
    if (CUR->rope_attached != 0)
        goto attached;
    if ((int)CUR->actor->held_floor < 0 && field_802E7DFC != (int)input_map_empty)
        goto enter_30F;
    if (*CUR->input & DOWN)
        goto slot17;
    CUR->field6C0 = 0;
    fighter_loop_idle();
    for (;;) {
        if (gameplay_started == 0)
            goto restart;
        controller_wait(1);
        if ((u16)player_test_block_input() == 0x8000)
            goto slot11;
        input_bits = *CUR->input;
        if (input_bits & RIGHT)
            goto walk_right;
        if (input_bits & LEFT)
            goto walk_left;
        if (input_bits & UP)
            goto slot16;
        if (input_bits & DOWN)
            goto slot17;
        animation_rate_advance();
    }
    /* The pointer-sized scratch field +68C holds a direction mask in
     * these states. Input history uses that same offset for a controller. */
walk_left:
    if (CUR->actor == player_actor && prison_bridge_boss_active == 0 && earth_boss_active == 0) {
        CUR->actor->draw_priority = 0;
        CUR->actor->layer = front_layer;
    }
    {
        Controller *movement = CUR;
        movement->field68C = (Controller *)LEFT;
        movement->args[2] = (actor->render & ACTOR_FLIP_X) ^ ACTOR_FLIP_X;
    }
    goto walk;
walk_right:
    if (CUR->actor == player_actor && prison_bridge_boss_active == 0 && earth_boss_active == 0) {
        CUR->actor->draw_priority = 0;
        CUR->actor->layer = front_layer;
    }
    {
        Controller *movement = CUR;
        movement->field68C = (Controller *)RIGHT;
        movement->args[2] = actor->render & ACTOR_FLIP_X;
    }
walk:
    CUR->action = 0;
    if (CUR->rope_attached != 0) {
        if (!((int)CUR->field68C & *CUR->input))
            goto end;
        for (;;) {
            if (CUR->sway_energy <= 0)
                goto end;
            controller_wait(1);
            CHECK_LUNGE();
            if ((int)CUR->field68C == LEFT)
                CUR->rope_partner->rope_sway -= 0xC000U;
            else
                CUR->rope_partner->rope_sway += 0xC000U;
            CUR->sway_energy -= 8;
            if (!((int)CUR->field68C & *CUR->input))
                goto end;
        }
    }
    CUR->action = 0x305;
    CUR->stream = (byte *)1;
    /* +704 records direction versus facing. A nonzero value selects
     * a backward step and bypasses the run test. Until stream selection,
     * +6E4 holds the animation index and +6F8 carries signed speed. */
    if (CUR->args[2] != 0) {
        CUR->stream = (byte *)actor_prepare_backward_step();
    } else {
        if ((u16)input_test_run(actor) == 0x8000)
            goto run;
        CUR->stream = (byte *)actor_prepare_forward_step();
    }
    animation_rate_init((u16)CUR->arg0);
    player_set_horizontal_velocity((byte *)actor, (u32)CUR->arg1);
    CUR->field680 = (u32)CUR->stream;
    CUR->stream_start = animation_select_stream(0, (short)(u32)CUR->stream);
    do {
        if (field_802ECCC8 >= 13 || field_800C11B4 >= 13)
            goto contact_step;
        controller_wait(1);
        if (CUR->field680 == 1 && (u16)input_test_run(actor) == 0x8000)
            goto run;
        CHECK_LUNGE();
        animation_rate_advance();
    } while ((int)CUR->field68C & *CUR->input);
    {
        /* Retain the controller already in a0 for the walking exit. */
        register Controller *walker __asm__("$4") = CUR;
        walker->arg0 = STREAM_DISTANCE(walker);
    }
    goto stop;
contact_step:
    /* The walk path enters at 13 and run at 17. Check the other
     * actor's separation and the 13 threshold after each advance. */
    CUR->action = 0x305;
    animation_select_stream(1, 0x27);
    animation_rate_init(4);
    if ((int)CUR->actor->velocity_x < 0) {
        CUR->actor->render |= ACTOR_FLIP_X;
        player_set_horizontal_velocity((byte *)CUR->actor, 0xFFFCC000);
    } else {
        CUR->actor->render &= ~ACTOR_FLIP_X;
        player_set_horizontal_velocity((byte *)CUR->actor, 0x34000);
    }
    do {
        controller_wait(1);
        CHECK_LUNGE();
        animation_rate_advance();
        other = player_find_nearest_opponent();
        if (other == 0)
            break;
        if (AXIS_DISTANCE(other->actor->x, g_player_controller->actor->x) > 0x6400)
            break;
        if (AXIS_DISTANCE(other->actor->y, g_player_controller->actor->y) > 0x1E00)
            break;
        if (!((int)CUR->field68C & *CUR->input))
            break;
    } while (field_802ECCC8 >= 13 || field_800C11B4 >= 13);
    {
        register Controller *runner __asm__("$2") = CUR;
        register Actor *moving_actor __asm__("$4") = actor;

        /* Stage a0 before the resets so the distance store can occupy
         * the call's delay slot. The empty template reads a defined actor. */
        __asm__("" : : "r"(moving_actor));
        field_802ECCC8 = 0;
        field_800C11B4 = 0;
        runner->arg0 = STREAM_DISTANCE(runner);
        actor_clear_motion(moving_actor);
    }
    goto end;
run:
    actor_start_run();
run_loop:
    {
        if (field_802ECCC8 >= 17 || field_800C11B4 >= 17)
            goto contact_step;
        controller_wait(1);
        CHECK_LUNGE();
        animation_rate_advance();
        /* The stock path writes +708 before loading the input word. */
        CUR->args[3] = 0xFFF8CCCD;
        input_bits = *CUR->input;
        if (!(input_bits & RIGHT)) {
            if (!(input_bits & LEFT))
                goto stop;
            CUR->args[3] = 0x73333;
        }
        if (actor->velocity_x == CUR->args[3])
            goto stop;
        if (!((int)CUR->field68C & *CUR->input))
            goto stop;
        goto run_loop;
    }
slot16:
    if (CUR->rope_attached != 0) {
        CUR->stream = (byte *)0x28;
        animation_rate_init(4);
        player_set_horizontal_velocity((byte *)actor, 0);
        CUR->field680 = (u32)CUR->stream;
        CUR->stream_start = animation_select_stream(0, (short)(u32)CUR->stream);
        CUR->field68C = (Controller *)UP;
        do {
            actor->velocity_y = 0;
            actor->velocity_x = 0;
            MOVE_ATTACHED(-6);
            animation_rate_advance();
            controller_wait(1);
        } while ((int)CUR->field68C & *CUR->input);
        actor->velocity_y = 0;
        goto stop;
    }
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    CHECK_LUNGE();
    actor_set_input_map(actor, (int)input_map_vertical_jump);
    CUR->args[6] = field_800EEC20 - (short)(actor->y >> 16);
    fighter_vertical_jump(0);
    action_exit(actor);
    animation_select_stream(0, 4);
    CUR->stream += 8;
    animation_advance((byte *)actor);
    goto slot18;
slot17:
    if (CUR->rope_attached != 0) {
        CUR->field68C = (Controller *)DOWN;
        do {
            actor->velocity_y = 0;
            actor->velocity_x = 0;
            MOVE_ATTACHED(6);
            controller_wait(1);
        } while ((int)CUR->field68C & *CUR->input);
        actor->velocity_y = 0;
    stop:
        actor_clear_motion(actor);
        goto end;
    }
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    player_enter_crouch();
slot18:
    actor_set_input_map(actor, (int)input_map_crouching);
crouch:
    CUR->action = 0x302;
    controller_wait(1);
    CUR->field6C0++;
    if ((u16)player_test_block_input() == 0x8000)
        goto slot6;
    if (*CUR->input & DOWN)
        goto crouch;
slot19:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    player_rise_from_crouch();
    goto end;
slot6:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    player_enter_crouch_block();
slot20:
    controller_wait(1);
    if (*CUR->input & TURN) {
        previous_turn = turn_latch;
        turn_latch = 1;
        if (previous_turn == 0)
            CUR->actor->render ^= ACTOR_FLIP_X;
    } else {
        turn_latch = 0;
    }
    if (!(*CUR->input & DOWN))
        goto slot19;
    CUR->action = 0x701;
    CUR->field6C0++;
    if ((u16)player_test_block_input() == 0x8000)
        goto slot20;
    CUR->action = 0x302;
    actor_setup_0(3, 6);
    animation_select_stream(0, 4);
    animation_seek_before_terminator();
    animation_advance((byte *)actor);
    goto slot18;
lunge_2:
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    actor_release_attachment(CUR);
    CUR->actor->previous_x = CUR->actor->x;
    CUR->actor->previous_y = CUR->actor->y;
    input_count_rapid_jumps();
    if ((u16)input_test_run(actor) == 0x8000)
        player_directional_jump(0x1A, 0x1B, 0xFFF9B334, 0xFFF9B334);
    else
        player_directional_jump(0x1A, 0x1B, 0xFFFC6667, 0xFFF9B334);
    goto end;
lunge_1:
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    actor_release_attachment(CUR);
    CUR->actor->previous_x = CUR->actor->x;
    CUR->actor->previous_y = CUR->actor->y;
    input_count_rapid_jumps();
    if ((u16)input_test_run(actor) == 0x8000)
        player_directional_jump(0x1B, 0x1A, 0x64CCC, 0x64CCC);
    else
        player_directional_jump(0x1B, 0x1A, 0x39999, 0x64CCC);
    goto end;
slot11:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    fighter_enter_block();
slot21:
    controller_wait(1);
    input_bits = *CUR->input;
    if (input_bits & DOWN)
        goto slot17;
    if (input_bits & TURN) {
        previous_turn = turn_latch;
        turn_latch = 1;
        if (previous_turn == 0)
            CUR->actor->render ^= ACTOR_FLIP_X;
    } else {
        turn_latch = 0;
    }
    if ((u16)player_test_block_input() == 0x8000)
        goto slot21;
    player_leave_block();
    goto end;
slot23:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    fighter_turn_in_place();
    goto end;
slot24:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    fighter_play_primary_5();
    if (*CUR->input & DOWN)
        goto slot18;
    goto slot19;
slot22:
    /* The pickup request shares the idle entry when no pickup is active. */
    if (pickup_state == 0)
        goto slot1;
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    fighter_show_in_front();
    actor_clear_motion(actor);
    if (pickup_state != 0x30C)
        goto end;
    animation_select_stream(1, 3);
    CUR->action = 0x30C;
    while (pickup_state != 0) {
        if ((animation_advance((byte *)actor) & 3) == 2)
            break;
        controller_wait(6);
    }
    controller_wait(6);
    CUR->stream -= 8;
    for (;;) {
        if ((animation_advance((byte *)actor) & 3) == 2)
            goto end;
        CUR->stream -= 8;
        controller_wait(6);
    }
slot9:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    fighter_show_in_front();
    if ((u16)player_opponent_in_close_range() == 0x8000)
        goto move_4D3A8;
    actor_clear_motion(actor);
    animation_select_stream(0, 0xE);
    /* Sample history before each strike. A change within five polls
     * leaves the new sample in arg0. The high half is the input id. */
strike_101_first:
    CUR->field688 = input_history_peek_previous();
    CUR->strike_index = 2;
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), CUR->actor->kind);
    CUR->action = 0x101;
    animation_play_phase(3);
    if (field_800C1F68 != 0) {
        phase = 0xE;
        goto cancel;
    }
    CUR->args[6] = 0;
    sample_result = (u16)combo_wait_for_press(5, strike_query_index(2));
    if (sample_result == 0x4000) {
        phase = 0xE;
        goto cancel;
    }
    if (((u32)CUR->arg0 >> 16) == 1) {
        animation_select_second_phase(0xE);
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        goto strike_102_second;
    }
    if (((u32)CUR->arg0 >> 16) != 0) {
        phase = 0xE;
        goto cancel;
    }
strike_101_second:
    CUR->field688 = input_history_peek_previous();
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), CUR->actor->kind);
    CUR->strike_index = 2;
    CUR->action = 0x101;
    animation_play_phase(3);
    if (field_800C1F68 != 0) {
        phase = 0xE;
        goto finish;
    }
    sample_result = (u16)combo_wait_for_press(5,
            strike_query(strike_lists_by_kind[actor->kind][2], 0) == 0x4000 ? 2 : -1);
    if (sample_result == 0x4000) {
        phase = 0xE;
        goto finish;
    }
    if (((u32)CUR->arg0 >> 16) == 1) {
        animation_select_second_phase(0xE);
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        goto strike_102_first;
    }
    if (((u32)CUR->arg0 >> 16) == 0)
        goto strike_101_first;
    phase = 0xE;
    goto finish;
cancel:
    animation_select_second_phase(phase);
cancel_tail:
    animation_skip_phase();
    animation_skip_phase();
    animation_play_phase(2);
    goto end;
move_4D3A8:
    player_punch_combo();
    goto end;
slot10:
    actor_clear_motion(actor);
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    if ((u16)throw_find_target(actor, 0x50) == 0x8000)
        RESUME(throw_action_process);
    fighter_show_in_front();
    animation_select_stream(0, 0xF);
strike_102_first:
    CUR->field688 = input_history_peek_previous();
    CUR->strike_index = 3;
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), CUR->actor->kind);
    CUR->action = 0x102;
    animation_play_phase(3);
    if (field_800C1F68 != 0) {
        phase = 0xF;
        goto cancel;
    }
    CUR->args[6] = 1;
    sample_result = (u16)combo_wait_for_press(5,
            strike_query(strike_lists_by_kind[actor->kind][3], 0) == 0x4000 ? 3 : -1);
    if (sample_result == 0x4000) {
        phase = 0xF;
        goto cancel;
    }
    if (((u32)CUR->arg0 >> 16) == 0) {
        animation_select_second_phase(0xF);
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        goto strike_101_second;
    }
    if (((u32)CUR->arg0 >> 16) != 1) {
        phase = 0xF;
        goto cancel;
    }
strike_102_second:
    CUR->field688 = input_history_peek_previous();
    CUR->strike_index = 3;
    sfx_play_player_2_or_1d();
    sfx_play_random_kind_sound(0, 2, 0, sfx_pan_from_view(), CUR->actor->kind);
    CUR->action = 0x102;
    animation_play_phase(3);
    if (field_800C1F68 != 0) {
        phase = 0xF;
        goto finish;
    }
    sample_result = (u16)combo_wait_for_press(5,
            strike_query(strike_lists_by_kind[actor->kind][3], 0) == 0x4000 ? 2 : -1);
    if (sample_result == 0x4000) {
        phase = 0xF;
        goto finish;
    }
    if (((u32)CUR->arg0 >> 16) == 0) {
        animation_select_second_phase(0xF);
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        goto strike_101_first;
    }
    if (((u32)CUR->arg0 >> 16) == 1)
        goto strike_102_first;
    phase = 0xF;
finish:
    animation_select_second_phase(phase);
    animation_skip_phase();
    goto cancel_tail;
slot4:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    player_move_uppercut();
    goto end;
slot5:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    player_move_crouch_punch();
    if (*CUR->input & DOWN)
        goto slot18;
    goto slot19;
slot12:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    if ((u16)controller_test_back_input(CUR) == 0x8000) {
        player_move_sweep();
        goto end;
    }
    if ((u16)player_opponent_in_close_range_b() == 0x8000)
        goto move_4D280;
    player_move_high_kick();
    goto end;
slot13:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    if ((u16)player_opponent_in_close_range_b() == 0x8000)
        goto move_4D280;
    if ((u16)controller_test_back_input(CUR) == 0x8000) {
        player_move_roundhouse();
        goto end;
    }
    player_move_low_kick();
    goto end;
move_4D280:
    player_kick_combo();
    goto end;
slot7:
    player_move_crouch_high_kick();
    /* The low half is sampled before the action store. A ternary here
     * changes the lhu/andi pair and its a0 placement. */
    delay_selector = CUR->arg0;
    CUR->action = 0x60B;
    if (delay_selector == 0x8000)
        controller_wait(16);
    else
        controller_wait(8);
    action_run_recovery(0, 4);
    CUR->field6C0 += 0x26;
    if (*CUR->input & DOWN)
        goto slot18;
    goto slot19;
slot8:
    player_move_crouch_low_kick();
    CUR->action = 0x60B;
    controller_wait(10);
    action_run_recovery(0, 2);
    CUR->field6C0 += 8;
    if (*CUR->input & DOWN)
        goto slot18;
    goto slot19;
slot2:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    player_somersault_punch();
    goto end;
slot3:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    player_somersault_kick();
    goto end;
slot14:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    player_vertical_jump_attack(0);
    goto end;
slot15:
    actor_set_input_map(CUR->actor, (int)input_map_empty);
    player_vertical_jump_attack(1);
    goto end;
launch_negative_x:
    /* Keep this arm's a0 setup local instead of sharing it with
     * the delay slot of the branch at 8002AED4. */
    __asm__("" : : "r"(actor));
    player_set_horizontal_velocity((byte *)actor, 0xFFFE3334);
    goto launch_from_30F;
attached:
    if (animation_find_cursor_word(CUR, 0, 0x28, 8) == -1) {
        actor_set_input_map(actor, (int)input_map_attached);
        CUR->stream = (byte *)0x28;
        animation_rate_init(2);
        player_set_horizontal_velocity((byte *)actor, 0);
        CUR->field680 = (u32)CUR->stream;
        first_frame = animation_select_stream(0, (short)(u32)CUR->stream);
        cursor_owner = CUR;
        cursor_owner->stream_start = first_frame;
        while (NEXT_WORD(cursor_owner))
            ;
        animation_advance((byte *)CUR->actor);
        controller_wait(2);
        animation_advance((byte *)CUR->actor);
        cursor_owner = CUR;
        while (NEXT_WORD(cursor_owner))
            ;
    }
    turn_held = 0;
    attachment_stream = (int)CUR->stream;
    animation_rate_advance();
    for (;;) {
        while (gameplay_hold != 0)
            controller_wait(1);
        controller_wait(1);
        actor_set_input_map(actor, (int)input_map_attached);
        input_bits = *CUR->input;
        turn_held &= input_bits;
        if (CUR->field69C & 0x100) {
            CUR->rope_partner->previous_rope_distance = CUR->rope_partner->rope_distance;
            CUR->field69C = 0;
            input_bits = *CUR->input;
            if (input_bits & (LEFT | RIGHT)) {
                CUR->rope_partner->rope_partner = 0;
                if (CUR->rope_attached != 0)
                    CUR->rope_cooldown = 12;
                CUR->rope_partner = 0;
                CUR->field69C = 0;
                CUR->rope_attached = 0;
                if (player_actor->render & ACTOR_FLIP_X)
                    player_actor->x += 0x2800U;
                else
                    player_actor->x -= 0x2800U;
                player_actor->layer = front_layer;
                player_actor->previous_x = player_actor->x;
                fighter_loop_idle();
                animation_advance((byte *)CUR->actor);
                goto end;
            }
            if (!(input_bits & UP))
                continue;
        }
        {
            int directions = *CUR->input & (UP | RIGHT | DOWN | LEFT);
            if (directions == RIGHT)
                goto lunge_1;
            if (directions == LEFT)
                goto lunge_2;
        }
        if (moving_records[CUR->rope_partner->field680].flags & 0x8000)
            continue;
    flip:
        /* Keep a copy in v0 for the shared turn test. GCC can then
         * fill each of the eight incoming delay slots with this copy. */
        turn_test = turn_held;
        __asm__("" : : "r"(turn_test));
        if (turn_test == 0 && (*CUR->input & TURN)) {
            animation_start_primary(0x29);
            controller_wait(4);
            animation_advance((byte *)actor);
            controller_wait(4);
            animation_advance((byte *)actor);
            controller_wait(4);
            actor_flip_facing((byte *)actor);
            animation_select_stream(0, 0x28);
            cursor_owner = CUR;
            do
                ;
            while (NEXT_WORD(cursor_owner));
            cursor_owner = CUR;
            do
                ;
            while (NEXT_WORD(cursor_owner));
            animation_advance((byte *)actor);
            turn_held = *CUR->input & TURN;
        }
        if (*CUR->input & UP) {
            step_turn = turn_held;
            for (i = 0; i < 4; i++) {
                input_bits = *CUR->input;
                if (!(input_bits & UP))
                    break;
                if (step_turn == 0 && (input_bits & TURN))
                    goto flip;
                MOVE_ATTACHED(-8);
                animation_advance((byte *)CUR->actor);
                CONTINUE_ATTACHED_STEP(-8);
                CONTINUE_ATTACHED_STEP(-8);
                CONTINUE_ATTACHED_STEP(-8);
                if (i != 3)
                    controller_wait(1);
            }
            if (i != 4) {
                i = 4 - i;
                while (i-- > 0)
                    animation_advance((byte *)CUR->actor);
                controller_wait(1);
            }
        }
        if (!(*CUR->input & DOWN))
            continue;
        i = 0;
        step_turn = turn_held;
        for (; i < 4; i++) {
            input_bits = *CUR->input;
            if (!(input_bits & DOWN))
                break;
            if (step_turn == 0 && (input_bits & TURN))
                goto flip;
            MOVE_ATTACHED(10);
            animation_step_back_two_frames(attachment_stream);
            CONTINUE_ATTACHED_STEP(10);
            CONTINUE_ATTACHED_STEP(10);
            CONTINUE_ATTACHED_STEP(10);
            if (i != 3)
                controller_wait(1);
        }
        if (i == 4)
            continue;
        i = 4 - i;
        while (i-- > 0)
            animation_step_back_two_frames(attachment_stream);
        controller_wait(1);
    }
enter_30F:
    CUR->actor->flags &= ~0x100;
    actor_set_input_map(actor, (int)input_map_attached);
    animation_select_stream(0, 0x46);
    animation_start_primary(0x46);
    CUR->action = 0x30F;
    player_set_horizontal_velocity((byte *)actor, 0);
    controller_wait(4);
    animation_play_phase(4);
    animation_rate_init(4);
wait_30F:
    special_lock = 1;
    CUR->action = 0x30F;
    controller_wait(2);
    animation_rate_advance();
    actor_set_input_map(actor, (int)input_map_attached);
    input_bits = *CUR->input;
    if (input_bits & UP) {
        sfx_play_panned(0xA0, 0, sfx_pan_from_view());
        sfx_play_kind_sound(8, 0, sfx_pan_from_view(), CUR->actor->kind);
        if (CUR->actor->render & ACTOR_FLIP_X)
            goto launch_negative_x;
        player_set_horizontal_velocity((byte *)actor, 0x1CCCC);
        goto launch_from_30F;
    }
    if (input_bits & DOWN) {
        CUR->action = 0x30A;
        CUR->floor_y = 0x7D0000;
        CUR->actor->held_floor = 0;
        CUR->actor->y += 0x800U;
        CUR->actor->previous_y += 0xC00U;
        CUR->args[4] = 0;
        actor_run_airborne_motion(CUR->actor, 0xD, 0, 0x7851, 4, 0x16);
        action_exit(CUR->actor);
    }
    /* Inferred dead store. It keeps the DOWN skip label alive during
     * jump1 so the UP arm stays in this loop. GCC deletes the store
     * during flow. See docs/campaigns/delta/delta3.md and tests/research/test_delta3.py. */
    input_bits = 0;
    goto wait_30F;
launch_from_30F:
    CUR->actor->held_floor = 0;
    CUR->action = 0x308;
    animation_select_stream(0, 0x1A);
    CUR->stream += 4;
    animation_advance((byte *)CUR->actor);
    CUR->args[4] = 0;
    actor_set_input_map(CUR->actor, (int)input_map_somersault);
    special_lock = 0;
    actor_run_airborne_motion(CUR->actor, 0xD, 0xFFF0F5C3, 0x7851, 2, -1);
    fighter_land_vertical_jump();
    action_exit(CUR->actor);
end:
    action_exit(actor);
}
