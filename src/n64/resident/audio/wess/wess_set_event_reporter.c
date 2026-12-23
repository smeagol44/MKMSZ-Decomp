extern void (*field_800BCE10)(int, int);
extern int field_800BCE14;

void wess_set_event_reporter(void (*report)(int, int), int context)
{
    field_800BCE10 = report;
    field_800BCE14 = context;
}
