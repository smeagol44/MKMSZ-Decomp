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
    CampaignSave save;
    char *save_path;
    bool replay, campaign, resume;
    unsigned number, retry, difficulty, length;
    unsigned exit_step, active_steps;
};

/* Only the game's confirmed write command can replace this file. Failed
 * writes leave the prior buffer and file intact. */
static bool commit_save(void *context, const uint8_t *bytes)
{
    const char *path = context;
    char *pending;
    if (!path || SDL_asprintf(&pending, "%s.tmp", path) < 0) return false;
    bool ok = SDL_SaveFile(pending, bytes, SAVE_SIZE) && SDL_RenamePath(pending, path);
    if (!ok) {
        SDL_Log("Campaign save failed: %s", SDL_GetError());
        SDL_RemovePath(pending);
    }
    SDL_free(pending);
    return ok;
}

static void open_save(Play *p)
{
    CampaignSave *save = &p->save;
    save->blocked = true;
    char *dir = SDL_GetPrefPath("AbsoluteZero", "Aurora");
    if (!dir) return;
    int n = SDL_asprintf(&p->save_path, "%scampaign.sav", dir);
    SDL_free(dir);
    if (n < 0) return;
    save->context = p->save_path;
    save->commit = commit_save;
    SDL_PathInfo info;
    if (!SDL_GetPathInfo(p->save_path, &info)) {
        save->blocked = false;
        return;
    }
    if (info.type != SDL_PATHTYPE_FILE || info.size != SAVE_SIZE) return;
    SDL_IOStream *io = SDL_IOFromFile(p->save_path, "rb");
    if (!io) return;
    bool ok = SDL_ReadIO(io, save->bytes, SAVE_SIZE) == SAVE_SIZE;
    save->present = SDL_CloseIO(io) && ok;
    save->blocked = !save->present;
}

static bool begin(Play *p)
{
    visual_close(p->visual);
    p->visual = NULL;
    stage_close(p->stage);
    StageMode mode = !p->campaign ? TEMPLE_REGRESSION : p->replay ? CAMPAIGN_REFERENCE : CAMPAIGN_LIVE;
    p->stage = mode == CAMPAIGN_LIVE
                   ? campaign_play(p->rom, ROM_SIZE, p->number, p->retry, p->difficulty, &p->save, p->resume)
                   : campaign_start(p->rom, ROM_SIZE, p->number, p->retry, p->difficulty, mode);
    if (*stage_error(p->stage)) return SDL_SetError("%s", stage_error(p->stage));
    p->exit_step = 0;
    p->visual = visual_open(p->stage);
    return p->visual || SDL_SetError("Stage image preparation failed");
}

Play *play_open(const char *path, bool replay, bool muted, unsigned retry, unsigned difficulty)
{
    return campaign_open(path, replay, muted, UINT32_MAX, retry, difficulty, false);
}

Play *campaign_open(const char *path, bool replay, bool muted, unsigned number, unsigned retry,
                    unsigned difficulty, bool resume)
{
    SDL_IOStream *io = SDL_IOFromFile(path, "rb");
    if (!io) return NULL;
    Play *p = SDL_calloc(1, sizeof(*p));
    if (p) p->rom = SDL_malloc(ROM_SIZE);
    bool ok = p && p->rom && SDL_GetIOSize(io) == ROM_SIZE && SDL_ReadIO(io, p->rom, ROM_SIZE) == ROM_SIZE;
    SDL_CloseIO(io);
    if (!ok) SDL_SetError("Expected a clean 16 MiB MKMSZ USA Rev. 0 big-endian .z64 file");
    if (p) {
        p->replay = replay;
        p->campaign = number != UINT32_MAX;
        p->number = p->campaign ? number : 0;
        p->resume = resume;
        if (p->campaign && !replay && ok) open_save(p);
        p->length = p->campaign ? CAMPAIGN_LENGTH : TAPE_LENGTH;
        p->retry = retry;
        p->difficulty = difficulty;
    }
    if (!ok || !begin(p)) {
        play_close(p);
        return NULL;
    }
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
    SDL_free(p->save_path);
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
        uint16_t buttons = p->replay ? campaign_pad((unsigned)clock->tick) : play_buttons(held | pressed);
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
        if (!music_check(p->music, v->step, p->length)) return false;
        if ((v->ended || (!p->campaign && v->stage)) && !p->exit_step) p->exit_step = v->step;
        if (v->player.action) ++p->active_steps;
        clock->digest = digest(clock->digest, v);
    }
    f->view = sim_view(clock, blend);
    f->stage = visual_present(p->visual, blend ? f->view.alpha : 1);
    f->view.cut = f->stage->cut;
    f->temple = f->stage->scene;
    if (p->campaign && p->replay && target == CAMPAIGN_LENGTH) {
        const StageState *v = f->stage->state;
        StageLift stats = stage_lift(p->stage);
        printf("campaign ticks=%u stage=%d selector=%d xp=%d lives=%d textures=%u missing=%u "
               "calls=%llu mismatches=%llu digest=%08" PRIx32 "\n",
               v->step, v->stage, v->selector, v->xp, v->lives, f->stage->decoded, f->stage->misses,
               stats.calls, stats.mismatches, clock->digest);
        if (v->stage != 4 || v->selector != 2 || v->xp != 1589 || v->lives != 2 || stats.mismatches ||
            clock->digest != 0x7dc16d36u || f->stage->misses)
            return SDL_SetError("Campaign replay diverged");
    }
    if (!p->campaign && p->replay && target == TAPE_LENGTH) {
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
static bool check_bindings(bool controller, unsigned length)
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
    for (unsigned i = 0; i < length + 2; i++) {
        uint16_t pad = i == length ? 0x100 : i < length ? campaign_pad(i) : 0;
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

static bool verify(const char *path, bool campaign)
{
    unsigned length = campaign ? CAMPAIGN_LENGTH : TAPE_LENGTH;
    if (!check_bindings(false, length) || !check_bindings(true, length))
        return SDL_SetError("Input mapping mismatch");
    Play *p = campaign_open(path, true, true, campaign ? 0 : UINT32_MAX, 0, 2, false);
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
    for (uint64_t tick = 1; ok && tick <= p->length; tick++) {
        ok = play_advance(p, &clock, (tick * SECOND_NS + TICK_HZ - 1) / TICK_HZ, true, &frame);
        if (ok && !campaign && frame.stage->state->player.action && !frame.temple)
            ok = SDL_SetError("No Temple geometry at step %u", (unsigned)tick);
    }
    play_close(p);
    return ok;
}

bool play_verify(const char *path)
{
    return verify(path, false);
}

bool campaign_verify(const char *path)
{
    return verify(path, true);
}
