#include "actors.h"
#include "pad_query.h"
extern byte controller_pak[];
int pad_check_card_flag_clear(void)
{
    switch (pad_query_card_flag_clear(controller_pak)) {
    case 0:
        return 0;
    case 1:
        return 1;
    }
}
