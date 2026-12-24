#ifndef AZ_ROUTE_H
#define AZ_ROUTE_H
#include "player.h"

/* Ticks are zero based. Each interval is half open. Values are host controls,
 * not a recorded game trace. Movement, poses and timing come from the engine. */
enum { ROUTE_TICKS = 930 };
static inline uint16_t route_at(unsigned tick)
{
    static const struct { uint16_t start, end, buttons; } route[] = {
        {10,48,KEY_RIGHT}, {55,80,KEY_LEFT}, {85,86,KEY_TURN},
        {100,120,KEY_RUN|KEY_LEFT}, {131,132,KEY_UP}, {170,183,KEY_UP|KEY_RIGHT},
        {225,235,KEY_BLOCK}, {250,251,KEY_HP}, {286,287,KEY_LP},
        {322,323,KEY_HK}, {358,359,KEY_LK}, {400,601,KEY_DOWN},
        {410,411,KEY_HP}, {442,443,KEY_LP}, {474,475,KEY_HK}, {512,513,KEY_LK},
        {544,549,KEY_BLOCK}, {570,571,KEY_TURN}, {615,616,KEY_TURN},
        {640,641,KEY_HK|KEY_RIGHT}, {680,681,KEY_LK|KEY_RIGHT},
        {717,718,KEY_UP}, {721,722,KEY_HK}, {760,766,KEY_UP|KEY_LEFT},
        {767,768,KEY_HP}, {800,806,KEY_UP|KEY_RIGHT}, {806,807,KEY_LK},
        {840,884,KEY_LEFT|KEY_RUN}, {884,894,KEY_LEFT|KEY_UP}
    };
    uint16_t word = 0;
    for (size_t i = 0; i < sizeof(route)/sizeof(route[0]); ++i)
        if (tick >= route[i].start && tick < route[i].end) word |= route[i].buttons;
    return word;
}

static inline uint16_t duel_at(unsigned tick)
{
    if (tick < 55) return KEY_BLOCK;
    if (tick >= 60 && tick < 430) {
        unsigned step = (tick-60)%30;
        if (step < 10) return KEY_RIGHT;
        if (step == 11) return KEY_HK;
    }
    if (tick >= 455 && tick < 485) return KEY_UP;
    return 0;
}
#endif
