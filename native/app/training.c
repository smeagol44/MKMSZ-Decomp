#include "training.h"
#include "route.h"
#include "platform.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <inttypes.h>

extern const StackOps sdl_stacks;

struct Training {
    FighterMedia media;
    SDL_Thread *thread;
    SDL_Semaphore *resume, *ready;
    PlayerInput input;
    PlayerPose previous, pose;
    bool stop, finished, replay, verify, duel;
    const char *error;
    unsigned names, decodes;
    uint32_t loaded, foe_loaded;
    uint32_t foe_pixels[MAX_SIDE * MAX_SIDE];
    uint32_t rgba[MAX_SIDE * MAX_SIDE];
};

/* One mailbox handoff per wait tick. The game thread never enters the
 * renderer. The main thread reads snapshots only between ready and resume. */
static bool exchange(void *opaque, const PlayerPose *pose, PlayerInput *input)
{
    Training *t = opaque;
    t->pose = *pose;
    SDL_SignalSemaphore(t->ready);
    SDL_WaitSemaphore(t->resume);
    if (t->stop) return false;
    *input = t->input;
    return true;
}

static void log_visit(void *opaque, uint32_t addr, const char *name, unsigned count)
{
    Training *t = opaque;
    ++t->names;
    if (t->replay || t->verify) printf("%08" PRIX32 "  %-36s %u\n", addr, name, count);
}

static int SDLCALL worker(void *opaque)
{
    Training *t = opaque;
    t->error = t->duel ? encounter_run(&t->media, &sdl_stacks, exchange, log_visit, t)
                       : player_run(&t->media, exchange, log_visit, t);
    t->finished = true;
    SDL_SignalSemaphore(t->ready);
    return t->error ? 1 : 0;
}

void training_close(Training *t)
{
    if (!t) return;
    if (t->thread) {
        if (!t->finished) {
            t->stop = true;
            SDL_SignalSemaphore(t->resume);
        }
        SDL_WaitThread(t->thread, NULL);
        temple_report(log_visit, t);
        if (t->decodes) log_visit(t, 0x80065e00, "decode_fighter_image_blocks", t->decodes);
        printf("resident=%u decoded=%u ticks=%u digest=%08" PRIx32 " strike_checks=%u contacts=%u\n",
               t->names, t->decodes, t->pose.tick, t->pose.digest, t->pose.hits_tested, t->pose.contacts);
        if (t->duel) {
            PlayerPose *p = &t->pose;
            printf("round=%u hp=%u/%u hits=%u/%u guards=%u/%u wins=%u/%u switches=%u retired_before_close=%u\n",
                   p->round,p->hp[0],p->hp[1],p->hits[0],p->hits[1],p->guards[0],p->guards[1],
                   p->wins[0],p->wins[1],p->switches,p->retirements);
        }
    }
    SDL_DestroySemaphore(t->resume);
    SDL_DestroySemaphore(t->ready);
    media_close(&t->media);
    SDL_free(t);
}

static bool receive(Training *t)
{
    SDL_WaitSemaphore(t->ready);
    if (t->finished) return SDL_SetError("Player stopped: %s", t->error ? t->error : "early exit");
    PlayerPose *p = &t->pose;
    if (p->image != t->loaded) {
        if (!media_frame(&t->media, p->image, p->width, p->height, t->rgba))
            return SDL_SetError("Invalid player image at tick %u", p->tick);
        t->loaded = p->image;
        ++t->decodes;
    }
    OpponentPose *o = &p->opponent;
    if (t->duel && o->image != t->foe_loaded) {
        if (!media_frame(t->media.opponent, o->image, o->width, o->height, t->foe_pixels))
            return SDL_SetError("Invalid opponent image at tick %u", p->tick);
        t->foe_loaded = o->image;
        ++t->decodes;
    }
    return true;
}

Training *training_open(const char *path, bool replay, bool verify, bool duel)
{
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    if (!io) return NULL;
    Training *t = SDL_calloc(1, sizeof(*t));
    uint8_t *rom = SDL_malloc(ROM_SIZE);
    bool valid = t && rom && SDL_GetIOSize(io) == ROM_SIZE &&
                 SDL_ReadIO(io, rom, ROM_SIZE) == ROM_SIZE && media_open(&t->media, rom, ROM_SIZE);
    SDL_CloseIO(io);
    SDL_free(rom);
    if (!valid) {
        training_close(t);
        SDL_SetError("Expected a clean 16 MiB MKMSZ USA Rev. 0 big-endian .z64 file");
        return NULL;
    }
    t->duel = duel;
    t->replay = replay;
    t->verify = verify;
    t->resume = SDL_CreateSemaphore(0);
    t->ready = SDL_CreateSemaphore(0);
    if (t->resume && t->ready) t->thread = SDL_CreateThread(worker, "player_process", t);
    if (!t->thread || !receive(t)) {
        training_close(t);
        return NULL;
    }
    t->previous = t->pose;
    return t;
}

static uint16_t controls(unsigned keys)
{
    return ((keys & LEFTWARD) ? KEY_LEFT : 0) | ((keys & RIGHTWARD) ? KEY_RIGHT : 0) |
           ((keys & UPWARD) ? KEY_UP : 0) | ((keys & DOWNWARD) ? KEY_DOWN : 0) |
           ((keys & RUN_BUTTON) ? KEY_RUN : 0) | ((keys & TURN_BUTTON) ? KEY_TURN : 0) |
           ((keys & BLOCK_BUTTON) ? KEY_BLOCK : 0) | ((keys & HIGH_PUNCH) ? KEY_HP : 0) |
           ((keys & LOW_PUNCH) ? KEY_LP : 0) | ((keys & HIGH_KICK) ? KEY_HK : 0) |
           ((keys & LOW_KICK) ? KEY_LK : 0);
}

uint64_t training_duration(void) { return ROUTE_TICKS * SECOND_NS / TICK_HZ; }

bool training_advance(Training *t, Simulation *clock, uint64_t now, bool blend, Frame *f)
{
    if (now < clock->now) return SDL_SetError("Clock moved backwards");
    clock->now = now;
    uint64_t target = complete_ticks(now);
    while (clock->tick < target) {
        t->previous = t->pose;
        if (t->replay) {
            t->input.buttons = (t->duel ? duel_at : route_at)((unsigned)clock->tick);
            t->input.pressed = t->input.buttons & ~t->pose.buttons;
        } else {
            unsigned pressed;
            t->input.buttons = controls(latch_inputs(clock, &pressed));
            t->input.pressed = controls(pressed);
        }
        SDL_SignalSemaphore(t->resume);
        if (!receive(t)) return false;
        ++clock->tick;
    }
    clock->digest = t->pose.digest;
    /* Private regression receipt for this version of the route, not a
     * claim of agreement with an emulated or physical console. */
    if (!t->duel && (t->replay || t->verify) && target == ROUTE_TICKS &&
        (t->pose.tick != ROUTE_TICKS || t->pose.digest != 0xf33831c0 ||
         t->pose.hits_tested != 72 || t->decodes != 289 || t->pose.contacts != 10 ||
         t->pose.x != -1102*256 || t->pose.y || t->pose.action != 0x303))
        return SDL_SetError("Player replay diverged");
    if (t->duel && (t->replay || t->verify) && target == ROUTE_TICKS) {
        const PlayerPose *p = &t->pose;
        if (p->tick != ROUTE_TICKS || p->digest != 0x6d82f43a || t->decodes != 446 ||
            p->hits_tested != 19 || p->hits[0] != 5 || p->hits[1] != 12 ||
            p->guards[0] != 1 || p->guards[1] != 1 || p->wins[0] != 1 || p->wins[1] != 1 ||
            p->round != 3 || p->retirements != 4 || p->processes != 2 ||
            p->references != 4 || p->switches != 1200)
            return SDL_SetError("Encounter replay diverged");
    }
    f->view = sim_view(clock, blend);
    if (t->pose.round != t->previous.round) f->view.cut = true;
    double k = blend && t->pose.round == t->previous.round ? f->view.alpha : 1.0;
    f->view.x = (t->previous.x + (t->pose.x - t->previous.x)*k)/256.0;
    f->view.y = (t->previous.y + (t->pose.y - t->previous.y)*k)/256.0;
    double camera = f->view.x;
    if (t->duel) {
        OpponentPose *a = &t->previous.opponent, *b = &t->pose.opponent;
        f->foe_x = (a->x + (b->x - a->x)*k)/256.0;
        f->foe_y = (a->y + (b->y - a->y)*k)/256.0;
        f->opponent_pixels = t->foe_pixels;
        camera = (camera + f->foe_x)/2;
    }
    f->temple = temple_view(t->media.temple, (int)camera);
    if (!f->temple) return SDL_SetError("Empty or invalid Temple draw list");
    f->player = &t->pose;
    f->pixels = t->rgba;
    return true;
}

/* The window replay submits the script directly at each wait. Verify the
 * same behavior through the live event path too. Deliberately specify the
 * expected physical bindings independently of the platform routing table.
 * The scripted pad uses the unbound ID, as in the Night Signal test. */
static bool route_edges(Devices *devices, Simulation *clock, unsigned tick, bool duel)
{
    static const struct { uint16_t bit; SDL_Scancode key; SDL_GamepadButton pad; } map[] = {
        {KEY_LEFT, SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT},
        {KEY_RIGHT, SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
        {KEY_UP, SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP},
        {KEY_DOWN, SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
        {KEY_TURN, SDL_SCANCODE_C, SDL_GAMEPAD_BUTTON_INVALID},
        {KEY_BLOCK, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
        {KEY_RUN, SDL_SCANCODE_LSHIFT, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
        {KEY_HP, SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_WEST},
        {KEY_LP, SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_SOUTH},
        {KEY_HK, SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_NORTH},
        {KEY_LK, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_EAST}
    };
    uint16_t (*route)(unsigned) = duel ? duel_at : route_at;
    uint16_t next = route(tick), previous = tick ? route(tick-1) : 0;
    for (size_t i = 0; i < SDL_arraysize(map); ++i) {
        if (!((next ^ previous) & map[i].bit)) continue;
        bool down = (next & map[i].bit) != 0;
        SDL_Event event = {0};
        event.common.timestamp = (tick * SECOND_NS + TICK_HZ-1) / TICK_HZ;
        if (map[i].bit == KEY_TURN) {
            event.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
            event.gaxis.axis = SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
            event.gaxis.value = down ? SDL_JOYSTICK_AXIS_MAX : 0;
        } else if (i % 2) {
            event.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
            event.gbutton.button = (Uint8)map[i].pad;
            event.gbutton.down = down;
        } else {
            event.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            event.key.scancode = map[i].key;
            event.key.down = down;
        }
        if (!route_input(devices, &event, clock)) return SDL_SetError("Player input rejected");
    }
    return true;
}

bool training_verify(const char *path, bool duel)
{
    Training *t = training_open(path, false, true, duel);
    if (!t) return false;
    Simulation clock;
    Frame frame = {0};
    sim_init(&clock);
    Devices devices = {0};
    devices.player = true;
    bool ok = true;
    unsigned smallest = QUAD_LIMIT, largest = 0;
    for (unsigned tick = 0; ok && tick <= ROUTE_TICKS; ++tick) {
        uint64_t ns = (tick * SECOND_NS + TICK_HZ-1) / TICK_HZ;
        if (tick && !route_edges(&devices, &clock, tick-1, duel)) { ok = false; break; }
        ok = training_advance(t, &clock, ns, false, &frame);
        if (!ok) break;
        unsigned quads = frame.temple->count;
        if (quads < smallest) smallest = quads;
        if (quads > largest) largest = quads;
    }
    if (ok) printf("Temple draw list ranges from %u to %u quads\n", smallest, largest);
    training_close(t);
    return ok;
}
