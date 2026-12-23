#include "inventory_panel.h"
#include "resource_calls.h"

extern int embedded_image_decode_dispatch(byte *);
extern void controller_wait(int), presentation_setup(int, int, int);
extern void text_draw_repeated_digit_aligned(int, int, int, byte *);
extern byte *decode_buffer, *decode_cursor, *player_package;
extern byte field_800B163C[], field_800B15B0[];
extern u32 texture_mode, lives;
extern short field_800A5FA2;
extern u16 health_by_kind[];
extern Controller *boss_controller;

typedef struct {
    int pixelOffset;
    short width, height;
} HudFrame;
extern HudFrame *field_800B8D04, *field_800B8D08, *field_800B8D0C;
extern HudFrame *field_800B8D10, *field_800B8D14, *field_800B8D18;

/* Only the table of first offsets stays at the original resource base.
 * Reload the current base and use a byte offset at each indirection. */
#define HUD_LOAD(frame, offset, slot, setMode) { \
    byte *base = player_package; \
    int list = *(int *)(resource + offset); \
    int cell = *(int *)(base + list); \
    HudFrame *image = (HudFrame *)(base + *(int *)(base + cell)); \
    decode_cursor = decode_buffer; \
    frame = image; \
    embedded_image_decode_dispatch(base + image->pixelOffset); \
    if (setMode) texture_mode = 1; \
    init_texture_8bpp((int)decode_buffer, (frame->width + 3) & ~3, frame->height, slot); \
}

/* Texture rectangles read the first color four times. The last two
 * vertices carry fixed texture coordinates, even when the slot is full. */
#define HUD_CORNER(n, vx, vy, vs, vt) { \
    p->vertices.fields[n].x = (vx); \
    p->vertices.fields[n].y = (vy); \
    p->vertices.fields[n].z = 0; \
    p->vertices.fields[n].s = (vs); \
    p->vertices.fields[n].t = (vt); \
    p->vertices.fields[n].r = color[0][0]; \
    p->vertices.fields[n].g = color[0][1]; \
    p->vertices.fields[n].b = color[0][2]; \
    p->vertices.fields[n].a = 255; \
}

/* Keep these as separate statements. With -g the marker between
 * loading the frame and computing X preserves the multiply hazard nop. */
#define HUD_START(frame, slot) { \
    p = (DrawNode *)draw_peek_node(); \
    p->kind = DRAW_TEXTURED_RECT; \
    p->tiles = 0; \
    p->texture = slot; \
    p->palette = 0x10; \
    p->mode = 0x0C087008; \
    p->combine = 1; \
    w = frame->width; \
    h = frame->height; \
}
#define HUD_END(left, top) { \
    x = (left); \
    y = (top); \
    HUD_CORNER(0, x, y, 0, 0); \
    HUD_CORNER(1, x + w, y + h, w, h); \
    HUD_CORNER(2, 0, 0, 0, 0); \
    HUD_CORNER(3, 0, 0, 1, 1); \
    draw_submit_by_texture(2); \
}

#define METER_BEGIN() { \
    p = (DrawNode *)draw_peek_node(); \
    p->kind = DRAW_UNTEXTURED_QUAD; \
    p->tiles = 0; \
    p->mode = 0x404240; \
    p->combine = 2; \
}
#define METER_DRAW(left, top, bottom) { \
    x = (left); y = (top); \
    PANEL_VERTEX(p, 0, x, y, z, color, 0x80); \
    PANEL_VERTEX(p, 1, x + width, y, z, color, 0x80); \
    PANEL_VERTEX(p, 2, x + width, bottom, z, color, 0x80); \
    PANEL_VERTEX(p, 3, x, bottom, z, color, 0x80); \
    draw_submit_by_texture(0); \
}

#define OPPONENT_MAX ((short)health_by_kind[boss_controller->actor->kind])
#define COLOR(amount, max, scale) ((int)(((u32)(amount) << 8) * (scale)) / (max) >> 8)

/* The order of division, tenfold scaling and the final shift matters.
 * Keeping these together also avoids an extra nop with debug lines. */
#define HEALTH_WIDTH(amount, max) { \
    scaledWidth = field_800B8D04->width; \
    ratio = ((int)((u32)(amount) << 8) / (max)) * 10; \
    scaledWidth = (int)((u32)scaledWidth * ratio); \
    width = scaledWidth >> 8; \
}

#define FOLLOW_HEALTH(shown, target) { \
    if ((short)((target) - (u32)(shown)) < -3) \
        (shown) = (u32)(shown) - 3; \
    else \
        (shown) = (target); \
}

void gameplay_hud(void)
{
    byte color[4][4];
    byte *resource;
    DrawNode *p;
    int offsetX, corner, segment, w, h, x, y, z, width, ratio, originX;
    int iceCountdown, playerHealth, lastHealth, opponentHealth, ice;
    int fixedY, acceleration, velocity, initialVelocity, motion;
    int distance, quotient, digit, scaledWidth;
    int pixelY;
    register int incoming __asm__("$30");

    /* On the first pass either outcome of the fp test leaves motion = 1
     * and velocity = initialVelocity. Later passes compare the previous pixel Y. */
    __asm__("" : "=r"(incoming));
    pixelY = incoming;

    g_current_controller->type = 0x12;
    palette_upload(field_800B163C, 0x100, 0x90, 0);
    resource = player_package;
    HUD_LOAD(field_800B8D08, 0xFAC, 0x12, 0);
    HUD_LOAD(field_800B8D0C, 0xFB0, 0x13, 0);
    HUD_LOAD(field_800B8D10, 0xFB4, 0x14, 0);
    HUD_LOAD(field_800B8D04, 0xFA8, 0x11, 1);
    HUD_LOAD(field_800B8D14, 0xFD4, 0x15, 1);
    HUD_LOAD(field_800B8D18, 0xFD8, 0x16, 1);

    iceCountdown = 3;
    lastHealth = 0;
    opponentHealth = 0;
    motion = 1;
    fixedY = -field_800B8D0C->height * 256;
    distance = (20 - (-field_800B8D0C->height)) * 512;
    /* Keep negation and division together for GCC 2.7 scheduling. */
    distance = -distance; quotient = distance / 100;
    if (distance % 100 != 0)
        quotient--;
    acceleration = quotient;
    initialVelocity = -acceleration * 10;
    controller_wait(4);
    velocity = initialVelocity;
    playerHealth = g_player_controller->health;
    ice = g_player_controller->mana;

    for (;;) {
        /* Test the old counter. Ice recharges every five passes. */
        if (iceCountdown-- < 0) {
            if (++g_player_controller->mana > METER_FULL)
                g_player_controller->mana = METER_FULL;
            iceCountdown = 3;
        }
        if (field_800A5FA2 == 1) {
            field_800A5FA2 = 0;
            playerHealth = g_player_controller->health;
            ice = g_player_controller->mana;
        }
        FOLLOW_HEALTH(playerHealth, g_player_controller->health);
        if (ice > g_player_controller->mana)
            ice--;
        if (ice < g_player_controller->mana)
            ice++;
        if (boss_controller) {
            FOLLOW_HEALTH(opponentHealth, boss_controller->health);
        }

        if (playerHealth == lastHealth && !motion)
            goto integrate;
        lastHealth = playerHealth;
        if (pixelY == -field_800B8D0C->height) {
            motion = 1;
            velocity = initialVelocity;
        }

integrate:
        if (motion) {
            fixedY = (u32)fixedY + ((u32)velocity + (acceleration >> 1));
            velocity = (u32)velocity + acceleration;
            /* Preserve the reverse clamp though no local -1 write is known. */
            if (motion == -1) {
                if ((fixedY >> 8) <= -field_800B8D0C->height) {
                    fixedY = -field_800B8D0C->height * 256;
                    motion = 0;
                }
            } else if ((fixedY >> 8) >= 20) {
                fixedY = 20 * 256;
                motion = 0;
            }
        }
        pixelY = fixedY >> 8;

        if (pixelY > -field_800B8D0C->height) {
            originX = 10;

            for (corner = 0; corner < 4; corner++) {
                color[corner][0] = 255;
                color[corner][1] = 255;
                color[corner][2] = 255;
            }
            /* Frame pieces use screen coordinates. Untextured fills use
             * the centered coordinates expected by the quad path. */
            HUD_START(field_800B8D08, 0x12);
            HUD_END(originX + 35, pixelY - 1);
            for (segment = 0; segment < 8; segment++) {
                HUD_START(field_800B8D0C, 0x13);
                offsetX = field_800B8D08->width - 2;
                HUD_END(originX + offsetX + segment * field_800B8D0C->width + (35 + 2), pixelY - 1);
            }
            HUD_START(field_800B8D10, 0x14);
            offsetX = field_800B8D08->width - 2;
            HUD_END(originX + offsetX + segment * field_800B8D0C->width + (35 + 2), pixelY - 1);
            HUD_START(field_800B8D14, 0x15);
            HUD_END(originX + 4, pixelY - 1);
            HUD_START(field_800B8D18, 0x16);
            HUD_END(originX + 36, pixelY + 8);

            HEALTH_WIDTH(playerHealth, METER_FULL);
            if (width) {
                z = view_focal_length;
                METER_BEGIN();
                color[0][0] = color[0][1] = color[0][2] =
                    color[1][0] = color[1][1] = color[1][2] = 0;
                color[2][0] = color[3][0] = COLOR((u32)METER_FULL - playerHealth, METER_FULL, 255);
                color[2][1] = color[3][1] = color[2][2] = color[3][2] = COLOR(playerHealth, METER_FULL, 200);
                METER_DRAW(originX - 123, pixelY - 123, pixelY - 117);
                METER_BEGIN();
                color[0][0] = color[1][0] = COLOR((u32)METER_FULL - playerHealth, METER_FULL, 255);
                color[0][1] = color[1][1] = color[0][2] = color[1][2] = COLOR(playerHealth, METER_FULL, 200);
                color[2][0] = color[2][1] = color[2][2] =
                    color[3][0] = color[3][1] = color[3][2] = 0;
                METER_DRAW(originX - 123, pixelY - 118, pixelY - 112);
            }

            if (boss_controller) {
                for (corner = 0; corner < 4; corner++) {
                    color[corner][0] = 255;
                    color[corner][1] = 255;
                    color[corner][2] = 255;
                }
                HUD_START(field_800B8D08, 0x12);
                HUD_END(originX + 195, pixelY - 1);
                for (segment = 0; segment < 8; segment++) {
                    HUD_START(field_800B8D0C, 0x13);
                    offsetX = field_800B8D08->width - 2;
                    HUD_END(originX + offsetX + segment * field_800B8D0C->width + (195 + 2), pixelY - 1);
                }
                HUD_START(field_800B8D10, 0x14);
                offsetX = field_800B8D08->width - 2;
                HUD_END(originX + offsetX + segment * field_800B8D0C->width + (195 + 2), pixelY - 1);

                HEALTH_WIDTH(opponentHealth, OPPONENT_MAX);
                if (width) {
                    z = view_focal_length;
                    METER_BEGIN();
                    color[0][0] = color[0][1] = color[0][2] =
                        color[1][0] = color[1][1] = color[1][2] = 0;
                    color[2][0] = color[3][0] = COLOR((u32)OPPONENT_MAX - opponentHealth, OPPONENT_MAX, 255);
                    color[2][1] = color[3][1] = color[2][2] = color[3][2] = COLOR(opponentHealth, OPPONENT_MAX, 230);
                    offsetX = field_800B8D04->width * 10 + 187;
                    METER_DRAW(originX + offsetX - width - 150, pixelY - 124, pixelY - 118);
                    METER_BEGIN();
                    color[0][0] = color[1][0] = COLOR((u32)OPPONENT_MAX - opponentHealth, OPPONENT_MAX, 255);
                    /* Unlike the upper half, the lower tint sets blue to zero. */
                    color[0][1] = color[1][1] = COLOR(opponentHealth, OPPONENT_MAX, 230);
                    color[0][2] = color[1][2] = color[2][0] = color[2][1] = color[2][2] =
                        color[3][0] = color[3][1] = color[3][2] = 0;
                    offsetX = field_800B8D04->width * 10 + 187;
                    METER_DRAW(originX + offsetX - width - 150, pixelY - 118, pixelY - 112);
                }
            }

            width = (int)((u32)(field_800B8D18->width - 4) * ((int)((u32)ice << 8) / METER_FULL)) >> 8;
            if (width) {
                z = view_focal_length;
                METER_BEGIN();
                color[0][0] = color[3][0] = color[0][1] = color[3][1] = 0;
                color[0][2] = color[1][2] = color[2][2] = color[3][2] =
                    color[1][0] = color[2][0] = color[1][1] = color[2][1] = 255;
                METER_DRAW(originX - 122, pixelY - 111, pixelY - 108);
            }

            presentation_setup(originX + 10, pixelY + 1, 1);
            digit = (int)lives;
            if (digit >= 10)
                digit = 9;
            text_draw_repeated_digit_aligned(digit, 1, 0x35C, field_800B15B0);
        }
        controller_wait(2);
    }
}
