#include "action_calls.h"

typedef struct {
    byte pad[0x44];
    int field44;
} Record44;

extern int field_800BF358, field_802C1928, field_802C1AB8;
extern Actor *field_802C1900;
extern Record44 *field_802ECD70;

extern int func_80015F80(unsigned int n);
extern int func_800343E8(void);
extern void func_80064C18(int slot, int arg, int value);
extern signed char func_80065200(int x);
extern void func_80067BF4(void);
extern void func_80067CD0(byte *, int);
extern void func_8006E2E0(void), func_8006E42C(void), func_8006E578(void), func_8006E6D4(void);
extern void func_8006E82C(void), func_8006EA34(void), func_8006EB8C(void), func_8006EEEC(void);

extern int field_800A4D98[];
extern void D_8004F468(void), func_8004F7F8(void);
extern int func_8002E1FC(Controller *, u16 *);
extern int func_800672B0(void), func_80067754(void), func_8006C954(int *, short);

/* Phase 2 selects the alternate frame step. The repeated frame check is in stock. */
void func_8006E82C(void)
{
    u16 damage;
    int triggered = 0, frame;
    short phase = 0;
    u32 *stream, word;

    func_80067CD0((byte *)field_802C1AB8, 11);
    stream = (u32 *)g_current_controller->stream;
    field_802ECD70->field44 = 0;
    do {
        if (phase == 2) {
            frame = func_80067754();
            if (frame == 13) phase = 0;
        } else {
            frame = func_800672B0();
            if ((phase == 1) & (frame == 18)) phase = 2;
        }
        if (((!triggered) & (frame >= 13)) && frame < 19) {
            int *index = field_800A4D98;
            if (!(field_802C1900->render & 0x10)) index += 6;
            if (func_8006C954(index, 1) == 0x8000) {
                g_player_controller->args[6] = field_802C1900->x;
                if (g_player_controller->field6B2) {
                    damage = 16;
                    func_8002E1FC(g_player_controller, &damage);
                    triggered = 1;
                    g_player_controller->args[7] = 1;
                    g_player_controller->saved_entry = D_8004F468;
                    actor_install_reaction((int)D_8004F468, g_player_controller);
                } else {
                    if (frame >= 13) {
                        triggered = 1;
                        phase = 1;
                        damage = 25;
                        func_8002E1FC(g_player_controller, &damage);
                    }
                    g_player_controller->args[7] = frame;
                    g_player_controller->saved_entry = func_8004F7F8;
                    actor_install_reaction((int)func_8004F7F8, g_player_controller);
                }
            }
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xFF00) |
                            ((word << 8) & 0xFF0000) | (word << 24)) - 1));
}

/* Keep the original distance across the stream change, but re-read the actor's
 * position when testing whether the reaction is inside the two bounds. */
void func_8006F1CC(void)
{
    int x, cue, distance, react;
    short roll;
    u16 action;

    if (g_player_controller->action == 0x502) return;

    cue = func_80015F80(3) + 0x209;
    func_80064C18(cue, 0, func_80065200(field_802C1900->x));
    x = field_802C1900->x;
    distance = (int)((u32)x - player_actor->x);
    if (distance < 0) distance = (int)((u32)player_actor->x - x);
    if (distance < 0x7DE4) {
        action = g_player_controller->action;
        if (((action == 0x210) | (action == 0x215)) &&
            field_800BF358 < x && x < field_802C1928) {
            g_current_controller->action = 0x100;
            func_8006E2E0();
            return;
        }
    }

    if (g_current_controller->action == 0x305 && (u16)func_800343E8() == 0x8000) {
        func_80067CD0((byte *)field_802C1AB8, 2);
        field_802ECD70->field44 = 6;
        func_80067BF4();
    }
    g_current_controller->action = 0x100;

    react = 0;
    if (((g_player_controller->action == 0x302) | (g_player_controller->action == 0x106)) ||
        ((g_player_controller->action == 0x107) || (g_player_controller->action == 0x108)) ||
        ((g_player_controller->action == 0x210) | (g_player_controller->action == 0x215)))
        react = 1;
    if (distance < 0x7DE4 ||
        ((g_player_controller->action == 0x210) | (g_player_controller->action == 0x215))) {
        int current_x;
        if (react && (current_x = field_802C1900->x) > field_800BF358 && current_x < field_802C1928)
            func_8006E2E0();
        else if (func_80016008(500) == 0x8000)
            func_8006E42C();
        else if (func_80016008(250) == 0x8000)
            func_8006E578();
        else if (field_802C1900->field78 != 0x1F)
            func_8006E578();
        else
            func_8006E82C();
    } else if (distance > 0xD622) {
        if (field_802C1900->field78 == 0x20)
            func_8006EB8C();
        else if (field_802C1900->field78 == 0x21)
            func_8006EEEC();
        else
            func_8006E82C();
    } else {
        roll = func_80015F80(100);
        if (roll < 33)
            func_8006E6D4();
        else if (roll < 66)
            func_8006E578();
        else if (field_802C1900->field78 == 0x20)
            func_8006EB8C();
        else if (field_802C1900->field78 == 0x21)
            func_8006EEEC();
        else
            func_8006EA34();
    }
}
