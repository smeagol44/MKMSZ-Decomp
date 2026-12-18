typedef struct {
    void *next;
    unsigned field4;
    int (*callback)(void *);
    void *context;
    unsigned sample;
} AudioPlayer;

extern AudioPlayer field_800BA4C0;
extern unsigned field_800BA4D4;
extern void *field_800A8210;
extern int audio_wess_player_callback(void *context);
extern void func_800894E0(void *, AudioPlayer *);

void func_8007D9E0(void)
{
    field_800BA4C0.next = 0;
    field_800BA4C0.callback = audio_wess_player_callback;
    field_800BA4C0.field4 = field_800BA4D4;
    field_800BA4C0.context = 0;
    field_800BA4C0.sample = 0;
    func_800894E0(field_800A8210, &field_800BA4C0);
}
