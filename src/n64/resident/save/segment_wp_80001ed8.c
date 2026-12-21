#include "save_io.h"
#include "pad_device.h"

int pak_write_save_image(void *pfs, int *file_no, void *data)
{
    return pad_transfer_file(pfs, *file_no, 1, 0, 0x800, data);
}
