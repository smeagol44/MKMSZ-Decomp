#include "actors.h"
#include "matrix_ops.h"
#include "view_vector.h"

typedef struct {
    int depth, field4, left, bottom, right, top;
} Tree;

/* Partial view of the 0x48-byte records installed by 80002588. */
typedef struct {
    int count;
    void *faces;
    byte pad8[0x10];
    Transform t;
    u16 flags;
    byte pad3A[0xE];
} SceneObject;

typedef struct { short m[3][3]; } Matrix;
typedef struct { short x, y, z; } SceneVertex;
extern Matrix *func_80071264(Matrix *, int *);
extern void func_800710F0(void *), func_80071088(void *);
extern u32 func_8001A3B0(SceneVertex *, int);
extern void func_8001ACF4(SceneObject *, int, byte *, u32);
extern void func_8001B1CC(SceneObject *, int, byte *, u32);
extern void arena_rewind(u32);
extern int field_8009A90C, field_8009A924, field_8009F718, field_8009F720, stage_id;
extern u16 field_8009F71C;
extern short g_stage_selector, field_8009A8D0, field_8009A8D4;
extern int field_800B7598[3], field_800B75A8[3], field_800B75B8[3];
extern short field_800B75C8[3];
extern byte *field_800C25C4, *field_800C271C, *field_802E82B4;
extern byte field_800BF28C[], field_802C1B60[], field_802C1A00[], field_802E82A0[], field_801AE680[], field_802C1144[];
extern Actor *field_802C1900, *field_802C19C8;
extern Transform field_802C0F58;
extern int field_802C0F6C, field_802C0F70;
extern Transform field_802C17C8, field_802C1908, view_matrix;
/* Access window for a byte count rounded up to a whole word. */
extern union { signed char mark[256]; u32 word[64]; } field_800C2618;

#define PROJECT(v, c) func_8001A3B0((*(SceneVertex ***)(v))[ids[j]], (*(int **)(c))[ids[j]])
#define ACTIVE field_802C17C8
#define TEMP field_802C1908
#define POS field_800B7598
#define ROT field_800B75A8
#define SCALE field_800B75B8
#define TRANSLATE(t) func_80024754((byte *)&view_matrix, POS, &(t).x)
#define INSTALL(t) do { func_800710F0(&(t)); func_80071088(&(t)); } while (0)

void func_80019C24(Actor *a)
{
    u32 j;
    SceneObject *objects = (SceneObject *)a->bounds;
    SceneObject *o;
    Tree *tree = (Tree *)a->base;
    int left = tree->left, bottom = tree->bottom;
    int right = tree->right, top = tree->top;
    int depth = tree->depth, bit, midx, midy;
    u32 leaf, count, i, packed;
    u32 *table = (u32 *)(tree + 1);
    int x, y;
    /* Both shifts use the unmodified file depth. See tools/scene_leaves.py. */
    short *ids = (short *)((byte *)table + (4u << depth));
    void *faces;
    register u32 payload __asm__("$18");

    leaf = 0;
    bit = 1u << (depth - 1u);
    x = -(u32)field_802C0F6C;
    y = -(u32)field_802C0F70;
    for (i = 0; (int)i < ((Tree *)a->base)->depth; ++i) {
        midx = left + ((right - left) >> 1);
        midy = bottom + ((top - bottom) >> 1);
        if (i & 1) {
            if (midy < y) {
                leaf += bit;
                bottom = midy;
            } else top = midy;
        } else {
            if (midx < x) {
                leaf += bit;
                left = midx;
            } else right = midx;
        }
        bit >>= 1;
    }
    /* At the first leaf s2 still holds its incoming bits. Projecting a
     * mesh replaces them. The skip at 8001A28C leaves them in place. */
    __asm__("" : "=r"(payload));
    packed = table[leaf];
    /* Empty leaves may encode offsets outside the index list. Keep
     * target address arithmetic in 32 bits even when no ID is read. */
    ids = (short *)((u32)ids + 2u * (packed & 0xFFFFFF));
    count = packed >> 24;
    for (i = 0; i < (count + 3) >> 2; i++) field_800C2618.word[i] = 0;
    for (i = 0; i < count; i++) {
        if (field_800C2618.mark[i]) continue;
        o = &objects[ids[i]];
        if (!o->count) continue;
        /* Emit objects sharing this face table together. */
        faces = o->faces;
        for (j = i; j < count; j++) {
            o = &objects[ids[j]];
            if (o->faces != faces) continue;
            field_800C2618.mark[j] = -1;
            if (field_8009F720 || field_8009A90C) {
                field_8009A8D0 = 0;
                field_8009A8D4 = 0;
                /* Keep both halfword stores ahead of the flag reload. */
                __asm__("" : : : "memory");
                if (a->flags & 0x40) {
                    field_800B75C8[0] = field_800B75C8[2] = 0;
                    field_800B75C8[1] = -a->fieldAE;
                    func_80070C44(field_800B75C8, &ACTIVE);
                    func_80070A28(ACTIVE.m, o->t.m, &TEMP);
                    SCALE[0] = *(short *)((byte *)a + 0x88);
                    SCALE[1] = *(short *)((byte *)a + 0x8A);
                    SCALE[2] = *(short *)((byte *)a + 0x8A);
                    POS[0] = (int)((u32)o->t.x * SCALE[0]) >> 8;
                    POS[1] = (int)((u32)o->t.y * SCALE[1]) >> 8;
                    POS[2] = (int)((u32)o->t.z * SCALE[2]) >> 8;
                    func_80024754((byte *)&ACTIVE, POS, ROT);
                    SCALE[0] *= 16;
                    SCALE[1] *= 16;
                    SCALE[2] *= 16;
                    POS[0] = ROT[0] + (u32)field_802C0F58.x + (a->x >> 8);
                    POS[1] = ROT[1] + (u32)field_802C0F58.y + (a->y >> 8);
                    POS[2] = ROT[2] + (u32)field_802C0F58.z + (a->z >> 8);
                    func_80070A28(view_matrix.m, TEMP.m, &ACTIVE);
                    func_80071264((Matrix *)&ACTIVE, SCALE);
                    TRANSLATE(ACTIVE);
                    INSTALL(ACTIVE);
                } else {
                    POS[0] = o->t.x + (u32)field_802C0F58.x;
                    POS[1] = o->t.y + (u32)field_802C0F58.y;
                    POS[2] = o->t.z + (u32)field_802C0F58.z;
                    func_80070A28(view_matrix.m, o->t.m, &TEMP);
                    TRANSLATE(TEMP);
                    INSTALL(TEMP);
                }
            } else {
                func_800710F0(&o->t);
                o->t.x += (u32)field_802C0F58.x;
                o->t.y += (u32)field_802C0F58.y;
                o->t.z += (u32)field_802C0F58.z;
                func_80071088(&o->t);
                o->t.x -= (u32)field_802C0F58.x;
                o->t.y -= (u32)field_802C0F58.y;
                o->t.z -= (u32)field_802C0F58.z;
            }
            if (!field_8009A924) {
                if (a == field_802C1900) {
                    payload = PROJECT(field_802C1A00, field_802E82A0);
                    func_8001ACF4(o, 1, field_800C271C, payload);
                } else if (a == field_802C19C8) {
                    payload = PROJECT(field_801AE680, field_802C1144);
                    func_8001ACF4(o, 1, field_800C25C4, payload);
                } else if (stage_id == 2 || (stage_id == 5 && g_stage_selector != stage_id)) {
                    payload = PROJECT(field_800BF28C, field_802C1B60);
                    func_8001ACF4(o, 1, field_802E82B4, payload);
                } else if (o->flags & 0x100) {
                    if (*(short *)&field_8009F71C) {
                        payload = PROJECT(field_800BF28C, field_802C1B60);
                        func_8001B1CC(o, field_8009F718, field_802E82B4, payload);
                    }
                } else {
                    payload = PROJECT(field_800BF28C, field_802C1B60);
                    func_8001ACF4(o, field_8009F718, field_802E82B4, payload);
                }
                /* Even a skipped alternate emission rewinds the arena. */
                arena_rewind(payload);
            }
        }
    }
}
