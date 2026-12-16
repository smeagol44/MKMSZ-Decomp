typedef struct Hull {
    short normal[6][4];
    int point[6][4];
} Hull;
extern void func_80070828(int *v, short *out);
int func_80034F80(int *pos, Hull *h)
{
    int v[3];
    short n[4];
    int i;
    for (i = 0; i < 6; i++) {
        v[0] = pos[0] - h->point[i][0];
        v[1] = pos[1] - h->point[i][1];
        v[2] = 0;
        func_80070828(v, n);
        if (n[0] * h->normal[i][0] + n[1] * h->normal[i][1] > 0)
            return 0;
    }
    return 1;
}
