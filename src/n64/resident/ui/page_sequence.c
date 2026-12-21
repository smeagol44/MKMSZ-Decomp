#include "draw_brightness.h"
#include "action_calls.h"

typedef struct {
    int x, y, field8, fieldC;
    byte *style, *text;
} Line;
typedef struct {
    int duration, count;
    Line *lines;
} Page;
typedef struct {
    int sound, count;
    Page *pages;
} Sequence;

extern int field_8009A9C8, field_8009F6C0;
extern Sequence field_8009F670;
extern volatile u16 field_800BF2EE;
extern byte field_802C1870[];
extern void draw_begin_frame(void);
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern void wess_stop_all(void), wess_play_tagged_event_with_params(int, int, int);
extern void controller_isolate(void), controller_rejoin(void);

/* Reload the table on each stack argument as in the scrolling panels. */
#define LINE sequence->pages[page].lines[i]
#define DRAW_PAGE() \
    for (i = 0; i < sequence->pages[page].count; i++) \
        glyph_draw_aligned_text(LINE.text, LINE.x, LINE.y, 0, LINE.style, LINE.fieldC, LINE.field8)

void func_80024234(void)
{
    int saved = field_8009A9C8;
    int page, ticks, i;
    Sequence *sequence = &field_8009F670;

    field_8009A9C8 = 0;
    field_8009F6C0 = 1;
    controller_isolate();
    draw_begin_frame();
    draw_begin_frame();
    draw_set_brightness(0);
    wess_play_tagged_event_with_params(sequence->sound, 1, (int)field_802C1870);
    for (page = 0; page < sequence->count; page++) {
        volatile u16 *input = &field_800BF2EE;
        controller_clone_alloc(0x101, panel_fade_in);
        for (ticks = sequence->pages[page].duration * 30; ticks; ticks--) {
            (void)*input;  /* The sample does not change the wait. */
            DRAW_PAGE();
            controller_wait(2);
        }
        while (controller_find_masked(0x101, 0xFFFF))
            controller_wait(2);
        controller_clone_alloc(0x101, panel_fade_out);
        while (controller_find_masked(0x101, 0xFFFF)) {
            DRAW_PAGE();
            controller_wait(2);
        }
    }
    wess_stop_all();
    controller_wait(3);
    draw_set_brightness(128);
    field_8009F6C0 = 0;
    field_8009A9C8 = saved;
    controller_rejoin();
}
