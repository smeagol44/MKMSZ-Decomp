#include "actors.h"

extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);
extern int func_80015F80(int), func_80016008(int), wess_event_status(int);
extern void func_80064D08(int, int, int, signed char);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16), animation_select_second_phase(int), animation_skip_phase(void);
extern int animation_advance(byte *);
extern void func_800471C0(u32, u32, int), func_80048A5C(u32, u32);
extern void wess_stop_sequence(int), wess_stop_all(void);

void func_80028D10(void)
{
    int id = func_80015F80(3) + 44;
    gameplay_sfx_wrapper(id, 0, func_80064FA4());
}

void func_80028D54(void)
{
    int id = (-(func_80016008(500) != 0x8000) & 0x21) | 0x20;
    gameplay_sfx_wrapper(id, 0, func_80064FA4());
}

void func_8003E2B4(void)
{
    gameplay_sfx_wrapper(0xF7, 0, func_80064FA4());
    animation_select_stream(1, 0);
    animation_play_phase(2);
}

int func_800400E4(void)
{
    /* All five calls execute even if an earlier one returned 3. */
    int found = wess_event_status(0x164) == 3;
    if (wess_event_status(0x165) == 3) found = 1;
    if (wess_event_status(0x166) == 3) found = 1;
    if (wess_event_status(0x167) == 3) found = 1;
    if (wess_event_status(0x168) == 3) found = 1;
    return found;
}

void func_80047480(u32 a, u32 b)
{
    Actor *actor = g_current_controller->actor;
    int i;
    func_80064D08(0x1DA, 2, 0, func_80064FA4());
    animation_select_stream(1, 0);
    for (i = 0; i < 5; i++) {
        animation_advance((byte *)actor);
        func_800471C0(a, b, 4);
    }
    animation_select_second_phase(65);
    for (i = 0; i < 4; i++) {
        animation_advance((byte *)actor);
        func_800471C0(a, b, 4);
    }
    animation_select_second_phase(65);
    animation_skip_phase();
    for (i = 0; i < 4; i++) {
        animation_advance((byte *)actor);
        func_800471C0(a, b, 4);
    }
    animation_select_second_phase(65);
    animation_skip_phase();
    animation_skip_phase();
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        func_800471C0(a, b, 4);
    }
    animation_select_stream(0, 0);
}

void func_80048CF0(u32 a, u32 b)
{
    Actor *actor = g_current_controller->actor;
    int i;
    func_80064D08(0x1D7, 3, 0, func_80064FA4());
    for (i = 0; i < 30; i++) {
        func_80048A5C(a, b);
        animation_advance((byte *)actor);
        func_800471C0(a, b, 3);
    }
}

void func_80057AD0(void)
{
    gameplay_sfx_wrapper(0x49, 0, func_80064FA4());
}

void func_800649D8(int id) { wess_stop_sequence(id); }
void func_800649F8(void) { wess_stop_all(); }

typedef struct {
    u16 sequence;
    byte field2;
    signed char field3;
    byte pad[6];
} SoundRow;

extern SoundRow field_800A1730[];

/* All six direct callers compare the forwarded result with 3.
 * Call sites: global 80035E08 / 8006D20C, water 802EEE2C,
 * bridge 802F0FB0, fire 802EF4B4 / 802EF4F4. */
int func_80064E90(int slot)
{
    return wess_event_status(field_800A1730[slot].sequence);
}

int func_80065388(int slot)
{
    return field_800A1730[slot].field3;
}
