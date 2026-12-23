#include "glyph_text.h"
#include "action_calls.h"
#include "matrix_ops.h"
extern Actor *actor_alloc(void);
extern u32 arena_bump_alloc(u32 size);
extern void arena_cursor_reset(void);
extern int field_8009A5F4[3];
extern short field_8009A604[3];
extern int field_8009A618;
extern int field_8009A61C;
extern byte field_8009A8AC[];
extern int field_8009A900;
extern int field_8009A90C;
extern int stage_view_mode;
extern int field_8009A91C;
extern int frame_hold_count;
extern int frame_loop_enabled;
extern short stage_reload_pending;
extern byte *decode_cursor;
extern unsigned char *decode_buffer;
extern byte *player_package;
extern Actor *scene_actors;
extern short gameplay_started;
extern int field_802E6E44;
extern int field_802E82AC;
extern void load_image_package(byte *);
extern void actor_reset_world_state(void);
extern void draw_begin_frame(void);
extern void reset_image_slots(void);
extern void sfx_stop_all(void);
extern int file_unpacked_size(int i);
extern void func_800707CC(int x, int y, int size);
extern void func_800707EC(void *info);
extern void transform_install_translation(void *);
extern void transform_install_rotation(void *arg);
extern void palette_upload(byte *source, int countWord, short id, short mode);
extern int raw_file_load(int id, void *dst);
extern int stage_id;
extern u32 texture_mode;
extern int view_divisor;
extern byte field_800B15D8[];
extern Transform view_matrix;

extern int D_800C1F64;
extern volatile u16 player_buttons;
extern void glyph_draw_at_cursor(int index, int layer);
extern void presentation_setup(int x, int y, int arg);
extern byte *field_8009AEC8[], *field_8009AF30, field_800AA158[];
extern byte field_802E7DC9;

void debug_select_character(void)
{
    int selection, frame, i, x, y;
    u32 tick, changed;
    byte *label, **next;
    u32 previous;
    register u32 incoming __asm__("$23");

    tick = frame = selection = 0;
    /* First comparison consumes the incoming s7. The memory clobber
     * preserves the order of the prologue saves. */
    __asm__("" : "=r"(incoming) : : "memory");
    previous = incoming;
    for (;;) {
        /* The samples may differ. Only the second carries to the next pass. */
        changed = player_buttons ^ previous;
        previous = player_buttons & 0xFFFF;
        if ((previous & 0x4000) && (changed & 0x4000)) selection++;
        if ((previous & 0x1000) && (changed & 0x1000)) selection--;
        if ((previous & 8) && (changed & 8)) {
            if (--difficulty < 0) difficulty = 9;
            label = field_8009AF30;
            label[5] = field_802E7DC9 + '0';
        }
        if ((previous & 4) && (changed & 4)) {
            if (++difficulty > 9) difficulty = 0;
            label = field_8009AF30;
            label[5] = field_802E7DC9 + '0';
        }
        if (selection < 0) selection = 24;
        if (selection > 24) selection = 0;
        D_800C1F64 = selection;
        presentation_setup(80, 20, 1);
        glyph_draw_fixed_text(field_800AA158);
        next = field_8009AEC8;
        y = 40;
        x = 24;
        i = 0;
        while (*next) {
            label = *next++;
            presentation_setup(x, y, 1);
            glyph_draw_fixed_text(label);
            if (i == selection) {
                presentation_setup(x - 22, y - 3, 1);
                glyph_draw_at_cursor(frame + 0x352, 0x1C2);
            }
            i++;
            y += 12;
            if (i == 15) {
                y = 40;
                x = 168;
            }
        }
        if (++tick & 1) {
            if (++frame >= 9) frame = 0;
        }
        controller_wait(2);
    }
}

void debug_start_character_menu(void)
{
    byte unused[8], info[0x28];
    byte *table;
    register u32 offset __asm__("$4");

    stage_reload_pending = 0;
    field_8009A90C = 1;
    view_divisor = 0x100;
    field_8009A900 = 0x10000;
    stage_id = -1;
    stage_view_mode = 2;
    frame_loop_enabled = 0;
    frame_hold_count = 0x1E;
    draw_begin_frame();
    draw_begin_frame();
    field_802E6E44 = 0;
    texture_mode = 0;
    arena_cursor_reset();
    reset_image_slots();
    table = (byte *)arena_bump_alloc(file_unpacked_size(0x5F));
    raw_file_load(0x5F, table);
    load_image_package(table);
    arena_cursor_reset();
    player_package = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
    raw_file_load(0x87, player_package);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
    /* Preserve the stock 32-bit address sum, including wraparound. */
    offset = (u32)field_800B15D8;
    palette_upload((byte *)((u32)player_package + offset), 0x100, 0x1C2, 0);
    draw_begin_frame();
    draw_begin_frame();
    func_800707CC(field_8009A618, field_8009A61C, 0x40);
    actor_reset_world_state();
    decode_cursor = decode_buffer;
    func_800707EC(info);
    transform_set_translation(&view_matrix, field_8009A5F4);
    transform_rotation_yxz(field_8009A604, &view_matrix);
    transform_install_rotation(&view_matrix);
    transform_install_translation(&view_matrix);
    gameplay_started = 1;
    active_actors = scene_actors = actor_alloc();
    field_802E82AC = 0;
    g_player_controller = 0;
    player_actor = 0;
    controller_clone_alloc(0x15, debug_select_character);
    sfx_stop_all();
    field_8009A91C = 0;
    frame_loop_enabled = 1;
    controller_exit_current();
}
