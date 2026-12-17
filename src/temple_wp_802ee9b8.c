#include "action_calls.h"

typedef struct {
    int kind;
    byte field4;
    byte field5;
    byte pad6[2];
    short field8;
} SoundParams;
/* Persistent overlay storage. The sender copies all 20 bytes. */
typedef union { SoundParams params; byte message[20]; } TempleSound;

extern int field_80111E44[3];
extern int field_80111E48;
extern void func_80064EC8(int, int, int, SoundParams *);
extern signed char func_80065200(int x);
extern void func_80080D40(int, void *);
extern void func_80081148(int);
extern short g_stage_selector;
extern int *scene_trigger;
extern TempleSound field_802F1A88, field_802F1AA0;
extern int temple_802F1AB4;

#define ACTIVE ((scene_trigger[6] & 0x80) && scene_trigger[5])
#define LEVEL (105 - ((field_80111E44[0] + 0x1E4100) >> 11))

void func_802EE9B8(void)
{
    if (g_stage_selector < 2) return;
    if (temple_802F1AB4 == 0) {
        if (field_80111E48 < 300000) return;
    } else if (!ACTIVE && field_802F1A88.params.field5 != 127) {
        field_802F1A88.params.field5 = 127;
        func_80081148(8);
        func_80081148(9);
        temple_802F1AB4 = -1;
    }
    if (temple_802F1AB4 == -1) {
        if (field_80111E44[0] > -0x1AFC00) return;
        func_80064EC8(0x3A, 9, 0, &field_802F1AA0.params);
        temple_802F1AB4 = 1;
    }
    if (temple_802F1AB4 == 0 && field_80111E44[0] <= -0x1AFC00) {
        if (ACTIVE) func_80064EC8(0x39, 8, 0, &field_802F1A88.params);
        func_80064EC8(0x3A, 9, 0, &field_802F1AA0.params);
        temple_802F1AB4 = 1;
    } else if (temple_802F1AB4 == 1) {
        if (field_80111E44[0] > -0x1AFC00) {
            func_80081148(8);
            func_80081148(9);
            temple_802F1AB4 = 0;
            return;
        }
        if (ACTIVE) {
            field_802F1A88.params.field5 = func_80065200(g_current_controller->actor->x);
            field_802F1A88.params.field4 = LEVEL;
            func_80080D40(8, &field_802F1A88);
        }
        field_802F1AA0.params.field5 = 0;
        field_802F1AA0.params.field4 = LEVEL;
        func_80080D40(9, &field_802F1AA0);
    }
}
