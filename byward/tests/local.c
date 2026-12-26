#include <byward/devices.h>
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d %s\n", __LINE__, #x); return 1; } } while (0)

int main(void)
{
    CHECK(SDL_Init(SDL_INIT_GAMEPAD | SDL_INIT_EVENTS));
    SDL_VirtualJoystickDesc desc;
    SDL_INIT_INTERFACE(&desc);
    desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
    desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
    desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    SDL_JoystickID a = SDL_AttachVirtualJoystick(&desc), b = SDL_AttachVirtualJoystick(&desc);
    CHECK(a && b && a != b);
    Binding one = {4, SDL_SCANCODE_A, SDL_GAMEPAD_BUTTON_SOUTH};
    Binding two = {8, SDL_SCANCODE_B, PAD_LEFT_TRIGGER};
    Bindings maps[] = {{&one, 1, 1, 2, 16, 32, 50}, {&two, 1, 1, 2, 16, 32, 50}};
    LocalPlayer player[2] = {0};
    Clock clock[2];
    for (int i = 0; i < 2; i++) {
        player[i].device.map = &maps[i];
        clock_open(&clock[i], 30);
    }
    CHECK(local_assign(player, 2, 1, a, false, clock + 1));
    CHECK(!local_assign(player, 2, 0, a, true, clock));
    CHECK(local_assign(player, 2, 0, b, false, clock));
    SDL_Joystick *j = SDL_GetGamepadJoystick(player[0].device.pad);
    CHECK(SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTX, 28000));
    CHECK(SDL_SetJoystickVirtualButton(j, SDL_GAMEPAD_BUTTON_SOUTH, true));
    j = SDL_GetGamepadJoystick(player[1].device.pad);
    CHECK(SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFTX, -28000));
    CHECK(SDL_SetJoystickVirtualAxis(j, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 30000));
    SDL_Event e;
    while (SDL_PollEvent(&e))
        for (int i = 0; i < 2; i++) CHECK(local_route(player+i, &e, clock+i));
    unsigned edge;
    clock[0].tick = clock[1].tick = 1 + clock_ticks(clock, SDL_GetTicksNS());
    CHECK(clock_latch(clock, &edge, NULL, NULL) == 6 && edge == 6);
    CHECK(clock_latch(clock+1, &edge, NULL, NULL) == 9 && edge == 9);
    CHECK(SDL_DetachVirtualJoystick(a));
    while (SDL_PollEvent(&e))
        for (int i = 0; i < 2; i++) CHECK(local_route(player+i, &e, clock+i));
    CHECK(!local_id(player+1) && local_id(player) == b && !clock_latch(clock+1, &edge, NULL, NULL));
    a = SDL_AttachVirtualJoystick(&desc);
    CHECK(a && local_assign(player, 2, 1, a, false, clock+1));
    e.type = SDL_EVENT_WINDOW_FOCUS_LOST;
    CHECK(local_route(player, &e, clock) && !clock_latch(clock, &edge, NULL, NULL));
    CHECK(local_assign(player, 2, 0, 0, false, clock));
    CHECK(!local_assign(player, 2, 1, 0, false, clock+1));
    CHECK(local_assign(player, 2, 1, 0, true, clock+1));
    SDL_zero(e);
    e.key.scancode = SDL_SCANCODE_B;
    for (int i = 0; i < 2; i++) {
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.down = true;
        e.common.timestamp = clock_ns(clock+i, clock[i].tick + 1);
        CHECK(local_route(player+i, &e, clock+i));
        e.type = SDL_EVENT_KEY_UP;
        e.key.down = false;
        ++e.common.timestamp;
        CHECK(local_route(player+i, &e, clock+i));
        CHECK(!clock_latch(clock+i, &edge, NULL, NULL) && !edge);
        clock[i].tick++;
        CHECK(!clock_latch(clock+i, &edge, NULL, NULL));
        CHECK(edge == (i ? 8u : 0u) && edge == clock[i].released);
        local_leave(player+i, clock+i);
    }
    SDL_Quit();
    return 0;
}
