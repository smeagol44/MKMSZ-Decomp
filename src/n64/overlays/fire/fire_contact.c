#include "action_calls.h"
#include "damage.h"
#include "trigger_switch.h"
#include "fire.h"

extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern int random_uniform(unsigned int);
extern void reaction_knockdown(void), reaction_thaw(void), pickup_action(void);
extern void effect_burst_pair_in_box(int, int, int, int, int);
extern void sfx_play_panned(int, int, int);
extern Trigger *scene_trigger;

/* Individual volatile words reproduce the separate stack stores and
 * reloads. Shift to whole units after both fixed-point bounds calls. */
#define ACTOR_BOX(a) { \
    box_left = (a)->x - 0x1800; \
    box_right = (a)->x + 0x1800; \
    box_top = actor_top_fixed(a) - (a)->body_height * 512; \
    box_bottom = actor_bottom_fixed(a) - (a)->body_height * 512; \
    box_left >>= 8; \
    box_right >>= 8; \
    box_top >>= 8; \
    bottom = box_bottom; \
    enabled = fire_flame_cycle_enabled; \
    box_bottom = bottom >> 8; \
}

#define CENTER scene_trigger[fire_flame_rows[fire_flame_row][1]]
#define CENTER_BOX() { \
    zone_left = CENTER.x - 128; \
    zone_right = CENTER.x + 128; \
    zone_top = CENTER.y - 192; \
    zone_bottom = CENTER.y + 192; \
}

#define JET(i) scene_trigger[fire_jet_triggers[i]]
#define JET_BOX(i) { \
    zone_left = JET(i).x - 40; \
    zone_right = JET(i).x + 40; \
    zone_top = JET(i).y - 192; \
    zone_bottom = JET(i).y; \
}

#define TOUCHING(c) (box_right >= zone_left && box_left <= zone_right && \
                     box_bottom >= zone_top && box_top <= zone_bottom && (c)->health)
#define BURST(n) effect_burst_pair_in_box((box_left + 16) * 256, (box_right - 16) * 256, \
                               (box_top + 16) * 256, (box_bottom - 16) * 256, n)
#define PLAYER_BURST(n) { \
    BURST(n); \
    sfx_play_panned(0x146 + random_uniform(3), 0, 64); \
}
#define PLAYER_EXIT() { \
    install_action(g_player_controller, g_player_controller->airborne_ticks ? reaction_knockdown : pickup_action); \
    controller_wait(1000); \
}
#define PLAYER_JET(i) { \
    if (fire_active_jets & (1 << (i))) { \
        JET_BOX(i); \
        if (TOUCHING(g_player_controller)) { \
            if (!(++hits & 7)) \
                PLAYER_BURST(4); \
            if ((u16)controller_apply_damage(g_player_controller, &jetDamage) == 0x8000) \
                PLAYER_EXIT(); \
        } \
    } \
}

void fire_scan_player_jets(void)
{
    volatile int box_left, box_right, box_top, box_bottom;
    volatile int zone_left, zone_right, zone_top, zone_bottom;
    volatile int unused38;
    int enabled, bottom, left, right, top, bottomEdge;
    u16 centerDamage, jetDamage;

    /* First hit increments incoming s0. Preserve it across all waits. */
    register unsigned hits __asm__("$16");

    /* 8002E1FC may change either value. Never reset per iteration. */
    centerDamage = 14;
    jetDamage = 3;
    for (;;) {
        __asm__("" : "=r"(hits));
        ACTOR_BOX(player_actor);
        if (enabled) {
            CENTER_BOX();
            if (TOUCHING(g_player_controller)) {
                if ((u16)controller_apply_damage(g_player_controller, &centerDamage) == 0x8000) {
                    PLAYER_EXIT();
                } else {
                    controller_wait(8);
                    left = box_left;
                    right = box_right;
                    top = box_top;
                    bottomEdge = box_bottom;
                    effect_burst_pair_in_box((left + 16) * 256, (right - 16) * 256,
                                  (top + 16) * 256, (bottomEdge - 16) * 256, 12);
                    sfx_play_panned(0x146 + random_uniform(3), 0, 64);
                }
                controller_wait(10);
            }
        }
        if (fire_jet_count && fire_active_jets) {
            PLAYER_JET(0);
            PLAYER_JET(1);
            PLAYER_JET(2);
        }
        __asm__("" : : "r"(hits));
        controller_wait(2);
    }
}

#define OTHER_JET(i) { \
    if (fire_active_jets & (1 << (i))) { \
        JET_BOX(i); \
        if (TOUCHING(other)) { \
            if (!(++hits & 7)) \
                BURST(amount); \
            if (other->action == 0x610) \
                actor_install_reaction((int)reaction_thaw, other); \
            controller_apply_damage(other, &jetDamage); \
        } \
    } \
}

void fire_scan_opponent_jets(void)
{
    volatile int box_left, box_right, box_top, box_bottom;
    volatile int zone_left, zone_right, zone_top, zone_bottom;
    volatile int unused38;
    int enabled, bottom, left, right, top, bottomEdge;
    u16 centerDamage, jetDamage;

    Controller *other;
    /* The second process uses s1. The lookup leaves it intact. */
    register unsigned hits __asm__("$17");
    register int amount __asm__("$18") = 4;

    centerDamage = 36;
    jetDamage = 2;
    for (;;) {
        other = controller_find_masked(2, 0xFFFF);
        __asm__("" : "=r"(hits));
        if (other) {
            ACTOR_BOX(other->actor);
            if (enabled) {
                CENTER_BOX();
                if (TOUCHING(other)) {
                    controller_apply_damage(other, &centerDamage);
                    controller_wait(8);
                    left = box_left;
                    right = box_right;
                    top = box_top;
                    bottomEdge = box_bottom;
                    effect_burst_pair_in_box((left + 16) * 256, (right - 16) * 256,
                                  (top + 16) * 256, (bottomEdge - 16) * 256, 12);
                    controller_wait(160);
                }
            }
            if (fire_jet_count && fire_active_jets) {
                OTHER_JET(0);
                OTHER_JET(1);
                OTHER_JET(2);
            }
        }
        __asm__("" : : "r"(hits));
        controller_wait(2);
    }
}
