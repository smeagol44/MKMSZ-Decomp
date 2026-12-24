/* Observe production audio clock state and callback order. Supply no mixer. */
#include <stdint.h>
#include <stdio.h>

unsigned wess_ticks, wess_fraction;
volatile unsigned wess_elapsed;
int wess_active, field_800BCE08;
static unsigned calls;

void wess_drain_queue(void) { calls = calls * 10 + 1; }
void wess_advance_tracks(void) { calls = calls * 10 + 2; }
int wess_tick_service(void);
void wess_enable_playback(void);
int wess_in_event_range(int);
int audio_delay_samples(int, float);

int main(void)
{
    printf("pointer_bits %u\n", (unsigned)sizeof(void *) * 8);
    wess_ticks = UINT32_MAX - 1;
    wess_elapsed = UINT32_MAX - 12;
    wess_fraction = 0xfffe;
    for (int i = 1; i <= 512; ++i) {
        if (i == 33) wess_enable_playback();
        if (i == 480) wess_active = 0;
        calls = 0;
        int result = wess_tick_service();
        printf("tick %u %u %u %u %d\n", wess_ticks, wess_elapsed, wess_fraction, calls, result);
    }
    for (field_800BCE08 = 0; field_800BCE08 < 32; ++field_800BCE08)
        for (int id = -1; id <= 32; ++id)
            printf("range %d\n", wess_in_event_range(id));
    const int rates[] = {8000, 22050, 44100, 48000};
    for (int i = 0; i < 4; ++i)
        for (int ms = -10; ms <= 200; ++ms)
            printf("delay %d\n", audio_delay_samples(ms, (float)rates[i]));
    return 0;
}
