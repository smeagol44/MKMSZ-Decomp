#include "draw_brightness.h"
#include "action_calls.h"

extern int field_8009A9D0;
extern void controller_remove_masked(u16, u16), palette_cache_reset(void);
extern void func_8000D080(void), reset_image_slots(void), reset_frontend_state(void);
extern void menu_cursor_process(void);
extern int title_menu_choose_start(Controller *), func_80079C88(Controller *), func_80079F3C(Controller *);
extern int func_8007A430(Controller *);
extern void func_8007AA44(Controller *);
extern void wess_stop_all(void), func_80064AF4(void), func_80064AC4(void);

void title_menu_run(void)
{
    Controller *menu;
    int state = 3;
    field_8009A9D0 = 1;
    controller_remove_masked(0x12, 0xFFFF);
    func_8000D080();
    controller_wait(4);
    draw_set_brightness(0x80);
    reset_image_slots();
    reset_frontend_state();
    field_8009A9D0 = 1;
    controller_clone_alloc(0x101, stage_fade_in);
    menu = controller_clone_alloc(0x100, menu_cursor_process);
    for (;;) {
        switch (state) {
        case 3: state = title_menu_choose_start(menu) ? 0 : 4; break;
        case 0: state = func_80079C88(menu); break;
        case 1: state = func_80079F3C(menu); break;
        case 2: state = func_8007A430(menu); break;
        case 5:
            controller_remove(menu);
            controller_remove_masked(0, 0);
            palette_cache_reset();
            wess_stop_all();
            func_80064AF4();
            func_80064AC4();
            return;
        case 4:
            func_8007AA44(menu);
            state = 5;
            break;
        }
    }
}
