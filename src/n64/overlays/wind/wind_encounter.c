#include "model_grid.h"
#include "action_calls.h"
extern void controller_remove_masked(u16, u16);
extern int stage_view_mode;
extern Controller *boss_controller;
extern byte music_track_params[];
extern signed char field_802C187B;
extern int field_802F6860;
extern void run_particle_emitter(void);
extern void remove_active_opponents(void);
extern void sfx_stop_all(void);
extern void enemy_spawn(void);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern void wind_track_boss_view_scale(void);
extern int palette_acquire(byte *source, short count, short mode);
extern int view_divisor;
extern int view_scale;
extern void wind_watch_pole_request(void);
extern int view_divisor_default;
extern byte field_800B19D8[];

/* Parameter blocks for 80039564. Wind writes the palette at +0xC. */
typedef struct {
    byte pad0[0xC];
    int palette;
    byte pad10[0x70];
} ParticleParams;
extern ParticleParams wind_arena_source, wind_source_1, wind_source_2, wind_source_3;
extern ParticleParams wind_source_4, wind_source_5, wind_source_6;
extern int field_802F62E8;
extern int field_802F69DC;

void wind_start_boss_arena(void)
{
    int palette;

    field_802F6860 = 1;
    controller_wait(0x3C);
    controller_wait(2);
    controller_remove_masked(0x70, 0xFFFF);
    controller_remove_masked(0x6F, 0xFFFF);
    controller_remove_masked(0x60, 0xFFFF);
    controller_remove_masked(0x49, 0xFFFF);
    controller_remove_masked(0x4C, 0xFFFF);
    controller_remove_masked(0x4D, 0xFFFF);
    remove_active_opponents();

    g_current_controller->args[0] = 8;
    g_current_controller->args[2] = 3;
    g_current_controller->args[6] = 0x978C00;
    g_current_controller->args[7] = 0xFFF47300;
    field_802F69DC = 0xFFF47396;
    g_current_controller->arg1 = 0;
    g_current_controller->arg0 = 0;
    g_current_controller->args[1] = 0;
    /* Child 80071B20 reads this word as a texture selector. */
    g_current_controller->actor = (Actor *)0x21;
    g_current_controller->stream = 0;
    boss_controller = controller_clone_alloc(0x71, enemy_spawn);

    stage_view_mode = 2;
    view_divisor = 0xC8;
    view_divisor_default = 0xC8;
    model_grid_gate = MODEL_GRID_INHIBIT;
    view_scale = 0x200;
    sfx_stop_all();
    *(int *)music_track_params = 0x100;
    field_802C187B = 1;
    wess_play_tagged_event_with_params(0x218, 1, (int)music_track_params);

    /* Stock writes the palette to wind_source_2 twice. */
    palette = palette_acquire(field_800B19D8, 0x100, 0);
    wind_source_2.palette = palette;
    wind_source_1.palette = palette;
    wind_source_2.palette = palette;
    wind_source_3.palette = palette;
    wind_source_4.palette = palette;
    wind_source_5.palette = palette;
    wind_source_6.palette = palette;
    wind_arena_source.palette = palette;

    g_current_controller->arg0 = (int)&wind_source_1;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&wind_source_2;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&wind_source_3;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&wind_source_4;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&wind_source_5;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&wind_source_6;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&wind_arena_source;
    controller_clone_alloc(0x49, run_particle_emitter);
    field_802F62E8 = 0;
    controller_clone_alloc(0x4D, wind_track_boss_view_scale);
    controller_clone_alloc(0x50, wind_watch_pole_request);
    controller_exit_current();
}
