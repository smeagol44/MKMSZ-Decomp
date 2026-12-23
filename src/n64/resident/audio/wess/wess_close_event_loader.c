extern void wess_release_event_stream(void);
extern int field_800BCE20;

void wess_close_event_loader(void)
{
    wess_release_event_stream();
    field_800BCE20 = 0;
}
