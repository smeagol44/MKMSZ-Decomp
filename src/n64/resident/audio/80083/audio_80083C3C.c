extern int field_800A8048, field_800BA598;
extern int interrupts_disable(void);

void wess_enter_critical(void)
{
    if (field_800A8048++) return;
    field_800BA598 = interrupts_disable();
}
