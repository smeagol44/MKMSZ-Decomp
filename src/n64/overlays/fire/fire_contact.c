#include "action_calls.h"
#include "damage.h"
#include "trigger_switch.h"

extern int actor_bottom_fixed(Actor *), actor_top_fixed(Actor *);
extern byte field_802F18C0[];
extern short field_802F18C2, field_802F18CE, field_802F16E4[][3];
extern short fire_802F18C4, fire_802F18C6[4];
extern int random_uniform(unsigned int);
extern void reaction_knockdown(void), reaction_thaw(void), pickup_action(void);
extern void func_800627B0(int, int, int, int, int);
extern void func_80064C18(int, int, int);
extern Trigger *scene_trigger;

/* Individual volatile words reproduce the separate stack stores and
 * reloads. Shift to whole units after both fixed-point bounds calls. */
#define ACTOR_BOX(a) do { \
    box_left = (a)->x - 0x1800; \
    box_right = (a)->x + 0x1800; \
    box_top = actor_top_fixed(a) - (a)->fieldD8 * 512; \
    box_bottom = actor_bottom_fixed(a) - (a)->fieldD8 * 512; \
    box_left >>= 8; \
    box_right >>= 8; \
    box_top >>= 8; \
    bottom = box_bottom; \
    enabled = *(short *)field_802F18C0; \
    box_bottom = bottom >> 8; \
} while (0)

#define CENTER scene_trigger[field_802F16E4[field_802F18CE][1]]
#define CENTER_BOX() do { \
    zone_left = CENTER.x - 128; \
    zone_right = CENTER.x + 128; \
    zone_top = CENTER.y - 192; \
    zone_bottom = CENTER.y + 192; \
} while (0)

#define JET(i) scene_trigger[fire_802F18C6[i]]
#define JET_BOX(i) do { \
    zone_left = JET(i).x - 40; \
    zone_right = JET(i).x + 40; \
    zone_top = JET(i).y - 192; \
    zone_bottom = JET(i).y; \
} while (0)

#define TOUCHING(c) (box_right >= zone_left && box_left <= zone_right && \
                     box_bottom >= zone_top && box_top <= zone_bottom && (c)->field654)
#define BURST(n) func_800627B0((box_left + 16) * 256, (box_right - 16) * 256, \
                               (box_top + 16) * 256, (box_bottom - 16) * 256, n)
#define PLAYER_BURST(n) do { \
    BURST(n); \
    func_80064C18(0x146 + random_uniform(3), 0, 64); \
} while (0)
#define PLAYER_EXIT() do { \
    install_action(g_player_controller, g_player_controller->field6B2 ? reaction_knockdown : pickup_action); \
    controller_wait(1000); \
} while (0)
#define PLAYER_JET(i) do { \
    if (field_802F18C2 & (1 << (i))) { \
        JET_BOX(i); \
        if (TOUCHING(g_player_controller)) { \
            if (!(++hits & 7)) \
                PLAYER_BURST(4); \
            if ((u16)controller_apply_damage(g_player_controller, &jetDamage) == fatal) \
                PLAYER_EXIT(); \
        } \
    } \
} while (0)

void fire_scan_player_jets(void)
{
    volatile int box_left, box_right, box_top, box_bottom;
    volatile int zone_left, zone_right, zone_top, zone_bottom;
    volatile int unused38;
    int enabled, bottom, left, right, top, bottomEdge;
    u16 centerDamage, jetDamage;

    /* First hit increments incoming s0. Preserve it across all waits. */
    register unsigned hits __asm__("$16");
    register int fatal __asm__("$17") = 0x8000;

    /* 8002E1FC may change either value. Never reset per iteration. */
    centerDamage = 14;
    jetDamage = 3;
    for (;;) {
        __asm__("" : "=r"(hits));
        ACTOR_BOX(player_actor);
        if (enabled) {
            CENTER_BOX();
            if (TOUCHING(g_player_controller)) {
                if ((u16)controller_apply_damage(g_player_controller, &centerDamage) == fatal) {
                    PLAYER_EXIT();
                } else {
                    controller_wait(8);
                    left = box_left;
                    right = box_right;
                    top = box_top;
                    bottomEdge = box_bottom;
                    func_800627B0((left + 16) * 256, (right - 16) * 256,
                                  (top + 16) * 256, (bottomEdge - 16) * 256, 12);
                    func_80064C18(0x146 + random_uniform(3), 0, 64);
                }
                controller_wait(10);
            }
        }
        if (fire_802F18C4 && field_802F18C2) {
            PLAYER_JET(0);
            PLAYER_JET(1);
            PLAYER_JET(2);
        }
        __asm__("" : : "r"(hits));
        controller_wait(2);
    }
}

#define OTHER_JET(i) do { \
    if (field_802F18C2 & (1 << (i))) { \
        JET_BOX(i); \
        if (TOUCHING(other)) { \
            if (!(++hits & 7)) \
                BURST(amount); \
            if (other->action == 0x610) \
                actor_install_reaction((int)reaction_thaw, other); \
            controller_apply_damage(other, &jetDamage); \
        } \
    } \
} while (0)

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
                    func_800627B0((left + 16) * 256, (right - 16) * 256,
                                  (top + 16) * 256, (bottomEdge - 16) * 256, 12);
                    controller_wait(160);
                }
            }
            if (fire_802F18C4 && field_802F18C2) {
                OTHER_JET(0);
                OTHER_JET(1);
                OTHER_JET(2);
            }
        }
        __asm__("" : : "r"(hits));
        controller_wait(2);
    }
}
