typedef struct Link { struct Link *prev, *next; } Link;
typedef struct { Link *first, *last; } Deque;
typedef struct Node { Link link; int pad[3]; volatile unsigned int flags; } Node;
typedef struct Queue Queue;
extern Queue field_802C1B68;
extern void *D_802909C4;
extern Node *D_8009A590;
extern Deque D_800B755C;
extern Deque D_800B7564;
extern int func_8008F1A0(Queue *, void *, int);
extern Link *func_800023D8(Deque *list);
extern void func_80001794(Node *);

void func_800016F0(void *unused)
{
    for (;;) {
        func_8008F1A0(&field_802C1B68, &D_802909C4, 1);
        D_8009A590->flags |= 0x8000;
        if (D_800B7564.first)
            func_80001794((Node *)func_800023D8(&D_800B7564));
        else if (D_800B755C.first)
            func_80001794((Node *)func_800023D8(&D_800B755C));
        else
            D_8009A590 = 0;
    }
}
