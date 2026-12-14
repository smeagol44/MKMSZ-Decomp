/* The stock table has 12-byte rows. Flag 1 selects the decoder. */
typedef unsigned int u32;
typedef struct {
    u32 start;
    u32 end;
    u32 flag;
} FileEntry;

extern FileEntry file_table[];
extern void func_8007C5D0(u32, u32, void *);
extern void func_80001530(u32, void *, u32, int);

int raw_file_load(int id, void *dst)
{
    if (file_table[id].flag == 1) {
        func_8007C5D0(file_table[id].start,
                      file_table[id].end - file_table[id].start, dst);
    } else {
        func_80001530(file_table[id].start, dst,
                      file_table[id].end - file_table[id].start, 2);
    }
    return 1;
}

extern void func_8007C8C0(void);
extern void func_8007C620(u32, u32, void *);

void func_8007C5D0(u32 start, u32 size, void *dst)
{
    func_8007C8C0();
    func_8007C620(start, size, dst);
}

void file_read_chunk(u32 *cursor, u32 *left, void *dst)
{
    u32 size = *left;
    if (size > 0x5000) size = 0x5000;
    func_80001530(*cursor, dst, size, 2);
    *cursor += size;
    *left -= size;
}
