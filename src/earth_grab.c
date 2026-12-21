#include "action_calls.h"

typedef struct {
    byte pad[0x2C];
    int x, y;
    byte pad34[0x10];
    int frame;
} Pose;

extern Pose *field_8010BCA0;
extern Controller *field_800C11CC;
extern Actor *field_802C1900;
extern byte *field_802E829C;
extern byte field_8009F988[];
extern int field_802C0CE8;
extern void func_80064C18(int slot, int arg, int value);
extern signed char func_80065200(int x);
extern int func_80066EB0(int *region);
extern int func_800672B0(void);
extern int func_80067754(void);
extern void func_80067CD0(byte *base, int index);
extern void func_80069408(void);
extern void earth_player_throw_reaction(void);
extern int field_800A4C50[];
extern short field_802C1ACA;

#define SWAP32(x) (((x) >> 24) | (((int)(x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | ((x) << 24))
#define MIRRORED() (field_802C1900->render & 0x10)
#define SCALED(word) ((u32)((int)((u32)(word) * 0xE0) >> 8) << 8)

void func_80069A20(void)
{
    int caught = 0, frame;
    /* Keep the original nonzero test in both loop delay slots. */
    register int reverse __asm__("$17") = 0;
    u32 *stream, word;

    field_802C1ACA = field_802C0CE8;
    func_80067CD0(field_802E829C, 9);
    stream = (u32 *)g_current_controller->stream;
    field_8010BCA0->frame = 0;
    do {
        if (!reverse)
            frame = func_800672B0();
        else
            frame = func_80067754();
        if ((!caught) & (frame == 19))
            reverse = 1;
        if (((!caught) & (frame >= 15)) && frame < 19 &&
            func_80066EB0(field_800A4C50) == 0x8000) {
            reverse = 0;
            actor_set_input_map(player_actor, (int)field_8009F988);
            field_800BF308 = 1;
            caught = 1;
            func_80064C18(0xAC, 6, func_80065200(field_802C1900->x));
            if (MIRRORED())
                player_actor->field54 = -10;
            else
                player_actor->field54 = 5;
            if (player_actor->render & 0x10) {
                player_actor->render ^= 0x30;
                if (!MIRRORED())
                    player_actor->field54 = -210;
                else
                    player_actor->field54 = -225;
            }
            player_actor->field4C = 0x400;
            install_action(g_player_controller, func_80069408);
            g_player_controller->field6B2 = 1;
            player_actor->fieldEC = 10;
        }
        if ((caught != 0) & (frame < 45)) {
            u32 offset, x;
            /* Pose 14 supplies the same scaled anchor as the collision test.
             * The throw stores both copies of each position. */
            player_actor->x = player_actor->field38 =
                (offset = SCALED(field_8010BCA0[14].x), x = field_802C1900->x,
                 !MIRRORED() ? x - offset : offset + x);
            player_actor->y = player_actor->field3C = SCALED(field_8010BCA0[14].y) + field_802C1900->y;
            if (frame < 38)
                player_actor->field4C += MIRRORED() ? 0x3A : -0x3A;
            if (frame >= 42)
                player_actor->field4C += MIRRORED() ? -0x2AA : 0x2AA;
            if (frame == 44) {
                g_player_controller->args[6] = 1;
                g_player_controller->saved_entry = earth_player_throw_reaction;
                actor_install_reaction((int)earth_player_throw_reaction, g_player_controller);
            }
        }
        controller_wait(2);
    } while ((!reverse && frame < (int)(word = stream[1], SWAP32(word) - 1)) ||
             ((reverse != 0) & (frame >= 2)));
    if (caught)
        field_800C11CC->args[0] = 15;
}
