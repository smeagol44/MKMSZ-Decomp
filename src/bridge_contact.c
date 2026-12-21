#include "action_calls.h"
extern byte D_802F220C;
extern int bridge_802F1E64;
extern Controller *bridge_802F2228;
extern Actor *field_802C1900;
extern Actor *field_802C19C8;
extern void func_80064C18(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern signed char func_80065200(int x);
extern void func_802F1768(void);
extern void func_802F18E0(void);
extern int func_800665D0(short *, int, int, int, int);

typedef struct {
    byte pad[0x2C];
    int x, y;
    byte pad34[0x14];
} BridgeRecord;
extern BridgeRecord *field_801AE460;

#define SCALE(v) ((int)((u32)(v) << 7) >> 9)

int func_802F1B00(short *box)
{
    Actor *saved;
    int result, second, sound;

    g_player_controller->field63C = player_actor;
    g_player_controller->field640 = g_current_controller;
    if (bridge_802F2228->action == 0x503)
        return 0x4000;
    second = 0;
    saved = field_802C1900;
    field_802C1900 = field_802C19C8;
    result = func_800665D0(box, SCALE(field_801AE460[2].x) - 20,
                           SCALE(field_801AE460[1].x) - 30, SCALE(field_801AE460[1].y), 0);
    field_802C1900 = saved;
    if (result == 0x4000) {
        second = 1;
        field_802C1900 = field_802C19C8;
        result = func_800665D0(box, SCALE(field_801AE460[0].x) + 40,
                               SCALE(field_801AE460[0].x), SCALE(field_801AE460[0].y), 0);
        field_802C1900 = saved;
        if (result == 0x4000)
            return 0x4000;
    }
    if ((short)bridge_802F2228->field654 <= 0)
        goto play;
    switch (g_player_controller->action) {
    case 0x101:
        D_802F220C = 1;
    play:
        sound = func_80016008(500) == 0x8000 ? 3 : 4;
        func_80064C18(sound, 0, func_80065200(field_802C19C8->x));
        break;
    case 0x105:
    case 0x10B:
    case 0x10C:
    case 0x10E:
    case 0x200:
    case 0x201:
        if (second)
            install_action(bridge_802F2228, func_802F18E0);
        else
            install_action(bridge_802F2228, func_802F1768);
        break;
    default:
        D_802F220C = 1;
    }
    bridge_802F1E64 = 0;
    sfx_stop_descriptor(0x21C);
    return 0x8000;
}
