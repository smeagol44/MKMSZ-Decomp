#include "view_vector.h"
#include "matrix_ops.h"

typedef struct {
    int count;
    byte pad4[0x14];
    Transform transform;
} SceneModel;

extern void transform_install_translation(void *);
extern void transform_install_rotation(void *);
extern Transform view_matrix;
extern void func_80019228(SceneModel *, int, void *);
extern int field_8009A924;
extern int field_800B7598[3];
extern int field_802C0F6C, field_802C0F70, field_802C0F74;
extern Transform field_802C1908;

void scene_draw_model_in_range(Actor *actor)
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
            transform_multiply_rotation(view_matrix.m, model->transform.m, &field_802C1908);
            transform_rotate_words((byte *)&view_matrix, field_800B7598, &field_802C1908.x);
            transform_install_rotation(&field_802C1908);
            transform_install_translation(&field_802C1908);
            func_80019228(model, 6, 0);
        }
    }
}
