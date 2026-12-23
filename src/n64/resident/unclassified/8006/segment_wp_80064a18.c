#include "actors.h"
extern void wess_queue_event_pause(int, int);
void audio_pause_event(int a) { wess_queue_event_pause(a, 1); }
