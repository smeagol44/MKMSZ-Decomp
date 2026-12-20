#include "actors.h"

extern int inventory_insert(int);
extern Controller *controller_clone_alloc(int, Process);
extern void pickup_presentation_spawn(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern void func_80031070(u16), controller_wait(int), func_80028564(void);
extern void fire_802EED24(void), fire_802EEDD8(void), fire_802EEEB8(void);
extern u32 script_bits;
extern int stage_id;
extern u32 stage_awards;
extern u16 g_stage_selector;

void pickup_script_default(void)
{
    func_80031070(4);
    controller_wait(60);
    func_80031070(4);
    func_80028564();
}

void fire_script_dispatch(int mode, int index)
{
    if (!(((int)script_bits >> index) & 1)) {
        g_current_controller->arg0 = index;
        switch (index) {
        case 0: controller_clone_alloc(0x15, fire_802EED24); break;
        case 1: controller_clone_alloc(0x15, fire_802EEDD8); break;
        case 2: controller_clone_alloc(0x15, fire_802EEEB8); break;
        default: controller_clone_alloc(0x15, pickup_script_default); break;
        }
    }
}

void stage_key_crystal_award(int mode, int index)
{
    if (mode == 0) {
        if ((stage_id != 3 && stage_id != 4 && stage_id != 1 && stage_id != 9)
            || (stage_id == 3 && index == 0)) {
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            if (stage_id == 3) g_stage_selector = 2;
        }
        switch (stage_id) {
        case 3: inventory_insert(index + 17); break;
        case 4:
            inventory_insert(index + 26);
            if (index == 0) {
                g_stage_selector = 7;
                controller_clone_alloc(0x15, pickup_presentation_spawn);
            }
            if (index == 1) {
                g_stage_selector = 8;
                controller_clone_alloc(0x15, pickup_presentation_spawn);
            }
            break;
        case 9: inventory_insert(index + 32); break;
        }
        if (stage_id != 1 && stage_id != 3)
            stage_awards |= 1u << index;
        gameplay_sfx_wrapper(0x3B, 0, 0x40);
    }
}

void pickup_strength(void)
{
    inventory_insert(11);
    g_stage_selector = 11;
    controller_clone_alloc(0x15, pickup_presentation_spawn);
}

extern byte pickup_palette[];
extern int palette_acquire(byte *, short, short);
extern void palette_release(short), glyph_draw_at_cursor(int, int);
extern int field_800ED930, field_802ECD98, field_802C0FEC;

void presentation_setup(int x, int y, int arg)
{
    field_800ED930 = x;
    field_802ECD98 = y;
    field_802C0FEC = arg;
}

void pickup_presentation_spawn(void)
{
    int id, i;
    gameplay_sfx_wrapper(0x3B, 0, 0x3F);
    id = palette_acquire(pickup_palette, 16, 0);
    if (id < 0) func_80028564();
    for (i = 0; i < 60; i++) {
        presentation_setup(160, 16, 2);
        glyph_draw_at_cursor(0x398, id);
        controller_wait(2);
    }
    palette_release(id);
    func_80028564();
}
