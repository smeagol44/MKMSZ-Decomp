typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned char byte;
typedef struct {
    short x;            /* 0x00 */
    short y;            /* 0x02 */
    int pad04[7];       /* 0x04 */
    u8 color[4][4];     /* 0x20 */
    int arg0;           /* 0x30 */
    int arg1;           /* 0x34 */
    u16 field38;        /* 0x38 */
    short field3A;      /* 0x3A */
    short field3C;      /* 0x3C */
    u16 field3E;        /* 0x3E */
    short field40;      /* 0x40 */
    u8 field42;         /* 0x42 */
    u8 field43;
    int field44;        /* 0x44 */
    int field48;        /* 0x48 */
    int field4C;        /* 0x4C */
} Params8001E578;

extern void func_8001E578(Params8001E578 *p);
extern int func_8001C528(byte *, int, int);

void func_80073CEC(byte *a0, int a1, int x, int y, int flags)
{
    Params8001E578 p;
    int v;

    v = func_8001C528(a0 + 4, 0x100, 0);
    p.color[3][2] = 0xFF;
    p.color[2][2] = 0xFF;
    p.color[1][2] = 0xFF;
    p.color[0][2] = 0xFF;
    p.color[3][1] = 0xFF;
    p.color[2][1] = 0xFF;
    p.color[1][1] = 0xFF;
    p.color[0][1] = 0xFF;
    p.color[3][0] = 0xFF;
    p.color[2][0] = 0xFF;
    p.color[1][0] = 0xFF;
    p.color[0][0] = 0xFF;
    p.arg0 = a1;
    p.arg1 = v - 0x80;
    p.field38 = 0;
    if (flags & 1)
        p.field38 = 0x10;
    if (flags & 2)
        p.field38 |= 0x20;
    p.x = x;
    p.y = y;
    p.field48 = 1;
    p.field3E = 2;
    p.field42 = 0xFF;
    p.field44 = 0x0C087008;
    func_8001E578(&p);
}
