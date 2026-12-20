#include "transform.h"

extern short field_802E823A, field_800B7574, field_800B7576;
extern int field_800C11A4;
extern short func_80015EA4(void);
extern int func_80015F80(int);

void func_80015E44(short a, short b)
{
    field_802E823A = a;
    field_800B7574 = b;
    field_800B7576 = a * b / 3;
}

int func_80015F28(void)
{
    short first = func_80015EA4();
    int product = first * func_80015EA4();
    field_800C11A4 = product;
    return product;
}

int func_80015FD8(int limit)
{
    return (unsigned)func_80015F80((unsigned)limit * 2) - limit;
}

extern int field_8009A5A0, field_800BF304;
extern float field_802C1A08;
extern volatile int field_802C177C, field_802C1780, field_802C1784;

int func_800707B4(int unused) { return field_8009A5A0; }

void view_set_focal_length(int focal_length)
{
    field_800BF304 = focal_length;
    field_802C1A08 = focal_length;
}

/* This setter uses only the translation. Preserve the three volatile
 * loads while mirroring each word into the floating-point transform. */
void transform_install_translation(void *input)
{
    volatile Transform *v = input;
    int x, y, z;
    x = v->x;
    field_802C177C = x;
    y = v->y;
    field_802C1780 = y;
    z = v->z;
    field_8011151C = x;
    field_80111520 = y;
    field_802C1784 = z;
    field_80111524 = z;
}

extern float func_8008A220(float), func_80089BD0(float);
/* One revolution uses 4096 angle units. Keep the stock float literal.
 * Each pair of wrappers has distinct entry points with identical math. */
#define ANGLE_STEP 0.00153398f
int angle_sine_q12(int angle) { return (int)(func_8008A220(angle * ANGLE_STEP) * Q12_ONE); }
int angle_sine_q12_alt(int angle) { return (int)(func_8008A220(angle * ANGLE_STEP) * Q12_ONE); }
int angle_cosine_q12(int angle) { return (int)(func_80089BD0(angle * ANGLE_STEP) * Q12_ONE); }
int angle_cosine_q12_alt(int angle) { return (int)(func_80089BD0(angle * ANGLE_STEP) * Q12_ONE); }
