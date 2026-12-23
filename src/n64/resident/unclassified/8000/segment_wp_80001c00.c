extern int func_8008C680(void *, int, void *);
extern int func_8008CA50(void *, int *);
void pad_read_note_states(void *a0, char *a1, int *out, int *flag)
{
    int i;
    for (i = 0; i < 16; i++) {
        out[i] = func_8008C680(a0, i, a1 + i * 0x20);
    }
    if (func_8008CA50(a0, flag) != 0) {
        *flag = 0;
    }
}
