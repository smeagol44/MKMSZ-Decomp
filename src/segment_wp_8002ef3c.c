#include "actors.h"
extern Actor *func_8002FCDC(u16 kind, u16 variant, int unused, byte *base, int arg4);
extern void func_8002FE20(Actor *actor);
extern void func_80030484(short index);
extern u16 D_802ECE2A;
extern u16 field_800EED78, field_802909C0, field_802C1BF8;
extern byte *field_80291C10;
extern int field_802C0FF0, field_8009F748[];
void func_8002EF3C(void)
{
    Actor *actor;
    if (D_802ECE2A != field_800EED78 && (field_802909C0 != 6 || (field_802C1BF8 ^ 1) == 0))
        D_802ECE2A = field_800EED78;
    actor = func_8002FCDC(field_800EED78, 1, 0, field_80291C10, 0);
    actor->texture_copy = 0x20;
    actor->tag = 1;
    actor->layer = field_802C0FF0;
    player_actor = actor;
    actor->fieldD8 = field_8009F748[4];
    func_8002FE20(player_actor);
    g_current_controller->actor = player_actor;
    func_80030484(0);
}
