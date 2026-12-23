#ifndef MKMSZ_PANEL_BOOK_H
#define MKMSZ_PANEL_BOOK_H

#include "action_calls.h"
#include "upload_queue.h"

/* N64 book table, page scripts and per-page file/palette cache.
 * The signed halfword at Entry+4 is compared across earlier pages. */
typedef struct { int field0, field4, field8, fieldC; byte *field10, *field14; } Line;
typedef struct { int image, palette, file, x, y, count, time; Line *lines; } Page;
typedef struct { int field0, count; Page *pages; } Book;
typedef struct { u32 base; short file, pad; int palette; } Entry;

extern volatile u16 field_800BF2EE;
extern int texture_acquire(short, short);
extern int palette_acquire(byte *, short, short);
extern void texture_release(int), palette_release(short);
extern int embedded_image_decode_dispatch(byte *);
extern void queue_image_upload(int, byte *, int, int, int);
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
/* o32 argument words. 80020384 consumes the low halves of x, y, key
 * and the low byte of alpha. Stock passes -1 in the full alpha word. */
extern void story_draw_picture(int, int, int, int, int, int, int);

#define PANEL_IMAGE(address) ((byte *)embedded_image_decode_dispatch((byte *)(address)))
#define DRAW_LINES()                                                                          \
    for (i = 0; i < book->pages[index].count; i++)                                            \
        glyph_draw_aligned_text(book->pages[index].lines[i].field14, book->pages[index].lines[i].field0, \
                      book->pages[index].lines[i].field4, 0,                                  \
                      book->pages[index].lines[i].field10, book->pages[index].lines[i].fieldC, \
                      book->pages[index].lines[i].field8)

#endif
