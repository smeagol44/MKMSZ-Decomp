#include "action_calls.h"
extern int save_message_no_pak(void);
extern int save_prompt_pak_full(Controller *self);
extern int save_message_corrupted(void);
extern int save_message_check_connection(void);
extern int save_prompt_new_pak(Controller *self);
extern int save_prompt_repair(Controller *self);

int save_show_status(int status, Controller *self)
{
    /* The range predicate doubles as the zero return for unknown statuses. */
    register int result __asm__("$2") = (u32)status - 1 < 6;
    if (!result)
        return result;
    switch (status) {
    case 1:
        return save_message_no_pak();
    case 2:
        return save_prompt_repair(self);
    case 3:
        return save_prompt_pak_full(self);
    case 4:
        return save_message_corrupted();
    case 5:
        return save_prompt_new_pak(self);
    case 6:
        return save_message_check_connection();
    }
    return 0;
}
