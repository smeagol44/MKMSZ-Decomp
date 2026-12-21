extern int wess_active;

void func_80083BFC(void) {}
void func_80083C04(void) {}
int wess_allocate_stub(int value) { return 0; }
void wess_free_stub(int value) {}
void wess_disable_playback(void) { wess_active = 0; }
