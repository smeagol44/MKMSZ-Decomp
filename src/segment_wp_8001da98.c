typedef unsigned int u32;
typedef unsigned char byte;

typedef struct {
    byte *source;
    int kind, slot, count, field10;
} Upload;

extern Upload upload_queue[];
extern int upload_index;
extern u32 texture_ptr[];
extern u32 field_802E73E0[];

void func_8001DA98(void)
{
    u32 current;
    u32 addr;
    int i;

    switch (upload_queue[upload_index].kind) {
    case 1:
        current = texture_ptr[upload_queue[upload_index].slot];
        break;
    case 2:
        current = field_802E73E0[upload_queue[upload_index].slot];
        break;
    case 3:
        return;
    }
    for (i = 0; i < upload_index; i++) {
        switch (upload_queue[i].kind) {
        case 1:
            addr = texture_ptr[upload_queue[i].slot];
            break;
        case 2:
            addr = field_802E73E0[upload_queue[i].slot];
            break;
        case 3:
            addr = 0;
            break;
        }
        if (addr == current)
            upload_queue[i].kind = 3;
    }
}
