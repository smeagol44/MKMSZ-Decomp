#include "draw_brightness.h"
#include "action_calls.h"

extern int frame_loop_enabled;
extern void controller_remove_masked(u16, u16), palette_cache_reset(void);
extern void actor_reset_world_state(void), reset_image_slots(void), reset_frontend_state(void);
extern void menu_cursor_process(void);
extern int stage_save_menu_ask(Controller *), save_prepare_slot(Controller *), save_erase_menu(Controller *);
extern int save_write_slot(Controller *);
extern void save_show_password(Controller *);
extern void wess_stop_all(void), stage_transition_stub_b(void), stage_transition_stub_a(void);

void stage_save_menu_run(void)
{
    Controller *menu;
    int state = 3;
    frame_loop_enabled = 1;
    controller_remove_masked(0x12, 0xFFFF);
    actor_reset_world_state();
    controller_wait(4);
    draw_set_brightness(0x80);
    reset_image_slots();
    reset_frontend_state();
    frame_loop_enabled = 1;
    controller_clone_alloc(0x101, stage_fade_in);
    menu = controller_clone_alloc(0x100, menu_cursor_process);
    for (;;) {
        switch (state) {
        case 3: state = stage_save_menu_ask(menu) ? 0 : 4; break;
        case 0: state = save_prepare_slot(menu); break;
        case 1: state = save_erase_menu(menu); break;
        case 2: state = save_write_slot(menu); break;
        case 5:
            controller_remove(menu);
            controller_remove_masked(0, 0);
            palette_cache_reset();
            wess_stop_all();
            stage_transition_stub_b();
            stage_transition_stub_a();
            return;
        case 4:
            save_show_password(menu);
            state = 5;
            break;
        }
    }
}
