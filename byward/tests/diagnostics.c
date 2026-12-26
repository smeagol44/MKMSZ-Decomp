#include <byward/diagnostics.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <signal.h>
#include <sys/resource.h>
#endif

int main(int argc, char **argv)
{
    if (argc != 3) return 1;
    if (!diagnostics_open(argv[1], "fixture 1")) return 2;
    SDL_SetError("private-error-with-a-password");
    if (!strcmp(argv[2], "hold")) {
        puts("ready");
        fflush(stdout);
        getchar();
    } else if (!strcmp(argv[2], "stop")) {
        for (int i = 0; i < 5000; ++i) diagnostics_event("stage %d", i);
        diagnostics_snapshot("hero 4\n", "tick 90\n", 8);
        if (!diagnostics_failure("simulation")) return 3;
        diagnostics_snapshot("menu\n", NULL, 0);
    } else if (!strcmp(argv[2], "crash") || !strcmp(argv[2], "trap")) {
        diagnostics_snapshot("hero 6\n", "tick 91\n", 8);
#ifdef _WIN32
        SetErrorMode(SEM_NOGPFAULTERRORBOX);
        RaiseException(0xe0000042, EXCEPTION_NONCONTINUABLE, 0, NULL);
#else
        const struct rlimit limit = {0, 0};
        if (setrlimit(RLIMIT_CORE, &limit)) return 5;
#if defined(__linux__) && defined(__x86_64__) && (defined(__GNUC__) || defined(__clang__))
        if (!strcmp(argv[2], "trap")) __builtin_trap();
#endif
        raise(SIGABRT);
#endif
        return 6;
    } else if (!diagnostics_export()) return 4;
    diagnostics_close();
    return 0;
}
