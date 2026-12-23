#include "actors.h"
/* Shared o32 call views. Unnamed fields and argument words are local
 * observations, not a claim about original source types. */
extern Controller *controller_clone_alloc(int, Process);
extern Controller *controller_find_masked(u16, u16);
extern void controller_wait(int), controller_remove(Controller *), controller_exit_current(void);
extern void actor_clear_motion(Actor *), actor_face_opponent(Actor *), action_exit(Actor *);
extern void action_begin(Actor *), animation_select_second_phase(short), animation_play_phase(u16);
extern void actor_run_airborne_motion(Actor *, int, int, int, int, int);
extern void actor_set_input_map(Actor *, int), actor_install_reaction(int, Controller *);
extern byte *animation_select_stream(u16, short);
extern int animation_advance(byte *);
extern void animation_rate_init(u16), animation_rate_advance(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern void sfx_play_kind_sound(int, int, int, int);
extern int random_permille(int);
extern u32 controller_other_player_action(Controller *);
extern short difficulty, field_800BF308;
extern Controller *field_802C194C;
extern void enemy_wait_for_player_attack(void), enemy_block(void), enemy_counter_with_uppercut(void);
extern void enemy_jump_toward(void), enemy_idle_random(void), enemy_act_jump_attack(void), enemy_enter_guard_stance(void);
extern int enemy_engage_chance(void);
extern void fighter_vertical_jump(u32), action_begin_special(Actor *), reaction_airborne_knockdown(void);
extern void reaction_stumble(void), fighter_land_hard(void);
extern void enemy_set_jump_away(void), enemy_set_jump_toward(void), enemy_end_action(void);
/* Reads +6F4..+708 as x1, x2, y1, y2, z, requested count.
 * The optional record in +6E0 is sampled only for its halfword at +78. */
extern void spawn_contact_burst(void);
