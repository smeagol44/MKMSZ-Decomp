#include "actors.h"
#include "inventory.h"
extern int palette_new(byte *, short, short), texture_acquire(short, short);
extern void palette_free(short), texture_release(int), controller_wait(int);
extern int animation_advance(byte *);
extern byte *pickup_resources;
extern int *scene_trigger;
extern int front_layer, temple_802F1AB4;
extern void temple_802EE9B8(void);
extern short difficulty;
extern u16 amulet_window[], pickup_state, view_limits_locked, amulet_flag;
extern int view_scale, trigger_window_x_mode, gameplay_hold;
extern u32 saved_entry_count;
extern Process saved_entries[];
extern void controller_remove_masked(u16, u16), pickup_action(void);
extern void actor_apply_normal_palette(void), fighter_play_landing_sound(void), animation_repeat_get_up_phase(u16, u16);
extern void continue_amulet_take(void), func_8007CB84(Process *, Process);

/* A missing player controller reports the same code as a grounded player. */
int player_floor_test(void)
{
    Controller *c = g_player_controller;
    if (!c) return 0x4000;
    if (c->actor->y < c->floor_y) return 0x8000;
    return 0x4000;
}

void shinnok_amulet(void)
{
    int i = 0;
    short take = 0;
    /* GCC 2.7.2 allocation constraints only. See tools/rtl.py for the ablation. */
    register short taken __asm__("$17");
    Actor *actor = g_current_controller->actor;
    int limit = amulet_window[difficulty];
    Controller *c;
    do {
        register Actor *player __asm__("$6") = g_player_controller->actor;
        register int ax __asm__("$4") = actor->x;
        register int px __asm__("$5") = player->x;
        int dx = (int)((u32)px - ax);
        if (dx < 0) dx = (int)((u32)ax - px);
        if ((((*g_player_controller->input & 2) != 0) & (dx < 0x6E00)) &&
            player_floor_test() == 0x4000)
            take = 1;
        i++;
        controller_wait(1);
    } while ((i < limit) & !(taken = take));

    if (taken == 1) {
        controller_remove_masked(0x51, 0xFFFF);
        view_scale = 0x200;
        pickup_state = 0x30C;
        view_limits_locked = 0;
        trigger_window_x_mode = 0;
        g_player_controller->request = 0x16;
        install_action(g_player_controller, pickup_action);
        amulet_flag = 1;
        /* This direct award does not test the insertion result. */
        inventory_insert(ITEM_AMULET);
        g_current_controller->freeze_count = 0;
        g_current_controller->actor->flags |= 0x100;
        actor_apply_normal_palette();
        fighter_play_landing_sound();
        animation_repeat_get_up_phase(3, 1);
        controller_wait(4);
        gameplay_hold = taken;
        c = g_current_controller;
        if ((u32)(c->type - 2) < 2)
            saved_entries[saved_entry_count++] = c->saved_entry;
        /* Reload after writing the saved-entry array. */
        {
            Controller *resume = g_current_controller;
            resume->saved_entry = continue_amulet_take;
            resume->saved = resume->sp = (byte *)resume + 0x620;
            resume->entry = continue_amulet_take;
            func_8007CB84(&resume->entry, continue_amulet_take);
        }
    }
}

/* Separate stage process. The update loop survives removal of the map actor. */
void temple_map(void)
{
    int id, palette, i;
    u32 *entry;
    u32 palette_data;

    if (scene_trigger[6] & 0x80) {
        palette_data = 0xD2F0;
        palette_data += (u32)pickup_resources;
        palette = palette_new((byte *)palette_data, 256, 0);
        id = texture_acquire(32, 36);
        if (id < 0) return;
        entry = (u32 *)pickup_resources;
        actor_from_selector(entry, 0, pickup_resources, 1);

        g_current_controller->actor->texture_copy = id;
        g_current_controller->actor->x = -0x1F20C0;
        g_current_controller->actor->y = 0x704E0;
        g_current_controller->actor->layer = front_layer + 1;
        g_current_controller->actor->body_height = 0x6C;
        g_current_controller->actor->render = 0x40;
        g_current_controller->actor->flags = 2;
        g_current_controller->actor->palette = palette - 0x80;
        entry = (u32 *)*entry;
        g_current_controller->stream = pickup_resources + (u32)entry;
        actor_list_insert(g_current_controller->actor, &active_actors);
        g_current_controller->actor->velocity_y = 0;
        temple_802F1AB4 = 0;
        g_current_controller->actor->acceleration_y = 0x1400;
        while ((animation_advance((byte *)g_current_controller->actor) & 3) != 2 &&
               (scene_trigger[6] & 0x80) && scene_trigger[5]) {
            for (i = 0; i < 2; i++) {

                g_current_controller->actor->velocity_y += g_current_controller->actor->acceleration_y;
                if (((int)g_current_controller->actor->velocity_y >= 0 ? g_current_controller->actor->velocity_y : -g_current_controller->actor->velocity_y) == 0xC800)
                    g_current_controller->actor->acceleration_y = -g_current_controller->actor->acceleration_y;
                temple_802EE9B8();
                controller_wait(2);
            }
        }
        inventory_insert(13);
        actor_list_remove(g_current_controller->actor, &active_actors);
        texture_release(id);
        palette_free(palette);
    }
    for (;;) {
        temple_802EE9B8();
        controller_wait(2);
    }
}
