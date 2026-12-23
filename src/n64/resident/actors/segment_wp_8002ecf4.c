#include "actors.h"
extern int texture_acquire(short width, short height);
extern Controller *controller_clone_alloc(int type, Process entry);
extern void player_create_actor(void);
extern void actor_apply_normal_palette(void);
extern void fighter_set_checkpoint_position(Actor *);
extern void *fill_bytes_signed_count(void *dest, int value, int count);
extern void fighter_start_dispatch(void);
extern short field_800C11F8;
extern short field_801AE4C0;
extern u16 field_800BF2EE[];

void player_create_controller(void)
{
    int texture, y;
    Controller *clone, *pc;
    u16 saved = g_current_controller->type;
    g_current_controller->type = 1;
    player_create_actor();
    g_current_controller->type = saved;
    clone = controller_clone_alloc(1, fighter_start_dispatch);
    y = *(short *)&player_actor->y;
    g_player_controller = clone;
    clone->floor_y = y;
    texture = texture_acquire(0x20, 0x40);
    g_player_controller->actor = player_actor;
    g_player_controller->companion_texture = texture;
    fill_bytes_signed_count(&g_player_controller->input, 0, 0xA0);
    g_player_controller->floor_y = 0;
    if (field_800C11F8) {
        if (field_801AE4C0 > 0) g_player_controller->health = field_801AE4C0;
        else g_player_controller->health = 1;
        field_800C11F8 = 0;
    } else {
        g_player_controller->health = 0xA6;
    }
    g_player_controller->input = field_800BF2EE;
    actor_list_insert(player_actor, &active_actors);
    fighter_set_checkpoint_position(player_actor);
    pc = g_player_controller;
    player_actor->kind = 4;
    player_actor->velocity_x = 0;
    player_actor->saved_velocity_x = 0;
    player_actor->velocity_y = 0;
    player_actor->render |= 0x1000;
    pc->mana = 0xA6;
    pc->health = 0xA6;
    actor_apply_normal_palette();
}
