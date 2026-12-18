#include "actors.h"
#include "matrix_ops.h"

typedef struct {
    int count;
    byte pad4[0x14];
    Transform transform;
} SceneModel;

extern void func_80071088(void *);
extern void func_800710F0(void *);
extern Transform view_matrix;
extern void func_80019228(SceneModel *, int, void *);
extern void func_80024754(byte *, int *, int *);
extern int field_8009A924;
extern int field_800B7598[3];
extern int field_802C0F6C, field_802C0F70, field_802C0F74;
extern Transform field_802C1908;

void func_80019114(Actor *actor)
{
    SceneModel *model = (SceneModel *)actor->base;
    int x, y;
    if (model->count) {
        x = (u32)field_802C0F6C + model->transform.x;
        y = (u32)field_802C0F70 + model->transform.y;
        if ((u32)x + 8500 < 17001 && (u32)y + 8500 < 17001 && !field_8009A924) {
            field_800B7598[0] = x;
            field_800B7598[1] = (u32)model->transform.y + field_802C0F70;
            field_800B7598[2] = (u32)model->transform.z + field_802C0F74;
            func_80070A28(view_matrix.m, model->transform.m, &field_802C1908);
            func_80024754((byte *)&view_matrix, field_800B7598, &field_802C1908.x);
            func_800710F0(&field_802C1908);
            func_80071088(&field_802C1908);
            func_80019228(model, 6, 0);
        }
    }
}
