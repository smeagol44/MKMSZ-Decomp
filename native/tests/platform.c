#include "platform.h"
#include "replay.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d %s: %s\n", __LINE__, #x, SDL_GetError()); return 1; } } while (0)

int main(void)
{
    CHECK(SDL_Init(SDL_INIT_EVENTS | SDL_INIT_GAMEPAD));
    const char *path = "aurora-test.settings";
    Settings s = defaults();
    CHECK(!parse_cap("60fps", &s.cap));
    CHECK(save_settings(path, &s));
    Settings t = {next_cap(s.cap), false, true, true};
    CHECK(save_settings(path, &t));
    CHECK(load_settings(path, &s) && s.cap == 144 && !s.overlay && s.blend && s.fullscreen);
    CHECK(SDL_SaveFile(path, "AUR1?", 5) && !load_settings(path, &s) && s.cap == 144);
    CHECK(SDL_SaveFile(path, "AUR1abcde", 9) && !load_settings(path, &s));
    CHECK(SDL_RemovePath(path));

    Simulation sim;
    sim_init(&sim);
    CHECK(inject_replay(&sim, UINT64_C(987654321000)));
    CHECK(sim_advance(&sim, REPLAY_END) && sim.digest == REPLAY_DIGEST);
    sim_init(&sim);
    Devices d = {0};
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc);
    CHECK(id != 0 && SDL_IsGamepad(id));
    d.pad = SDL_OpenGamepad(id);
    CHECK(d.pad);
    SDL_Joystick *j = SDL_GetGamepadJoystick(d.pad);
    CHECK(SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTX, 22000));
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_SOUTH, true));
    SDL_Event e;
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &sim));
    CHECK(sim_advance(&sim, SDL_GetTicksNS() + SECOND_NS / 30 + 1));
    CHECK(sim.current.held == (RIGHTWARD | PULSE) && sim.current.flashes == 1);
    sim_init(&sim);
    d.player = true;
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_WEST, true));
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, true));
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &sim));
    e = (SDL_Event){0};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.scancode = SDL_SCANCODE_C;
    e.key.down = true;
    CHECK(route_input(&d, &e, &sim));
    e.type = SDL_EVENT_KEY_UP;
    e.key.down = false;
    CHECK(route_input(&d, &e, &sim));
    sim.tick = complete_ticks(SDL_GetTicksNS())+1;
    unsigned pressed;
    CHECK(latch_inputs(&sim, &pressed) == (HIGH_PUNCH | BLOCK_BUTTON));
    CHECK(pressed == (HIGH_PUNCH | BLOCK_BUTTON | TURN_BUTTON));
    CHECK(SDL_DetachVirtualJoystick(id));
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &sim));
    CHECK(sim_advance(&sim, SDL_GetTicksNS() + SECOND_NS) && sim.current.held == 0);
    close_pad(&d);
    SDL_Quit();
    puts("Preferences, SDL timestamps, virtual pad and hot removal passed");
    return 0;
}
