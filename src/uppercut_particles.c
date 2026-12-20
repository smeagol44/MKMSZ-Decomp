#include "action_calls.h"

extern int D_8009FBEC;
extern byte field_800B1808[];
extern short field_800C11B2;
extern int field_802C0FF0;
extern void func_80039564(void), func_800566AC(void), func_80056420(void);
extern void func_80064C18(int, int, int);
extern signed char func_80065200(int);
extern void wess_stop_tag(int);
extern int palette_acquire(byte *, short, short);
extern void palette_upload(byte *, int, short, short);
extern byte *pickup_resources;
extern int stage_id;
/* Resident calls go to Temple and Fortress respectively on the stock routes. */
extern void overlay_target_802ECEEC(void), overlay_target_802EFD98(void);

extern struct {
    byte pad[0x1E];
    short field1E;
    byte pad20[0x10];
    int field30;
    byte pad34[0x10];
    int field44;
    byte pad48[4];
    int x, y, z;
} field_800A1458;

void func_80056780(void)
{
    Actor *actor = g_current_controller->actor;
    int x;

    palette_upload(field_800B1808, 0x100, 0x8B, 0);
    field_800C11B2 = 1;
    wess_stop_tag(3);
    if (stage_id == 0) {
        actor->palette = palette_acquire(pickup_resources + 0x753C, 0x100, 0) - 0x80;
        g_current_controller->stream = pickup_resources + ((int *)pickup_resources)[7];
        actor->base = pickup_resources;
    } else {
        animation_select_stream(1, 7);
    }
    animation_advance((byte *)actor);
    controller_clone_alloc(0x15, func_800566AC);
    D_8009FBEC = 0;
    if (stage_id == 0) {
        x = actor->x >> 8;
        field_800A1458.x = actor->render & 0x10 ? x - 69 : x + 50;
        field_800A1458.y = (actor->y >> 8) - 131;
    } else {
        x = actor->x >> 8;
        field_800A1458.x = actor->render & 0x10 ? x - 75 : x + 58;
        field_800A1458.y = (actor->y >> 8) - 122;
    }
    field_800A1458.z = 0;
    field_800A1458.field1E = actor->y >> 8;
    field_800A1458.field44 = 10;
    field_800A1458.field30 = 0x7FF0FFFF;
    g_current_controller->arg0 = (int)&field_800A1458;
    controller_clone_alloc(0x15, func_80039564);
    controller_wait(2);
    func_80064C18(0x46, 3, func_80065200(actor->x));
    controller_wait(300);
    field_800A1458.field44 = 0;
    wess_stop_tag(3);
    if (stage_id == 0) {
        func_80064C18(0x40, 0, 0x3F);
        overlay_target_802ECEEC();
    } else {
        overlay_target_802EFD98();
    }
    actor->layer = field_802C0FF0 - 1;
    animation_play_phase(6);
    func_80064C18(0x10, 0, func_80064FA4());
    if (stage_id == 0)
        field_800C11B2 = 0;
    g_current_controller->arg0 = actor->x + (actor->render & 0x10 ? -0xD6C0u : 0xD6C0u);
    g_current_controller->records = (struct Pickup *)actor->y;
    g_current_controller->args[0] = actor->layer + 2;
    controller_clone_alloc(0x15, func_80056420);
    controller_wait(300);
    field_800A1458.field30 = 0;
    controller_wait(20);
    if (stage_id != 0)
        field_800C11B2 = 0;
    for (;;)
        controller_wait(10000);
}
