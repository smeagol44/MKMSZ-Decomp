#include "merge.h"
#include "character.h"
#include "extract.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* What the last version without "files" in its record wrote, as numbers of
 * fighter, name and content together. merge_table in tools/soul.c lists them. */
static const uint64_t earlier_files[] = {
#include "earlier_files.inc"
};
enum { WITH_TABLE = 2 }; /* the "revision" that the table is of */

static uint64_t sum(uint64_t s, const void *data, size_t size)
{
    const uint8_t *p = data;
    for (size_t i = 0; i < size; ++i) s = (s ^ p[i]) * 1099511628211u;
    return s;
}
static uint64_t content(const void *data, size_t size)
{
    return sum(14695981039346656037u, data, size);
}
uint64_t merge_number(const char *id, const char *name, const void *data, size_t size)
{
    const uint64_t s = sum(content(id, strlen(id) + 1), name, strlen(name) + 1);
    return sum(s, data, size);
}

static JsonFile record_of(const SoulPackage *p)
{
    char error[SOUL_REASON];
    size_t size;
    uint8_t *data = soul_read(p, EXTRACT_RECORD, &size, error);
    JsonFile file = data ? json_read((const char *)data, size) : (JsonFile){0};
    free(data);
    return file;
}

bool merge_known(const SoulPackage *old)
{
    JsonFile record = record_of(old);
    const bool known = record.root && (json_get(record.root, "files") || old->revision == WITH_TABLE);
    json_free(&record);
    return known;
}

/* As an import left it. Pictures and sounds of the table's version didn't
 * change since, so one of them that differs from the new one is his. */
static bool untouched(const SoulPackage *old, const Json *files, const char *name, const uint8_t *data, size_t size)
{
    if (files) {
        const char *text = json_text(files, name, "");
        return *text && strtoull(text, NULL, 16) == content(data, size);
    }
    const uint64_t n = merge_number(old->id, name, data, size);
    for (size_t i = 0; i < sizeof earlier_files / sizeof *earlier_files; ++i)
        if (earlier_files[i] == n) return true;
    return false;
}

/* ---- Entries that his definition lacks -------------------------------------- */

static bool space(char c)
{
    return c == ' ' || c == '\n' || c == '\r' || c == '\t';
}
/* Past one value of a text that json_read has accepted. */
static const char *skip(const char *p)
{
    int deep = 0;
    do {
        if (*p == '"') {
            for (++p; *p != '"'; ++p) p += *p == '\\';
            ++p;
        } else if (*p == '{' || *p == '[') ++deep, ++p;
        else if (*p == '}' || *p == ']') --deep, ++p;
        else if (deep) ++p;
        else
            while (*p && !space(*p) && *p != ',' && *p != '}' && *p != ']') ++p;
    } while (deep && *p);
    return p;
}

static bool names(const char *text, const char *key)
{
    const size_t size = strlen(key);
    for (const char *p = text; (p = strstr(p, key)); p += size)
        if (p > text && p[-1] == '"' && p[size] == '"') return true;
    return false;
}

static bool no_memory(char error[SOUL_REASON])
{
    return snprintf(error, SOUL_REASON, "There isn't enough memory to update it.") < 0;
}

/* His text with the entries of `ours` that it doesn't have, in `more`, or NULL
 * there if it needs none or isn't an object. Only those that `wanted` names,
 * unless it is NULL. All end with a zero. False without memory. */
static bool completed(const char *his, size_t size, const char *ours, size_t ours_size, const char *wanted, char **more, char error[SOUL_REASON])
{
    static const char between[] = ",\n  ", last[] = "\n}\n";
    JsonFile a = json_read(his, size), b = json_read(ours, ours_size);
    const bool objects = a.root && b.root && a.root->kind == JSON_OBJECT && b.root->kind == JSON_OBJECT;
    char *out = NULL;
    size_t end = size;
    bool good = true;
    while (end && his[end - 1] != '}') --end;
    if (objects && end) {
        /* All of both, and what goes in front of each entry, which a text without spaces has no room for. */
        const size_t entries = b.root->count, front = sizeof between - 1;
        good = ours_size <= SIZE_MAX - size - sizeof last && entries <= (SIZE_MAX - size - ours_size - sizeof last) / front;
        if (good) good = (out = malloc(size + ours_size + entries * front + sizeof last)) != NULL;
        if (!good) no_memory(error);
    }
    if (out) {
        size_t n = end - 1;
        bool some = a.root->count > 0, added = false;
        while (n && space(his[n - 1])) --n;
        memcpy(out, his, n);
        const char *p = strchr(ours, '{') + 1;
        /* The nodes and the text have the same order. */
        for (const Json *j = b.root->first; j; j = j->next) {
            while (space(*p) || *p == ',') ++p;
            const char *from = p;
            p = skip(p);
            while (space(*p) || *p == ':') ++p;
            p = skip(p);
            if (json_get(a.root, j->key) || (wanted && !names(wanted, j->key))) continue;
            const char *front = some ? between : between + 1;
            memcpy(out + n, front, strlen(front));
            n += strlen(front);
            memcpy(out + n, from, (size_t)(p - from));
            n += (size_t)(p - from);
            some = added = true;
        }
        memcpy(out + n, last, sizeof last);
        if (!added) {
            free(out);
            out = NULL;
        }
    }
    json_free(&a);
    json_free(&b);
    *more = out;
    return good;
}

/* ---- Both together ------------------------------------------------------------ */

static bool save(const char *made, const char *name, const void *data, size_t size, char error[SOUL_REASON])
{
    char path[1400];
    snprintf(path, sizeof path, "%s/%s", made, name);
    char *slash = strrchr(path, '/');
    *slash = 0;
    const bool there = soul_folder(path);
    *slash = '/';
    if (there && soul_save(path, data, size)) return true;
    snprintf(error, SOUL_REASON, "This can't be written: %.150s", path);
    return false;
}

static bool listed(const SoulPackage *p, const char *name)
{
    for (unsigned i = 0; i < soul_count(p); ++i)
        if (!strcmp(soul_name(p, i), name)) return true;
    return false;
}

static bool one(const SoulPackage *old, const SoulPackage *fresh, const Json *files, const char *made, const char *name, unsigned *his, char error[SOUL_REASON])
{
    size_t size, new_size = 0;
    uint8_t *data = soul_read(old, name, &size, error);
    if (!data) return false;
    const bool both = listed(fresh, name);
    uint8_t *ours = both ? soul_read(fresh, name, &new_size, error) : NULL;
    bool good = ours || !both;
    if (good && !(ours && new_size == size && !memcmp(ours, data, size)) && !untouched(old, files, name, data, size)) {
        const char *ending = strrchr(name, '.');
        const bool whole = !strncmp(name, "moves/", 6) || !ours || !ending || strcmp(ending, ".json");
        char *more = NULL;
        good = whole || completed((const char *)data, size, (const char *)ours, new_size, NULL, &more, error);
        good = good && save(made, name, more ? (void *)more : data, more ? strlen(more) : size, error);
        free(more);
        ++*his;
    }
    free(ours);
    free(data);
    return good;
}

/* He may have given him another name. The rest of a manifest is the import's. */
static bool manifest(const SoulPackage *old, const SoulPackage *fresh, const Json *files, const char *made, unsigned *his, char error[SOUL_REASON])
{
    char text[1024];
    size_t size;
    uint8_t *data = soul_read(old, SOUL_MANIFEST, &size, error);
    if (!data) return false;
    const char *at = strstr((const char *)data, "\"revision\"");
    bool good = true;
    if (strcmp(old->name, fresh->name) && at && size < 900 && !untouched(old, files, SOUL_MANIFEST, data, size)) {
        at += strcspn(at, "0123456789");
        const int n = snprintf(text, sizeof text, "%.*s%d%s", (int)(at - (const char *)data), (const char *)data, fresh->revision, at + strspn(at, "0123456789"));
        good = save(made, SOUL_MANIFEST, text, (size_t)n, error);
        ++*his;
    }
    free(data);
    return good;
}

/* What only the old version has and `wanted` still names. */
static bool leftovers(const SoulPackage *old, const char *made, const char *wanted, char error[SOUL_REASON])
{
    SoulPackage fresh;
    if (!soul_open(&fresh, made, error)) return false;
    bool good = true;
    for (unsigned i = 0; i < soul_count(old) && good; ++i) {
        const char *name = soul_name(old, i), *ending = strrchr(name, '.');
        const bool definition = ending && !strcmp(ending, ".json") && !strchr(name, '/') && strcmp(name, SOUL_MANIFEST) && strcmp(name, EXTRACT_RECORD) && strcmp(name, "character.json");
        size_t size, now_size = 0;
        if (!definition && strncmp(name, "art/", 4) && strncmp(name, "sounds/", 7)) continue;
        const bool both = listed(&fresh, name);
        uint8_t *data = soul_read(old, name, &size, error), *now = data && both ? soul_read(&fresh, name, &now_size, error) : NULL;
        char *more = NULL;
        good = data && (now || !both);
        if (good && now && definition) good = completed((const char *)now, now_size, (const char *)data, size, wanted, &more, error);
        if (good && (more || !now)) good = save(made, name, more ? (void *)more : data, more ? strlen(more) : size, error);
        free(more);
        free(data);
        free(now);
    }
    soul_close(&fresh);
    return good;
}
/* All that the moves and definitions of a package say, one after another. NULL if they can't all be had. */
static char *definitions(const char *made, char error[SOUL_REASON])
{
    char *out = calloc(1, 1);
    SoulPackage p;
    size_t n = 0;
    if (!out) return no_memory(error), NULL;
    if (!soul_open(&p, made, error)) return free(out), NULL;
    for (unsigned i = 0; i < soul_count(&p) && out; ++i) {
        const char *name = soul_name(&p, i), *ending = strrchr(name, '.');
        size_t size;
        if (!ending || strcmp(ending, ".json") || !strcmp(name, EXTRACT_RECORD)) continue;
        uint8_t *data = soul_read(&p, name, &size, error);
        char *more = data ? realloc(out, n + size + 1) : NULL;
        if (data && !more) no_memory(error);
        if (more) {
            memcpy(more + n, data, size + 1);
            n += size;
        } else free(out);
        out = more;
        free(data);
    }
    soul_close(&p);
    return out;
}
static bool playable(const char *made, char error[SOUL_REASON])
{
    Character *c = character_open(made, error);
    if (c) character_close(c);
    return c != NULL;
}

bool merge_changes(const SoulPackage *old, const char *made, unsigned *his, char error[SOUL_REASON])
{
    SoulPackage fresh;
    *his = 0;
    if (!merge_known(old)) return snprintf(error, SOUL_REASON, "Nobody knows which of its files were changed.") < 0;
    if (!soul_open(&fresh, made, error)) return false;
    JsonFile record = record_of(old);
    const Json *files = json_get(record.root, "files");
    bool good = true;
    for (unsigned i = 0; i < soul_count(old) && good; ++i) {
        const char *name = soul_name(old, i);
        if (!strcmp(name, SOUL_MANIFEST)) good = manifest(old, &fresh, files, made, his, error);
        else if (strcmp(name, EXTRACT_RECORD)) good = one(old, &fresh, files, made, name, his, error);
    }
    json_free(&record);
    soul_close(&fresh);
    /* What he has written may name something that is no more. */
    /* A move of his may name what the new version doesn't have any more, and
     * that something else. */
    for (int i = 0; good && !playable(made, error); ++i) {
        char *wanted = i < 4 ? definitions(made, error) : NULL;
        good = wanted && leftovers(old, made, wanted, error);
        free(wanted);
    }
    return good;
}

char *merge_record(const SoulPackage *package, const char *but, uint64_t digest)
{
    char error[SOUL_REASON];
    size_t room = 80;
    for (unsigned i = 0; i < soul_count(package); ++i) room += strlen(soul_name(package, i)) + 32;
    char *out = malloc(room);
    if (!out) return NULL;
    size_t n = (size_t)sprintf(out, "{\"from\": \"mkt\", \"digest\": \"%016" PRIx64 "\", \"files\": {", digest);
    const char *between = "\n";
    for (unsigned i = 0; i < soul_count(package); ++i) {
        const char *name = soul_name(package, i);
        size_t size;
        if (!strcmp(name, but)) continue;
        uint8_t *data = soul_read(package, name, &size, error);
        if (!data) continue;
        n += (size_t)sprintf(out + n, "%s  \"%s\": \"%016" PRIx64 "\"", between, name, content(data, size));
        between = ",\n";
        free(data);
    }
    sprintf(out + n, "\n}}\n");
    return out;
}
