extern int D_800B9BE4[];

int save_find_free_slot(void)
{
    int i;
    for (i = 0; i < 14; i++) {
        if (D_800B9BE4[i] != 0)
            return i;
    }
    return -1;
}
