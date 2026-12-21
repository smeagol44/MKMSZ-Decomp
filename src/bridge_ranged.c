#include "action_calls.h"
extern int D_802F2204;
extern int bridge_802F2214;
extern Controller *bridge_802F2228;
extern Actor *field_802C19C8;
extern int func_8002E1FC(Controller *c, u16 *damage);
extern void func_80053410(void);
extern void func_80064C18(int slot, int arg, int value);
extern void sfx_stop_descriptor(int slot);
extern int sfx_descriptor_status(int slot);
extern int func_800672B0(void);
extern void func_80067CD0(byte *base, int index);
extern void func_802F0D08(void);
extern int func_802F1664(int *rec, short flag);
extern void pickup_action(void);
extern int field_802F2150[];
extern short field_802F2168[];

typedef struct {
    byte pad[0x2C];
    int x, y;
    byte pad34[0x10];
    int field44;
} BridgeRecord;
extern BridgeRecord *field_801AE460;

/* Same record passed by Bridge setup to the class 0x16 process. */
extern struct {
    byte pad[0x18];
    short field18, field1A;
    byte pad1C[0x20];
    int field3C;
    byte pad40[0xC];
    int x, y;
    byte pad54[6];
    byte field5A, field5B, field5C, pad5D, field5E, field5F, field60;
    byte pad61[9];
    short field6A, field6C;
} field_802F1E28;

#define OFFSET(v) ((int)((u32)((int)((u32)(v) << 7) >> 8) << 8))

/* Both projections use pose record 2 and the facing of 802C19C8.
 * The display correction below independently tests the process actor. */
#define PROJECT_X(result) {                                               \
    int offset = OFFSET(field_801AE460[2].x);                             \
    int flip = field_802C19C8->render;                                    \
    int ax = field_802C19C8->x;                                           \
    if (!(flip & 0x10))                                                   \
        (result) = (u32)ax - offset;                                      \
    else                                                                  \
        (result) = (u32)offset + ax;                                      \
}

static __inline__ void set_display_x(int *out)
{
    /* Non-overlapping live ranges. GCC 2.7.2 reuses v0 after the shift. */
    {
        register int x __asm__("$2");
        PROJECT_X(x);
        *out = x >> 8;
    }
    {
        register Controller *self __asm__("$2") = g_current_controller;
        if (self->actor->render & 0x10)
            *out -= 52;
    }
}

void func_802F0E84(void)
{
    int *px;
    int x, y, distance, biased;
    register int delta __asm__("$2");
    int contacts = 0, tick = 0, frame;
    u16 damage = 3;
    u32 *stream, word;

    g_current_controller->action = 0;
    func_80067CD0((byte *)bridge_802F2214, 2);
    stream = (u32 *)g_current_controller->stream;
    field_801AE460->field44 = 0;
    do {
        tick++;
        px = &field_802F1E28.x;
        set_display_x(px);
        field_802F1E28.y = (int)((u32)OFFSET(field_801AE460[2].y) + field_802C19C8->y) >> 8;
        frame = func_800672B0();
        if (frame == 12) {
            if (sfx_descriptor_status(0x21C) != 3)
                func_80064C18(0x21C, 0, 0x40);
            field_802F1E28.field18 = 200;
            if (g_current_controller->actor->render & 0x10)
                field_802F1E28.field18 = -200;
            field_802F1E28.field1A = 120;
            field_802F1E28.field5A = 200;
            field_802F1E28.field5B = 200;
            field_802F1E28.field5C = 128;
            field_802F1E28.field5E = 64;
            field_802F1E28.field5F = 0;
            field_802F1E28.field60 = 0;
            field_802F1E28.field6A = 48;
            field_802F1E28.field6C = 128;
            field_802F1E28.field3C = 4;
        }
        if (((frame >= 14) & (tick >= 21)) && func_802F1664(field_802F2150, 0) == 0x8000 &&
            g_player_controller->field654 && !(contacts++ & 1)) {
            PROJECT_X(x);
            x += field_802C19C8->render & 0x10 ? -0x8A00U : 0x8A00U;
            delta = (u32)x - player_actor->x;
            if (delta < 0)
                delta = (u32)player_actor->x - x;
            distance = delta >> 8;
            distance = (u32)distance << 6;
            /* Bias negative dividends for truncation toward zero. */
            biased = distance;
            if (distance < 0)
                biased = distance + 511;
            distance = biased >> 9;
            distance = 108 - distance;
            y = field_802C19C8->y;
            delta = (u32)player_actor->fieldD8 << 9;
            y += (u32)delta;
            delta = (u32)distance << 9;
            D_802F2204 = (u32)y - delta;
            if ((g_player_controller->action & 0xFFFE) == 0x700)
                damage = 3;
            else
                damage = 5;
            if ((u16)func_8002E1FC(g_player_controller, &damage) == 0x8000)
                install_action(g_player_controller, g_player_controller->field6B2 ? func_80053410 : pickup_action);
            controller_clone_alloc(0x15, func_802F0D08);
        }
        controller_wait(2);
        word = stream[1];
    } while (frame < (int)(((word >> 24) | (((int)word >> 8) & 0xff00) |
                            ((word << 8) & 0xff0000) | ((word << 24) & 0xff000000)) -
                           1));
    sfx_stop_descriptor(0x21C);
    field_802F1E28.field3C = 0;
    bridge_802F2228->args[0] = field_802F2168[difficulty];
}
