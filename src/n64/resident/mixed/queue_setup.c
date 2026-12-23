#include "draw_brightness.h"
#include "pad_query.h"
extern struct Thread __osThreadTail;
extern void *field_802909D0[2];
extern int field_802909D8, field_8009A530;
extern unsigned char field_80111EA4[], field_802ECCB0[], decode_memory[],
    *decode_buffer;
extern void osSetEventMesg(int, Queue *, void *), osContSetCh(int);
extern int wess_event_count(void), wess_measure_event_range(int, int),
    alHeapDBAlloc(int, int, void *, int, int);
extern int wess_load_event_range(int, int, int);
extern void arena_cold_init(void), draw_initialize_display(void),
    game_frame_loop(void);

void audio_load_all_events(void)
{
    int result = alHeapDBAlloc(0, 0, field_802ECCB0, 1, wess_measure_event_range(0, wess_event_count()));
    wess_load_event_range(0, wess_event_count(), result);
    field_8009A530 = 1;
}
void pad_initialize_input(void *unused)
{
    osCreateMesgQueue(&pad_queue, field_802909D0, 2);
    osSetEventMesg(5, &pad_queue, 0);
    osContInit(&pad_queue, field_80111EA4, field_800C1150);
    osContSetCh(1);
    field_802909D8 = 0;
}
int game_main(void)
{
    decode_buffer = decode_memory;
    arena_cold_init();
    draw_initialize_display();
    draw_set_brightness(128);
    game_frame_loop();
    return 0;
}
/* osCreateMesgQueue */
void osCreateMesgQueue(Queue *queue, void **buffer, int capacity)
{
    queue->readers = &__osThreadTail;
    queue->writers = &__osThreadTail;
    queue->valid = 0;
    queue->first = 0;
    queue->capacity = capacity;
    queue->messages = buffer;
}
