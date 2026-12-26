/* A deliberately small crash dump. Only executable-relative instruction
 * offsets, never a stack, heap, registers or even an absolute fault address.
 * Formatting the gameplay report, allocating, locking, unwinding and SDL
 * calls all belong outside the exception path. */
#if defined(__linux__) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE
#endif
#include "faults.h"
#include <stdatomic.h>
#include <stdint.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static HANDLE output = INVALID_HANDLE_VALUE;
static LPTOP_LEVEL_EXCEPTION_FILTER previous;
#else
#include <fcntl.h>
#include <sys/file.h>
#include <signal.h>
#include <unistd.h>
#ifdef __linux__
#include <link.h>
#include <ucontext.h>
#endif
static int output = -1;
#endif

/* A fault can interrupt publication on this or another thread. Freeze
 * publication and consume only the last fully committed page. */
_Static_assert(ATOMIC_INT_LOCK_FREE == 2, "fault reporting needs lock-free atomics");
enum { FROZEN = 2 };
static atomic_int active;
static struct {
    size_t length;
    char text[REPORT_CAPACITY];
} page[2];
static uintptr_t base, end;

void faults_publish(const char *text, size_t length)
{
    int old = atomic_load(&active);
    if (old & FROZEN || length > REPORT_CAPACITY) return;
    int next = old ^ 1;
    memcpy(page[next].text, text, length);
    page[next].length = length;
    atomic_compare_exchange_strong(&active, &old, next);
}

static void emit(const char *p, size_t n)
{
    while (n) {
#ifdef _WIN32
        DWORD sent;
        if (!WriteFile(output, p, (DWORD)n, &sent, NULL) || !sent) break;
#else
        ssize_t sent = write(output, p, n);
        if (sent <= 0) break;
#endif
        p += sent;
        n -= sent;
    }
}

static void field(const char *name, size_t count, uint32_t value)
{
    char digits[8];
    for (int i = 7; i >= 0; --i, value >>= 4) digits[i] = "0123456789abcdef"[value & 15];
    emit(name, count);
    emit(digits, sizeof digits);
}

static void record(uint32_t fault, uint32_t code, uintptr_t pc)
{
    const int index = atomic_fetch_or(&active, FROZEN);
    if (index & FROZEN) return;
    emit(page[index].text, page[index].length);
    field("fault=", 6, fault);
    field(" code=", 6, code);
    if (pc && pc >= base && pc < end) field(" image_offset=", 14, (uint32_t)(pc - base));
    else emit(" image_offset=unknown", 21);
    emit("\n", 1);
}

#ifdef _WIN32
static HANDLE guard = INVALID_HANDLE_VALUE;

bool faults_claim(const char *path)
{
    WCHAR wide[32768];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, 32768)) return false;
    guard = CreateFileW(wide, GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    return guard != INVALID_HANDLE_VALUE;
}

void faults_release(void)
{
    CloseHandle(guard);
    guard = INVALID_HANDLE_VALUE;
}

static LONG WINAPI exception(EXCEPTION_POINTERS *info)
{
    const EXCEPTION_RECORD *e = info->ExceptionRecord;
    record(e->ExceptionCode, e->ExceptionFlags, (uintptr_t)e->ExceptionAddress);
    return previous ? previous(info) : EXCEPTION_CONTINUE_SEARCH;
}

bool faults_open(const char *path)
{
    WCHAR wide[32768];
    if (!MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, path, -1, wide, 32768)) return false;
    output = CreateFileW(wide, GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, NULL);
    if (output == INVALID_HANDLE_VALUE) return false;
    base = (uintptr_t)GetModuleHandleW(NULL);
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *)base;
    const IMAGE_NT_HEADERS *pe = (const IMAGE_NT_HEADERS *)(base + dos->e_lfanew);
    end = base + pe->OptionalHeader.SizeOfImage;
    previous = SetUnhandledExceptionFilter(exception);
    return true;
}

void faults_close(void)
{
    if (output == INVALID_HANDLE_VALUE) return;
    SetUnhandledExceptionFilter(previous);
    CloseHandle(output);
    output = INVALID_HANDLE_VALUE;
}
#else
static int guard = -1;

bool faults_claim(const char *path)
{
    guard = open(path, O_CREAT | O_WRONLY | O_CLOEXEC, 0600);
    if (guard < 0) return false;
    if (flock(guard, LOCK_EX | LOCK_NB) == 0) return true;
    faults_release();
    return false;
}

void faults_release(void)
{
    close(guard);
    guard = -1;
}

static const int signals[] = {SIGSEGV, SIGABRT, SIGILL, SIGFPE, SIGBUS};
static struct sigaction previous[sizeof signals / sizeof signals[0]];
static unsigned installed;

#ifdef __linux__
static int executable(struct dl_phdr_info *info, size_t size, void *context)
{
    (void)size;
    (void)context;
    if (info->dlpi_name && *info->dlpi_name) return 0;
    base = info->dlpi_addr;
    for (unsigned i = 0; i < info->dlpi_phnum; ++i) {
        const ElfW(Phdr) *p = info->dlpi_phdr + i;
        uintptr_t limit = base + p->p_vaddr + p->p_memsz;
        if (p->p_type == PT_LOAD && (p->p_flags & PF_X) && limit > end) end = limit;
    }
    return 1;
}
#endif

static void fatal(int signal, siginfo_t *info, void *context)
{
    uintptr_t pc = 0;
#if defined(__linux__) && defined(__x86_64__) && defined(REG_RIP)
    pc = (uintptr_t)((ucontext_t *)context)->uc_mcontext.gregs[REG_RIP];
#else
    (void)context;
#endif
    record((uint32_t)signal, (uint32_t)info->si_code, pc);
    /* SA_RESETHAND restored the default disposition. Preserve the signal
     * exit status and the OS's own core policy. */
    if (raise(signal)) _exit(128 + signal);
}

void faults_close(void)
{
    while (installed) {
        --installed;
        sigaction(signals[installed], &previous[installed], NULL);
    }
    if (output >= 0) close(output);
    output = -1;
}

bool faults_open(const char *path)
{
    output = open(path, O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
    if (output < 0) return false;
#ifdef __linux__
    dl_iterate_phdr(executable, NULL);
#endif
    struct sigaction action = {0};
    sigemptyset(&action.sa_mask);
    action.sa_sigaction = fatal;
    action.sa_flags = SA_SIGINFO | SA_RESETHAND;
    while (installed < sizeof signals / sizeof signals[0]) {
        if (sigaction(signals[installed], &action, &previous[installed])) {
            faults_close();
            return false;
        }
        ++installed;
    }
    return true;
}
#endif
