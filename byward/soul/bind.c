/* JSON definitions to the numbers that a game works with. */
#include <byward/soul.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool soul_complain(SoulBook *book, const Json *where, const char *format, ...)
{
    char reason[SOUL_REASON];
    va_list list;
    if (*book->error) return false;
    va_start(list, format);
    vsnprintf(reason, sizeof reason, format, list);
    va_end(list);
    snprintf(book->error, sizeof book->error, "%s, line %d: %.140s", book->file, where ? where->line : 1, reason);
    return false;
}

static int choice(const char *words, const char *text)
{
    const size_t size = strlen(text);
    for (int n = 0;; ++n) {
        const size_t length = strcspn(words, " ");
        if (length == size && !memcmp(words, text, size)) return n;
        if (!words[length]) return SOUL_NONE;
        words += length + 1;
    }
}

static bool number(SoulBook *book, const Json *j, const SoulField *f, int32_t *out)
{
    if (j->kind != JSON_NUMBER) return soul_complain(book, j, "\"%s\" has to be a number", f->name);
    if (j->number < f->least || j->number > f->most) return soul_complain(book, j, "\"%s\" has to be from %g to %g", f->name, f->least, f->most);
    const double scale = f->scale ? f->scale : 1, n = floor(j->number * scale + 0.5);
    if (!f->scale && n != j->number) return soul_complain(book, j, "\"%s\" has to be a whole number", f->name);
    if (n < INT32_MIN || n > INT32_MAX) return soul_complain(book, j, "\"%s\" is too large", f->name);
    *out = (int32_t)n;
    return true;
}

static bool room(SoulBook *book, unsigned more)
{
    if (more <= book->room - book->count) return true;
    SoulStep *grown = realloc(book->step, (book->room = (book->count + more) * 2 + 64) * sizeof *grown);
    if (!grown) return soul_complain(book, NULL, "no memory");
    book->step = grown;
    return true;
}

static bool field(SoulBook *book, const Json *j, const SoulField *f, int32_t *v)
{
    switch ((SoulKind)f->kind) {
    case SOUL_NUMBER: return number(book, j, f, v);
    case SOUL_FLAG:
        if (j->kind != JSON_BOOL) return soul_complain(book, j, "\"%s\" has to be true or false", f->name);
        *v = (int32_t)j->number;
        return true;
    case SOUL_CHOICE:
        *v = j->kind == JSON_TEXT ? choice(f->words, j->text) : SOUL_NONE;
        return *v != SOUL_NONE || soul_complain(book, j, "\"%s\" has to be one of: %s", f->name, f->words);
    case SOUL_NAMED:
        if (j->kind != JSON_TEXT) return soul_complain(book, j, "\"%s\" has to be a name", f->name);
        *v = book->find(book->context, f->sort, j->text);
        return *v != SOUL_NONE || soul_complain(book, j, "\"%s\": there is no \"%.60s\"", f->name, j->text);
    case SOUL_PART: {
        if (!room(book, 1)) return false;
        const unsigned place = book->count++;
        SoulStep s = {.form = SOUL_NONE};
        book->step[place] = s;
        if (!soul_bind(book, j, f->part, s.v)) return false;
        book->step[place] = s;
        *v = (int32_t)place;
        return true;
    }
    case SOUL_STEPS: *v = soul_steps(book, j); return *v != SOUL_NONE;
    case SOUL_MANY: {
        if (j->kind != JSON_LIST || j->count != f->count) return soul_complain(book, j, "\"%s\" has to be a list of %u numbers", f->name, (unsigned)f->count);
        const Json *one = j->first;
        for (unsigned i = 0; i < f->count; ++i, one = one->next)
            if (!number(book, one, f, &v[i])) return false;
        return true;
    }
    }
    return false;
}

bool soul_bind(SoulBook *book, const Json *object, const SoulForm *form, int32_t values[SOUL_VALUES])
{
    if (!object || object->kind != JSON_OBJECT) return soul_complain(book, object, "\"%s\" has to be an object", form->name);
    for (unsigned i = 0; i < form->count; ++i) {
        const SoulField *f = &form->fields[i];
        const Json *j = json_get(object, f->name);
        if (j) {
            if (!field(book, j, f, &values[f->place])) return false;
            continue;
        }
        if (f->needed) return soul_complain(book, object, "\"%s\" needs \"%s\"", form->name, f->name);
        const int other = f->kind == SOUL_PART || f->kind == SOUL_STEPS || f->kind == SOUL_NAMED ? SOUL_NONE : f->other;
        for (unsigned k = 0; k < (f->kind == SOUL_MANY ? f->count : 1); ++k) values[f->place + k] = other;
    }
    for (const Json *j = object->first; j; j = j->next) {
        bool known = !strcmp(j->key, "do") || !strcmp(j->key, "note");
        for (unsigned i = 0; i < form->count && !known; ++i) known = !strcmp(form->fields[i].name, j->key);
        if (!known) return soul_complain(book, j, "\"%s\" doesn't know \"%.60s\"", form->name, j->key);
    }
    return true;
}

int soul_steps(SoulBook *book, const Json *list)
{
    if (!list || list->kind != JSON_LIST) {
        soul_complain(book, list, "a list of steps has to come here");
        return SOUL_NONE;
    }
    if (!room(book, list->count + 1)) return SOUL_NONE;
    const unsigned first = book->count;
    book->count += list->count + 1;
    for (unsigned i = 0; i <= list->count; ++i) book->step[first + i] = (SoulStep){.form = SOUL_NONE};
    const Json *j = list->first;
    for (unsigned i = 0; j; ++i, j = j->next) {
        const char *name = json_text(j, "do", NULL);
        SoulStep s = {.form = SOUL_NONE};
        for (unsigned k = 0; name && k < book->steps_count; ++k)
            if (!strcmp(book->steps[k].name, name)) s.form = (int)k;
        if (s.form == SOUL_NONE) {
            soul_complain(book, j, name ? "there is no step \"%.60s\"" : "a step needs \"do\"", name);
            return SOUL_NONE;
        }
        if (!soul_bind(book, j, &book->steps[s.form], s.v)) return SOUL_NONE;
        book->step[first + i] = s;
    }
    return (int)first;
}

int32_t soul_color(const char *text)
{
    int32_t n = 0;
    if (!text || *text != '#' || strlen(text) != 7) return -1;
    for (const char *p = text + 1; *p; ++p) {
        const char *digits = "0123456789abcdef", *at = strchr(digits, *p >= 'A' && *p <= 'F' ? *p + 32 : *p);
        if (!at) return -1;
        n = n * 16 + (int32_t)(at - digits);
    }
    return n;
}
