#include "engine.h"
#include "globals.h"
#include <setjmp.h>
#include <string.h>

/* One player process per executable. Only its owner thread accesses these
 * objects. All transfers unwind to the same C thread, never through C++. */
static FighterMedia *media;
static Controller player, history;
static Actor actor;
static Bounds bounds;
static PlayerPose pose;
static Exchange exchange_tick;
static void *client;
static jmp_buf dispatch;
static const char *failure;
static bool install;
static unsigned budget;

static const struct { u32 address; const char *name; } symbols[] = {
#include "symbols.inc"
};
#define COUNT(a) (sizeof(a) / sizeof((a)[0]))
static unsigned counts[COUNT(symbols)];
enum { RESTART = 1, STOP, FAILED };
static _Noreturn void unsupported(const char *reason)
{
    failure = reason;
    longjmp(dispatch, FAILED);
}

static void visit(unsigned i)
{
    if (!budget--) unsupported("no wait reached");
    ++counts[i];
    ++pose.calls;
}

/* Context transfer at action_exit. Unknown targets must never silently
 * re-enter the main process. No enemies, stage triggers or audio device. */
static void pickup_action(void) { longjmp(dispatch, RESTART); }
#define RESUME(entry) do { entry(); } while (0)
static void install_action(Controller *c, Process target)
{
    if (c != &player || target != pickup_action) unsupported("install");
    install = true;
}

static int animation_advance(byte *owner);
static void controller_wait(int ticks);
static void unpack_descriptor(Frame *frame, Actor *owner, u32 offset);
static u16 func_8002BA04(int attack, u16 flags)
{
    (void)attack;
    (void)flags;
    ++pose.hits_tested;
    return 0x4000; /* No target in the training lane. */
}
static int throw_find_target(Actor *a, int range) { (void)a; (void)range; return 0x4000; }
static signed char func_80064FA4(void) { return 0; }
static void gameplay_sfx_wrapper(int id, int channel, int pan)
{
    (void)id; (void)channel; (void)pan;
    pose.sounds++;
}
#define sfx_play_panned gameplay_sfx_wrapper
#define func_80064B00(a,b,c,d) gameplay_sfx_wrapper(a,b,c)
#define func_80064B98(a,b,c,d,e) gameplay_sfx_wrapper(a,b,d)
#define func_80064D08(a,b,c,d) gameplay_sfx_wrapper(a,b,d)
#define controller_exit_current() unsupported("controller exit")
#define throw_action_process() unsupported("throw")
#define enemy_decide() unsupported("enemy")
#define func_802F5A98() unsupported("kind 8")
#define fighter_fall_and_recover() unsupported("fall")
#define fighter_defeat_process() unsupported("defeat")
#define actor_face_opponent(a) unsupported("other actor")
#define func_80056A8C() unsupported("enemy reset")
#define func_800572C4(a) unsupported("defeat")
#define func_80057478(a) unsupported("defeat")
#define func_80035578() unsupported("defeat")
#define func_80035528(v) unsupported("attached")
#define player_kick_combo() unsupported("opponent kick")
#define player_punch_combo() unsupported("opponent punch")
#define animation_step_bounds_stream(a) unsupported("non-scripted actor")
#define animation_find_cursor_word(c,a,b,d) (unsupported("attachment"), -1)

static int field_802E722C;
#define FIXED(x) ((int)((u32)(x) << 8))
#include "resident.inc"

static Process move(u32 address)
{
    switch (address) {
#include "moves.inc"
    default: return NULL;
    }
}

static void unpack_descriptor(Frame *frame, Actor *owner, u32 offset)
{
    if ((offset & 3) || offset < 4 || offset > FIGHTER_SIZE - 12)
        unsupported("descriptor offset");
    u32 *p = (u32 *)(owner->base + offset);
    frame->offset = p[0];
    frame->dimensions = p[1];
    frame->dx = p[2] >> 16;
    frame->dy = (u16)p[2];
    if (p[0] >= FIGHTER_SIZE || p[-1]) unsupported("alternate texture");
}

static u32 word(void)
{
    ptrdiff_t off = player.stream - actor.base;
    if ((off & 3) || off < 0 || off > FIGHTER_SIZE-4) unsupported("cursor");
    player.stream += 4;
    return media->words[off/4];
}

/* 800304C0 remains assembly. Implement only the commands on the admitted
 * streams. Unsupported control transfers never become frame offsets. */
static int animation_advance(byte *owner)
{
    if (owner != (byte *)&actor) unsupported("animation owner");
    for (int n = 0; n < 32; n++) {
        u32 token = word();
        int result = 0x4001;
        switch (token) {
        case 0: return 0x4002;
        case 1:
            token = word();
            if (token >= FIGHTER_SIZE) unsupported("stream jump");
            player.stream = actor.base + token;
            continue;
        case 2: actor_flip_facing(owner); continue;
        case 5: token = word(); result = 0x8001; break;
        case 6:
            if (word()) unsupported("animation callback");
            continue;
        case 9: actor_flip_vertical(owner); continue;
        default: break;
        }
        if (token <= 16 || (token & 3) || token > FIGHTER_SIZE-8)
            unsupported("animation command");
        actor_render_descriptor_bind(&actor, media->words + token/4);
        return result;
    }
    unsupported("cyclic controls");
}

static void accumulate(u32 v)
{
    pose.digest = (pose.digest ^ v) * 16777619u;
}

static void snapshot(int wait)
{
    pose.action = player.action;
    pose.timer = player.timer;
    pose.period = player.field6A6;
    pose.buttons = *player.input;
    pose.x = actor.x;
    pose.y = actor.y;
    pose.vx = (int)actor.field14;
    pose.vy = (int)actor.phase;
    pose.flipped = (actor.render & ACTOR_FLIP_X) != 0;
    pose.vertical = (actor.render & ACTOR_FLIP_Y) != 0;
    pose.dx = bounds.dx;
    pose.dy = bounds.dy;
    pose.width = actor.width;
    pose.height = actor.height;
    pose.image = (u32)(bounds.pixels - actor.base);
    pose.cursor = (u32)(player.stream - actor.base);
    pose.wait = (u16)wait;
    accumulate(pose.tick); accumulate(pose.action); accumulate(pose.buttons);
    accumulate(pose.x); accumulate(pose.y); accumulate(pose.vx); accumulate(pose.vy);
    accumulate(actor.render); accumulate(pose.image); accumulate(pose.cursor);
    accumulate(pose.timer); accumulate(pose.wait); accumulate(pose.request);
    accumulate(pose.hits_tested);
}

/* Host service for the straight, unrotated, flat lane. The actor update at
 * 80017F80 shifts the velocity before the transform. With identity rotation
 * its translation is three times that shifted component. 80024BA8 advances
 * gravity twice. Floor collision at 80025ED4 is outside this build. */
static void integrate(void)
{
    actor.field38 = actor.x;
    actor.field3C = actor.y;
    actor.x += 3 * ((int)actor.field14 >> 8);
    actor.y += 3 * ((int)actor.phase >> 8);
    player.side_contact = 0;
    for (int i = 0; i < 2; i++)
        if (media->walls[i].width && actor_resolve_block_contact(&media->walls[i], &actor, &player))
            break;
    if (player.side_contact) ++pose.contacts;
    /* Keep the practice route inside floor 5, even above a short block. */
    if (actor.x < media->floor_min*256) actor.x = media->floor_min*256;
    if (actor.x > media->floor_max*256) actor.x = media->floor_max*256;
    player.floor_y = 0;
    if (actor.y > 0) actor.y = 0;
    actor.phase += actor.step * 2;
}

static void input(PlayerInput event)
{
    *player.input = event.buttons;
    const u16 buttons[] = { KEY_HP, KEY_LP, KEY_BLOCK, KEY_HK, KEY_LK, KEY_TURN };
    for (unsigned i = 0; i < COUNT(buttons); i++) {
        if (!(event.pressed & buttons[i])) continue;
        g_current_controller = &history;
        func_800155C0(i == 5 ? 11 : i, field_801AF3B0, 0, 1);
        g_current_controller = &player;
        if (install) {
            install = false;
            longjmp(dispatch, RESTART);
        }
    }
}

static void controller_wait(int ticks)
{
    if (ticks < 1 || ticks > 240) unsupported("wait duration");
    for (; ticks; --ticks) {
        PlayerInput event = {0};
        snapshot(ticks);
        if (!exchange_tick(client, &pose, &event)) longjmp(dispatch, STOP);
        budget = 2048;
        ++pose.tick;
        field_802C0CE8 += 2;
        integrate();
        input(event);
    }
}

const char *player_run(FighterMedia *m, Exchange exchange, Visit report, void *context)
{
    if (!m || !m->words || !exchange) return "missing player resources";
    media = m;
    client = context;
    exchange_tick = exchange;
    failure = NULL;
    install = false;
    memset(counts, 0, sizeof(counts));
    memset(field_801AF3B0, 0, sizeof(field_801AF3B0));
    field_801AF3B0[0] = 1;
    field_800BF2EC[1] = field_800BF308 = 0;
    field_802C0CE8 = field_800C1144 = field_802E824A = 0;
    field_8009F84C[KIND] = m->idle_rate;
    field_8009F86C[KIND] = m->forward;
    field_8009F8E4[KIND] = m->backward;
    field_8009FB8C[KIND] = m->sweep_ticks;
    field_800AF340[KIND] = m->strikes;
    for (int i = 0; i < 8; ++i)
        if (!(field_8009FB08[16+i] = move(m->moves[i]))) return "unresolved move address";
    for (int i = 0; i < 12; ++i) {
        field_8009AF94[2*i] = stamp_a[i];
        field_8009AF98[2*i] = stamp_b[i];
        field_800A09C4[i] = field_800A0CC4[i] = no_specials;
    }
    pose = (PlayerPose){0};
    pose.digest = 2166136261u;
    history = (Controller){0};
    bounds = (Bounds){0};
    actor = (Actor){0};
    actor.base = (byte *)m->words;
    actor.field78 = KIND;
    actor.fieldD8 = m->standing_height;
    actor.flags = ACTOR_SCRIPTED_ANIMATION;
    actor.render = 0x40;
    actor.bounds = &bounds;
    player_actor = &actor;
    player = (Controller){0};
    player.type = 1;
    player.actor = &actor;
    player.input = &field_800BF2EC[1];
    player.field654 = 1;
    controller_sentinel.next = &player;
    g_current_controller = g_player_controller = &player;

    /* Setjmp is the process restart boundary. Waits return normally unless
     * a new action is installed. No heap ownership on the suspended stack. */
    switch (setjmp(dispatch)) {
    case 0:
        budget = 2048;
        random_seed(17, 31);
        animation_start_primary(0);
        break;
    case RESTART:
        break;
    case STOP:
    case FAILED:
        if (report)
            for (unsigned i = 0; i < COUNT(symbols); ++i)
                if (counts[i]) report(context, symbols[i].address, symbols[i].name, counts[i]);
        return failure;
    }
    pose.request = player.request;
    player_process();
    return "unexpected process return";
}
