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

/* His text with the entries of `ours` that it doesn't have, or NULL if it
 * needs none or isn't an object. Both end with a zero. */
static char *completed(const char *his, size_t size, const char *ours, size_t ours_size)
{
    JsonFile a = json_read(his, size), b = json_read(ours, ours_size);
    char *out = NULL;
    size_t end = size;
    while (end && his[end - 1] != '}') --end;
    if (a.root && b.root && a.root->kind == JSON_OBJECT && b.root->kind == JSON_OBJECT && end && (out = malloc(size + ours_size + 8))) {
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
            if (json_get(a.root, j->key)) continue;
            n += (size_t)sprintf(out + n, "%s\n  ", some ? "," : "");
            memcpy(out + n, from, (size_t)(p - from));
            n += (size_t)(p - from);
            some = added = true;
        }
        memcpy(out + n, "\n}\n", 4);
        if (!added) {
            free(out);
            out = NULL;
        }
    }
    json_free(&a);
    json_free(&b);
    return out;
}

/* ---- Both together ------------------------------------------------------------ */

static bool one(const SoulPackage *old, const SoulPackage *fresh, const Json *files, const char *made, const char *name, unsigned *his, char error[SOUL_REASON])
{
    char path[1400], ignored[SOUL_REASON];
    size_t size, new_size = 0;
    uint8_t *data = soul_read(old, name, &size, error);
    if (!data) return false;
    uint8_t *ours = soul_read(fresh, name, &new_size, ignored);
    bool good = true;
    if (!(ours && new_size == size && !memcmp(ours, data, size)) && !untouched(old, files, name, data, size)) {
        const char *ending = strrchr(name, '.');
        const bool whole = !strncmp(name, "moves/", 6) || !ours || !ending || strcmp(ending, ".json");
        char *more = whole ? NULL : completed((const char *)data, size, (const char *)ours, new_size);
        snprintf(path, sizeof path, "%s/%s", made, name);
        char *slash = strrchr(path, '/');
        *slash = 0;
        good = soul_folder(path);
        *slash = '/';
        good = good && soul_save(path, more ? (void *)more : data, more ? strlen(more) : size);
        if (!good) snprintf(error, SOUL_REASON, "This can't be written: %.150s", path);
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
    char path[1400], text[1024];
    size_t size;
    uint8_t *data = soul_read(old, SOUL_MANIFEST, &size, error);
    if (!data) return false;
    const char *at = strstr((const char *)data, "\"revision\"");
    bool good = true;
    if (strcmp(old->name, fresh->name) && at && size < 900 && !untouched(old, files, SOUL_MANIFEST, data, size)) {
        at += strcspn(at, "0123456789");
        const int n = snprintf(text, sizeof text, "%.*s%d%s", (int)(at - (const char *)data), (const char *)data, fresh->revision, at + strspn(at, "0123456789"));
        snprintf(path, sizeof path, "%s/" SOUL_MANIFEST, made);
        good = soul_save(path, text, (size_t)n);
        if (!good) snprintf(error, SOUL_REASON, "This can't be written: %.150s", path);
        ++*his;
    }
    free(data);
    return good;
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
    Character *c = good ? character_open(made, error) : NULL;
    if (c) character_close(c);
    return c != NULL;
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
