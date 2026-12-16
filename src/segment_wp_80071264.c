typedef struct {
    short m[3][3];
} Matrix;

Matrix *func_80071264(Matrix *m, int *v)
{
    int i;
    for (i = 0; i < 3; i++) {
        m->m[i][0] = (m->m[i][0] * v[0]) >> 12;
        m->m[i][1] = (m->m[i][1] * v[1]) >> 12;
        m->m[i][2] = (m->m[i][2] * v[2]) >> 12;
    }
    return m;
}
