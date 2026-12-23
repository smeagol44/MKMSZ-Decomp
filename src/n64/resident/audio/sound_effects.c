/* Game sound effects: volume, pan and per-character choices. */
#include "stage_sound.h"
#include "view_vector.h"
#include "action_calls.h"
#include "actors.h"

extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern int random_uniform(int);
extern int random_permille(int);
extern void wess_stop_all(void);
extern int wess_event_status(int);
extern void critical_enter_stub(void);
extern void critical_leave_stub(void);
extern int random_spread(int limit);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern int view_scale;
extern int view_divisor;
extern struct { byte matrix[20]; Vec offset; } view_matrix;
extern void audio_stop_event(int);
extern u16 D_800A1730[];
extern void sfx_play_kind_sound(int, int, int, int);
void sfx_play_panned(int slot, int arg, int value);
extern int D_8009A944;
extern short *field_800A3054[];
extern short field_800A2E9C[];
extern short field_800A2E70[];
extern short field_800A2E18[];
extern int D_8009A910;

void sfx_play_player_2_or_1d(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 2 : 0x1D, 0, sfx_pan_from_view());
}

void sfx_play_player_1b_or_1c(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 0x1B : 0x1C, 0, sfx_pan_from_view());
}

void sfx_play_enemy_voice(void)
{
    int id = random_uniform(3) + 44;
    gameplay_sfx_wrapper(id, 0, sfx_pan_from_view());
}

void sfx_play_player_voice(void)
{
    int id = (-(random_permille(500) != 0x8000) & 0x21) | 0x20;
    gameplay_sfx_wrapper(id, 0, sfx_pan_from_view());
}

void sfx_play_hit_7_or_8(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 7 : 8, 0, sfx_pan_from_view());
}

void sfx_play_hit_9_or_10(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 9 : 10, 0, sfx_pan_from_view());
}

void sfx_play_hit_11_or_12(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 11 : 12, 0, sfx_pan_from_view());
}

void sfx_play_hit_37_or_38(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 37 : 38, 0, sfx_pan_from_view());
}

void sfx_play_hit_39_or_40(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 39 : 40, 0, sfx_pan_from_view());
}

void sfx_play_hit_3_or_4(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 3 : 4, 0, sfx_pan_from_view());
}

void sfx_play_hit_5_or_6(void)
{
    gameplay_sfx_wrapper(random_permille(500) == 0x8000 ? 5 : 6, 0, sfx_pan_from_view());
}

void sfx_play_block(void)
{
    gameplay_sfx_wrapper(0x49, 0, sfx_pan_from_view());
}

void sfx_stop_all(void) { wess_stop_all(); }

void sfx_play_kind_sound(int idx, int b, int c, int kind)
{
    short *tbl = field_800A3054[kind];
    if (tbl == 0) return;
    if (tbl == (short *)-1) {
        if ((u32)(kind - 14) < 2) {
            tbl = field_800A2E9C;
            if (D_8009A910 == 4) tbl = field_800A2E18;
        } else {
            tbl = field_800A2E70;
            if (D_8009A910 == 4) tbl = field_800A2E18;
        }
    }
    if (tbl[idx] != 0) sfx_play_panned(tbl[idx], b, c);
}

void sfx_play_random_kind_sound(int base, unsigned int n, int b, int c, int d)
{
    int r = random_uniform(n);
    if (r == n) {
        r = 0;
    }
    sfx_play_kind_sound(base + r, b, c, d);
}

void sfx_play_panned(int slot, int tag, int pan)
{
    int unused[8];
    SoundTrigger *params = &D_802C1188.trigger;
    params->flags = SFX_LEVEL_PAN_BEND;
    params->level = sound_descriptors[slot].primary.bytes.level + random_spread(sound_descriptors[slot].levelRange);
    params->pan = pan;
    params->pitchBend = sound_descriptors[slot].baseBend + random_spread(sound_descriptors[slot].bendRange);
    critical_enter_stub();
    critical_leave_stub();
    wess_play_tagged_event_with_params(sound_descriptors[slot].sequence, tag, (int)params);
    critical_enter_stub();
    critical_leave_stub();
}

void sfx_play_random_sound(int base, unsigned int n, int arg, int value)
{
    int r = random_uniform(n);
    if (r == n)
        r = 0;
    sfx_play_panned(base + r, arg, value);
}

void sfx_stop_descriptor(int slot)
{
    /* Compute the halfword index before synchronization. The first
     * halfword of each ten-byte descriptor is its sequence ID. */
    int index = slot * (sizeof(SoundDescriptor) / sizeof(u16));
    critical_enter_stub();
    critical_leave_stub();
    audio_stop_event(D_800A1730[index]);
    critical_enter_stub();
    critical_leave_stub();
}

void sfx_play_at_level(int slot, int tag, int pan, int level)
{
    int unused[4];
    SoundTrigger *params = &D_802C1188.trigger;
    params->flags = SFX_LEVEL_PAN_BEND;
    params->level = level;
    params->pan = pan;
    params->pitchBend = sound_descriptors[slot].baseBend + random_spread(sound_descriptors[slot].bendRange);
    critical_enter_stub();
    critical_leave_stub();
    wess_play_tagged_event_with_params(sound_descriptors[slot].sequence, tag, (int)params);
    critical_enter_stub();
    critical_leave_stub();
}

/* All six direct callers compare the forwarded result with 3.
 * Call sites: global 80035E08 / 8006D20C, water 802EEE2C,
 * bridge 802F0FB0, fire 802EF4B4 / 802EF4F4. */
int sfx_descriptor_status(int slot)
{
    return wess_event_status(sound_descriptors[slot].sequence);
}

void sfx_play_tagged(int slot, int tag, int pan, void *record)
{
    int unused[8];
    SoundTrigger *params = record;
    params->flags = SFX_LEVEL_PAN_BEND;
    params->level = sound_descriptors[slot].primary.bytes.level + random_spread(sound_descriptors[slot].levelRange);
    params->pan = pan;
    params->pitchBend = sound_descriptors[slot].baseBend + random_spread(sound_descriptors[slot].bendRange);
    critical_enter_stub();
    critical_leave_stub();
    wess_play_tagged_event_with_params(sound_descriptors[slot].sequence, tag, (int)params);
    critical_enter_stub();
    critical_leave_stub();
}

signed char sfx_pan_from_view(void)
{
    Vec input, out;
    int width, pan;
    input.x = g_current_controller->actor->x >> 8;
    input.y = g_current_controller->actor->y >> 8;
    input.z = g_current_controller->actor->z >> 8;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    transform_rotate_words(view_matrix.matrix, &input, &out);
    width = view_scale * 160 / view_divisor;
    pan = ((out.x << 8) / width) << 6 >> 8;
    pan += 63;
    if (pan < 0) pan = 0;
    else if (pan >= 128) pan = 127;
    return pan;
}

signed char sfx_pan_at_world_x(int x)
{
    Vec input, out;
    int width, pan;
    input.x = x;
    input.y = 0;
    input.z = 0;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    transform_rotate_words(view_matrix.matrix, &input, &out);
    width = view_scale * 160 / view_divisor;
    pan = ((out.x << 8) / width) << 6 >> 8;
    pan += 63;
    if (pan < 0) pan = 0;
    else if (pan >= 128) pan = 127;
    return pan;
}

signed char sfx_pan_at_fixed_x(int x)
{
    Vec input, out;
    int width, pan;
    input.x = x >> 8;
    input.y = 0;
    input.z = 0;
    input.x += view_matrix.offset.x;
    input.y += view_matrix.offset.y;
    input.z += view_matrix.offset.z;
    transform_rotate_words(view_matrix.matrix, &input, &out);
    width = view_scale * 160 / view_divisor;
    pan = ((out.x << 8) / width) << 6 >> 8;
    pan += 63;
    if (pan < 0) pan = 0;
    else if (pan >= 128) pan = 127;
    return pan;
}

signed char sfx_attenuate_level(int slot, int x)
{
    int level = sound_descriptors[slot].primary.word;
    int p;
    x = (int)((u32)x + D_8009A944) >> 3;
    p = x + 63;
    if (p < 0) {
        if (p < -63) level -= 63;
        else level += p;
    } else if (p >= 0x80) {
        p = x - 64;
        if (p < 64) level -= p;
        else level -= 63;
    }
    return level;
}

int sfx_descriptor_level(int slot)
{
    return (signed char)sound_descriptors[slot].primary.bytes.level;
}
