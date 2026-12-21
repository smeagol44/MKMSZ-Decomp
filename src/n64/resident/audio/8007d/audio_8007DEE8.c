extern int field_800A7F84, field_800A7F88, field_800A8034;
extern int wess_system_ready(void);
extern void wess_unload_bank(void), func_80083C04(void), wess_clear_timer(void);

void wess_shutdown_system(int stop)
{
    if (wess_system_ready() && field_800A7F84) {
        if (field_800A7F88) wess_unload_bank();
        func_80083C04();
        field_800A7F84 = 0;
        if (stop | field_800A8034) wess_clear_timer();
    }
}
