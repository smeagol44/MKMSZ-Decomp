#include "player.h"
#include "globals.h"
#include <setjmp.h>
#include <string.h>

/* One session at a time. The dispatcher and the process stacks hand control
 * to each other. A nonlocal transfer never leaves the stack it starts on, so
 * each stack has a landing place of its own. */
static FighterMedia *media;
static Controller solo, history;
static Actor solo_actor;
static Bounds solo_bounds;
static PlayerPose pose;
static Exchange exchange_tick;
static void *client;
static jmp_buf host_landing, *landing;
static bool duel;
static StrikeProbe probe;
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
    longjmp(*landing, FAILED);
}

static void visit(unsigned i)
{
    if (!budget--) unsupported("no wait reached");
    ++counts[i];
    ++pose.calls;
}

/* Context transfer at action_exit. Unknown targets must never silently
 * re-enter the main process. */
static void pickup_action(void) { longjmp(*landing, RESTART); }
#define RESUME(entry) do { entry(); } while (0)
static void install_action(Controller *c, Process target)
{
    if (c != g_player_controller || target != pickup_action) unsupported("install");
    if (duel) process_install(c, target);
    else install = true;
}

static int animation_advance(byte *owner);
static void controller_wait(int ticks);
static void unpack_descriptor(Frame *frame, Actor *owner, u32 offset);
static u16 func_8002BADC(int attack, u16 flags);
static u16 checked_strike(int attack, u16 flags);
static u16 strike_query(int attack, u16 flags)
{
    ++pose.hits_tested;
    if (duel) {
        Controller *c = g_current_controller, *target = c->opponent;
        u16 hp = target->health;
        u16 result = checked_strike(attack, flags);
        if (probe) probe(pose.tick, attack, c, target, hp, result);
        return result;
    }
    return 0x4000; /* No target in the training lane. */
}
static int throw_find_target(Actor *a, int range) { (void)a; (void)range; return 0x4000; }
static signed char sfx_pan_from_view(void) { return 0; }
static void gameplay_sfx_wrapper(int id, int channel, int pan)
{
    (void)id; (void)channel; (void)pan;
    pose.sounds++;
}
#define sfx_play_panned gameplay_sfx_wrapper
#define sfx_play_kind_sound(a,b,c,d) gameplay_sfx_wrapper(a,b,c)
#define sfx_play_random_kind_sound(a,b,c,d,e) gameplay_sfx_wrapper(a,b,d)
#define sfx_play_random_sound(a,b,c,d) gameplay_sfx_wrapper(a,b,d)
#define controller_exit_current() unsupported("controller exit")
#define throw_action_process() unsupported("throw")
/* Return to the host sparring policy after a completed enemy action.
 * Stage-specific decision interrupts and reward bookkeeping are disabled. */
#define enemy_decide() pickup_action()
/* This lane never spawns attached actors. */
#define actor_remove_attachments() ((void)0)
#define enemy_poll_reactions() ((void)0)
#define wind_boss_take_off() unsupported("kind 8")
#define fighter_fall_and_recover() unsupported("fall")
#define fighter_defeat_process() unsupported("defeat")
/* No host work at these two unclassified pre/post-call sites. */
#define critical_enter_stub() ((void)0)
#define critical_leave_stub() ((void)0)
#define combo_run(v) unsupported("combo continuation")
#define boss_scripted_defeat() ((void)0)
#define monk_drop_weapon(a) unsupported("defeat")
#define grunt_drop_weapon(a) unsupported("defeat")
#define continue_panel_run() unsupported("defeat")
#define animation_step_back_two_frames(v) unsupported("attached")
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

static FighterMedia *bank(const Actor *owner)
{
    return owner == player_actor ? media : media->opponent;
}

static void unpack_descriptor(Frame *frame, Actor *owner, u32 offset)
{
    if ((offset & 3) || offset < 4 || offset > bank(owner)->size - 12)
        unsupported("descriptor offset");
    u32 *p = (u32 *)(owner->base + offset);
    frame->offset = p[0];
    frame->dimensions = p[1];
    frame->dx = p[2] >> 16;
    frame->dy = (u16)p[2];
    if (p[0] >= bank(owner)->size || p[-1]) unsupported("alternate texture");
}

static u32 word(void)
{
    Controller *c = g_current_controller;
    FighterMedia *m = bank(c->actor);
    ptrdiff_t off = c->stream - c->actor->base;
    if ((off & 3) || off < 0 || off > m->size-4) unsupported("cursor");
    c->stream += 4;
    return m->words[off/4];
}

/* 800304C0 remains assembly. Implement only the commands on the admitted
 * streams. Unsupported control transfers never become frame offsets. */
static int animation_advance(byte *owner)
{
    Actor *actor = g_current_controller->actor;
    if (owner != (byte *)actor) unsupported("animation owner");
    FighterMedia *m = bank(actor);
    for (int n = 0; n < 32; n++) {
        u32 token = word();
        int result = 0x4001;
        switch (token) {
        case 0: return 0x4002;
        case 1:
            token = word();
            if (token >= m->size) unsupported("stream jump");
            g_current_controller->stream = actor->base + token;
            continue;
        case 2: actor_flip_facing(owner); continue;
        case 5: token = word(); result = 0x8001; break;
        case 6:
            if (word()) unsupported("animation callback");
            continue;
        case 9: actor_flip_vertical(owner); continue;
        default: break;
        }
        if (token <= 16 || (token & 3) || token > m->size-8)
            unsupported("animation command");
        actor_render_descriptor_bind(actor, m->words + token/4);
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
    Controller *player = g_player_controller;
    Actor *actor = player->actor;
    Bounds *bounds = actor->bounds;
    pose.action = player->action;
    pose.timer = player->timer;
    pose.period = player->animation_period;
    pose.buttons = *player->input;
    pose.x = actor->x;
    pose.y = actor->y;
    pose.vx = (int)actor->velocity_x;
    pose.vy = (int)actor->velocity_y;
    pose.flipped = (actor->render & ACTOR_FLIP_X) != 0;
    pose.vertical = (actor->render & ACTOR_FLIP_Y) != 0;
    pose.dx = bounds->dx;
    pose.dy = bounds->dy;
    pose.width = actor->width;
    pose.height = actor->height;
    pose.image = (u32)(bounds->pixels - actor->base);
    pose.cursor = (u32)(player->stream - actor->base);
    pose.wait = (u16)wait;
    accumulate(pose.tick); accumulate(pose.action); accumulate(pose.buttons);
    accumulate(pose.x); accumulate(pose.y); accumulate(pose.vx); accumulate(pose.vy);
    accumulate(actor->render); accumulate(pose.image); accumulate(pose.cursor);
    accumulate(pose.timer); accumulate(pose.wait); accumulate(pose.request);
    accumulate(pose.hits_tested);
}

/* Host service for the straight, unrotated, flat lane. The actor update at
 * 80017F80 shifts the velocity before the transform. With identity rotation
 * its translation is three times that shifted component. 80024BA8 advances
 * gravity twice. Floor collision at 80025ED4 is outside this build. */
static void integrate(Controller *player)
{
    Actor *actor = player->actor;
    actor->previous_x = actor->x;
    actor->previous_y = actor->y;
    actor->x += 3 * ((int)actor->velocity_x >> 8);
    actor->y += 3 * ((int)actor->velocity_y >> 8);
    player->side_contact = 0;
    for (int i = 0; i < 2; i++)
        if (media->walls[i].width && actor_resolve_block_contact(&media->walls[i], actor, player))
            break;
    if (player->side_contact) ++pose.contacts;
    /* Keep the practice route inside floor 5, even above a short block. */
    if (actor->x < media->floor_min*256) actor->x = media->floor_min*256;
    if (actor->x > media->floor_max*256) actor->x = media->floor_max*256;
    player->floor_y = 0;
    if (actor->y > 0) actor->y = 0;
    actor->velocity_y += actor->acceleration_y * 2;
}

static void input(PlayerInput event)
{
    Controller *player = g_player_controller;
    *player->input = event.buttons;
    const u16 buttons[] = { KEY_HP, KEY_LP, KEY_BLOCK, KEY_HK, KEY_LK, KEY_TURN };
    for (unsigned i = 0; i < COUNT(buttons); i++) {
        if (!(event.pressed & buttons[i])) continue;
        g_current_controller = &history;
        input_handle_button_event(i == 5 ? 11 : i, player_press_ring, 0, 1);
        g_current_controller = player;
        if (install) {
            install = false;
            longjmp(*landing, RESTART);
        }
    }
}

static void controller_wait(int ticks)
{
    if (ticks < 1 || ticks > 240) unsupported("wait duration");
    if (duel) {
        process_wait(ticks);
        return;
    }
    for (; ticks; --ticks) {
        PlayerInput event = {0};
        snapshot(ticks);
        if (!exchange_tick(client, &pose, &event)) longjmp(*landing, STOP);
        budget = 2048;
        ++pose.tick;
        game_clock += 2;
        integrate(g_player_controller);
        input(event);
    }
}

static void map_bank(FighterMedia *m, int kind)
{
    field_8009F84C[kind] = m->idle_rate;
    field_8009F86C[kind] = m->forward;
    field_8009F8E4[kind] = m->backward;
    field_8009FB8C[kind] = m->sweep_ticks;
    strike_lists_by_kind[kind] = m->strikes;
    field_800A1150[kind] = m->close_punch;
}

static const char *prepare(FighterMedia *m, Exchange exchange, void *context)
{
    if (!m || !m->words || !exchange) return "missing player resources";
    media = m;
    client = context;
    exchange_tick = exchange;
    failure = NULL;
    install = false;
    memset(counts, 0, sizeof(counts));
    memset(player_press_ring, 0, sizeof(player_press_ring));
    player_press_ring[0] = 1;
    second_pad_buttons[1] = special_lock = 0;
    game_clock = last_jump_time = rapid_jump_count = 0;
    map_bank(m, KIND);
    second_fighter = NULL;
    second_fighter_actor = NULL;
    strike_was_blocked = 0;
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
    return NULL;
}

static void bind_fighter(Controller *c, Actor *a, Bounds *b, FighterMedia *m, int kind)
{
    *b = (Bounds){0};
    a->base = (byte *)m->words;
    a->kind = kind;
    a->body_height = m->standing_height;
    a->flags = ACTOR_SCRIPTED_ANIMATION;
    a->render = 0x40;
    a->bounds = b;
    c->actor = a;
    c->input = &second_pad_buttons[kind == KIND];
    c->health = 1;
}

static void report_calls(Visit report, void *context)
{
    if (report)
        for (unsigned i = 0; i < COUNT(symbols); ++i)
            if (counts[i]) report(context, symbols[i].address, symbols[i].name, counts[i]);
}

const char *player_run(FighterMedia *m, Exchange exchange, Visit report, void *context)
{
    const char *error = prepare(m, exchange, context);
    if (error) return error;
    duel = false;
    solo_actor = (Actor){0};
    solo = (Controller){.type = 1};
    bind_fighter(&solo, &solo_actor, &solo_bounds, m, KIND);
    player_actor = &solo_actor;
    controller_sentinel.next = &solo;
    g_current_controller = g_player_controller = &solo;

    /* Setjmp is the process restart boundary. Waits return normally unless
     * a new action is installed. No heap ownership on the suspended stack. */
    landing = &host_landing;
    switch (setjmp(host_landing)) {
    case 0:
        budget = 2048;
        random_seed(17, 31);
        animation_start_primary(0);
        break;
    case RESTART:
        break;
    case STOP:
    case FAILED:
        report_calls(report, context);
        return failure;
    }
    pose.request = solo.request;
    player_process();
    return "unexpected process return";
}

#include "encounter.inc"
