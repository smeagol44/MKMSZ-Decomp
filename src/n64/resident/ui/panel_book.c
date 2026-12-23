#include "draw_brightness.h"
#include "panel_book.h"

extern u32 arena_bump_alloc(u32 size);
extern void arena_cursor_reset(void);
extern void arena_rewind(u32 payload);
extern void controller_remove_masked(u16, u16);
extern int field_8009A9C8;
extern int field_8009A9D0;
extern int field_8009F6C0;
extern byte *field_80291C10;
extern byte field_802C1870[];
extern void load_image_package(byte *);
extern void actor_reset_world_state(void);
extern void draw_begin_frame(void);
extern void reset_image_slots(void);
extern int file_unpacked_size(int i);
extern void wess_stop_all(void);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern int raw_file_load(int id, void *dst);
extern void story_panel_pan_up_three(Book *, Entry *, int);
extern void story_panel_pan_with_flyer(Book *, Entry *, int);
extern void story_panel_pan_left_a(Book *, Entry *, int);
extern void story_panel_pan_down_two(Book *, Entry *, int);
extern void story_panel_pan_left_b(Book *, Entry *, int);
extern void story_panel_pan_left_c(Book *, Entry *, int);
extern void story_panel_pan_right(Book *, Entry *, int);
extern void story_panel_pan_right_single(Book *, Entry *, int);
extern void story_panel_pan_left_three(Book *, Entry *, int);
extern void panel_scroll_bidirectional(Book *, Entry *, int);
extern void panel_scroll_forward(Book *, Entry *, int);

extern Book *field_8009E94C[];

void story_play_book(short id)
{
    int i, j, index, prev, tex, time, saved;
    short found;
    Book *book;
    Entry *entries;
    u32 data;

    book = field_8009E94C[id];
    prev = -1;
    saved = field_8009A9C8;
    if (book) {
        field_8009A9C8 = 0;
        field_8009F6C0 = 1;
        arena_cursor_reset();
        reset_image_slots();
        controller_remove_masked(0, 0);
        actor_reset_world_state();
        field_8009A9D0 = 1;
        data = arena_bump_alloc(file_unpacked_size(0x5E));
        raw_file_load(0x5E, (void *)data);
        load_image_package((byte *)data);
        arena_rewind(data);
        field_80291C10 = (byte *)arena_bump_alloc(file_unpacked_size(0x87));
        raw_file_load(0x87, field_80291C10);
        draw_begin_frame();
        draw_begin_frame();
        draw_set_brightness(0x80);

        /* Earlier entries with the same file share the payload.
         * The final rewind loop still visits each entry in order. */
        entries = (Entry *)arena_bump_alloc(book->count * sizeof(Entry));
        for (index = 0; index < book->count; index++) {
            entries[index].file = book->pages[index].file;
            found = 0;
            for (j = 0; j < index; j++) {
                if (entries[index].file == entries[j].file) {
                    found = 1;
                    entries[index].base = entries[j].base;
                    break;
                }
            }
            if (!found) {
                entries[index].base = arena_bump_alloc(file_unpacked_size(book->pages[index].file));
                raw_file_load(book->pages[index].file, (void *)entries[index].base);
            }
        }
        for (index = 0; index < book->count; index++)
            entries[index].palette = palette_acquire(
                (byte *)(entries[index].base + book->pages[index].palette + 4), 0x100, 0);

        wess_play_tagged_event_with_params(book->field0, 1, (int)field_802C1870);
        for (index = 0; index < book->count; index++) {
            time = book->pages[index].time;
            /* Negative durations select panel routines. Normal pages
             * advance on timeout or a new press and can also go back. */
            if (time < 0) {
                switch (time) {
                case -1: story_panel_pan_up_three(book, entries, index); break;
                case -2: story_panel_pan_with_flyer(book, entries, index); break;
                case -3: story_panel_pan_left_a(book, entries, index); break;
                case -7: story_panel_pan_down_two(book, entries, index); break;
                case -8: story_panel_pan_left_b(book, entries, index); break;
                case -9: story_panel_pan_left_c(book, entries, index); break;
                case -4: story_panel_pan_left_three(book, entries, index); break;
                case -5: panel_scroll_bidirectional(book, entries, index); break;
                case -6: panel_scroll_forward(book, entries, index); break;
                case -10: story_panel_pan_right(book, entries, index); break;
                case -11: story_panel_pan_right_single(book, entries, index); break;
                }
                prev |= 2;
            } else {
                tex = texture_acquire(0xB8, 0x78);
                textures[tex].draw_w = 0xB8;
                queue_image_upload(1, PANEL_IMAGE(entries[index].base + book->pages[index].image),
                              tex, 0xB8, 0x78);
                for (time *= 30; time != 0; time--) {
                    if ((field_800BF2EE & 1) && !(prev & 1)) {
                        index -= 2;
                        prev = field_800BF2EE;
                        if (index < 0) index = -1;
                        break;
                    }
                    if ((field_800BF2EE & 2) && !(prev & 2)) {
                        prev = field_800BF2EE;
                        break;
                    }
                    prev = field_800BF2EE;
                    DRAW_LINES();
                    story_draw_picture(tex, entries[index].palette - 0x80, book->pages[index].x,
                                  book->pages[index].y, 2, -1, 0x0C084000);
                    controller_wait(2);
                }
                texture_release(tex);
            }
        }

        wess_stop_all();
        controller_wait(3);
        for (index = 0; index < book->count; index++) {
            arena_rewind(entries[index].base);
            palette_release(entries[index].palette);
        }
        arena_rewind((u32)entries);
        arena_cursor_reset();
        reset_image_slots();
        data = arena_bump_alloc(file_unpacked_size(0x5F));
        raw_file_load(0x5F, (void *)data);
        load_image_package((byte *)data);
        arena_rewind(data);
        field_8009F6C0 = 0;
        field_8009A9C8 = saved;
    }
}
