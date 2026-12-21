extern unsigned func_8008EAB0(void);
extern void func_8008EAD0(unsigned);
extern void *field_800A9320;

typedef struct {
    unsigned char prefix[4];
    unsigned address;
} ViPrefix;

/* 800A9320 is current. Swaps queue the next address via 800A9324. */
unsigned vi_current_framebuffer(void)
{
    unsigned mask = func_8008EAB0();
    unsigned address = ((ViPrefix *)field_800A9320)->address;
    func_8008EAD0(mask);
    return address;
}
