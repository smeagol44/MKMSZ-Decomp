/* Delta VII layout probe: inventory selection, a "layout-only" unit.
 *
 * src/n64/resident/inventory/inventory_selection.c uses no Actor or
 * Controller field. It includes actors.h, whose size assertions are written
 * for the 32-bit target, so every 64-bit host rejects it before code
 * generation. The runner records that rejection and its cause at 64 bits,
 * and runs the unmodified unit wherever pointers are 32 bits wide.
 *
 * The oracle follows the recorded contract in config/contracts/pickups.tsv:
 * the cursor moves to the next (previous) occupied physical slot and the
 * visible row by one, returning 0x8000, or stays and returns 0x4000.
 */
#include "emit.h"

enum { SLOTS = 10, EMPTY = -1 };
int g_live_inventory[SLOTS];

int inventory_select_next(int *slot, int *visible_row);
int inventory_select_previous(int *slot, int *visible_row);

static int d6_main(void)
{
    out_s("pointer_bits "); out_u64(sizeof(void *) * 8); out_nl();
    for (unsigned mask = 0; mask < 1024; mask++) {
        for (int i = 0; i < SLOTS; i++) g_live_inventory[i] = (mask >> i) & 1 ? i * 3 : EMPTY;
        for (int dir = 0; dir < 2; dir++) {
            out_s(dir ? "sel prev " : "sel next "); out_u64(mask);
            for (int start = 0; start < SLOTS; start++) {
                int slot = start, row = 5;
                int r = dir ? inventory_select_previous(&slot, &row) : inventory_select_next(&slot, &row);
                out_sp(); out_hex((uint64_t)(unsigned)r, 4); out_c(':'); out_i64(slot); out_c(':'); out_i64(row);
            }
            out_nl();
        }
    }
    return 0;
}
