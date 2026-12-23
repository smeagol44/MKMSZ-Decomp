#include "resource_calls.h"
#include "action_calls.h"
#include "restart.h"
extern void enemy_command_interpret(void), cull_offscreen_enemies(void), bridge_boss_defeated(void);
extern int raw_file_load(int, void *);
extern u32 arena_bump_alloc(u32);
extern void *field_80111528, *field_80111ED0;
extern Controller *bridge_802F2228;

void bridge_start_enemies(void)
{
    void *buffer;
    controller_wait(6);
    controller_wait(30);
    controller_clone_alloc(0x70, enemy_command_interpret);
    controller_clone_alloc(0x6F, cull_offscreen_enemies);
    buffer = (void *)arena_bump_alloc(file_unpacked_size(0x8E));
    field_80111528 = buffer;
    raw_file_load(0x8E, buffer);
    buffer = (void *)arena_bump_alloc(file_unpacked_size(0x91));
    field_80111ED0 = buffer;
    raw_file_load(0x91, buffer);
    controller_exit_current();
}

void bridge_boss_apply_damage(int amount)
{
    u16 remaining = bridge_802F2228->field654 - (u32)amount;
    bridge_802F2228->field654 = remaining;
    if ((short)remaining <= 0) {
        bridge_802F2228->field654 = 0;
        if (g_current_controller != bridge_802F2228) {
            install_action(bridge_802F2228, bridge_boss_defeated);
            return;
        }
        RESUME_WITH_TARGET(bridge_boss_defeated);
    }
}
