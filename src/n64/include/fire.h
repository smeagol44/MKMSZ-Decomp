#ifndef MKMSZ_FIRE_H
#define MKMSZ_FIRE_H

#include "triples.h"
#include "scene_block.h"
#include "stage_sound.h"

/* Data and state shared by the Fire overlay. Names are project
 * assignments. docs/campaigns/sigma/sigma3.md gives the evidence. */

/* 802F10D0. Lists of halfword indices end at -1, except the seven blocks. */
extern short fire_rod_blocks[7];     /* collision block of each spiked rod */
extern short fire_jet_objects[];     /* scene objects, first entry included */
extern short fire_rod_objects[];     /* the rod models, in another order */

/* Three emitters set up at stage start and moved to whichever jet or
 * flame row is active. The sequence only uses the first two. A fourth
 * record at 802F12C8 has no user in this overlay. */
extern ParticleEmitter fire_emitter_first, fire_emitter_second, fire_emitter_third;

extern short fire_flame_rows[][3];   /* trigger indices, one row per step */

/* 12-byte rows of signed halfword list addresses, consumed as controller
 * args 1..3 by 8003A694. A zero first word ends the table. */
typedef struct { u32 regions, floors, walls; } GeometryLists;
extern GeometryLists fire_platform_lists[], fire_gate_lists[];
extern short fire_bobbing_objects_0[], fire_bobbing_objects_1[], fire_bobbing_objects_2[];

/* Five halfwords per step: three jet enables, ticks / 2, and whether
 * another step follows. One table for each jet count. */
extern short fire_jet_steps_1[], fire_jet_steps_2[], fire_jet_steps_3[];

/* 802F18C0. The scanner clears the first, third and 802F1900 before
 * testing the triggers, so each stays set only while the player overlaps. */
extern short fire_flame_cycle_enabled;
extern short fire_active_jets;       /* one bit per entry of the triggers */
extern short fire_jet_count;
extern short fire_jet_triggers[4];   /* the fourth word is never read */
extern short fire_flame_row;
extern int fire_bob_offset_0, fire_bob_offset_1, fire_bob_offset_2;
extern u16 fire_hot_floor_passes;
extern short fire_on_hot_floor;

/* 0 idle, 1 requested, 2 moving. The motion process stores zero. */
extern int fire_switch_request_0, fire_switch_request_1, fire_switch_request_2;
extern int fire_gate_request;
extern StageSound fire_platform_sound;

#endif
