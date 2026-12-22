#include "actors.h"
extern void reaction_block_shake(u16 index, u16 count, u16 duration);
extern u16 func_80053BD8(void);
extern void reaction_block_return(void);
void reaction_block_stun(int count, int duration)
{
    int d = duration * 2;
    reaction_block_shake(func_80053BD8(), count, d);
    reaction_block_return();
}
