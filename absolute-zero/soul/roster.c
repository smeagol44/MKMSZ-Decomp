#include "roster.h"
#include "character.h"
#include "extract.h"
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
            if (*entry[i].error) roster->member[roster->count++].file = entry[i];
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

/* Or something of his that can't be read any more: that isn't ours to replace. */
static bool installed(const Roster *roster, const char *folder, const char *id)
{
    char path[1024];
    if (snprintf(path, sizeof path, "%s/%s", folder, id) >= (int)sizeof path || soul_list(path, false, NULL, NULL)) return true;
    for (unsigned i = 0; i < roster->count; ++i)
        if (!strcmp(roster->member[i].file.id, id)) return true;
    return false;
}

int roster_import(const Roster *roster, const uint8_t *donor, const char *folder, char error[SOUL_REASON])
{
    int count = 0;
    for (unsigned i = 0; extract_id(i); ++i) {
        if (installed(roster, folder, extract_id(i))) continue;
        if (!extract_character(donor, i, folder, error)) return -1;
        ++count;
    }
    return count;
}

bool roster_install(const char *path, const char *folder, char id[SOUL_ID], char error[SOUL_REASON])
{
    Character *c = character_open(path, error);
    if (!c) return false;
    char to[1024], part[1040];
    snprintf(id, SOUL_ID, "%s", c->id);
    const bool folder_there = snprintf(to, sizeof to, "%s/%s", folder, c->id) < (int)sizeof to && soul_list(to, false, NULL, NULL);
    const bool fits = snprintf(to, sizeof to, "%s/%s" SOUL_ENDING, folder, c->id) < (int)sizeof to;
    character_close(c);
    if (folder_there) {
        snprintf(error, SOUL_REASON, "There is a folder with the character %s already. Remove that one first.", id);
        return false;
    }
    SoulPackage package;
    if (!fits || !soul_folder(folder)) {
        snprintf(error, SOUL_REASON, "The folder for characters can't be written.");
        return false;
    }
    if (!soul_open(&package, path, error)) return false;
    /* Complete under another name first, so that a full disk ruins nothing. */
    snprintf(part, sizeof part, "%s.part", to);
    bool good = soul_pack(&package, part, error);
    soul_close(&package);
    if (good && !(good = soul_rename(part, to))) snprintf(error, SOUL_REASON, "The package can't be written.");
    if (!good) remove(part);
    return good;
}
