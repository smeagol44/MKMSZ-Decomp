#ifndef MKMSZ_DRAW_BRIGHTNESS_H
#define MKMSZ_DRAW_BRIGHTNESS_H

/* The draw queue gates and scales RGB from element zero. Both families
 * of class 0x101 controllers walk all 577 halfwords, stopping at the first
 * terminal value. A uniform multiple of eight keeps the entries in sync. */
enum { BRIGHTNESS_COUNT = 0x241, BRIGHTNESS_STEP = 8, BRIGHTNESS_FULL = 0x80 };
extern unsigned short draw_brightness_table[];
extern void draw_set_brightness(short value);
extern void panel_fade_in(void), panel_fade_out(void);
extern void stage_fade_in(void), stage_fade_out(void);

#endif
