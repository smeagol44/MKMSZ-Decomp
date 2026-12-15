typedef struct Link { struct Link *prev, *next; } Link;
typedef struct { Link *first, *last; } Deque;
typedef struct Node { Link link; int pad[3]; volatile unsigned int flags; } Node;
extern int func_8008E920(void);
extern void func_8008EB50(int);
extern Link *deque_push_front(Deque *list, Link *node);
extern Link *deque_push_back(Deque *list, Link *node);
extern void func_80001794(Node *);
extern int D_8009A590;
extern Deque D_800B755C;
extern Deque D_800B7564;
Node *func_80001618(Node *node)
{
    Deque *list;
    int mask;

    list = &D_800B755C;
    if (node->flags & 8) {
        list = &D_800B7564;
    }
    node->flags &= ~0x8000;
    mask = func_8008E920();
    func_8008EB50(1);
    if (D_8009A590) {
        if (node->flags & 0x10) {
            deque_push_front(list, (Link *)node);
        } else {
            deque_push_back(list, (Link *)node);
        }
        func_8008EB50(mask);
        return node;
    }
    func_8008EB50(mask);
    func_80001794(node);
    return node;
}
