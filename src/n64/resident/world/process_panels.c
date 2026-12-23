#include "draw_brightness.h"
#include "input_history.h"
#include "glyph_text.h"
#include "action_calls.h"

extern short field_800C255A, field_8009AFF4, field_8009AFF6, field_802ECE18;
extern int field_8009AF38, field_8009A9D0;
extern void presentation_setup(int, int, int);
extern void reset_image_slots(void), reset_frontend_state(void);
extern void func_80078C40(void), func_80079510(void), func_80035578(void);

void draw_load_wait_text(void)
{
    field_800C255A = 1;
    do {
        presentation_setup(220, 20, 1);
        glyph_draw_fixed_text((byte *)field_8009AF38);
        controller_wait(2);
    } while (field_800C255A);
    controller_exit_current();
}

void return_to_title_menu(void)
{
    field_8009A9D0 = 1;
    draw_set_brightness(128);
    presentation_setup(115, 110, 1);
    glyph_draw_fixed_text((byte *)field_8009AF38);
    controller_wait(2);
    presentation_setup(115, 110, 1);
    glyph_draw_fixed_text((byte *)field_8009AF38);
    controller_wait(2);
    reset_image_slots();
    reset_frontend_state();
    controller_clone_alloc(0x15, func_80078C40);
    field_8009A9D0 = 1;
    controller_exit_current();
}

void func_8001459C(void)
{
    controller_clone_alloc(0x15, func_80079510);
    field_8009A9D0 = 1;
    controller_exit_current();
}

/* 80015614 supplies four argument words. Only a0 is read. */
void func_800158DC(int value, int side, int mode, int id)
{
    if ((u16)field_802ECE18 != 0x13) {
        if ((u16)value != 1) controller_exit_current();
        if ((u16)field_802ECE18 == 9 ||
            (((u16)field_802ECE18 != 2) & ((u16)field_802ECE18 != 0x19))) goto stop;
        return;
    }
stop:
    controller_exit_current();
}

void func_80016768(void)
{
    controller_wait(20);
    controller_wait(120);
    if (field_8009AFF6) {
        field_8009AFF4 = 1;
        do {
            controller_wait(2);
        } while (field_8009AFF6);
    }
    controller_clone_alloc(0, func_80035578);
    controller_exit_current();
}
