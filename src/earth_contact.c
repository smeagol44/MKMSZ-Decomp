#include "action_calls.h"

typedef struct {
    byte pad0[0x2C];
    int x, y;
    byte pad34[0x10];
    int frame;
} Pose;

extern short field_800ED938;
extern Controller *field_800C11CC, *earth_controller_reload;
extern Pose *field_8010BCA0;
extern Actor *field_802C1900;
extern void func_80064C18(int, int, int);
extern signed char func_80065200(int);
extern int func_800665D0(short *, int, int, int, int);
extern void earth_boss_apply_damage(int), func_8006AE4C(void), func_8006B118(void);
extern void earth_check_throw_window(void), func_8006B45C(void);

#define SOUND() \
    sound = func_80016008(500) == 0x8000 ? 3 : 4; \
    func_80064C18(sound, 0, func_80065200(field_802C1900->x))

#define DIRECT() \
    earth_boss_apply_damage(1); \
    SOUND(); \
    second = 0xB0; \
    if (func_80016008(500) == 0x8000) second = 0xAF; \
    func_80064C18(second, 6, func_80065200(field_802C1900->x))

/* Both switch helpers break out of the case when they handle the action. */
#define CHECK_700() \
    if (field_800C11CC->action == 0x700) { \
        SOUND(); \
        if (field_8010BCA0->frame == 5) \
            install_action(field_800C11CC, earth_check_throw_window); \
        break; \
    }

#define CONTACT(entry) \
    if ((field_800C11CC->action == 0x503) | (field_800C11CC->action == 0x300)) { \
        DIRECT(); \
        break; \
    } \
    install_action(field_800C11CC, entry)

int func_80066A84(short *rect)
{
    int sound, second;

    g_player_controller->field63C = player_actor;
    g_player_controller->field640 = g_current_controller;
    if (func_800665D0(rect, -10, -10, (int)((u32)field_8010BCA0[1].y * 0xE0) >> 9, 20) == 0x4000)
        return 0x4000;
    if (field_800ED938 && ((g_player_controller->action == 0x210) | (g_player_controller->action == 0x215)))
        return 0x4000;
    if ((short)field_800C11CC->field654 <= 0 || field_800ED938) {
        SOUND();
        return 0x8000;
    }
    if (field_800C11CC->action == 0x300) {
        DIRECT();
        return 0x8000;
    }

    switch (g_player_controller->action) {
    case 0x10E:
        CONTACT(func_8006AE4C);
        break;
    case 0x105:
        CONTACT(func_8006AE4C);
        break;
    case 0x103:
        CONTACT(func_8006AE4C);
        break;
    case 0x10C:
        CHECK_700();
        CONTACT(func_8006AE4C);
        break;
    case 0x10B:
        CHECK_700();
        CONTACT(func_8006B118);
        break;
    case 0x201:
        CHECK_700();
        /* Case 0x201 reloads 800C11CC at 80066D9C. */
        install_action(earth_controller_reload, func_8006B45C);
        break;
    case 0x200:
        CHECK_700();
        install_action(field_800C11CC, func_8006B45C);
        break;
    case 0x10D:
    case 0x101:
        SOUND();
        earth_boss_apply_damage(1);
        break;
    default:
        return 0x4000;
    }
    return 0x8000;
}
