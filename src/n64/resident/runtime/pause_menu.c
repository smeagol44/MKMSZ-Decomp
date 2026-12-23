#include "pad_accessory.h"
#include "action_calls.h"
extern void controller_remove_masked(u16, u16);
extern byte field_800B1E20[];
extern volatile u16 field_800BF2EE[];
extern u16 field_802ECE18;
extern short field_800C11AA, scheduler_mode;
extern void pad_cancel_pulses(void), actor_reset_world_state(void), return_to_title_menu(void);
extern void sfx_play_panned(int slot, int arg, int value);
extern void draw_ui_text(byte *text, int x, int y, int spacing, byte *sheet);
extern void menu_draw_highlight(int x, int y, int w, int h);
extern void wess_queue_global_pause(int, int);
extern int text_width(signed char *text, int spacing);
extern byte field_800AA360[], field_800AA368[], field_800AA380[], field_800AA38C[];
extern byte field_800AA394[], field_800AA39C[], field_800AA3A0[];

#define PRESS(mask) ((*buttons & (mask)) && !(previous & (mask)))
#define CENTER(text, y) draw_ui_text(text, 160 - text_width((signed char *)text, 2) / 2, y, 2, field_800B1E20)
#define MOVE_CHOICE() do { \
    if (PRESS(0x1000)) { \
        sfx_play_panned(0x1FC, 0, 63); \
        if (choice > 0) choice--; \
    } \
    if (PRESS(0x4000)) { \
        sfx_play_panned(0x1FC, 0, 63); \
        if (choice < 1) choice++; \
    } \
} while (0)

void pause_menu_process(void)
{
    int choice, page, saved;
    int previous;
    volatile u16 *buttons;
    previous = -1;
    page = 0;
    choice = 0;
    saved = field_802ECE18;
    field_802ECE18 = 0x1B;
    scheduler_mode = 3;
    controller_wait(2);
    pad_cancel_pulses();
    wess_queue_global_pause(1, 3);

    buttons = field_800BF2EE;
    for (;;) {
        if (PRESS(0x800)) {
            pad_probe_accessory();
            scheduler_mode = 1;
            field_802ECE18 = saved;
            controller_exit_current();
        }
        if (PRESS(0x100)) page = 1;
        if (page == 0) {
            CENTER(field_800AA360, 100);
            if (field_800C11AA == 1) CENTER(field_800AA368, 130);
        } else if (page == 1) {
            CENTER(field_800AA380, 100);
            CENTER(field_800AA38C, 115);
            MOVE_CHOICE();
            if (PRESS(2)) {
                sfx_play_panned(0x1FD, 0, 63);
                page = choice == 0 ? 0 : 2;
            }
            if (choice == 0) menu_draw_highlight(125, 99, 70, 10);
            else menu_draw_highlight(140, 114, 40, 10);
        } else {
            CENTER(field_800AA394, 100);
            CENTER(field_800AA39C, 120);
            CENTER(field_800AA3A0, 135);
            MOVE_CHOICE();
            if (PRESS(2)) {
                sfx_play_panned(0x1FD, 0, 63);
                if (choice == 0) {
                    field_802ECE18 = 6;
                    /* Only the current active chain participates in this sweep. */
                    controller_remove_masked(0, 0);
                    actor_reset_world_state();
                    controller_clone_alloc(0x15, return_to_title_menu);
                    scheduler_mode = 0;
                    controller_exit_current();
                } else {
                    page = 1;
                }
            }
            if (choice == 0) menu_draw_highlight(145, 119, 30, 10);
            else menu_draw_highlight(145, 134, 30, 10);
        }
        previous = *buttons & 0xFFFF;
        controller_wait(1);
    }
}
