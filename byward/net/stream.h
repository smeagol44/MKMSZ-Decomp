#ifndef BYWARD_STREAM_H
#define BYWARD_STREAM_H
/* Bytes to and from a server, with or without TLS. Nothing here waits, except
 * for the name of the host and in stream_wait. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct Stream Stream;
enum { STREAM_AGAIN = 0, STREAM_END = -1 };
typedef struct {
    char *error; /* filled in when something fails */
    size_t error_size;
    unsigned patience;
    const char *authority;
    /* Asked now and then: whether to give up. */
    bool (*gone)(void *);
    void *context;
    /* Why it failed: nobody is there, or the certificate was refused. */
    bool unreached, distrusted;
} StreamCall;

Stream *stream_open(const char *host, unsigned short port, bool secure, StreamCall *call);
/* How many bytes went, STREAM_AGAIN or STREAM_END. */
int stream_read(Stream *s, uint8_t *to, size_t size);
int stream_write(Stream *s, const uint8_t *from, size_t size);
/* Until something can be read, or written too if `write`. */
void stream_wait(Stream *s, bool write, unsigned milliseconds);
void stream_close(Stream *s);
/* Unpredictable bytes. */
bool stream_random(uint8_t *to, size_t size);
/* The answer that proves a websocket server, in base64. */
bool stream_accept(const char *key, char answer[32]);
/* TLS keeps some state for all connections, each of which may have a thread. */
void stream_enter(void);
void stream_leave(void);
bool stream_base64(const uint8_t *from, size_t size, char *to, size_t room);
#endif
