extern void (*field_800BCE10)(int, int);
extern int field_800BCE14;

void wess_report_event_error(int error)
{
    if (field_800BCE10) field_800BCE10(field_800BCE14, error);
}
