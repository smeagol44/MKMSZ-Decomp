#include "actors.h"
#include "pad_query.h"
extern byte D_801AE688[];
int pad_check_card_flag_clear(void)
{
    switch (pad_query_card_flag_clear(D_801AE688)) {
    case 0:
        return 0;
    case 1:
        return 1;
    }
}
