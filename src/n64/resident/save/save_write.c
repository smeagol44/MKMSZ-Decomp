#include "save_io.h"

int save_write_buffer(SaveBuffer *data)
{
    int step = 0;
    int status;
    int file_no;

    if (!D_800A0314) {
        status = pad_probe_accessory();
        if (status) return status;
    }
    for (;;) {
        switch (step) {
        case 0:
            status = pad_find_save_note(controller_pak, 0x3544, 0x4E4D5945, D_800A0300, D_800A0310, &file_no);
            switch (status) {
            case 0: step = 2; break;
            case 2: return 5;
            case 3:
            case 4: return 6;
            case 5: step = 1; break;
            default: return 1;
            }
            break;
        case 1:
            status = pad_allocate_save_note(controller_pak, 0x3544, 0x4E4D5945, D_800A0300, D_800A0310, &file_no);
            switch (status) {
            case 0: step = 2; break;
            case 2: return 5;
            case 3:
            case 4: return 6;
            case 7:
            case 8:
            case 9: return 3;
            default: return 1;
            }
            break;
        case 2:
            status = pak_write_save_image(controller_pak, &file_no, data);
            switch (status) {
            case 0: return 0;
            case 2: return 5;
            case 3:
            case 4: return 6;
            case 6: return 4;
            default: return 1;
            }
        }
    }
}
