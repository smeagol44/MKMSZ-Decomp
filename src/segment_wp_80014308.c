#include "stage_storage.h"
#include "actors.h"
extern void func_8007F548(void), func_8001B928(void), func_8001C98C(void), func_80064930(void);
extern void arena_hard_reset(void), arena_cursor_reset(void);
extern u32 arena_bump_alloc(u32), arena_next_payload_peek(void), func_80065CE0(int);
extern int raw_file_load(int, void *);
extern void func_80002DC8(byte *);
extern void func_800707CC(int, int, int), func_8000D080(void), func_800707EC(void *);
extern void func_80070BA8(void *, void *), func_80070D88(void *, void *);
extern void func_800710F0(void *), func_80071088(void *);
extern short g_stage_selector, field_802C1A04, field_802ECE18;
extern int field_8009A91C, field_802E72C8, view_divisor, field_8009A90C, field_8009A9D0, field_8009A9C8;
extern int texture_mode, stage_id, field_8009A618, field_8009A61C;
extern u32 field_802E822C;
extern int D_8009A900;
extern int D_8009A914;
extern int D_802E6E44;
extern int D_8009FBEC;
extern void *D_800EEB8C;
extern int D_802E82AC;
extern byte view_matrix[];
extern byte D_8009A5F4[];
extern byte D_8009A604[];

void func_80014308(void)
{
    int unused[2];
    byte info[0x28];
    byte *table;
    int saved;

    func_8007F548();
    field_8009A91C = 0;
    field_802E72C8 = 0;
    field_802ECE18 = 1;
    arena_hard_reset();
    arena_cursor_reset();
    field_802E822C = arena_next_payload_peek();
    view_divisor = 0x100;
    D_8009A900 = 0x10000;
    g_stage_selector = 0;
    field_8009A90C = 1;
    field_8009A9D0 = 0;
    D_8009A914 = 2;
    field_8009A9C8 = 2;
    func_8001B928();
    func_8001B928();
    D_802E6E44 = 0;
    texture_mode = 0;
    D_8009FBEC = 1;
    arena_cursor_reset();
    func_8001C98C();
    table = (byte *)arena_bump_alloc(func_80065CE0(0x5E));
    raw_file_load(0x5E, table);
    func_80002DC8(table);
    arena_cursor_reset();
    saved = stage_id;
    stage_id = 5;
    func_80064930();
    stage_id = saved;
    func_8001B928();
    func_8001B928();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    func_8000D080();
    D_800EEB8C = field_80112014;
    func_800707EC(info);
    func_80070BA8(view_matrix, D_8009A5F4);
    func_80070D88(D_8009A604, view_matrix);
    func_800710F0(view_matrix);
    func_80071088(view_matrix);
    field_802C1A04 = 1;
    active_actors = 0;
    D_802E82AC = 0;
    g_player_controller = 0;
    player_actor = 0;
}
