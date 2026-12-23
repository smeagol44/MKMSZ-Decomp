extern unsigned __osDisableInt(void);
extern void __osRestoreInt(unsigned);
extern void *field_800A9320;

typedef struct {
    unsigned char prefix[4];
    unsigned address;
} ViPrefix;

/* 800A9320 is current. Swaps queue the next address via 800A9324. */
unsigned vi_current_framebuffer(void)
{
    unsigned mask = __osDisableInt();
    unsigned address = ((ViPrefix *)field_800A9320)->address;
    __osRestoreInt(mask);
    return address;
}
