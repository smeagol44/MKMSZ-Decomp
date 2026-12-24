/* Included once by player.c, alongside the private projected functions.
 * Two suspended C stacks, one owner at a time. No controller, stack local
 * or pointer into a bank escapes into a presentation snapshot. */
typedef struct {
    Controller *controller;
    Bounds bounds;
    Coroutine *stack;
    jmp_buf landing;
    bool reacting, blocked;
} Fighter;
static struct {
    Fighter side[2];
    Actor *draw;
    int palettes[2];
    bool stopping;
    unsigned pattern;
} arena;

static int side_of(const Controller *c)
{
    return c == g_player_controller ? 0 : 1;
}

/* Flat, zero-yaw specialization of the spans in the 8002BADC study.
 * Shared vertical origin (-216) cancels. Keep the two local truncations
 * before doubling. An inclusive rectangle is an explicit host policy at
 * the edges, where the target hull can depend on prior stack contents. */
typedef struct { int x, y, w, h; } Rect;

static bool samples(Rect a, Rect b)
{
    int x = a.x - b.x, y = a.y - b.y;
    return (((unsigned)x <= (unsigned)b.w || (unsigned)(x+a.w) <= (unsigned)b.w) &&
            ((unsigned)y <= (unsigned)b.h || (unsigned)(y+a.h) <= (unsigned)b.h)) ||
           ((unsigned)(x+a.w/2) <= (unsigned)b.w && (unsigned)(y+a.h/2) <= (unsigned)b.h);
}

static bool intersects(Actor *a, Actor *b, const Strike *s)
{
    int bx = b->x >> 8, by = b->y >> 8;
    ContactPointYX lo = {actor_top_pixels(b), actor_left_pixels(b)};
    ContactPointYX hi = {actor_bottom_pixels(b), actor_right_pixels(b)};
    int width = hi.x - lo.x;
    if (!b->kind) width *= 2;
    contact_inset_horizontal(&lo, &hi, (short)width, s->flags);
    int x = a->render & ACTOR_FLIP_X ? -s->x : s->x - s->w;
    Rect blow = {(a->x >> 8) + 2*(x*90/100), (a->y >> 8) + 2*(s->y*94/100),
                 2*(s->w*90/100), 2*(s->h*94/100)};
    Rect body = {2*(int)lo.x - bx, 2*(int)lo.y - by,
                 2*(int)(hi.x-lo.x), 2*(int)(hi.y-lo.y)};
    if (a == player_actor) {
        int dx = blow.x + blow.w/2 - body.x - body.w/2;
        int dy = blow.y + blow.h/2 - body.y - body.h/2;
        int radius = blow.w/4 + body.w/4;
        if (dx*dx + dy*dy < radius*radius) return true;
    }
    return samples(blow, body) || samples(body, blow);
}

static void reaction(void);
static u16 func_8002BADC(int attack, u16 flags)
{
    Controller *c = g_current_controller;
    int side = side_of(c), victim = 1-side;
    Fighter *f = &arena.side[victim];
    Controller *other = f->controller;
    Actor *a = c->actor, *b = other->actor;
    const FighterMedia *m = bank(a);
    const Strike *s = NULL;
    for (int i = 0; i < 16; ++i)
        if (m->strikes[i] == attack) { s = &m->records[i]; break; }
    if (!s) unsupported("unbound strike");
    strike_was_blocked = 0;
    if (!c->health || !other->health || (b->flags & 0x100) ||
        (a->render & ACTOR_FLIP_X ? b->x > a->x : b->x < a->x) ||
        (side && s->reaction == 6 && other->action == 0x302) ||
        !intersects(a, b, s)) return 0x4000;
    if (flags == 1) return 0x8000;
    actor_set_input_map(b, input_map_empty);
    other->incoming_action = c->action;
    short low;
    int guard = side ? strike_test_input_block(&low, s->flags)
                     : strike_test_action_block(other, &low, s->flags);
    f->blocked = guard == 0x8000 && (!side || (s->damage & 255) < other->health);
    u16 damage = f->blocked ? (s->damage & 255) : s->damage >> 8;
    strike_was_blocked = f->blocked;
    controller_apply_damage(other, &damage);
    if (!side) award_scaled_experience(other, f->blocked ? s->xp & 255 : s->xp >> 8);
    if (f->blocked) ++pose.guards[victim];
    else ++pose.hits[side];
    pose.impact[victim] = 8;
    pose.guarded[victim] = f->blocked;
    f->reacting = true;
    other->request = 0;
    if (f->blocked) process_install(other, reaction);
    else actor_install_reaction(reaction, other);
    return 0x8000;
}

/* Practice responses. These use the corresponding bank streams and motion
 * helpers, without claiming the original reaction table or airborne AI. */
static void reaction(void)
{
    Controller *c = g_current_controller;
    Fighter *f = &arena.side[side_of(c)];
    Actor *a = c->actor;
    c->on_tick = NULL;
    reaction_begin_facing_opponent();
    if (f->blocked) {
        ++c->hit_streak;
        c->combo_hits = 0;
    }
    if (!c->health) {
        /* Close the victim's contact window for the knockout hold. A
         * second strike in a multi-hit sequence can still reach this actor. */
        a->flags |= 0x100;
        c->action = 0x502;
        actor_set_velocity_from_opponent(c, a, 0x30000);
        animation_play_primary(2, 31);
        actor_clear_motion(a);
        a->y = 0;
        for (;;) controller_wait(1);
    }
    c->action = f->blocked ? 0x700 : 0x503;
    actor_set_velocity_from_opponent(c, a, f->blocked ? 0x2b333 : 0x1cccc);
    if (f->blocked) {
        animation_start_primary(12);
        controller_wait(5);
    } else {
        animation_play_primary(2, 28);
    }
    actor_clear_motion(a);
    if (a->y < 0 || c->airborne_ticks) {
        /* An interrupted airborne process never reaches its own landing
         * tail. Complete that transition on the replacement stack. */
        a->acceleration_y = 0x7851;
        animation_select_stream(0, 30);
        animation_rate_init(5);
        fighter_fall_to_floor(a);
    }
    f->reacting = false;
    combo_finish();
    c->request = 1;
    pickup_action();
}

static int separation(void)
{
    int distance = (player_actor->x - second_fighter_actor->x) >> 8;
    return distance < 0 ? -distance : distance;
}

static Process near_action(u32 address)
{
    switch (address) {
#include "choices.inc"
    default: return NULL;
    }
}

/* Host pacing and guard frequency. Let the stock approach loop measure
 * range, then use the kind-0 near table and one-based random selector. */
static void spar(void)
{
    Controller *c = g_current_controller;
    Actor *a = c->actor;
    for (;;) {
        actor_clear_motion(a);
        combo_finish();
        enemy_turn_to_player();
        c->action = 0x303;
        animation_select_stream(0, 0);
        animation_rate_init(field_8009F84C[0]);
        for (int i = 0; i < 12; ++i) {
            animation_rate_advance();
            controller_wait(1);
        }
        if (!g_player_controller->health) continue;
        if (separation() > 106) {
            u16 count = 120;
            enemy_advance_until_near(&count, 107);
            if (separation() > 115) continue;
        }
        actor_face_opponent(a);
        if (++arena.pattern % 3 == 0) {
            fighter_enter_block();
            controller_wait(14);
        } else {
            enemy_run_random_action(&near_actions);
        }
    }
}

static OpenStack open_stack;
static Coroutine *own_stack(void (*entry)(void *), void *argument)
{
    return coroutine_open(512 << 10, entry, argument);
}

static void transfer(Controller *c, bool yielding)
{
    Fighter *f = &arena.side[side_of(c)];
    if (c != f->controller) unsupported("unknown controller");
    if (yielding) {
        coroutine_yield(f->stack);
        if (arena.stopping) longjmp(*landing, STOP);
        if (c->fresh) longjmp(*landing, RESTART);
    } else {
        ++pose.switches;
        budget = 2048;
        landing = &f->landing;
        coroutine_resume(f->stack);
        landing = &host_landing;
        if (failure) longjmp(*landing, FAILED);
    }
}

static void run_stack(void *opaque)
{
    Fighter *f = opaque;
    if (arena.stopping) return;
    switch (setjmp(f->landing)) {
    case STOP:
    case FAILED:
        return;
    case 0:
        animation_start_primary(0);
        break;
    case RESTART:
        break;
    }
    Controller *c = f->controller;
    Process entry = c->fresh ? c->entry : (c == g_player_controller ? player_process : spar);
    c->fresh = false;
    if (c == g_player_controller) pose.request = c->request;
    entry();
    unsupported("process returned");
}

static void retire(void)
{
    arena.stopping = true;
    for (int i = 1; i >= 0; --i) {
        Fighter *f = &arena.side[i];
        landing = &f->landing;
        coroutine_close(f->stack);
        f->stack = NULL;
    }
    landing = &host_landing;
    g_current_controller = &controller_sentinel;
    for (int i = 1; i >= 0; --i) {
        Controller *c = arena.side[i].controller;
        if (!c) continue;
        if (c->actor) {
            if (c->actor->palette) release_palette(c->actor->palette);
            actor_list_remove(c->actor, &arena.draw);
        }
        controller_remove(c);
        /* Clear private scratch while preserving the returned free link. */
        *c = (Controller){.next = c->next};
        arena.side[i].controller = NULL;
        ++pose.retirements;
    }
    g_player_controller = second_fighter = NULL;
    player_actor = second_fighter_actor = NULL;
}

static void spawn(void)
{
    arena.stopping = false;
    arena.pattern = 0;
    ++pose.round;
    history = (Controller){0};
    memset(field_802C198A, 0, sizeof(field_802C198A));
    memset(field_80111C60, 0, sizeof(field_80111C60));
    second_pad_buttons[0] = second_pad_buttons[1] = special_lock = strike_was_blocked = 0;
    memset(player_press_ring, 0, sizeof(player_press_ring));
    player_press_ring[0] = 1;
    memset(arena.side, 0, sizeof(arena.side));
    g_current_controller = &controller_sentinel;
    for (int i = 0; i < 2; ++i) {
        Fighter *f = &arena.side[i];
        Controller *c = controller_clone_alloc(1+i, i ? spar : player_process);
        if (!c) unsupported("controller pool");
        f->controller = c;
        /* Clone inherits the parent's stream and actor. Never retire that
         * borrowed actor if the independent allocation fails. */
        c->actor = actor_alloc();
        if (!c->actor) unsupported("actor pool");
        bind_fighter(c, c->actor, &f->bounds, i ? media->opponent : media, i ? 0 : KIND);
        int selector = retain_palette(i ? media->opponent : media);
        if (selector < 0) unsupported("palette pool");
        c->actor->palette = (u16)selector;
        if (selector != arena.palettes[i]) unsupported("palette ownership");
        c->actor->x = (i ? 155 : -155)*256;
        if (i) c->actor->render |= ACTOR_FLIP_X;
        c->health = ROUND_HP;
        c->control_flags = c->action = c->trait_flags = c->combo_hits = 0;
        c->floor_y = 0;
        actor_list_insert(c->actor, &arena.draw);
        g_current_controller = c;
        f->stack = open_stack(run_stack, f);
        if (!f->stack) unsupported("stack allocation");
        pose.impact[i] = 0;
    }
    g_player_controller = arena.side[0].controller;
    second_fighter = arena.side[1].controller;
    player_actor = g_player_controller->actor;
    second_fighter_actor = second_fighter->actor;
    g_player_controller->opponent = second_fighter;
    second_fighter->opponent = g_player_controller;
    g_player_controller->opponent_actor = second_fighter_actor;
    second_fighter->opponent_actor = player_actor;
}

/* Grounded bodies share a lane. Allow jumping through, stop overlap on
 * landing and keep both actors within the same camera span. */
static void constrain(void)
{
    Actor *a = player_actor, *b = second_fighter_actor;
    if (a->x > b->x) { Actor *tmp = a; a = b; b = tmp; }
    int gap = b->x - a->x;
    if (gap > 720*256) player_actor->x = second_fighter_actor->x + (a == player_actor ? -720 : 720)*256;
    if (a->y < -130*256 || b->y < -130*256 || gap >= 74*256) return;
    int left = (a->x + b->x - 74*256)/2;
    if (left < media->floor_min*256) left = media->floor_min*256;
    if (left > (media->floor_max-74)*256) left = (media->floor_max-74)*256;
    a->x = left;
    b->x = left + 74*256;
}

static void observe(void)
{
    Controller *c = second_fighter;
    Actor *a = c->actor;
    Bounds *b = a->bounds;
    snapshot(g_player_controller->wait_ticks);
    pose.processes = controller_count;
    pose.references = palette_refs();
    pose.xp = player_experience;
    accumulate(pose.xp); accumulate(pose.tier); accumulate(pose.chain);
    pose.opponent = (OpponentPose){
        a->x, a->y, b->dx, b->dy, a->width, a->height, (u32)(b->pixels-a->base),
        c->action, c->wait_ticks, (a->render & ACTOR_FLIP_X) != 0, (a->render & ACTOR_FLIP_Y) != 0
    };
    for (int i = 0; i < 2; ++i) {
        pose.hp[i] = arena.side[i].controller->health;
        accumulate(pose.hp[i]); accumulate(pose.hits[i]); accumulate(pose.guards[i]);
    }
    accumulate(pose.round); accumulate(pose.round_delay); accumulate(pose.switches);
    accumulate(a->x); accumulate(a->y); accumulate(a->render);
    accumulate(c->action); accumulate(c->wait_ticks); accumulate(pose.opponent.image);
}

const char *observe_encounter(FighterMedia *m, OpenStack open, Exchange exchange,
                              Visit report, void *context, StrikeProbe check)
{
    if (!m || !m->opponent || !m->opponent->words) return "missing opponent";
    const char *error = prepare(m, exchange, context);
    if (error) return error;
    near_actions.count = 4;
    for (int i = 0; i < 4; ++i)
        if (!(near_actions.entry[i+1] = near_action(m->opponent->near_actions[i])))
            return "unresolved opponent action";
    probe = check;
    duel = true;
    open_stack = open ? open : own_stack;
    map_bank(m->opponent, 0);
    player_experience = 0;
    field_800A63FC[0] = m->xp_cap;
    field_8009F7C0[0] = m->opponent->xp_scale;
    memset(&arena, 0, sizeof(arena));
    process_init(transfer);
    /* Two session references keep the banks resident across rounds. Each
     * actor borrows another reference for exactly its own lifetime. */
    landing = &host_landing;
    if (!setjmp(host_landing)) {
        arena.palettes[0] = retain_palette(m);
        arena.palettes[1] = retain_palette(m->opponent);
        if (arena.palettes[0] < 0 || arena.palettes[1] < 0) unsupported("session palettes");
        budget = 2048;
        random_seed(17, 31);
        spawn();
        for (;;) {
            controller_dispatch();
            if (!pose.round_delay && (!g_player_controller->health || !second_fighter->health)) {
                ++pose.wins[g_player_controller->health ? 0 : 1];
                pose.round_delay = 52;
            }
            observe();
            PlayerInput event = {0};
            if (!exchange(client, &pose, &event)) break;
            budget = 2048;
            ++pose.tick;
            game_clock += 2;
            if (pose.round_delay && !--pose.round_delay) {
                retire();
                if (controller_count || arena.draw || palette_refs() != 2) { failure = "live round resources"; break; }
                spawn();
                continue;
            }
            for (int i = 0; i < 2; ++i) {
                if (pose.impact[i]) --pose.impact[i];
                integrate(arena.side[i].controller);
            }
            constrain();
            if (!pose.round_delay && !arena.side[0].reacting) input(event);
            else *g_player_controller->input = event.buttons;
        }
    }
    retire();
    for (int i = 0; i < 2; ++i)
        if (arena.palettes[i] > 0) release_palette(arena.palettes[i]);
    m->bound_colors = m->opponent->bound_colors = NULL;
    if (!failure && (controller_count || arena.draw || palette_refs())) failure = "leaked encounter resources";
    report_calls(report, context);
    if (report) process_report(report, context);
    probe = NULL;
    duel = false;
    return failure;
}

const char *encounter_run(FighterMedia *m, Exchange exchange, Visit report, void *context)
{
    return observe_encounter(m, NULL, exchange, report, context, NULL);
}
