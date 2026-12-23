/* Experience awards, power tiers and their counters. */
#include "inventory_panel.h"
#include "glyph_text.h"
#include "experience.h"
#include "target_access.h"
#include "actors.h"
#include "action_calls.h"

extern void draw_ui_texture(byte *, int, int, int, int);
extern short inventory_scroll;
extern int evaluate_power_tier(int);
extern int field_800C1248;
extern int field_802C1BA4;
extern int field_800A5FB0[];
extern byte field_800B1B28[];
Controller *controller_clone_alloc(int type, Process entry);
void controller_remove_masked(u16 type, u16 mask);
extern void D_80062908(void);
extern int stage_id;
extern int player_experience;
extern short field_800A63FC[];
extern u16 pickup_state;
extern void controller_exit_current(void);
extern void controller_wait(int ticks);
extern int start_continues[];
extern int field_8009F7C0[];
extern void show_new_power(void);
extern byte field_800B1E20[];
extern byte *field_800A6324;
extern byte *field_800A6328;
extern char field_800A632C[];
extern char field_800A6334[];
extern void draw_ui_text(byte *, int, int, int, byte *);
extern void draw_power_strip(int, int, int);
extern int text_width(signed char *, int);
#define WRITE_NUMBER(buffer) { \
    for (i = 0; i < 5; i++) { \
        int next = value / 10; \
        value %= 10; \
        if ((value == 0) & (next == 0)) break; \
        buffer[4 - i] = value + '0'; \
        value = next; \
    } \
}
extern byte *field_800A1608;
extern byte *field_800A160C;
extern byte field_800AD77C[];
extern byte field_800AD784[];
extern byte field_800B1E68[];
/* Leave leading positions untouched. The text calls skip them. */
#define WRITE_DIGITS(number, digits, skip) { \
    value = (number); \
    for (i = 0; i < 4; ++i) { \
        q = value / 10; \
        value -= q * 10; \
        if (!value && !q) \
            ++(skip); \
        else \
            (digits)[3 - i] = value + '0'; \
        value = q; \
    } \
}

void award_scaled_experience(Controller *c, u16 amount)
{
    int old_tier, new_tier, xp_gain;
    u16 old_total;

    old_tier = evaluate_power_tier(player_experience);
    xp_gain = amount * field_8009F7C0[c->actor->kind] >> 8;
    /* The minimum applies to global XP only. The controller halfword
     * receives the scaled amount without the minimum. */
    if (xp_gain <= 0)
        xp_gain = 1;
    old_total = c->xp_tally;
    player_experience += xp_gain;
    c->xp_tally = old_total + (amount * field_8009F7C0[c->actor->kind] >> 8);
    new_tier = evaluate_power_tier(player_experience);
    /* A full pool issues the word store to guest address 0x680. */
    if (old_tier < new_tier)
        TARGET_AT(int, controller_clone_alloc(0x100, show_new_power), 0x680) = new_tier;
}

void combo_finish(void)
{
    Controller *c;
    Controller *child;
    Actor *actor;
    u16 action;
    int t;

    c = g_current_controller;
    if (c->health != 0) {
        if (c == g_player_controller) {
            pickup_state = 0;
        }
        if (c->combo_hits >= 2 && c != g_player_controller) {
            controller_remove_masked(0x4E, 0xFFFF);
            award_scaled_experience(g_current_controller, g_current_controller->combo_hits * 2);
            if (player_experience < field_800A63FC[stage_id]) {
                child = controller_clone_alloc(0x4E, D_80062908);
                /* The XP popup can take the last free slot. Stock still
                 * publishes the combo hits, then the local XP tally. */
                TARGET_AT(u32, child, 0x718) = g_current_controller->combo_hits;
                TARGET_AT(u32, child, 0x714) = g_current_controller->xp_tally;
            }
        }
        g_current_controller->combo_hits = 0;
        g_current_controller->xp_tally = 0;
        g_current_controller->hit_streak = 0;
        g_current_controller->field6C8 = 0;
        action = g_current_controller->action;
        t = action != 0x700;
        if (t && ((action != 0x701) & (action != 0x30F))) {
            g_current_controller->action = 0;
        }
        g_current_controller->strike_index = 0;
        g_current_controller->actor->flags &= ~0xD0C;
        special_lock = 0;
        actor = g_current_controller->actor;
        if (!(actor->flags & 0x20)) {
            actor->flags |= 0x10;
        }
        g_current_controller->actor->render &= ~0x20;
        g_current_controller->control_flags &= ~0x1E;
    }
}

void hud_show_combo_counters(void)
{
    int skip1 = 0, skip2 = 0;
    int x1 = -80, x2 = -97;
    int i, q, value;
    int y = 60;
    byte *digits1 = field_800AD77C, *digits2 = field_800AD784;

    WRITE_DIGITS(g_current_controller->args[7], digits1, skip1);
    WRITE_DIGITS(g_current_controller->args[6], digits2, skip2);

    /* The two conversion temporaries become the per-row X steps. */
    q = 6;
    value = 6;
    for (i = 0; i < 150; ++i) {
        if (i == 90) q = -8;
        if (i == 94) value = -8;
        x1 += q;
        x2 += value;
        if (x1 > 10) {
            x1 = 10;
            q = 0;
        }
        if (x2 > 17) {
            x2 = 17;
            value = 0;
        }
        draw_ui_text(field_800A1608, x1, y, 1, field_800B1E68);
        draw_ui_text(digits1 + skip1, x1 + 78, y, 1, field_800B1E68);
        draw_ui_text(field_800A160C, x2, y + 10, 1, field_800B1E68);
        draw_ui_text(digits2 + skip2, x2 + 71, y + 10, 1, field_800B1E68);
        controller_wait(1);
    }
    controller_exit_current();
}

/* The entry argument is a one-based tier. The icon strip starts one
 * word later at 800A5FB0 and uses zero-based indexes. */
void show_new_power(void)
{
    int tick;
    for (tick = 0; tick < 80; tick++) {
        draw_ui_texture(field_800B1B28, start_continues[g_current_controller->field680], 0x90, 0x1E, 0);
        controller_wait(1);
    }
    controller_exit_current();
}

/* Format current XP and the stage cap before the tier evaluator can
 * clamp global XP. Both numbers are right-aligned and zero shows as 0. */
void draw_experience_totals(void)
{
    int i;
    int value = player_experience;
    draw_ui_text(field_800A6324, 121, 163, 1, field_800B1E20);
    draw_ui_text(field_800A6328, 121, 173, 1, field_800B1E20);
    for (i = 0; i < 5; ++i) {
        field_800A632C[i] = ' ';
        field_800A6334[i] = ' ';
    }
    field_800A632C[4] = '0';
    field_800A6334[4] = '0';
    WRITE_NUMBER(field_800A632C);
    draw_ui_text((byte *)field_800A632C, 304 - text_width((signed char *)field_800A632C, 1),
                  163, 1, field_800B1E20);
    value = field_800A63FC[stage_id];
    WRITE_NUMBER(field_800A6334);
    draw_ui_text((byte *)field_800A6334, 304 - text_width((signed char *)field_800A6334, 1),
                  173, 1, field_800B1E20);
    draw_power_strip(player_experience, 119, 185);
}

/* Redraw the power strip after evaluating the stage-capped tier. The
 * scrolling offset applies both to the bar width and to the icon positions. */
void draw_power_strip(int xp, int x, int y)
{
    byte color[4][4];
    DrawNode *p;
    int z;
    int w;
    int x0, y0, x1, y1;
    int i;
    int offset;

    field_800C1248 = evaluate_power_tier(xp);
    if (field_800C1248 >= 10) {
        field_800C1248 = 9;
    }
    if (field_802C1BA4 != 0) {
        z = view_focal_length;
        p = (DrawNode *)draw_peek_node();
        p->kind = DRAW_UNTEXTURED_QUAD;
        p->combine = 2;
        p->tiles = 0;
        p->mode = 0x404240;
        color[2][0] = color[3][0] = 0x5A;
        color[2][1] = color[3][1] = 0xAA;
        color[0][0] = color[0][1] = color[0][2] = color[1][0] = color[1][1] = color[1][2] = 0;
        color[2][2] = color[3][2] = 0x82;
        x0 = x - 0xA0;
        y0 = y - 0x78;
        w = field_802C1BA4 - inventory_scroll;
        if (w >= 0xBF) {
            w = 0xBE;
        }
        x1 = x0 + w;
        y1 = y - 0x72;
        PANEL_VERTEX(p, 0, x0, y0, z, color, 0xC0);
        PANEL_VERTEX(p, 1, x1, y0, z, color, 0xC0);
        PANEL_VERTEX(p, 2, x1, y1, z, color, 0xC0);
        PANEL_VERTEX(p, 3, x0, y1, z, color, 0xC0);
        draw_submit_by_texture(0);
    }
    for (i = 0; i < field_800C1248; i++) {
        offset = inventory_scroll - 0x78;
        draw_ui_texture(field_800B1B28, field_800A5FB0[i], (i << 5) - offset, 0xC4, 0);
    }
}
