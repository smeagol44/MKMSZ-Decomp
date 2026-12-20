extern int field_800A8048, field_800BA598;
extern int func_80088CC0(void);

void wess_enter_critical(void)
{
    if (field_800A8048++) return;
    field_800BA598 = func_80088CC0();
}
