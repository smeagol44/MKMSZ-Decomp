extern unsigned int wess_ticks, wess_elapsed, wess_fraction;
extern int wess_active;
extern void func_80084718(void), func_80085C8C(void);

int wess_tick_service(void)
{
    wess_ticks++;
    wess_fraction += 0x85555;
    wess_elapsed += wess_fraction >> 16;
    wess_fraction &= 0xFFFF;
    if (wess_active) {
        func_80084718();
        func_80085C8C();
    }
    return 0;
}
