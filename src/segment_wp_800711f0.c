typedef struct {
    short m[3][3];
    int x, y, z;
} Transform;

extern Transform field_802C1768;

void func_800711F0(Transform *out)
{
    int i, j;
    for (i = 0; i < 3; i++)
        for (j = 0; j < 3; j++)
            out->m[i][j] = field_802C1768.m[i][j];
    out->x = field_802C1768.x;
    out->y = field_802C1768.y;
    out->z = field_802C1768.z;
}
