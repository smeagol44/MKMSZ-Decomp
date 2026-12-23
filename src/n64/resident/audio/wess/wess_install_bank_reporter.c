extern void (*field_800A7FA0)(int, int);
extern int field_800A7FA4;

void wess_install_bank_reporter(void (*report)(int, int), int context)
{
    field_800A7FA0 = report;
    field_800A7FA4 = context;
}
