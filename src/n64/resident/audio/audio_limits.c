extern int wess_mute_release_ms, field_800BCE08;

int wess_mute_duration(void) { return wess_mute_release_ms; }
int wess_event_count(void) { return field_800BCE08; }
