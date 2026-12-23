#include "action_calls.h"
extern int D_801AF40C[], D_802C0CF0[];
extern short field_8009AFF4, field_8009AFF6;
extern volatile u16 field_800BF2EE;
extern volatile union { u32 both; u16 pad[2]; } field_800BF2EC;
extern u16 field_800BF338[], field_800C1250[];
extern short field_801114C8[];
extern short field_801AE45C;
extern u16 *field_802909AC;
extern u16 field_800EEB90[];
extern int field_802909D8, field_802C0CE8;
extern u16 field_802E823A, field_802ECE18;
extern void pad_queue_button_edges(u32 mask, int base);
extern u16 pad_remap_buttons(u16 mask, u16 *table);
extern int pad_read_sample_word(int);
extern unsigned int lives;
extern short scheduler_mode;
extern u32 field_8009AF90, field_8009AFF8, field_8009AFFC;
extern int field_800B7580, field_802E7DC0;
extern volatile u16 scheduler_extra;

/* FIRST is also pad[1], the low half of this big-endian word. */
#define BOTH field_800BF2EC.both
#define FIRST field_800BF2EE
#define SECOND field_800BF2EC.pad[0]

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
    if (scheduler_mode < 3 && field_802ECE18 != 0x16)
        field_800B7580 += 1U;
    field_802C0CE8 = (int)((u32)field_800B7580 * 55) / 60;

    /* Keep a0 live during the division. The callee ignores it. */
    arg = 1;
    __asm__("" : : "r"(arg));
    *(volatile u32 *)&field_800BF2EC = pad_read_sample_word(arg);
    if ((FIRST && field_8009AFF6 == 1) || (field_8009AFF6 == 1 && (int)field_8009AFF8 > 1020)) {
        lives = 0;
        field_801AE45C = 0;
        field_8009AFF6 = 0;
        field_8009AFF4 = 0;
    }

    if ((field_802ECE18 == 2) | (field_802ECE18 == 7)) {
        field_800BF2EC.pad[1] = pad_remap_buttons(field_800BF2EC.pad[1], (u16 *)field_801114C8);
        SECOND = pad_remap_buttons(SECOND, field_800C1250);
    } else if (field_802ECE18 == 0x19) {
        FIRST = 0;
        *(volatile u16 *)&field_800BF2EC = 0;
    } else {
        field_800BF2EC.pad[1] = pad_remap_buttons(field_800BF2EC.pad[1], field_800BF338);
        SECOND = pad_remap_buttons(SECOND, field_800BF338);
    }
    if (field_802ECE18 == 2 && field_802909D8) FIRST |= 4;
    if (field_8009AFF6 == 1 && !field_8009AFF4) FIRST = 0;

    if (field_8009AFF6 < 0) {
        field_8009AFF6 = 1;
        field_8009AFF8 = 0;
    }
    if (field_8009AFF6 == 1 && field_8009AFF4) {
        /* Byte-swap the masked playback sample. */
        sample = (u32)field_802909AC[field_8009AFF8++ & field_8009AFFC] << 16;
        hi = (u32)sample >> 24;
        sample = (sample >> 8) & 0xFF00;
        __asm__("" : : "r"(sample));
        hi |= sample;
        FIRST = hi;
    }
    if (field_8009AFF6 >= 2) {
        if (field_8009AFF6 > 2) {
            field_8009AFFC = 0x7FF;
            field_8009AFF8 = 0;
            field_8009AFF6 = 2;
        }
        field_800EEB90[field_8009AFF8++ & field_8009AFFC] = field_800BF2EC.pad[1];
    }
    field_8009AF90 = field_8009AFF8;
    field_802E823A += field_800BF2EC.pad[1];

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
    if (changed && field_802ECE18 != 0x16) {
        pressed = changed & BOTH;
        if (pressed) pad_queue_button_edges(pressed & ~(previous | older), 32);
        pad_queue_button_edges(~BOTH & copy, 0);
    }
}
