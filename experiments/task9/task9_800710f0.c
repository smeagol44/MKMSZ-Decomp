/* Matrix layout corroborated by src/segment_wp_800711f0.c. */
typedef struct { short m[3][3]; } Matrix16;
typedef struct { float m[3][3]; } MatrixFloat;
extern Matrix16 field_802C1768;
extern MatrixFloat D_801114F8;
extern unsigned int D_80111DBC;

void func_800710F0(const Matrix16 *in)
{
    int i, j, bit = 0;
    D_80111DBC = 0;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 3; j++) {
            short value = in->m[i][j];
            float scaled = value * (1.0f / 4096.0f);
            field_802C1768.m[i][j] = value;
            D_801114F8.m[i][j] = scaled;
            if (scaled == 1.0f)
                D_80111DBC |= 1u << bit;
            else if (scaled == 0.0f)
                D_80111DBC |= 2u << bit;
            bit += 2;
        }
    }
}
