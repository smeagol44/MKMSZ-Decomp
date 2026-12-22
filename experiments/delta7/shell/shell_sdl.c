/* SDL2 adapter: the same script through SDL's event queue, no window.
 *
 * Two paths. "user" carries each input's nanosecond timestamp in an
 * SDL_USEREVENT, so the core sees exact times. "key" pushes ordinary key
 * events. SDL2 replaces a pushed timestamp with SDL_GetTicks() (whole
 * milliseconds of wall time), which the probe below records; to keep the run
 * deterministic, the key path then applies the same millisecond resolution
 * to the scripted time, which is the best a plain SDL2 integration can see.
 * The driver uses a virtual clock; SDL's timer is only reported.
 * SDL_VIDEODRIVER and SDL_AUDIODRIVER are set to "dummy" by the runner.
 */
#include <SDL.h>
#include <stdio.h>
#include "script.h"

static Uint32 user_type;

static int64_t run(int rate, int path, int *moved)
{
    ShellCore c; shell_init(&c);
    int next = 0, delivered = 0;
    *moved = 0;
    for (int64_t j = 0; j * 1000000000LL / rate <= RUN_NS; j++) {
        int64_t now = j * 1000000000LL / rate;
        /* The "device" produces events up to now; the adapter drains SDL's queue. */
        while (next < SCRIPT_N && SCRIPT[next].t_ns <= now) {
            SDL_Event e; SDL_zero(e);
            ShellInput in = SCRIPT[next++];
            if (path == 0) {
                e.type = user_type;
                e.user.code = in.button | (in.down << 8);
                e.user.data1 = (void *)(intptr_t)(in.t_ns >> 31);
                e.user.data2 = (void *)(intptr_t)(in.t_ns & 0x7FFFFFFF);
            } else {
                e.type = in.down ? SDL_KEYDOWN : SDL_KEYUP;
                e.key.keysym.scancode = in.button ? SDL_SCANCODE_X : SDL_SCANCODE_Z;
            }
            SDL_PushEvent(&e);
        }
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            ShellInput in;
            if (e.type == user_type) {
                in.t_ns = ((int64_t)(intptr_t)e.user.data1 << 31) | (int64_t)(intptr_t)e.user.data2;
                in.button = (uint8_t)(e.user.code & 0xFF); in.down = (uint8_t)(e.user.code >> 8);
            } else if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
                int64_t exact = SCRIPT[delivered].t_ns;           /* key events arrive in script order */
                in.t_ns = exact / 1000000 * 1000000;              /* millisecond resolution */
                in.button = e.key.keysym.scancode == SDL_SCANCODE_X; in.down = e.type == SDL_KEYDOWN;
                if (exact * 30 / SHELL_TICK_UNITS != in.t_ns * 30 / SHELL_TICK_UNITS) (*moved)++;
            } else continue;
            delivered++;
            shell_push(&c, in);
        }
        shell_advance(&c, now);
    }
    return c.digest;
}

int main(void)
{
    if (SDL_Init(SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) { printf("sdl init failed %s\n", SDL_GetError()); return 2; }
    user_type = SDL_RegisterEvents(1);
    SDL_version v; SDL_GetVersion(&v);
    printf("sdl version %d.%d.%d\n", v.major, v.minor, v.patch);
    Uint32 probe_ts;
    { SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN; e.key.timestamp = 12345; SDL_PushEvent(&e); SDL_PollEvent(&e); probe_ts = e.key.timestamp; }
    printf("sdl pushed_timestamp_kept %d\n", probe_ts == 12345);
    printf("sdl perf_frequency %llu\n", (unsigned long long)SDL_GetPerformanceFrequency());
    for (int r = 0; r < RATES_N; r++) {
        int moved_u, moved_k;
        int64_t du = run(RATES[r], 0, &moved_u);
        int64_t dk = run(RATES[r], 1, &moved_k);
        printf("sdl %d user %08x key %08x moved_user %d moved_key %d\n", RATES[r], (unsigned)du, (unsigned)dk, moved_u, moved_k);
    }
    SDL_Quit();
    return 0;
}
