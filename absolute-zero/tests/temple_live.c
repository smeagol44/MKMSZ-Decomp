/* Private test. Feed real input transitions through the live play path,
 * stopping at the first handoff, without the replay player's extra steps.
 * Presentation time is synthetic, with no real display or audio device. */
#include "controls.h"
#include "play.h"
#include <inttypes.h>
#include <stdio.h>

static bool inject(Devices *d, Clock *clock, unsigned before, unsigned after, bool pad)
{
    /* Indexed by bit in the Sigma V pad format. */
    static const SDL_Scancode keys[] = {SDL_SCANCODE_C,
                                        SDL_SCANCODE_D,
                                        SDL_SCANCODE_LSHIFT,
                                        SDL_SCANCODE_SPACE,
                                        SDL_SCANCODE_A,
                                        SDL_SCANCODE_S,
                                        SDL_SCANCODE_X,
                                        SDL_SCANCODE_Z,
                                        SDL_SCANCODE_I,
                                        0,
                                        0,
                                        0,
                                        SDL_SCANCODE_UP,
                                        SDL_SCANCODE_RIGHT,
                                        SDL_SCANCODE_DOWN,
                                        SDL_SCANCODE_LEFT};
    static const SDL_GamepadButton buttons[] = {SDL_GAMEPAD_BUTTON_INVALID,
                                                SDL_GAMEPAD_BUTTON_INVALID,
                                                SDL_GAMEPAD_BUTTON_LEFT_SHOULDER,
                                                SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER,
                                                SDL_GAMEPAD_BUTTON_WEST,
                                                SDL_GAMEPAD_BUTTON_NORTH,
                                                SDL_GAMEPAD_BUTTON_EAST,
                                                SDL_GAMEPAD_BUTTON_SOUTH,
                                                SDL_GAMEPAD_BUTTON_BACK,
                                                0,
                                                0,
                                                0,
                                                SDL_GAMEPAD_BUTTON_DPAD_UP,
                                                SDL_GAMEPAD_BUTTON_DPAD_RIGHT,
                                                SDL_GAMEPAD_BUTTON_DPAD_DOWN,
                                                SDL_GAMEPAD_BUTTON_DPAD_LEFT};
    for (unsigned i = 0; i < 16; i++) {
        if (!((before ^ after) & (1u << i))) continue;
        if (!keys[i]) return false;
        SDL_Event e = {0};
        bool down = (after & (1u << i)) != 0;
        if (pad && i < 2) {
            e.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
            e.gaxis.axis = i == 0 ? SDL_GAMEPAD_AXIS_LEFT_TRIGGER : SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
            e.gaxis.value = down ? SDL_JOYSTICK_AXIS_MAX : 0;
        } else if (pad) {
            e.type = down ? SDL_EVENT_GAMEPAD_BUTTON_DOWN : SDL_EVENT_GAMEPAD_BUTTON_UP;
            e.gbutton.down = down;
            e.gbutton.button = (uint8_t)buttons[i];
        } else {
            e.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
            e.key.down = down;
            e.key.scancode = keys[i];
        }
        e.common.timestamp = clock_ns(clock, clock->tick);
        if (!route_input(d, &e, clock)) return false;
    }
    return true;
}

static bool run(Play *game, const char *rom, bool pad, unsigned hz)
{
    Devices devices = {.map = &game_controls};
    Session session;
    session_open(&session);
    const Clock *clock = &session.clock;
    Frame frame = {0};
    unsigned last = 0;
    uint64_t count = 0;
    for (unsigned i = 0; i <= STAGE_EXIT; i++) {
        /* Low punch on the end screen must start a fresh game. */
        unsigned held = i == STAGE_EXIT ? 128 : stage_pad(i);
        if (!inject(&devices, &session.clock, last, held, pad)) return false;
        last = held;
        do {
            uint64_t now = ++count * SECOND_NS / hz;
            if (!play_advance(game, &session, now, true, &frame)) return false;
        } while (clock->tick == i);
        if (clock->tick != i + 1 || clock->late || frame.stage->misses) return false;
        const StageState *v = frame.stage->state;
        if (i == STAGE_EXIT) return v->step == 1 && v->stage == 0 && play_clip(game)->info.ticks == 1;
        if (v->stage != (i + 1 == STAGE_EXIT)) return false;
        if (v->stage) {
            printf("%s %u Hz, exit %u digest %08" PRIx32 "\n", pad ? "pad" : "keyboard", hz, v->step,
                   session.digest);
            if (session.digest != 0x2c02fb00u) return false;
            if (hz == 60) {
                Frame replay = {0};
                const Clip *clip = play_clip(game);
                Play *watch = clip ? watch_open(rom, NULL, NULL, clip, true) : NULL;
                bool crossed = watch && watch_reach(watch, STAGE_EXIT, 1, &replay) && replay.stage->state->stage == 1;
                play_close(watch);
                if (!crossed) return false;
            }
        }
    }
    return false;
}

int main(int argc, char **argv)
{
    const unsigned rates[] = {60, 120, 144, 240};
    if (argc != 2) return 1;
    for (unsigned i = 0; i < SDL_arraysize(rates); ++i) {
        Play *game = play_open(argv[1], false, true, 0, 2);
        bool ok = game && run(game, argv[1], i % 2 != 0, rates[i]);
        play_close(game);
        if (!ok) {
            fprintf(stderr, "Live route failed at %u Hz. %s\n", rates[i], SDL_GetError());
            return 1;
        }
    }
    return 0;
}
