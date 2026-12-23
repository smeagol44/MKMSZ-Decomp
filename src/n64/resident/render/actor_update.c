#include "floor_search.h"
#include "action_calls.h"
#include "matrix_ops.h"
#include "draw_queue.h"
#include "sprite.h"
#include "upload_queue.h"

#include "stage_path.h"

typedef struct { short index, active, size, field6; } PaletteView;
extern PaletteView actor_palette_table[];
extern int field_8009A918, backdrop_hidden, view_position_y, draw_node_count, draw_node_peak;
extern int view_relative_position[3], field_802C191C[3];
extern short field_800B75C8[3];
extern FloorSearchRow *scene_floors;
extern short field_802909C8, scheduler_mode, g_stage_selector;
extern int view_translation_x, view_translation_y, view_translation_z;
extern int stage_id;
extern Transform field_802C0C88, field_802C0F58, field_802C17C8, draw_transform, view_matrix;
extern int blend_modes[];
extern byte blend_alphas[];
extern int embedded_image_decode_dispatch(byte *p);
extern void scene_draw_model_in_range(Actor *);
extern void queue_image_upload(int kind, byte *source, int slot, int count, int arg);
extern void draw_emit_buckets(void);
extern void transform_rotate_words(byte *, int *, int *);
extern void transform_install_translation(void *), transform_install_rotation(void *), transform_copy_current(Transform *);
extern void actor_draw_vertical_strip(Actor *), scene_draw_camera_leaf(Actor *), scene_draw_layer_sprites(Actor *);
extern void actor_draw_flat_black_quad(Actor *, int), actor_draw_inverted_quad(Actor *, int), actor_apply_stage_lighting(Actor *);

#define WORD(off) (*(u32 *)((byte *)a + (off)))
#define HALF(off) (*(short *)((byte *)a + (off)))
#define SET_FLOOR() do { \
    for (i = 0; i < 4; i++) { \
        controller = controller_find_masked(i + 2, 0xFFFF); \
        if (controller) { \
            if (controller->actor == a) controller->floor_y = floor; \
            break; \
        } \
    } \
} while (0)

#define TEXTURE textures[(short)a->texture_copy]
#define LEFT (((a->flags & 0x40) && !(a->render & 0x10)) ? (a->width - (u16)a->crop_width) - (u32)dx : -(u32)dx)
#define RIGHT (((a->flags & 0x40) && (a->render & 0x10)) ? w - ((u32)dx + (a->width - (u16)a->crop_width)) : w - (u32)dx)
#define POS(i, x, y) do { \
    *(volatile short *)sprite.pos[i] = (x) * 2; \
    sprite.pos[i][1] = (y) * 2; \
    sprite.pos[i][2] = 0; \
} while (0)

void actor_update_and_draw_list(void *unused, Actor **link)
{
    Sprite sprite;
    short local_vector[4];
    int world_vector[4];
    struct { volatile u16 offset; int clipped; } work;
    int floor;
    u32 projected_yx;
    int scratch;
    int i, j, path_result, mode, angle;
    register int scaled __asm__("$2");
    register int shift __asm__("$5");
    int dx;
    register int dy __asm__("$19");
    short index;
    int w, h;
    u16 flags;
    u32 screen;
    Actor *a = (Actor *)link;
    Controller *controller;
    Bounds *bounds;
    Gfx *cmd;
    int *transform_words;

    /* The path helper can leave sp+0x98 unchanged. Preserve this word
     * across the loop, including its original bits on first entry. */
    __asm__("" : "=m"(floor));
    transform_copy_current(&field_802C0F58);
    /* The cursor initially points at the list head. Thereafter the
     * same word is the next field of the current actor. */
    if (*(Actor **)a) {
        /* Use the translation of 802C1908 as temporary angle storage. */
        transform_words = field_802C191C;
        do {
            a = *(Actor **)a;
            flags = a->flags;
            local_vector[0] = a->x >> 8;
            local_vector[1] = a->y >> 8;
            local_vector[2] = a->z >> 8;
            screen = (u32)local_vector[0] << 16;
            screen |= (u16)local_vector[1];

            transform_words[0] = a->heading_x;
            transform_words[1] = (short)a->yaw;
            transform_words[2] = a->heading_z;
            a->heading_x = a->heading_z = 0;
            a->yaw = -a->yaw;
            transform_rotation_yxz(&a->heading_x, &draw_transform);
            a->yaw = -a->yaw;
            a->heading_x = transform_words[0];
            a->yaw = transform_words[1];
            a->heading_z = transform_words[2];
            transform_words[0] = transform_words[1] = transform_words[2] = 0;
            transform_install_rotation(&draw_transform);
            transform_install_translation(&draw_transform);

            /* Integrate from the current position, but use the saved
             * position for the following view transform. */
            if (!field_802909C8 && (((scheduler_mode < 3) | (scheduler_mode == 5)) || scheduler_mode == 6)) {
                if (!a->path_id) {
                    a->previous_x = a->x;
                    a->previous_y = a->y;
                    a->previous_z = a->z;
                    local_vector[0] = (int)a->velocity_x >> 8;
                    local_vector[1] = (int)a->velocity_y >> 8;
                    local_vector[2] = 0;
                    if (a->render & 0x800) {
                        local_vector[0] >>= 1;
                        local_vector[1] >>= 1;
                        local_vector[2] >>= 1;
                    }
                    transform_current_point(local_vector, world_vector, &work.clipped);
                    world_vector[0] = (u32)world_vector[0] << 8;
                    world_vector[1] = (u32)world_vector[1] << 8;
                    world_vector[2] = (u32)world_vector[2] << 8;
                    a->x += (u32)((world_vector[0] >> 7) + (world_vector[0] >> 8));
                    a->y += (u32)((world_vector[1] >> 7) + (world_vector[1] >> 8));
                    a->z += (u32)((world_vector[2] >> 7) + (world_vector[2] >> 8));
                    WORD(0x44) += WORD(0x20);
                    WORD(0x48) += WORD(0x24);
                    WORD(0x4C) += WORD(0x28);
                } else {
                    a->previous_x = a->x;
                    a->previous_y = a->y;
                    a->previous_z = a->z;
                    a->y += (u32)(((int)a->velocity_y >> 8) + ((int)a->velocity_y >> 7));
                    path_result = path_evaluate_motion((u32)a->path_id - 1, a->path_position, a->velocity_x,
                        &a->path_position, &a->x, &floor, &a->z, a, 0);
                    if (path_result > 0) {
                        a->previous_path_position = a->path_position;
                        if (a->y > floor || (((a->acceleration_y == 0) & (path_result == 1)) && !a->relative_placement)) {
                            a->y = floor;
                            if (a == player_actor) g_player_controller->airborne_ticks = 0;
                        }
                        if ((a == player_actor) & (path_result == 1)) {
                            g_player_controller->floor_y = floor;
                        } else if (path_result == 1) {
                            SET_FLOOR();
                        }
                    } else if (a == player_actor) {
                        g_player_controller->floor_y = 0x1000000;
                    } else {
                        SET_FLOOR();
                    }
                }
            }

            view_relative_position[0] = (a->previous_x >> 8) + (u32)view_translation_x;
            view_relative_position[1] = (a->previous_y >> 8) + (u32)view_translation_y;
            view_relative_position[2] = (a->previous_z >> 8) + (u32)view_translation_z;
            transform_rotate_words((byte *)&view_matrix, view_relative_position, transform_words);
            /* Keep the initial packed coordinates live across the calls
             * even though projection later overwrites them. */
            __asm__("" : : "r"(screen));
            if (a == player_actor) field_8009A918 = g_player_controller->actor->previous_x;
            transform_install_rotation(&view_matrix);
            field_800B75C8[0] = field_800B75C8[2] = 0;
            field_800B75C8[1] = -a->yaw;
            transform_rotation_xyz(field_800B75C8, &field_802C17C8);
            transform_multiply_rotation(view_matrix.m, field_802C17C8.m, &draw_transform);
            transform_install_rotation(&draw_transform);
            transform_install_translation(&draw_transform);
            local_vector[0] = local_vector[1] = local_vector[2] = 0;
            view_project_packed_point(local_vector, &projected_yx, &scratch, &work.clipped);
            screen = (projected_yx << 16) | (projected_yx >> 16);

            if (a->draw_kind == 2) {
                actor_draw_vertical_strip(a);
            } else if (a->render & 0x80) {
                if (a->leaf_model) {
                    if (!(flags & 0x20)) scene_draw_camera_leaf(a);
                } else {
                    scene_draw_model_in_range(a);
                }
            } else if (a->render & 0x200) {
                if (!backdrop_hidden) scene_draw_layer_sprites(a);
            } else if (((u16)(screen + 0xF9) < 0x2F9U || (a->flags & 0x1000)) &&
                    (flags & 2) && !work.clipped && a->width && a->height) {
                /* Retain this pointer and the original low flags across
                 * the optional player copy below. */
                bounds = a->bounds;
                if (HALF(0xFA) && !(a->render & 0x2000)) {
                    a->frame_pending = 0;
                    bounds->pixels = (byte *)embedded_image_decode_dispatch(bounds->pixels);
                    TEXTURE.draw_w = ((u16)bounds->size.pair.width + 3) & 0xFFFC;
                    TEXTURE.draw_h = bounds->size.pair.height;
                    queue_image_upload(1, bounds->pixels, (short)a->texture_copy, TEXTURE.draw_w, TEXTURE.draw_h);
                    a->texture = a->texture_copy;
                    a->palette_active = actor_palette_table[(short)a->palette].active;
                    a->field6A = TEXTURE.field2 & 255;
                    a->field6C = (u16)TEXTURE.field2 >> 8;
                    a->width = bounds->size.pair.width;
                    a->height = bounds->size.pair.height;
                }
                /* A player copy retains the receiving list link, X and Y,
                 * and color factors. The render tests still use cached flags. */
                if (a->render & 0x2000) {
                    if (!player_actor) continue;
                    if (!(player_actor->flags & 0x20)) {
                        Actor *next = a->next;
                        int x = a->x, y = a->y;
                        u16 red_factor = a->red_scale, green_factor = a->green_scale, blue_factor = a->blue_scale;
                        *a = *player_actor;
                        a->next = next;
                        a->velocity_x = 0;
                        a->velocity_y = 0;
                        a->layer = 0;
                        a->x = x;
                        a->y = y;
                        a->red_scale = red_factor;
                        a->green_scale = green_factor;
                        a->blue_scale = blue_factor;
                        a->render |= 0x2000;
                        a->flags = (a->flags | 0x2000) & ~0x10;
                    }
                }
                if (flags & 0x20) continue;
                dx = bounds->dx;
                dx += (u32)a->draw_offset_x;
                if (HALF(0x88) != 0x100)
                    dx = (int)((u32)dx * HALF(0x88)) >> 8;
                dy = bounds->dy;
                dy += (u32)a->draw_offset_y;
                if (HALF(0x8A) != 0x100) {
                    scaled = (int)((u32)dy * HALF(0x8A));
                    dy = scaled >> 8;
                }
                shift = a->body_height;
                if (HALF(0x8A) != 0x100) {
                    scaled = (int)((u32)shift * HALF(0x8A));
                    shift = scaled >> 8;
                }
                h = a->height;
                if (HALF(0x8A) != 0x100)
                    h = (int)((u32)h * HALF(0x8A)) >> 8;
                w = a->width;
                if (HALF(0x88) != 0x100)
                    w = (int)((u32)w * HALF(0x88)) >> 8;
                angle = WORD(0x4C);
                scaled = -(u32)shift;
                work.offset = scaled;

                if (angle) {
                    transform_premultiply_z(angle >> 16, &field_802C17C8);
                    transform_multiply_rotation(draw_transform.m, field_802C17C8.m, &field_802C0C88);
                    transform_install_rotation(&field_802C0C88);
                }
                if (a->render & 0x1000) actor_apply_stage_lighting(a);
                POS(0, LEFT, work.offset - (u32)dy);
                POS(1, RIGHT, work.offset - (u32)dy);
                POS(2, RIGHT, work.offset + h - (u32)dy);
                POS(3, LEFT, work.offset + h - (u32)dy);

                sprite.texture = a->texture;
                if (!sprite.texture) sprite.texture = (short)a->texture_copy;
                sprite.palette = (short)a->palette;
                sprite.flags = a->render;
                sprite.actor_flags = a->flags;
                sprite.crop_width = a->crop_width;
                sprite.combine = 0;
                if (flags & 0x2000) {
                    mode = (TEXTURE.flags & 0x60) >> 5;
                    sprite.mode = blend_modes[mode];
                    sprite.alpha = blend_alphas[mode];
                    if (WORD(0x8C) & 0x60000000) sprite.alpha = a->red_scale;
                } else {
                    sprite.alpha = 255;
                    sprite.mode = 0xC087008;
                }
                for (j = 0; j < 4; j++) {
                    sprite.color[j][0] = a->channels[0][j];
                    sprite.color[j][1] = a->channels[1][j];
                    sprite.color[j][2] = a->channels[2][j];
                }
                sprite.key = a->draw_priority + (u16)a->layer * 32;
                draw_project_sprite_bands(&sprite);
                if (a == player_actor) {
                    if (!g_player_controller->rope_attached) {
                        if (stage_id == 9 && g_stage_selector < 8) {
                            index = find_floor_by_span(2, a->x >> 8, a->y >> 8);
                            if (index != -1 && (int)(view_position_y + 0x7148U)
                                    <= (int)((u32)scene_floors[index].y << 8))
                                actor_draw_inverted_quad(a, 3);
                        } else actor_draw_flat_black_quad(a, 6);
                    }
                } else if (stage_id == 9 && g_stage_selector < 8) {
                    if (a->y >= (int)(view_position_y + 0x9200U)) actor_draw_inverted_quad(a, 3);
                } else actor_draw_flat_black_quad(a, 6);
            }
            /* Retain the projected pair through rendering. */
            __asm__("" : : "r"(screen));
        } while (*(Actor **)a);
    }

    draw_emit_buckets();
    cmd = D_802C18F0++;
    cmd->w0 = 0xE9000000;
    cmd->w1 = 0;
    cmd = D_802C18F0++;
    cmd->w0 = 0xB8000000;
    cmd->w1 = 0;
    if (draw_node_count > draw_node_peak) draw_node_peak = draw_node_count;
}
