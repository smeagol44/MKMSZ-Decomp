#include "actors.h"
extern void actor_reset_render_words(void);
extern void actor_reset_player_words(void);
extern Actor field_8010BD20[];
extern int D_802C0CF0;
extern int D_801AF40C;
/* Alias of field_8010BD20[79].next, the terminal link. */
extern int D_80111388;
extern short field_80111EA0;
extern Actor *free_actors;

void actor_pool_reset(void)
{
    int i;
    actor_reset_render_words();
    actor_reset_player_words();
    D_802C0CF0 = 0;
    D_801AF40C = 0;
    field_80111EA0 = 1;
    free_actors = field_8010BD20;
    for (i = 0; i < 79; i++)
        field_8010BD20[i].next = &field_8010BD20[i + 1];
    D_80111388 = 0;
    active_actors = 0;
}
