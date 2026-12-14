#include "actors.h"

extern void controller_wait(int), controller_remove(Controller *), func_80028564(void);
extern Controller *controller_clone_alloc(int, Process);
extern void texture_release(int);
extern int palette_acquire(byte *, short, short), texture_acquire(short, short);
extern int animation_advance(byte *);
extern void func_8002B05C(Actor *, int), actor_clear_motion(Actor *);
extern byte *func_8002FE54(u16, short);
extern void func_80031070(u16), animation_rate_init(u16);
extern void func_800303D8(void), func_80030484(short), func_80030FB0(u16, short);
extern void func_80064D08(int, int, int, signed char);
extern void func_80064B98(int, int, int, int, int);
extern signed char func_80064FA4(void);
extern void player_set_horizontal_velocity(Actor *, u32);
extern void func_80028C68(void), func_80032880(Actor *);
extern short field_802ECCC8, field_800C11B4;
extern byte field_8009F988[], field_8009F9E8[];

void func_8002B2E4(void)
{
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    actor_clear_motion(g_current_controller->actor);
    func_8002FE54(0, 4);
    g_current_controller->action = 0x302;
    func_80031070(2);
}

void func_8002B344(void)
{
    actor_clear_motion(g_current_controller->actor);
    func_8002FE54(0, 6);
    g_current_controller->action = 0x701;
    func_80031070(3);
}

void func_8002EB38(void)
{
    int speed = 0x90000;
    Actor *actor;
    if (g_current_controller->actor->field78 == 10) {
        speed = 0xB0000;
        func_80064D08(0x17D, 1, 0, func_80064FA4());
    }
    g_current_controller->action = 0x30E;
    func_8002FE54(0, 0x2B);
    animation_rate_init(2);
    actor = g_current_controller->actor;
    {
        int velocity = -speed;
        if (!(actor->render & 0x10)) velocity = speed;
        player_set_horizontal_velocity(actor, velocity);
    }
}

static __inline__ void step101(void)
{
    func_80028C68();
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    g_current_controller->action = 0x101;
    func_80031070(4);
}

void func_8002FB08(void)
{
    func_8002FE54(0, 14);
    step101();
    step101();
}

void func_80031C10(void)
{
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    actor_clear_motion(g_current_controller->actor);
    func_8002B05C(g_current_controller->actor, (int)field_8009F988);
    func_8002FE54(0, 3);
    func_80031070(2);
}

void func_80032AF8(Controller *c);

void func_80032810(void)
{
    field_802ECCC8 = 0;
    field_800C11B4 = 0;
    func_80032AF8(g_current_controller);
    actor_clear_motion(g_current_controller->actor);
    func_8002FE54(0, 12);
    g_current_controller->action = 0x700;
    func_80031070(3);
}

void func_80032AF8(Controller *c)
{
    Controller *other;
    g_current_controller->floor_y = 0x1000000;
    if (c->field6B0) {
        other = c->field644;
        if (other) {
            other->field644 = 0;
            c->field6EC = 12;
        }
    }
    if (c == g_player_controller) c->field69C = 0;
    c->field644 = 0;
    c->field6B0 = 0;
}

void func_80032CF4(void)
{
    func_8002B05C(g_current_controller->actor, (int)field_8009F9E8);
}

/* The second attachment alone honors render bit 7. Unlink before
 * reading the controller field, even when the texture was retained. */
void func_80034578(void)
{
    Actor *a = g_current_controller->field648;
    if (a) {
        if (a->texture102) texture_release(a->texture102);
        actor_list_remove(a, &active_actors);
        g_current_controller->field648 = 0;
        if (a->field4) controller_remove(a->field4);
    }
    a = g_current_controller->field64C;
    if (a) {
        if (a->texture102 && !(a->render & 0x80)) texture_release(a->texture102);
        actor_list_remove(a, &active_actors);
        g_current_controller->field64C = 0;
        if (a->field4) controller_remove(a->field4);
    }
}

typedef struct { short index, active, size, field6; } PaletteView;
extern PaletteView actor_palette_table[];
extern u32 field_800B1448[];

void func_80034740(void)
{
    Actor *a = g_current_controller->actor;
    u16 id = palette_acquire(a->base + field_800B1448[a->field78] + 4, 256, 0) - 0x80;
    a->palette = id;
    a->field80 = actor_palette_table[(short)id].active;
    a->render &= ~0x1000;
#define RESET_CHANNEL(i) \
    g_current_controller->actor->channels[2][i] = -128; \
    g_current_controller->actor->channels[0][i] = -128; \
    g_current_controller->actor->channels[1][i] = -128
    RESET_CHANNEL(0);
    RESET_CHANNEL(1);
    RESET_CHANNEL(2);
    RESET_CHANNEL(3);
#undef RESET_CHANNEL
}

extern int func_80034A20(void);
int func_800349C0(void)
{
    Controller *current = g_current_controller;
    Actor *a = current->actor;
    int result;
    g_current_controller = g_player_controller;
    g_current_controller->actor = g_player_controller->actor;
    result = func_80034A20() & 0xFFFF;
    g_current_controller = current;
    current->actor = a;
    return result;
}

u32 func_80034B14(Controller *c)
{
    Controller *player = g_player_controller;
    if (c == player) return 0;
    if (!player) return 0;
    return player->action;
}

void func_80035528(int start)
{
    int next = (int)g_current_controller->stream - 24;
    g_current_controller->stream = (byte *)next;
    if (next < start) g_current_controller->stream = (byte *)(start + 84);
    animation_advance((byte *)g_current_controller->actor);
}

extern void func_80062294(void), func_8003E170(void), func_8000B830(void);
void func_8003DE58(void)
{
    int id = texture_acquire(76, 64);
    if (id > 0) {
        u32 saved = g_current_controller->args[4];
        g_current_controller->args[1] = 16;
        g_current_controller->args[2] = 3;
        g_current_controller->args[3] = 1;
        g_current_controller->args[4] = id;
        controller_clone_alloc(0x100, func_80062294);
        g_current_controller->args[1] = 0;
        controller_clone_alloc(0x100, func_80062294);
        g_current_controller->args[4] = saved;
    }
}

void func_8003E0DC(void)
{
    func_80064D08(0x107, 5, 0, func_80064FA4());
    func_8002FE54(1, 2);
    func_80031070(3);
    controller_clone_alloc(0x800, func_8003E170);
    func_8002FE54(1, 2);
    func_800303D8();
    func_80031070(3);
    func_80030FB0(8, 2);
    controller_wait(30);
    func_8000B830();
}

extern int func_8002E978(int, int, int, int, int, int);
extern u16 field_802ECD88;
extern void func_80032D28(void);

void func_8003FFC4(void)
{
    Actor *a = g_current_controller->actor;
    func_80032880(a);
    func_80064D08(0x14B, 2, 0, func_80064FA4());
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
    func_80030484(0x4B);
    controller_wait(1);
    animation_advance((byte *)a);
    controller_wait(1);
    g_current_controller->field6C2 = 12;
    func_8002E978(0, 2, 0x10E, 0x4B, 1, 12);
    g_current_controller->action = 0x603;
    if (field_802ECD88 == 1) controller_wait(10);
    g_current_controller->action = 0x603;
    func_80031070(4);
    func_80032D28();
}

void func_8004CDF8(Actor *actor)
{
    controller_remove(actor->field4);
    actor_list_remove(actor, &active_actors);
    func_80028564();
}
