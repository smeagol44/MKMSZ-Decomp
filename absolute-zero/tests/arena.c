/* No media, window or player profile. */
#include "arena.h"
#include <stdio.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%d %s\n", __LINE__, #x); return 1; } } while (0)

int main(void)
{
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
