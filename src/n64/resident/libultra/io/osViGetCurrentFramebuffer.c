extern unsigned __osDisableInt(void);
extern void __osRestoreInt(unsigned);
extern void *__osViCurr;

typedef struct {
    unsigned char prefix[4];
    unsigned address;
} ViPrefix;

/* 800A9320 is current. Swaps queue the next address via 800A9324. */
unsigned osViGetCurrentFramebuffer(void)
{
    unsigned mask = __osDisableInt();
    unsigned address = ((ViPrefix *)__osViCurr)->address;
    __osRestoreInt(mask);
    return address;
}
