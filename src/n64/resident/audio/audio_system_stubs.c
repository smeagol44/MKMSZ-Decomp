extern int wess_active;

void audio_system_init_stub(void) {}
void audio_system_exit_stub(void) {}
int wess_allocate_stub(int value) { return 0; }
void wess_free_stub(int value) {}
void wess_disable_playback(void) { wess_active = 0; }
