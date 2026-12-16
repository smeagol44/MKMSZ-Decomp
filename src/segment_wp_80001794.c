typedef struct Link { struct Link *prev, *next; } Link;
typedef struct Node {
    Link link;
    unsigned int dev;
    void *addr;
    unsigned int size;
    volatile unsigned int flags;
} Node;
typedef struct Queue Queue;
typedef struct IoMesg IoMesg;
extern Queue field_802C1B68;
extern IoMesg D_802C1930;
extern Node *D_8009A590;
extern int D_802E7D98;
extern void func_8008EBF0(void *, unsigned int);
extern void func_8008EC70(void);
extern void func_8008E980(void *, unsigned int);
extern void func_8008EA30(void *, unsigned int);
extern int func_8008E0E0(IoMesg *, int, int, unsigned int, void *, unsigned int, Queue *);

void func_80001794(Node *node)
{
    D_8009A590 = node;
    if (node) {
        if (node->flags & 1) {
            if (node->flags & 2) func_8008EBF0(node->addr, node->size);
        } else {
            if (node->flags & 2) {
                func_8008EC70();
                func_8008E980(node->addr, node->size);
            }
            if (node->flags & 4) func_8008EA30(node->addr, node->size);
        }
        if (!D_802E7D98)
            func_8008E0E0(&D_802C1930, 0, node->flags & 1, node->dev, node->addr, node->size,
                          &field_802C1B68);
    }
}
