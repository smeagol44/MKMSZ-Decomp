#include "stream.h"
#include <byward/deflate.h>
#include <byward/wire.h>
#include <SDL3/SDL.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { READ = 1 << 16, LARGEST = 64 << 20, ANSWER = 16384, TICK = 20 };
enum { TEXT = 1, BINARY = 2, CLOSE = 8, PING = 9, PONG = 10 }; /* and 0 goes on with the last one */

typedef struct Message {
    struct Message *next;
    size_t size;
    char *text;
} Message;
typedef struct {
    Message *first, *last;
} Queue;
typedef struct {
    uint8_t *data;
    size_t size, room;
} Bytes;

struct Wire {
    /* Shared by the owner and the thread, whoever leaves last. */
    SDL_Mutex *lock;
    int holders;
    WireState state;
    bool leaving, secure, bare;
    Queue in, out;
    size_t waiting; /* bytes that nobody has taken yet */
    char error[WIRE_ERROR];
    /* The thread's own. */
    WireAddress address;
    size_t largest;
    unsigned patience, heartbeat;
    char *authority;
    Stream *stream;
    Bytes unsent, received, whole; /* frames to go, bytes that came, a message in pieces */
    bool packed, in_pieces, deflates, distant;
    char why[WIRE_ERROR];
};

/* ---- Addresses --------------------------------------------------------------- */

bool wire_near(const char *host)
{
    unsigned a, b, c, d;
    char rest;
    if (!SDL_strcasecmp(host, "localhost") || !strcmp(host, "::1")) return true;
    if (sscanf(host, "%3u.%3u.%3u.%3u%c", &a, &b, &c, &d, &rest) == 4)
        return a == 127 || a == 10 || (a == 192 && b == 168) || (a == 172 && b >= 16 && b < 32) || (a == 169 && b == 254);
    const size_t n = strlen(host);
    return (n > 6 && !SDL_strcasecmp(host + n - 6, ".local")) || (!strchr(host, '.') && !strchr(host, ':'));
}

bool wire_address(const char *text, unsigned short port, WireAddress *to)
{
    *to = (WireAddress){.port = port};
    while (*text == ' ' || *text == '\t') ++text;
    if (!SDL_strncasecmp(text, "ws://", 5)) {
        to->scheme = WIRE_PLAIN;
        text += 5;
    } else if (!SDL_strncasecmp(text, "wss://", 6)) {
        to->scheme = WIRE_SECURE;
        text += 6;
    } else if (strstr(text, "://"))
        return false;
    const size_t size = strcspn(text, " \t\r\n"), named = strcspn(text, "/ \t\r\n");
    if (text[size + strspn(text + size, " \t\r\n")]) return false;
    if (size - named >= sizeof to->path) return false;
    memcpy(to->path, text + named, size - named);
    if (!*to->path) strcpy(to->path, "/");
    const char *host = text, *end = text + named, *mark = NULL;
    size_t length;
    if (*host == '[') {
        const char *close = memchr(host, ']', named);
        if (!close) return false;
        length = (size_t)(close - ++host);
        if (close + 1 < end && close[1] != ':') return false;
        if (close + 1 < end) mark = close + 1;
    } else {
        for (const char *p = host; p < end; ++p) {
            if (*p != ':') continue;
            if (mark) return false; /* an IPv6 address needs brackets */
            mark = p;
        }
        length = (size_t)((mark ? mark : end) - host);
    }
    if (!length || length >= sizeof to->host) return false;
    memcpy(to->host, host, length);
    for (size_t i = 0; i < size; ++i)
        if ((unsigned char)text[i] <= ' ' || (unsigned char)text[i] == 127) return false;
    if (strchr(to->host, '@')) return false;
    if (!mark) return true;
    long n = 0;
    if (++mark == end) return false;
    for (; mark < end; ++mark) {
        if (*mark < '0' || *mark > '9' || (n = n * 10 + *mark - '0') > 65535) return false;
    }
    to->port = (unsigned short)n;
    return n > 0;
}

/* ---- Small parts ---------------------------------------------------------------- */

static bool add(Bytes *b, const void *data, size_t size)
{
    if (b->room - b->size < size) {
        size_t room = b->room ? b->room : 4096;
        while (room - b->size < size) room *= 2;
        uint8_t *more = realloc(b->data, room);
        if (!more) return false;
        b->data = more;
        b->room = room;
    }
    if (size) memcpy(b->data + b->size, data, size);
    b->size += size;
    return true;
}

static void drop(Bytes *b, size_t size)
{
    if (!size) return;
    memmove(b->data, b->data + size, b->size - size);
    b->size -= size;
}

static bool push(Queue *q, char *text, size_t size)
{
    Message *m = text ? malloc(sizeof *m) : NULL;
    if (!m) {
        free(text);
        return false;
    }
    *m = (Message){NULL, size, text};
    if (q->last) q->last->next = m;
    else q->first = m;
    q->last = m;
    return true;
}

static char *pop(Queue *q, size_t *size)
{
    Message *m = q->first;
    if (!m) return NULL;
    char *text = m->text;
    if (size) *size = m->size;
    q->first = m->next;
    if (!q->first) q->last = NULL;
    free(m);
    return text;
}

static bool leaving(void *context)
{
    Wire *w = context;
    SDL_LockMutex(w->lock);
    const bool out = w->leaving;
    SDL_UnlockMutex(w->lock);
    return out;
}

static bool fail(Wire *w, const char *reason)
{
    if (!*w->why) snprintf(w->why, sizeof w->why, "%s", reason);
    return false;
}

/* ---- Frames ------------------------------------------------------------------------- */

static bool frame(Wire *w, unsigned kind, const void *data, size_t size)
{
    uint8_t head[14] = {(uint8_t)(0x80 | kind)};
    unsigned n = 2;
    if (size < 126) head[1] = (uint8_t)size;
    else {
        const unsigned wide = size > 0xffff ? 8 : 2;
        head[1] = wide == 8 ? 127 : 126;
        for (unsigned i = 0; i < wide; ++i) head[n++] = (uint8_t)((uint64_t)size >> 8 * (wide - 1 - i));
    }
    head[1] |= 0x80; /* what a client sends is masked */
    uint8_t *mask = head + n;
    if (!stream_random(mask, 4) || !add(&w->unsent, head, n + 4)) return fail(w, "No memory");
    const size_t start = w->unsent.size;
    if (!add(&w->unsent, data, size)) return fail(w, "No memory");
    for (size_t i = 0; i < size; ++i) w->unsent.data[start + i] ^= mask[i & 3];
    return true;
}

static bool deliver(Wire *w)
{
    char *text = NULL;
    size_t size = w->whole.size;
    if (w->packed) {
        /* The sender leaves out the last four bytes. An empty last block ends
         * the stream for good, since every message stands alone. */
        static const uint8_t end[] = {0, 0, 0xff, 0xff, 1, 0, 0, 0xff, 0xff};
        if (!add(&w->whole, end, sizeof end)) return fail(w, "No memory");
        for (size_t room = size * 6 + 1024;; room *= 4) {
            if (room > w->largest) room = w->largest;
            free(text);
            text = malloc(room + 1);
            const size_t made = text ? inflate_bytes(w->whole.data, w->whole.size, (uint8_t *)text, room) : 0;
            if (made) {
                size = made;
                break;
            }
            if (!text || room == w->largest) {
                free(text);
                return fail(w, "The server sent something damaged");
            }
        }
        char *fit = realloc(text, size + 1);
        if (fit) text = fit;
    } else if ((text = malloc(size + 1)) != NULL && size)
        memcpy(text, w->whole.data, size);
    if (text) text[size] = 0;
    w->whole.size = 0;
    SDL_LockMutex(w->lock);
    const bool kept = push(&w->in, text, size);
    if (kept) w->waiting += size;
    SDL_UnlockMutex(w->lock);
    return kept || fail(w, "No memory");
}

/* Every whole frame among the received bytes. */
static bool unpack(Wire *w)
{
    size_t at = 0;
    for (;;) {
        const uint8_t *p = w->received.data + at;
        const size_t left = w->received.size - at;
        if (left < 2) break;
        const unsigned kind = p[0] & 15;
        const bool last = p[0] >> 7, packed = p[0] & 0x40;
        uint64_t size = p[1] & 127;
        size_t head = 2;
        if (size > 125) {
            const unsigned wide = size == 127 ? 8 : 2;
            if (left < 2 + wide) break;
            for (size = 0; head < 2 + wide; ++head) size = size << 8 | p[head];
        }
        if (p[0] & 0x30 || p[1] & 0x80 || (packed && (!w->deflates || !kind || kind >= CLOSE)) || (kind >= CLOSE && (!last || size > 125)))
            return fail(w, "The server doesn't keep to the protocol");
        if (size > w->largest - (kind < CLOSE ? w->whole.size : 0)) return fail(w, "The server sent too much at once");
        if (left - head < size) break;
        const uint8_t *data = p + head;
        at += head + (size_t)size;
        if (kind == PING) {
            if (!frame(w, PONG, data, (size_t)size)) return false;
        } else if (kind == CLOSE) {
            if (size >= 2) frame(w, CLOSE, data, 2);
            char reason[WIRE_ERROR] = "The server ended the connection";
            if (size > 2) snprintf(reason, sizeof reason, "The server ended the connection: %.*s", (int)size - 2, (const char *)data + 2);
            return fail(w, reason);
        } else if (kind < CLOSE) {
            if (kind > BINARY || (kind != 0) == w->in_pieces) return fail(w, "The server doesn't keep to the protocol");
            if (kind) w->packed = packed;
            w->in_pieces = !last;
            if (!add(&w->whole, data, (size_t)size)) return fail(w, "No memory");
            if (last && !deliver(w)) return false;
        } else if (kind != PONG)
            return fail(w, "The server doesn't keep to the protocol");
    }
    drop(&w->received, at);
    return true;
}

/* ---- The beginning ---------------------------------------------------------------------- */

/* The value of a line of the answer, or NULL. Lines end in zeros here. */
static const char *header(const char *lines, const char *end, const char *name)
{
    const size_t n = strlen(name);
    for (; lines < end; lines += strlen(lines) + 1)
        if (!SDL_strncasecmp(lines, name, n) && lines[n] == ':') return lines + n + 1 + strspn(lines + n + 1, " \t");
    return NULL;
}

static bool upgrade(Wire *w)
{
    uint8_t random[16];
    char key[32], want[32], ask[WIRE_HOST + WIRE_PATH + 400];
    const bool six = strchr(w->address.host, ':') != NULL;
    if (!stream_random(random, sizeof random) || !stream_base64(random, sizeof random, key, sizeof key) || !stream_accept(key, want))
        return fail(w, "No memory");
    /* Without memory of earlier messages each one can be read alone. */
    const int n = snprintf(ask, sizeof ask,
                           "GET %s HTTP/1.1\r\nHost: %s%s%s:%u\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: %s\r\n"
                           "Sec-WebSocket-Version: 13\r\nSec-WebSocket-Extensions: permessage-deflate; server_no_context_takeover; "
                           "client_no_context_takeover\r\n\r\n",
                           w->address.path, six ? "[" : "", w->address.host, six ? "]" : "", w->address.port, key);
    w->unsent.size = w->received.size = 0;
    if (!add(&w->unsent, ask, (size_t)n)) return fail(w, "No memory");
    uint8_t buffer[4096];
    const Uint64 end = SDL_GetTicks() + w->patience;
    for (;;) {
        if (w->unsent.size) {
            const int sent = stream_write(w->stream, w->unsent.data, w->unsent.size);
            if (sent == STREAM_END) return fail(w, "The server broke off");
            drop(&w->unsent, (size_t)sent);
        }
        const int got = stream_read(w->stream, buffer, sizeof buffer);
        if (got == STREAM_END) return fail(w, "This isn't a server of the right kind");
        if (got > 0 && !add(&w->received, buffer, (size_t)got)) return fail(w, "No memory");
        size_t head = 0;
        while (head + 4 <= w->received.size && memcmp(w->received.data + head, "\r\n\r\n", 4)) ++head;
        if (w->received.size >= 4 && head + 4 <= w->received.size) {
            char *lines = (char *)w->received.data, *stop = lines + head + 2;
            for (char *p = lines; p < stop; ++p)
                if (*p == '\r' || *p == '\n') *p = 0;
            const char *accept = header(lines, stop, "Sec-WebSocket-Accept"), *extension = header(lines, stop, "Sec-WebSocket-Extensions");
            if (strncmp(lines, "HTTP/1.1 101", 12) || !accept || strncmp(accept, want, strlen(want)))
                return fail(w, "This isn't a server of the right kind");
            w->deflates = extension && !SDL_strncasecmp(extension, "permessage-deflate", 18);
            if (extension && (!w->deflates || !SDL_strcasestr(extension, "server_no_context_takeover")))
                return fail(w, "The server doesn't keep to the protocol");
            drop(&w->received, head + 4);
            return true;
        }
        if (w->received.size > ANSWER) return fail(w, "This isn't a server of the right kind");
        if (SDL_GetTicks() > end) return fail(w, "The server doesn't answer");
        if (leaving(w)) return fail(w, "Given up");
        if (!got) stream_wait(w->stream, w->unsent.size > 0, 50);
    }
}

static bool begin(Wire *w)
{
    /* Far away it is TLS or nothing: whoever sits on the way could make it
     * fail, and would then read everything. */
    const bool any = w->address.scheme == WIRE_ANY, near = any && !w->distant && wire_near(w->address.host);
    char first[WIRE_ERROR] = "";
    for (int i = 0; i < (near ? 2 : 1); ++i) {
        const bool secure = near ? i == 1 : w->address.scheme != WIRE_PLAIN;
        StreamCall call = {.error = w->why, .error_size = sizeof w->why, .patience = w->patience, .authority = w->authority,
                           .gone = leaving, .context = w};
        *w->why = 0;
        w->stream = stream_open(w->address.host, w->address.port, secure, &call);
        if (w->stream && upgrade(w)) {
            SDL_LockMutex(w->lock);
            w->secure = secure;
            w->state = WIRE_OPEN;
            SDL_UnlockMutex(w->lock);
            return true;
        }
        const bool bare = !w->stream && any && !near;
        stream_close(w->stream);
        w->stream = NULL;
        if (call.unreached || call.distrusted || leaving(w)) return false;
        SDL_LockMutex(w->lock);
        w->bare = bare;
        SDL_UnlockMutex(w->lock);
        if (!*first) memcpy(first, w->why, sizeof first);
    }
    /* What the usual way said is of more use. */
    memcpy(w->why, first, sizeof first);
    return false;
}

/* ---- The thread --------------------------------------------------------------------------- */

static void let_go(Wire *w)
{
    SDL_LockMutex(w->lock);
    const bool last = !--w->holders;
    SDL_UnlockMutex(w->lock);
    if (!last) return;
    for (char *text; (text = pop(&w->in, NULL)) != NULL;) free(text);
    for (char *text; (text = pop(&w->out, NULL)) != NULL;) free(text);
    free(w->unsent.data);
    free(w->received.data);
    free(w->whole.data);
    free(w->authority);
    SDL_DestroyMutex(w->lock);
    free(w);
}

static void talk(Wire *w)
{
    static const uint8_t goodbye[2] = {1000 >> 8, 1000 & 255};
    enum { PARTING = 2000 };
    uint8_t *buffer = malloc(READ);
    Uint64 heard = SDL_GetTicks(), asked = 0, end = 0;
    bool good = buffer != NULL && unpack(w); /* what came right behind the answer */
    while (good) {
        SDL_LockMutex(w->lock);
        Queue out = w->out;
        w->out = (Queue){0};
        const bool parting = w->leaving, full = w->waiting > w->largest;
        SDL_UnlockMutex(w->lock);
        size_t size;
        for (char *text; (text = pop(&out, &size)) != NULL; free(text)) good &= frame(w, TEXT, text, size);
        if (parting && !end) {
            good &= frame(w, CLOSE, goodbye, sizeof goodbye);
            end = SDL_GetTicks() + PARTING;
        }
        while (good && w->unsent.size) {
            const int sent = stream_write(w->stream, w->unsent.data, w->unsent.size);
            if (sent == STREAM_END) good = fail(w, "The connection broke off");
            if (sent <= 0) break;
            drop(&w->unsent, (size_t)sent);
        }
        if (end && (!w->unsent.size || SDL_GetTicks() > end)) break;
        int got = 0;
        while (good && !full && (got = stream_read(w->stream, buffer, READ)) > 0) {
            heard = SDL_GetTicks();
            asked = 0;
            good = (add(&w->received, buffer, (size_t)got) || fail(w, "No memory")) && unpack(w);
            if (got < READ) break;
        }
        if (good && got == STREAM_END) good = fail(w, "The connection broke off");
        const Uint64 now = SDL_GetTicks();
        if (full) heard = now;
        if (good && !asked && now - heard > w->heartbeat) {
            asked = now;
            good = frame(w, PING, "byward", 6);
        } else if (good && asked && now - asked > w->heartbeat)
            good = fail(w, "The server is silent");
        if (good) stream_wait(w->stream, w->unsent.size > 0, TICK);
    }
    /* The answer to a goodbye, if it leaves at once. */
    if (!good && w->unsent.size) stream_write(w->stream, w->unsent.data, w->unsent.size);
    free(buffer);
}

static int SDLCALL run(void *context)
{
    Wire *w = context;
    if (begin(w)) talk(w);
    stream_close(w->stream);
    SDL_LockMutex(w->lock);
    w->state = WIRE_CLOSED;
    memcpy(w->error, w->why, sizeof w->error);
    SDL_UnlockMutex(w->lock);
    let_go(w);
    return 0;
}

/* ---- The owner -------------------------------------------------------------------------------- */

Wire *wire_open(const WireAddress *address, const WireOptions *options)
{
    Wire *w = calloc(1, sizeof *w);
    if (!w) return NULL;
    const WireOptions o = options ? *options : (WireOptions){0};
    w->address = *address;
    w->largest = o.largest ? o.largest : LARGEST;
    w->patience = o.patience ? o.patience : 6000;
    w->heartbeat = o.heartbeat ? o.heartbeat : 20000;
    w->distant = o.distant;
    if (o.authority) w->authority = malloc(strlen(o.authority) + 1);
    if (w->authority) strcpy(w->authority, o.authority);
    w->holders = 2;
    w->lock = SDL_CreateMutex();
    SDL_Thread *thread = w->lock && (w->authority || !o.authority) ? SDL_CreateThread(run, "wire", w) : NULL;
    if (!thread) {
        if (w->lock) SDL_DestroyMutex(w->lock);
        free(w->authority);
        free(w);
        return NULL;
    }
    SDL_DetachThread(thread);
    return w;
}

WireState wire_state(Wire *w)
{
    SDL_LockMutex(w->lock);
    const WireState state = w->state;
    SDL_UnlockMutex(w->lock);
    return state;
}

bool wire_secure(Wire *w)
{
    SDL_LockMutex(w->lock);
    const bool secure = w->secure;
    SDL_UnlockMutex(w->lock);
    return secure;
}

bool wire_bare(Wire *w)
{
    SDL_LockMutex(w->lock);
    const bool bare = w->bare;
    SDL_UnlockMutex(w->lock);
    return bare;
}

void wire_error(Wire *w, char *text, size_t size)
{
    SDL_LockMutex(w->lock);
    snprintf(text, size, "%s", w->error);
    SDL_UnlockMutex(w->lock);
}

bool wire_send(Wire *w, const char *text, size_t size)
{
    char *copy = malloc(size + 1);
    if (!copy) return false;
    memcpy(copy, text, size);
    SDL_LockMutex(w->lock);
    const bool open = w->state != WIRE_CLOSED;
    const bool good = open && push(&w->out, copy, size);
    SDL_UnlockMutex(w->lock);
    if (!open) free(copy);
    return good;
}

char *wire_take(Wire *w, size_t *size)
{
    SDL_LockMutex(w->lock);
    size_t bytes = 0;
    char *text = pop(&w->in, &bytes);
    w->waiting -= bytes;
    SDL_UnlockMutex(w->lock);
    if (size) *size = bytes;
    return text;
}

void wire_close(Wire *w, unsigned patience)
{
    if (!w) return;
    SDL_LockMutex(w->lock);
    w->leaving = true;
    SDL_UnlockMutex(w->lock);
    for (const Uint64 end = SDL_GetTicks() + patience; patience && wire_state(w) == WIRE_OPEN && SDL_GetTicks() < end;) SDL_Delay(5);
    let_go(w);
}
