/* Isolated exact reconstruction. Not a safe production implementation.
 * Commands 11 and 16 can allocate a null actor and keep using it.
 * See docs/campaigns/omega/13/omega13-animation.md for the private checks and limits. */
#include "stage_path.h"
#include "action_calls.h"
#include "animation_frames.h"
#include "matrix_ops.h"
#include "inventory.h"

extern Actor *actor_alloc(void);
extern void actor_apply_local_displacement(byte *, int, int);
extern void actor_align_animation_helper(Actor *, Actor *);
extern int func_80034510(byte *);
extern int palette_acquire(byte *, short, short);
extern int field_802C0FF0;
extern Transform field_800B8CC0;
extern void transform_install_rotation(void *), transform_install_translation(void *);
extern int field_8009F744;
extern byte field_800B1A24[];
extern Process animation_callbacks[];

#define C g_current_controller
#define COMP (C->companion)
#define PLAYER_COMP (g_player_controller->companion)
#define NEXT(type) (*(type *)((C->stream += sizeof(type)) - sizeof(type)))
#define COPY_COLOR(i) COMP->channels[i][0] = COMP->channels[i][1] = \
                      COMP->channels[i][2] = COMP->channels[i][3] = actor->channels[i][0]

int func_800304C0(Actor *actor)
{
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
            if (word == actor->field78)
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
            actor->fieldAC = actor->fieldB0 = 0;
            actor->fieldAE = -actor->fieldAE;
            transform_rotation_yxz(&actor->fieldAC, &field_800B8CC0);
            actor->fieldAE = -actor->fieldAE;
            field_800B8CC0.x = field_800B8CC0.y = field_800B8CC0.z = 0;
            transform_install_rotation(&field_800B8CC0);
            transform_install_translation(&field_800B8CC0);
            if (actor->fieldDC) {
                Path *table = field_802C0FA8;
                u32 address = (u32)actor->fieldDC * sizeof(Path);
                address += (u32)table;
                address += PATH_SEGMENT(actor) * 4;
                actor->fieldE0 = C->field63C->fieldE0 + (long long)(dx >> 4) * *(int *)(address - PATH_SCALE_BIAS);
                actor->y = C->field63C->y + ((u32)dy_or_palette << 8);
            } else {
                local[0] = dx;
                local[1] = dy_or_palette;
                local[2] = 0;
                transform_current_point(local, world, unused);
                world[0] = (u32)world[0] << 8;
                world[1] = (u32)world[1] << 8;
                world[2] = (u32)world[2] << 8;
                if (!C->side_contact)
                    actor->x = (u32)world[0] + C->field63C->x;
                else
                    actor->x += (u32)world[0] + C->field63C->x;
                actor->y = (u32)world[1] + C->field63C->y;
                actor->z = (u32)world[2] + C->field63C->z;
            }
            break;
        }
        case 11: /* resource actor, unchecked even after allocation failure */ {
            int kind, plane;
            Controller *owner;
            value = func_80034510(C->actor->base);
            C->args[6] = (u32)(helper = C->actor);
            helper->texture_copy = 0x24;
            C->actor->field4 = (Controller *)value;
            C->actor = actor;
            C->stream += 4;
            dy_or_palette = palette_acquire(field_800B1A24, 256, 0);
            if (dy_or_palette < 0) controller_exit_current();
            helper->palette = dy_or_palette - 128;
            kind = actor->field78;
            owner = C;
            helper->bounds = &helper->local;
            helper->field78 = kind;
            owner->field648 = (Actor *)owner->args[6];
            helper->x = actor->x;
            helper->y = actor->y;
            helper->z = actor->z;
            helper->layer = field_802C0FF0;
            helper->render = actor->render;
            helper->flags = actor->flags;
            helper->flags &= ~0x20;
            helper->flags &= ~0x10;
            helper->flags |= 0x2000;
            helper->render &= ~0x1800;
            helper->base = actor->base;
            helper->channels[2][0] = helper->channels[1][0] = helper->channels[0][0] = -128;
            helper->channels[2][1] = helper->channels[1][1] = helper->channels[0][1] = -128;
            helper->channels[2][2] = helper->channels[1][2] = helper->channels[0][2] = -128;
            helper->channels[2][3] = helper->channels[1][3] = helper->channels[0][3] = -128;
            plane = C->actor->fieldD8;
            helper->fieldAC = helper->fieldB0 = 0;
            helper->fieldD8 = plane;
            helper->fieldAE = C->actor->fieldAE;
            actor_list_insert(helper, &active_actors);
            break;
        }
        case 12: /* nested actor argument, shared controller cursor */
            C->args[6] = (u32)C->field648;
            actor_align_animation_helper(actor, (Actor *)C->args[6]);
            func_800304C0((Actor *)C->args[6]);
            C->actor = actor;
            break;
        case 13:
            break;
        case 14: /* nested step counts as an ordinary frame */
            C->args[6] = (u32)C->field648;
            actor_align_animation_helper(actor, (Actor *)C->args[6]);
            func_800304C0((Actor *)C->args[6]);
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
                COMP->fieldD8 = C->actor->fieldD8;
                COMP->layer = field_802C0FF0;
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
            COMP->fieldEC = C->actor->fieldEC + 1;
            COMP->texture_copy = C->companion_texture;
            COMP->base = actor->base;
            if (C->field6BC & PLAYER_EYE) {
                PLAYER_COMP->render |= 0x4000;
                PLAYER_COMP->flags |= 0x2000;
                PLAYER_COMP->fieldFC = 32;
                PLAYER_COMP->fieldFE = 32;
                PLAYER_COMP->field100 = 32;
            } else {
                PLAYER_COMP->render &= ~0x4000;
                PLAYER_COMP->flags &= ~0x2000;
                PLAYER_COMP->fieldFC = 128;
                PLAYER_COMP->fieldFE = 128;
                PLAYER_COMP->field100 = 128;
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
