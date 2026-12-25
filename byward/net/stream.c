#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <wincrypt.h>
typedef SOCKET Socket;
#define NO_SOCKET INVALID_SOCKET
#else
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
typedef int Socket;
#define NO_SOCKET (-1)
#endif
#include "stream.h"
#include <SDL3/SDL.h>
#include <mbedtls/base64.h>
#include <mbedtls/net_sockets.h>
#include <mbedtls/sha1.h>
#include <mbedtls/ssl.h>
#include <mbedtls/x509_crt.h>
#include <psa/crypto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Stream {
    Socket socket;
    bool secure, began;
    mbedtls_ssl_context tls;
    mbedtls_ssl_config config;
    mbedtls_x509_crt trusted;
};

/* The library behind TLS keeps some state for all connections. One of them may
 * still say goodbye while the next one begins, each on its own thread. */
static SDL_Mutex *shared(void)
{
    static SDL_InitState once;
    static SDL_Mutex *mutex;
    if (SDL_ShouldInit(&once)) SDL_SetInitialized(&once, (mutex = SDL_CreateMutex()) != NULL);
    return mutex;
}

void stream_enter(void)
{
    SDL_LockMutex(shared());
}

void stream_leave(void)
{
    SDL_UnlockMutex(shared());
}

/* ---- The system's sockets ------------------------------------------------ */

#ifdef _WIN32
static bool sockets_ready(void)
{
    static SDL_InitState once;
    if (SDL_ShouldInit(&once)) {
        WSADATA data;
        SDL_SetInitialized(&once, !WSAStartup(MAKEWORD(2, 2), &data));
    }
    return SDL_GetAtomicInt(&once.status) == SDL_INIT_STATUS_INITIALIZED;
}

static bool would_wait(void)
{
    return WSAGetLastError() == WSAEWOULDBLOCK;
}

static void shut(Socket s)
{
    closesocket(s);
}

static bool never_waits(Socket s)
{
    u_long on = 1;
    return !ioctlsocket(s, FIONBIO, &on);
}
#define poll WSAPoll
#else
static bool sockets_ready(void)
{
    return true;
}

static bool would_wait(void)
{
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR || errno == EINPROGRESS;
}

static void shut(Socket s)
{
    close(s);
}

static bool never_waits(Socket s)
{
    return fcntl(s, F_SETFL, fcntl(s, F_GETFL, 0) | O_NONBLOCK) != -1;
}
#endif
#ifdef MSG_NOSIGNAL
enum { SEND_FLAGS = MSG_NOSIGNAL };
#else
enum { SEND_FLAGS = 0 };
#endif

static bool wait_for(Socket s, short what, unsigned milliseconds)
{
    struct pollfd p = {.fd = s, .events = what};
    return poll(&p, 1, (int)milliseconds) > 0;
}

static int plain_read(Stream *s, uint8_t *to, size_t size)
{
    const int n = (int)recv(s->socket, (void *)to, size > 1 << 20 ? 1 << 20 : (int)size, 0);
    return n > 0 ? n : n < 0 && would_wait() ? STREAM_AGAIN : STREAM_END;
}

static int plain_write(Stream *s, const uint8_t *from, size_t size)
{
    const int n = (int)send(s->socket, (const void *)from, size > 1 << 20 ? 1 << 20 : (int)size, SEND_FLAGS);
    return n > 0 ? n : n < 0 && would_wait() ? STREAM_AGAIN : STREAM_END;
}

static bool give_up(const StreamCall *call)
{
    return call->gone && call->gone(call->context);
}

static Socket reach(const char *host, unsigned short port, StreamCall *call)
{
    struct addrinfo hints = {.ai_family = AF_UNSPEC, .ai_socktype = SOCK_STREAM, .ai_protocol = IPPROTO_TCP}, *list = NULL;
    char service[8];
    snprintf(service, sizeof service, "%u", port);
    if (!sockets_ready() || getaddrinfo(host, service, &hints, &list) || !list) {
        snprintf(call->error, call->error_size, "No computer has the name %.100s", host);
        return NO_SOCKET;
    }
    snprintf(call->error, call->error_size, "Nobody answers at %.100s, port %u", host, port);
    for (const struct addrinfo *a = list; a && !give_up(call); a = a->ai_next) {
        const Socket s = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
        if (s == NO_SOCKET) continue;
        if (never_waits(s)) {
            bool there = !connect(s, a->ai_addr, (int)a->ai_addrlen);
            if (!there && would_wait()) {
                const Uint64 end = SDL_GetTicks() + call->patience;
                while (!wait_for(s, POLLOUT, 50) && SDL_GetTicks() < end && !give_up(call));
                int problem = 1;
                socklen_t size = sizeof problem;
                there = wait_for(s, POLLOUT, 0) && !getsockopt(s, SOL_SOCKET, SO_ERROR, (void *)&problem, &size) && !problem;
            }
            if (there) {
                const int on = 1;
                setsockopt(s, IPPROTO_TCP, TCP_NODELAY, (const void *)&on, sizeof on);
                freeaddrinfo(list);
                *call->error = 0;
                return s;
            }
        }
        shut(s);
    }
    freeaddrinfo(list);
    return NO_SOCKET;
}

/* ---- Whom to trust --------------------------------------------------------- */

#ifdef _WIN32
/* Windows fetches many of its roots only when somebody asks for them, so it
 * has to judge the certificate itself. */
static bool system_trusts(const mbedtls_x509_crt *peer, const char *host)
{
    wchar_t name[256];
    const HCERTSTORE store = CertOpenStore(CERT_STORE_PROV_MEMORY, 0, 0, 0, NULL);
    PCCERT_CONTEXT first = NULL;
    PCCERT_CHAIN_CONTEXT chain = NULL;
    bool good = store && peer && MultiByteToWideChar(CP_UTF8, 0, host, -1, name, 256) > 0;
    for (const mbedtls_x509_crt *c = peer; good && c; c = c->next)
        good = CertAddEncodedCertificateToStore(store, X509_ASN_ENCODING, c->raw.p, (DWORD)c->raw.len, CERT_STORE_ADD_ALWAYS,
                                                first ? NULL : &first);
    if (good) {
        LPSTR usage = (LPSTR)szOID_PKIX_KP_SERVER_AUTH;
        CERT_CHAIN_PARA para = {.cbSize = sizeof para};
        para.RequestedUsage.dwType = USAGE_MATCH_TYPE_OR;
        para.RequestedUsage.Usage.cUsageIdentifier = 1;
        para.RequestedUsage.Usage.rgpszUsageIdentifier = &usage;
        good = CertGetCertificateChain(NULL, first, NULL, store, &para, 0, NULL, &chain);
    }
    if (good) {
        SSL_EXTRA_CERT_CHAIN_POLICY_PARA extra = {.dwAuthType = AUTHTYPE_SERVER, .pwszServerName = name};
        extra.cbSize = sizeof extra;
        CERT_CHAIN_POLICY_PARA policy = {.cbSize = sizeof policy, .pvExtraPolicyPara = &extra};
        CERT_CHAIN_POLICY_STATUS status = {.cbSize = sizeof status};
        good = CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, chain, &policy, &status) && !status.dwError;
    }
    if (chain) CertFreeCertificateChain(chain);
    if (first) CertFreeCertificateContext(first);
    if (store) CertCloseStore(store, 0);
    return good;
}
#else
static bool load_system(mbedtls_x509_crt *trusted)
{
    static const char *const places[] = {
        "/etc/ssl/certs/ca-certificates.crt",                 /* Debian, Arch, SteamOS */
        "/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem", /* Fedora */
        "/etc/pki/tls/certs/ca-bundle.crt", "/etc/ssl/ca-bundle.pem", /* openSUSE */
        "/etc/ssl/cert.pem"};
    const char *own = getenv("SSL_CERT_FILE");
    if (own && *own) return mbedtls_x509_crt_parse_file(trusted, own) >= 0 && trusted->raw.p;
    for (unsigned i = 0; i < sizeof places / sizeof *places; ++i)
        /* A positive number counts those of a kind that it doesn't know. */
        if (mbedtls_x509_crt_parse_file(trusted, places[i]) >= 0 && trusted->raw.p) return true;
    return false;
}
#endif

/* ---- TLS --------------------------------------------------------------------- */

static int draw(void *context, unsigned char *to, size_t size)
{
    (void)context;
    return psa_generate_random(to, size) == PSA_SUCCESS ? 0 : MBEDTLS_ERR_SSL_INTERNAL_ERROR;
}

static int tls_send(void *context, const unsigned char *from, size_t size)
{
    const int n = plain_write(context, from, size);
    return n > 0 ? n : n == STREAM_AGAIN ? MBEDTLS_ERR_SSL_WANT_WRITE : MBEDTLS_ERR_NET_CONN_RESET;
}

static int tls_receive(void *context, unsigned char *to, size_t size)
{
    const int n = plain_read(context, to, size);
    return n > 0 ? n : n == STREAM_AGAIN ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_NET_CONN_RESET;
}

static bool wants(int result)
{
    return result == MBEDTLS_ERR_SSL_WANT_READ || result == MBEDTLS_ERR_SSL_WANT_WRITE ||
           result == MBEDTLS_ERR_SSL_RECEIVED_NEW_SESSION_TICKET;
}

static bool prepare(Stream *s, const char *host, StreamCall *call)
{
    bool ours = call->authority != NULL; /* our library decides, and not the system */
    mbedtls_ssl_init(&s->tls);
    mbedtls_ssl_config_init(&s->config);
    mbedtls_x509_crt_init(&s->trusted);
    s->secure = true;
    if (call->authority && (mbedtls_x509_crt_parse_file(&s->trusted, call->authority) || !s->trusted.raw.p)) {
        snprintf(call->error, call->error_size, "The file with the certificates can't be read");
        call->distrusted = true;
        return false;
    }
#ifndef _WIN32
    if (!ours && !load_system(&s->trusted)) {
        snprintf(call->error, call->error_size, "This system has no list of certificates to check the server with");
        call->distrusted = true;
        return false;
    }
    ours = true; /* with the system's list */
#endif
    snprintf(call->error, call->error_size, "The secure connection to %.100s failed", host);
    if (psa_crypto_init() != PSA_SUCCESS ||
        mbedtls_ssl_config_defaults(&s->config, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT))
        return false;
    mbedtls_ssl_conf_rng(&s->config, draw, NULL);
    mbedtls_ssl_conf_ca_chain(&s->config, &s->trusted, NULL);
    mbedtls_ssl_conf_authmode(&s->config, ours ? MBEDTLS_SSL_VERIFY_REQUIRED : MBEDTLS_SSL_VERIFY_NONE);
    if (mbedtls_ssl_setup(&s->tls, &s->config) || mbedtls_ssl_set_hostname(&s->tls, host)) return false;
    mbedtls_ssl_set_bio(&s->tls, s, tls_send, tls_receive, NULL);
    return true;
}

static int shake(Stream *s)
{
    stream_enter();
    const int result = mbedtls_ssl_handshake(&s->tls);
    stream_leave();
    return result;
}

static bool shake_hands(Stream *s, const char *host, StreamCall *call)
{
    stream_enter();
    const bool ready = prepare(s, host, call);
    stream_leave();
    if (!ready) return false;
    const Uint64 end = SDL_GetTicks() + call->patience;
    int result;
    while (wants(result = shake(s))) {
        if (SDL_GetTicks() > end || give_up(call)) return false;
        wait_for(s->socket, result == MBEDTLS_ERR_SSL_WANT_WRITE ? POLLOUT : POLLIN, 50);
    }
    bool trusted = result != MBEDTLS_ERR_X509_CERT_VERIFY_FAILED;
#ifdef _WIN32
    if (!call->authority && !result) trusted = system_trusts(mbedtls_ssl_get_peer_cert(&s->tls), host);
#endif
    if (!trusted) {
        snprintf(call->error, call->error_size, "The certificate of %.100s can't be trusted", host);
        call->distrusted = true;
    }
    if (result || !trusted) return false;
    *call->error = 0;
    return s->began = true;
}

/* ---- Both ---------------------------------------------------------------------- */

Stream *stream_open(const char *host, unsigned short port, bool secure, StreamCall *call)
{
    call->unreached = call->distrusted = false;
    Stream *s = calloc(1, sizeof *s);
    if (!s) {
        snprintf(call->error, call->error_size, "No memory");
        return NULL;
    }
    s->socket = reach(host, port, call);
    call->unreached = s->socket == NO_SOCKET;
    if (!call->unreached && (!secure || shake_hands(s, host, call))) return s;
    stream_close(s);
    return NULL;
}

int stream_read(Stream *s, uint8_t *to, size_t size)
{
    if (!s->secure) return plain_read(s, to, size);
    stream_enter();
    const int n = mbedtls_ssl_read(&s->tls, to, size);
    stream_leave();
    return n > 0 ? n : wants(n) ? STREAM_AGAIN : STREAM_END;
}

int stream_write(Stream *s, const uint8_t *from, size_t size)
{
    if (!s->secure) return plain_write(s, from, size);
    stream_enter();
    const int n = mbedtls_ssl_write(&s->tls, from, size);
    stream_leave();
    return n > 0 ? n : wants(n) ? STREAM_AGAIN : STREAM_END;
}

void stream_wait(Stream *s, bool write, unsigned milliseconds)
{
    if (s->secure && mbedtls_ssl_get_bytes_avail(&s->tls)) return;
    wait_for(s->socket, (short)(write ? POLLIN | POLLOUT : POLLIN), milliseconds);
}

void stream_close(Stream *s)
{
    if (!s) return;
    if (s->secure) {
        stream_enter();
        if (s->began) mbedtls_ssl_close_notify(&s->tls);
        mbedtls_ssl_free(&s->tls);
        mbedtls_ssl_config_free(&s->config);
        mbedtls_x509_crt_free(&s->trusted);
        stream_leave();
    }
    if (s->socket != NO_SOCKET) shut(s->socket);
    free(s);
}

bool stream_random(uint8_t *to, size_t size)
{
    stream_enter();
    const bool good = psa_crypto_init() == PSA_SUCCESS && psa_generate_random(to, size) == PSA_SUCCESS;
    stream_leave();
    return good;
}

bool stream_base64(const uint8_t *from, size_t size, char *to, size_t room)
{
    size_t n;
    return !mbedtls_base64_encode((unsigned char *)to, room, &n, from, size);
}

bool stream_accept(const char *key, char answer[32])
{
    char both[96];
    uint8_t digest[20];
    const int n = snprintf(both, sizeof both, "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", key);
    return n > 0 && n < (int)sizeof both && !mbedtls_sha1((const unsigned char *)both, (size_t)n, digest) &&
           stream_base64(digest, sizeof digest, answer, 32);
}
