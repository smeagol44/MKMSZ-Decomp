/* The websocket against a small server of its own, with and without TLS. The
 * certificates are made here, for this run alone. The argument is a folder for
 * them. `--public HOST` instead asks a real server whether the system's
 * certificates are accepted, which needs the internet. */
#include "../net/stream.h"
#include <byward/deflate.h>
#include <byward/wire.h>
#include <SDL3/SDL.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/pk.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <psa/crypto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;
#define CHECK(what) \
    do { \
        if (!(what)) { \
            fprintf(stderr, "wire.c:%d: %s\n", __LINE__, #what); \
            ++failures; \
        } \
    } while (0)

/* ---- Addresses ----------------------------------------------------------------- */

static void addresses(void)
{
    static const struct {
        const char *text, *host, *path;
        unsigned short port;
        WireScheme scheme;
    } good[] = {
        {"example.org", "example.org", "/", 38281, WIRE_ANY},
        {"  example.org:1234 ", "example.org", "/", 1234, WIRE_ANY},
        {"ws://localhost:80/room/5", "localhost", "/room/5", 80, WIRE_PLAIN},
        {"WSS://10.0.0.7", "10.0.0.7", "/", 38281, WIRE_SECURE},
        {"[::1]:99", "::1", "/", 99, WIRE_ANY},
        {"wss://[2001:db8::2]", "2001:db8::2", "/", 38281, WIRE_SECURE},
    };
    static const char *const bad[] = {"", " ", ":5", "host:", "host:0", "host:65536", "host:12x", "http://host", "a b", "::1", "[::1", "[::1]5",
                                      "name@host", "host\r\nEvil: 1", "ws://"};
    WireAddress a;
    for (unsigned i = 0; i < sizeof good / sizeof *good; ++i)
        CHECK(wire_address(good[i].text, 38281, &a) && !strcmp(a.host, good[i].host) && !strcmp(a.path, good[i].path) &&
              a.port == good[i].port && a.scheme == good[i].scheme);
    for (unsigned i = 0; i < sizeof bad / sizeof *bad; ++i)
        if (wire_address(bad[i], 38281, &a)) {
            fprintf(stderr, "accepted \"%s\"\n", bad[i]);
            ++failures;
        }
    CHECK(wire_near("localhost") && wire_near("127.0.0.1") && wire_near("192.168.1.4") && wire_near("172.20.0.1") && wire_near("::1") && wire_near("steamdeck"));
    CHECK(!wire_near("archipelago.gg") && !wire_near("8.8.8.8") && !wire_near("172.32.0.1") && !wire_near("2001:db8::2") && !wire_near("127.1"));
}

/* ---- The server ------------------------------------------------------------------- */

typedef struct {
    mbedtls_net_context door;
    unsigned short port;
    bool secure;
    SDL_AtomicInt stop, visits, asked, parted; /* asked: for a websocket. parted: how often it heard the last words */
    mbedtls_x509_crt chain;
    mbedtls_pk_context key;
} Server;
typedef struct {
    Server *server;
    mbedtls_net_context net;
    mbedtls_ssl_context tls;
    uint8_t held[1 << 20];
    size_t size;
    char big[200001], back[1 << 20];
} Guest;

static int draw(void *context, unsigned char *to, size_t size)
{
    (void)context;
    return psa_generate_random(to, size) == PSA_SUCCESS ? 0 : -1;
}

static bool wants(int n)
{
    return n == MBEDTLS_ERR_SSL_WANT_READ || n == MBEDTLS_ERR_SSL_WANT_WRITE;
}

static bool give(Guest *g, const void *data, size_t size)
{
    const uint8_t *p = data;
    while (size && !SDL_GetAtomicInt(&g->server->stop)) {
        stream_enter();
        const int n = g->server->secure ? mbedtls_ssl_write(&g->tls, p, size) : mbedtls_net_send(&g->net, p, size);
        stream_leave();
        if (n > 0) {
            p += n;
            size -= (size_t)n;
        } else if (wants(n)) SDL_Delay(1);
        else return false;
    }
    return !size;
}

/* More bytes. False at the end. */
static bool more(Guest *g)
{
    while (!SDL_GetAtomicInt(&g->server->stop)) {
        stream_enter();
        const int n = g->server->secure ? mbedtls_ssl_read(&g->tls, g->held + g->size, sizeof g->held - g->size)
                                        : mbedtls_net_recv(&g->net, g->held + g->size, sizeof g->held - g->size);
        stream_leave();
        if (n > 0) {
            g->size += (size_t)n;
            return true;
        }
        if (!wants(n)) return false;
        SDL_Delay(1);
    }
    return false;
}

static bool give_frame(Guest *g, unsigned first, const void *data, size_t size)
{
    uint8_t head[10] = {(uint8_t)first, (uint8_t)size};
    unsigned n = 2;
    if (size > 125) {
        const unsigned wide = size > 0xffff ? 8 : 2;
        head[1] = wide == 8 ? 127 : 126;
        for (unsigned i = 0; i < wide; ++i) head[n++] = (uint8_t)((uint64_t)size >> 8 * (wide - 1 - i));
    }
    return give(g, head, n) && give(g, data, size);
}

/* One frame of the client's, unmasked. Returns its kind, or -1. */
static int take_frame(Guest *g, char *to, size_t *size)
{
    for (;;) {
        const uint8_t *p = g->held;
        size_t head = 2, n = g->size > 1 ? p[1] & 127 : 0;
        const size_t wide = n == 127 ? 8 : n == 126 ? 2 : 0;
        if (g->size >= 2 + wide && g->size > 1) {
            if (wide)
                for (n = 0; head < 2 + wide; ++head) n = n << 8 | p[head];
            if (g->size >= head + 4 + n) {
                const int kind = p[1] & 0x80 && p[0] & 0x80 ? p[0] & 15 : -1;
                for (size_t i = 0; i < n; ++i) to[i] = (char)(p[head + 4 + i] ^ p[head + (i & 3)]);
                to[n] = 0;
                *size = n;
                g->size -= head + 4 + n;
                memmove(g->held, g->held + head + 4 + n, g->size);
                return kind;
            }
        }
        if (!more(g)) return -1;
    }
}

/* What zlib makes of short_text, without the last four bytes, as the usual
 * servers send it. */
static const char short_text[] = "[{\"cmd\":\"short\",\"again\":\"short short\"}]";
static const uint8_t short_packed[] = {
    0x8a, 0xae, 0x56, 0x4a, 0xce, 0x4d, 0x51, 0xb2, 0x52, 0x2a, 0xce, 0xc8, 0x2f, 0x2a, 0x51, 0xd2, 0x51,
    0x4a, 0x4c, 0x4f, 0xcc, 0xcc, 0x83, 0xf1, 0x15, 0x20, 0xa2, 0xb5, 0xb1, 0x00, 0x00};

static bool give_packed(Guest *g, const char *text)
{
    size_t size;
    uint8_t *data = deflate_bytes((const uint8_t *)text, strlen(text), &size);
    const bool good = data && give_frame(g, 0xc1, data, size);
    free(data);
    return good;
}

static const char letters[] = "abcdefghijklmnopqrstuvwxyz";

static void serve(Guest *g)
{
    char path[64] = "", key[32] = "", answer[32], text[400];
    char *big = g->big, *back = g->back;
    size_t size;
    do {
        if (!more(g)) return;
        g->held[g->size] = 0;
    } while (!strstr((char *)g->held, "\r\n\r\n"));
    const char *k = strstr((char *)g->held, "Sec-WebSocket-Key: ");
    if (!k || sscanf((char *)g->held, "GET %63s HTTP/1.1", path) != 1 || sscanf(k + 19, "%31s", key) != 1 || !stream_accept(key, answer)) return;
    SDL_AddAtomicInt(&g->server->asked, 1);
    g->size = 0;
    if (!strcmp(path, "/page")) {
        static const char page[] = "HTTP/1.1 200 OK\r\nContent-Length: 0\r\n\r\n";
        give(g, page, sizeof page - 1);
        return;
    }
    const bool packs = strcmp(path, "/unpacked") != 0;
    snprintf(text, sizeof text, "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n%s\r\n",
             strcmp(path, "/liar") ? answer : "AAAAAAAAAAAAAAAAAAAAAAAAAAA=",
             packs ? "Sec-WebSocket-Extensions: permessage-deflate; server_no_context_takeover; client_no_context_takeover\r\n" : "");
    /* The first message comes in the same packet as the answer. */
    const size_t n = strlen(text);
    text[n] = (char)0x81;
    text[n + 1] = 5;
    memcpy(text + n + 2, "hello", 5);
    if (!give(g, text, n + 7)) return;
    if (!strcmp(path, "/masked")) give(g, "\x81\x81\0\0\0\0?", 7);
    if (!strcmp(path, "/broken")) return;
    if (!strcmp(path, "/silent")) {
        while (more(g)) g->size = 0;
        return;
    }
    for (int kind; (kind = take_frame(g, back, &size)) >= 0;) {
        if (kind == 8) {
            give_frame(g, 0x88, back, size);
            return;
        }
        if (kind == 9) give_frame(g, 0x8a, back, size);
        if (kind != 1) continue;
        if (!strcmp(back, "last words")) SDL_AddAtomicInt(&g->server->parted, 1);
        if (!strcmp(back, "pieces")) {
            give_frame(g, 0x01, "one ", 4);
            give_frame(g, 0x89, "?", 1);
            give_frame(g, 0x00, "two ", 4);
            give_frame(g, 0x80, "three", 5);
            if (take_frame(g, back, &size) != 10 || strcmp(back, "?")) return;
        } else if (!strcmp(back, "packed")) {
            for (size_t i = 0; i < 200000; ++i) big[i] = letters[i * i % 26];
            big[200000] = 0;
            give_packed(g, big);
            give_frame(g, 0xc1, short_packed, sizeof short_packed);
        } else if (!strcmp(back, "damaged"))
            give_frame(g, 0xc1, "\x07\xff\xff", 3);
        else if (!strcmp(back, "leave")) {
            give_frame(g, 0x88, "\x03\xe8" "enough", 8);
            return;
        } else
            give_frame(g, 0x81, back, size);
    }
}

static int SDLCALL host(void *context)
{
    Server *s = context;
    Guest *g = malloc(sizeof *g);
    mbedtls_ssl_config config;
    mbedtls_ssl_config_init(&config);
    if (s->secure) {
        stream_enter();
        CHECK(!mbedtls_ssl_config_defaults(&config, MBEDTLS_SSL_IS_SERVER, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT));
        mbedtls_ssl_conf_rng(&config, draw, NULL);
        CHECK(!mbedtls_ssl_conf_own_cert(&config, &s->chain, &s->key));
        stream_leave();
    }
    while (!SDL_GetAtomicInt(&s->stop)) {
        memset(g, 0, sizeof *g);
        g->server = s;
        mbedtls_net_init(&g->net);
        if (mbedtls_net_accept(&s->door, &g->net, NULL, 0, NULL)) {
            SDL_Delay(2);
            continue;
        }
        SDL_AddAtomicInt(&s->visits, 1);
        mbedtls_net_set_nonblock(&g->net);
        bool good = true;
        if (s->secure) {
            int n;
            stream_enter();
            mbedtls_ssl_init(&g->tls);
            mbedtls_ssl_setup(&g->tls, &config);
            mbedtls_ssl_set_bio(&g->tls, &g->net, mbedtls_net_send, mbedtls_net_recv, NULL);
            stream_leave();
            do {
                stream_enter();
                n = mbedtls_ssl_handshake(&g->tls);
                stream_leave();
                if (wants(n)) SDL_Delay(1);
            } while (wants(n) && !SDL_GetAtomicInt(&s->stop));
            good = !n;
        }
        if (good) serve(g);
        if (s->secure) {
            stream_enter();
            mbedtls_ssl_free(&g->tls);
            stream_leave();
        }
        mbedtls_net_free(&g->net);
    }
    mbedtls_ssl_config_free(&config);
    free(g);
    return 0;
}

static SDL_Thread *start(Server *s, unsigned short port)
{
    char text[8];
    mbedtls_net_init(&s->door);
    for (int i = 0; i < 50; ++i) {
        s->port = (unsigned short)(port + i);
        snprintf(text, sizeof text, "%u", s->port);
        if (!mbedtls_net_bind(&s->door, "127.0.0.1", text, MBEDTLS_NET_PROTO_TCP)) break;
        s->port = 0;
    }
    mbedtls_net_set_nonblock(&s->door);
    return s->port ? SDL_CreateThread(host, "server", s) : NULL;
}

/* ---- Certificates --------------------------------------------------------------------- */

static bool make_key(mbedtls_pk_context *key)
{
    psa_key_attributes_t a = PSA_KEY_ATTRIBUTES_INIT;
    psa_key_id_t id = 0;
    psa_set_key_type(&a, PSA_KEY_TYPE_ECC_KEY_PAIR(PSA_ECC_FAMILY_SECP_R1));
    psa_set_key_bits(&a, 256);
    psa_set_key_usage_flags(&a, PSA_KEY_USAGE_SIGN_HASH | PSA_KEY_USAGE_EXPORT);
    psa_set_key_algorithm(&a, PSA_ALG_ECDSA(PSA_ALG_ANY_HASH));
    mbedtls_pk_init(key);
    return psa_generate_key(&a, &id) == PSA_SUCCESS && !mbedtls_pk_copy_from_psa(id, key);
}

static bool make_certificate(mbedtls_pk_context *key, const char *name, mbedtls_x509_crt *to, const char *path)
{
    static unsigned char pem[4096];
    char subject[80];
    unsigned char serial = 1;
    mbedtls_x509write_cert c;
    mbedtls_x509_san_list san = {.node = {.type = MBEDTLS_X509_SAN_DNS_NAME}};
    san.node.san.unstructured_name.p = (unsigned char *)(uintptr_t)name;
    san.node.san.unstructured_name.len = strlen(name);
    snprintf(subject, sizeof subject, "CN=%s", name);
    mbedtls_x509write_crt_init(&c);
    mbedtls_x509write_crt_set_version(&c, MBEDTLS_X509_CRT_VERSION_3);
    mbedtls_x509write_crt_set_md_alg(&c, MBEDTLS_MD_SHA256);
    mbedtls_x509write_crt_set_subject_key(&c, key);
    mbedtls_x509write_crt_set_issuer_key(&c, key);
    bool good = !mbedtls_x509write_crt_set_subject_name(&c, subject) && !mbedtls_x509write_crt_set_issuer_name(&c, subject) &&
                !mbedtls_x509write_crt_set_serial_raw(&c, &serial, 1) &&
                !mbedtls_x509write_crt_set_validity(&c, "20200101000000", "20991231235959") &&
                !mbedtls_x509write_crt_set_basic_constraints(&c, 1, 0) && !mbedtls_x509write_crt_set_subject_alternative_name(&c, &san) &&
                !mbedtls_x509write_crt_pem(&c, pem, sizeof pem, draw, NULL);
    mbedtls_x509write_crt_free(&c);
    mbedtls_x509_crt_init(to);
    return good && !mbedtls_x509_crt_parse(to, pem, strlen((char *)pem) + 1) && SDL_SaveFile(path, pem, strlen((char *)pem));
}

/* ---- The client ------------------------------------------------------------------------- */

static Wire *ask(const char *form, unsigned short port, const WireOptions *options)
{
    char text[100];
    WireAddress a;
    snprintf(text, sizeof text, form, port);
    CHECK(wire_address(text, 0, &a));
    return wire_open(&a, options);
}

static char *wait_text(Wire *w)
{
    char *text = NULL;
    for (int i = 0; i < 4000 && !(text = wire_take(w, NULL)); ++i) {
        if (wire_state(w) == WIRE_CLOSED) return wire_take(w, NULL);
        SDL_Delay(2);
    }
    return text;
}

static bool hears(Wire *w, const char *want)
{
    char *text = wait_text(w);
    const bool same = text && !strcmp(text, want);
    if (!same) fprintf(stderr, "heard \"%.60s\" instead of \"%.60s\"\n", text ? text : "nothing", want);
    free(text);
    return same;
}

static bool says(Wire *w, const char *text)
{
    return wire_send(w, text, strlen(text));
}

/* It closes, with these words in the reason, and `bare` or not. */
static bool ends_as(Wire *w, const char *want, bool bare)
{
    char why[WIRE_ERROR];
    for (int i = 0; i < 4000 && wire_state(w) != WIRE_CLOSED; ++i) SDL_Delay(2);
    const bool closed = wire_state(w) == WIRE_CLOSED;
    wire_error(w, why, sizeof why);
    const bool same = closed && strstr(why, want) && wire_bare(w) == bare;
    if (!same) fprintf(stderr, "%s \"%s\" instead of \"%s\"\n", closed ? "closed with" : "open:", why, want);
    wire_close(w, 0);
    return same;
}
static bool ends(Wire *w, const char *want) { return ends_as(w, want, false); }

static void talk(Server *s, const char *form, const WireOptions *options, bool secure)
{
    Wire *w = ask(form, s->port, options);
    CHECK(says(w, "early")); /* before it is open */
    CHECK(hears(w, "hello") && hears(w, "early"));
    CHECK(wire_state(w) == WIRE_OPEN && wire_secure(w) == secure);
    CHECK(says(w, "pieces") && hears(w, "one two three"));
    CHECK(says(w, "packed"));
    char *big = wait_text(w);
    bool right = big && strlen(big) == 200000;
    for (size_t i = 0; right && i < 200000; ++i) right = big[i] == letters[i * i % 26];
    CHECK(right);
    free(big);
    CHECK(hears(w, short_text));
    char *mine = malloc(300001);
    memset(mine, 'x', 300000);
    mine[300000] = 0;
    CHECK(says(w, mine) && hears(w, mine));
    free(mine);
    CHECK(says(w, "leave") && ends(w, "enough"));

    /* What is sent just before the end still arrives. */
    const int before = SDL_GetAtomicInt(&s->parted);
    w = ask(form, s->port, options);
    CHECK(hears(w, "hello"));
    CHECK(says(w, "last words"));
    wire_close(w, 2000);
    for (int i = 0; i < 500 && SDL_GetAtomicInt(&s->parted) == before; ++i) SDL_Delay(2);
    CHECK(SDL_GetAtomicInt(&s->parted) == before + 1);
}

static int ask_public(const char *name)
{
    WireAddress a;
    if (!wire_address(name, 443, &a)) return 2;
    a.scheme = WIRE_SECURE;
    Wire *w = wire_open(&a, NULL);
    while (w && wire_state(w) == WIRE_CONNECTING) SDL_Delay(5);
    char why[WIRE_ERROR] = "no memory";
    if (w) wire_error(w, why, sizeof why);
    printf("%s: %s\n", name, why);
    /* It has no websocket, but to say so it had to get past the certificate. */
    return strstr(why, "server of the right kind") ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc == 3 && !strcmp(argv[1], "--public")) return ask_public(argv[2]);
    static char mine[512], other[512];
    static Server plain, secure = {.secure = true}, strange = {.secure = true};
    const WireOptions quick = {.patience = 700, .heartbeat = 150, .largest = 1 << 20};
    WireOptions trusting = quick;
    snprintf(mine, sizeof mine, "%swire_test.pem", argc > 1 ? argv[1] : "");
    snprintf(other, sizeof other, "%swire_other.pem", argc > 1 ? argv[1] : "");
    addresses();
    stream_enter();
    CHECK(psa_crypto_init() == PSA_SUCCESS);
    CHECK(make_key(&secure.key) && make_certificate(&secure.key, "localhost", &secure.chain, mine));
    CHECK(make_key(&strange.key) && make_certificate(&strange.key, "elsewhere.example", &strange.chain, other));
    stream_leave();
    SDL_Thread *threads[] = {start(&plain, 47810), start(&secure, 47880), start(&strange, 47950)};
    CHECK(threads[0] && threads[1] && threads[2]);
    if (failures) return 1;

    WireOptions patient = quick;
    patient.heartbeat = 5000;
    talk(&plain, "ws://127.0.0.1:%u/", &patient, false);
    talk(&plain, "localhost:%u", &patient, false); /* also finds out by itself */
    Wire *w = ask("ws://127.0.0.1:%u/unpacked", plain.port, &quick);
    CHECK(hears(w, "hello") && says(w, "yes") && hears(w, "yes") && says(w, "packed") && ends(w, "protocol"));
    w = ask("ws://127.0.0.1:%u/", plain.port, &quick);
    CHECK(says(w, "damaged") && hears(w, "hello") && ends(w, "damaged"));
    CHECK(ends(ask("ws://127.0.0.1:%u/page", plain.port, &quick), "right kind"));
    CHECK(ends(ask("ws://127.0.0.1:%u/liar", plain.port, &quick), "right kind"));
    CHECK(ends(ask("ws://127.0.0.1:%u/masked", plain.port, &quick), "protocol"));
    CHECK(ends(ask("ws://127.0.0.1:%u/broken", plain.port, &quick), "broke off"));
    CHECK(ends(ask("ws://127.0.0.1:%u/silent", plain.port, &quick), "silent"));
    /* A heartbeat keeps a quiet connection. */
    w = ask("ws://127.0.0.1:%u/", plain.port, &quick);
    CHECK(hears(w, "hello"));
    SDL_Delay(700);
    CHECK(wire_state(w) == WIRE_OPEN);
    wire_close(w, 500);
    CHECK(ends(ask("ws://127.0.0.1:%u/", 1, &quick), "Nobody answers"));

    /* A certificate has to be right in both respects, and nothing goes out
     * without TLS when it isn't. */
    trusting = patient;
    trusting.authority = mine;
    talk(&secure, "wss://localhost:%u", &trusting, true);
    talk(&secure, "localhost:%u", &trusting, true);
    const int visits = SDL_GetAtomicInt(&secure.visits);
    CHECK(ends(ask("wss://localhost:%u", secure.port, &quick), "can't be trusted") || SDL_getenv("BYWARD_NO_CERTIFICATES"));
    trusting.authority = other;
    CHECK(ends(ask("wss://localhost:%u", secure.port, &trusting), "can't be trusted"));
    CHECK(ends(ask("wss://localhost:%u", strange.port, &trusting), "can't be trusted")); /* another name */
    CHECK(SDL_GetAtomicInt(&secure.visits) == visits + 2);
    CHECK(ends(ask("wss://localhost:%u", plain.port, &quick), "secure connection"));
    CHECK(ends(ask("ws://localhost:%u", secure.port, &quick), "right kind"));

    /* A server far away. Without a scheme that means TLS or nothing. What was
     * to be sent stays here, and only the reason tells whether to ask the player. */
    WireOptions distant = quick, trusted = patient;
    distant.distant = trusted.distant = true;
    trusted.authority = mine;
    talk(&secure, "localhost:%u", &trusted, true);
    const int asked = SDL_GetAtomicInt(&plain.asked);
    w = ask("localhost:%u", plain.port, &distant);
    CHECK(says(w, "secret") && ends_as(w, "secure connection", true));
    CHECK(SDL_GetAtomicInt(&plain.asked) == asked);
    CHECK(ends(ask("localhost:%u", strange.port, &trusted), "can't be trusted")); /* another name */
    trusted.authority = other;
    CHECK(ends(ask("localhost:%u", secure.port, &trusted), "can't be trusted"));
    CHECK(ends(ask("localhost:%u", 1, &distant), "Nobody answers"));
    distant.heartbeat = 5000;
    talk(&plain, "ws://localhost:%u", &distant, false);

    /* Leave in every state. */
    for (int i = 0; i < 40; ++i) {
        w = ask(i & 1 ? "localhost:%u" : "ws://localhost:%u", i & 2 ? secure.port : plain.port, &quick);
        SDL_Delay((Uint32)(i % 7));
        wire_close(w, 0);
    }
    SDL_Delay(100);
    SDL_SetAtomicInt(&plain.stop, 1);
    SDL_SetAtomicInt(&secure.stop, 1);
    SDL_SetAtomicInt(&strange.stop, 1);
    for (int i = 0; i < 3; ++i) SDL_WaitThread(threads[i], NULL);
    if (!failures) puts("ok");
    return failures != 0;
}
