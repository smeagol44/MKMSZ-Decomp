#include "save_io.h"

int save_read_buffer(SaveBuffer *data)
{
    int step = 0;
    int status;
    int file_no;
    u32 sum;

    if (!D_800A0314) {
        status = pad_probe_accessory();
        if (status) return status;
    }
    for (;;) {
        switch (step) {
        case 0:
            status = pad_find_save_note(field_801AE688, 0x3544, 0x4E4D5945, D_800A0300, D_800A0310, &file_no);
            switch (status) {
            case 0: step = 1; break;
            case 2: return 5;
            case 3:
            case 4: return 6;
            case 5:
                save_initialize_buffer(data->words);
                return 0;
            default: return 1;
            }
            break;
        case 1:
            status = pak_read_save_image(field_801AE688, &file_no, data);
            switch (status) {
            case 0:
                sum = save_checksum(data->words);
                return sum != data->fields.checksum ? 4 : 0;
            case 2: return 5;
            case 3:
            case 4: return 6;
            case 5:
                save_initialize_buffer(data->words);
                return 0;
            case 6: return 4;
            default: return 1;
            }
        }
    }
}
