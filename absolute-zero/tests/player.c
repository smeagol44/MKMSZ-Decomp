#include "player.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { unsigned seen, named; uint32_t digest; int line; } Test;
#define CHECK(expr) do { if (!(expr)) { t->line = __LINE__; return false; } } while (0)
static bool exchange(void *context, const PlayerPose *p, PlayerInput *input)
{
    Test *t = context;
    unsigned n = p->tick;
    CHECK(n == t->seen++);
    CHECK(p->width == 8 && p->height == 16);
    CHECK(p->dx == (p->flipped ? 6 : 2) && p->dy == -4);
    CHECK(p->image == 0x500);
    if (n >= 5 && n < 10) {
        CHECK(p->action == 0x305 && p->period == 4 && p->vx == 0x10000);
        CHECK(p->x == (int)(n-5)*768);
    }
    if (n == 10) CHECK(p->x == 3840 && !p->vx && p->action == 0x303);
    if (n == 14) CHECK(p->action == 0x307 && p->vx == -0x8000);
    if (n == 20) CHECK(p->x == 2688 && !p->vx);
    if (n == 24) CHECK(p->flipped && p->request == 23 && p->wait == 2);
    if (n == 32) CHECK(p->action == 0x30e && p->vx == -0x90000);
    if (n == 40) CHECK(p->action == 0x302 && p->wait == 2);
    if (n == 55) CHECK(p->action == 0x700);
    if (n == 70) CHECK(p->action == 0x303 && p->buttons == KEY_UP);
    if (n == 71) CHECK(p->action == 0x30a && p->vy == -0xb47ae);
    if (n == 72) CHECK(p->y == -2888*3 && p->vy == -0xb47ae + 2*0x7851);
    if (n == 97) CHECK(!p->y && p->action == 0x304);
    if (n == 110) {
        CHECK(p->action == 0x303);
        t->digest = p->digest;
        return false;
    }
    uint16_t word = 0;
    if (n >= 4 && n < 9) word = KEY_RIGHT;
    if (n >= 13 && n < 16) word = KEY_LEFT;
    if (n == 21) word = KEY_TURN;
    if (n >= 31 && n < 34) word = KEY_LEFT|KEY_RUN;
    if (n >= 39 && n < 44) word = KEY_DOWN;
    if (n >= 54 && n < 57) word = KEY_BLOCK;
    if (n == 69 || n == 70) word = KEY_UP;
    input->buttons = word;
    input->pressed = word & ~p->buttons;
    return true;
}

static void visits(void *ctx, uint32_t address, const char *name, unsigned count)
{
    Test *t = ctx;
    if (count && ((address == 0x80028f3c && !strcmp(name,"player_process")) ||
        address == 0x80030178 || address == 0x80030208 || address == 0x800155c0 ||
        address == 0x8001bda0 || address == 0x800321d0)) ++t->named;
}

int main(void)
{
    FighterMedia m = {.size = FIGHTER_SIZE, .floor_min = -400, .floor_max = 400, .idle_rate = 4, .forward = {4,4096}, .backward = {3,2048}};
    m.words = calloc(FIGHTER_SIZE/4, 4);
    if (!m.words) return 1;
    /* Fabricated animation with six frames, a loop, a turn and a single
     * descriptor. The same structure exercises forward and reverse scans. */
    uint32_t *w = m.words;
    for (int i = 0; i < 65; ++i) w[i] = 0x200;
    for (int i = 0; i < 6; ++i) w[0x200/4+i] = 0x400;
    w[0x218/4] = 1; w[0x21c/4] = 0x200;
    w[3] = 0x240;
    w[0x240/4] = 0x400; w[0x244/4] = 2; w[0x248/4] = 0x400;
    w[4] = w[12] = 0x260;
    w[0x260/4] = w[0x264/4] = w[0x268/4] = 0x400;
    w[0x400/4] = 0x408; w[0x408/4] = 0x500; w[0x40c/4] = 0x80010;
    w[0x410/4] = 0x2fffc;
    m.maps[4][11] = 23; m.maps[4][2] = 11;
    if (!player_run(&m, exchange, visits, NULL)) return 2;
    for (int i = 0; i < 8; i++) m.moves[i] = 0x80033384;
    uint32_t digest = 0;
    for (int run = 0; run < 2; ++run) {
        Test t = {0};
        const char *err = player_run(&m, exchange, visits, &t);
        if (err || t.line || t.seen != 111 || t.named != 6 || (run && digest != t.digest)) {
            fprintf(stderr,"at %u, line %d, %u names, %s\n",t.seen,t.line,t.named,err ? err : "unexpected pose");
            return 3;
        }
        digest = t.digest;
    }
    media_close(&m);
    return 0;
}
