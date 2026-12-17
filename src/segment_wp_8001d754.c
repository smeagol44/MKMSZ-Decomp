extern unsigned short field_800C1F80[];
typedef struct { unsigned char pad[4]; unsigned char r, g, b, a; unsigned char pad2[8]; } Light;
typedef struct { unsigned char pad[0x10]; Light l[4]; } Lights;
void func_8001D754(void *arg)
{
    Lights *p = arg;
    int i;
    int s = field_800C1F80[0];
    for (i = 0; i < 4; i++) {
        int r = p->l[i].r, g = p->l[i].g, b = p->l[i].b;
        p->l[i].r = (r * s) / 128;
        p->l[i].g = (g * s) / 128;
        p->l[i].b = (b * s) / 128;
    }
}
