#include "action_calls.h"
#include "resource_calls.h"

typedef struct {
    u32 *dest;
    int file;
    u32 *extra;
    int extra_file;
    int actor, id, size_file;
} TestEntry;

typedef struct {
    byte pad0[0x10];
    u16 w;
    short h;
    int f14;
    int f18[8];
    byte pad38[0xB8 - 0x38];
} Rec;

typedef struct { byte pad[0x3A]; short frame_count; byte pad3C[0xC]; } Region;

extern TestEntry field_8009AC0C[];
extern int D_800C1F64;
extern int D_80291C04;
extern int D_802ECD7C;
extern u32 arena_bump_alloc(u32 size);
extern int field_8009A630;
extern int field_8009FBF0;
extern byte field_800A43EC[];
extern int fire_boss_route;
extern int field_800EEC1C;
extern Region *scene_objects;
extern byte *field_80291C10;
extern int *field_802C1790;
extern byte field_802C1870[];
extern short field_802C1A04;
extern int embedded_image_decode_dispatch(byte *p);
extern void rope_run_motion(void);
extern void launch_texture_groups(int);
extern void scene_play_frames_loop(void);
extern void sfx_stop_all(void);
extern void earth_boss_setup_stub_a(int, int);
extern void test_arena_sound_stub(int, u32);
extern void test_arena_toggle_triggers(void);
extern void enemy_spawn(void);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern void func_802EDCE0(void);
extern void func_802EE34C(void);
extern byte *pickup_resources;
extern int raw_file_load(int id, void *dst);
extern Rec D_80111530[], *field_80111FF0;
extern byte field_800C2458[], field_801AE580[];
extern int field_800EEB74;

#define TEST field_8009AC0C[D_800C1F64]
#define ENTRY_AT(offset) ((TestEntry *)((byte *)field_8009AC0C + (offset)))
#define RESET_FLAGS() \
    if (*field_802C1790 > 0) launch_texture_groups(0); \
    one = 1; flags = field_800C2458; \
    for (i = 255; i >= 0; i--) flags[i] = one; \
    one = 1; flags = field_801AE580; \
    for (i = 255; i >= 0; i--) flags[i] = one

void test_arena_create_opponent(void)
{
    int i, j;
    byte *flags;
    int one;
    u32 *slot;
    register u32 payload __asm__("$2");
    int unused[6];

    if (D_800C1F64 >= 0) {
        field_8009FBF0 = 0;
        RESET_FLAGS();
        if (TEST.id) {
            u32 first, second, value;
            register int idx __asm__("$4");
            register u32 offset __asm__("$3");

            first = file_unpacked_size(0xAC);
            second = file_unpacked_size(TEST.size_file);
            value = arena_bump_alloc(first + second + file_unpacked_size(0xBE));
            /* Both stubs only return. The arena word survives in v0
             * throughout this sequence, including the repeated ID
             * lookups. This depends on the actual stub bodies. */
            payload = value;
            test_arena_sound_stub(0, value);
            value += payload;
            idx = D_800C1F64;
            offset = idx * sizeof(TestEntry);
            test_arena_sound_stub(ENTRY_AT(offset)->id, value);
            test_arena_sound_stub(0x10, value + payload);
            earth_boss_setup_stub_a(0, 0x1010);
            value = payload + 0x1010;
            idx = D_800C1F64;
            offset = idx * sizeof(TestEntry);
            earth_boss_setup_stub_a(ENTRY_AT(offset)->id, value);
            earth_boss_setup_stub_a(0x10, value + payload);
        }

        slot = TEST.dest;
        payload = arena_bump_alloc(file_unpacked_size(TEST.file));
        *slot = payload;
        raw_file_load(TEST.file, (void *)payload);
        if (TEST.extra) {
            slot = TEST.extra;
            payload = arena_bump_alloc(file_unpacked_size(TEST.extra_file));
            *slot = payload;
            raw_file_load(TEST.extra_file, (void *)payload);
        }
        D_802ECD7C = -0x12C00;
        g_current_controller->arg0 = 0;
        g_current_controller->arg1 = 0;
        g_current_controller->args[0] = TEST.actor;
        g_current_controller->actor = (Actor *)0x21;
        g_current_controller->args[1] = 0;
        g_current_controller->stream = 0;
        g_current_controller->args[6] = -0x4215;
        g_current_controller->args[7] = -0x12C00;
        controller_clone_alloc(0x71, enemy_spawn);
        field_8009FBF0 = 1;
        field_800EEC1C = 0;
    } else {
        field_800EEB74 = 0;
        field_802C1A04 = 0;
        pickup_resources = (byte *)arena_bump_alloc(file_unpacked_size(0x3C));
        raw_file_load(0x3C, pickup_resources);
        RESET_FLAGS();
        for (i = 0; i < field_8009A630; i++) {
            if (scene_objects[i].frame_count > 0) {
                g_current_controller->args[6] = i;
                controller_clone_alloc(0x15, scene_play_frames_loop);
            }
        }
        if (D_80291C04 > 0) {
            byte *base = field_80291C10;
            int *p = (int *)(base + *(int *)(base + 0xF88));
            int v = embedded_image_decode_dispatch(base + *p++);
            int *q;
            init_texture_8bpp(v, (((short *)p)[0] + 3) & ~3, ((short *)p)[1], 0x10);
            q = (int *)(field_80291C10 + p[2]);
            i = *q++;
            palette_upload((byte *)q, i, 0x8F, 0);
        }
        for (i = 0; i < D_80291C04; i++) {
            for (j = 0; j < 8; j++)
                D_80111530[i].f18[j] = field_80111FF0[i].f18[j];
            D_80111530[i].f14 = field_80111FF0[i].f14;
            D_80111530[i].w = field_80111FF0[i].w;
            D_80111530[i].h = field_80111FF0[i].h;
            if (field_80111FF0[i].h)
                D_80111530[i].h = 1;
            g_current_controller->args[6] = i;
            g_current_controller->args[7] = (u32)&D_80111530[i];
            controller_clone_alloc((u16)(i + 0x180), rope_run_motion);
        }
        controller_clone_alloc(0x15, func_802EE34C);
        controller_clone_alloc(0x15, test_arena_toggle_triggers);
    }
    sfx_stop_all();
    *(int *)field_802C1870 = 0x100;
    field_802C1870[11] = 1;
    wess_play_tagged_event_with_params(0x22E, 1, (int)field_802C1870);
    fire_boss_route = 1;
    g_current_controller->arg0 = (int)field_800A43EC;
    controller_clone_alloc(0x15, func_802EDCE0);
}
