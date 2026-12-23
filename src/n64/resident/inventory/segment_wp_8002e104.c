#include "experience.h"
#include "target_access.h"
extern int player_experience;
extern int field_8009F7C0[];
extern int evaluate_power_tier(int n);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void show_new_power(void);

void award_scaled_experience(Controller *c, u16 amount)
{
    int old_tier, new_tier, xp_gain;
    u16 old_total;

    old_tier = evaluate_power_tier(player_experience);
    xp_gain = amount * field_8009F7C0[c->actor->kind] >> 8;
    /* The minimum applies to global XP only. The controller halfword
     * receives the scaled amount without the minimum. */
    if (xp_gain <= 0)
        xp_gain = 1;
    old_total = c->xp_tally;
    player_experience += xp_gain;
    c->xp_tally = old_total + (amount * field_8009F7C0[c->actor->kind] >> 8);
    new_tier = evaluate_power_tier(player_experience);
    /* A full pool issues the word store to guest address 0x680. */
    if (old_tier < new_tier)
        TARGET_AT(int, controller_clone_alloc(0x100, show_new_power), 0x680) = new_tier;
}
