extern int field_800A8048, field_800BA598;
extern void func_80088CE0(int);

void wess_leave_critical(void)
{
    if (!--field_800A8048)
        func_80088CE0(field_800BA598);
}
