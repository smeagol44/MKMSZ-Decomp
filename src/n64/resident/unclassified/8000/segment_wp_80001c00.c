extern int osPfsFileState(void *, int, void *);
extern int osPfsFreeBlocks(void *, int *);
void pad_read_note_states(void *a0, char *a1, int *out, int *flag)
{
    int i;
    for (i = 0; i < 16; i++) {
        out[i] = osPfsFileState(a0, i, a1 + i * 0x20);
    }
    if (osPfsFreeBlocks(a0, flag) != 0) {
        *flag = 0;
    }
}
