#include "resource_calls.h"
#include "action_calls.h"
#include "restart.h"
extern void enemy_command_interpret(void), cull_offscreen_enemies(void), bridge_boss_defeated(void);
extern int raw_file_load(int, void *);
extern u32 arena_bump_alloc(u32);
extern void *grunt_shot_file, *bridge_dropped_weapon_file;
extern Controller *bridge_boss;

void bridge_start_enemies(void)
{
    void *buffer;
    controller_wait(6);
    controller_wait(30);
    controller_clone_alloc(0x70, enemy_command_interpret);
    controller_clone_alloc(0x6F, cull_offscreen_enemies);
    buffer = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
    grunt_shot_file = buffer;
    raw_file_load(0x8E, buffer);
    buffer = (void *)arena_bump_alloc(file_unpacked_size(0x91));
    bridge_dropped_weapon_file = buffer;
    raw_file_load(0x91, buffer);
    controller_exit_current();
}

void bridge_boss_apply_damage(int amount)
{
    u16 remaining = bridge_boss->health - (u32)amount;
    bridge_boss->health = remaining;
    if ((short)remaining <= 0) {
        bridge_boss->health = 0;
        if (g_current_controller != bridge_boss) {
            install_action(bridge_boss, bridge_boss_defeated);
            return;
        }
        RESUME_WITH_TARGET(bridge_boss_defeated);
    }
}
