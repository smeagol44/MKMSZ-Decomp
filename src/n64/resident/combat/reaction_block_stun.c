#include "actors.h"

extern void reaction_block_shake(u16 index, u16 count, u16 duration);
extern u16 fighter_block_slot(void);
extern void reaction_block_return(void);

void reaction_block_stun(int count, int duration)
{
    int d = duration * 2;
    reaction_block_shake(fighter_block_slot(), count, d);
    reaction_block_return();
}
