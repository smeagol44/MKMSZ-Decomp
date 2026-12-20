#include "si_access.h"

void si_init_access_queue(void)
{
    field_800A9330 = 1;
    func_8008ECA0(&field_802ECE00, field_800BF270, 1);
    osSendMesg(&field_802ECE00, 0, 0);
}
