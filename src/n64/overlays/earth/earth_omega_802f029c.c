#include "triples.h"
#include "resource_calls.h"
#include "scene_trigger.h"
#include "earth_monk.h"

extern u32 arena_bump_alloc(u32);
extern void arena_rewind(u32);
extern void controller_remove_masked(u16, u16);
extern short earth_802F5E22;
extern short loading_text_active, field_802F5C2C[];
extern int gameplay_hold;
extern byte *field_801AE470;
extern u32 flying_monk_file;
extern byte field_802F5E20[];
extern void draw_load_wait_text(void), run_particle_emitter(void);
extern int raw_file_load(int, void *);
extern Trigger *scene_trigger;

extern ParticleEmitter monk_emitter_1, monk_emitter_2;

typedef struct {
    byte pad0[4];
    short *index;
    byte pad8[0x40];
} Record48;
typedef struct { u16 x, y, z; } Vertex;
typedef char check_vertex[sizeof(Vertex) == 6 ? 1 : -1];
typedef char check_record48[sizeof(Record48) == 0x48 ? 1 : -1];
extern Record48 *scene_objects;
extern Vertex **field_800BF28C;

void earth_start_flying_monk_encounter(void)
{
    int id, i, step;
    short *index;

    /* The trigger word lies at +0x14 of the twelfth 0x3C-byte record. */
    controller_remove_masked(0x70, 0xFFFF);
    scene_trigger[11].active = 1;
    id = field_802F5C2C[0];
    index = scene_objects[id].index;
    field_800BF28C[id][*index].x = 0x2A;
    while ((int)player_actor->velocity_y < 0)
        controller_wait(2);
    index = scene_objects[id].index;
    step = 0x30;
    for (i = 0; i < 3; i++) {
        field_800BF28C[id][*index].x += step;
        controller_wait(2);
    }
    while (g_player_controller->action != 0x303) {
        if (!g_player_controller->health) {
            gameplay_hold = 0;
            controller_exit_current();
        }
        controller_wait(2);
    }
    if (!earth_802F5E22) {
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        arena_rewind((u32)field_801AE470);
        flying_monk_file = arena_bump_alloc(file_unpacked_size(0x24));
        raw_file_load(0x24, (void *)flying_monk_file);
        monk_emitter_1.countdown = 0x7FF0FFFF;
        loading_text_active = 0;
        monk_emitter_1.threshold = 0;
        g_current_controller->arg0 = (int)&monk_emitter_1;
        controller_clone_alloc(0x15, run_particle_emitter);
        monk_emitter_2.countdown = 0x7FF0FFFF;
        monk_emitter_2.threshold = 0;
        g_current_controller->arg0 = (int)&monk_emitter_2;
        controller_clone_alloc(0x15, run_particle_emitter);
        /* +0x6F8 carries an argument word here, not a pickup pointer. */
        g_current_controller->arg0 = 1;
        g_current_controller->args[0] = -0x600;
        g_current_controller->arg1 = (struct Pickup *)0xFFFA991C;
        g_current_controller->args[1] = 0x6400;
        controller_clone_alloc(0x50, earth_run_flying_monk);
        *(short *)field_802F5E20 = 0;
        gameplay_hold = 0;
        while (controller_find_masked(0x50, 0xFFFF))
            controller_wait(2);
        controller_wait(180);
        controller_clone_alloc(0x15, draw_load_wait_text);
        controller_wait(4);
        arena_rewind(flying_monk_file);
        field_801AE470 = (byte *)arena_bump_alloc(file_unpacked_size(0x88));
        raw_file_load(0x88, field_801AE470);
        loading_text_active = 0;
        *(short *)field_802F5E20 = 1;
    }
    earth_802F5E22 = 1;
    controller_exit_current();
}
