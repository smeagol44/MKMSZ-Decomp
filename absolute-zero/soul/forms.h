#ifndef AZ_FORMS_H
#define AZ_FORMS_H
/* What a character's definitions may say, as numbers: the vocabulary of
 * docs/soul.md in the units of this game. A distance is in the game's units,
 * 2 for each dot of a picture; a speed is what its actors store, and a time
 * is in steps of the simulation, 30 in a second. */
#include <byward/soul.h>
#include "powers.h"

/* The names that a definition may use, each found by its own list. */
typedef enum { NAME_ANIMATION, NAME_SOUND, NAME_ART, NAME_EFFECT, NAME_REACTION, NAME_PROJECTILE, NAME_MOVE, NAME_PICTURE } NameSort;

enum { ART_DIRECTIONS = 8 };

/* ---- Steps of a program -------------------------------------------------- */

typedef enum {
    DO_BEGIN,      /* no other action until `end`; pays the move's cost */
    DO_END,
    DO_FACE,       /* turn to the nearest enemy */
    DO_TURN,       /* turn around */
    DO_COOLDOWN,   /* the move's cooldown starts now */
    DO_SOUND,
    DO_ANIMATE,    /* to the end of the animation's phase */
    DO_START,      /* the next leap goes on with it */
    DO_SHOW,       /* one frame */
    DO_NEXT,       /* the frames after it */
    DO_FINISH,     /* the rest of the phase */
    DO_WAIT,
    DO_MOVE,       /* forward, until `stop` */
    DO_PASS,       /* through other fighters, for one step */
    DO_STOP,
    DO_HOVER,      /* no fall and no floor, for one step */
    DO_CARRY,      /* the enemy who was hit with a carrying reaction */
    DO_SINK,       /* into the ground; from the air he falls first */
    DO_RISE,       /* out of it */
    DO_LEAP,       /* the game's own jump, until he lands */
    DO_BEHIND,     /* to the other side of the nearest enemy */
    DO_ABOVE,      /* over him */
    DO_STEER,      /* the pad moves the player through the air, for one step */
    DO_SHIELD,     /* nothing touches him for a while */
    DO_HURT,       /* more damage for the enemy whom his reaction still holds */
    DO_AFTERIMAGE, /* a picture that stays where he was */
    DO_QUAKE,      /* the screen */
    DO_SHAKE,      /* the fighter */
    DO_REPEAT,
    DO_STRIKE,
    DO_THROW,      /* a projectile */
    DO_HOLD,       /* something in his hands during a throw */
    DO_EFFECT,
    DO_VANISH,
    DO_MOTION,     /* pictures and speeds by the sixtieth of a second */
    /* Not steps: what happens to an enemy who is hit. */
    TO_KNOCKBACK, TO_STAGGER, TO_FREEZE_FRAME, TO_CARRIED, TO_SHOCKED, TO_REELED, TO_LIFTED, TO_DAZED, TO_LED,
    FORMS
} Form;
enum { STEP_FORMS = TO_KNOCKBACK };

enum { SHOW_ANIMATION, SHOW_FRAME, SHOW_FOOTSTEPS };
enum { BEGIN_FACE };
enum { SOUND_NAME };
enum { ANIMATE_ANIMATION, ANIMATE_RATE, ANIMATE_QUICK };
enum { COUNT_VALUE };                       /* next, finish, wait, move */
enum { BEHIND_DISTANCE, BEHIND_HEIGHT, BEHIND_TURNS };
enum { CARRY_STEPS, CARRY_EVERY };
enum { SINK_ANIMATION, SINK_SPEED, SINK_GRAVITY };
enum { RISE_ANIMATION, RISE_STRIKE, RISE_FROM };
enum { LEAP_X, LEAP_Y, LEAP_GRAVITY, LEAP_RATE, LEAP_STEER, LEAP_STRIKE, LEAP_BLOCKED, LEAP_WHEN, LEAP_BACK_X, LEAP_BACK_Y, LEAP_FORWARD };
enum { WHEN_RISING, WHEN_FALLING, WHEN_ALWAYS };
enum { STEER_X, STEER_Y, STEER_CEILING, STEER_CLIMB, STEER_ABOUT, STEER_LIFT, STEER_SINK };
enum { SHIELD_STEPS, SHIELD_BLINK, SHIELD_SOUND, SHIELD_AFTER, SHIELD_EVERY };
enum { HURT_DAMAGE };
enum { AFTER_ART, AFTER_STEPS, AFTER_EVERY, AFTER_FOLLOWS };
enum { QUAKE_Y, QUAKE_COUNT, QUAKE_STEPS };
enum { SHAKE_X, SHAKE_Y, SHAKE_COUNT, SHAKE_STEPS };
enum { REPEAT_COUNT, REPEAT_STEPS };
enum { TRY_STRIKE, TRY_STEPS, TRY_EVERY, TRY_HIT, TRY_BLOCKED };
enum { THROW_PROJECTILE };
enum { HOLD_ART, HOLD_ANIMATION, HOLD_FROM, HOLD_X, HOLD_Y };
enum { EFFECT_NAME, EFFECT_Y, EFFECT_X };
enum { VANISH_EVERY, VANISH_DRAIN };
/* The ticks of a motion are half steps. A value that a pose doesn't give is
 * SAME: the one before it goes on. */
enum { MOTION_POSES, MOTION_STRIKE, MOTION_FROM, MOTION_TICKS, MOTION_HIT, MOTION_BLOCKED, MOTION_LANDS, MOTION_PASSES, MOTION_AIM, MOTION_NEAR, MOTION_CLIMBS, MOTION_BEHIND, MOTION_MEETS, MOTION_UNTIL, MOTION_AIM_TICKS };
enum { UNTIL_ITS_END, UNTIL_PROJECTILE, UNTIL_ROPE };
enum { POSE_PICTURE, POSE_TICKS, POSE_X, POSE_Y, POSE_GRAVITY, POSE_SHIFT_X, POSE_SHIFT_Y, POSE_TURN, POSE_SOUND, POSE_DOWN, POSE_HIDDEN };
#define SAME INT32_MAX
/* Footsteps of an animation that repeats: two sounds in turn, right before
 * two of its frames. */
enum { FOOT_CYCLE, FOOT_FIRST, FOOT_SECOND, FOOT_LEFT, FOOT_RIGHT };
enum { STRIKE_X, STRIKE_Y, STRIKE_WIDTH, STRIKE_HEIGHT, STRIKE_DAMAGE, STRIKE_CHIP, STRIKE_REACTION, STRIKE_GRAB };
enum { OWN_REACTION = 0x100 }; /* a strike's reaction from here on is the character's own, below the game's */

/* ---- Projectiles --------------------------------------------------------- */

enum {
    SHOT_ART, SHOT_SPEED, SHOT_X, SHOT_Y, SHOT_LEVEL, SHOT_BEHIND, SHOT_SOUND, SHOT_STRIKE, SHOT_CHECKS, SHOT_SPEEDS,
    SHOT_QUICK, SHOT_HUM, SHOT_HUM_EVERY, SHOT_TRAIL, SHOT_TRAIL_X, SHOT_WRAP, SHOT_IMPACT, SHOT_HOMING, SHOT_ROPE,
    SHOT_PLACE, SHOT_UP, SHOT_GRAVITY, SHOT_FLOOR, SHOT_FOOT, SHOT_BOUNCE, SHOT_LIFE, SHOT_BLAST, SHOT_RETURNS, SHOT_STEER, SHOT_THROUGH, SHOT_BACK_X, SHOT_BACK_Y, SHOT_FROM, SHOT_TURNED, SHOT_ROLLS, SHOT_ROLLS_ON, SHOT_AIMED, SHOT_ROLL, SHOT_DELAY, SHOT_WRAP_AT, SHOT_HUM_AT, SHOT_BACK_AT, SHOT_FALLS = SHOT_BACK_AT + 2, SHOT_UNTIL, SHOT_VALUES
};
enum { LEVEL_LOW, LEVEL_BODY }; /* how high above its place it is drawn */
enum { PLACE_HIM, PLACE_ENEMY, PLACE_FLOOR }; /* where it starts: the floor below the enemy */
enum { FLOOR_NONE, FLOOR_STOP, FLOOR_BOUNCE, FLOOR_BURST };
enum { CHECK_X, CHECK_Y, CHECK_WIDTH, CHECK_HEIGHT, CHECK_STEP };
enum { IMPACT_SOUND, IMPACT_EFFECT, IMPACT_AT, IMPACT_X, IMPACT_FOLLOW, IMPACT_Y, IMPACT_TURN, IMPACT_AWAY_X, IMPACT_AWAY_Y, IMPACT_SPEED, IMPACT_BLOCKED, IMPACT_AWAY_TURN, IMPACT_AWAY_AT, IMPACT_AWAY_SOUND, IMPACT_SPEED_STEPS, IMPACT_HITS,
       IMPACT_BLOCKED_FROM, IMPACT_BLOCKED_X };
enum { AT_PROJECTILE, AT_ENEMY };
enum { HOMING_PHASES, HOMING_AIM, HOMING_WITHIN, HOMING_STEER, HOMING_SPEED, HOMING_DAMPING, HOMING_TIME, HOMING_START, HOMING_MARKER,
       HOMING_MARKER_X, HOMING_MARKER_Y, HOMING_ARRIVES, HOMING_TRAIL };
enum { PHASE_TIME, PHASE_CLIMB };
enum { ROPE_REACH, ROPE_POSE, ROPE_FRAME, ROPE_WAITS };

/* ---- Reactions ----------------------------------------------------------- */

enum { KNOCK_X, KNOCK_Y, KNOCK_GRAVITY };
enum { STAGGER_PUSH, STAGGER_BLINK, STAGGER_STEPS, STAGGER_SOUND, STAGGER_AFTER, STAGGER_EVERY, STAGGER_GRAVITY, STAGGER_AT };
enum { BLINK_COLOR, BLINK_COUNT, BLINK_STEPS }; /* the color: 0xrrggbb */
enum { FREEZE_STEPS };
enum { CARRIED_STEPS, CARRIED_MARGIN, CARRIED_GRAVITY };
enum { SHOCKED_STEPS, SHOCKED_EVERY, SHOCKED_X, SHOCKED_Y, SHOCKED_SWAY, SHOCKED_GRAVITY, SHOCKED_BLINK };
enum { REELED_SPEED, REELED_STOP, REELED_DAZE, REELED_SOUND, REELED_AFTER };
enum { LIFTED_HEIGHT, LIFTED_RISE, LIFTED_STEPS, LIFTED_EVERY, LIFTED_SWAY, LIFTED_X, LIFTED_Y, LIFTED_GRAVITY, LIFTED_BLINK, LIFTED_DRIFT, LIFTED_FROM };
enum { DAZED_STEPS, DAZED_SPIN, DAZED_SWAY, DAZED_BLINK, DAZED_SOUND, DAZED_AFTER, DAZED_EVERY, DAZED_PUSH, DAZED_PULL, DAZED_STOP };
enum { LED_PLACES, LED_X, LED_Y, LED_GRAVITY, LED_BLINK, LED_TURN, LED_ALONE };
enum { LEAD_TICKS, LEAD_X, LEAD_Y, LEAD_POSE, LEAD_DAMAGE, LEAD_SOUND };
enum { LEAD_SAME, LEAD_HIT, LEAD_FALL, LEAD_NEXT };

/* ---- Moves and what belongs to the character ----------------------------- */

enum { MOVE_COST, MOVE_POWER, MOVE_AIR, MOVE_RANGE, MOVE_COOLDOWN, MOVE_HELD, MOVE_BESIDE, MOVE_AGAIN, MOVE_PROGRAM, MOVE_GRAB, MOVE_AIR_ONLY, MOVE_VALUES };
/* A throw in the air of two animations: his own, then the one that the enemy
 * is part of. */
enum {
    GRAB_REACH_X, GRAB_REACH_Y, GRAB_HEIGHT, GRAB_ENEMY_HEIGHT, GRAB_REACHING, GRAB_REACHING_RATE, GRAB_HOLDING,
    GRAB_HOLDING_RATE, GRAB_PAUSE, GRAB_AFTER, GRAB_DROP_Y, GRAB_DROP_GRAVITY, GRAB_SLAM_X, GRAB_SLAM_Y, GRAB_SLAM_GRAVITY, GRAB_DAMAGE, GRAB_BOUNCES
};
enum { BOUNCE_X, BOUNCE_Y, BOUNCE_GRAVITY };
enum { PUFFS_EFFECT, PUFFS_X, PUFFS_Y, PUFFS_BURSTS };
enum { BURST_STEPS, BURST_X1, BURST_Y1, BURST_X2, BURST_Y2 };

extern const SoulForm move_forms[FORMS];
extern const SoulForm move_form, projectile_form, puffs_form;
/* The game's own reactions by name, or -1. */
int stock_reaction(const char *name);
extern const char power_words[];
#endif
