#include "controls.h"
#include "replay.h"
#include "settings.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d %s: %s\n", __LINE__, #x, SDL_GetError()); return 1; } } while (0)

int main(void)
{
    CHECK(SDL_Init(SDL_INIT_EVENTS | SDL_INIT_GAMEPAD));
    Settings s = defaults();
    CHECK(!parse_cap("60fps", &s.cap) && s.cap == 120 && next_cap(s.cap) == 144);

    NightSignal night = {0};
    Session sim;
    session_open(&sim);
    CHECK(inject_replay(&sim.clock, UINT64_C(987654321000)));
    CHECK(night_advance(&night, &sim, REPLAY_END) && sim.digest == REPLAY_DIGEST);
    session_open(&sim);
    night = (NightSignal){0};
    Devices d = {.map = &night_controls};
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
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &sim.clock));
    CHECK(night_advance(&night, &sim, SDL_GetTicksNS() + SECOND_NS / 30 + 1));
    CHECK(night.current.held == (RIGHTWARD | PULSE) && night.current.flashes == 1);
    session_open(&sim);
    d.map = &game_controls;
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_WEST, true));
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, true));
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &sim.clock));
    e = (SDL_Event){0};
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.scancode = SDL_SCANCODE_C;
    e.key.down = true;
    CHECK(route_input(&d, &e, &sim.clock));
    e.type = SDL_EVENT_KEY_UP;
    e.key.down = false;
    CHECK(route_input(&d, &e, &sim.clock));
    sim.clock.tick = clock_ticks(&sim.clock, SDL_GetTicksNS())+1;
    unsigned pressed;
    CHECK(session_input(&sim, &pressed) == (HIGH_PUNCH | BLOCK_BUTTON));
    CHECK(pressed == (HIGH_PUNCH | BLOCK_BUTTON | TURN_BUTTON));
    /* SDL normalizes physical trigger travel to 0..32767. Stick clicks
     * no longer perform either action. Check both triggers independently. */
    session_open(&sim);
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_LEFT_STICK, true));
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_RIGHT_STICK, true));
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &sim.clock));
    CHECK(!sim.clock.count);
    CHECK(SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, SDL_JOYSTICK_AXIS_MAX));
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &sim.clock));
    sim.clock.tick = clock_ticks(&sim.clock, SDL_GetTicksNS()) + 1;
    CHECK(session_input(&sim, &pressed) == TURN_BUTTON && pressed == TURN_BUTTON);
    CHECK(SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, SDL_JOYSTICK_AXIS_MAX));
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &sim.clock));
    sim.clock.tick = clock_ticks(&sim.clock, SDL_GetTicksNS()) + 1;
    CHECK(session_input(&sim, &pressed) == (TURN_BUTTON | USE_BUTTON) && pressed == USE_BUTTON);

    e = (SDL_Event){0};
    e.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
    e.gaxis.which = id;
    e.gaxis.axis = SDL_GAMEPAD_AXIS_LEFT_TRIGGER;
    e.gaxis.value = 13000;
    CHECK(route_input(&d, &e, &sim.clock) && !sim.clock.count);
    e.gaxis.value = 0;
    CHECK(route_input(&d, &e, &sim.clock));
    CHECK(session_input(&sim, &pressed) == USE_BUTTON && !pressed);
    e.gaxis.value = 13000;
    CHECK(route_input(&d, &e, &sim.clock) && !sim.clock.count);
    e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    CHECK(route_input(&d, &e, &sim.clock));
    CHECK(session_input(&sim, &pressed) == 0 && !pressed);
    e.type = SDL_EVENT_GAMEPAD_AXIS_MOTION;
    e.gaxis.which = id;
    e.gaxis.axis = SDL_GAMEPAD_AXIS_RIGHT_TRIGGER;
    e.gaxis.value = SDL_JOYSTICK_AXIS_MAX;
    CHECK(route_input(&d, &e, &sim.clock));
    CHECK(session_input(&sim, &pressed) == USE_BUTTON && pressed == USE_BUTTON);
    /* The application uses the editable map. A click must request a
     * single save without contributing a gameplay button. */
    Session edited;
    ControlMap map;
    control_map(&map, &s.controls, 50);
    d.map = &map.map;
    session_open(&edited);
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_RIGHT_STICK, false));
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &edited.clock));
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_RIGHT_STICK, true));
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &edited.clock));
    edited.clock.tick = clock_ticks(&edited.clock, SDL_GetTicksNS()) + 1;
    CHECK(session_input(&edited, &pressed) == SAVE_REPLAY_BUTTON && pressed == SAVE_REPLAY_BUTTON);
    CHECK(session_input(&edited, &pressed) == SAVE_REPLAY_BUTTON && !pressed);
    CHECK(bind_set(&s.controls, BIND_REPLAY, true, SDL_GAMEPAD_BUTTON_MISC1));
    CHECK(bind_set(&s.controls, BIND_REPLAY, false, SDL_SCANCODE_R));
    control_map(&map, &s.controls, 50);
    session_open(&edited);
    e = (SDL_Event){.type = SDL_EVENT_GAMEPAD_BUTTON_DOWN};
    e.gbutton.button = SDL_GAMEPAD_BUTTON_MISC1;
    e.gbutton.which = id;
    e.gbutton.down = true;
    CHECK(route_input(&d, &e, &edited.clock));
    edited.clock.tick = clock_ticks(&edited.clock, SDL_GetTicksNS()) + 1;
    CHECK(session_input(&edited, &pressed) == SAVE_REPLAY_BUTTON && pressed == SAVE_REPLAY_BUTTON);
    session_open(&edited);
    e = (SDL_Event){.type = SDL_EVENT_KEY_DOWN};
    e.key.scancode = SDL_SCANCODE_R;
    e.key.down = true;
    CHECK(route_input(&d, &e, &edited.clock));
    edited.clock.tick = clock_ticks(&edited.clock, SDL_GetTicksNS()) + 1;
    CHECK(session_input(&edited, &pressed) == SAVE_REPLAY_BUTTON && pressed == SAVE_REPLAY_BUTTON);
    d.map = &game_controls;
    CHECK(SDL_DetachVirtualJoystick(id));
    while (SDL_PollEvent(&e)) CHECK(route_input(&d, &e, &sim.clock));
    CHECK(night_advance(&night, &sim, SDL_GetTicksNS() + SECOND_NS) && night.current.held == 0);
    CHECK(!d.axes[SDL_GAMEPAD_AXIS_RIGHT_TRIGGER]);
    close_pad(&d);
    SDL_Quit();
    puts("Frame caps, SDL timestamps, virtual pad and hot removal passed");
    return 0;
}
