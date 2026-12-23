#include "action_calls.h"
extern short effects_volume;
extern short music_volume;
extern short difficulty_setting;
extern signed char field_800A5FAF;
extern byte field_800AE948[];
extern byte field_800AE9B8[];
extern byte field_800AEA60[];
extern byte field_800AEA84[];
extern byte field_800AEAA8[];
extern byte field_800B15B0[];
extern byte field_800B20B4[];
extern byte field_800B22B8[];
extern volatile u16 player_buttons[];
extern byte music_track_params[];
extern signed char field_802C187B;
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern void sfx_play_panned(int slot, int arg, int value);
extern void draw_ui_texture(byte *a0, int a1, int x, int y, int flags);
extern void audio_settings_sent_stub(void);
extern void options_game_page(Controller *self);
extern void options_sound_page(Controller *self);
extern void options_controller_page(Controller *self);
extern void save_load_menu(Controller *self);
extern void wess_stop_all(void);
extern void wess_queue_sfx_level(signed char value);
extern void wess_queue_music_level(signed char value);
extern void wess_set_pan_mode(signed char value);
extern void wess_play_tagged_event_with_params(int id, int arg, int extra);
extern void wess_stop_tag(int);
extern void password_menu_run(Controller *);
extern byte field_800AEA68[];
extern byte field_800AEA98[];

void options_menu_run(Controller *self)
{
    int prev;
    int choice;

    wess_queue_music_level((signed char) ((music_volume * 0x7F) / 100));
    choice = 0;
    prev = -1;
    wess_queue_sfx_level((signed char) ((effects_volume * 0x7F) / 100));
    wess_set_pan_mode(field_800A5FAF);
    wess_stop_tag(1);
    *(int *)music_track_params = 0x100;
    field_802C187B = 1;
    wess_play_tagged_event_with_params(0x22D, 1, (int)music_track_params);
    audio_settings_sent_stub();
    for (;;) {
        if ((player_buttons[0] & 0x4000) && !(prev & 0x4000)) {
            if (choice < 5) {
                sfx_play_panned(0x1FC, 0, 0x3F);
                choice += 1;
            }
        }
        if ((player_buttons[0] & 0x1000) && !(prev & 0x1000)) {
            if (choice > 0) {
                sfx_play_panned(0x1FC, 0, 0x3F);
                choice -= 1;
            }
        }
        if ((player_buttons[0] & 2) && !(prev & 2)) {
            sfx_play_panned(0x1FD, 0, 0x3F);
            switch (choice) {
            case 0:
                options_controller_page(self);
                prev = -1;
                break;
            case 1:
                options_sound_page(self);
                prev = -1;
                break;
            case 2:
                save_load_menu(self);
                prev = -1;
                break;
            case 3:
                password_menu_run(self);
                prev = -1;
                break;
            case 4:
                options_game_page(self);
                difficulty = difficulty_setting;
                prev = -1;
                break;
            default:
                wess_stop_all();
                return;
            }
        }
        if ((player_buttons[0] & 1) && !(prev & 1)) return;
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 0xA0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 0x78, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 0xA0, 0x78, 0);
        glyph_draw_aligned_text(field_800AEA60, 0xA0, 0x14, 1, field_800B22B8, 0x320, 1);
        glyph_draw_aligned_text(field_800AEA68, 0xA0, 0x32, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEA84, 0xA0, 0x46, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEA98, 0xA0, 0x5A, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE948, 0xA0, 0x6E, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEAA8, 0xA0, 0x82, 1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9B8, 0xA0, 0xD2, 1, field_800B15B0, 0x3DF, 1);
        self->arg0 = choice;
        self->arg1 = 0;
        self->args[0] = 1;
        prev = player_buttons[0];
        controller_wait(1);
    }
}
