#include "draw_brightness.h"
#include "glyph_text.h"
#include "resource_calls.h"
#include "matrix_ops.h"
#include "action_calls.h"
extern Actor *actor_alloc(void);
extern int field_8009A5F4[3];
extern short field_8009A604[3];
extern byte field_8009A8AC[];
extern int field_8009A900;
extern int field_8009A90C;
extern int stage_view_mode;
extern int field_8009A91C;
extern int frame_hold_count;
extern int frame_loop_enabled;
extern int loading_text;
extern short loading_text_active;
extern byte *decode_cursor;
extern unsigned char *decode_buffer;
extern Actor *scene_actors;
extern int field_802E6E44;
extern int field_802E82AC;
extern void actor_reset_world_state(void);
extern void stage_color_stub(int a, int b, int c);
extern void draw_begin_frame(void);
extern void sfx_stop_all(void);
extern void func_800707CC(int, int, int);
extern int field_8009A618, field_8009A61C;
extern void func_800707EC(void *);
extern void transform_install_translation(void *);
extern void transform_install_rotation(void *arg);
extern void presentation_setup(int x, int y, int arg);
extern u32 texture_mode;
extern int view_divisor;
extern Transform view_matrix;
extern int field_8009AF3C;
extern int field_8009AF40;
extern int field_8009AF44;
extern int field_8009AF48;
extern int field_8009AF4C;
extern int field_8009AF50;
extern int field_8009AF54;
extern int field_8009AF58;
extern int field_8009AF5C;
extern int field_8009AF60;
extern int field_8009AF64;
extern int field_8009AF68;
extern int field_8009AF6C;
extern int field_8009AF70;
extern int field_8009AF74;
extern int field_8009AF78;
extern int field_8009AF7C;
extern int field_8009AF80;
extern int field_8009AF84;
extern int field_8009AF88;
extern int field_8009AF8C;

/* Stock calls position the cursor before fetching each presentation word.
 * Keep the last draw in each case. The compiler shares only part of it. */
#define DRAW(x, y, word) \
    presentation_setup((x), (y), 1); \
    glyph_draw_fixed_text((byte *)(word))

void stage_loading_panel_process(void)
{
    int unused[2]; /* Stack gap before the 0x28-byte view block. */
    byte info[0x28];
    int stage;

    field_8009A90C = 1;
    view_divisor = 0x100;
    field_8009A900 = 0x10000;
    frame_loop_enabled = 0;
    stage_view_mode = 2;
    draw_begin_frame();
    draw_begin_frame();
    frame_hold_count = 0;
    field_802E6E44 = 0;
    texture_mode = 0;
    draw_set_brightness(0x80);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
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
    active_actors = scene_actors = actor_alloc();
    field_802E82AC = 0;
    g_player_controller = 0;
    player_actor = 0;
    sfx_stop_all();
    field_8009A91C = 0;
    frame_loop_enabled = 1;
    loading_text_active = 1;
    stage_color_stub(0, 0xFF, 0xFF);
    if (loading_text_active != 0) {
        do {
            stage = g_current_controller->arg0;
            switch (stage) {
            case 0:
                DRAW(0x3F, 0x32, field_8009AF3C);
                DRAW(0x3D, 0x64, field_8009AF40);
                DRAW(0x41, 0x82, field_8009AF44);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            case 1:
                DRAW(0x3F, 0x32, field_8009AF3C);
                DRAW(0x35, 0x64, field_8009AF48);
                DRAW(0x34, 0x82, field_8009AF4C);
                DRAW(0x21, 0xA0, field_8009AF50);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            case 2:
                DRAW(0x3F, 0x32, field_8009AF3C);
                DRAW(0x35, 0x64, field_8009AF48);
                DRAW(0x34, 0x82, field_8009AF4C);
                DRAW(0x1C, 0xA0, field_8009AF54);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            case 5:
                DRAW(0x3F, 0x32, field_8009AF3C);
                DRAW(0x35, 0x64, field_8009AF48);
                DRAW(0x34, 0x82, field_8009AF4C);
                DRAW(0x29, 0xA0, field_8009AF5C);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            case 8:
                DRAW(0x3F, 0x32, field_8009AF3C);
                DRAW(0x2B, 0x64, field_8009AF84);
                DRAW(0x1E, 0x82, field_8009AF88);
                DRAW(0x34, 0xA0, field_8009AF8C);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            case 3:
                DRAW(0x3F, 0x32, field_8009AF3C);
                DRAW(0x35, 0x64, field_8009AF48);
                DRAW(0x34, 0x82, field_8009AF4C);
                DRAW(0x1E, 0xA0, field_8009AF58);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            case 9:
                DRAW(0x3F, 0x32, field_8009AF3C);
                DRAW(0x5B, 0x64, field_8009AF60);
                DRAW(0x3F, 0x82, field_8009AF64);
                DRAW(0x1B, 0xA0, field_8009AF68);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            case 10:
                DRAW(0x3E, 0x6E, field_8009AF6C);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            case 11:
                DRAW(0x71, 0x50, field_8009AF70);
                DRAW(0x6A, 0x6E, field_8009AF74);
                DRAW(0x4B, 0x8C, field_8009AF78);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            case 4:
                DRAW(0x3F, 0x32, field_8009AF3C);
                DRAW(0x41, 0x64, field_8009AF7C);
                DRAW(0x45, 0x82, field_8009AF80);
                DRAW(0xDC, 0xD2, loading_text);
                break;
            default:
                DRAW(0x73, 0x6E, loading_text);
                break;
            }
            controller_wait(2);
        } while (loading_text_active != 0);
    }
    controller_exit_current();
}
