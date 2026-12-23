#include "action_calls.h"


void actor_scale_channels(Actor *actor)
{
    int product0;
    int product2;
    int product4;
    int product6;
    int product8;
    int product10;
    int product1;
    int product3;
    int product5;
    int product7;
    int product9;
    int product11;

    product0 = actor->channels[0][0] * actor->red_scale;
    if (product0 < 0) {
        product0 += 0x7F;
    }
    product1 = actor->channels[0][1] * actor->red_scale;
    actor->channels[0][0] = (signed char) (product0 >> 7);
    if (product1 < 0) {
        product1 += 0x7F;
    }
    product2 = actor->channels[0][2] * actor->red_scale;
    actor->channels[0][1] = (signed char) (product1 >> 7);
    if (product2 < 0) {
        product2 += 0x7F;
    }
    product3 = actor->channels[0][3] * actor->red_scale;
    actor->channels[0][2] = (signed char) (product2 >> 7);
    if (product3 < 0) {
        product3 += 0x7F;
    }
    product4 = actor->channels[1][0] * actor->green_scale;
    actor->channels[0][3] = (signed char) (product3 >> 7);
    if (product4 < 0) {
        product4 += 0x7F;
    }
    product5 = actor->channels[1][1] * actor->green_scale;
    actor->channels[1][0] = (signed char) (product4 >> 7);
    if (product5 < 0) {
        product5 += 0x7F;
    }
    product6 = actor->channels[1][2] * actor->green_scale;
    actor->channels[1][1] = (signed char) (product5 >> 7);
    if (product6 < 0) {
        product6 += 0x7F;
    }
    product7 = actor->channels[1][3] * actor->green_scale;
    actor->channels[1][2] = (signed char) (product6 >> 7);
    if (product7 < 0) {
        product7 += 0x7F;
    }
    product8 = actor->channels[2][0] * actor->blue_scale;
    actor->channels[1][3] = (signed char) (product7 >> 7);
    if (product8 < 0) {
        product8 += 0x7F;
    }
    product9 = actor->channels[2][1] * actor->blue_scale;
    actor->channels[2][0] = (signed char) (product8 >> 7);
    if (product9 < 0) {
        product9 += 0x7F;
    }
    product10 = actor->channels[2][2] * actor->blue_scale;
    actor->channels[2][1] = (signed char) (product9 >> 7);
    if (product10 < 0) {
        product10 += 0x7F;
    }
    product11 = actor->channels[2][3] * actor->blue_scale;
    actor->channels[2][2] = (signed char) (product10 >> 7);
    if (product11 < 0) {
        product11 += 0x7F;
    }
    actor->channels[2][3] = (signed char) (product11 >> 7);
}
