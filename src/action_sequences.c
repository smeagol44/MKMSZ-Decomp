#include "actors.h"

extern void controller_wait(int), func_80031070(u16);
extern byte *func_8002FE54(u16, short);
extern int animation_advance(byte *);
extern void func_80030378(int), func_800303D8(void);
extern signed char func_80064FA4(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern void func_80064B98(int, int, int, int, int);
extern int func_8004CF3C(Actor *, int);
extern void actor_clear_motion(Actor *), func_8002B74C(void);
extern void func_8002B05C(Actor *, int);
extern byte field_8009F988[];
extern Controller *controller_clone_alloc(int, Process);
extern Controller *controller_find_masked(u16, u16);
extern void func_80037CA0(void), func_80049668(void), func_800432E0(void);
void func_800556A4(void);

void func_80032880(Actor *actor)
{
    int y;
    actor_clear_motion(actor);
    y = g_current_controller->floor_y;
    if (y >= 30000) y = actor->y;
    actor->y = y;
    actor->flags |= 4;
    func_8002B74C();
    g_current_controller->field6BE |= 0x10;
    func_8002B05C(g_current_controller->actor, (int)field_8009F988);
}

static __inline__ void start_sound(void)
{
    func_80064B98(0, 2, 0, func_80064FA4(), g_current_controller->actor->field78);
}

static __inline__ void start_child(int index, int argument)
{
    Controller *child;
    func_80032880(g_current_controller->actor);
    start_sound();
    func_8002FE54(1, index);
    func_80031070(5);
    child = controller_clone_alloc(0x800, func_800432E0);
    child->field698 = argument;
    func_80031070(5);
    controller_wait(30);
    func_80031070(4);
}

void func_8004319C(void) { start_child(0, 0); }
void func_8004323C(void) { start_child(1, 0x3000); }

/* Sample the low half until 0x8000 latches. All five waits still run. */
static __inline__ void sample_action(int sound, int index, int test, int delay)
{
    int i, result = 0x4000;
    func_80032880(g_current_controller->actor);
    i = 0;
    start_sound();
    gameplay_sfx_wrapper(sound, 0, func_80064FA4());
    func_8002FE54(0, index);
    func_80031070(3);
    do {
        if (result != 0x8000)
            result = func_8004CF3C(g_current_controller->actor, test) & 0xFFFF;
        controller_wait(1);
        i++;
    } while (i < 5);
    if (result == 0x8000) controller_wait(delay);
    func_80031070(3);
}

void func_800436DC(void) { sample_action(2, 15, 3, 20); }
void func_800437D8(void) { sample_action(48, 14, 2, 30); }
void func_800438D4(void) { sample_action(48, 17, 0, 50); }

extern int player_floor_test(void);
extern void func_8002E1FC(Controller *, short *);
extern void func_8002E078(int, Controller *);
extern void func_80058884(void);

void func_80043A20(void)
{
    short value = 15;
    func_80032880(g_current_controller->actor);
    func_8002FE54(1, 8);
    func_80031070(8);
    controller_wait(20);
    func_80031070(5);
    gameplay_sfx_wrapper(0x128, 0, func_80064FA4());
    func_800556A4();
    if (player_floor_test() == 0x4000) {
        func_80064B98(6, 2, 0, func_80064FA4(), g_player_controller->actor->field78);
        func_8002E1FC(g_player_controller, &value);
        func_8002E078((int)func_80058884, g_player_controller);
    }
    controller_wait(40);
    func_80031070(5);
}

extern void func_80043B18(int, byte *, int);
extern byte field_800A0CF4[], field_800A0D94[], field_800A0E34[];
extern byte field_800A0ED4[], field_800A0F74[];

void func_80043DD4(void) { func_80043B18(4, field_800A0CF4, 0); }
void func_80043E00(void) { func_80043B18(1, field_800A0D94, 0); }
void func_80043E2C(void) { func_80043B18(2, field_800A0E34, 1); }
void func_80043E58(void) { func_80043B18(5, field_800A0ED4, 1); }
void func_80043E84(void) { func_80043B18(3, field_800A0F74, 2); }

static __inline__ void step(Actor *actor)
{
    animation_advance((byte *)actor);
    controller_wait(4);
}

static __inline__ void begin(Actor *actor, int index)
{
    int i = 0;
    start_sound();
    func_8002FE54(1, index);
    do {
        step(actor);
        i++;
    } while (i < 3);
    animation_advance((byte *)actor);
}

void func_80049540(void)
{
    int i, result = 0x4000;
    Actor *actor = g_current_controller->actor;
    begin(actor, 5);
    i = 0;
    do {
        controller_wait(1);
        if (result == 0x4000)
            result = func_8004CF3C(actor, 0x13) & 0xFFFF;
        i++;
    } while (i < 3);
    if (result == 0x8000) {
        func_800556A4();
        controller_wait(40);
        func_80030378(0x46);
        func_800303D8();
    } else {
        func_80030378(0x46);
    }
    func_80031070(6);
}

void func_800498A8(void)
{
    Actor *actor = g_current_controller->actor;
    func_8002FE54(1, 2);
    step(actor);
    step(actor);
    step(actor);
    animation_advance((byte *)actor);
    controller_clone_alloc(0x800, func_80049668);
    controller_wait(40);
    func_80030378(0x43);
    func_80031070(4);
}

void func_80049940(void)
{
    Actor *actor = g_current_controller->actor;
    int result;
    begin(actor, 6);
    func_8004CF3C(actor, 0x16);
    controller_wait(4);
    start_sound();
    func_80030378(0x47);
    step(actor);
    step(actor);
    step(actor);
    animation_advance((byte *)actor);
    result = func_8004CF3C(actor, 0x17) & 0xFFFF;
    controller_wait(4);
    if (result == 0x8000) controller_wait(30);
    func_80030378(0x47);
    func_800303D8();
    func_80031070(8);
}

void func_80049AA8(void)
{
    Actor *actor = g_current_controller->actor;
    begin(actor, 4);
    func_8004CF3C(actor, 0x14);
    controller_wait(4);
    start_sound();
    func_80030378(0x45);
    step(actor);
    step(actor);
    animation_advance((byte *)actor);
    func_8004CF3C(actor, 0x15);
    controller_wait(4);
    func_80030378(0x45);
    func_800303D8();
    func_80031070(4);
}

/* The clone inherits these words. The actor slot holds a sentinel here. */
void func_800556A4(void)
{
    Actor *actor = g_current_controller->actor;
    u32 a = g_current_controller->args[6], b = g_current_controller->args[7];
    g_current_controller->actor = (Actor *)1;
    g_current_controller->args[6] = 1;
    g_current_controller->args[7] = 1;
    if (!controller_find_masked(0x103, 0xFFFF))
        controller_clone_alloc(0x103, func_80037CA0);
    g_current_controller->actor = actor;
    g_current_controller->args[6] = a;
    g_current_controller->args[7] = b;
}
