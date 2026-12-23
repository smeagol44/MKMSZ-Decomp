extern int field_800A8048, field_800BA598;
extern void interrupts_restore(int);

void wess_leave_critical(void)
{
    if (!--field_800A8048)
        interrupts_restore(field_800BA598);
}
