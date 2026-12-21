extern int field_800A7F90;
extern unsigned char *field_800A7F94;
extern void wess_free_stub(int);

void wess_release_owned_bank(void)
{
    int value;
    if (field_800A7F90) {
        value = (int)field_800A7F94;
        if (value) {
            wess_free_stub(value);
            field_800A7F94 = 0;
        }
        field_800A7F90 = 0;
    }
}
