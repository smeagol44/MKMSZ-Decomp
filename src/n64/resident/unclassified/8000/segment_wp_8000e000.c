#include "resource_calls.h"
#include "actors.h"
extern void wess_stop_all(void);
extern void story_play_book(short);
extern void credits_run(void);
extern byte field_8009A8AC[];

void story_show_book_or_credits(short mode)
{
    wess_stop_all();
    if (mode == 2) credits_run();
    else story_play_book(mode);
    palette_upload(field_8009A8AC, 0x100, 0x1C1, 0);
}
