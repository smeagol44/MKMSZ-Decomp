/* No media, window or player profile. */
#include "arena.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d %s\n", __LINE__, #x); return 1; } } while (0)

static int mechanisms(void)
{
    Ruleset r = rules_default();
    CHECK(rule_limit(V_IMPACT) == 2);
    CHECK(rule_visible(&r, V_IMPACT) && !r.value[V_IMPACT]);
    for (unsigned kind = 0; kind < VS_ARENAS; kind += 2) {
        const Arena *a = stages + kind;
        r.value[V_ARENA] = kind;
        for (int j = 0; j < a->traps; ++j) {
            int x = a->hammer[j];
            Body under = {.live = true, .x = x, .left = x-45, .right = x+45, .top = -204, .bottom = 16};
            Body body[] = {under,under};
            for (unsigned mode = VS_SETS; mode <= VS_TIMED; ++mode) {
                for (unsigned policy = 0; policy < 3; ++policy) {
                    Duel d;
                    r.value[V_MODE] = mode;
                    r.value[V_TRAPS] = policy == 2 ? 0 : 2;
                    r.value[V_IMPACT] = policy == 1;
                    CHECK(rule_limit(V_IMPACT) == 2);
    CHECK(rule_visible(&r, V_IMPACT) == (policy != 2));
                    duel_begin(&d, r, true);
                    unsigned strokes = 0, crush = 0;
                    Mechanism *m = &d.env.device[j];
                    for (int t = 1; t < 88; t++) {
                        Contacts h = {0};
                        duel_terrain(&d, body, &h);
                        if (kind == VS_MONASTERY && policy != 2 && t >= 35 && t <= 40) {
                            const int y[] = {-308,-276,-228,-164,-84,0};
                            CHECK(m->y == y[t-35]);
                        }
                        if (h.strike & (1u << j)) {
                            strokes++;
                            CHECK(kind == VS_FOUNDRY ? m->phase == 16 : t == 40);
                        }
                        if (h.crush) {
                            CHECK(h.crush == 3 && !h.graze);
                            if (kind == VS_FOUNDRY) CHECK(m->phase == HAMMER_HIT);
                            if (!crush && kind == VS_MONASTERY) CHECK(t == 38);
                            crush |= h.crush;
                        }
                    }
                    CHECK(strokes == (policy != 2) && crush == (policy == 2 ? 0 : 3));
                    CHECK(d.hp[0] == d.hp[1] && d.hp[0] == (policy == 2 ? 166u : policy ? 150u : 0u));
                    duel_score(&d, 0);
                    if (policy) CHECK(!d.ko && d.phase == VS_READY);
                    else {
                        CHECK(d.ko == 3 && !d.winner && d.phase == VS_BREAK_TIME);
                        CHECK(d.score[0] == d.score[1] && d.score[0] == (mode == VS_STOCKS ? 2u : 0u));
                        for (int n = 0; n < 3; n++) {
                            duel_next(&d);
                            CHECK(!d.ko && d.hp[0] == 166 && d.hp[1] == 166 && m->wait && !m->phase);
                            if (mode != VS_SETS) CHECK(d.bag[0].grace && d.bag[1].grace);
                        }
                    }
                }
            }
            /* One lethal center and one edge graze. The latter can only
             * charge once even when several descending samples overlap. */
            r = rules_default();
            r.value[V_ARENA] = kind;
            Duel d;
            duel_begin(&d, r, true);
            body[1].x += kind == VS_MONASTERY ? 100 : 76;
            body[1].left = body[1].x-45;
            body[1].right = body[1].x+45;
            for (int t = 0; t < 87; ++t) {
                Contacts h = {0};
                duel_terrain(&d, body, &h);
            }
            CHECK(!d.hp[0] && d.hp[1] == 150);
            duel_score(&d,0);
            CHECK(d.ko == 1 && d.winner == 2 && d.score[1] == 1);
        }
    }
    return 0;
}

static int falling(void)
{
    Ruleset r = rules_default();
    r.value[V_ARENA] = VS_GARDENS;
    CHECK(!rule_visible(&r, V_IMPACT) && !rule_visible(&r, V_TRAPS) && rule_visible(&r, V_FALL));
    for (int damage = 0; damage < 2; ++damage) {
        Duel d;
        r.value[V_FALL] = damage;
        duel_begin(&d, r, true);
        Body b[2] = {{.live=true, .x=-800}, {.live=true, .x=800}};
        for (int y = -250; y <= FALL_LIMIT; y++) {
            b[0].y = b[1].y = y;
            Contacts h = {0};
            duel_terrain(&d, b, &h);
            CHECK(h.scream == (y == FALL_COMMITTED ? 3u : 0u));
            CHECK(h.lost == (y == FALL_LIMIT ? 3u : 0u));
            if (y < FALL_LIMIT) CHECK(d.hp[0] == 166 && d.hp[1] == 166);
        }
        CHECK(!d.env.plunging && d.fall == 3 && d.hp[0] == d.hp[1] && d.hp[0] == (damage ? 126u : 0u));
        b[0].held = b[1].held = true;
        Contacts h = {0};
        duel_terrain(&d, b, &h);
        CHECK(!h.scream && !h.lost);
    }
    return 0;
}

int main(void)
{
    CHECK(!mechanisms() && !falling());
    Ruleset r = rules_default();
    CHECK(rule_valid(&r) && !rule_visible(&r, V_LIVES) && !rule_visible(&r, V_POOL));
    Duel d;
    duel_begin(&d, r, false);
    duel_score(&d, 3);
    CHECK(!d.winner && !d.result && !d.score[0] && !d.score[1]);
    duel_next(&d);
    duel_score(&d, 1);
    CHECK(d.winner == 2 && !d.result);
    duel_next(&d);
    d.remaining = 1;
    d.hp[0]--;
    duel_score(&d, 0);
    CHECK(d.result == 6 && d.score[1] == 2);
    r.value[V_MODE] = VS_STOCKS;
    r.value[V_LIVES] = 1;
    r.value[V_TIMER] = 0;
    duel_begin(&d, r, false);
    d.hp[0] = 45;
    d.mana[0] = 9;
    duel_score(&d, 2);
    duel_next(&d);
    CHECK(!d.remaining && d.hp[0] == 45 && d.mana[0] == 9 && d.hp[1] == 166 && d.score[1] == 1);
    duel_score(&d, 3);
    CHECK(d.result == 5);
    rule_change(&r, V_MODE, 1);
    CHECK(r.value[V_MODE] == VS_TIMED && r.value[V_TIMER]);
    for (int i = 0; i < 8; i++) { rule_change(&r, V_TIMER, -1); CHECK(rule_valid(&r)); }
    duel_begin(&d, r, false);
    duel_score(&d, 2);
    unsigned left = d.remaining;
    duel_next(&d);
    CHECK(d.remaining == left);
    d.remaining = 1;
    duel_score(&d, 1);
    CHECK(d.result == 4 && d.score[0] == d.score[1]);
    r.value[V_DROPS] = 3;
    r.value[V_ARENA] = VS_FOUNDRY;
    r.value[V_TRAPS] = 0;
    duel_begin(&d, r, false);
    int x[] = {-10, 10}, y[] = {0,0};
    uint16_t keys[] = {0,0};
    for (int i = 0; i < 119; i++) duel_environment(&d, x, y, keys);
    CHECK(d.hp[0] == 166 && d.hp[1] == 166 && !d.pickup);
    keys[0] = keys[1] = 2;
    duel_environment(&d, x, y, keys);
    CHECK(d.pickup == VS_RESTORE && !d.bag[0].count && !d.bag[1].count);
    keys[0] = keys[1] = 0;
    duel_environment(&d, x, y, keys);
    x[1] = 0;
    keys[0] = keys[1] = 2;
    duel_environment(&d, x, y, keys);
    CHECK(!d.pickup && d.bag[1].count == 1 && !d.bag[0].count);
    keys[0] = keys[1] = 0;
    d.hp[0] = d.hp[1] = 60;
    duel_environment(&d, x, y, keys);
    keys[1] = 2;
    duel_environment(&d, x, y, keys);
    CHECK(d.hp[1] == 115 && d.hp[0] == 60 && !d.bag[1].count);
    r.value[V_TRAPS] = 3;
    duel_begin(&d, r, false);
    d.elapsed = 95;
    duel_environment(&d, x, y, keys);
    CHECK(d.moving == 3 && d.hp[0] == 142 && d.hp[1] == 142);
    d.bag[0].fury = 2;
    CHECK(duel_damage(&d, 1, 12) == 18 && duel_damage(&d, 0, 12) == 12);
    d.bag[1].armor = 2;
    CHECK(duel_damage(&d, 1, 12) == 9);
    d.bag[1].grace = 2;
    CHECK(!duel_damage(&d, 1, 12));
    r.value[V_ARENA] = VS_GARDENS;
    duel_begin(&d, r, false);
    y[1] = 174;
    duel_environment(&d, x, y, keys);
    CHECK(d.hp[0] && !d.hp[1] && d.fall == 2);
    r.value[V_FALL] = 1;
    duel_begin(&d, r, false);
    duel_environment(&d, x, y, keys);
    CHECK(d.hp[1] == 126 && !d.moving);
    uint32_t digest = duel_digest(1, &d);
    d.bag[1].flash++;
    CHECK(duel_digest(1, &d) != digest);
    puts("Rounds, stocks, timed ties, hazards, rings and contested items passed");
    return 0;
}
