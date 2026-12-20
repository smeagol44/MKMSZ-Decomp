extern int field_800A7F84, field_800A8034;
extern void wess_set_timer_flag(void), wess_clear_timer_flag(void);
extern void wess_disable_playback(void), func_80083BFC(void);

void wess_prepare_timer(void) { wess_set_timer_flag(); }
void wess_clear_timer(void) { wess_clear_timer_flag(); }

int wess_initialize_system(void)
{
    int changed = 0;
    if (!field_800A7F84) {
        wess_disable_playback();
        if (!field_800A8034) wess_prepare_timer();
        func_80083BFC();
        field_800A7F84 = 1;
        changed = 1;
    }
    return changed;
}
