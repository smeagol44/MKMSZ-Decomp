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
extern float field_8011151C, field_80111520, field_80111524;

int func_800707B4(int unused) { return field_8009A5A0; }

void func_80070804(int value)
{
    field_800BF304 = value;
    field_802C1A08 = value;
}

typedef struct {
    volatile int pad[5], x, y, z;
} VectorView;

void func_80071088(VectorView *v)
{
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
#define ANGLE_STEP 0.00153398f
int func_800712E4(int a) { return (int)(func_8008A220(a * ANGLE_STEP) * 4096.0f); }
int func_8007133C(int a) { return (int)(func_8008A220(a * ANGLE_STEP) * 4096.0f); }
int func_800713E8(int a) { return (int)(func_80089BD0(a * ANGLE_STEP) * 4096.0f); }
int func_80071440(int a) { return (int)(func_80089BD0(a * ANGLE_STEP) * 4096.0f); }
