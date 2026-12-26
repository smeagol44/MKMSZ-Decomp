#include "forms.h"
#include <string.h>

/* What an actor stores for a speed of one dot in a step, and for a pull of
 * one dot in a step for each step. */
#define DOT 2.0
#define SPEED (65536.0 * 2 / 3)
#define PULL (SPEED / 2)
#define HALF 65536.0 /* in half steps, for homing */
#define FASTEST 40

#define FORM(id, n, list) [id] = {n, list, sizeof list / sizeof *list}
#define BARE(id, n) [id] = {n, NULL, 0}
#define ANIMATION(at) {.name = "animation", .kind = SOUL_NAMED, .sort = NAME_ANIMATION, .place = at, .needed = 1}
#define NAME(n, at, of, need) {.name = n, .kind = SOUL_NAMED, .sort = of, .place = at, .needed = need}
#define COUNT(n, at, low, high, usual) {.name = n, .place = at, .least = low, .most = high, .other = usual}
#define NEED(n, at, low, high) {.name = n, .place = at, .needed = 1, .least = low, .most = high}
#define DOTS(n, at, usual) {.name = n, .place = at, .least = -1000, .most = 1000, .scale = DOT, .other = usual}
#define RATE(n, at, need) {.name = n, .place = at, .needed = need, .least = -FASTEST, .most = FASTEST, .scale = SPEED}
#define FALL(n, at, need) {.name = n, .place = at, .needed = need, .least = -FASTEST, .most = FASTEST, .scale = PULL}
#define PLACE(n, at, need) {.name = n, .kind = SOUL_MANY, .count = 2, .place = at, .needed = need, .least = -1000, .most = 1000, .scale = DOT}
#define BOX(at) {.name = "box", .kind = SOUL_MANY, .count = 4, .place = at, .needed = 1, .least = -500, .most = 500}
#define PART(n, at, of, need) {.name = n, .kind = SOUL_PART, .part = &of, .place = at, .needed = need}
#define PARTS(n, at, of, need) {.name = n, .kind = SOUL_PARTS, .part = &of, .place = at, .needed = need}
#define STEPS(n, at, need) {.name = n, .kind = SOUL_STEPS, .place = at, .needed = need}
#define FLAG(n, at, usual) {.name = n, .kind = SOUL_FLAG, .place = at, .other = usual}
#define COLOR(n, at) {.name = n, .kind = SOUL_COLOR, .place = at, .needed = 1}

static const SoulField strike_fields[] = {BOX(STRIKE_X), NEED("damage", STRIKE_DAMAGE, 0, 250), COUNT("blocked_damage", STRIKE_CHIP, 0, 250, 0),
    NAME("reaction", STRIKE_REACTION, NAME_REACTION, 1), FLAG("unblockable", STRIKE_GRAB, 0)};
static const SoulForm strike_form = {"strike", strike_fields, 5};
static const SoulField foot_fields[] = {NEED("frames", FOOT_CYCLE, 1, 99),
    {.name = "at", .kind = SOUL_MANY, .count = 2, .place = FOOT_FIRST, .needed = 1, .least = 0, .most = 98},
    NAME("first", FOOT_LEFT, NAME_SOUND, 1), NAME("second", FOOT_RIGHT, NAME_SOUND, 1)};
static const SoulForm foot_form = {"footsteps", foot_fields, 4};
static const SoulField blink_fields[] = {COLOR("color", BLINK_COLOR), NEED("count", BLINK_COUNT, 1, 99), NEED("steps", BLINK_STEPS, 1, 99)};
static const SoulForm blink_form = {"blink", blink_fields, 3};

static const SoulField pose_fields[] = {NAME("picture", POSE_PICTURE, NAME_PICTURE, 0), NEED("ticks", POSE_TICKS, 1, 999), {.name = "x", .place = POSE_X, .least = -60, .most = 60, .scale = HALF, .other = SAME},
    {.name = "y", .place = POSE_Y, .least = -60, .most = 60, .scale = HALF, .other = SAME}, {.name = "gravity", .place = POSE_GRAVITY, .least = -20, .most = 20, .scale = HALF, .other = SAME},
    DOTS("shift_x", POSE_SHIFT_X, 0), DOTS("shift_y", POSE_SHIFT_Y, 0), FLAG("turn", POSE_TURN, 0), NAME("sound", POSE_SOUND, NAME_SOUND, 0), COUNT("down", POSE_DOWN, -300, 300, 0),
    FLAG("hidden", POSE_HIDDEN, 0)};
static const SoulForm pose_form = {"poses", pose_fields, sizeof pose_fields / sizeof *pose_fields};
static const SoulField lead_fields[] = {NEED("ticks", LEAD_TICKS, 1, 999), DOTS("x", LEAD_X, 0), DOTS("y", LEAD_Y, 0),
    {.name = "pose", .kind = SOUL_CHOICE, .words = "same hit fall next", .place = LEAD_POSE},
    COUNT("damage", LEAD_DAMAGE, 0, 250, 0), NAME("sound", LEAD_SOUND, NAME_SOUND, 0)};
static const SoulForm lead_form = {"places", lead_fields, 6};

static const SoulField begin[] = {FLAG("face", BEGIN_FACE, 1)};
static const SoulField sound[] = {NAME("sound", SOUND_NAME, NAME_SOUND, 1)};
static const SoulField animate[] = {ANIMATION(ANIMATE_ANIMATION), COUNT("rate", ANIMATE_RATE, 1, 99, 1), COUNT("quick_rate", ANIMATE_QUICK, 1, 99, 0)};
static const SoulField start[] = {ANIMATION(ANIMATE_ANIMATION), COUNT("rate", ANIMATE_RATE, 1, 99, 1)};
static const SoulField show[] = {ANIMATION(SHOW_ANIMATION), COUNT("frame", SHOW_FRAME, 0, 199, 0), PART("footsteps", SHOW_FOOTSTEPS, foot_form, 0)};
static const SoulField next[] = {COUNT("frames", COUNT_VALUE, 1, 99, 1)};
static const SoulField finish[] = {NEED("rate", COUNT_VALUE, 1, 99)};
static const SoulField wait[] = {NEED("steps", COUNT_VALUE, 1, 999)};
static const SoulField move[] = {RATE("speed", COUNT_VALUE, 1)};
static const SoulField carry[] = {NEED("steps", CARRY_STEPS, 1, 99), STEPS("every_step", CARRY_EVERY, 0)};
static const SoulField sink[] = {ANIMATION(SINK_ANIMATION), RATE("speed", SINK_SPEED, 1), FALL("gravity", SINK_GRAVITY, 1)};
static const SoulField rise[] = {ANIMATION(RISE_ANIMATION), PART("strike", RISE_STRIKE, strike_form, 0), COUNT("strike_from", RISE_FROM, 0, 99, 0)};
static const SoulField leap[] = {RATE("x", LEAP_X, 0), RATE("y", LEAP_Y, 0), FALL("gravity", LEAP_GRAVITY, 1), COUNT("rate", LEAP_RATE, 0, 12, 13),
    FLAG("steer", LEAP_STEER, 0), PART("strike", LEAP_STRIKE, strike_form, 0), FALL("gravity_when_blocked", LEAP_BLOCKED, 0),
    {.name = "strike_when", .kind = SOUL_CHOICE, .words = "rising falling always", .place = LEAP_WHEN}, RATE("back_x", LEAP_BACK_X, 0), RATE("back_y", LEAP_BACK_Y, 0),
    RATE("forward", LEAP_FORWARD, 0)};
static const SoulField behind[] = {{.name = "distance", .place = BEHIND_DISTANCE, .needed = 1, .least = -300, .most = 300, .scale = DOT},
    {.name = "height", .place = BEHIND_HEIGHT, .least = 0, .most = 300, .scale = DOT}, FLAG("turns", BEHIND_TURNS, 1)};
static const SoulField above[] = {{.name = "height", .place = COUNT_VALUE, .needed = 1, .least = 0, .most = 300, .scale = DOT}};
static const SoulField steer[] = {RATE("x", STEER_X, 0), RATE("y", STEER_Y, 0), {.name = "ceiling", .place = STEER_CEILING, .least = 0, .most = 400, .scale = DOT, .other = 2 * 160},
    FLAG("climb", STEER_CLIMB, 0), DOTS("about", STEER_ABOUT, 0), {.name = "lift", .place = STEER_LIFT, .least = 0, .most = 9, .scale = 256 * DOT},
    {.name = "sink", .place = STEER_SINK, .least = 0, .most = 9, .scale = 256 * DOT}};
static const SoulField shield[] = {NEED("steps", SHIELD_STEPS, 1, 999), PART("blink", SHIELD_BLINK, blink_form, 0), NAME("sound", SHIELD_SOUND, NAME_SOUND, 0),
    COUNT("sound_after", SHIELD_AFTER, 1, 999, 1), COUNT("sound_every", SHIELD_EVERY, 1, 999, 0)};
static const SoulField hurt[] = {NEED("damage", HURT_DAMAGE, 1, 250)};
static const SoulField afterimage[] = {NAME("art", AFTER_ART, NAME_ART, 1), NEED("steps", AFTER_STEPS, 1, 99),
    COUNT("every", AFTER_EVERY, 1, 99, 0), COUNT("follows", AFTER_FOLLOWS, 0, 99, 0)};
static const SoulField quake[] = {DOTS("y", QUAKE_Y, 0), NEED("count", QUAKE_COUNT, 1, 99), NEED("steps", QUAKE_STEPS, 1, 99)};
static const SoulField shake[] = {DOTS("x", SHAKE_X, 0), DOTS("y", SHAKE_Y, 0), NEED("count", SHAKE_COUNT, 1, 99), NEED("steps", SHAKE_STEPS, 1, 99)};
static const SoulField repeat[] = {NEED("count", REPEAT_COUNT, 1, 999), STEPS("steps", REPEAT_STEPS, 1)};
static const SoulField strike[] = {PART("strike", TRY_STRIKE, strike_form, 1), NEED("steps", TRY_STEPS, 1, 999), STEPS("every_step", TRY_EVERY, 0),
    STEPS("hit", TRY_HIT, 0), STEPS("blocked", TRY_BLOCKED, 0)};
static const SoulField throw[] = {NAME("projectile", THROW_PROJECTILE, NAME_PROJECTILE, 1)};
static const SoulField hold[] = {NAME("art", HOLD_ART, NAME_ART, 1), ANIMATION(HOLD_ANIMATION), COUNT("from", HOLD_FROM, 0, 99, 0), PLACE("at", HOLD_X, 0)};
static const SoulField effect[] = {NAME("effect", EFFECT_NAME, NAME_EFFECT, 1), DOTS("y", EFFECT_Y, 0), DOTS("x", EFFECT_X, 0)};
static const SoulField vanish[] = {NEED("every", VANISH_EVERY, 1, 999), NEED("cost", VANISH_DRAIN, 0, 166)};
static const SoulField motion[] = {PARTS("poses", MOTION_POSES, pose_form, 1), PART("strike", MOTION_STRIKE, strike_form, 0), COUNT("strike_from", MOTION_FROM, 0, 999, 0),
    COUNT("strike_ticks", MOTION_TICKS, 1, 999, 999), STEPS("hit", MOTION_HIT, 0), STEPS("blocked", MOTION_BLOCKED, 0), FLAG("lands", MOTION_LANDS, 0), FLAG("passes", MOTION_PASSES, 0),
    {.name = "aim", .place = MOTION_AIM, .least = -300, .most = 300, .scale = DOT, .other = SAME}, COUNT("aim_ticks", MOTION_AIM_TICKS, 0, 999, 0),
    COUNT("keeps", MOTION_NEAR, 0, 200, 0), COUNT("climbs", MOTION_CLIMBS, 0, 200, 0), FLAG("strikes_behind", MOTION_BEHIND, 0), DOTS("meets", MOTION_MEETS, 0),
    {.name = "until", .kind = SOUL_CHOICE, .words = "end projectile rope", .place = MOTION_UNTIL}};

static const SoulField knockback[] = {RATE("x", KNOCK_X, 0), RATE("y", KNOCK_Y, 0), FALL("gravity", KNOCK_GRAVITY, 1)};
static const SoulField stagger[] = {RATE("push", STAGGER_PUSH, 1), PART("blink", STAGGER_BLINK, blink_form, 0), COUNT("steps", STAGGER_STEPS, 1, 99, 0),
    NAME("sound", STAGGER_SOUND, NAME_SOUND, 0), COUNT("sound_after", STAGGER_AFTER, 1, 99, 1), COUNT("sound_every", STAGGER_EVERY, 1, 99, 0),
    FALL("gravity", STAGGER_GRAVITY, 0), {.name = "at", .place = STAGGER_AT, .least = 1, .most = 500, .scale = DOT}};
static const SoulField freeze[] = {NEED("steps", FREEZE_STEPS, 1, 999)};
static const SoulField carried[] = {NEED("steps", CARRIED_STEPS, 1, 99), DOTS("wall", CARRIED_MARGIN, 0), FALL("gravity", CARRIED_GRAVITY, 1)};
static const SoulField shocked[] = {NEED("steps", SHOCKED_STEPS, 1, 999), NEED("every", SHOCKED_EVERY, 1, 99), PLACE("at", SHOCKED_X, 1),
    DOTS("sway", SHOCKED_SWAY, 0), FALL("gravity", SHOCKED_GRAVITY, 1), PART("blink", SHOCKED_BLINK, blink_form, 0)};
static const SoulField lifted[] = {{.name = "height", .place = LIFTED_HEIGHT, .needed = 1, .least = 0, .most = 300, .scale = DOT}, NEED("rise", LIFTED_RISE, 1, 99),
    COUNT("steps", LIFTED_STEPS, 0, 999, 0), COUNT("every", LIFTED_EVERY, 1, 99, 2), DOTS("sway", LIFTED_SWAY, 0), RATE("x", LIFTED_X, 0),
    RATE("y", LIFTED_Y, 0), FALL("gravity", LIFTED_GRAVITY, 1), PART("blink", LIFTED_BLINK, blink_form, 0),
    RATE("drift", LIFTED_DRIFT, 0), COUNT("drift_from", LIFTED_FROM, 0, 999, 0)};
static const SoulField dazed[] = {NEED("steps", DAZED_STEPS, 1, 999), COUNT("spin", DAZED_SPIN, 1, 99, 0), DOTS("sway", DAZED_SWAY, 0),
    PART("blink", DAZED_BLINK, blink_form, 0), NAME("sound", DAZED_SOUND, NAME_SOUND, 0), COUNT("sound_after", DAZED_AFTER, 1, 99, 1),
    COUNT("sound_every", DAZED_EVERY, 1, 99, 0), RATE("push", DAZED_PUSH, 0), RATE("pull", DAZED_PULL, 0), DOTS("stop", DAZED_STOP, 0)};
static const SoulField reeled[] = {RATE("speed", REELED_SPEED, 1), {.name = "stop", .place = REELED_STOP, .needed = 1, .least = 1, .most = 500, .scale = DOT},
    NEED("daze", REELED_DAZE, 1, 999), NAME("sound", REELED_SOUND, NAME_SOUND, 0), COUNT("sound_after", REELED_AFTER, 1, 99, 1)};
static const SoulField led[] = {PARTS("places", LED_PLACES, lead_form, 1), RATE("x", LED_X, 0), RATE("y", LED_Y, 0), FALL("gravity", LED_GRAVITY, 1),
    PART("blink", LED_BLINK, blink_form, 0), FLAG("faces_him", LED_TURN, 0), FLAG("alone", LED_ALONE, 0)};

const SoulForm move_forms[FORMS] = {FORM(DO_BEGIN, "begin", begin), BARE(DO_END, "end"), BARE(DO_FACE, "face"), BARE(DO_TURN, "turn"),
    BARE(DO_COOLDOWN, "cooldown"), FORM(DO_SOUND, "sound", sound), FORM(DO_ANIMATE, "animate", animate), FORM(DO_START, "start", start),
    FORM(DO_SHOW, "show", show), FORM(DO_NEXT, "next", next), FORM(DO_FINISH, "finish", finish), FORM(DO_WAIT, "wait", wait),
    FORM(DO_MOVE, "move", move), BARE(DO_PASS, "pass"), BARE(DO_STOP, "stop"), BARE(DO_HOVER, "hover"), FORM(DO_CARRY, "carry", carry),
    FORM(DO_SINK, "sink", sink), FORM(DO_RISE, "rise", rise), FORM(DO_LEAP, "leap", leap), FORM(DO_BEHIND, "behind", behind), FORM(DO_ABOVE, "above", above),
    FORM(DO_STEER, "steer", steer), FORM(DO_SHIELD, "shield", shield), FORM(DO_HURT, "hurt", hurt),
    FORM(DO_AFTERIMAGE, "afterimage", afterimage), FORM(DO_QUAKE, "quake", quake), FORM(DO_SHAKE, "shake", shake),
    FORM(DO_REPEAT, "repeat", repeat), FORM(DO_STRIKE, "strike", strike), FORM(DO_THROW, "throw", throw), FORM(DO_HOLD, "hold", hold),
    FORM(DO_EFFECT, "effect", effect), FORM(DO_VANISH, "vanish", vanish), FORM(DO_MOTION, "motion", motion), FORM(TO_KNOCKBACK, "knockback", knockback),
    FORM(TO_STAGGER, "stagger", stagger), FORM(TO_FREEZE_FRAME, "stand", freeze), FORM(TO_CARRIED, "carried", carried),
    FORM(TO_SHOCKED, "shocked", shocked), FORM(TO_REELED, "reeled", reeled), FORM(TO_LIFTED, "lifted", lifted), FORM(TO_DAZED, "dazed", dazed),
    FORM(TO_LED, "led", led)};

static const SoulField check_fields[] = {BOX(CHECK_X), COUNT("step", CHECK_STEP, 1, 99, 0)};
static const SoulForm check_form = {"checks", check_fields, 2};
static const SoulField impact_fields[] = {NAME("sound", IMPACT_SOUND, NAME_SOUND, 0), NAME("effect", IMPACT_EFFECT, NAME_EFFECT, 0),
    {.name = "at", .kind = SOUL_CHOICE, .words = "projectile enemy", .place = IMPACT_AT}, DOTS("x", IMPACT_X, 0), FLAG("follow", IMPACT_FOLLOW, 0), DOTS("y", IMPACT_Y, 0),
    FLAG("turned", IMPACT_TURN, -1), RATE("away_x", IMPACT_AWAY_X, 0), RATE("away_y", IMPACT_AWAY_Y, 0), RATE("speed", IMPACT_SPEED, 0), NAME("blocked_sound", IMPACT_BLOCKED, NAME_SOUND, 0),
    FLAG("away_turned", IMPACT_AWAY_TURN, 0), DOTS("away_at", IMPACT_AWAY_AT, 0), NAME("away_sound", IMPACT_AWAY_SOUND, NAME_SOUND, 0),
    COUNT("speed_steps", IMPACT_SPEED_STEPS, 1, 999, 0), FLAG("only_hits", IMPACT_HITS, 0),
    COUNT("blocked_from", IMPACT_BLOCKED_FROM, 0, 999, 0), {.name = "blocked_x", .place = IMPACT_BLOCKED_X, .least = -1000, .most = 1000, .scale = DOT, .other = SAME}};
static const SoulForm impact_form = {"impact", impact_fields, sizeof impact_fields / sizeof *impact_fields};
static const SoulField phase_fields[] = {NEED("half_steps", PHASE_TIME, 1, 999), {.name = "climb", .place = PHASE_CLIMB, .least = -9, .most = 9, .scale = HALF}};
static const SoulForm phase_form = {"phases", phase_fields, 2};
static const SoulField homing_fields[] = {PARTS("phases", HOMING_PHASES, phase_form, 0), FLAG("hits_on_arrival", HOMING_ARRIVES, 0), COUNT("aim", HOMING_AIM, -200, 200, 0),
    NEED("within", HOMING_WITHIN, 1, 99), {.name = "steer", .place = HOMING_STEER, .needed = 1, .least = 0, .most = 20, .scale = HALF},
    NEED("speed", HOMING_SPEED, 1, 20), NEED("damping", HOMING_DAMPING, 1, 15), NEED("half_steps", HOMING_TIME, 1, 999),
    {.name = "start", .place = HOMING_START, .needed = 1, .least = 0, .most = 20, .scale = HALF}, NAME("marker", HOMING_MARKER, NAME_EFFECT, 0),
    PLACE("marker_at", HOMING_MARKER_X, 0),
    {.name = "trail_at", .kind = SOUL_MANY, .count = 2 * ART_DIRECTIONS, .place = HOMING_TRAIL, .least = -500, .most = 500, .scale = DOT}};
static const SoulForm homing_form = {"homing", homing_fields, 12};
static const SoulField rope_fields[] = {NEED("reach", ROPE_REACH, 1, 500), {.name = "pose", .kind = SOUL_NAMED, .sort = NAME_ANIMATION, .place = ROPE_POSE},
    COUNT("frame", ROPE_FRAME, 0, 99, 0), FLAG("waits", ROPE_WAITS, 1)};
static const SoulForm rope_form = {"rope", rope_fields, 4};
#define SPEEDS(n, at) {.name = n, .kind = SOUL_LIST, .place = at, .least = 0, .most = FASTEST, .scale = SPEED}
static const SoulField projectile_fields[] = {NAME("art", SHOT_ART, NAME_ART, 1), RATE("speed", SHOT_SPEED, 0), PLACE("at", SHOT_X, 0),
    {.name = "level", .kind = SOUL_CHOICE, .words = "low body", .place = SHOT_LEVEL}, FLAG("behind", SHOT_BEHIND, 0),
    NAME("sound", SHOT_SOUND, NAME_SOUND, 0), PART("strike", SHOT_STRIKE, strike_form, 1), PARTS("checks", SHOT_CHECKS, check_form, 0),
    SPEEDS("speeds", SHOT_SPEEDS), SPEEDS("quick_speeds", SHOT_QUICK), NAME("hum", SHOT_HUM, NAME_SOUND, 0),
    {.name = "hum_every", .place = SHOT_HUM_EVERY, .most = 99, .scale = 2, .other = 6}, NAME("trail", SHOT_TRAIL, NAME_EFFECT, 0), DOTS("trail_x", SHOT_TRAIL_X, 0),
    COUNT("wrap", SHOT_WRAP, 1, 99, 0), PART("impact", SHOT_IMPACT, impact_form, 0), PART("homing", SHOT_HOMING, homing_form, 0),
    PART("rope", SHOT_ROPE, rope_form, 0), {.name = "from", .kind = SOUL_CHOICE, .words = "him enemy floor", .place = SHOT_PLACE},
    RATE("y", SHOT_UP, 0), RATE("gravity", SHOT_GRAVITY, 0), {.name = "floor", .kind = SOUL_CHOICE, .words = "none stop bounce burst", .place = SHOT_FLOOR},
    DOTS("foot", SHOT_FOOT, 0), COUNT("bounce", SHOT_BOUNCE, 0, 100, 50), COUNT("life", SHOT_LIFE, 1, 999, 0), PART("blast", SHOT_BLAST, strike_form, 0),
    COUNT("returns", SHOT_RETURNS, 1, 99, 0), RATE("steer", SHOT_STEER, 0), FLAG("through", SHOT_THROUGH, 0), RATE("blocked_x", SHOT_BACK_X, 0), RATE("blocked_y", SHOT_BACK_Y, 0), COUNT("strike_from", SHOT_FROM, 1, 99, 1),
    FLAG("turned", SHOT_TURNED, 0), NAME("floor_sound", SHOT_ROLLS, NAME_SOUND, 0), NAME("floor_sound_2", SHOT_ROLLS_ON, NAME_SOUND, 0),
    COUNT("speed_for", SHOT_AIMED, 1, 500, 0), COUNT("rolls", SHOT_ROLL, 1, 100, 0), COUNT("delay", SHOT_DELAY, 0, 200, 0),
    DOTS("wrap_at", SHOT_WRAP_AT, 0), COUNT("hum_at", SHOT_HUM_AT, 1, 200, 0), PLACE("blocked_at", SHOT_BACK_AT, 0), COUNT("strike_until", SHOT_UNTIL, 0, 999, 999),
    {.name = "y_speeds", .kind = SOUL_LIST, .place = SHOT_FALLS, .least = -FASTEST, .most = FASTEST, .scale = SPEED}};
_Static_assert((int)SHOT_VALUES <= (int)SOUL_VALUES, "a projectile has more values than a step holds");
const SoulForm projectile_form = {"projectile", projectile_fields, sizeof projectile_fields / sizeof *projectile_fields};

static const SoulField bounce_fields[] = {RATE("x", BOUNCE_X, 0), RATE("y", BOUNCE_Y, 0), FALL("gravity", BOUNCE_GRAVITY, 1)};
static const SoulForm bounce_form = {"bounces", bounce_fields, 3};
static const SoulField grab_fields[] = {NEED("reach_x", GRAB_REACH_X, 1, 200), NEED("reach_y", GRAB_REACH_Y, 1, 200), NEED("height", GRAB_HEIGHT, 1, 200),
    NEED("enemy_height", GRAB_ENEMY_HEIGHT, 1, 200), NAME("reaching", GRAB_REACHING, NAME_ANIMATION, 0),
    COUNT("reaching_rate", GRAB_REACHING_RATE, 1, 20, 2), NAME("holding", GRAB_HOLDING, NAME_ANIMATION, 0),
    COUNT("holding_rate", GRAB_HOLDING_RATE, 1, 20, 2), COUNT("pause", GRAB_PAUSE, 0, 99, 0), COUNT("after", GRAB_AFTER, 0, 99, 0), RATE("fall_y", GRAB_DROP_Y, 0),
    FALL("fall", GRAB_DROP_GRAVITY, 0),
    RATE("slam_x", GRAB_SLAM_X, 0), RATE("slam_y", GRAB_SLAM_Y, 0), FALL("slam_gravity", GRAB_SLAM_GRAVITY, 0),
    COUNT("damage", GRAB_DAMAGE, 0, 250, 0), PARTS("bounces", GRAB_BOUNCES, bounce_form, 0)};
static const SoulForm grab_form = {"grab", grab_fields, sizeof grab_fields / sizeof *grab_fields};
static const SoulField burst_fields[] = {NEED("steps", BURST_STEPS, 1, 999), PLACE("first", BURST_X1, 1), PLACE("second", BURST_X2, 1)};
static const SoulForm burst_form = {"bursts", burst_fields, 3};
static const SoulField puffs_fields[] = {NAME("effect", PUFFS_EFFECT, NAME_EFFECT, 1), PLACE("at", PUFFS_X, 0), PARTS("bursts", PUFFS_BURSTS, burst_form, 1)};
const SoulForm puffs_form = {"puffs", puffs_fields, 3};

const char power_words[] = "ice-blast slide directional-ice air-ice-blast ice-clone ice-shatter super-slide freeze-on-contact polar-blast";
static const SoulField move_fields[] = {COUNT("cost", MOVE_COST, 0, 166, 0),
    {.name = "power", .kind = SOUL_CHOICE, .words = power_words, .place = MOVE_POWER, .needed = 1}, FLAG("in_air", MOVE_AIR, 0), FLAG("only_in_air", MOVE_AIR_ONLY, 0),
    {.name = "enemy_within", .place = MOVE_RANGE, .least = 1, .most = 1000, .scale = DOT}, COUNT("cooldown", MOVE_COOLDOWN, 1, 6000, 0),
    COUNT("held", MOVE_HELD, 1, 600, 0), COUNT("together", MOVE_BESIDE, 0, 7, 0), FLAG("again_ends_it", MOVE_AGAIN, 0),
    STEPS("program", MOVE_PROGRAM, 0), PART("grab", MOVE_GRAB, grab_form, 0)};
const SoulForm move_form = {"move", move_fields, sizeof move_fields / sizeof *move_fields};

int stock_reaction(const char *name)
{
    static const struct {
        const char *name;
        int number;
    } known[] = {{"sweep", 0x04}, {"uppercut", 0x08}, {"launch", 0x0c}, {"hit", 0x10}, {"pushed", 0x24}, {"freeze", 0x2c}, {"knockdown", 0x2d}, {"stumble", 0x35}};
    for (size_t i = 0; i < sizeof known / sizeof *known; ++i)
        if (!strcmp(known[i].name, name)) return known[i].number;
    return -1;
}
