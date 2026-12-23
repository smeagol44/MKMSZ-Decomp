/* Delta VII production probe: the resident inventory and XP tier units.
 *
 * Compiled with host compilers exactly as they are in src/:
 *   src/n64/resident/inventory/inventory.c          five functions
 *   src/n64/resident/inventory/segment_wp_80074fbc.c evaluate_power_tier
 * and checked against independent oracles in tools/delta7_oracles.py, which
 * follow the recorded contracts (config/contracts/pickups.tsv, the inventory
 * sanitizer comment, and the Wiki XP thresholds used by
 * tools/traces/inventory/trace_inventory_use.py), not the C bodies.
 *
 * The harness owns every external the units name. The stage cap table is a
 * synthetic set of values chosen for edges, not the ROM table at 800A63FC.
 * Nothing in src/ or any N64 build changes, and this says nothing about the
 * N64 build itself.
 */
#include "emit.h"

enum { SLOTS = 10, EMPTY = -1 };
int g_live_inventory[SLOTS];
int g_default_inventory_template[SLOTS];
short field_800A63FC[10];
int player_experience;
int field_802C1BA4;
unsigned int stage_id;

int inventory_item_count(void);
void inventory_find_first(int *slot);
int inventory_insert(int item);
void stock_inventory_sanitizer(void);
void stock_default_inventory_loader(void);
int evaluate_power_tier(int xp);

/* Occupied slots hold distinct non-sentinel words, including 0 and other
 * negative values, so only the -1 sentinel can read as empty. */
static int fill_word(int slot) { static const int w[SLOTS] = {0, 7, -2, 46, 11, 0x7FFFFFFF, 12, (int)0x80000000u, 35, 1}; return w[slot]; }

static void load_mask(unsigned mask)
{
    for (int i = 0; i < SLOTS; i++)
        g_live_inventory[i] = (mask >> i) & 1 ? fill_word(i) : EMPTY;
}

static void print_inventory(void)
{
    for (int i = 0; i < SLOTS; i++) { out_sp(); out_i64(g_live_inventory[i]); }
}

static int d6_main(void)
{
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();

    /* Count and first occupied slot over every occupancy mask. */
    for (unsigned mask = 0; mask < 1024; mask++) {
        int first = 99;
        load_mask(mask);
        int count = inventory_item_count();
        inventory_find_first(&first);
        out_s("inv mask "); out_u64(mask); out_sp(); out_i64(count); out_sp(); out_i64(first); out_nl();
    }

    /* Insertion into every eighth mask and the full inventory. */
    for (unsigned mask = 0; mask < 1024; mask += 8) {
        unsigned m = mask == 1016 ? 1023 : mask;
        load_mask(m);
        int r = inventory_insert(23);
        out_s("inv insert "); out_u64(m); out_sp(); out_i64(r); print_inventory(); out_nl();
    }

    /* Sanitizer over item words around both removal rules. */
    static const int items[] = {-1, 0, 1, 10, 11, 12, 13, 14, 25, 35, 45, 46, 47, 48, 100, 0x7FFFFFFF,
                                (int)0x80000000u, -2, -13, 2, 3, 4, 5, 6, 30, 31, 32, 33, 34, 36};
    for (unsigned base = 0; base < sizeof items / sizeof items[0]; base += SLOTS) {
        for (int i = 0; i < SLOTS; i++) g_live_inventory[i] = items[base + (unsigned)i];
        stock_inventory_sanitizer();
        out_s("inv sanitize "); out_u64(base); print_inventory(); out_nl();
    }

    /* The default loader copies all ten template words. */
    for (int i = 0; i < SLOTS; i++) { g_default_inventory_template[i] = i % 3 ? i * 5 - 7 : EMPTY; g_live_inventory[i] = 1000 + i; }
    stock_default_inventory_loader();
    out_s("inv default"); print_inventory(); out_nl();

    /* XP tiers: synthetic caps, every Wiki threshold edge, and the
     * argument-versus-global rule. */
    static const short caps[10] = {85, 3350, 0, 257, 7354, 32767, 258, 1, 5911, 20000};
    for (int i = 0; i < 10; i++) field_800A63FC[i] = caps[i];
    static const int edges[] = {0, 1, 84, 85, 86, 257, 258, 833, 834, 1409, 1410, 2322, 2323, 3314, 3315,
                                3350, 4502, 4503, 5910, 5911, 7353, 7354, 7355, 20000, 32767, 200000};
    static const unsigned stages[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0xFFFFFFFFu};
    for (unsigned s = 0; s < sizeof stages / sizeof stages[0]; s++) {
        for (unsigned e = 0; e < sizeof edges / sizeof edges[0]; e++) {
            stage_id = stages[s];
            player_experience = edges[e];
            int tier = evaluate_power_tier(edges[e]);
            out_s("xp tier "); out_u64(stages[s]); out_sp(); out_i64(edges[e]); out_sp(); out_i64(tier);
            out_sp(); out_i64(player_experience); out_nl();
        }
    }
    /* The argument and the global differ. */
    static const int pairs[][2] = {{85, 0}, {0, 85}, {7354, 100}, {100, 7354}, {3350, 20000}, {20000, 3349}};
    for (unsigned s = 0; s < 3; s++) {
        for (unsigned p = 0; p < sizeof pairs / sizeof pairs[0]; p++) {
            stage_id = stages[s == 2 ? 10 : s];
            player_experience = pairs[p][1];
            int tier = evaluate_power_tier(pairs[p][0]);
            out_s("xp pair "); out_u64(stage_id); out_sp(); out_i64(pairs[p][0]); out_sp(); out_i64(pairs[p][1]);
            out_sp(); out_i64(tier); out_sp(); out_i64(player_experience); out_nl();
        }
    }
    return 0;
}
