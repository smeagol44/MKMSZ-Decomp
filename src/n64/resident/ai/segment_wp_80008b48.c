#include "actors.h"
extern u32 controller_other_player_action(Controller *c);
extern short field_8009AFF6;
extern byte field_800BF2E4;
extern u16 field_802E82B0;
extern Process *field_800A4364[];

void enemy_poll_reactions(void)
{
    Controller *c = g_current_controller;
    int flag;
    u16 id;
    Process *tbl;
    Process *p;

    flag = field_8009AFF6;
    *(u32 *)&c->saved_entry |= 0x40000000;
    if (flag == 0 && field_800BF2E4 == 0 && c->health != 0 &&
        !(g_player_controller->trait_flags & 0x1000) && field_802E82B0 == 0) {
        do { id = controller_other_player_action(c); } while (0);
        if (id != 0) {
            c = g_current_controller;
            if (c->last_reacted_action != id &&
                (!(c->trait_flags & 0x400) ||
                 *(short *)((byte *)c + 0x6D2) == *(short *)((byte *)g_player_controller + 0x6D2))) {
                c->last_reacted_action = id;
                tbl = (Process *)field_800A4364[c->actor->kind][id >> 8];
                if (tbl) {
                    *(u32 *)&c->saved_entry = 0xDEAD;
                    p = (Process *)((id & 0xFF) * 4 + (int)tbl);
                    if (*p) {
                        *(u32 *)&c->saved_entry = 0xDEADBEEF;
                        c->field698 = c->args[6];
                        c->field694 = c->args[7];
                        c->saved_entry = *p;
                        (*p)();
                        *(u32 *)&g_current_controller->saved_entry = 0xABCDEF;
                    }
                }
            }
        }
    }
}
