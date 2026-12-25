#include "roster.h"
#include "character.h"
#include "extract.h"
#include "merge.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The first sentence of `text` in small letters, up to `end`. The lines of
 * the game's menu are in capitals and end with /. */
static void sentence(const char *text, const char *end, char *out, size_t size)
{
    size_t n = 0;
    for (; text < end && n + 1 < size; ++text) {
        const int c = *text == '/' ? ' ' : (unsigned char)*text;
        if (c == ' ' && (!n || out[n - 1] == ' ')) continue;
        out[n] = (char)(n ? tolower(c) : toupper(c));
        ++n;
    }
    while (n && (out[n - 1] == ' ' || out[n - 1] == '.')) --n;
    out[n] = 0;
}

static void guides(RosterMember *m, const Character *c)
{
    for (int i = 0; i < POWERS; ++i) {
        const char *title = c->help[i], *command = strchr(title, '|');
        if (!*title || *title == '=' || !command) continue;
        const char *end = strchr(command + 1, '|');
        Guide *g = &m->guide[m->guides++];
        sentence(title, command, g->title, sizeof g->title);
        sentence(command + 1, end ? end : command + strlen(command), g->command, sizeof g->command);
    }
}

/* The first picture of his stance. */
static void portrait(RosterMember *m, const Character *c)
{
    const int stance = character_animation(c, "stance");
    const CharacterToken *t = stance < 0 ? NULL : &c->token[c->animation[stance].first];
    while (t && t->kind != TOKEN_SHOW && t->kind != TOKEN_QUICK && t->kind != TOKEN_END) ++t;
    if (!t || t->kind == TOKEN_END) return;
    const CharacterPicture *p = &c->sprite[t->a];
    if (p->width > PORTRAIT_SIDE || p->height > PORTRAIT_SIDE) return;
    m->width = p->width;
    m->height = p->height;
    m->key = 14695981039346656037u;
    for (int i = 0; i < p->width * p->height; ++i) {
        const uint16_t color = p->pixels[i] < BODY_COLORS ? c->body_color[p->pixels[i]] : 0;
        const uint32_t r = color & 31, g = color >> 5 & 31, b = color >> 10 & 31;
        if (p->pixels[i]) m->portrait[i] = 0xff000000u | (b << 3 | b >> 2) << 16 | (g << 3 | g >> 2) << 8 | (r << 3 | r >> 2);
        m->key = (m->key ^ m->portrait[i]) * 1099511628211u;
    }
}

/* False, with the reason in `file`, if he can't be played. */
static bool look(RosterMember *m, SoulEntry *file)
{
    Character *c = *file->error ? NULL : character_open(file->path, file->error);
    if (!c) return false;
    *m = (RosterMember){.file = *file, .pictures = c->sprites, .sounds = c->sounds};
    guides(m, c);
    portrait(m, c);
    character_close(c);
    m->origin = roster_origin(file);
    return true;
}

void roster_open(Roster *roster, const char *folder)
{
    unsigned count = 0;
    SoulEntry *entry = soul_scan(folder, &count);
    *roster = (Roster){0};
    if (count > ROSTER_MOST) count = ROSTER_MOST;
    roster->member = count ? calloc(count, sizeof *roster->member) : NULL;
    if (roster->member) {
        for (unsigned i = 0; i < count; ++i) roster->ready += look(&roster->member[roster->ready], &entry[i]);
        roster->count = roster->ready;
        for (unsigned i = 0; i < count; ++i)
            if (*entry[i].error) {
                RosterMember *m = &roster->member[roster->count++];
                m->file = entry[i];
                m->origin = roster_origin(&m->file);
            }
    }
    free(entry);
}

void roster_close(Roster *roster)
{
    free(roster->member);
    *roster = (Roster){0};
}

int roster_find(const Roster *roster, const char *id)
{
    for (unsigned i = 0; roster && i < roster->ready; ++i)
        if (!strcmp(roster->member[i].file.id, id)) return (int)i;
    return -1;
}

/* ---- Where a package comes from ------------------------------------------- */

/* Versions before the record wrote these packages. Their digests tell whether
 * somebody has changed one since. */
static const struct {
    const char *id;
    uint64_t digest;
} earlier[] = {
#include "earlier.inc"
};

static bool as_imported(const SoulPackage *p, const char *id)
{
    char error[SOUL_REASON];
    size_t size;
    const uint64_t now = soul_digest(p, EXTRACT_RECORD);
    uint8_t *data = soul_read(p, EXTRACT_RECORD, &size, error);
    if (data) {
        JsonFile file = json_read((const char *)data, size);
        const char *text = file.root ? json_text(file.root, "digest", "") : "";
        const bool same = now && strtoull(text, NULL, 16) == now;
        json_free(&file);
        free(data);
        return same;
    }
    for (size_t i = 0; now && i < sizeof earlier / sizeof *earlier; ++i)
        if (earlier[i].digest == now && !strcmp(earlier[i].id, id)) return true;
    return false;
}

RosterOrigin roster_origin(const SoulEntry *file)
{
    char id[SOUL_ID], error[SOUL_REASON];
    /* One that can't be opened is known by the name of its folder. */
    snprintf(id, sizeof id, "%s", *file->id ? file->id : file->name);
    char *dot = strchr(id, '.');
    if (dot) *dot = 0;
    RosterOrigin o = {.fighter = extract_find(id), .changed = true};
    SoulPackage p;
    if (o.fighter < 0 || !soul_open(&p, file->path, error)) return o;
    o.changed = !as_imported(&p, id);
    o.mergeable = merge_known(&p);
    o.older = p.revision < extract_revision((unsigned)o.fighter);
    soul_close(&p);
    return o;
}

bool roster_guarded(const RosterMember *m)
{
    return m->origin.fighter < 0 || m->origin.changed;
}

static bool renewable(const RosterMember *m)
{
    return m->origin.older && !roster_guarded(m);
}

static bool mergeable(const RosterMember *m)
{
    return m->origin.fighter >= 0 && m->origin.older && m->origin.changed && m->origin.mergeable;
}

unsigned roster_older(const Roster *roster)
{
    unsigned n = 0;
    for (unsigned i = 0; roster && i < roster->count; ++i) n += renewable(&roster->member[i]) || mergeable(&roster->member[i]);
    return n;
}

/* ---- Changing what is installed ------------------------------------------- */

static bool fail(char error[SOUL_REASON], const char *what, const char *path)
{
    snprintf(error, SOUL_REASON, "%s: %.140s", what, path);
    return false;
}

static bool is_there(const char *path)
{
    size_t size;
    uint8_t *file = soul_load(path, SOUL_MOST, &size);
    free(file);
    return file || soul_list(path, false, NULL, NULL);
}

/* A package leaves its place in one step, to where it is kept or to a name
 * that no list shows. `to` is that place. */
static bool set_aside(const char *path, const char *folder, bool guarded, char to[ROSTER_PATH], char error[SOUL_REASON])
{
    const char *name = path + strlen(path);
    while (name > path && name[-1] != '/') --name;
    const char *dot = strrchr(name, '.');
    const int stem = dot ? (int)(dot - name) : (int)strlen(name);
    char kept[1100];
    if (!guarded) {
        snprintf(to, ROSTER_PATH, "%.1000s/.old-%.100s", folder, name);
        soul_remove(to); /* of a program that was stopped */
    } else {
        snprintf(kept, sizeof kept, "%.1000s-kept", folder);
        if (!soul_folder(kept)) return fail(error, "This folder can't be written", kept);
        unsigned n = 1;
        do {
            if (n == 1) snprintf(to, ROSTER_PATH, "%s/%.80s", kept, name);
            else snprintf(to, ROSTER_PATH, "%s/%.*s-%u%s", kept, stem < 80 ? stem : 80, name, n, dot ? dot : "");
        } while (is_there(to) && ++n < 1000);
    }
    return soul_rename(path, to) || fail(error, "This can't be moved. Is it open in another program?", path);
}

/* Back to where it was. If even that fails, the error says where it lies. */
static void put_back(const char *aside, const char *path, char error[SOUL_REASON])
{
    if (*aside && !soul_rename(aside, path)) fail(error, "This couldn't be put back, and lies here", aside);
}

bool roster_exchange(const char *made, const char *to, const char *old, bool guarded, const char *folder, char kept[ROSTER_PATH], char error[SOUL_REASON])
{
    char aside[ROSTER_PATH] = "", other[ROSTER_PATH] = "";
    *kept = 0;
    if (old && !set_aside(old, folder, guarded, aside, error)) return false;
    /* Whatever else has this name was somebody's as well. */
    bool good = !is_there(to);
    if (!good) {
        good = set_aside(to, folder, true, other, error);
        if (!good) *other = 0;
    }
    if (good && !soul_rename(made, to)) good = fail(error, "This can't be written", to);
    if (!good) {
        put_back(other, to, error);
        put_back(aside, old, error);
        return false;
    }
    snprintf(kept, ROSTER_PATH, "%s", guarded ? aside : other);
    if (!guarded && *aside) soul_remove(aside);
    return true;
}

static bool renew(const SoulEntry *old, bool guarded, unsigned fighter, const uint8_t *donor, const char *folder, char kept[ROSTER_PATH], char error[SOUL_REASON])
{
    char made[EXTRACT_PATH], to[ROSTER_PATH];
    snprintf(to, sizeof to, "%.1000s/%s", folder, extract_id(fighter));
    if (!extract_aside(donor, fighter, folder, made, error)) return false;
    const bool good = roster_exchange(made, to, old ? old->path : NULL, guarded, folder, kept, error);
    if (!good) soul_remove(made);
    return good;
}

/* The new import with his changes in it. The old package is kept as well.
 * False also if the two don't fit together; then nothing has happened. */
static bool merge(const SoulEntry *old, unsigned fighter, const uint8_t *donor, const char *folder, char error[SOUL_REASON])
{
    char made[EXTRACT_PATH], to[ROSTER_PATH], kept[ROSTER_PATH];
    unsigned his = 0;
    SoulPackage package;
    if (!extract_aside(donor, fighter, folder, made, error)) return false;
    bool good = soul_open(&package, old->path, error);
    if (good) {
        good = merge_changes(&package, made, &his, error);
        soul_close(&package);
    }
    snprintf(to, sizeof to, "%.1000s/%s", folder, extract_id(fighter));
    good = good && roster_exchange(made, to, old->path, true, folder, kept, error);
    if (!good) soul_remove(made);
    return good;
}

bool roster_renew(const RosterMember *m, const uint8_t *donor, const char *folder, char kept[ROSTER_PATH], char error[SOUL_REASON])
{
    if (m->origin.fighter < 0) return fail(error, "This character isn't one of the Trilogy's", m->file.name);
    return renew(&m->file, roster_guarded(m), (unsigned)m->origin.fighter, donor, folder, kept, error);
}

bool roster_remove(const RosterMember *m, const char *folder, char kept[ROSTER_PATH], char error[SOUL_REASON])
{
    char aside[ROSTER_PATH];
    *kept = 0;
    if (!set_aside(m->file.path, folder, roster_guarded(m), aside, error)) return false;
    if (roster_guarded(m)) snprintf(kept, ROSTER_PATH, "%s", aside);
    else soul_remove(aside);
    return true;
}

bool roster_import(const Roster *roster, const uint8_t *donor, const char *folder, bool missing, RosterImport *done, char error[SOUL_REASON])
{
    *done = (RosterImport){0};
    for (unsigned i = 0; extract_id(i); ++i) {
        const RosterMember *m = NULL;
        char path[ROSTER_PATH], kept[ROSTER_PATH];
        for (unsigned k = 0; k < roster->count && !m; ++k)
            if (roster->member[k].origin.fighter == (int)i) m = &roster->member[k];
        if (m && mergeable(m) && merge(&m->file, i, donor, folder, error)) {
            ++done->merged;
            continue;
        }
        if (m && !renewable(m)) {
            done->stayed += m->origin.older;
            continue;
        }
        /* Something of his that isn't in the list isn't ours to replace. */
        snprintf(path, sizeof path, "%.1000s/%s", folder, extract_id(i));
        if (!m && (!missing || is_there(path))) continue;
        if (!renew(m ? &m->file : NULL, false, i, donor, folder, kept, error)) return false;
        ++*(m ? &done->renewed : &done->fresh);
    }
    return true;
}

/* The package that counts for this id, as soul_scan has it. */
static bool installed(const char *folder, const char *id, SoulEntry *found)
{
    unsigned count = 0;
    SoulEntry *entry = soul_scan(folder, &count);
    bool there = false;
    for (unsigned i = 0; i < count && !there; ++i)
        if (!*entry[i].error && !strcmp(entry[i].id, id)) {
            *found = entry[i];
            there = true;
        }
    free(entry);
    return there;
}

bool roster_install(const char *path, const char *folder, char id[SOUL_ID], char kept[ROSTER_PATH], char error[SOUL_REASON])
{
    Character *c = character_open(path, error);
    if (!c) return false;
    char to[ROSTER_PATH], part[ROSTER_PATH];
    snprintf(id, SOUL_ID, "%s", c->id);
    snprintf(to, sizeof to, "%.1000s/%s" SOUL_ENDING, folder, id);
    snprintf(part, sizeof part, "%.1000s/.%s-new" SOUL_ENDING, folder, id);
    character_close(c);
    *kept = 0;
    if (!soul_folder(folder)) return fail(error, "The folder for characters can't be written", folder);
    SoulPackage package, before;
    if (!soul_open(&package, path, error)) return false;
    const uint64_t digest = soul_digest(&package, NULL);
    /* Complete under another name first, so that a full disk ruins nothing. */
    bool good = soul_pack(&package, part, error), guarded = false;
    soul_close(&package);
    SoulEntry old;
    const bool there = good && installed(folder, id, &old);
    if (there) {
        const RosterOrigin o = roster_origin(&old);
        guarded = o.fighter < 0 || o.changed;
        char ignored[SOUL_REASON];
        if (guarded && soul_open(&before, old.path, ignored)) {
            if (soul_digest(&before, NULL) == digest) guarded = false; /* the same one again */
            soul_close(&before);
        }
    }
    good = good && roster_exchange(part, to, there ? old.path : NULL, guarded, folder, kept, error);
    if (!good) soul_remove(part);
    return good;
}
