/* Linux x86-64 experiment. The only input is a synthetic two-lane scenario.
 * These host objects are never serialized or cast onto guest memory. */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char byte;
typedef unsigned short u16;
typedef unsigned int u32;
typedef void (*Process)(void);
_Static_assert(CHAR_BIT == 8 && sizeof(int) == 4 && sizeof(short) == 2, "widths");
_Static_assert(sizeof(void *) == 8 && (-1 >> 8) == -1, "host model");

typedef struct {
    short dx;
    struct { struct { short width; } pair; } size;
} Bounds;

typedef struct Actor {
    struct Actor *next;
    Bounds *bounds;
    int x, y, z, body_height;
    short layer;
    u16 texture_copy, texture, palette, render;
    u32 flags, velocity_y, acceleration_y;
} Actor;

typedef struct {
    int x, y, z, layer, kind, parameter;
    void (*award)(int, int);
    int width, height;
    u32 selector;
    byte *presentation;
    int collected;
} Pickup;

typedef struct {
    Process entry;
    Actor *actor;
    byte *stream;
    Pickup *arg1;
    u16 *input;
    u16 timer, action, request;
    int arg0;
} Controller;

static u16 buttons;
static Bounds bounds = { .dx = 25, .size.pair.width = 50 };
static Actor hero = { .bounds = &bounds }, pool[2];
static Pickup pair[2];
static Controller player = { .actor = &hero, .input = &buttons };
static Controller owner = { .arg0 = 2, .arg1 = pair };
Controller *g_current_controller = &owner, *g_player_controller = &player;
Actor *player_actor = &hero, *active_actors, *free_actors;

static u32 bank[8] = {16, 20};
static byte card[8];
byte *pickup_resources = (byte *)&bank;
byte texture_error[1];
short pickup_full_sounds[11], g_stage_selector;
int stage_id, field_8009FBE4;
u32 script_bits;
int pickup_y_min = -0x6000, pickup_y_max = 0x6000;
u16 pickup_state;
int g_live_inventory[10], g_default_inventory_template[10];

static int step, created, textures, palettes;
static int members(Actor *p)
{
    int mask = 0, order = 0;
    for (; p; p = p->next) {
        int bit = p == pool ? 1 : p == pool + 1 ? 2 : 0;
        if (!bit || (mask & bit)) abort();
        mask |= bit;
        order = order * 10 + bit;
    }
    return order;
}

/* Fixed column order in tools/pickup_replay.py. Observe the live objects,
 * including the released actor slots. Nothing is read from a reference run. */
static void observe(const char *event, int a, int b, int c)
{
    printf("%s %d %d %d %d %d %d %d %d %d %d %d %d %d %u %u %u %d",
           event, step, a, b, c, pickup_state, player.action, player.request,
           pair[0].collected, pair[1].collected, members(active_actors),
           members(free_actors), !!(pool[0].flags & 32), !!(pool[1].flags & 32),
           pool[0].velocity_y, pool[1].velocity_y, script_bits, g_stage_selector);
    for (int i = 0; i < 10; i++) printf(" %d", g_live_inventory[i]);
    putchar('\n');
}

#define inventory_insert live_insert
#include "inventory.c"
#undef inventory_insert
int inventory_insert(int item)
{
    observe("insert", item, 0, 0);
    return live_insert(item);
}

void gameplay_sfx_wrapper(int a, int b, int c) { observe("sound", a, b, c); }

void actor_from_selector(u32 *p, int n, byte *base, int flags)
{
    if (created >= 2 || p != bank + created || base != pickup_resources ||
        n || flags != 1 || *p >= sizeof(bank)) abort();
    owner.actor = pool + created++;
}

void install_action(Controller *p, Process entry)
{
    if (p != &player || p->entry) abort();
    observe("install", 0, 0, 0);
    p->entry = entry;
}

#include "decisions.inc"

static int lane(Actor *a)
{
    if (a == pool) return 0;
    if (a == pool + 1) return 1;
    abort();
}

#define ADAPTER(name) static void call_##name(int kind, int index) { \
    observe(#name, lane(owner.actor), kind, index); \
    name(kind, index); \
}
ADAPTER(bridge_icon_award)
ADAPTER(wind_type8_award)
ADAPTER(temple_type8_award)

/* Two different pointers for a synthetic-only lookup check within Bridge. */
static void probe_a(int kind, int index)
{
    observe("pointer_A", 0, 0, 0);
    call_bridge_icon_award(kind, index);
}

static void probe_b(int kind, int index)
{
    observe("pointer_B", 0, 0, 0);
    call_bridge_icon_award(kind, index);
}

int texture_acquire(short w, short h)
{
    if (textures >= 2 || w != 32 || h != 32) abort();
    return 100 + textures++;
}

int palette_acquire(byte *p, short n, short z)
{
    if (palettes >= 2 || p != card + 4 || n != 256 || z) abort();
    return 200 + palettes++;
}

void texture_release(int id) { observe("texture", id - 100, 0, 0); }
void palette_release(short id) { observe("palette", id - 200, 0, 0); }
void wess_play_event(int id)
{
    if (id != 900 + stage_id) abort();
    observe("full", stage_id, 0, 0);
}

int actor_outside_padded_view(Actor *a) { observe("scan", lane(a), 0, 0); return 0; }
void animation_rate_init(u16 period) { if (period != 4) abort(); owner.timer = 1; }
void animation_rate_advance(void) {}
int animation_advance(byte *p) { (void)p; abort(); }
int debug_print_stub(byte *p) { (void)p; abort(); }
void pickup_action(void) { player.action = INTERACT; }

static void input(void)
{
    /* Fixed external schedule. The final contact probes the other lane. */
    static const int position[] = {-1,1,1,1,1,1,-1,1,1,-1,0,0,-1};
    int i = position[step];
    hero.x = i < 0 ? 0 : pair[i].x;
    hero.y = i < 0 ? 0 : pair[i].y;
    buttons = step == 1 && stage_id != 8 ? 0 : 2;
    if (step == 2)
        for (i = 0; i < 2; i++) pair[i].parameter &= ~HIDDEN;
}

void controller_wait(int ticks)
{
    if (ticks != 2 || created != 2) abort();
    observe("wait", ticks, 0, 0);
    if (++step == 13) exit(0);
    player.action = 0x303;
    if (player.entry) {
        if (player.entry != pickup_action || player.request != 0x16) abort();
        player.entry();
        player.entry = NULL;
    }
    input();
}

int main(int argc, char **argv)
{
    if (argc != 5) return 2;
    void (*callback)(int, int);
    int split = !strcmp(argv[1], "split");
    if (split || !strcmp(argv[1], "bridge")) { stage_id = 8; callback = call_bridge_icon_award; }
    else if (!strcmp(argv[1], "wind")) { stage_id = 1; callback = call_wind_type8_award; }
    else if (!strcmp(argv[1], "temple")) { stage_id = 0; callback = call_temple_type8_award; }
    else return 2;
    /* Arbitrary, separated synthetic coordinates. Neither lane is selected here. */
    if (!strcmp(argv[2], argv[3])) return 2;
    for (int i = 0; i < 2; i++) {
        const char *s = argv[2+i];
        if (strlen(s) != 1 || *s < '0' || *s > '2') return 2;
        pair[i] = (Pickup){ .x = (i + 1) * 0x20000, .y = (3 - i) * 0x8000, .layer = 3,
            .kind = stage_id == 8 ? 0 : 8, .award = split ? (i ? probe_b : probe_a) : callback,
            .parameter = (*s - '0') | (stage_id == 8 ? HIDDEN : 0),
            .width = 32, .height = 32, .selector = i, .presentation = card };
    }
    int used = !strcmp(argv[4], "8") ? 8 : !strcmp(argv[4], "9") ? 9 :
               !strcmp(argv[4], "10") ? 10 : -1;
    if (used < 0) return 2;
    for (int i = 0; i < 10; i++) g_live_inventory[i] = i < used ? 7 : -1;
    pickup_full_sounds[stage_id] = 900 + stage_id;
    player.action = 0x303;
    input();
    pickup_manager();
    return 3;
}
