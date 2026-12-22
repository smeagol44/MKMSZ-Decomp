#include "action_calls.h"
#include "target_access.h"
extern byte *field_801AE46C, *field_802E7268, *field_802E83E4;
extern void func_8005DEF4(void);
extern int palette_acquire(byte *source, short count, short mode);
extern void palette_release(short id);
extern int random_spread(int limit);
extern int random_uniform(unsigned int n);
extern signed char sfx_pan_at_fixed_x(int x);
extern void sfx_play_panned(int slot, int tag, int pan);
extern int texture_acquire(short width, short height);
extern void texture_release(int id);

#define C g_current_controller
#define OWN TARGET_RECORD(Actor, C->actor)

void func_8005E1FC(void)
{
    int rise;
    register int incoming __asm__("$22");
    byte *base = (byte *)C->field684;
    int floor = C->field680;
    int slot = (int)C->field68C;
    int mode = *(int *)C->pad690;
    int palette, texture;
    int selector, index;

    palette = palette_acquire(base + C->field688 + 4, 0x100, 0);
    texture = texture_acquire(0x28, 0x80);
    __asm__("" : "=r"(incoming));
    rise = incoming;
    index = slot * 4;
    if (texture < 0)
        controller_exit_current();
    selector = (int)(base + (index + 0x104));
    actor_from_selector((u32 *)selector, 0, base, 1);
    OWN->texture_copy = texture;
    OWN->x = C->args[6];
    OWN->y = C->args[7];
    C->floor_y = floor;
    OWN->render = 0x1040;
    OWN->palette = palette - 128;
    OWN->flags = 2;
    OWN->fieldD8 = 0x6C;
    selector = *(int *)selector;
    C->stream = base + selector;
    actor_list_insert(C->actor, &active_actors);
    animation_advance((byte *)C->actor);
    C->args[4] = (u32)func_8005DEF4;
    C->field69C = 0xF0;
    if (mode == 0) {
        int limit;
        int drop = random_uniform(0x60000);
        limit = 0x30000;
        __asm__("" : "=r"(limit) : "0"(limit));
        rise = -0x80000 - drop;
        actor_run_airborne_motion(C->actor, random_spread(limit), rise, 0x8000, 1, -1);
    } else {
        actor_run_airborne_motion(C->actor, random_spread(0x10000), 0, 0x8000, 1, -1);
    }
    if (base == field_801AE46C)
        sfx_play_panned(0x31, 0, sfx_pan_at_fixed_x(OWN->x));
    if (base == field_802E7268)
        sfx_play_panned(0x113, 0, sfx_pan_at_fixed_x(OWN->x));
    else if (base == field_802E83E4)
        sfx_play_panned(0x205, 0, sfx_pan_at_fixed_x(OWN->x));
    else
        sfx_play_panned(0x22A, 0, sfx_pan_at_fixed_x(OWN->x));
    animation_select_second_phase(slot + 0x41);
    C->floor_y += 0xC800;
    actor_run_airborne_motion(C->actor, 13, rise >> 1, 0x8000, 2, -1);
    actor_list_remove(C->actor, &active_actors);
    texture_release(texture);
    palette_release(palette);
    controller_exit_current();
}
