extern void (*field_800A7FA0)(int, int);
extern int field_800A7FA4;

void wess_report_bank_error(int error)
{
    if (field_800A7FA0) field_800A7FA0(field_800A7FA4, error);
}
