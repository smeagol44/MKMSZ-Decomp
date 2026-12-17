typedef struct { int field0; int top; int field8; int fieldC; int height; } Span;
int func_80034C00(int y, Span *s)
{
    y >>= 8;
    if (s->top >= y)
        return y >= s->top - s->height;
    return 0;
}
