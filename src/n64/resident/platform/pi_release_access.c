#include "pi_access.h"

void pi_release_access(void)
{
    osSendMesg(&field_801AE6F8, 0, 0);
}
