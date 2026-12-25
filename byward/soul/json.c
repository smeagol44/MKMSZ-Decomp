#include <byward/json.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DEEPEST = 32, BLOCK = 1 << 16 };
typedef struct Block {
    struct Block *next;
    size_t used, size;
    max_align_t data[];
} Block;
typedef struct {
    const char *at, *end;
    int line;
    JsonFile *file;
} Reader;

static void *grab(Reader *r, size_t size)
{
    Block *b = r->file->memory;
    size = (size + sizeof(max_align_t) - 1) / sizeof(max_align_t) * sizeof(max_align_t);
    if (!b || size > b->size - b->used) {
        const size_t room = size > BLOCK ? size : BLOCK;
        b = malloc(sizeof *b + room);
        if (!b) return NULL;
        *b = (Block){r->file->memory, 0, room};
        r->file->memory = b;
    }
    void *out = (char *)b->data + b->used;
    b->used += size;
    return out;
}

static bool fail(Reader *r, const char *reason)
{
    if (!*r->file->error) snprintf(r->file->error, sizeof r->file->error, "line %d: %s", r->line, reason);
    return false;
}

static void skip(Reader *r)
{
    for (; r->at < r->end && (*r->at == ' ' || *r->at == '\t' || *r->at == '\r' || *r->at == '\n'); ++r->at)
        if (*r->at == '\n') ++r->line;
}

static bool take(Reader *r, char c)
{
    skip(r);
    if (r->at == r->end || *r->at != c) return false;
    ++r->at;
    return true;
}

static int hex4(const char *p)
{
    int n = 0;
    for (int i = 0; i < 4; ++i) {
        const char c = p[i];
        const int d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (d < 0) return -1;
        n = n * 16 + d;
    }
    return n;
}

static bool text(Reader *r, const char **out)
{
    const char *stop = r->at; /* behind the opening mark */
    while (stop < r->end && *stop != '"') stop += *stop == '\\' && stop + 1 < r->end ? 2 : 1;
    if (stop >= r->end) return fail(r, "a text has no end");
    char *to = grab(r, (size_t)(stop - r->at) + 1);
    if (!to) return fail(r, "no memory");
    *out = to;
    while (r->at < stop) {
        unsigned char c = (unsigned char)*r->at++;
        if (c < 0x20) return fail(r, "a text goes over the end of its line");
        if (c != '\\') {
            *to++ = (char)c;
            continue;
        }
        static const char from[] = "\"\\/bfnrt", into[] = "\"\\/\b\f\n\r\t";
        const char e = *r->at++;
        const char *known = e ? strchr(from, e) : NULL;
        if (known) {
            *to++ = into[known - from];
            continue;
        }
        int code = e == 'u' && stop - r->at >= 4 ? hex4(r->at) : -1;
        if (code <= 0) return fail(r, "an unknown \\ in a text");
        r->at += 4;
        if (code >= 0xd800 && code < 0xe000) {
            const int low = code < 0xdc00 && stop - r->at >= 6 && r->at[0] == '\\' && r->at[1] == 'u' ? hex4(r->at + 2) : -1;
            if (low < 0xdc00 || low >= 0xe000) return fail(r, "half a character in a text");
            code = 0x10000 + ((code - 0xd800) << 10) + (low - 0xdc00);
            r->at += 6;
        }
        /* Never longer than the escape that it replaces. */
        if (code < 0x80) *to++ = (char)code;
        else {
            const int more = code < 0x800 ? 1 : code < 0x10000 ? 2 : 3;
            *to++ = (char)((0xff00 >> (more + 1) & 0xff) | code >> 6 * more);
            for (int i = more - 1; i >= 0; --i) *to++ = (char)(0x80 | (code >> 6 * i & 0x3f));
        }
    }
    *to = 0;
    r->at = stop + 1;
    return true;
}

static bool digits(Reader *r, double *n, int *count)
{
    for (*count = 0; r->at < r->end && *r->at >= '0' && *r->at <= '9'; ++r->at, ++*count) *n = *n * 10 + (*r->at - '0');
    return *count > 0;
}

/* Without strtod, whose decimal mark depends on the computer's language. */
static bool number(Reader *r, double *out)
{
    const bool minus = *r->at == '-';
    double n = 0, part = 0, power = 0;
    int whole, places = 0, count;
    r->at += minus;
    const char *start = r->at;
    if (!digits(r, &n, &whole) || (whole > 1 && *start == '0')) return fail(r, "a damaged number");
    if (r->at < r->end && *r->at == '.') {
        ++r->at;
        if (!digits(r, &part, &places)) return fail(r, "a damaged number");
    }
    n += part / pow(10, places);
    if (r->at < r->end && (*r->at == 'e' || *r->at == 'E')) {
        ++r->at;
        const bool down = r->at < r->end && *r->at == '-';
        if (r->at < r->end && (*r->at == '-' || *r->at == '+')) ++r->at;
        if (!digits(r, &power, &count) || power > 300) return fail(r, "a damaged number");
        n *= pow(10, down ? -power : power);
    }
    *out = minus ? -n : n;
    return isfinite(n) || fail(r, "a number is too large");
}

static Json *value(Reader *r, int depth);

/* The names of a large object, to find one that appears twice without going
 * through all of them each time. */
typedef struct {
    const char **slot;
    unsigned room;
} Names;
enum { FEW = 32 };

static bool put_name(Names *n, const char *key)
{
    uint32_t hash = 2166136261u;
    for (const char *p = key; *p; ++p) hash = (hash ^ (unsigned char)*p) * 16777619u;
    unsigned i = hash & (n->room - 1);
    for (; n->slot[i]; i = (i + 1) & (n->room - 1))
        if (!strcmp(n->slot[i], key)) return false;
    n->slot[i] = key;
    return true;
}

static bool new_name(Reader *r, Names *n, const Json *object, const char *key)
{
    if (object->count < FEW) return !json_get(object, key) || fail(r, "a name appears twice in one object");
    if (object->count * 2 >= n->room) {
        free((void *)n->slot);
        n->room = object->count * 4;
        for (unsigned bit = 1;; bit <<= 1)
            if (bit >= n->room) {
                n->room = bit;
                break;
            }
        n->slot = calloc(n->room, sizeof *n->slot);
        if (!n->slot) return fail(r, "no memory");
        for (const Json *j = object->first; j; j = j->next) put_name(n, j->key);
    }
    return put_name(n, key) || fail(r, "a name appears twice in one object");
}

static bool list_of(Reader *r, Json *to, char end, int depth, Names *names)
{
    if (take(r, end)) return true;
    for (Json **link = &to->first;; link = &(*link)->next) {
        const char *key = NULL;
        skip(r);
        const int line = r->line;
        if (to->kind == JSON_OBJECT) {
            if (!take(r, '"')) return fail(r, "a name in quotes has to come here");
            if (!text(r, &key)) return false;
            if (!new_name(r, names, to, key)) return false;
            if (!take(r, ':')) return fail(r, "a : is missing behind a name");
        }
        *link = value(r, depth + 1);
        if (!*link) return false;
        (*link)->key = key;
        (*link)->line = line;
        ++to->count;
        if (take(r, end)) return true;
        if (!take(r, ',')) return fail(r, end == '}' ? "a , or } is missing" : "a , or ] is missing");
    }
}

static bool members(Reader *r, Json *to, char end, int depth)
{
    Names names = {0};
    const bool good = list_of(r, to, end, depth, &names);
    free((void *)names.slot);
    return good;
}

static Json *value(Reader *r, int depth)
{
    static const struct {
        const char *name;
        JsonKind kind;
        int number;
    } words[] = {{"true", JSON_BOOL, 1}, {"false", JSON_BOOL, 0}, {"null", JSON_NULL, 0}};
    Json *j = grab(r, sizeof *j);
    if (!j) {
        fail(r, "no memory");
        return NULL;
    }
    skip(r);
    *j = (Json){.line = r->line};
    if (depth > DEEPEST) {
        fail(r, "too many brackets inside each other");
        return NULL;
    }
    if (take(r, '{')) {
        j->kind = JSON_OBJECT;
        return members(r, j, '}', depth) ? j : NULL;
    }
    if (take(r, '[')) {
        j->kind = JSON_LIST;
        return members(r, j, ']', depth) ? j : NULL;
    }
    if (take(r, '"')) {
        j->kind = JSON_TEXT;
        return text(r, &j->text) ? j : NULL;
    }
    if (r->at < r->end && (*r->at == '-' || (*r->at >= '0' && *r->at <= '9'))) {
        j->kind = JSON_NUMBER;
        return number(r, &j->number) ? j : NULL;
    }
    for (unsigned i = 0; i < sizeof words / sizeof *words; ++i) {
        const size_t size = strlen(words[i].name);
        if ((size_t)(r->end - r->at) < size || memcmp(r->at, words[i].name, size)) continue;
        r->at += size;
        j->kind = words[i].kind;
        j->number = words[i].number;
        return j;
    }
    fail(r, "a value is missing");
    return NULL;
}

JsonFile json_read(const char *text, size_t size)
{
    JsonFile file = {0};
    if (size >= 3 && !memcmp(text, "\xef\xbb\xbf", 3)) {
        text += 3;
        size -= 3;
    }
    Reader r = {text, text + size, 1, &file};
    Json *root = value(&r, 0);
    skip(&r);
    if (root && r.at != r.end) {
        fail(&r, "something follows after the end");
        root = NULL;
    }
    if (!root) {
        char error[sizeof file.error];
        memcpy(error, file.error, sizeof error);
        json_free(&file);
        memcpy(file.error, error, sizeof error);
    }
    file.root = root;
    return file;
}

void json_free(JsonFile *file)
{
    for (Block *b = file->memory, *next; b; b = next) {
        next = b->next;
        free(b);
    }
    *file = (JsonFile){0};
}

const Json *json_get(const Json *object, const char *key)
{
    if (object && object->kind == JSON_OBJECT)
        for (const Json *j = object->first; j; j = j->next)
            if (!strcmp(j->key, key)) return j;
    return NULL;
}

const Json *json_at(const Json *list, unsigned index)
{
    const Json *j = list ? list->first : NULL;
    while (j && index--) j = j->next;
    return j;
}

const char *json_text(const Json *object, const char *key, const char *other)
{
    const Json *j = json_get(object, key);
    return j && j->kind == JSON_TEXT ? j->text : other;
}

/* How many bytes the character at `p` has, or 0 if there is none. */
static int utf8(const unsigned char *p)
{
    const int size = p[0] < 0x80 ? 1 : p[0] >= 0xc2 && p[0] < 0xe0 ? 2 : p[0] >= 0xe0 && p[0] < 0xf0 ? 3 : p[0] >= 0xf0 && p[0] < 0xf5 ? 4 : 0;
    for (int i = 1; i < size; ++i)
        if ((p[i] & 0xc0) != 0x80) return 0;
    if ((p[0] == 0xe0 && p[1] < 0xa0) || (p[0] == 0xed && p[1] >= 0xa0) || (p[0] == 0xf0 && p[1] < 0x90) || (p[0] == 0xf4 && p[1] >= 0x90)) return 0;
    return size;
}

size_t json_quote(char *out, size_t room, const char *text)
{
    size_t n = 0;
#define PUT(c) ((void)(n < room ? out[n] = (char)(c) : 0), ++n)
    PUT('"');
    for (const unsigned char *p = (const unsigned char *)text; *p;) {
        const int size = utf8(p);
        if (*p == '"' || *p == '\\') PUT('\\');
        if (*p < 0x20 || *p == 0x7f) {
            static const char digit[] = "0123456789abcdef";
            PUT('\\'), PUT('u'), PUT('0'), PUT('0'), PUT(digit[*p >> 4]), PUT(digit[*p & 15]);
        } else if (!size) PUT('?');
        else
            for (int i = 0; i < size; ++i) PUT(p[i]);
        p += size ? size : 1;
    }
    PUT('"');
#undef PUT
    if (room) out[n < room ? n : 0] = 0;
    return n;
}
