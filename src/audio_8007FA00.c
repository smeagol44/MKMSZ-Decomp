#include "actors.h"
extern int wess_bank_loaded(void);
extern byte field_800A81EC;
extern byte field_800A81F0;

byte wess_sfx_level(void)
{
    if (wess_bank_loaded() == 0) {
        return 0U;
    }
    return field_800A81EC;
}

byte wess_music_level(void)
{
    if (wess_bank_loaded() == 0) {
        return 0U;
    }
    return field_800A81F0;
}
