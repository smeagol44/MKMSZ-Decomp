#ifndef BYWARD_WIRE_H
#define BYWARD_WIRE_H
/* A websocket to a server (RFC 6455), with or without TLS. A thread of its own
 * does all of the waiting, so none of these functions keeps a game from its
 * next picture. */
#include <stdbool.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum { WIRE_ANY, WIRE_PLAIN, WIRE_SECURE } WireScheme;
enum { WIRE_HOST = 254, WIRE_PATH = 200, WIRE_ERROR = 160 };
typedef struct {
    WireScheme scheme; /* WIRE_ANY: none was given */
    char host[WIRE_HOST], path[WIRE_PATH];
    unsigned short port;
} WireAddress;
/* "host", "host:port", "[::1]:port", "ws://host:port/path" or "wss://...".
 * False if it can't be one. */
bool wire_address(const char *text, unsigned short port, WireAddress *address);
/* A computer in the same room: this one, or one with a private address. */
bool wire_near(const char *host);

typedef struct {
    size_t largest;         /* of a received message, 0: 64 MiB */
    const char *authority;  /* a PEM file to trust in place of the system's certificates, or NULL */
    unsigned patience;      /* milliseconds for each step of connecting, 0: 6000 */
    unsigned heartbeat;     /* milliseconds of silence until it asks for a sign of life, 0: 20000 */
    bool distant;           /* not nearby, although the address looks like it, such as a tunnel's */
} WireOptions;

typedef enum { WIRE_CONNECTING, WIRE_OPEN, WIRE_CLOSED } WireState;
typedef struct Wire Wire;
/* Without a scheme it is TLS, except nearby, where it first tries without. It
 * never goes from TLS to none by itself: that takes ws:// in the address, which
 * is for a person to decide. NULL: no memory or no thread. */
Wire *wire_open(const WireAddress *address, const WireOptions *options);
WireState wire_state(Wire *wire);
/* Once it is open: which way it went. */
bool wire_secure(Wire *wire);
/* Once it is closed: somebody is there, but TLS came to nothing for another
 * reason than the certificate, and the address didn't ask for it. The server may
 * have none. */
bool wire_bare(Wire *wire);
/* Why it is closed, in words for a person. Empty before. */
void wire_error(Wire *wire, char *text, size_t size);
/* Text in UTF-8. False once it is closed. What is sent while it still
 * connects goes out as soon as it is open. */
bool wire_send(Wire *wire, const char *text, size_t size);
/* The next message, to be released with free(), with a zero behind it. NULL if
 * there is none now. Those from before the end can still be taken. */
char *wire_take(Wire *wire, size_t *size);
/* Says goodbye and lets go. It waits up to `patience` milliseconds for what
 * was sent to leave, which matters before the program ends. */
void wire_close(Wire *wire, unsigned patience);
#ifdef __cplusplus
}
#endif
#endif
