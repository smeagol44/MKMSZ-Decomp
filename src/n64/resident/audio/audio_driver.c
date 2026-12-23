/* Starting, pausing and stopping driver events for the game side. */
#include "stage_sound.h"
#include "action_calls.h"
#include "motion_status.h"
#include "thread_setup.h"
#include "message_queue.h"
#include "actors.h"

extern void wess_stop_sequence(int);
extern int debug_discard_text(unsigned char *);
extern void wess_play_event(int id);
extern void wess_queue_event_pause(int, int);

void audio_diagnostic_callback(byte *arg0, int arg1, int arg2)
{
    debug_discard_text(arg0);
}

/* Rewritten from verified exact drafts by tools/promote.py, then reviewed.
 * Prototypes for unnamed callees record observed argument use only. */
void audio_play_event(int arg0)
{
    wess_play_event(arg0);
}

void audio_stop_event(int id) { wess_stop_sequence(id); }

void audio_pause_event(int a) { wess_queue_event_pause(a, 1); }
