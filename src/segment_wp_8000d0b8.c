typedef unsigned short u16;
typedef unsigned char byte;

extern volatile u16 field_800BF2EE[];
#define PAD field_800BF2EE[0]
extern short field_802ECE18;
extern short D_802E7D9E;
extern int D_800C1F64;
extern int field_800C11E0;
extern byte *D_8009ABDC[];
extern byte D_800AA148[];
extern void presentation_setup(int x, int y, int arg);
extern void func_8001D1BC(byte *);
extern void func_8001D520(int, int);
extern void controller_wait(int ticks);
extern void stock_inventory_sanitizer(void);
extern void stock_default_inventory_loader(void);

void func_8000D0B8(void)
{
    int sel, phase, frame, i, y;
    int prev;
    int changed, bit;
    byte **p;
    byte *text;

    field_802ECE18 = 0x18;
    sel = 0;
    stock_default_inventory_loader();
    phase = 0;
    stock_inventory_sanitizer();
    frame = 0;
    D_802E7D9E = 1;
    D_800C1F64 = -1;
    for (;;) {
        changed = PAD ^ prev;
        prev = PAD & 0xFFFF;
        if (prev & 0x4000)
            sel += (bit = changed & 0x4000) != 0;
        if (prev & 0x1000)
            sel -= (bit = changed & 0x1000) != 0;
        if (sel < 0)
            sel = 10;
        if (sel > 10)
            sel = 0;
        field_800C11E0 = sel;
        presentation_setup(0x50, 0x14, 1);
        func_8001D1BC(D_800AA148);
        y = 0x38;
        p = D_8009ABDC;
        for (i = 0; *p; i++, y += 14) {
            text = *p++;
            presentation_setup(0x40, y, 1);
            func_8001D1BC(text);
            if (i == sel) {
                presentation_setup(0x2A, y - 3, 1);
                func_8001D520(phase + 0x352, 0x1C2);
            }
        }
        frame++;
        if (frame & 1) {
            phase++;
            if (phase > 8)
                phase = 0;
        }
        controller_wait(2);
    }
}
