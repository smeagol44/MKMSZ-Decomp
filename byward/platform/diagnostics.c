#include <byward/diagnostics.h>
#include <byward/files.h>
#include "faults.h"
#include <SDL3/SDL.h>
#include <stdarg.h>
#include <string.h>

#define SIGNATURE "Byward diagnostics 1\n"
enum { LOG_LIMIT = 32 * 1024, EXPORT_LIMIT = REPORT_CAPACITY * 4 };
static struct {
    char *directory;
    SDL_IOStream *log;
    size_t written;
    char header[512], tail[3072], report[REPORT_CAPACITY];
    size_t prefix, length;
    bool watching;
} session;

static char *file(const char *name)
{
    return join_path(session.directory, name);
}

static void rotate(const char *from, const char *to)
{
    char *old = file(from), *next = file(to);
    SDL_PathInfo info;
    if (old && next && SDL_GetPathInfo(old, &info) && info.type == SDL_PATHTYPE_FILE) {
        if (!info.size) SDL_RemovePath(old);
        else SDL_RenamePath(old, next);
    }
    SDL_free(old);
    SDL_free(next);
}

static void start_log(void)
{
    if (session.log) SDL_CloseIO(session.log);
    rotate("previous.log", "older.log");
    rotate("session.log", "previous.log");
    char *path = file("session.log");
    session.log = path ? SDL_IOFromFile(path, "wb") : NULL;
    SDL_free(path);
    session.written = strlen(session.header);
    if (session.log) SDL_WriteIO(session.log, session.header, session.written);
}

bool diagnostics_active(void)
{
    return session.directory != NULL;
}

const char *diagnostics_directory(void)
{
    return session.directory;
}

void diagnostics_snapshot(const char *facts, const char *history, size_t length)
{
    if (!diagnostics_active()) return;
    /* Leave room for the fault trailer. Preserve the latest events even
     * when there's no further simulation tick (e.g. a menu or a load). */
    if (facts) {
        const size_t count = strlen(facts);
        if (count > 8192 || length > sizeof session.report - sizeof session.tail -
                                             sizeof session.header - 128 - count) return;
        session.prefix = strlen(session.header);
        memcpy(session.report, session.header, session.prefix);
        memcpy(session.report + session.prefix, facts, count);
        session.prefix += count;
        if (length) memcpy(session.report + session.prefix, history, length);
        session.prefix += length;
    }
    const size_t tail = strlen(session.tail);
    memcpy(session.report + session.prefix, session.tail, tail);
    session.length = session.prefix + tail;
    faults_publish(session.report, session.length);
}

void diagnostics_event(const char *format, ...)
{
    if (!diagnostics_active()) return;
    char saved[512], message[384], line[448];
    SDL_strlcpy(saved, SDL_GetError(), sizeof saved);
    va_list args;
    va_start(args, format);
    SDL_vsnprintf(message, sizeof message, format, args);
    va_end(args);
    SDL_snprintf(line, sizeof line, "+%llu ms %s\n", (unsigned long long)SDL_GetTicks(), message);
    size_t count = strlen(line);
    if (session.written + count > LOG_LIMIT) start_log();
    if (session.log) {
        session.written += SDL_WriteIO(session.log, line, count);
        SDL_FlushIO(session.log);
    }
    char *first = session.tail;
    while (strlen(first) + count >= sizeof session.tail) first = strchr(first, '\n') + 1;
    const size_t kept = strlen(first);
    if (first != session.tail) memmove(session.tail, first, kept);
    memcpy(session.tail + kept, line, count + 1);
    diagnostics_snapshot(NULL, NULL, 0);
    if (*saved) SDL_SetError("%s", saved);
    else SDL_ClearError();
}

bool diagnostics_open(const char *folder, const char *build)
{
    if (!folder || diagnostics_active()) return false;
    char *dir = join_path(folder, "diagnostics/");
    if (!dir || !SDL_CreateDirectory(dir)) {
        SDL_free(dir);
        return false;
    }
    /* A second process must not rotate a live log or unlink the first
     * process's crash descriptor. The OS releases ownership on exit. */
    char *guard = join_path(dir, "writer.lock");
    bool owned = guard && faults_claim(guard);
    SDL_free(guard);
    if (!owned) {
        SDL_free(dir);
        return false;
    }
    session.directory = dir;
    SDL_Time now = 0;
    SDL_DateTime utc = {0};
    SDL_GetCurrentTime(&now);
    SDL_TimeToDateTime(now, &utc, false);
    SDL_snprintf(session.header, sizeof session.header,
                 SIGNATURE "%s\nUTC %04d-%02d-%02dT%02d:%02d:%02dZ %s %u-bit SDL %d cpu=%d ram_mb=%d\n",
                 build, utc.year, utc.month, utc.day, utc.hour, utc.minute, utc.second, SDL_GetPlatform(),
                 (unsigned)(8 * sizeof(void *)), SDL_GetVersion(), SDL_GetNumLogicalCPUCores(), SDL_GetSystemRAM());
    start_log();
    diagnostics_snapshot("", NULL, 0);
    /* Only a fault writes to the preopened file. A normal launch never
     * replaces either kind of incident with a clean session. */
    rotate("fault.pending", "crash.txt");
    char *pending = file("fault.pending");
    session.watching = pending && faults_open(pending);
    SDL_free(pending);
    diagnostics_event("start crash_capture=%d", session.watching);
    return true;
}

bool diagnostics_failure(const char *operation)
{
    if (!diagnostics_active()) return false;
    diagnostics_event("failure %s", operation);
    char *path = file("failure.txt");
    bool ok = path && replace_file(path, session.report, session.length);
    SDL_free(path);
    return ok;
}

/* The export is a single readable file. No directory walk, stdout capture,
 * arbitrary attachments or external services. */
bool diagnostics_export(void)
{
    if (!diagnostics_active()) return false;
    static const char *const names[] = {"failure.txt", "crash.txt", "previous.log"};
    char *bundle = SDL_malloc(EXPORT_LIMIT);
    if (!bundle) return false;
    memcpy(bundle, session.report, session.length);
    size_t used = session.length;
    for (unsigned i = 0; i < SDL_arraysize(names); ++i) {
        char *path = file(names[i]);
        SDL_PathInfo info;
        if (path && SDL_GetPathInfo(path, &info) && info.type == SDL_PATHTYPE_FILE &&
            info.size >= sizeof SIGNATURE - 1 && info.size <= REPORT_CAPACITY) {
            SDL_IOStream *input = SDL_IOFromFile(path, "rb");
            if (input) {
                size_t at = used + SDL_snprintf(bundle + used, EXPORT_LIMIT - used, "\n--- %s ---\n", names[i]);
                size_t n = at + info.size <= EXPORT_LIMIT ? SDL_ReadIO(input, bundle + at, (size_t)info.size) : 0;
                if (n == info.size && !memcmp(bundle + at, SIGNATURE, sizeof SIGNATURE - 1) &&
                    !memchr(bundle + at, 0, n)) used = at + n;
                SDL_CloseIO(input);
            }
        }
        SDL_free(path);
    }
    char *path = file("diagnostics.txt");
    bool ok = path && replace_file(path, bundle, used);
    SDL_free(path);
    SDL_free(bundle);
    return ok;
}

void diagnostics_close(void)
{
    if (!diagnostics_active()) return;
    diagnostics_event("end");
    if (session.watching) {
        faults_close();
        char *pending = file("fault.pending");
        if (pending) SDL_RemovePath(pending);
        SDL_free(pending);
    }
    if (session.log) SDL_CloseIO(session.log);
    SDL_free(session.directory);
    SDL_zero(session);
    faults_release();
}
