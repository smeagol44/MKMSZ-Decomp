#include <byward/deflate.h>
#include <byward/soul.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char *name;
    uint32_t at, packed, size, crc; /* in a ZIP file */
    uint16_t method;
} Entry;
struct SoulStore {
    uint8_t *zip; /* the whole file, or NULL for a folder */
    size_t zip_size, total;
    Entry *entry;
    unsigned count, room;
    char bad[SOUL_REASON];
};

static bool because(char error[SOUL_REASON], const char *format, ...)
{
    va_list list;
    va_start(list, format);
    vsnprintf(error, SOUL_REASON, format, list);
    va_end(list);
    return false;
}

/* The same rules for a folder and a ZIP file: nothing that leads out of the
 * package, and nothing that one system reads differently from another. */
static bool proper(const char *name)
{
    size_t part = 0;
    int parts = 1, dots = 0;
    for (const char *p = name; *p; ++p) {
        const char c = *p;
        if (c == '/') {
            if (!part || dots || ++parts > 5) return false;
            part = 0;
        } else {
            if (c == '.') ++dots;
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || (c == '.' && part && dots == 1))) return false;
            ++part;
        }
    }
    return part && name[strlen(name) - 1] != '.' && strlen(name) < 120;
}

static bool add(struct SoulStore *s, Entry e, const char *name, size_t length)
{
    if (*s->bad) return false;
    e.name = malloc(length + 1);
    if (!e.name) return because(s->bad, "no memory");
    memcpy(e.name, name, length);
    e.name[length] = 0;
    if (s->count == s->room) {
        Entry *more = s->count < SOUL_FILES ? realloc(s->entry, (s->room = s->room * 2 + 64) * sizeof *more) : NULL;
        if (!more) {
            free(e.name);
            return because(s->bad, "too many files");
        }
        s->entry = more;
    }
    s->entry[s->count++] = e;
    if (!proper(e.name)) return because(s->bad, "\"%.100s\": names use a to z, 0 to 9, - and _", e.name);
    return true;
}

static void found(void *context, const char *name, bool folder)
{
    /* What desktops leave behind is no part of a package. */
    const char *last = strrchr(name, '/');
    last = last ? last + 1 : name;
    if (!folder && *last != '.' && strcmp(last, "Thumbs.db") && strcmp(last, "desktop.ini")) add(context, (Entry){0}, name, strlen(name));
}

static uint32_t little(const uint8_t *p, int bytes)
{
    uint32_t n = 0;
    while (bytes--) n = n << 8 | p[bytes];
    return n;
}

static bool read_zip(struct SoulStore *s)
{
    const uint8_t *z = s->zip;
    const size_t size = s->zip_size;
    size_t end = size;
    if (size < 22) return because(s->bad, "not a ZIP file");
    for (end = size - 22; end > 0 && end + 22 + 65535 > size && little(z + end, 4) != 0x06054b50; --end) {}
    if (little(z + end, 4) != 0x06054b50) return because(s->bad, "not a ZIP file");
    const unsigned count = little(z + end + 10, 2);
    size_t at = little(z + end + 16, 4);
    for (unsigned i = 0; i < count; ++i) {
        if (at > end || end - at < 46 || little(z + at, 4) != 0x02014b50) return because(s->bad, "a damaged ZIP file");
        const uint8_t *h = z + at;
        const unsigned name = little(h + 28, 2), skip = little(h + 30, 2) + little(h + 32, 2);
        Entry e = {.packed = little(h + 20, 4), .size = little(h + 24, 4), .crc = little(h + 16, 4), .method = (uint16_t)little(h + 10, 2)};
        const size_t local = little(h + 42, 4);
        if (end - at < 46u + name + skip || local > size || size - local < 30 || little(z + local, 4) != 0x04034b50)
            return because(s->bad, "a damaged ZIP file");
        const size_t data = local + 30 + little(z + local + 26, 2) + little(z + local + 28, 2);
        if (data > size || e.packed > size - data || (e.method && e.method != 8) || (!e.method && e.packed != e.size) || (h[8] & 1))
            return because(s->bad, "a ZIP file with a part that can't be read");
        if (e.size > SOUL_LARGEST || (s->total += e.size) > SOUL_MOST) return because(s->bad, "too large");
        e.at = (uint32_t)data;
        const char *text = (const char *)h + 46;
        if (memchr(text, 0, name)) return because(s->bad, "a damaged ZIP file");
        if (name && text[name - 1] != '/' && !add(s, e, text, name)) return false;
        at += 46u + name + skip;
    }
    return true;
}

static int by_name(const void *a, const void *b)
{
    return strcmp(((const Entry *)a)->name, ((const Entry *)b)->name);
}

static void drop(struct SoulStore *s)
{
    if (!s) return;
    for (unsigned i = 0; i < s->count; ++i) free(s->entry[i].name);
    free(s->entry);
    free(s->zip);
    free(s);
}

/* A ZIP made from outside a folder has everything in one folder. */
static void lift_folder(struct SoulStore *s)
{
    const char *slash = s->count ? strchr(s->entry[0].name, '/') : NULL;
    if (!s->zip || !slash) return;
    const size_t size = (size_t)(slash - s->entry[0].name) + 1;
    for (unsigned i = 0; i < s->count; ++i)
        if (strncmp(s->entry[i].name, s->entry[0].name, size)) return;
    for (unsigned i = 0; i < s->count; ++i) memmove(s->entry[i].name, s->entry[i].name + size, strlen(s->entry[i].name + size) + 1);
}

static bool copy_text(const Json *object, const char *key, char *out, size_t room)
{
    const char *text = json_text(object, key, NULL);
    if (!text || !*text || strlen(text) >= room) return false;
    memcpy(out, text, strlen(text) + 1);
    return true;
}

bool soul_open(SoulPackage *p, const char *path, char error[SOUL_REASON])
{
    memset(p, 0, sizeof *p);
    *error = 0;
    struct SoulStore *s = p->store = calloc(1, sizeof *s);
    if (!s || strlen(path) >= sizeof p->path) {
        drop(s);
        return because(error, "no memory");
    }
    memcpy(p->path, path, strlen(path) + 1);
    s->zip = soul_load(path, SOUL_MOST, &s->zip_size);
    if (s->zip) read_zip(s);
    else if (!soul_list(path, true, found, s) && !*s->bad) because(s->bad, "can't be read");
    if (!*s->bad) {
        lift_folder(s);
        if (s->count) qsort(s->entry, s->count, sizeof *s->entry, by_name);
        for (unsigned i = 1; i < s->count && !*s->bad; ++i)
            if (!strcmp(s->entry[i].name, s->entry[i - 1].name)) because(s->bad, "\"%.100s\" is there twice", s->entry[i].name);
    }
    if (*s->bad) memcpy(error, s->bad, SOUL_REASON);
    else if (soul_json(p, SOUL_MANIFEST, &p->manifest, error)) {
        const Json *root = p->manifest.root, *format = json_get(root, "soul"), *revision = json_get(root, "revision");
        p->format = format && format->kind == JSON_NUMBER ? (int)format->number : 0;
        p->revision = revision && revision->kind == JSON_NUMBER ? (int)revision->number : 1;
        if (p->format < 1) because(error, SOUL_MANIFEST " has no format number (\"soul\": %d)", SOUL_FORMAT);
        else if (p->format > SOUL_FORMAT) because(error, "made for a newer version (format %d, this one reads %d)", p->format, SOUL_FORMAT);
        else if (!copy_text(root, "id", p->id, sizeof p->id) || !proper(p->id) || strchr(p->id, '/') || strchr(p->id, '.'))
            because(error, SOUL_MANIFEST " needs an \"id\" of a to z, 0 to 9, - and _");
        else if (!copy_text(root, "name", p->name, sizeof p->name) || !copy_text(root, "game", p->game, sizeof p->game))
            because(error, SOUL_MANIFEST " needs a \"name\" and a \"game\"");
    }
    if (!*error) return true;
    soul_close(p);
    return false;
}

void soul_close(SoulPackage *p)
{
    json_free(&p->manifest);
    drop(p->store);
    p->store = NULL;
}

unsigned soul_count(const SoulPackage *p)
{
    return p->store->count;
}

const char *soul_name(const SoulPackage *p, unsigned index)
{
    return index < p->store->count ? p->store->entry[index].name : NULL;
}

uint8_t *soul_read(const SoulPackage *p, const char *name, size_t *size, char error[SOUL_REASON])
{
    const struct SoulStore *s = p->store;
    unsigned low = 0, high = s->count;
    *size = 0;
    while (low < high) {
        const unsigned middle = (low + high) / 2;
        if (strcmp(s->entry[middle].name, name) < 0) low = middle + 1;
        else high = middle;
    }
    if (low == s->count || strcmp(s->entry[low].name, name)) {
        because(error, "\"%.100s\" is missing", name);
        return NULL;
    }
    const Entry *e = &s->entry[low];
    uint8_t *data;
    if (!s->zip) {
        char path[1200];
        snprintf(path, sizeof path, "%s/%s", p->path, name);
        data = soul_load(path, SOUL_LARGEST, size);
    } else if ((data = malloc((size_t)e->size + 1)) != NULL) {
        size_t made = e->size;
        if (!e->method) memcpy(data, s->zip + e->at, e->size);
        else made = e->size ? inflate_bytes(s->zip + e->at, e->packed, data, e->size) : 0;
        if (made != e->size || crc32_bytes(0, data, made) != e->crc) {
            free(data);
            because(error, "\"%.100s\" is damaged", name);
            return NULL;
        }
        data[made] = 0;
        *size = made;
    }
    if (!data) because(error, "\"%.100s\" can't be read", name);
    return data;
}

bool soul_json(const SoulPackage *p, const char *name, JsonFile *out, char error[SOUL_REASON])
{
    size_t size;
    uint8_t *text = soul_read(p, name, &size, error);
    *out = (JsonFile){0};
    if (!text) return false;
    *out = json_read((const char *)text, size);
    free(text);
    return out->root || because(error, "%s, %s", name, out->error);
}

uint64_t soul_digest(const SoulPackage *p, const char *but)
{
    uint64_t sum = 14695981039346656037u;
    char error[SOUL_REASON];
    for (unsigned i = 0; i < soul_count(p); ++i) {
        const char *name = soul_name(p, i);
        size_t size;
        if (but && !strcmp(name, but)) continue;
        uint8_t *data = soul_read(p, name, &size, error);
        if (!data) return 0;
        for (const char *c = name; *c; ++c) sum = (sum ^ (uint8_t)*c) * 1099511628211u;
        sum *= 1099511628211u; /* a zero, which is in no name */
        for (int k = 0; k < 32; k += 8) sum = (sum ^ (uint8_t)((uint32_t)size >> k)) * 1099511628211u;
        for (size_t k = 0; k < size; ++k) sum = (sum ^ data[k]) * 1099511628211u;
        free(data);
    }
    return sum;
}

/* ---- Writing ------------------------------------------------------------- */

typedef struct {
    uint8_t *data;
    size_t size, room;
    bool bad;
} Out;

static void put(Out *o, const void *data, size_t size)
{
    if (size > o->room - o->size) {
        const size_t room = (o->size + size) * 2;
        uint8_t *more = o->bad ? NULL : realloc(o->data, room);
        if (!more) {
            o->bad = true;
            return;
        }
        o->data = more;
        o->room = room;
    }
    if (size) memcpy(o->data + o->size, data, size);
    o->size += size;
}

static void number(Out *o, uint32_t n, int bytes)
{
    uint8_t p[4];
    for (int i = 0; i < bytes; ++i) p[i] = (uint8_t)(n >> 8 * i);
    put(o, p, (size_t)bytes);
}

/* What the local and the central header share. The date is the first one that
 * the format knows, so that the same package gives the same file. */
static void head(Out *o, const Entry *e)
{
    number(o, 20, 2);
    number(o, 0, 2);
    number(o, e->method, 2);
    number(o, 0, 2);
    number(o, 0x21, 2);
    number(o, e->crc, 4);
    number(o, e->packed, 4);
    number(o, e->size, 4);
    number(o, (uint32_t)strlen(e->name), 2);
    number(o, 0, 2);
}

bool soul_pack(const SoulPackage *p, const char *path, char error[SOUL_REASON])
{
    const struct SoulStore *s = p->store;
    Out all = {0}, list = {0};
    bool good = true;
    for (unsigned i = 0; good && i < s->count; ++i) {
        size_t size, packed = 0;
        uint8_t *data = soul_read(p, s->entry[i].name, &size, error), *small = data ? deflate_bytes(data, size, &packed) : NULL;
        Entry e = {.name = s->entry[i].name, .at = (uint32_t)all.size, .size = (uint32_t)size, .packed = (uint32_t)size};
        good = data != NULL;
        if (good) {
            e.crc = crc32_bytes(0, data, size);
            if (small && packed < size) {
                e.method = 8;
                e.packed = (uint32_t)packed;
            }
            number(&all, 0x04034b50, 4);
            head(&all, &e);
            put(&all, e.name, strlen(e.name));
            put(&all, e.method ? small : data, e.packed);
            number(&list, 0x02014b50, 4);
            number(&list, 20, 2);
            head(&list, &e);
            number(&list, 0, 2);
            number(&list, 0, 4);
            number(&list, 0, 4);
            number(&list, e.at, 4);
            put(&list, e.name, strlen(e.name));
        }
        free(small);
        free(data);
    }
    const uint32_t at = (uint32_t)all.size;
    put(&all, list.data, list.size);
    number(&all, 0x06054b50, 4);
    number(&all, 0, 4);
    number(&all, s->count, 2);
    number(&all, s->count, 2);
    number(&all, (uint32_t)list.size, 4);
    number(&all, at, 4);
    number(&all, 0, 2);
    if (good && (all.bad || list.bad)) good = because(error, "no memory");
    if (good && !soul_save(path, all.data, all.size)) good = because(error, "can't be written");
    free(all.data);
    free(list.data);
    return good;
}

/* ---- What is installed --------------------------------------------------- */

typedef struct {
    const char *folder;
    SoulEntry *entry;
    unsigned count, room;
} Scan;

static void look(void *context, const char *name, bool folder)
{
    Scan *s = context;
    const size_t size = strlen(name), ending = strlen(SOUL_ENDING);
    const bool file = !folder && size > ending && !strcmp(name + size - ending, SOUL_ENDING);
    if (*name == '.' || (!folder && !file)) return;
    if (s->count == s->room) {
        SoulEntry *more = realloc(s->entry, (s->room = s->room * 2 + 16) * sizeof *more);
        if (!more) {
            s->room = s->count;
            return;
        }
        s->entry = more;
    }
    SoulEntry *e = &s->entry[s->count];
    SoulPackage p;
    memset(e, 0, sizeof *e);
    if (snprintf(e->path, sizeof e->path, "%s/%s", s->folder, name) >= (int)sizeof e->path) return;
    if (soul_open(&p, e->path, e->error)) {
        memcpy(e->id, p.id, sizeof e->id);
        memcpy(e->name, p.name, sizeof e->name);
        memcpy(e->game, p.game, sizeof e->game);
        soul_close(&p);
    } else
        snprintf(e->name, sizeof e->name, "%.*s", SOUL_ID - 1, name);
    ++s->count;
}

static int by_title(const void *a, const void *b)
{
    const SoulEntry *x = a, *y = b;
    const int names = strcmp(x->name, y->name), ids = strcmp(x->id, y->id);
    return names ? names : ids ? ids : strcmp(x->path, y->path); /* "x" before "x.soul" */
}

SoulEntry *soul_scan(const char *folder, unsigned *count)
{
    Scan s = {.folder = folder};
    soul_list(folder, false, look, &s);
    if (s.count) qsort(s.entry, s.count, sizeof *s.entry, by_title);
    for (unsigned i = 0; i < s.count; ++i)
        for (unsigned k = 0; k < i && !*s.entry[i].error; ++k)
            if (!*s.entry[k].error && !strcmp(s.entry[k].id, s.entry[i].id)) because(s.entry[i].error, "\"%s\" is already there", s.entry[i].id);
    *count = s.count;
    return s.entry;
}
