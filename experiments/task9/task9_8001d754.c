/* Vertex layout corroborated by src/segment_wp_8001d520.c. */
typedef unsigned char byte;
typedef struct {
    short x, y, z, pad;
    short s, t;
    byte r, g, b, a;
} Vertex;
typedef struct {
    void *next;
    int field4;
    Vertex v[4];
} PrimitiveView;
extern unsigned short field_800C1F80;

void func_8001D754(PrimitiveView *p)
{
    int i;
    int scale = field_800C1F80;
    for (i = 0; i < 4; i++) {
        int r = p->v[i].r * scale;
        int g = p->v[i].g * scale;
        int b = p->v[i].b * scale;
        p->v[i].r = r / 128;
        p->v[i].g = g / 128;
        p->v[i].b = b / 128;
    }
}
