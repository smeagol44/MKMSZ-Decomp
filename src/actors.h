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
    byte pad4[12];
    u32 step, field14, phase;
    byte pad1C[16];
    int x, y, z;
    byte pad38[0x24];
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
    byte pad8E[2];
    u16 field90;
    byte pad92[6];
    byte *base;
    u16 texture_copy, palette;
    signed char channels[3][4];
    byte padAC[2];
    u16 fieldAE;
    byte padB0[0x28];
    int fieldD8;
    byte padDC[16];
    u16 fieldEC;
    byte padEE[12];
    u16 fieldFA;
    byte padFC[12];
    Bounds local;
} Actor;

typedef struct Controller {
    struct Controller *next;
    byte pad4[4];
    Process entry;
    byte *sp, *saved;
    int field14;
    byte pad18[0x610];
    long long field628, field630;
    u16 *input;
    byte pad63C[4];
    struct Controller *field640;
    byte pad644[0x60];
    u16 field6A4, field6A6;
    u16 timer, action;
    byte pad6AC[4];
    short field6B0, field6B2;
    int floor_y, field6B8;
    u16 field6BC;
    u16 field6BE;
    byte pad6C0[4];
    u16 field6C4;
    byte pad6C6[10];
    short field6D0;
    byte pad6D2[6];
    u16 type;
    short wait_ticks;
    u16 request, field6DE;
    Actor *actor;
    byte *stream;
    byte pad6E8[8];
    Process saved_entry;
    int arg0;
    struct Pickup *records;
    u32 args[8];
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
