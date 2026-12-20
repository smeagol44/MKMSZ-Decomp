extern int wess_active, field_800A8034;

void wess_set_timer_flag(void)
{
    wess_active = 0;
    field_800A8034 = 1;
}

void wess_clear_timer_flag(void)
{
    field_800A8034 = 0;
}
