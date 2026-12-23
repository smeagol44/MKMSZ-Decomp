#include "play.h"
#include "music.h"
#include "platform.h"
#include <SDL3/SDL.h>
#include <inttypes.h>
#include <stdio.h>

struct Play {
    uint8_t *rom;
    Stage *stage;
    Visual *visual;
    Music *music;
    bool replay;
    unsigned retry, difficulty;
    unsigned exit_step, active_steps;
};

static bool begin(Play *p)
{
    visual_close(p->visual);
    p->visual = NULL;
    stage_close(p->stage);
    p->stage = stage_start(p->rom, ROM_SIZE, p->retry, p->difficulty);
    if (*stage_error(p->stage)) return SDL_SetError("%s", stage_error(p->stage));
    p->exit_step = 0;
    p->visual = visual_open(p->stage);
    return p->visual || SDL_SetError("Temple image preparation failed");
}

Play *play_open(const char *path, bool replay, bool muted, unsigned retry, unsigned difficulty)
{
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    if (!io) return NULL;
    Play *p = SDL_calloc(1, sizeof(*p));
    if (p) p->rom = SDL_malloc(ROM_SIZE);
    bool ok = p && p->rom && SDL_GetIOSize(io) == ROM_SIZE && SDL_ReadIO(io, p->rom, ROM_SIZE) == ROM_SIZE;
    SDL_CloseIO(io);
    if (!ok) SDL_SetError("Expected a clean 16 MiB MKMSZ USA Rev. 0 big-endian .z64 file");
    if (p) {
        p->retry = retry;
        p->difficulty = difficulty;
    }
    if (!ok || !begin(p)) {
        play_close(p);
        return NULL;
    }
    p->replay = replay;
    if (!muted) {
        p->music = music_open(p->rom, false);
        if (!p->music) SDL_Log("Audio disabled: %s", SDL_GetError());
    }
    return p;
}

void play_close(Play *p)
{
    if (!p) return;
    music_close(p->music);
    visual_close(p->visual);
    stage_close(p->stage);
    SDL_free(p->rom);
    SDL_free(p);
}

/* Sigma V logical actions, before the game's button configuration. These
 * differ from the Aurora II private route constants for LP, HK and LK. */
uint16_t play_buttons(unsigned keys)
{
    return ((keys & INVENTORY_BUTTON) ? 0x100 : 0) | ((keys & LEFTWARD) ? 0x8000 : 0) |
           ((keys & RIGHTWARD) ? 0x2000 : 0) | ((keys & UPWARD) ? 0x1000 : 0) |
           ((keys & DOWNWARD) ? 0x4000 : 0) | ((keys & RUN_BUTTON) ? 4 : 0) | ((keys & TURN_BUTTON) ? 1 : 0) |
           ((keys & BLOCK_BUTTON) ? 8 : 0) | ((keys & USE_BUTTON) ? 2 : 0) | ((keys & HIGH_PUNCH) ? 16 : 0) |
           ((keys & LOW_PUNCH) ? 128 : 0) | ((keys & HIGH_KICK) ? 32 : 0) | ((keys & LOW_KICK) ? 64 : 0);
}

/* Same ordered scalar stream as tests/temple_run.py, independent of layout. */
static uint32_t digest(uint32_t h, const StageState *v)
{
    const int values[] = {(int)v->step,     v->selector,   v->lock,          v->gates,      v->finish,
                          v->lives,         v->stage,      v->player.action, v->player.x,   v->player.y,
                          v->player.health, v->columns[0], v->columns[1],    v->columns[2], v->columns[3]};
    for (unsigned i = 0; i < SDL_arraysize(values); i++)
        h = (h ^ (uint32_t)values[i]) * 16777619u;
    for (int i = 0; i < v->enemy_count; i++) {
        FighterState e = v->enemies[i];
        const int enemy[] = {e.slot, e.kind, e.x, e.y, e.health, e.action};
        for (unsigned j = 0; j < SDL_arraysize(enemy); j++)
            h = (h ^ (uint32_t)enemy[j]) * 16777619u;
    }
    return h;
}

bool play_advance(Play *p, Simulation *clock, uint64_t now, bool blend, Frame *f)
{
    clock->now = now;
    uint64_t target = complete_ticks(now);
    while (clock->tick < target) {
        unsigned pressed = 0;
        unsigned held = p->replay ? 0 : latch_inputs(clock, &pressed);
        uint16_t buttons = p->replay ? stage_pad((unsigned)clock->tick) : play_buttons(held | pressed);
        ++clock->tick;
        if ((pressed & RESTART_BUTTON) || (p->exit_step && (pressed & LOW_PUNCH))) {
            if (!begin(p)) return false;
            clock->digest = 2166136261u;
        }
        if (p->exit_step && !p->replay) continue;
        /* The audio device can already be pulling silence during window
         * and pipeline creation. Anchor deadlines to the first simulation
         * step, including the first step after an explicit restart. */
        if (!stage_state(p->stage)->step && !music_start(p->music, p->stage)) return false;
        if (!stage_step(p->stage, buttons) || !visual_sample(p->visual, p->stage))
            return SDL_SetError("%s", stage_error(p->stage));
        const StageState *v = stage_state(p->stage);
        if (!music_check(p->music, v->step)) return false;
        if (v->stage && !p->exit_step) p->exit_step = v->step;
        if (v->player.action) ++p->active_steps;
        clock->digest = digest(clock->digest, v);
    }
    f->view = sim_view(clock, blend);
    f->stage = visual_present(p->visual, blend ? f->view.alpha : 1);
    f->view.cut = f->stage->cut;
    f->temple = f->stage->scene;
    if (p->replay && target == TAPE_LENGTH) {
        printf("C entries=%06x calls=%u\n", f->stage->state->entries, f->stage->state->projected);
        printf("temple ticks=%u exit=%u active=%u decoded=%u missed=%u digest=%08" PRIx32 "\n",
               f->stage->state->step, p->exit_step, p->active_steps, f->stage->decoded, f->stage->misses,
               clock->digest);
        if (p->exit_step != STAGE_EXIT || clock->digest != 0xb1087c80u || f->stage->misses)
            return SDL_SetError("Temple replay diverged");
    }
    return true;
}

/* Exercise both live binding paths against the entire held-input stream.
 * The virtual events don't require a window or a physical device. */
static bool check_bindings(bool controller)
{
    static const struct {
        uint16_t mask;
        SDL_Scancode key;
        SDL_GamepadButton button;
    } pairs[] = {{0x8000, SDL_SCANCODE_LEFT, SDL_GAMEPAD_BUTTON_DPAD_LEFT},
                 {0x2000, SDL_SCANCODE_RIGHT, SDL_GAMEPAD_BUTTON_DPAD_RIGHT},
                 {0x1000, SDL_SCANCODE_UP, SDL_GAMEPAD_BUTTON_DPAD_UP},
                 {0x4000, SDL_SCANCODE_DOWN, SDL_GAMEPAD_BUTTON_DPAD_DOWN},
                 {16, SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_WEST},
                 {128, SDL_SCANCODE_Z, SDL_GAMEPAD_BUTTON_SOUTH},
                 {32, SDL_SCANCODE_S, SDL_GAMEPAD_BUTTON_NORTH},
                 {64, SDL_SCANCODE_X, SDL_GAMEPAD_BUTTON_EAST},
                 {1, SDL_SCANCODE_C, SDL_GAMEPAD_BUTTON_RIGHT_STICK},
                 {2, SDL_SCANCODE_D, SDL_GAMEPAD_BUTTON_LEFT_STICK},
                 {4, SDL_SCANCODE_LSHIFT, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER},
                 {8, SDL_SCANCODE_SPACE, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER},
                 {256, SDL_SCANCODE_I, SDL_GAMEPAD_BUTTON_BACK}};
    Devices device = {0};
    device.player = true;
    Simulation sim;
    sim_init(&sim);
    uint16_t previous = 0;
    for (unsigned i = 0; i < TAPE_LENGTH + 2; i++) {
        uint16_t pad = i == TAPE_LENGTH ? 0x100 : stage_pad(i);
        for (unsigned j = 0; j < SDL_arraysize(pairs); j++) {
            if (!((pad ^ previous) & pairs[j].mask)) continue;
            SDL_Event e = {0};
            bool down = (pad & pairs[j].mask) != 0;
            if (controller) {
                e.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
                e.gbutton.down = down;
                e.gbutton.button = (uint8_t)pairs[j].button;
            } else {
                e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
                e.key.down = down;
                e.key.scancode = pairs[j].key;
            }
            e.common.timestamp = (i * SECOND_NS + TICK_HZ - 1) / TICK_HZ;
            if (!route_input(&device, &e, &sim)) return false;
        }
        unsigned pressed;
        unsigned held = latch_inputs(&sim, &pressed);
        if (play_buttons(held | pressed) != pad || sim.late) return false;
        previous = pad;
        ++sim.tick;
    }
    return true;
}

bool play_verify(const char *path)
{
    if (!check_bindings(false) || !check_bindings(true)) return SDL_SetError("Temple input mapping mismatch");
    Play *p = play_open(path, true, true, 0, 2);
    if (!p) return false;
    p->music = music_open(p->rom, true);
    if (!p->music) {
        play_close(p);
        return false;
    }
    Simulation clock;
    sim_init(&clock);
    Frame frame = {0};
    bool ok = true;
    for (uint64_t tick = 1; ok && tick <= TAPE_LENGTH; tick++) {
        ok = play_advance(p, &clock, (tick * SECOND_NS + TICK_HZ - 1) / TICK_HZ, true, &frame);
        if (ok && frame.stage->state->player.action && !frame.temple)
            ok = SDL_SetError("No Temple geometry at step %u", (unsigned)tick);
    }
    play_close(p);
    return ok;
}
