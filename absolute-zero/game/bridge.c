/* Typed call boundaries for production C. No N64 structs are cast onto
 * host memory. Locals contain precisely the inputs read on these paths.
 * Like the scene decoder this is owned by the single simulation thread. */
#include "guest.h"
#include "scene_trigger.h"

typedef uint8_t byte;
typedef uint16_t u16;
typedef Word u32;
typedef struct {
    u32 y, x;
} ContactPointYX;
typedef struct {
    struct {
        struct {
            short width, height;
        } pair;
    } size;
    short dx, dy;
} Bounds;
typedef struct {
    int x, y;
    Bounds *bounds;
    u32 saved_velocity_x, velocity_x, acceleration_y, velocity_y, flags;
    u16 kind;
} Actor;
typedef struct {
    Actor *actor;
    u16 animation_period, timer, action, trait_flags, health;
} Controller;

#define ANIMATION_PERIOD(c) ((c)->animation_period)
enum {
    ANIMATION_LONG_PERIOD = 0xfff,
    STRIKE_INSET_X = 1,
    ACTION_HELD = 0x504,
    PLAYER_FORMULA = 0x2000,
    PLAYER_SHIELD = 0x4000,
    DAMAGE_HP_REMAINING = 0x4000,
    DAMAGE_HP_DEPLETED = 0x8000
};
static short field_802E823A, field_800B7574, field_800B7576, field_800A63FC[10];
static int field_800C11A4, player_experience, field_802C1BA4, stage_id, D_8009F740;
static u16 field_800C0938;
static byte scene_block_active[6];
static Controller *g_player_controller, *g_current_controller;
static Actor *player_actor;
static Trigger scene_trigger[14];

#include "stage_bodies.inc"

#define BIND(name, address) id_##name,
enum {
#include "stage_ids.inc"
    id_count
};
#undef BIND
#define BIND(name, address) address,
static const Word entries[] = {
#include "stage_ids.inc"
};
#undef BIND

typedef char check_projection_hooks[id_count + BRIDGE_HOOK < EXTENSION_HOOK ? 1 : -1];
/* state.entries records each binding as 1u << id. */
typedef char check_projection_mask[id_count <= 32 ? 1 : -1];

void bridge_bind(Machine *s)
{
    for (unsigned i = 0; i < id_count; i++)
        s->hooks[(entries[i] - 0x80000000u) / 4] = (byte)(BRIDGE_HOOK + i);
}

Word bridge_entry(unsigned index)
{
    return index < id_count ? entries[index] : 0;
}

/* The trigger and boss projections belong to the Temple overlay, whose
 * addresses other overlays reuse for unrelated code. */
bool bridge_claims(unsigned hook, unsigned bank)
{
    return hook >= BRIDGE_HOOK && hook - BRIDGE_HOOK < id_count &&
           (!bank || hook - BRIDGE_HOOK < id_temple_player_overlaps_trigger || bank == TEMPLE_BANK);
}

static void read_bounds(Machine *s, Word a, Actor *actor, Bounds *bounds)
{
    Word b = word_at(s, a + 0x7c);
    actor->x = (Signed)word_at(s, a + 0x2c);
    actor->y = (Signed)word_at(s, a + 0x30);
    actor->bounds = bounds;
    bounds->dx = (int16_t)half_at(s, b + 12);
    bounds->dy = (int16_t)half_at(s, b + 14);
    bounds->size.pair.width = (int16_t)half_at(s, b + 4);
    bounds->size.pair.height = (int16_t)half_at(s, b + 6);
}

bool bridge_call(Machine *s, unsigned id)
{
    Word *r = s->cpu.r, a = r[4], b = r[5];
    Actor actor = {0};
    Bounds bounds;
    Controller controller = {0};
    if (id >= id_temple_player_overlaps_trigger && (s->bank != TEMPLE_BANK || word_at(s, 0x8009a910)))
        return false;
    if (id <= id_random_spread) {
        field_802E823A = (short)half_at(s, 0x802e823a);
        field_800B7574 = (short)half_at(s, 0x800b7574);
        field_800B7576 = (short)half_at(s, 0x800b7576);
        field_800C11A4 = (Signed)word_at(s, 0x800c11a4);
        switch (id) {
        case id_random_seed:
            random_seed((short)a, (short)b);
            break;
        case id_random_step:
            r[2] = random_step();
            break;
        case id_random_word:
            r[2] = random_word();
            break;
        case id_random_uniform:
            r[2] = random_uniform(a);
            break;
        case id_random_spread:
            r[2] = random_spread((int)a);
            break;
        }
        put16(s, 0x802e823a, field_802E823A);
        put16(s, 0x800b7574, field_800B7574);
        put16(s, 0x800b7576, field_800B7576);
        put32(s, 0x800c11a4, field_800C11A4);
    } else if (id >= id_actor_top_pixels && id <= id_actor_right_fixed) {
        read_bounds(s, a, &actor, &bounds);
        switch (id) {
#define BOUND(name)                                                                                          \
    case id_##name:                                                                                          \
        r[2] = name(&actor);                                                                                 \
        break
            BOUND(actor_top_pixels);
            BOUND(actor_bottom_pixels);
            BOUND(actor_left_pixels);
            BOUND(actor_right_pixels);
            BOUND(actor_top_fixed);
            BOUND(actor_bottom_fixed);
            BOUND(actor_left_fixed);
            BOUND(actor_right_fixed);
#undef BOUND
        }
    } else
        switch (id) {
        case id_actor_clear_motion:
        case id_player_set_horizontal_velocity:
            if (id == id_actor_clear_motion) {
                actor_clear_motion(&actor);
                put32(s, a + 0x10, actor.acceleration_y);
                put32(s, a + 0x18, actor.velocity_y);
            } else
                player_set_horizontal_velocity((byte *)&actor, b);
            put32(s, a + 0x14, actor.velocity_x);
            put32(s, a + 0x58, actor.saved_velocity_x);
            break;
        case id_animation_rate_init: {
            Word current = word_at(s, 0x802ece20);
            g_current_controller = &controller;
            animation_rate_init((u16)a);
            g_current_controller = NULL;
            put16(s, current + 0x6a6, controller.animation_period);
            put16(s, current + 0x6a8, controller.timer);
            break;
        }
        case id_contact_inset_horizontal: {
            if (a == b) return false;
            ContactPointYX left = {0, word_at(s, a + 4)}, right = {0, word_at(s, b + 4)};
            contact_inset_horizontal(&left, &right, (short)r[6], r[7]);
            put32(s, a + 4, left.x);
            put32(s, b + 4, right.x);
            break;
        }
        case id_strike_test_action_block:
        case id_controller_apply_damage: {
            g_player_controller = a == word_at(s, 0x802c1ac0) ? &controller : NULL;
            controller.action = (u16)half_at(s, a + 0x6aa);
            if (id == id_controller_apply_damage) {
                Word owner = word_at(s, a + 0x6e0);
                actor.flags = word_at(s, owner + 0x64);
                actor.kind = (u16)half_at(s, owner + 0x78);
                controller.actor = &actor;
                controller.health = (u16)half_at(s, a + 0x654);
                controller.trait_flags = (u16)half_at(s, a + 0x6bc);
                D_8009F740 = (Signed)word_at(s, 0x8009f740);
                u16 damage = (u16)half_at(s, b);
                r[2] = controller_apply_damage(&controller, &damage);
                put16(s, b, damage);
                put16(s, a + 0x654, controller.health);
            } else {
                field_800C0938 = (u16)half_at(s, 0x800c0938);
                short variant;
                r[2] = strike_test_action_block(&controller, &variant, (u16)r[6]);
                put16(s, b, variant);
            }
            g_player_controller = NULL;
            break;
        }
        case id_evaluate_power_tier:
            stage_id = (Signed)word_at(s, 0x8009a910);
            if (stage_id != 0 || a > 65535) return false;
            field_800A63FC[0] = (short)half_at(s, 0x800a63fc);
            player_experience = (Signed)word_at(s, 0x8011200c);
            r[2] = evaluate_power_tier((Signed)a);
            put32(s, 0x8011200c, player_experience);
            put32(s, 0x802c1ba4, field_802C1BA4);
            stage_of(s)->host.state.tier = (int)r[2];
            break;
        case id_temple_player_overlaps_trigger:
        case id_temple_player_overlaps_trigger_13: {
            unsigned index = id == id_temple_player_overlaps_trigger_13 ? 13 : a;
            if (index >= 14) return false;
            Word t = word_at(s, 0x801114f4) + 60 * index;
            scene_trigger[index] = (Trigger){.x = (Signed)word_at(s, t),
                                             .y = (Signed)word_at(s, t + 4),
                                             .width = (Signed)word_at(s, t + 12),
                                             .height = (Signed)word_at(s, t + 16),
                                             .active = (Signed)word_at(s, t + 20)};
            read_bounds(s, word_at(s, 0x802e73dc), &actor, &bounds);
            player_actor = &actor;
            r[2] = id == id_temple_player_overlaps_trigger_13 ? temple_player_overlaps_trigger_13()
                                                              : temple_player_overlaps_trigger((int)a);
            player_actor = NULL;
            break;
        }
        case id_temple_end_boss_defeat:
            temple_end_boss_defeat();
            put8(s, 0x800c245d, scene_block_active[5]);
            break;
        default:
            return false;
        }
    ++stage_of(s)->host.state.projected;
    stage_of(s)->host.state.entries |= 1u << id;
    return true;
}
