#include "action_calls.h"
#include "target_access.h"

extern byte *pickup_resources;
extern u32 texture_mode;
extern short g_stage_selector;
extern int stage_id;
extern Controller *effect_owner_controller;
extern Actor *actor_alloc(void);
extern int texture_acquire(short, short);
extern void texture_release(int);
extern int palette_acquire(byte *, short, short);
extern void palette_release(short);
extern void effect_run_owner(void), effect_follow_owner(void);

/* The clone copy starts after the link and includes the back-pointer
 * and bounds pointer. It does not rebase an inline bounds address. */
typedef struct {
    u32 words[(sizeof(Actor) - 4) / 4];
} ActorPayload;

#define CURRENT g_current_controller
#define ACTOR CURRENT->actor

/* Current +6E0 selects a new group (null) or a live template from
 * the last group. The actor result is published through that same slot. */
void effect_create_actor(int index, byte *palette, int x, int y, int layer, int flips)
{
    int handle, texture;
    u32 saved = texture_mode;
    Actor *source = 0;
    u32 *entry;
    int width, height;

    if (!ACTOR) {
        handle = palette_acquire(palette + 4, 256, 0);
        if (handle < 0) return;
        /* Cases 0 and 14 preserve the incoming texture mode. */
        switch (index) {
        case 3:
            texture_mode = 0;
            width = 58;
            height = 58;
            break;
        case 4:
            texture_mode = 0;
            width = 50;
            height = 63;
            break;
        case 5:
            texture_mode = 0;
            width = 48;
            height = 40;
            break;
        case 14:
            width = 90;
            height = 84;
            break;
        case 1:
            texture_mode = 0;
            width = 63;
            height = 119;
            break;
        case 0:
            width = 170;
            height = 197;
            break;
        case 2:
            texture_mode = 2;
            width = 72;
            height = 120;
            break;
        default:
            texture_mode = 0;
            width = 64;
            height = 64;
        }
        texture = texture_acquire(width, height);
        texture_mode = saved;
        if (texture < 0) {
            palette_release(handle);
            return;
        }
        /* File 93 supplies entry 79 instead of entry two. */
        if (stage_id == 9 && ((g_stage_selector == 8) & (index == 2)))
            entry = (u32 *)pickup_resources + 79;
        else
            entry = (u32 *)pickup_resources + index;
        if (!actor_from_selector(entry, 0, pickup_resources, 1)) {
            palette_release(handle);
            texture_release(texture);
            return;
        }
        /* Reuse the selector register for the stream offset. */
        index = *entry;
        CURRENT->stream = pickup_resources + index;
        ACTOR->texture_copy = texture;
        ACTOR->palette = handle - 128;
        ACTOR->render = 0x1040;
        if ((flips & 0x10) && func_80016008(500) == 0x8000)
            ACTOR->render |= 0x10;
        if ((flips & 0x20) && func_80016008(500) == 0x8000)
            ACTOR->render |= 0x20;
    } else {
        source = ACTOR;
        ACTOR = actor_alloc();
        if (!ACTOR) return;
        *(ActorPayload *)&ACTOR->field4 = *(ActorPayload *)&source->field4;
    }

    ACTOR->x = x;
    ACTOR->y = (u32)y + 0xD800;
    ACTOR->layer = layer;
    ACTOR->fieldD8 = 108;
    ACTOR->flags = 0x2002;
    actor_list_insert(ACTOR, &active_actors);
    if (!source) {
        effect_owner_controller = controller_clone_alloc(0x100, effect_run_owner);
        ACTOR->field4 = effect_owner_controller;
        if (!effect_owner_controller) {
            actor_list_remove(ACTOR, &active_actors);
            ACTOR = 0;
        }
        /* The final jump stores even after clone failure and removal.
         * Its delay slot targets address 0x708 if the owner is zero. */
        TARGET_DELAY_SLOT_AT(u32, effect_owner_controller, 0x708) = 1;
    } else {
        CURRENT->args[6] = (u32)effect_owner_controller;
        if (!controller_clone_alloc(0x100, effect_follow_owner)) {
            actor_list_remove(ACTOR, &active_actors);
            ACTOR = 0;
        }
    }
}
