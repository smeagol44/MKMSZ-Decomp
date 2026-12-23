#include "pad_accessory.h"
#include "save_buffer.h"
#include "action_calls.h"
#include "text_format.h"

extern int stage_id, g_live_inventory[10], player_experience;
extern unsigned int lives;
extern short undead_scorpion_flag, continues_left, field_801114C8[8];
extern short effects_volume, music_volume, difficulty_setting, start_lives, start_continues, field_800A5FAE;
extern volatile u16 player_buttons[];
extern byte field_800B15B0[], field_800B20B4[], field_800B2724[];
extern byte field_800AE9C0[], field_800AE9D4[], field_800AE9E4[], field_800AE9F8[];
extern byte field_800AEFC0[], field_800AEFCC[];
extern char field_800AECB4[], field_800AECBC[], field_800AECC4[], field_800AECCC[];
extern char field_800AECD4[], field_800AECDC[], field_800AECE4[], field_800AECEC[];
extern int glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern void draw_ui_texture(byte *, int, int, int, int);
extern int save_find_free_slot(void), save_show_status(int, Controller *);
extern u32 save_checksum(u32 *);

#define SAVE field_800B9BE0.fields
/* Seven counters occupy the 0x1C bytes from +0x3C through +0x57. */
#define STAGE_COUNT(n) SAVE.stageSaves[n]
#define RECORD SAVE.records[slot]
#define PAD player_buttons[0]

int save_write_slot(Controller *menu)
{
    char label[16];
    int prev, remaining;
    int slot, stage, i, status;
    register char *name __asm__("$18");

    slot = save_find_free_slot();
    /* This leaf keeps the menu dispatcher's s2 intact. All seven normal
     * stage cases replace it. Preserve the other paths without a C read
     * of an uninitialized name or a fabricated fallback string. */
    __asm__("" : "=r"(name));
    stage = stage_id;
    prev = -1;
    if (stage < 0)
        stage = -(u32)stage;
    menu->arg1 = (struct Pickup *)-1;
    SAVE.available[slot] = 0;
    RECORD.sequence = field_800B9BE0.words[0]++;
    switch (stage) {
    case 1:
        name = field_800AECB4;
        RECORD.stageSequence = STAGE_COUNT(0)++;
        break;
    case 3:
        name = field_800AECBC;
        RECORD.stageSequence = STAGE_COUNT(1)++;
        break;
    case 4:
        name = field_800AECC4;
        RECORD.stageSequence = STAGE_COUNT(2)++;
        break;
    case 2:
        name = field_800AECCC;
        RECORD.stageSequence = STAGE_COUNT(3)++;
        break;
    case 5:
        name = field_800AECD4;
        RECORD.stageSequence = STAGE_COUNT(4)++;
        break;
    case 8:
        name = field_800AECDC;
        RECORD.stageSequence = STAGE_COUNT(5)++;
        break;
    case 9:
        name = field_800AECE4;
        RECORD.stageSequence = STAGE_COUNT(6)++;
        break;
    }
    libc_sprintf(label, field_800AECEC, name, RECORD.stageSequence % 100);
    RECORD.stage = stage;
    RECORD.startLives = start_lives;
    RECORD.lives = lives;
    RECORD.experience = player_experience;
    for (i = 0; i < 10; i++)
        RECORD.inventory[i] = g_live_inventory[i];
    for (i = 0; i < 8; i++)
        RECORD.buttonMap[i] = (u16)field_801114C8[i];
    RECORD.difficulty = difficulty_setting;
    RECORD.effectsVolume = effects_volume;
    RECORD.musicVolume = music_volume;
    RECORD.stereo = field_800A5FAE;
    RECORD.undeadScorpion = undead_scorpion_flag;
    RECORD.startContinues = start_continues;
    RECORD.continues = continues_left;
    /* Stock repeats the +0x60 store here, before computing the checksum. */
    RECORD.musicVolume = music_volume;
    SAVE.checksum = save_checksum(field_800B9BE0.words);
    remaining = 2;
    do {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AEFC0, 160, 75, 1, field_800B15B0, 0x3DF, 1);
        controller_wait(1);
        remaining--;
    } while (remaining != -1);
    status = save_write_buffer(&field_800B9BE0);
    if (status == 0) {
        for (;;) {
            if ((PAD & 2) && !(prev & 2)) {
                pad_probe_accessory();
                return 5;
            }
            prev = PAD;
            draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
            draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
            draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
            glyph_draw_aligned_text(field_800AEFCC, 160, 75, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text((byte *)label, 160, 100, 1, field_800B2724, 10, 1);
            glyph_draw_aligned_text(field_800AE9C0, 160, 160, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AE9D4, 160, 175, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AE9E4, 160, 190, 1, field_800B15B0, 0x3DF, 1);
            glyph_draw_aligned_text(field_800AE9F8, 160, 205, 1, field_800B15B0, 0x3DF, 1);
            controller_wait(1);
        }
    }
    save_show_status(status, menu);
    return 3;
}
