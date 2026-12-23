#include "draw_brightness.h"
#include "action_calls.h"

typedef struct {
    int x, y, align, glyphs;
    byte *palette, *text;
} Line;
typedef struct {
    int duration, count;
    Line *lines;
} Page;
typedef struct {
    int music, count;
    Page *pages;
} Sequence;
extern int frame_hold_count;
extern int field_8009F6C0;
extern Sequence field_8009F670;
extern volatile u16 player_buttons;
extern byte music_track_params[];
extern void draw_begin_frame(void);
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern void wess_stop_all(void);
extern void wess_play_tagged_event_with_params(int, int, int);
extern void controller_isolate(void);
extern void controller_rejoin(void);
/* Reload the table on each stack argument as in the scrolling panels. */
#define LINE sequence->pages[page].lines[i]
#define DRAW_PAGE() \
    for (i = 0; i < sequence->pages[page].count; i++) \
        glyph_draw_aligned_text(LINE.text, LINE.x, LINE.y, 0, LINE.palette, LINE.glyphs, LINE.align)

void credits_run(void)
{
    int saved = frame_hold_count;
    int page, ticks, i;
    Sequence *sequence = &field_8009F670;

    frame_hold_count = 0;
    field_8009F6C0 = 1;
    controller_isolate();
    draw_begin_frame();
    draw_begin_frame();
    draw_set_brightness(0);
    wess_play_tagged_event_with_params(sequence->music, 1, (int)music_track_params);
    for (page = 0; page < sequence->count; page++) {
        volatile u16 *input = &player_buttons;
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
    frame_hold_count = saved;
    controller_rejoin();
}
