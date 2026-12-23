typedef unsigned char byte;
extern void controller_wait(int);
extern void draw_ui_texture(byte *, int, int, int, int);
extern void glyph_draw_aligned_text(byte *, int, int, int, byte *, int, int);
extern byte field_800B20B4[], field_800B15B0[];
extern byte field_800AEF2C[], field_800AEF48[], field_800AF0CC[], field_800AF0E0[];
extern byte field_800AF0F4[], field_800AF110[], field_800AE9F8[];

int save_message_no_pak(void)
{
    int remaining = 149;
    do {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AEF2C, 160, 75, -1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AEF48, 160, 90, -1, field_800B15B0, 0x3DF, 1);
        controller_wait(1);
        remaining--;
    } while (remaining != -1);
    return 0;
}

int save_message_corrupted(void)
{
    int remaining = 149;
    do {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AF0CC, 160, 75, -1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF0E0, 160, 90, -1, field_800B15B0, 0x3DF, 1);
        controller_wait(1);
        remaining--;
    } while (remaining != -1);
    return 0;
}

int save_message_check_connection(void)
{
    int remaining = 149;
    do {
        draw_ui_texture(field_800B20B4, 0x3B6, 0, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B7, 160, 0, 0);
        draw_ui_texture(field_800B20B4, 0x3B8, 0, 120, 0);
        draw_ui_texture(field_800B20B4, 0x3B9, 160, 120, 0);
        glyph_draw_aligned_text(field_800AF0F4, 160, 75, -1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AF110, 160, 90, -1, field_800B15B0, 0x3DF, 1);
        glyph_draw_aligned_text(field_800AE9F8, 160, 105, -1, field_800B15B0, 0x3DF, 1);
        controller_wait(1);
        remaining--;
    } while (remaining != -1);
    return 0;
}
