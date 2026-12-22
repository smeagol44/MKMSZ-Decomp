#include "training.h"
#include "route.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <inttypes.h>

struct Training {
    FighterMedia media;
    SDL_Thread *thread;
    SDL_Semaphore *resume, *ready;
    PlayerInput input;
    PlayerPose previous, pose;
    bool stop, finished, replay, list;
    const char *error;
    unsigned names, decodes;
    uint32_t loaded;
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
    if (t->list) printf("%08" PRIX32 "  %-36s %u\n", addr, name, count);
}

static int SDLCALL worker(void *opaque)
{
    Training *t = opaque;
    t->error = player_run(&t->media, exchange, log_visit, t);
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
    return true;
}

Training *training_open(const char *path, bool replay, bool list)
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
    t->replay = replay;
    t->list = list;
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
            t->input.buttons = route_at((unsigned)clock->tick);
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
    if (t->replay && target == ROUTE_TICKS &&
        (t->pose.tick != ROUTE_TICKS || t->pose.digest != 0xf33831c0 ||
         t->pose.hits_tested != 72 || t->decodes != 289 || t->pose.contacts != 10 ||
         t->pose.x != -1102*256 || t->pose.y || t->pose.action != 0x303))
        return SDL_SetError("Player replay diverged");
    f->view = sim_view(clock, blend);
    double k = blend ? f->view.alpha : 1.0;
    f->view.x = (t->previous.x + (t->pose.x - t->previous.x)*k)/256.0;
    f->view.y = (t->previous.y + (t->pose.y - t->previous.y)*k)/256.0;
    f->temple = temple_view(t->media.temple, (int)f->view.x);
    if (!f->temple) return SDL_SetError("Empty or invalid Temple draw list");
    f->player = &t->pose;
    f->pixels = t->rgba;
    return true;
}

bool training_verify(const char *path)
{
    Training *t = training_open(path, true, true);
    if (!t) return false;
    Simulation clock;
    Frame frame = {0};
    sim_init(&clock);
    bool ok = true;
    unsigned smallest = QUAD_LIMIT, largest = 0;
    for (unsigned tick = 0; ok && tick <= ROUTE_TICKS; ++tick) {
        uint64_t ns = (tick * SECOND_NS + TICK_HZ-1) / TICK_HZ;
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
