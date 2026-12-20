#include "pad_query.h"
extern struct Thread field_800A8FE0;
extern void *field_802909D0[2];
extern int field_802909D8, field_8009A530;
extern unsigned char field_80111EA4[], field_802ECCB0[], field_802C1C00[],
    *field_80112014;
extern void func_8008F450(int, Queue *, void *), func_8008B430(Queue *, void *, void *),
    func_8008B770(int);
extern int wess_event_count(void), wess_measure_event_range(int, int),
    audio_arena_allocate(int, int, void *, int, int);
extern int wess_load_event_range(int, int, int);
extern void arena_cold_init(void), draw_initialize_display(void),
    func_800615D8(int), game_frame_loop(void);

void func_800014B8(void)
{
    int result = audio_arena_allocate(0, 0, field_802ECCB0, 1, wess_measure_event_range(0, wess_event_count()));
    wess_load_event_range(0, wess_event_count(), result);
    field_8009A530 = 1;
}
void pad_initialize_input(void *unused)
{
    func_8008ECA0(&field_802E72A8, field_802909D0, 2);
    func_8008F450(5, &field_802E72A8, 0);
    func_8008B430(&field_802E72A8, field_80111EA4, field_800C1150);
    func_8008B770(1);
    field_802909D8 = 0;
}
int func_80002540(void)
{
    field_80112014 = field_802C1C00;
    arena_cold_init();
    draw_initialize_display();
    func_800615D8(128);
    game_frame_loop();
    return 0;
}
/* osCreateMesgQueue */
void func_8008ECA0(Queue *queue, void **buffer, int capacity)
{
    queue->readers = &field_800A8FE0;
    queue->writers = &field_800A8FE0;
    queue->valid = 0;
    queue->first = 0;
    queue->capacity = capacity;
    queue->messages = buffer;
}
