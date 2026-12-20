#include "action_calls.h"
#include "restart.h"
extern short field_800C11BE, field_802C1AB0, field_802E8298;
extern Controller *field_800C11DC;
extern Actor *field_802C1900;
extern int func_800343E8(void), func_800672B0(void);
extern signed char func_80065200(int);
extern void func_80067CD0(int, int), func_8006C27C(int);
extern void func_8006E15C(short), func_8006F528(void), func_8006F588(void);
extern int field_800BF358, field_802C1928, field_802C1AB8;
/* Only these words of the two scene records are touched here. */
typedef struct {
    byte pad[0x44];
    int field44;
    byte pad48[0x30];
    int field78;
} Record44;
extern Record44 *field_802ECD70;

/* Stream words here are little-endian. */
#define SWAP32(x)                                                                             \
    (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | (((x) << 24) & 0xFF000000))

void func_8006CD58(void)
{
    short state = field_800C11BE;
    int step = 0x6AA;
    if (state == -1) {
        field_800C11BE = 0;
        field_802E8298 = 1;
    }
    if (state == -2) field_800C11BE = 0;
    if (field_800C11BE) {
        func_8006E15C(state);
    } else {
        byte *stream;
        int frame;
        u32 word;
        field_800C11BE++;
        if (state != -1) {
            field_802E8298 = 0;
            field_802C1AB0 = 0;
        }
        if (state >= 0) func_8006C27C(7);
        if ((u16)func_800343E8() == 0x4000) func_8006F528();
        field_800C11DC->action = 0x503;
        if (field_800C11DC->arg0 > 0) step = -0x6AA;
        gameplay_sfx_wrapper(0x14, 0, func_80065200(field_802C1900->x));
        gameplay_sfx_wrapper(0x209, 0, func_80065200(field_802C1900->x));
        func_80067CD0(field_802C1AB8, 6);
        field_802ECD70->field44 = 0;
        stream = g_current_controller->stream;
        do {
            frame = func_800672B0();
            if (frame < 11) {
                int x = field_802C1900->x + step;
                if (field_800BF358 - 0xDC00 < x && x < field_802C1928 + 0xDC00)
                    field_802C1900->x = x;
            }
            controller_wait(2);
            word = *(u32 *)(stream + 4);
        } while (frame < (int)SWAP32(word) - 1);
    }
    RESUME_WITH_TARGET(func_8006F588);
}

extern Controller *field_800C11CC;
extern u16 field_800A5F54[];
extern short field_802C184C;
extern int field_802E829C, func_8006A354(void);
extern Record44 *field_8010BCA0;
extern void func_8006A548(void), func_80067D18(void), func_80067DF0(void), func_8006881C(void);

void func_8006A594(void)
{
    func_80067D18();
    if ((u16)func_800343E8() == 0x4000) {
        register int action __asm__("$2") = 0x300;
        g_current_controller->action = action;
        func_80067CD0(field_802E829C, 3);
        field_8010BCA0->field44 = 0;
        if ((short)field_800A5F54[field_802C1900->field78] >> 1 < (short)field_800C11CC->field654)
            field_802C184C = 0;
        if (!func_8006A354()) func_8006A548();
        RESUME_WITH_TARGET(func_8006A594);
    }
    while (field_800C11CC->args[0] || g_player_controller->action == 0x502) {
        func_800672B0();
        field_800C11CC->args[0]--;
        controller_wait(4);
    }
    func_80067DF0();
    func_8006881C();
    RESUME_WITH_TARGET(func_8006A594);
}

extern int field_8009A8D8;
extern int actor_bottom_fixed(Actor *);
#define ABS(x) ((x) < 0 ? -(x) : (x))
#define SCENE_FLOOR() ((((field_8010BCA0->field78 * 0xE0 >> 8 << 8) + field_802C1900->y) >> 8) + 0xC4)

void func_8006A798(void)
{
    int dx;
    u16 action;
    while (field_8009A8D8) {
        dx = field_802C1900->x - player_actor->x;
        if (field_800C11CC->action == 0x700 && g_player_controller->field6B2 && ABS(dx) < 30000) {
            if (actor_bottom_fixed(player_actor) >> 8 >= SCENE_FLOOR()) {
                if (dx > 0)
                    player_actor->x -= 30000 - dx;
                else
                    player_actor->x += 30000 + dx;
                player_actor->field14 = 0;
            }
        } else if (ABS(dx) < 24000) {
            action = g_player_controller->action;
            if ((action != 0x210) & (action != 0x215) && action != 0x503 &&
                actor_bottom_fixed(player_actor) >> 8 >= SCENE_FLOOR()) {
                if (dx > 0)
                    player_actor->x -= 24000 - dx;
                else
                    player_actor->x += 24000 + dx;
                player_actor->field14 = 0;
            }
        }
        controller_wait(2);
    }
    controller_exit_current();
}
