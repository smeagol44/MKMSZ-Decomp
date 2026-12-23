#include "action_calls.h"
extern int D_801AF40C[], D_802C0CF0[];
extern short field_8009AFF4, input_tape_mode;
extern volatile u16 player_buttons;
extern volatile union { u32 both; u16 pad[2]; } second_pad_buttons;
extern u16 field_800BF338[], field_800C1250[];
extern short field_801114C8[];
extern short continues_left;
extern u16 *field_802909AC;
extern u16 input_tape[];
extern int field_802909D8, game_clock;
extern u16 field_802E823A, game_mode;
extern void pad_queue_button_edges(u32 mask, int base);
extern u16 pad_remap_buttons(u16 mask, u16 *table);
extern int pad_read_sample_word(int);
extern unsigned int lives;
extern short scheduler_mode;
extern u32 field_8009AF90, input_tape_position, field_8009AFFC;
extern int retrace_count, field_802E7DC0;
extern volatile u16 scheduler_extra;

/* FIRST is also pad[1], the low half of this big-endian word. */
#define BOTH second_pad_buttons.both
#define FIRST player_buttons
#define SECOND second_pad_buttons.pad[0]

void pad_sample_retrace(void)
{
    register u32 previous __asm__("$9");
    u32 older, copy;
    register int arg __asm__("$4");
    u32 changed, pressed;
    register u32 now __asm__("$6");
    register u32 hi __asm__("$3");
    register int sample __asm__("$2");

    scheduler_extra++;
    field_802E7DC0 += 1U;
    if (scheduler_mode < 3 && game_mode != 0x16)
        retrace_count += 1U;
    game_clock = (int)((u32)retrace_count * 55) / 60;

    /* Keep a0 live during the division. The callee ignores it. */
    arg = 1;
    __asm__("" : : "r"(arg));
    *(volatile u32 *)&second_pad_buttons = pad_read_sample_word(arg);
    if ((FIRST && input_tape_mode == 1) || (input_tape_mode == 1 && (int)input_tape_position > 1020)) {
        lives = 0;
        continues_left = 0;
        input_tape_mode = 0;
        field_8009AFF4 = 0;
    }

    if ((game_mode == 2) | (game_mode == 7)) {
        second_pad_buttons.pad[1] = pad_remap_buttons(second_pad_buttons.pad[1], (u16 *)field_801114C8);
        SECOND = pad_remap_buttons(SECOND, field_800C1250);
    } else if (game_mode == 0x19) {
        FIRST = 0;
        *(volatile u16 *)&second_pad_buttons = 0;
    } else {
        second_pad_buttons.pad[1] = pad_remap_buttons(second_pad_buttons.pad[1], field_800BF338);
        SECOND = pad_remap_buttons(SECOND, field_800BF338);
    }
    if (game_mode == 2 && field_802909D8) FIRST |= 4;
    if (input_tape_mode == 1 && !field_8009AFF4) FIRST = 0;

    if (input_tape_mode < 0) {
        input_tape_mode = 1;
        input_tape_position = 0;
    }
    if (input_tape_mode == 1 && field_8009AFF4) {
        /* Byte-swap the masked playback sample. */
        sample = (u32)field_802909AC[input_tape_position++ & field_8009AFFC] << 16;
        hi = (u32)sample >> 24;
        sample = (sample >> 8) & 0xFF00;
        __asm__("" : : "r"(sample));
        hi |= sample;
        FIRST = hi;
    }
    if (input_tape_mode >= 2) {
        if (input_tape_mode > 2) {
            field_8009AFFC = 0x7FF;
            input_tape_position = 0;
            input_tape_mode = 2;
        }
        input_tape[input_tape_position++ & field_8009AFFC] = second_pad_buttons.pad[1];
    }
    field_8009AF90 = input_tape_position;
    field_802E823A += second_pad_buttons.pad[1];

    /* Preserve the independent word samples. Only rising edges are
     * filtered against both previous words. */
    previous = D_801AF40C[0];
    older = D_802C0CF0[0];
    D_802C0CF0[0] = previous;
    D_801AF40C[0] = BOTH;
    now = BOTH;
    __asm__("" : : "r"(now));
    changed = now ^ previous;
    copy = previous;
    if (changed && game_mode != 0x16) {
        pressed = changed & BOTH;
        if (pressed) pad_queue_button_edges(pressed & ~(previous | older), 32);
        pad_queue_button_edges(~BOTH & copy, 0);
    }
}
