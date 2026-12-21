#include "target_access.h"
#include "floor_search.h"
/* Task 8B W3: hand reconstructions in global code 0x80050000-0x8005FFFF.
 * Names are analysis labels; field views come from actors.h. */
#include "action_calls.h"
#include "restart.h"
extern void func_80003B54(void);
extern void func_80008B48(void);
extern void animation_seek_before_terminator(void);
extern void func_80032D28(void);
extern int func_80055FBC(void);
extern void func_80056D50(void);
extern void func_80064D08(int, int, int, signed char);
extern void pickup_action(void);
extern void func_80056A8C(void);
extern int field_800A141C;

extern int field_802C0FF0;
extern signed char func_80065200(int);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern byte *pickup_resources;
extern int stage_id;
extern int texture_acquire(short, short);
extern void texture_release(int);
extern byte *field_801AE714;
extern Actor *field_802C18F4;

/* Observed: process body; arg0 selects an animation (passed as a short to
 * animation_select_stream) and 0x22 disables the input checks in the second loop. */
void func_80054218(int arg0)
{
    u16 id;

    g_current_controller->args[7] = (u32)&field_800A141C;
    if (g_current_controller == g_player_controller && g_current_controller->field654 == 0) {
        g_current_controller->action = 0x509;
        func_800328FC(g_current_controller->actor);
    }
    id = g_current_controller->actor->field78;
    if ((id != 0x12) & (id != 0x1C) && g_current_controller->field654 == 0) {
        animation_select_second_phase(0x1E);
        animation_play_phase(4);
        func_80056D50();
    }
    if (g_current_controller->actor->field78 == 0xC)
        func_80064D08(0x14B, 2, 0, func_80064FA4());
    func_80032D28();
    if ((u16)func_80055FBC() == 0x4000) {
        animation_select_stream(0, arg0);
        animation_rate_init(2);
        while (1) {
            if (*(int *)g_current_controller->stream == 0) {
                func_80056A8C();
                controller_wait(2);
                RESUME(func_80003B54);
            }
            if (g_current_controller->actor->field78 != 0x1D)
                func_80008B48();
            animation_rate_advance();
            controller_wait(1);
        }
    }
    if (*g_current_controller->input & 0x4000) {
        func_80032D28();
        animation_select_stream(0, 4);
        animation_seek_before_terminator();
        animation_advance((byte *)g_current_controller->actor);
        g_current_controller->request = 0x12;
        RESUME(pickup_action);
        return;
    }
    animation_select_stream(0, arg0);
    animation_rate_init(2);
    while (1) {
        animation_rate_advance();
        if (*(int *)g_current_controller->stream == 0) {
            controller_wait(2);
            func_800328FC(g_current_controller->actor);
        }
        if ((u16)arg0 != 0x22) {
            if (*g_current_controller->input & 0x4000) {
                g_current_controller->request = 0x11;
                RESUME(pickup_action);
            }
            if (*g_current_controller->input & 0x1000) {
                g_current_controller->request = 0x10;
                RESUME(pickup_action);
            }
        }
        controller_wait(1);
    }
}

/* Observed: acquires a palette/texture pair (pickup_resources on stage 0,
 * field_801AE714 otherwise), spawns the actor kept in field_802C18F4, waits for
 * its flag 0x20 and animation, then moves it until y reaches a stage-dependent
 * limit (speed adjusted by +-0x4E20 near the end), plays sound 0x36, waits until
 * field_802C18F4 is cleared and releases everything.  The palette offset is
 * assigned to a local inside the argument (keeps the constant in its own pseudo
 * before the base load); stream offsets go through a local as well. */
void func_8005601C(void)
{
    int pal, palette, texture, limit, offset, phase;
    u32 speed;
    int render;
    byte *base;

    field_802C18F4 = 0;
    if (stage_id == 0) {
        palette = palette_acquire(pickup_resources + (pal = 0x8E18), 0x100, 0);
        if (palette < 0)
            controller_exit_current();
        texture = texture_acquire(0x41, 0x44);
        if (texture < 0) {
            palette_release(palette);
            controller_exit_current();
        }
        base = pickup_resources;
        field_802C18F4 = actor_from_selector((u32 *)(base + 0x20), 0, base, 1);
        offset = *(int *)(base + 0x20);
        g_current_controller->stream = pickup_resources + offset;
    } else {
        palette = palette_acquire(field_801AE714 + (pal = 0x372FC), 0x100, 0);
        if (palette < 0)
            controller_exit_current();
        texture = texture_acquire(0x3C, 0x44);
        if (texture < 0) {
            palette_release(palette);
            controller_exit_current();
        }
        base = field_801AE714;
        field_802C18F4 = actor_from_selector((u32 *)(base + 0x124), 0, base, 1);
        offset = *(int *)(base + 0x124);
        g_current_controller->stream = field_801AE714 + offset;
    }
    field_802C18F4->palette = palette - 0x80;
    field_802C18F4->texture_copy = texture;
    field_802C18F4->x = 0;
    field_802C18F4->y = 0;
    field_802C18F4->layer = field_802C0FF0 + 1;
    field_802C18F4->fieldD8 = 0x6C;
    render = player_actor->render & 0x10;
    field_802C18F4->flags = 0x22;
    field_802C18F4->render = render | 0x1040;
    actor_list_insert(field_802C18F4, &active_actors);
    animation_advance((byte *)field_802C18F4);
    while (!(field_802C18F4->flags & 0x20))
        controller_wait(2);
    animation_rate_init(2);
    while (field_802C18F4->step == 0) {
        animation_rate_advance();
        controller_wait(2);
    }
    if (stage_id == 0) {
        offset = *(int *)(pickup_resources + 0x24);
        g_current_controller->stream = pickup_resources + offset;
        limit = 0x86470;
    } else {
        offset = *(int *)(field_801AE714 + 0x128);
        g_current_controller->stream = field_801AE714 + offset;
        limit = -0xEDE90;
    }
    animation_rate_init(4);
    field_802C18F4->field14 = 0;
    if (field_802C18F4->y < limit) do {
        if (limit - 0x9C40 < field_802C18F4->y) {
            field_802C18F4->layer = 0;
            speed = field_802C18F4->field14;
            field_802C18F4->field14 = (field_802C18F4->render & 0x10) ? speed + 0x4E20 : speed - 0x4E20;
        }
        phase = field_802C18F4->phase + field_802C18F4->step;
        field_802C18F4->phase = phase;
        if (limit < field_802C18F4->y + ((phase >> 7) + (phase >> 8)))
            field_802C18F4->y = limit;
        animation_rate_advance();
        controller_wait(2);
    } while (field_802C18F4->y < limit);
    gameplay_sfx_wrapper(0x36, 0, func_80065200(field_802C18F4->x));
    field_802C18F4->field14 = 0;
    field_802C18F4->phase = 0;
    field_802C18F4->step = 0;
    if (field_802C18F4) do {
        controller_wait(2);
    } while (field_802C18F4);
    actor_list_remove(g_current_controller->actor, &active_actors);
    texture_release((short)g_current_controller->actor->texture_copy);
    palette_release(g_current_controller->actor->palette + 0x80);
    controller_exit_current();
}

/* View of the Controller words at 0x680-0x693 (actors.h keeps 0x688-0x693 as padding). */
typedef struct {
    byte pad[0x680];
    u32 field680;
    void *field684;
    int field688, field68C, field690;
} ControllerView680;
extern byte *field_80111528, *field_80112008, *field_802C0FA0, *field_80111ED0, *field_802E7DC4;
extern byte *field_802E823C, *field_802E83E4;
extern FloorSearchRow *field_800C2568;
extern int field_8009A644[];
extern void func_8005E1FC(void);

/* Observed: chooses a new animation base by a->field78 (0x15-0x18 and 0xF),
 * clones a 0x207 process running func_8005E1FC and seeds its words 0x680-0x690.
 * The four similar cases are written out in full; GCC cross-jumps their tails. */
void func_80057478(Actor *a)
{
    u16 id = a->field78;
    ControllerView680 *c;
    int y;

    if (id == 0x15) {
        a->base = field_80111528;
        g_current_controller->actor->field78 = 0x14;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = g_current_controller->floor_y + 0xAC00;
        c->field684 = field_80112008;
        c->field688 = 0x1B7DC;
        c->field68C = 0;
        c->field690 = 0;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    } else if (id == 0x16) {
        a->base = field_80111528;
        g_current_controller->actor->field78 = 0x14;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = g_current_controller->floor_y + 0xBE00;
        c->field684 = field_802C0FA0;
        c->field688 = 0x1C418;
        c->field68C = 0;
        c->field690 = 0;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    } else if (id == 0x17) {
        a->base = field_80111528;
        g_current_controller->actor->field78 = 0x14;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = g_current_controller->floor_y + 0xC800;
        c->field684 = field_80111ED0;
        c->field688 = 0x1306C;
        c->field68C = 0;
        c->field690 = 0;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    } else if (id == 0x18) {
        a->base = field_80111528;
        g_current_controller->actor->field78 = 0x14;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = g_current_controller->floor_y + 0xB900;
        c->field684 = field_802E823C;
        c->field688 = 0x19134;
        c->field68C = 0;
        c->field690 = 0;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    } else if (id == 0xF) {
        y = find_floor_by_span(0x30, g_current_controller->actor->x >> 8, g_current_controller->actor->y >> 8);
        y = TARGET_AT(u32, field_800C2568, (u32)y * sizeof(FloorSearchRow) + 4) << 8;
        a->base = field_802E7DC4;
        g_current_controller->actor->field78 = 0xE;
        animation_select_stream(0, 0);
        a->descriptor = (u32 *)g_current_controller->stream;
        g_current_controller->args[6] = g_current_controller->actor->x;
        g_current_controller->args[7] = g_current_controller->actor->y;
        c = (ControllerView680 *)controller_clone_alloc(0x207, func_8005E1FC);
        c->field680 = y + 0xAC00;
        c->field688 = 0x1C6AC;
        c->field68C = 1;
        c->field690 = 0;
        c->field684 = field_802E83E4;
        a->render &= ~0x100;
        g_current_controller->field6BC &= 1;
        g_current_controller->field6BC |= field_8009A644[g_current_controller->actor->field78];
    }
}
