#include "action_calls.h"
extern short *field_800C11D4;
extern short field_801114C8[];
extern u16 field_800BF338[], field_800C1250[];
extern void critical_enter_stub(void);
extern void critical_leave_stub(void);
extern void display_set_frame_callback(u32 value);
extern void random_seed(short a, short b);
extern void palette_cache_reset(void);
extern u32 osGetCount(void);
extern short field_800C1310[];
extern short field_802C0F78;
extern void pad_sample_retrace(void);

/* Keep the three writes interleaved as the stock initializer does. */
#define SET_BUTTON(slot, mask) \
    field_800C1250[slot] = (mask); \
    ((u16 *)field_801114C8)[slot] = (mask); \
    field_800BF338[slot] = (mask)

void input_setup_buttons(void)
{
    int first;

    SET_BUTTON( 0, 0x0001);
    SET_BUTTON( 1, 0x0004);
    SET_BUTTON( 2, 0x0002);
    SET_BUTTON( 3, 0x0008);
    SET_BUTTON( 4, 0x0020);
    SET_BUTTON( 5, 0x0040);
    SET_BUTTON( 6, 0x0080);
    SET_BUTTON( 7, 0x0010);
    SET_BUTTON( 8, 0x0100);
    SET_BUTTON( 9, 0x0200);
    SET_BUTTON(10, 0x0400);
    SET_BUTTON(11, 0x0800);
    SET_BUTTON(12, 0x1000);
    SET_BUTTON(13, 0x2000);
    SET_BUTTON(14, 0x4000);
    SET_BUTTON(15, 0x8000);
    critical_enter_stub();
    display_set_frame_callback((u32) &pad_sample_retrace);
    field_800C11D4 = field_800C1310;
    field_802C0F78 = 0;
    critical_leave_stub();

    /* Read CP0 Count twice. The two samples can differ. */
    first = (short) osGetCount();
    random_seed(first, (short) ((int) (osGetCount() << 0xB) >> 0x10));
    palette_cache_reset();
}
