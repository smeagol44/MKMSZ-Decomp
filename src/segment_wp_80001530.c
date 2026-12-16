#include "actors.h"
typedef struct QNode { void *prev, *next; int src, dst, len; volatile unsigned int flags; int pad18; } QNode;
typedef struct { int src, dst, len, flags; } QReq;
extern QReq D_800B7548;
extern QNode D_802E6E60[];
extern QNode *func_80001618(QNode *);

void func_80001530(int src, int dst, int len, int flags)
{
    QNode *node = D_802E6E60;
    int chunk;
    D_800B7548.src = src;
    D_800B7548.dst = dst;
    D_800B7548.len = len;
    D_800B7548.flags = flags;
    for (;;) {
        chunk = D_800B7548.len;
        if (chunk > 0x6000)
            chunk = 0x6000;
        node->src = D_800B7548.src;
        node->dst = D_800B7548.dst;
        node->len = chunk;
        node->flags = D_800B7548.flags;
        func_80001618(node);
        D_800B7548.len -= chunk;
        if (D_800B7548.len == 0)
            break;
        node++;
        D_800B7548.src += chunk;
        D_800B7548.dst += chunk;
    }
    while (!(node->flags & 0x8000))
        ;
}
