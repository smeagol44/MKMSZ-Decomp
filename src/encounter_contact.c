#include "action_calls.h"

typedef struct { byte pad[0x2C]; int x, y; byte pad34[0x14]; } Pose;
extern int D_800BF280, field_800EEB84, field_802C0CE8;
extern int stage_id, bridge_802F1E64;
extern short field_800C11BE, field_802C1AB0, field_802E8298;
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern Pose *field_802ECD70;
extern void func_80064C18(int, int, int), sfx_stop_descriptor(int);
extern signed char func_80065200(int);
extern int func_800665D0(short *, int, int, int, int);
extern void func_8006C27C(int);
extern void func_8006CA38(void), func_8006CBAC(void), func_8006CD58(void);

#define SCALE(value) ((int)((u32)(value) * 0x70) >> 9)
#define SOUND() \
    sound = func_80016008(500) == 0x8000 ? 3 : 4; \
    func_80064C18(sound, 0, func_80065200(field_802C1900->x))

#define TIMED_RESPONSE() \
    if (field_800C11DC->action == 0x701) { \
        SOUND(); \
    } else { \
        reset = 1; \
    } \
    if ((int)((u32)field_802C0CE8 - D_800BF280) < 100) { \
        install_action(field_800C11DC, func_8006CA38); \
    } else { \
        field_800C11BE = 0; \
        install_action(field_800C11DC, func_8006CBAC); \
    }

#define RESPONSE() \
    if (field_800C11DC->action == 0x700) { \
        SOUND(); \
    } else if ((field_800C11DC->action == 0x503) | (field_800C11DC->action == 0x300)) { \
        func_8006C27C(1); \
        SOUND(); \
        second = 0xB0; \
        if (func_80016008(500) == 0x8000) second = 0xAF; \
        func_80064C18(second, 6, func_80065200(field_802C1900->x)); \
    } else { \
        reset = 1; \
        install_action(field_800C11DC, func_8006CD58); \
    }

int func_8006C370(short *rect)
{
    int sound, second;
    short reset;

    g_player_controller->field63C = player_actor;
    g_player_controller->field640 = g_current_controller;
    reset = 0;
    if (field_802C1900->z == 0) {
        if (func_800665D0(rect, SCALE(field_802ECD70[12].x), SCALE(field_802ECD70[6].x),
                          SCALE(field_802ECD70[1].y), 0) == 0x4000)
            goto failed;
        if ((short)field_800C11DC->field654 <= 0)
            goto sound_only;

        /* Keep separate cases for the stock switch comparisons. */
        switch (g_player_controller->action) {
        case 0x10D:
            SOUND();
            func_8006C27C(1);
            break;
        case 0x105:
            TIMED_RESPONSE();
            break;
        case 0x10E:
            TIMED_RESPONSE();
            break;
        case 0x101:
            if (field_800C11DC->action == 0x701) {
                SOUND();
                break;
            }
            if (field_802C1AB0 != -1 && ((int)((u32)field_802C0CE8 - field_800EEB84) < 20 || !field_802C1AB0)) {
                field_802C1AB0++;
            } else {
                field_802C1AB0 = -1;
                reset = 1;
                install_action(field_800C11DC, func_8006CA38);
                break;
            }
            field_800EEB84 = field_802C0CE8;
            reset = 1;
            if (field_802C1AB0 >= 4) {
                field_802C1AB0 = 0;
                if (!field_800C11BE) {
                    field_800C11BE = -1;
                    install_action(field_800C11DC, func_8006CD58);
                } else {
                    install_action(field_800C11DC, func_8006CA38);
                }
            } else if (!field_802E8298) {
                install_action(field_800C11DC, func_8006CBAC);
            } else {
                install_action(field_800C11DC, func_8006CA38);
            }
            break;
        case 0x103:
            TIMED_RESPONSE();
            break;
        case 0x10C:
            RESPONSE();
            break;
        case 0x10B:
            RESPONSE();
            break;
        case 0x200:
            if (field_800C11DC->action == 0x700) {
                SOUND();
            } else {
                reset = 1;
                install_action(field_800C11DC, func_8006CD58);
            }
            break;
        case 0x201:
            if (field_800C11DC->action == 0x700) {
sound_only:
                SOUND();
            } else {
                reset = 1;
                install_action(field_800C11DC, func_8006CD58);
            }
            break;
        default:
            return 0x4000;
        }
    } else {
failed:
        return 0x4000;
    }
    if (stage_id == 8) {
        if (reset) {
            bridge_802F1E64 = 0;
            sfx_stop_descriptor(0x211);
        }
    }
    return 0x8000;
}
