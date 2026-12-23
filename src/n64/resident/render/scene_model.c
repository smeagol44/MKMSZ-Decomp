#include "view_vector.h"
#include "scene_model.h"

extern void transform_install_translation(void *);
extern void transform_install_rotation(void *);
extern Transform view_matrix;
extern int field_8009A924;
extern int view_relative_position[3];
extern int view_translation_x, view_translation_y, view_translation_z;
extern Transform draw_transform;

void scene_draw_model_in_range(Actor *actor)
{
    SceneModel *model = (SceneModel *)actor->base;
    int x, y;
    if (model->count) {
        x = (u32)view_translation_x + model->transform.x;
        y = (u32)view_translation_y + model->transform.y;
        if ((u32)x + 8500 < 17001 && (u32)y + 8500 < 17001 && !field_8009A924) {
            view_relative_position[0] = x;
            view_relative_position[1] = (u32)model->transform.y + view_translation_y;
            view_relative_position[2] = (u32)model->transform.z + view_translation_z;
            transform_multiply_rotation(view_matrix.m, model->transform.m, &draw_transform);
            transform_rotate_words((byte *)&view_matrix, view_relative_position, &draw_transform.x);
            transform_install_rotation(&draw_transform);
            transform_install_translation(&draw_transform);
            scene_emit_model_quads(model, 6, 0);
        }
    }
}
