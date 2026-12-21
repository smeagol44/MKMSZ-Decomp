#include "action_calls.h"
extern void func_800615D8(int), func_800241B4(void), func_80024138(void);
extern void draw_ui_texture(byte *, int, int, int, int);
extern byte field_800B2BD4[], field_800B29D0[];
extern void func_8007C44C(void), func_8007C50C(void);
#include "restart.h"
extern short field_800A5FA4, field_800A5FA6, field_800BF2EE;
extern signed char field_800A5FAF;
extern int field_8009A9D0;
extern void reset_frontend_state(void), wess_queue_music_level(signed char), wess_queue_sfx_level(signed char),
    wess_set_pan_mode(signed char);
extern void func_8007BB08(void), wess_stop_all(void), func_800014B8(void), func_8007BC44(void),
    func_80078C40(void);
extern void glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern byte field_800AED98[], field_800AEDB4[], field_800AEDC0[], field_800AEDD8[],
    field_800AEDF0[];
extern byte field_800AEE08[], field_800AEE24[], field_800AEE3C[], field_800AEE54[],
    field_800AEE68[];
extern byte field_800AEE80[], field_800AEE98[], field_800AEEA8[], field_800B2724[];
/* Repeated calls retain the per-line addresses and individual Y positions. */
#define LINE(text, y) glyph_draw_aligned_text(text, 160, y, 1, field_800B2724, 10, 1)
void func_80079510(void)
{
    int frame;
    reset_frontend_state();
    wess_queue_music_level(field_800A5FA6 * 127 / 100);
    frame = 0;
    wess_queue_sfx_level(field_800A5FA4 * 127 / 100);
    wess_set_pan_mode(field_800A5FAF);
    field_8009A9D0 = 1;
    func_8007BB08();
    wess_stop_all();
    do {
        LINE(field_800AED98, 40);
        LINE(field_800AEDB4, 52);
        LINE(field_800AEDC0, 64);
        LINE(field_800AEDD8, 76);
        LINE(field_800AEDF0, 96);
        LINE(field_800AEE08, 108);
        LINE(field_800AEE24, 120);
        LINE(field_800AEE3C, 132);
        LINE(field_800AEE54, 144);
        LINE(field_800AEE68, 164);
        LINE(field_800AEE80, 176);
        LINE(field_800AEE98, 188);
        LINE(field_800AEEA8, 208);
        controller_wait(1);
    } while (++frame < 120);
    func_800014B8();
    /* Reproduce the address materialization on this load. This does not
     * establish volatility for other accesses to the same halfword. */
    if (*(volatile u16 *)&field_800BF2EE & 0x800) func_8007BC44();
    func_8007C44C();
    func_8007C50C();
    func_800615D8(128);
    field_8009A9D0 = 1;
    RESUME_WITH_TARGET(func_80078C40);
}

void func_8007C44C(void)
{
    int i;
    func_800615D8(0);
    controller_clone_alloc(0x101, func_800241B4);
    for (i = 149; i != -1; i--) {
        draw_ui_texture(field_800B2BD4, 0x3b4, 30, 80, 0);
        draw_ui_texture(field_800B2BD4, 0x3b5, 229, 107, 0);
        if (i == 32) controller_clone_alloc(0x101, func_80024138);
        controller_wait(2);
    }
}
void func_8007C50C(void)
{
    int i;
    func_800615D8(0);
    controller_clone_alloc(0x101, func_800241B4);
    for (i = 149; i != -1; i--) {
        draw_ui_texture(field_800B29D0, 0x3b2, 18, 40, 0);
        draw_ui_texture(field_800B29D0, 0x3b3, 218, 40, 0);
        if (i == 32) controller_clone_alloc(0x101, func_80024138);
        controller_wait(2);
    }
}
