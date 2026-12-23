#include "angle_math.h"
#include "transform.h"

extern short field_802E823A, field_800B7574, field_800B7576;
extern int field_800C11A4;
extern short random_step(void);
extern int random_uniform(int);

void random_seed(short a, short b)
{
    field_802E823A = a;
    field_800B7574 = b;
    field_800B7576 = a * b / 3;
}

int random_word(void)
{
    short first = random_step();
    int product = first * random_step();
    field_800C11A4 = product;
    return product;
}

int random_spread(int limit)
{
    return (unsigned)random_uniform((unsigned)limit * 2) - limit;
}

extern int field_8009A5A0, view_focal_length;
extern float field_802C1A08;
extern volatile int field_802C177C, field_802C1780, field_802C1784;

int pad_read_sample_word(int unused) { return field_8009A5A0; }

void view_set_focal_length(int focal_length)
{
    view_focal_length = focal_length;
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
    installed_translation_x = x;
    installed_translation_y = y;
    field_802C1784 = z;
    installed_translation_z = z;
}

/* One revolution uses 4096 angle units. Keep the stock float literal.
 * Each pair of wrappers has distinct entry points with identical math. */
#define ANGLE_STEP 0.00153398f
int angle_sine_q12(int angle) { return (int)(__sinf(angle * ANGLE_STEP) * Q12_ONE); }
int angle_sine_q12_alt(int angle) { return (int)(__sinf(angle * ANGLE_STEP) * Q12_ONE); }
int angle_cosine_q12(int angle) { return (int)(__cosf(angle * ANGLE_STEP) * Q12_ONE); }
int angle_cosine_q12_alt(int angle) { return (int)(__cosf(angle * ANGLE_STEP) * Q12_ONE); }
