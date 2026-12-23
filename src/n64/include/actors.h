#ifndef MKMSZ_ACTORS_H
#define MKMSZ_ACTORS_H
/* Partial views of the N64 fields accessed here. Array sizes are hexadecimal
 * offsets from the preceding field end. The pool clears and copies 0x118 bytes.
 *
 * A name here states a role that the code shows on every path we have read.
 * Members still called fieldXXX (XXX is the offset) are either unexplained or
 * process-local words whose meaning depends on the function that is running.
 * config/semantic-identifiers.tsv records the evidence and the earlier names. */
typedef unsigned char byte;
typedef unsigned short u16;
typedef unsigned int u32;
typedef void (*Process)(void);

typedef struct {
    byte *pixels;
    union { struct { short width, height; } pair; u32 packed; } size;
    u16 flip, fieldA;
    short dx, dy;
} Bounds;

typedef struct Actor {
    struct Actor *next;
    struct Controller *owner;
    short draw_kind;
    byte padA[2];
    int sprite_y; /* floor sample for secondary sprite translation */
    /* 16.16 steps added once per update. A few projectile and effect loops
     * borrow the same words for their own counters. */
    u32 acceleration_y, velocity_x, velocity_y;
    byte pad1C[16];
    int x, y, z;
    int previous_x, previous_y, previous_z; /* saved X/Y/Z before integration */
    byte pad44[8];
    short roll;
    byte pad4E[2];
    int draw_offset_x, draw_offset_y; /* added to X and Y for drawing only */
    u32 saved_velocity_x;  /* separation reads signed bits, steering wraps */
    short layer;
    byte pad5E[6];
    u32 flags;
    u16 texture;
    u16 field6A, field6C, width, height;
    u16 tag;
    u32 *descriptor;
    u16 kind, field7A; /* character kind, the index of the per-kind tables */
    Bounds *bounds;
    u16 palette_active, field82;
    u32 dimensions;
    u32 scale;
    u16 render;
    u16 leaf_model;
    u16 field90;
    byte pad92[2];
    byte *frame_pixels;
    byte *base;
    u16 texture_copy, palette;
    signed char channels[3][4];
    /* Path direction on X and Z in Q12, with the matching yaw between them.
     * Drawing code clears X and Z for a moment and passes the three
     * halfwords as a rotation vector. */
    short heading_x;
    u16 yaw;
    short heading_z;
    byte padB2[0x26];
    int body_height;
    struct Pickup *path_id; /* one-based path number during spline motion */
    u32 path_position, previous_path_position; /* current and copied path parameters in that role */
    /* Positive: number of the moving floor that carries the actor.
     * Complement of a floor number: the actor hangs from its edge. */
    u32 held_floor;
    u16 draw_priority; /* active_actors is kept in this order */
    byte padEE[2];
    u32 relative_placement; /* +F0 inhibits the path step-zero snap */
    byte padF4[4];
    short spawn_slot; /* index of the launch counter to give back */
    u16 frame_pending; /* a new frame is selected but not uploaded */
    short red_scale, green_scale, blue_scale;
    short owned_texture; /* slot the actor keeps between frames */
    short crop_width; /* sprite columns drawn, 0 for all */
    byte pad106[2];
    Bounds local;
} Actor;

typedef struct Controller {
    struct Controller *next;
    byte pad4[4];
    Process entry;
    byte *sp, *saved; /* stack and frame slots for the context switch */
    int field14;
    byte pad18[0x610];
    long long field628, field630;
    u16 *input;
    Actor *opponent_actor;
    struct Controller *opponent;
    struct Controller *rope_partner;
    Actor *attachment, *second_attachment;
    Actor *companion; /* +650, paired frame and Eye effect */
    u16 health;
    u16 mana, field658;
    byte pad65A[2];
    /* Rope motion. The rope process keeps these in its own controller and
     * reaches the climber through rope_partner, and the other way round. */
    int rope_sway, rope_grip_x, rope_grip_y;
    int rope_distance, previous_rope_distance;
    int rope_direction_x, rope_direction_y;
    int sway_energy;
    byte *stream_start;
    /* +680 to +69C are locals of the running process. Each kind of process
     * gives them its own meaning, so they keep their offsets as names. */
    u32 field680;
    struct Controller *field684;
    int field688;
    struct Controller *field68C;
    byte pad690[4];
    u32 field694;
    int field698, field69C;
    struct Pickup *field6A0;
    u16 last_reacted_action, animation_period;
    u16 timer, action;
    short engage_blocked; /* another enemy of this class is the nearer one */
    short side_contact;
    short rope_attached, airborne_ticks;
    int floor_y, freeze_count;
    u16 trait_flags; /* standing abilities. config/contracts/pickups.tsv lists bits */
    u16 control_flags; /* bit 0: the player's controller. Others gate input */
    u16 field6C0;
    short strike_index;
    u16 incoming_action;
    u16 xp_tally;  /* local scaled awards, before the global XP minimum */
    short field6C8;
    u16 hit_streak, combo_hits; /* hits taken in a row, hits of the current combo */
    u16 field6CE;
    short difficulty_bias;
    short floor_index;
    short in_updraft; /* set each frame inside a Wind lifting current */
    byte pad6D6[2];
    u16 type;
    short wait_ticks;
    u16 request, field6DE;
    /* Inherited argument words. Non-actor processes can pass integers here. */
    Actor *actor;
    byte *stream;
    int companion_texture;
    int rope_cooldown;
    Process saved_entry;
    int arg0;
    struct Pickup *arg1;
    u32 args[8];
    u32 combo_event;
} Controller;

typedef char check_actor[sizeof(Actor) == 0x118 ? 1 : -1];
typedef char check_controller[sizeof(Controller) == 0x720 ? 1 : -1];
extern Controller *g_current_controller, *g_player_controller;
extern Actor *player_actor, *active_actors;
extern void actor_list_insert(Actor *, Actor **);
extern void actor_list_remove(Actor *, Actor **);
extern Actor *actor_from_selector(u32 *, int, byte *, int);
extern void install_action(Controller *, Process);
extern int actor_left_fixed(Actor *);
extern int actor_right_fixed(Actor *);
#endif
