/* The animation command interpreter. Each call runs commands until one
 * binds a frame (0x4001), binds one without a wait (0x8001) or ends the
 * phase (0x4002). Command grammar, cursor ownership and consumers are in
 * docs/campaigns/omega/13/omega13-animation.md.
 *
 * Commands 11 and 16 allocate an actor without checking for exhaustion
 * and keep using a zero result. Those records are guest records. Their
 * failure paths are in docs/campaigns/omega/15/omega15.md. */
#include "stage_path.h"
#include "action_calls.h"
#include "animation_frames.h"
#include "matrix_ops.h"
#include "inventory.h"
#include "target_access.h"

extern Actor *actor_alloc(void);
extern void actor_flip_facing(byte *), actor_flip_vertical(byte *);
extern void actor_apply_local_displacement(byte *, int, int);
extern void actor_align_animation_helper(Actor *, Actor *);
extern int animation_token_spawn_actor(byte *);
extern int palette_acquire(byte *, short, short);
extern int front_layer;
extern Transform local_motion_transform;
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern int field_8009F744;
extern byte field_800B1A24[];
extern Process animation_callbacks[];

#define C g_current_controller
#define COMP TARGET_RECORD(Actor, C->companion)
#define PLAYER_COMP TARGET_RECORD(Actor, g_player_controller->companion)
#define HELPER TARGET_RECORD(Actor, helper)
#define OWN TARGET_RECORD(Actor, C->actor)
#define NEXT(type) (*(type *)((C->stream += sizeof(type)) - sizeof(type)))
#define COPY_COLOR(i) COMP->channels[i][0] = COMP->channels[i][1] = \
                      COMP->channels[i][2] = COMP->channels[i][3] = actor->channels[i][0]

int animation_advance(byte *record)
{
    Actor *actor = (Actor *)record;
    short local[4];
    int world[4], unused[2];
    Controller *start = C;
    Actor *helper;
    int vx, vy;
    int value, dx, dy_or_palette;
    int word;
    actor->relative_placement = 0;
    word = *(int *)((start->stream += 4) - 4);
    if ((C == g_player_controller) & (word != 16))
        if (COMP && !field_8009F744)
            COMP->flags |= 0x20;
    while (word) {
        switch (word) {
        case 1: /* base-relative jump */
            C->stream = actor->base + *(int *)C->stream;
            break;
        case 2:
            actor_flip_facing((byte *)actor);
            break;
        case 3:
            vx = (short)NEXT(int);
            vx = vx * 80 / 100;
            actor_apply_local_displacement((byte *)actor, (short)vx, 0);
            break;
        case 4: /* signed paired displacement */
            vx = NEXT(short);
            vx = vx * 80 / 100;
            vy = NEXT(short);
            vy = (short)(vy * 85 / 100);
            actor_apply_local_displacement((byte *)actor, vx, vy);
            break;
        case 5: /* frame without a normal phase wait */
            word = NEXT(int);
            actor_render_descriptor_bind(actor, (u32 *)(actor->base + word));
            return 0x8001;
        case 6: /* callbacks can also consume words */
            word = NEXT(int);
            if (word)
                animation_callbacks[word]();
            break;
        case 8:
            word = NEXT(int);
            if (word == actor->kind)
                C->stream = actor->base + *(int *)C->stream;
            else
                C->stream += 4;
            break;
        case 9:
            actor_flip_vertical((byte *)actor);
            break;
        case 10: /* partner-relative placement */ {
            Controller *position = C;
            actor->relative_placement = 1;
            dx = *(short *)((position->stream += 2) - 2);
            dx = dx * 80 / 100;
            if (actor->render & ACTOR_FLIP_X) dx = -dx;
            dy_or_palette = NEXT(short);
            dy_or_palette = dy_or_palette * 85 / 100;
            actor->heading_x = actor->heading_z = 0;
            actor->yaw = -actor->yaw;
            transform_rotation_yxz(&actor->heading_x, &local_motion_transform);
            actor->yaw = -actor->yaw;
            local_motion_transform.x = local_motion_transform.y = local_motion_transform.z = 0;
            transform_install_rotation(&local_motion_transform);
            transform_install_translation(&local_motion_transform);
            if (actor->path_id) {
                Path *table = stage_motion_path;
                u32 address = (u32)actor->path_id * sizeof(Path);
                address += (u32)table;
                address += PATH_SEGMENT(actor) * 4;
                actor->path_position = C->opponent_actor->path_position + (long long)(dx >> 4) * *(int *)(address - PATH_SCALE_BIAS);
                actor->y = C->opponent_actor->y + ((u32)dy_or_palette << 8);
            } else {
                local[0] = dx;
                local[1] = dy_or_palette;
                local[2] = 0;
                transform_current_point(local, world, unused);
                world[0] = (u32)world[0] << 8;
                world[1] = (u32)world[1] << 8;
                world[2] = (u32)world[2] << 8;
                if (!C->side_contact)
                    actor->x = (u32)world[0] + C->opponent_actor->x;
                else
                    actor->x += (u32)world[0] + C->opponent_actor->x;
                actor->y = (u32)world[1] + C->opponent_actor->y;
                actor->z = (u32)world[2] + C->opponent_actor->z;
            }
            break;
        }
        case 11: /* resource actor, unchecked even after allocation failure */ {
            int kind, plane;
            Controller *owner;
            value = animation_token_spawn_actor(C->actor->base);
            C->args[6] = (u32)(helper = C->actor);
            HELPER->texture_copy = 0x24;
            OWN->owner = (Controller *)value;
            C->actor = actor;
            C->stream += 4;
            dy_or_palette = palette_acquire(field_800B1A24, 256, 0);
            if (dy_or_palette < 0) controller_exit_current();
            HELPER->palette = dy_or_palette - 128;
            kind = actor->kind;
            owner = C;
            HELPER->bounds = &HELPER->local;
            HELPER->kind = kind;
            owner->attachment = (Actor *)owner->args[6];
            HELPER->x = actor->x;
            HELPER->y = actor->y;
            HELPER->z = actor->z;
            HELPER->layer = front_layer;
            HELPER->render = actor->render;
            HELPER->flags = actor->flags;
            HELPER->flags &= ~0x20;
            HELPER->flags &= ~0x10;
            HELPER->flags |= 0x2000;
            HELPER->render &= ~0x1800;
            HELPER->base = actor->base;
            HELPER->channels[2][0] = HELPER->channels[1][0] = HELPER->channels[0][0] = -128;
            HELPER->channels[2][1] = HELPER->channels[1][1] = HELPER->channels[0][1] = -128;
            HELPER->channels[2][2] = HELPER->channels[1][2] = HELPER->channels[0][2] = -128;
            HELPER->channels[2][3] = HELPER->channels[1][3] = HELPER->channels[0][3] = -128;
            plane = C->actor->body_height;
            HELPER->heading_x = HELPER->heading_z = 0;
            HELPER->body_height = plane;
            HELPER->yaw = C->actor->yaw;
            actor_list_insert(helper, &active_actors);
            break;
        }
        case 12: /* nested actor argument, shared controller cursor */
            C->args[6] = (u32)C->attachment;
            actor_align_animation_helper(actor, (Actor *)C->args[6]);
            animation_advance((byte *)C->args[6]);
            C->actor = actor;
            break;
        case 13:
            break;
        case 14: /* nested step counts as an ordinary frame */
            C->args[6] = (u32)C->attachment;
            actor_align_animation_helper(actor, (Actor *)C->args[6]);
            animation_advance((byte *)C->args[6]);
            C->actor = actor;
            return 0x4001;
        case 7:
        case 15:
            C->stream += 4;
            break;
        case 16: /* companion first, then owner */
            if (!COMP || field_8009F744) {
                field_8009F744 = 0;
                C->companion = actor_alloc();
                COPY_COLOR(0);
                COPY_COLOR(1);
                COPY_COLOR(2);
                COMP->bounds = &COMP->local;
                COMP->body_height = C->actor->body_height;
                COMP->layer = front_layer;
                actor_list_insert(COMP, &active_actors);
                COMP->render = actor->render;
                COMP->flags = actor->flags;
            }
            COPY_COLOR(0);
            COPY_COLOR(1);
            COPY_COLOR(2);
            COMP->palette = actor->palette;
            COMP->flags &= ~0x20;
            COMP->flags &= ~0x10;
            COMP->z = C->actor->z;
            COMP->draw_priority = C->actor->draw_priority + 1;
            COMP->texture_copy = C->companion_texture;
            COMP->base = actor->base;
            if (C->trait_flags & PLAYER_EYE) {
                PLAYER_COMP->render |= 0x4000;
                PLAYER_COMP->flags |= 0x2000;
                PLAYER_COMP->red_scale = 32;
                PLAYER_COMP->green_scale = 32;
                PLAYER_COMP->blue_scale = 32;
            } else {
                PLAYER_COMP->render &= ~0x4000;
                PLAYER_COMP->flags &= ~0x2000;
                PLAYER_COMP->red_scale = 128;
                PLAYER_COMP->green_scale = 128;
                PLAYER_COMP->blue_scale = 128;
            }
            actor_align_animation_helper(actor, COMP);
            word = NEXT(int);
            actor_render_descriptor_bind(COMP, (u32 *)(COMP->base + word));
            word = NEXT(int);
            /* fall through */
        default:
            actor_render_descriptor_bind(actor, (u32 *)(actor->base + word));
            return 0x4001;
        }
        word = NEXT(int);
    }
    return 0x4002;
}
