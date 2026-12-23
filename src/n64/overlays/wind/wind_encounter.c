#include "model_grid.h"
#include "action_calls.h"
extern void controller_remove_masked(u16, u16);
extern int field_8009A914;
extern Controller *field_801AE548;
extern byte field_802C1870[];
extern signed char field_802C187B;
extern int field_802F6860;
extern void run_particle_emitter(void);
extern void remove_active_opponents(void);
extern void sfx_stop_all(void);
extern void func_80071B20(void);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern void wind_track_boss_view_scale(void);
extern int palette_acquire(byte *source, short count, short mode);
extern int view_divisor;
extern int view_scale;
extern void wind_watch_pole_request(void);
extern int field_8009FC00;
extern byte field_800B19D8[];

/* Parameter blocks for 80039564. Wind writes the palette at +0xC. */
typedef struct {
    byte pad0[0xC];
    int palette;
    byte pad10[0x70];
} ParticleParams;
extern ParticleParams field_802F62A4, field_802F6324, field_802F63A4, field_802F6424;
extern ParticleParams field_802F64A4, field_802F6524, field_802F65A4;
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
    g_current_controller->records = 0;
    g_current_controller->arg0 = 0;
    g_current_controller->args[1] = 0;
    /* Child 80071B20 reads this word as a texture selector. */
    g_current_controller->actor = (Actor *)0x21;
    g_current_controller->stream = 0;
    field_801AE548 = controller_clone_alloc(0x71, func_80071B20);

    field_8009A914 = 2;
    view_divisor = 0xC8;
    field_8009FC00 = 0xC8;
    model_grid_gate = MODEL_GRID_INHIBIT;
    view_scale = 0x200;
    sfx_stop_all();
    *(int *)field_802C1870 = 0x100;
    field_802C187B = 1;
    wess_play_tagged_event_with_params(0x218, 1, (int)field_802C1870);

    /* Stock writes the palette to field_802F63A4 twice. */
    palette = palette_acquire(field_800B19D8, 0x100, 0);
    field_802F63A4.palette = palette;
    field_802F6324.palette = palette;
    field_802F63A4.palette = palette;
    field_802F6424.palette = palette;
    field_802F64A4.palette = palette;
    field_802F6524.palette = palette;
    field_802F65A4.palette = palette;
    field_802F62A4.palette = palette;

    g_current_controller->arg0 = (int)&field_802F6324;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&field_802F63A4;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&field_802F6424;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&field_802F64A4;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&field_802F6524;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&field_802F65A4;
    controller_clone_alloc(0x49, run_particle_emitter);
    g_current_controller->arg0 = (int)&field_802F62A4;
    controller_clone_alloc(0x49, run_particle_emitter);
    field_802F62E8 = 0;
    controller_clone_alloc(0x4D, wind_track_boss_view_scale);
    controller_clone_alloc(0x50, wind_watch_pole_request);
    controller_exit_current();
}
