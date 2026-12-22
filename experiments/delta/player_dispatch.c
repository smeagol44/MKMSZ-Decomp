/*
 * Operation Delta research trial for the player dispatch at 80028F3C
 * (symbol alias pickup_action). NOT a production unit: it has no manifest
 * row and is never linked into a ROM. See docs/campaigns/delta/delta-dispatch.md and
 * docs/campaigns/delta/delta3.md.
 *
 * Check: python3 tools/label_dispatch.py ROM experiments/delta/player_dispatch.c \
 *            --ld experiments/delta/links.ld --dir build/label_dispatch
 *        python3 tools/norm_diff.py ROM build/label_dispatch/trial.elf
 * Status when committed (Delta III): same entry form and vector, exact
 * length 8480/8480 bytes, 44 normalized instruction edits (95 raw edits;
 * 23 of 25 vector slots shifted by one word, none unaligned).
 *
 * The entry uses a computed goto through a static label vector. GCC 2.7.2
 * emits that vector in .data without a bounds test, which is the stock
 * form at 8009FA18. A C switch always adds `sltu; beq default` and a .rodata
 * vector. Labels a0..a24 are the vector slots; several are also internal
 * re-entry points. Field macros and offset-named fields are views taken
 * from the target code; they are not recovered names or types.
 */
#include "action_calls.h"
#include "restart.h"

/* Local field views for this trial. Offsets come from the target code. */
#define F678(c) ((c)->field678)
#define F688(c) ((c)->field688)
#define F6C0(c) ((c)->field6C0)
#define STREAM_LO(c) (*(short *)((byte *)(c) + 0x6E6))
#define ARG0_HI(c) (*(u16 *)((byte *)(c) + 0x6F4))
#define ARG0_LO(c) (*(u16 *)((byte *)(c) + 0x6F6))
#define WORD6B0(c) (*(int *)((byte *)(c) + 0x6B0))
#define Y_HI(a) (*(short *)((byte *)(a) + 0x30))
#define CUR g_current_controller
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SAVE_DISTANCE() { int d_ = (int *)CUR->field67C - (int *)CUR->stream; CUR->arg0 = ABS(d_); }
#define CHECK_LUNGE() { int r_ = func_8002B1F8(); if (r_ == 1) goto lunge_back; if (r_ == 2) goto lunge_forward; }

typedef struct { byte pad[0x14]; u32 flags; byte rest[0xB8 - 0x18]; } Record;
typedef struct { byte pad[8]; int f8, fC; } Fighter;

extern int field_800EEC1C;
extern short field_800EEC20, field_802C1A04, field_802ECCC8, field_800C11B4, field_800C1F68;
extern int field_8009A8D8, field_8009A8DC, field_802C0FF0;
extern byte *field_802E7DFC;
extern Record *field_80111FF0;
extern Fighter *field_800AF340[];
extern byte field_8009F988[], D_8009F9A0[], field_8009F9B8[], field_8009F9D0[], field_8009F9E8[], field_8009FA00[];
extern u16 pickup_state;

extern void func_80028C68(void), func_80028DEC(void), func_8002B08C(void);
extern short func_8002B0F8(short);
extern int func_8002B16C(void), func_8002B1F8(void);
extern void func_8002B2B0(void), func_8002B2E4(void), func_8002B344(void);
extern void func_8002B394(u16, u16, int, int);
extern int func_8002B6F4(Controller *);
extern void func_8002B74C(void);
extern int func_8002B948(u16, int);
extern void func_8002B9D4_v(void);
extern int func_8002B9D4(void);
extern u16 func_8002BA04(int, u16);
extern int func_8002E300(void), func_8002E41C(void), func_8002E538(Actor *, int);
extern void func_8002E944(void);
extern int func_8002EAFC(Actor *);
extern void func_8002FF50(void);
extern void func_80031C10(void), func_80031C7C(void);
extern Controller *func_80031D00(void);
extern void func_800320A4(void), func_8003278C(void), func_80032810(void);
extern void func_80032AF8(Controller *);
extern void func_80032EBC(void), func_80032EDC(void), func_80032EFC(void), func_80032F1C(void);
extern void func_80032F3C(void), func_80032F5C(void), func_80032F7C(void), func_80032F9C(void);
extern void func_800338E8(u16, u16), func_80033914(int), func_80033CC8(void), func_80033E48(void);
extern void func_80035528(int), func_80035578(void);
extern void func_8004D280(void), func_8004D3A8(void);
extern void func_800572C4(Actor *), func_80057478(Actor *);
extern void func_80064B98(int, int, int, int, int);
extern void sfx_play_panned(int, int, int);
extern void actor_flip_facing(Actor *);
extern int actor_prepare_backward_step(void), actor_prepare_forward_step(void);
extern void actor_setup_0(u16, short), actor_start_run(void);
extern int animation_find_cursor_word(Controller *, u16, short, short);
extern void animation_seek_before_terminator(void), animation_skip_phase(void);
extern void animation_start_primary(short);
extern void player_set_horizontal_velocity(Actor *, u32);

void func_80028F3C(void)
{
    static void *actions[] = {
        &&a0, &&a1, &&a2, &&a3, &&a4, &&a5, &&a6, &&a7, &&a8, &&a9,
        &&a10, &&a11, &&a12, &&a13, &&a14, &&a15, &&a16, &&a17, &&a18, &&a19,
        &&a20, &&a21, &&a22, &&a23, &&a24,
    };
    Actor *actor;
    int toggle, t, phase, f;
    u16 request, lo;
    int in, r, d, i;
    int held, held2;
    u32 dir;
    int count;
    int start;
    Controller *other, *c;
    int *p;

    actor = CUR->actor;
    request = CUR->request;
    toggle = 0;
    if (field_800EEC1C == 0) {
        if (CUR->field6B0 != 0)
            goto held_mode;
        CUR->request = 0;
        goto *actions[request];
    }
a0:
    actor_set_input_map(actor, (int)field_8009F9E8);
    CUR->field6BE |= 1;
    if (field_800EEC1C == 0)
        controller_wait(1);
restart:
    func_80028DEC();
a1:
    if (CUR->action == 0x502)
        for (;;)
            controller_wait(1);
    actor_set_input_map(CUR->actor, (int)field_8009F9E8);
    if (CUR->field654 == 0 && WORD6B0(CUR) == 0) {
        if (CUR->action != 0x509) {
            func_800572C4(CUR->actor);
            func_80057478(CUR->actor);
            CUR->action = 0x502;
            actor_clear_motion(actor);
            CUR->args[3] = (u32)CUR->stream;
            animation_select_stream(0, 0x2A);
            animation_play_phase(5);
            animation_play_phase(5);
            sfx_play_panned(0x10, 0, func_80064FA4());
            func_80064B00(0xA, 0, func_80064FA4(), CUR->actor->field78);
        }
        CUR->action = 0x502;
        if (CUR == g_player_controller)
            func_80035578();
        for (;;)
            controller_wait(1);
    }
    if (CUR->field6B0 != 0)
        goto held_mode;
    if ((int)CUR->actor->fieldE8 < 0 && field_802E7DFC != field_8009F988)
        goto fall;
    if (*CUR->input & 0x4000)
        goto a17;
    F6C0(CUR) = 0;
    func_8002FF50();
    for (;;) {
        if (field_802C1A04 == 0)
            goto restart;
        controller_wait(1);
        if ((u16)func_8002B16C() == 0x8000)
            goto a11;
        in = *CUR->input;
        if (in & 0x2000)
            goto forward;
        if (in & 0x8000)
            goto back;
        if (in & 0x1000)
            goto a16;
        if (in & 0x4000)
            goto a17;
        animation_rate_advance();
    }
back:
    if (CUR->actor == player_actor && field_8009A8DC == 0 && field_8009A8D8 == 0) {
        CUR->actor->fieldEC = 0;
        CUR->actor->layer = field_802C0FF0;
    }
    { Controller *k = CUR;
    k->field68C = (Controller *)0x8000;
    k->args[2] = (actor->render & 0x10) ^ 0x10; }
    goto walk;
forward:
    if (CUR->actor == player_actor && field_8009A8DC == 0 && field_8009A8D8 == 0) {
        CUR->actor->fieldEC = 0;
        CUR->actor->layer = field_802C0FF0;
    }
    { Controller *k = CUR;
    k->field68C = (Controller *)0x2000;
    k->args[2] = actor->render & 0x10; }
walk:
    CUR->action = 0;
    if (CUR->field6B0 != 0) {
        if (!((int)CUR->field68C & *CUR->input))
            goto end;
        for (;;) {
            if (F678(CUR) <= 0)
                goto end;
            controller_wait(1);
            CHECK_LUNGE();
            if ((int)CUR->field68C == 0x8000)
                CUR->field644->field65C += -0xC000;
            else
                CUR->field644->field65C += 0xC000;
            F678(CUR) -= 8;
            if (!((int)CUR->field68C & *CUR->input))
                goto end;
        }
    }
    CUR->action = 0x305;
    CUR->stream = (byte *)1;
    if (CUR->args[2] != 0) {
        CUR->stream = (byte *)actor_prepare_backward_step();
    } else {
        if ((u16)func_8002EAFC(actor) == 0x8000)
            goto run;
        CUR->stream = (byte *)actor_prepare_forward_step();
    }
    animation_rate_init(ARG0_LO(CUR));
    player_set_horizontal_velocity(actor, (u32)CUR->records);
    CUR->field680 = (u32)CUR->stream;
    CUR->field67C = animation_select_stream(0, STREAM_LO(CUR));
    do {
        if (field_802ECCC8 >= 13 || field_800C11B4 >= 13)
            goto dash;
        controller_wait(1);
        if (CUR->field680 == 1 && (u16)func_8002EAFC(actor) == 0x8000)
            goto run;
        CHECK_LUNGE();
        animation_rate_advance();
    } while ((int)CUR->field68C & *CUR->input);
    SAVE_DISTANCE();
    goto stop;
dash:
    CUR->action = 0x305;
    animation_select_stream(1, 0x27);
    animation_rate_init(4);
    if ((int)CUR->actor->field14 < 0) {
        CUR->actor->render |= 0x10;
        player_set_horizontal_velocity(CUR->actor, 0xFFFCC000);
    } else {
        CUR->actor->render &= ~0x10;
        player_set_horizontal_velocity(CUR->actor, 0x34000);
    }
    do {
        controller_wait(1);
        CHECK_LUNGE();
        animation_rate_advance();
        other = func_80031D00();
        if (other == 0)
            break;
        if (ABS(other->actor->x - g_player_controller->actor->x) > 0x6400)
            break;
        if (ABS(other->actor->y - g_player_controller->actor->y) > 0x1E00)
            break;
        if (!((int)CUR->field68C & *CUR->input))
            break;
    } while (field_802ECCC8 >= 13 || field_800C11B4 >= 13);
    CUR->arg0 = ABS((int *)CUR->field67C - (int *)CUR->stream);
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    actor_clear_motion(actor);
    goto end;
run:
    actor_start_run();
run_loop:
    {
        if (field_802ECCC8 >= 17 || field_800C11B4 >= 17)
            goto dash;
        controller_wait(1);
        CHECK_LUNGE();
        animation_rate_advance();
        in = *CUR->input;
        CUR->args[3] = 0xFFF8CCCD;
        if (!(in & 0x2000)) {
            if (!(in & 0x8000))
                goto stop;
            CUR->args[3] = 0x73333;
        }
        if (actor->field14 == CUR->args[3])
            goto stop;
        if (!((int)CUR->field68C & *CUR->input))
            goto stop;
        goto run_loop;
    }
a16:
    if (CUR->field6B0 != 0) {
        CUR->stream = (byte *)0x28;
        animation_rate_init(4);
        player_set_horizontal_velocity(actor, 0);
        CUR->field680 = (u32)CUR->stream;
        CUR->field67C = animation_select_stream(0, STREAM_LO(CUR));
        CUR->field68C = (Controller *)0x1000;
        do {
            actor->phase = 0;
            actor->field14 = 0;
            CUR->field644->field66C = CUR->field644->field668;
            CUR->field644->field668 -= 6;
            animation_rate_advance();
            controller_wait(1);
        } while ((int)CUR->field68C & *CUR->input);
        actor->phase = 0;
        goto stop;
    }
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    CHECK_LUNGE();
    actor_set_input_map(actor, (int)field_8009FA00);
    CUR->args[6] = field_800EEC20 - Y_HI(actor);
    func_80031FB4(0);
    func_800328FC(actor);
    animation_select_stream(0, 4);
    CUR->stream += 8;
    animation_advance((byte *)actor);
    goto a18;
a17:
    if (CUR->field6B0 != 0) {
        CUR->field68C = (Controller *)0x4000;
        do {
            actor->phase = 0;
            actor->field14 = 0;
            CUR->field644->field66C = CUR->field644->field668;
            CUR->field644->field668 += 6;
            controller_wait(1);
        } while ((int)CUR->field68C & *CUR->input);
        actor->phase = 0;
    stop:
        actor_clear_motion(actor);
        goto end;
    }
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_8002B2E4();
a18:
    actor_set_input_map(actor, (int)field_8009F9D0);
crouch:
    CUR->action = 0x302;
    controller_wait(1);
    F6C0(CUR)++;
    if ((u16)func_8002B16C() == 0x8000)
        goto a6;
    if (*CUR->input & 0x4000)
        goto crouch;
a19:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_8002B2B0();
    goto end;
a6:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_8002B344();
a20:
    controller_wait(1);
    if (*CUR->input & 1) {
        t = toggle;
        toggle = 1;
        if (t == 0)
            CUR->actor->render ^= 0x10;
    } else {
        toggle = 0;
    }
    if (!(*CUR->input & 0x4000))
        goto a19;
    CUR->action = 0x701;
    F6C0(CUR)++;
    if ((u16)func_8002B16C() == 0x8000)
        goto a20;
    CUR->action = 0x302;
    actor_setup_0(3, 6);
    animation_select_stream(0, 4);
    animation_seek_before_terminator();
    animation_advance((byte *)actor);
    goto a18;
lunge_forward:
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    func_80032AF8(CUR);
    CUR->actor->field38 = CUR->actor->x;
    CUR->actor->field3C = CUR->actor->y;
    func_8002B08C();
    if ((u16)func_8002EAFC(actor) == 0x8000)
        func_8002B394(0x1A, 0x1B, 0xFFF9B334, 0xFFF9B334);
    else
        func_8002B394(0x1A, 0x1B, 0xFFFC6667, 0xFFF9B334);
    goto end;
lunge_back:
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    func_80032AF8(CUR);
    CUR->actor->field38 = CUR->actor->x;
    CUR->actor->field3C = CUR->actor->y;
    func_8002B08C();
    if ((u16)func_8002EAFC(actor) == 0x8000)
        func_8002B394(0x1B, 0x1A, 0x64CCC, 0x64CCC);
    else
        func_8002B394(0x1B, 0x1A, 0x39999, 0x64CCC);
    goto end;
a11:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_80032810();
a21:
    controller_wait(1);
    in = *CUR->input;
    if (in & 0x4000)
        goto a17;
    if (in & 1) {
        t = toggle;
        toggle = 1;
        if (t == 0)
            CUR->actor->render ^= 0x10;
    } else {
        toggle = 0;
    }
    if ((u16)func_8002B16C() == 0x8000)
        goto a21;
    func_8003278C();
    goto end;
a23:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_80031C10();
    goto end;
a24:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_80031C7C();
    if (*CUR->input & 0x4000)
        goto a18;
    goto a19;
a22:
    if (pickup_state == 0)
        goto a1;
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_8002B74C();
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
a9:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_8002B74C();
    if ((u16)func_8002E300() == 0x8000)
        goto slip;
    actor_clear_motion(actor);
    animation_select_stream(0, 0xE);
low_1:
    F688(CUR) = func_8002B9D4();
    CUR->field6C2 = 2;
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), CUR->actor->field78);
    CUR->action = 0x101;
    animation_play_phase(3);
    if (field_800C1F68 != 0)
        { phase = 0xE; goto cancel; }
    CUR->args[6] = 0;
    if ((u16)func_8002B948(5, func_8002B0F8(2)) == 0x4000)
        { phase = 0xE; goto cancel; }
    if (ARG0_HI(CUR) == 1) {
        animation_select_second_phase(0xE);
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        goto high_2;
    }
    if (ARG0_HI(CUR) != 0)
        { phase = 0xE; goto cancel; }
low_2:
    F688(CUR) = func_8002B9D4();
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), CUR->actor->field78);
    CUR->field6C2 = 2;
    CUR->action = 0x101;
    animation_play_phase(3);
    if (field_800C1F68 != 0)
        { phase = 0xE; goto finish; }
    if ((u16)func_8002B948(5, func_8002BA04(field_800AF340[actor->field78]->f8, 0) == 0x4000 ? 2 : -1) == 0x4000)
        { phase = 0xE; goto finish; }
    if (ARG0_HI(CUR) == 1) {
        animation_select_second_phase(0xE);
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        goto high_1;
    }
    if (ARG0_HI(CUR) == 0)
        goto low_1;
    { phase = 0xE; goto finish; }
cancel:
    animation_select_second_phase(phase);
cancel_tail:
    animation_skip_phase();
    animation_skip_phase();
    animation_play_phase(2);
    goto end;
slip:
    func_8004D3A8();
    goto end;
a10:
    actor_clear_motion(actor);
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    if ((u16)func_8002E538(actor, 0x50) == 0x8000)
        RESUME(func_8002E944);
    func_8002B74C();
    animation_select_stream(0, 0xF);
high_1:
    F688(CUR) = func_8002B9D4();
    CUR->field6C2 = 3;
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), CUR->actor->field78);
    CUR->action = 0x102;
    animation_play_phase(3);
    if (field_800C1F68 != 0)
        { phase = 0xF; goto cancel; }
    CUR->args[6] = 1;
    if ((u16)func_8002B948(5, func_8002BA04(field_800AF340[actor->field78]->fC, 0) == 0x4000 ? 3 : -1) == 0x4000)
        { phase = 0xF; goto cancel; }
    if (ARG0_HI(CUR) == 0) {
        animation_select_second_phase(0xF);
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        goto low_2;
    }
    if (ARG0_HI(CUR) != 1)
        { phase = 0xF; goto cancel; }
high_2:
    F688(CUR) = func_8002B9D4();
    CUR->field6C2 = 3;
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), CUR->actor->field78);
    CUR->action = 0x102;
    animation_play_phase(3);
    if (field_800C1F68 != 0)
        { phase = 0xF; goto finish; }
    if ((u16)func_8002B948(5, func_8002BA04(field_800AF340[actor->field78]->fC, 0) == 0x4000 ? 2 : -1) == 0x4000)
        { phase = 0xF; goto finish; }
    if (ARG0_HI(CUR) == 0) {
        animation_select_second_phase(0xF);
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        animation_skip_phase();
        goto low_1;
    }
    if (ARG0_HI(CUR) == 1)
        goto high_1;
    phase = 0xF;
finish:
    animation_select_second_phase(phase);
    animation_skip_phase();
    goto cancel_tail;
a4:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_80032EFC();
    goto end;
a5:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_80032F5C();
    if (*CUR->input & 0x4000)
        goto a18;
    goto a19;
a12:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    if ((u16)func_8002B6F4(CUR) == 0x8000) {
        func_80032EDC();
        goto end;
    }
    if ((u16)func_8002E41C() == 0x8000)
        goto stumble;
    func_80032EBC();
    goto end;
a13:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    if ((u16)func_8002E41C() == 0x8000)
        goto stumble;
    if ((u16)func_8002B6F4(CUR) == 0x8000) {
        func_80032F7C();
        goto end;
    }
    func_80032F9C();
    goto end;
stumble:
    func_8004D280();
    goto end;
a7:
    func_80032F3C();
    /* A u16 copy taken before the action store reproduces the stock
     * lhu/andi pair and its a0 placement; the ternary form did not. */
    lo = CUR->arg0;
    CUR->action = 0x60B;
    if (lo == 0x8000)
        controller_wait(16);
    else
        controller_wait(8);
    func_800338E8(0, 4);
    F6C0(CUR) += 0x26;
    if (*CUR->input & 0x4000)
        goto a18;
    goto a19;
a8:
    func_80032F1C();
    CUR->action = 0x60B;
    controller_wait(10);
    func_800338E8(0, 2);
    F6C0(CUR) += 8;
    if (*CUR->input & 0x4000)
        goto a18;
    goto a19;
a2:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_80033E48();
    goto end;
a3:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_80033CC8();
    goto end;
a14:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_80033914(0);
    goto end;
a15:
    actor_set_input_map(CUR->actor, (int)field_8009F988);
    func_80033914(1);
    goto end;
fall_left:
    player_set_horizontal_velocity(actor, 0xFFFE3334);
    goto landed;
held_mode:
    if (animation_find_cursor_word(CUR, 0, 0x28, 8) == -1) {
        actor_set_input_map(actor, (int)field_8009F9B8);
        CUR->stream = (byte *)0x28;
        animation_rate_init(2);
        player_set_horizontal_velocity(actor, 0);
        CUR->field680 = (u32)CUR->stream;
        p = (int *)animation_select_stream(0, STREAM_LO(CUR));
        c = CUR;
        c->field67C = (byte *)p;
        while (*((int **)&c->stream)[0]++)
            ;
        animation_advance((byte *)CUR->actor);
        controller_wait(2);
        animation_advance((byte *)CUR->actor);
        c = CUR;
        while (*((int **)&c->stream)[0]++)
            ;
    }
    held = 0;
    start = (int)CUR->stream;
    animation_rate_advance();
    for (;;) {
        while (field_800EEC1C != 0)
            controller_wait(1);
        controller_wait(1);
        actor_set_input_map(actor, (int)field_8009F9B8);
        in = *CUR->input;
        held &= in;
        if (CUR->field69C & 0x100) {
            CUR->field644->field66C = CUR->field644->field668;
            CUR->field69C = 0;
            in = *CUR->input;
            if (in & 0xA000) {
                CUR->field644->field644 = 0;
                if (CUR->field6B0 != 0)
                    CUR->field6EC = 12;
                CUR->field644 = 0;
                CUR->field69C = 0;
                CUR->field6B0 = 0;
                if (player_actor->render & 0x10)
                    player_actor->x += 0x2800;
                else
                    player_actor->x -= 0x2800;
                player_actor->layer = field_802C0FF0;
                player_actor->field38 = player_actor->x;
                func_8002FF50();
                animation_advance((byte *)CUR->actor);
                goto end;
            }
            if (!(in & 0x1000))
                continue;
        }
        {
            int m_ = *CUR->input & 0xF000;
            if (m_ == 0x2000)
                goto lunge_back;
            if (m_ == 0x8000)
                goto lunge_forward;
        }
        if (field_80111FF0[CUR->field644->field680].flags & 0x8000)
            continue;
    flip:
        if (held == 0 && (*CUR->input & 1)) {
            animation_start_primary(0x29);
            controller_wait(4);
            animation_advance((byte *)actor);
            controller_wait(4);
            animation_advance((byte *)actor);
            controller_wait(4);
            actor_flip_facing(actor);
            animation_select_stream(0, 0x28);
            c = CUR;
            do
                ;
            while (*((int **)&c->stream)[0]++);
            c = CUR;
            do
                ;
            while (*((int **)&c->stream)[0]++);
            animation_advance((byte *)actor);
            held = *CUR->input & 1;
        }
        if (*CUR->input & 0x1000) {
            held2 = held;
            for (i = 0; i < 4; i++) {
                in = *CUR->input;
                if (!(in & 0x1000))
                    break;
                if (held2 == 0 && (in & 1))
                goto flip;
                CUR->field644->field66C = CUR->field644->field668;
                CUR->field644->field668 -= 8;
                animation_advance((byte *)CUR->actor);
                controller_wait(1);
                if ((u16)*CUR->input == 0x2000)
                    goto lunge_back;
                if ((u16)*CUR->input == 0x8000)
                    goto lunge_forward;
                if (held2 == 0 && (*CUR->input & 1))
                goto flip;
                CUR->field644->field66C = CUR->field644->field668;
                CUR->field644->field668 -= 8;
                controller_wait(1);
                if ((u16)*CUR->input == 0x2000)
                    goto lunge_back;
                if ((u16)*CUR->input == 0x8000)
                    goto lunge_forward;
                if (held2 == 0 && (*CUR->input & 1))
                goto flip;
                CUR->field644->field66C = CUR->field644->field668;
                CUR->field644->field668 -= 8;
                controller_wait(1);
                if ((u16)*CUR->input == 0x2000)
                    goto lunge_back;
                if ((u16)*CUR->input == 0x8000)
                    goto lunge_forward;
                if (held2 == 0 && (*CUR->input & 1))
                goto flip;
                CUR->field644->field66C = CUR->field644->field668;
                CUR->field644->field668 -= 8;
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
        if (!(*CUR->input & 0x4000))
            continue;
        i = 0;
        held2 = held;
        for (; i < 4; i++) {
            in = *CUR->input;
            if (!(in & 0x4000))
                break;
            if (held2 == 0 && (in & 1))
                goto flip;
            CUR->field644->field66C = CUR->field644->field668;
            CUR->field644->field668 += 10;
            func_80035528(start);
            controller_wait(1);
            if ((u16)*CUR->input == 0x2000)
                goto lunge_back;
            if ((u16)*CUR->input == 0x8000)
                goto lunge_forward;
            if (held2 == 0 && (*CUR->input & 1))
                goto flip;
            CUR->field644->field66C = CUR->field644->field668;
            CUR->field644->field668 += 10;
            controller_wait(1);
            if ((u16)*CUR->input == 0x2000)
                goto lunge_back;
            if ((u16)*CUR->input == 0x8000)
                goto lunge_forward;
            if (held2 == 0 && (*CUR->input & 1))
                goto flip;
            CUR->field644->field66C = CUR->field644->field668;
            CUR->field644->field668 += 10;
            controller_wait(1);
            if ((u16)*CUR->input == 0x2000)
                goto lunge_back;
            if ((u16)*CUR->input == 0x8000)
                goto lunge_forward;
            if (held2 == 0 && (*CUR->input & 1))
                goto flip;
            CUR->field644->field66C = CUR->field644->field668;
            CUR->field644->field668 += 10;
            if (i != 3)
                controller_wait(1);
        }
        if (i == 4)
            continue;
        i = 4 - i;
        while (i-- > 0)
            func_80035528(start);
        controller_wait(1);
    }
fall:
    CUR->actor->flags &= ~0x100;
    actor_set_input_map(actor, (int)field_8009F9B8);
    animation_select_stream(0, 0x46);
    animation_start_primary(0x46);
    CUR->action = 0x30F;
    player_set_horizontal_velocity(actor, 0);
    controller_wait(4);
    animation_play_phase(4);
    animation_rate_init(4);
fall_loop:
    field_800BF308 = 1;
    CUR->action = 0x30F;
    controller_wait(2);
    animation_rate_advance();
    actor_set_input_map(actor, (int)field_8009F9B8);
    in = *CUR->input;
    if (in & 0x1000) {
        sfx_play_panned(0xA0, 0, func_80064FA4());
        func_80064B00(8, 0, func_80064FA4(), CUR->actor->field78);
        if (CUR->actor->render & 0x10)
            goto fall_left;
        player_set_horizontal_velocity(actor, 0x1CCCC);
        goto landed;
    }
    if (in & 0x4000) {
        CUR->action = 0x30A;
        CUR->floor_y = 0x7D0000;
        CUR->actor->fieldE8 = 0;
        CUR->actor->y += 0x800;
        CUR->actor->field3C += 0xC00;
        CUR->args[4] = 0;
        actor_run_airborne_motion(CUR->actor, 0xD, 0, 0x7851, 4, 0x16);
        func_800328FC(CUR->actor);
    }
    /* Dead store, deleted by flow. Inferred, not recovered: it keeps the
     * 0x4000 skip label in use during jump1, so jump.c's "if (foo) bar;
     * else break;" range swap does not move the 0x1000 arm out of the
     * loop. Without it the arm and fall_left are relocated and cross-jumped
     * (see docs/campaigns/delta/delta3.md and tests/research/test_delta3.py). */
    in = 0;
    goto fall_loop;
landed:
    CUR->actor->fieldE8 = 0;
    CUR->action = 0x308;
    animation_select_stream(0, 0x1A);
    CUR->stream += 4;
    animation_advance((byte *)CUR->actor);
    CUR->args[4] = 0;
    actor_set_input_map(CUR->actor, (int)D_8009F9A0);
    field_800BF308 = 0;
    actor_run_airborne_motion(CUR->actor, 0xD, 0xFFF0F5C3, 0x7851, 2, -1);
    func_800320A4();
    func_800328FC(CUR->actor);
end:
    func_800328FC(actor);
}
