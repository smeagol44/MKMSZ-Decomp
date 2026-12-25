#include "seat.h"
#include "hud.h"
#include "lines.h"
#include <byward/sha256.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void seat_renew(Seat *seat, const Client *c, const char *server)
{
    snprintf(seat->server, sizeof seat->server, "%s", server);
    snprintf(seat->name, sizeof seat->name, "%s", c->login.name);
    snprintf(seat->password, sizeof seat->password, "%s", c->login.password);
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i) {
        const ApItem *item = &c->scout[i];
        seat->scout[i] = *item;
        client_clean(seat->what[i], sizeof seat->what[i], client_item(c, item->player, item->item));
        client_clean(seat->whose[i], sizeof seat->whose[i], client_player(c, item->player));
    }
}

void seat_new(Seat *seat, const Client *c, const char *server)
{
    RunOptions o;
    memset(seat, 0, sizeof *seat);
    memcpy(seat->room, c->room, sizeof seat->room);
    seat->team = c->team;
    seat->slot = c->slot;
    seat->rules = c->rules;
    seat->death_link = c->rules.death_link;
    seat_renew(seat, c, server);
    seat_options(seat, &o);
    run_new(&o, &seat->run);
    seat->run.share.stages = seat->rules.locked ? 0 : 0xff;
}

static int reward_at(const Seat *seat, unsigned place)
{
    const ApItem *item = &seat->scout[place];
    const int reward = item->player == seat->slot ? client_reward(item->item) : -1;
    /* A trap for somebody else looks like something good, as the convention is. */
    return reward >= 0 ? reward : item->flags & (AP_OPENS | AP_TRAP) ? FOREIGN_KEY : FOREIGN;
}

void seat_options(const Seat *seat, RunOptions *o)
{
    const ApRules *r = &seat->rules;
    memset(o, 0, sizeof *o);
    memcpy(o->plan.seed, r->seed, sizeof o->plan.seed);
    o->plan.network = true;
    o->plan.powers = r->powers != AP_POWERS_EXPERIENCE;
    o->plan.single = r->powers == AP_POWERS_SINGLE;
    o->plan.clears = true;
    o->plan.required = r->required;
    o->plan.enemies = r->enemies;
    memcpy(o->plan.order, r->order, sizeof o->plan.order);
    for (unsigned i = 0; i < POWERS; ++i) o->plan.shuffle_powers |= r->order[i] != i;
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i) o->plan.at[i] = (uint8_t)reward_at(seat, i);
    o->difficulty = r->difficulty;
    o->lives = r->lives;
    o->continues = r->continues;
    o->keep_health = r->keep_health;
}

void seat_choices(const Seat *seat, Choices *c)
{
    const ApRules *r = &seat->rules;
    choices_default(c);
    memcpy(c->seed, r->seed, sizeof r->seed);
    c->value[CHOICE_DIFFICULTY] = r->difficulty;
    c->value[CHOICE_LIVES] = r->lives;
    c->value[CHOICE_CONTINUES] = r->continues;
    c->value[CHOICE_HEALTH] = r->keep_health;
    c->value[CHOICE_POWERS] = r->powers != AP_POWERS_EXPERIENCE;
    c->value[CHOICE_CLEARS] = 1;
    c->value[CHOICE_ENEMIES] = r->enemies;
    c->value[CHOICE_REQUIRED] = r->required + 1;
}

unsigned seat_cleared(const Seat *seat)
{
    unsigned n = 0;
    for (unsigned i = 0; i < CLEAR_COUNT; ++i) n += seat->run.cleared >> i & 1;
    return n;
}

bool seat_won(const Seat *seat)
{
    return seat->run.share.won && (seat->rules.goal != AP_GOAL_ALL_STAGES || seat_cleared(seat) == CLEAR_COUNT);
}

void seat_found(const Seat *seat, const Plan *plan, unsigned place, unsigned number, char *text, size_t size)
{
    const int reward = plan->at[place];
    if (reward < FOREIGN) reward_text(plan, (Reward)reward, number, text, size);
    else snprintf(text, size, "%s for %s", seat->what[place], seat->whose[place]);
}

/* ---- The file ---------------------------------------------------------------- */

static void write_share(Lines *o, const Share *h)
{
    uint8_t order[POWERS];
    memcpy(order, h->order, sizeof order);
    lines_add(o, "ap_keys=%lu\nap_received=%lu\nap_stages=%u\nap_have=%u\n", (unsigned long)h->keys, (unsigned long)h->received, h->stages, h->have);
    lines_hex(o, "ap_order", order, sizeof order);
    lines_hex(o, "ap_given", h->given, sizeof h->given);
    lines_add(o, "ap_owed=");
    for (unsigned i = 0; i < FIRST_KEY; ++i) lines_add(o, "%u%s", h->owed[i], i + 1 < FIRST_KEY ? "," : "\n");
    lines_add(o, "ap_traps=%u,%u,%u\nap_mourned=%lu\nap_won=%d\n", h->traps[0], h->traps[1], h->traps[2], (unsigned long)h->mourned, h->won);
}

static bool read_share(Share *h, const char *text)
{
    enum { MANY = 0x7fffffff };
    long v[FIRST_KEY];
#define FIELD(name, field, type, high)                                     \
    if (!lines_numbers(text, name, 0, high, v, 1)) return false;           \
    h->field = (type)v[0]
    FIELD("ap_keys", keys, uint32_t, ALL_KEYS);
    FIELD("ap_received", received, uint32_t, MANY);
    FIELD("ap_stages", stages, uint8_t, 255);
    FIELD("ap_have", have, uint16_t, (1 << POWERS) - 1);
    FIELD("ap_mourned", mourned, uint32_t, MANY);
    FIELD("ap_won", won, bool, 1);
#undef FIELD
    if (!lines_unhex(text, "ap_order", h->order, sizeof h->order) || !lines_unhex(text, "ap_given", h->given, sizeof h->given) ||
        !lines_numbers(text, "ap_owed", 0, 999, v, FIRST_KEY)) return false;
    unsigned seen = 0;
    for (unsigned i = 0; i < POWERS; ++i) seen |= h->order[i] < POWERS ? 1u << h->order[i] : 0;
    if (seen != (1u << POWERS) - 1) return false;
    for (unsigned i = 0; i < FIRST_KEY; ++i) h->owed[i] = (uint16_t)v[i];
    if (!lines_numbers(text, "ap_traps", 0, 99, v, TRAPS)) return false;
    for (unsigned i = 0; i < TRAPS; ++i) h->traps[i] = (uint8_t)v[i];
    return true;
}

size_t seat_write(const Seat *s, char *text, size_t size)
{
    const ApRules *r = &s->rules;
    Choices rules;
    seat_choices(s, &rules);
    Lines o = {text, size, run_write(&rules, &s->run, text, size)};
    lines_add(&o, "# Archipelago session\nap_format=1\nap_server=%s\nap_name=%s\nap_password=%s\nap_room=%s\nap_team=%d\nap_slot=%d\n", s->server, s->name,
              s->password, s->room, s->team, s->slot);
    lines_add(&o, "ap_goal=%d\nap_required=%d\nap_powers=%d\nap_amnesty=%d\nap_locked=%d\nap_link=%d\nap_death_link=%d\nap_deaths=%lu\nap_played=%lld\n", r->goal,
              r->required, r->powers, r->amnesty, r->locked, r->death_link, s->death_link, (unsigned long)s->deaths, (long long)s->played);
    lines_hex(&o, "ap_powers_order", r->order, sizeof r->order);
    write_share(&o, &s->run.share);
    /* The item, whose it is, what it does, and both names. */
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i)
        lines_add(&o, "ap_place%u=%lld,%d,%u,%s\t%s\n", i, (long long)s->scout[i].item, s->scout[i].player, s->scout[i].flags, s->what[i], s->whose[i]);
    return o.length;
}

static bool read_place(Seat *s, const char *text, unsigned i)
{
    char key[24], line[SEAT_WHAT + AP_NAME + 64], *end;
    snprintf(key, sizeof key, "ap_place%u", i);
    if (!lines_text(text, key, line, sizeof line)) return false;
    ApItem *item = &s->scout[i];
    item->place = (int64_t)i + AP_FIRST_ID;
    item->item = strtoll(line, &end, 10);
    if (*end != ',') return false;
    item->player = (int)strtol(end + 1, &end, 10);
    if (*end != ',') return false;
    item->flags = (unsigned)strtoul(end + 1, &end, 10);
    char *whose = *end == ',' ? strchr(end, '\t') : NULL;
    if (!whose) return false;
    *whose = 0;
    client_clean(s->what[i], sizeof s->what[i], end + 1);
    client_clean(s->whose[i], sizeof s->whose[i], whose + 1);
    return true;
}

bool seat_read(Seat *s, const char *text)
{
    enum { MANY = 0x7fffffff };
    ApRules *r = &s->rules;
    Choices rules;
    char played[32] = "";
    long v;
    memset(s, 0, sizeof *s);
    choices_default(&rules);
    if (!lines_numbers(text, "ap_format", 1, 1, &v, 1) || !run_read(&rules, &s->run, text) || strlen(rules.seed) != SEED_LENGTH) return false;
    memcpy(r->seed, rules.seed, sizeof r->seed);
    r->difficulty = rules.value[CHOICE_DIFFICULTY];
    r->lives = rules.value[CHOICE_LIVES];
    r->continues = rules.value[CHOICE_CONTINUES];
    r->keep_health = rules.value[CHOICE_HEALTH];
    r->enemies = rules.value[CHOICE_ENEMIES];
    if (!lines_text(text, "ap_server", s->server, sizeof s->server) || !lines_text(text, "ap_name", s->name, sizeof s->name) ||
        !lines_text(text, "ap_password", s->password, sizeof s->password) || !lines_text(text, "ap_room", s->room, sizeof s->room)) return false;
#define FIELD(name, to, low, high)                                 \
    if (!lines_numbers(text, name, low, high, &v, 1)) return false; \
    to = v
    FIELD("ap_team", s->team, 0, MANY);
    FIELD("ap_slot", s->slot, 1, MANY);
    FIELD("ap_goal", r->goal, 0, 1);
    FIELD("ap_required", r->required, 0, POWERS);
    FIELD("ap_powers", r->powers, 0, 2);
    FIELD("ap_amnesty", r->amnesty, 1, 99);
    FIELD("ap_locked", r->locked, 0, 1);
    FIELD("ap_link", r->death_link, 0, 1);
    FIELD("ap_death_link", s->death_link, 0, 1);
    FIELD("ap_deaths", s->deaths, 0, MANY);
#undef FIELD
    if (lines_text(text, "ap_played", played, sizeof played)) s->played = strtoll(played, NULL, 10);
    if (!lines_unhex(text, "ap_powers_order", r->order, sizeof r->order) || !read_share(&s->run.share, text)) return false;
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i)
        if (!read_place(s, text, i)) return false;
    /* A plan from all that is the last word on whether it fits together. */
    RunOptions o;
    Plan plan;
    seat_options(s, &o);
    return plan_make(&o.plan, &plan);
}

/* What tells one multiworld from every other, and never changes in it. */
static void name_folder(const char *room, int team, int slot, const ApRules *r, const ApItem *scout, char folder[SEAT_FOLDER])
{
    char text[AP_NAME * 2 + 160];
    uint8_t digest[32];
    size_t n = 0;
    Sha sha;
    sha_init(&sha);
#define ADD(...) sha_add(&sha, (const uint8_t *)text, (uint32_t)snprintf(text, sizeof text, __VA_ARGS__))
    ADD("%s/%d/%d/%s/%d %d %d %d %d %d %d %d %d %d %d/", room, team, slot, r->seed, r->goal, r->required, r->powers, r->difficulty, r->lives, r->continues,
        r->amnesty, r->locked, r->enemies, r->keep_health, r->death_link);
    sha_add(&sha, r->order, sizeof r->order);
    for (unsigned i = 0; i < PLACES_WITH_CLEARS; ++i) ADD("%lld,%d;", (long long)scout[i].item, scout[i].player);
#undef ADD
    sha_end(&sha, digest);
    /* Readable first, and then what makes it the only one. */
    for (const char *p = room; *p && n < 40; ++p) folder[n++] = isalnum((unsigned char)*p) ? *p : '-';
    n += (size_t)snprintf(folder + n, SEAT_FOLDER - n, "-%d-", slot);
    for (unsigned i = 0; i < 8; ++i) n += (size_t)snprintf(folder + n, SEAT_FOLDER - n, "%02x", digest[i]);
}

void seat_folder(const Seat *s, char folder[SEAT_FOLDER])
{
    name_folder(s->room, s->team, s->slot, &s->rules, s->scout, folder);
}

bool seat_same(const Seat *s, const Client *c)
{
    char mine[SEAT_FOLDER], theirs[SEAT_FOLDER];
    seat_folder(s, mine);
    name_folder(c->room, c->team, c->slot, &c->rules, c->scout, theirs);
    return !strcmp(mine, theirs);
}
