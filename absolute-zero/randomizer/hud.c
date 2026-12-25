#include "hud.h"
#include <stdio.h>
#include <string.h>

static void put(RunPicture *p, MarkKind kind, const StageMap *map, int x, int y)
{
    if (p->mark_count == MARKS) return;
    Mark *m = &p->marks[p->mark_count++];
    m->kind = kind;
    map_point(map, x, y, &m->column, &m->row);
}

static void marks(RunPicture *p, const Stage *stage, const Plan *plan, const uint8_t *rom, const StageMap *map)
{
    const StageState *s = stage_state(stage);
    for (unsigned i = 0; i < PICKUPS; ++i) {
        int x, y;
        if (places[i].stage != map->stage || !run_lies(stage, i)) continue;
        map_place(rom, i, &x, &y);
        const int reward = plan ? plan->at[i] : places[i].stock;
        const bool opens = reward >= FIRST_KEY && reward != FOREIGN && (reward < TRAP_ITEM || reward == FOREIGN_KEY);
        put(p, opens ? MARK_KEY : MARK_ITEM, map, x, y);
    }
    for (int i = 0; i < s->enemy_count; ++i)
        if (s->enemies[i].health > 0) put(p, MARK_ENEMY, map, s->enemies[i].x, s->enemies[i].y);
    if (p->mark_count == MARKS) --p->mark_count;
    put(p, MARK_PLAYER, map, s->player.x, s->player.y);
}

void reward_text(const Plan *plan, Reward reward, unsigned number, char *text, size_t size)
{
    const bool single = reward >= (int)POWER_ITEM && reward < (int)POWER_ITEM + POWERS;
    if ((reward == POWER || single) && number >= 1 && number <= POWERS)
        snprintf(text, size, "Power %u of %d: %s", number, POWERS, single ? reward_name(reward) : power_names[plan->order[number - 1]]);
    else if (reward >= REWARDS)
        snprintf(text, size, "%s", reward_name(reward));
    else if (reward >= FIRST_KEY)
        snprintf(text, size, "%s, for %s", reward_info[reward].name, world_stage(reward_info[reward].stage)->name);
    else
        snprintf(text, size, "%s", reward_info[reward].name);
}

void hud_take(RunPicture *p, const Stage *stage, const Plan *plan, const uint8_t *rom, const StageMap *map, const Choices *c)
{
    const StageState *s = stage_state(stage);
    memset(p, 0, sizeof *p);
    const WorldStage *w = world_stage(s->stage);
    if (c->value[CHOICE_MAP] && map->cells && map->stage == s->stage && s->player.action) {
        p->map = map;
        marks(p, stage, plan, rom, map);
    }
    p->toasty = randomizer_toasty(stage, &p->toasty_away);
    if (p->toasty_away < 0) p->toasty = NULL;
    if (!plan || !w) return;
    const RunState *t = run_state(stage);
    p->run = true;
    p->page = t->run.page;
    p->filled[KEY_PAGE] = t->amulet;
    for (int i = 0; i < BOXES; ++i)
        for (int j = 0; j < SLOTS; ++j) {
            const int item = t->run.box[i][j];
            if (item == NO_ITEM) continue;
            p->filled[i + 1] = true;
            const Reward r = reward_of_item(item);
            if ((unsigned)i + 1 == p->page) snprintf(p->items[j], sizeof p->items[j], "%s", r < REWARDS ? reward_info[r].name : "Combined item");
        }
    p->powers = t->run.powers;
    p->sparks = t->run.sparks;
    snprintf(p->stage, sizeof p->stage, "%s", w->name);
    for (unsigned i = 0; i < plan->count; ++i) {
        p->finds_powers |= plan->at[i] == POWER || (plan->network && plan->powers);
        if (places[i].stage != s->stage) continue;
        ++p->places;
        p->found += run_has(&t->run, i);
    }
    const uint32_t keys = run_keys(&t->run, plan);
    for (int k = FIRST_KEY; k < REWARDS; ++k) {
        if (!(keys & KEY(k)) || reward_info[k].stage != s->stage || p->key_count == 3) continue;
        snprintf(p->keys[p->key_count++], sizeof p->keys[0], "%s", reward_info[k].name);
        p->filled[KEY_PAGE] = true;
    }
    /* In a multiworld the news come from everywhere, by the clock. The desk
     * puts them in. */
    if (!c->value[CHOICE_NEWS] || plan->network) return;
    for (unsigned i = 0; i < MESSAGES && i < t->news_count; ++i) {
        const News *n = &t->news[(t->news_count - 1 - i) % NEWS];
        const float age = (float)(t->run.steps - n->step) / 30.f;
        char what[64];
        if (age >= MESSAGE_TIME) break;
        reward_text(plan, (Reward)n->reward, n->page, what, sizeof what);
        p->age[p->message_count] = age;
        snprintf(p->message[p->message_count++], sizeof p->message[0], "%s%s", what,
                 n->page == NEWS_NO_ROOM ? "  -  no room, it comes when there is" : "");
    }
}
