#ifndef MKMSZ_PAIRED_ANIMATION_H
#define MKMSZ_PAIRED_ANIMATION_H
#include "actors.h"

/* Context-specific use of inherited arguments. The other controller's
 * +718 is an action token during the hold, never this cursor. */
#define PAIR_ACTOR(c) ((Actor *)(c)->args[6])
#define PAIR_CURSOR(c) ((byte *)(c)->args[7])

enum { ACTION_HELD = 0x504, THROW_START_SLOT = 35 };

extern void actor_restart_linked_action(u16 mode, Process entry);
extern void throw_prepare_ground_pair(Actor *);
extern byte *throw_resolve_target_stream(int bank, short slot);
extern void throw_hold_partner(short action);
extern void throw_wait_for_action_change(void);
extern void throw_release_partner(Process release);
extern void animation_play_throw_start(u16 ticks);
extern u16 animation_step_pair(void);
extern void animation_play_paired_phase(int delay);
extern void animation_advance_counted(u16 delay, u16 count);

#endif
