#ifndef MKMSZ_ACTORS_H
#define MKMSZ_ACTORS_H
/* Partial views of the N64 fields accessed here. Array sizes are hexadecimal
 * offsets from the preceding field end. The pool clears and copies 0x118 bytes. */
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
    struct Controller *field4;
    short draw_kind;
    byte padA[2];
    int sprite_y; /* floor sample for secondary sprite translation */
    u32 step, field14, phase; /* +14 is live X velocity in motion paths */
    byte pad1C[16];
    int x, y, z;
    int field38, field3C, field40; /* saved X/Y/Z before integration */
    byte pad44[8];
    short field4C;
    byte pad4E[2];
    int field50, field54;
    u32 saved_velocity_x;  /* separation reads signed bits, steering wraps */
    short layer;
    byte pad5E[6];
    u32 flags;
    u16 texture;
    u16 field6A, field6C, width, height;
    u16 tag;
    u32 *descriptor;
    u16 field78, field7A;
    Bounds *bounds;
    u16 field80, field82;
    u32 dimensions;
    u32 scale;
    u16 render;
    u16 field8E;
    u16 field90;
    byte pad92[2];
    byte *frame_pixels;
    byte *base;
    u16 texture_copy, palette;
    signed char channels[3][4];
    short fieldAC;
    u16 fieldAE;
    short fieldB0;
    byte padB2[0x26];
    int fieldD8;
    struct Pickup *fieldDC; /* one-based path number during spline motion */
    u32 fieldE0, fieldE4; /* current and copied path parameters in that role */
    u32 fieldE8;
    u16 fieldEC;
    byte padEE[2];
    u32 relative_placement; /* +F0 inhibits the path step-zero snap */
    byte padF4[4];
    short fieldF8;
    u16 fieldFA;
    short fieldFC, fieldFE, field100;
    short texture102;
    short field104;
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
    Actor *field63C;
    struct Controller *field640;
    struct Controller *field644;
    Actor *field648, *field64C;
    Actor *companion; /* +650, paired frame and Eye effect */
    u16 field654;
    u16 field656, field658;
    byte pad65A[2];
    int field65C, field660, field664;
    int field668, field66C;
    int field670, field674;
    int field678;
    byte *field67C;
    u32 field680;
    struct Controller *field684;
    int field688;
    struct Controller *field68C;
    byte pad690[4];
    u32 field694;
    int field698, field69C;
    struct Pickup *field6A0;
    u16 field6A4, field6A6;
    u16 timer, action;
    short field6AC;
    short side_contact;
    short field6B0, field6B2;
    int floor_y, field6B8;
    u16 field6BC;
    u16 field6BE;
    u16 field6C0;
    short field6C2;
    u16 field6C4;
    u16 xp_tally;  /* local scaled awards, before the global XP minimum */
    short field6C8;
    u16 field6CA, field6CC;
    u16 field6CE;
    short field6D0;
    short field6D2;
    short field6D4;
    byte pad6D6[2];
    u16 type;
    short wait_ticks;
    u16 request, field6DE;
    /* Inherited argument words. Non-actor processes can pass integers here. */
    Actor *actor;
    byte *stream;
    int companion_texture;
    int field6EC;
    Process saved_entry;
    int arg0;
    struct Pickup *records;
    u32 args[8];
    u32 field71C;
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
