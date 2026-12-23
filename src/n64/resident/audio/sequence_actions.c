#include "stage_sound.h"

extern void gameplay_sfx_wrapper(int, int, int);
extern signed char sfx_pan_from_view(void);
extern int random_uniform(int), random_permille(int), wess_event_status(int);
extern void sfx_play_random_sound(int, int, int, signed char);
extern byte *animation_select_stream(u16, short);
extern void animation_play_phase(u16), animation_select_second_phase(int), animation_skip_phase(void);
extern int animation_advance(byte *);
extern void shinnok_hover_step(u32, u32, int), shinnok_turn_to_player(u32, u32);
extern void wess_stop_sequence(int), wess_stop_all(void);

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

void enemy_play_vanish(void)
{
    gameplay_sfx_wrapper(0xF7, 0, sfx_pan_from_view());
    animation_select_stream(1, 0);
    animation_play_phase(2);
}

int fire_god_voice_is_playing(void)
{
    /* All five calls execute even if an earlier one returned 3. */
    int found = wess_event_status(0x164) == 3;
    if (wess_event_status(0x165) == 3) found = 1;
    if (wess_event_status(0x166) == 3) found = 1;
    if (wess_event_status(0x167) == 3) found = 1;
    if (wess_event_status(0x168) == 3) found = 1;
    return found;
}

void shinnok_gesture(u32 a, u32 b)
{
    Actor *actor = g_current_controller->actor;
    int i;
    sfx_play_random_sound(0x1DA, 2, 0, sfx_pan_from_view());
    animation_select_stream(1, 0);
    for (i = 0; i < 5; i++) {
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 4);
    }
    animation_select_second_phase(65);
    for (i = 0; i < 4; i++) {
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 4);
    }
    animation_select_second_phase(65);
    animation_skip_phase();
    for (i = 0; i < 4; i++) {
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 4);
    }
    animation_select_second_phase(65);
    animation_skip_phase();
    animation_skip_phase();
    for (i = 0; i < 3; i++) {
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 4);
    }
    animation_select_stream(0, 0);
}

void shinnok_taunt(u32 a, u32 b)
{
    Actor *actor = g_current_controller->actor;
    int i;
    sfx_play_random_sound(0x1D7, 3, 0, sfx_pan_from_view());
    for (i = 0; i < 30; i++) {
        shinnok_turn_to_player(a, b);
        animation_advance((byte *)actor);
        shinnok_hover_step(a, b, 3);
    }
}

void sfx_play_block(void)
{
    gameplay_sfx_wrapper(0x49, 0, sfx_pan_from_view());
}

void audio_stop_event(int id) { wess_stop_sequence(id); }
void sfx_stop_all(void) { wess_stop_all(); }

/* All six direct callers compare the forwarded result with 3.
 * Call sites: global 80035E08 / 8006D20C, water 802EEE2C,
 * bridge 802F0FB0, fire 802EF4B4 / 802EF4F4. */
int sfx_descriptor_status(int slot)
{
    return wess_event_status(sound_descriptors[slot].sequence);
}

int sfx_descriptor_level(int slot)
{
    return (signed char)sound_descriptors[slot].primary.bytes.level;
}
