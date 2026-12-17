typedef struct { short m[3][3]; int x, y, z; } Transform;
extern Transform field_802C1768;
extern float field_801114F8[3][3];
extern int field_80111DBC;
void func_800710F0(unsigned short in[3][3])
{
    int i, j, bit;
    float f;
    bit = 0;
    field_80111DBC = 0;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            short v; field_802C1768.m[i][j] = v = in[i][j]; field_801114F8[i][j] = f = v * (1.0f / 4096.0f);
            if (f == 1.0f) field_80111DBC |= 1 << bit;
            else if (f == 0.0f) field_80111DBC |= 2 << bit;
            bit += 2;
        }
    }
}
