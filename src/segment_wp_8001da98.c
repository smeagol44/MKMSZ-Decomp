typedef unsigned int u32;
typedef unsigned char byte;

#include "upload_queue.h"

void suppress_older_uploads(void)
{
    u32 current;
    u32 addr;
    int i;

    switch (upload_queue[upload_index].kind) {
    case UPLOAD_TEXTURE:
        current = texture_ptr[upload_queue[upload_index].slot];
        break;
    case UPLOAD_PALETTE:
        current = field_802E73E0[upload_queue[upload_index].slot];
        break;
    case UPLOAD_SUPERSEDED:
        return;
    }
    /* Compare destination addresses, even across different upload kinds. */
    for (i = 0; i < upload_index; i++) {
        switch (upload_queue[i].kind) {
        case UPLOAD_TEXTURE:
            addr = texture_ptr[upload_queue[i].slot];
            break;
        case UPLOAD_PALETTE:
            addr = field_802E73E0[upload_queue[i].slot];
            break;
        case UPLOAD_SUPERSEDED:
            addr = 0;
            break;
        }
        if (addr == current)
            upload_queue[i].kind = UPLOAD_SUPERSEDED;
    }
}
