/* O32 queue view confirmed against the independently linked SDK routine. */
typedef struct Thread Thread;
typedef struct {
    Thread *readers, *writers;
    int valid, first, capacity;
    void **messages;
} Queue;
extern Thread field_800A8FE0;
extern Queue field_802E72A8;
extern void *field_802909D0[2];
extern int field_802909D8, field_8009A530;
extern unsigned char field_80111EA4[], field_800C1150[], field_802ECCB0[], field_802C1C00[],
    *field_80112014;
extern void func_8008F450(int, Queue *, void *), func_8008B430(Queue *, void *, void *),
    func_8008B770(int);
extern int func_80087FEC(void), func_80088B10(int, int),
    func_80088DF0(int, int, void *, int, int);
extern int func_80088B8C(int, int, int);
extern void arena_cold_init(void), draw_initialize_display(void),
    func_800615D8(int), func_80012E04(void);
void func_8008ECA0(Queue *, void **, int);

void func_800014B8(void)
{
    int result = func_80088DF0(0, 0, field_802ECCB0, 1, func_80088B10(0, func_80087FEC()));
    func_80088B8C(0, func_80087FEC(), result);
    field_8009A530 = 1;
}
void func_800018C0(void *unused)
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
    func_80012E04();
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
