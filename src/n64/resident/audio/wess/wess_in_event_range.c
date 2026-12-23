extern int field_800BCE08;

int wess_in_event_range(int index)
{
    if (index < 0 || index >= field_800BCE08) return 0;
    return 1;
}
