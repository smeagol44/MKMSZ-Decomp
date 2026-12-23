#include "pi_access.h"

void pi_init_access_queue(void)
{
    field_800A8FB0 = 1;
    message_queue_init(&field_801AE6F8, field_800BF260, 1);
    osSendMesg(&field_801AE6F8, 0, 0);
}
