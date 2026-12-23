#include "play.h"
#include "music.h"
#include <SDL3/SDL.h>
#include <inttypes.h>
#include <stdio.h>

struct Play {
    uint8_t *rom;
    Stage *stage;
    Visual *visual;
    Music *music;
    bool replay;
    unsigned exit_step, active_steps;
};

static bool begin(Play *p)
{
    visual_close(p->visual);
    p->visual = NULL;
    stage_close(p->stage);
    p->stage = stage_open(p->rom, ROM_SIZE, 0);
    if (*stage_error(p->stage)) return SDL_SetError("%s", stage_error(p->stage));
    p->exit_step = 0;
    p->visual = visual_open(p->stage);
    if (p->music) music_start(p->music, p->stage);
    return p->visual || SDL_SetError("Temple image preparation failed");
}

Play *play_open(const char *path, bool replay, bool muted)
{
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    if (!io) return NULL;
    Play *p = SDL_calloc(1, sizeof(*p));
    if (p) p->rom = SDL_malloc(ROM_SIZE);
    bool ok = p && p->rom && SDL_GetIOSize(io) == ROM_SIZE && SDL_ReadIO(io, p->rom, ROM_SIZE) == ROM_SIZE;
    SDL_CloseIO(io);
    if (!ok) SDL_SetError("Expected a clean 16 MiB MKMSZ USA Rev. 0 big-endian .z64 file");
    if (!ok || !begin(p)) {
        play_close(p);
        return NULL;
    }
    p->replay = replay;
    if (!muted) {
        p->music = music_open(p->rom, false);
        if (!p->music)
            SDL_Log("Audio disabled: %s", SDL_GetError());
        else
            music_start(p->music, p->stage);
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
    return ((keys & LEFTWARD) ? 0x8000 : 0) | ((keys & RIGHTWARD) ? 0x2000 : 0) |
           ((keys & UPWARD) ? 0x1000 : 0) | ((keys & DOWNWARD) ? 0x4000 : 0) | ((keys & RUN_BUTTON) ? 4 : 0) |
           ((keys & TURN_BUTTON) ? 1 : 0) | ((keys & BLOCK_BUTTON) ? 8 : 0) | ((keys & USE_BUTTON) ? 2 : 0) |
           ((keys & HIGH_PUNCH) ? 16 : 0) | ((keys & LOW_PUNCH) ? 128 : 0) | ((keys & HIGH_KICK) ? 32 : 0) |
           ((keys & LOW_KICK) ? 64 : 0);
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
        if (pressed & RESTART_BUTTON) {
            if (!begin(p)) return false;
            clock->digest = 2166136261u;
        }
        if (p->exit_step && !p->replay) continue;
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

bool play_verify(const char *path)
{
    Play *p = play_open(path, true, true);
    if (!p) return false;
    p->music = music_open(p->rom, true);
    if (!p->music) {
        play_close(p);
        return false;
    }
    music_start(p->music, p->stage);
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
