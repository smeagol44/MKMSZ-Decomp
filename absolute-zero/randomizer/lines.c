#include "lines.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void lines_add(Lines *o, const char *format, ...)
{
    va_list list;
    va_start(list, format);
    const size_t left = o->length < o->size ? o->size - o->length : 0;
    const int n = vsnprintf(left ? o->text + o->length : NULL, left, format, list);
    va_end(list);
    if (n > 0) o->length += (size_t)n;
}

void lines_hex(Lines *o, const char *key, const uint8_t *bytes, size_t count)
{
    lines_add(o, "%s=", key);
    for (size_t i = 0; i < count; ++i) lines_add(o, "%02x", bytes[i]);
    lines_add(o, "\n");
}

const char *lines_seek(const char *text, const char *key)
{
    const size_t n = strlen(key);
    for (const char *p = text; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL)
        if (!strncmp(p, key, n) && p[n] == '=') return p + n + 1;
    return NULL;
}

bool lines_text(const char *text, const char *key, char *to, size_t size)
{
    const char *p = lines_seek(text, key);
    if (p) snprintf(to, size, "%.*s", (int)strcspn(p, "\r\n"), p);
    return p != NULL;
}

static bool ends(char c)
{
    return !c || c == '\n' || c == '\r';
}

bool lines_numbers(const char *text, const char *key, long low, long high, long *to, unsigned count)
{
    const char *p = lines_seek(text, key);
    if (!p) return false;
    for (unsigned i = 0; i < count; ++i) {
        char *end;
        to[i] = strtol(p, &end, 10);
        if (end == p || to[i] < low || to[i] > high) return false;
        p = end + (i + 1 < count && *end == ',');
    }
    return ends(*p);
}

bool lines_unhex(const char *text, const char *key, uint8_t *bytes, size_t count)
{
    const char *p = lines_seek(text, key);
    for (size_t i = 0; p && i < count; ++i, p += 2) {
        unsigned v = 0;
        for (int j = 0; j < 2; ++j) {
            const char *digits = "0123456789abcdef", *at = p[j] ? strchr(digits, p[j]) : NULL;
            if (!at) return false;
            v = v << 4 | (unsigned)(at - digits);
        }
        bytes[i] = (uint8_t)v;
    }
    return p && ends(*p);
}
