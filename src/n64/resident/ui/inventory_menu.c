#include "action_calls.h"
#include "pad_accessory.h"
#include "inventory.h"
#include "target_access.h"

extern volatile u16 player_buttons[];
extern u16 items_to_consume;
extern short field_800A5FA2, inventory_scroll_target, field_800BF30A, inventory_scroll, game_mode;
extern short g_stage_selector;
extern int stage_id, field_800C1248;
extern short field_800A6CC4[], field_800A6CDC[], pickup_full_sounds[];
extern int field_801AE438, field_801AF414, field_800C2844;
extern int field_800A6034[];
extern int (*field_800A6268[])(void);
extern void pad_cancel_pulses(void), controller_isolate(void), controller_rejoin(void);
extern void wess_play_event(int);
extern int inventory_select_next(int *, int *), inventory_select_previous(int *, int *);
extern void draw_inventory_row_blue(int), draw_inventory_row_green(int), draw_power_selection(int);
extern void draw_inventory_panel(int, int, int);
extern void expire_eye(void), expire_formula_on_zero_health(void), expire_shield(void);
extern void expire_strength_urn(void);

#define PAD player_buttons[0]
#define SWAP(a, b) { int old = (a); (a) = (b); (b) = old; }

enum {
    PAD_ITEM_PICK = 0x0001, PAD_ITEM_USE = 0x0002, PAD_VIEW = 0x0004, PAD_CLOSE = 0x0100,
    PAD_UP = 0x1000, PAD_RIGHT = 0x2000, PAD_DOWN = 0x4000, PAD_LEFT = 0x8000
};
enum { CURSOR_MOVED = 0x8000, POWER_ROWS = 6, POWER_ROW_STEP = 0x20 };

/* The mask table allows only herbs with a potion, in either order, and the
 * caller puts herbs first. Stock leaves the second ID in a register that
 * nothing reads and a label before this result, so a test of the second ID
 * with one result on both sides is inferred. */
static __inline__ int combine_items(int first, int second)
{
    if (first == ITEM_HERBS) {
        if (second == ITEM_POTION) return ITEM_HEALER;
        return ITEM_HEALER;
    }
    return first;
}

/* Pause play and run the inventory. The panel shows either the items, with
 * a second cursor while two are being combined, or the list of powers. */
void inventory_menu_process(void)
{
    int slot, row, second_slot, second_row;
    int show_powers, power, power_row, previous, picked;
    Actor *saved, **list;

    show_powers = 0;
    previous = -1;
    power = 0;
    power_row = 0;
    row = 0;
    second_row = 0;
    slot = 0;
    second_slot = 0;
    pad_cancel_pulses();
    picked = INVENTORY_EMPTY;
    pad_probe_accessory();
    if (stage_id == 9 && g_stage_selector >= 8) {
        field_801AE438 = field_800A6CC4[10];
        field_801AF414 = field_800A6CDC[10];
        field_800C2844 = pickup_full_sounds[10];
    } else {
        field_801AE438 = field_800A6CC4[stage_id];
        field_801AF414 = field_800A6CDC[stage_id];
        field_800C2844 = pickup_full_sounds[stage_id];
    }
    controller_isolate();
    list = &active_actors;
    saved = *list;
    game_mode = 0x16;
    field_800BF30A = 0;
    inventory_scroll = 0;
    inventory_scroll_target = 0;
    *list = 0;
    field_800A5FA2 = 1;
    if (inventory_item_count() > 0) inventory_find_first(&slot);
    if (inventory_item_count() == 0 && field_800C1248 > 0) show_powers = 1;
    do {
        if (!show_powers) {
            if (inventory_item_count() > 0) {
                draw_inventory_row_blue(row);
                if (picked != INVENTORY_EMPTY) draw_inventory_row_green(second_row);
            }
        } else {
            draw_power_selection(power_row);
        }
        if (inventory_scroll != inventory_scroll_target) {
            if (inventory_scroll > inventory_scroll_target) inventory_scroll -= 4;
            else inventory_scroll += 4;
        }
        if (previous != PAD) {
            if (inventory_item_count() > 0 && !show_powers) {
                if (PAD & PAD_UP) {
                    if (picked == INVENTORY_EMPTY) {
                        if (inventory_select_previous(&slot, &row) == CURSOR_MOVED) {
                            field_800BF30A = 2;
                            wess_play_event(field_801AE438);
                        }
                    } else {
                        if (inventory_select_previous(&second_slot, &second_row) == CURSOR_MOVED) {
                            field_800BF30A = 1;
                            wess_play_event(field_801AE438);
                        }
                    }
                }
                if (PAD & PAD_DOWN) {
                    if (picked == INVENTORY_EMPTY) {
                        if (inventory_select_next(&slot, &row) == CURSOR_MOVED) {
                            field_800BF30A = 1;
                            wess_play_event(field_801AE438);
                        }
                    } else {
                        if (inventory_select_next(&second_slot, &second_row) == CURSOR_MOVED) {
                            field_800BF30A = 1;
                            wess_play_event(field_801AE438);
                        }
                    }
                }
                if (PAD & PAD_ITEM_PICK) {
                    if (picked == INVENTORY_EMPTY) {
                        picked = g_live_inventory[slot];
                        second_slot = slot;
                        second_row = row;
                        wess_play_event(field_801AF414);
                    } else {
                        int second = g_live_inventory[second_slot];
                        int first = picked;
                        if (field_800A6034[picked] >> TARGET_SHIFT_COUNT(second) & 1) {
                            if (second == ITEM_HERBS) {
                                SWAP(second, first)
                                SWAP(second_slot, slot)
                                SWAP(second_row, row)
                            }
                            first = combine_items(first, second);
                            if (row > second_row) {
                                g_live_inventory[slot] = INVENTORY_EMPTY;
                                slot = second_slot;
                                row = second_row;
                                g_live_inventory[slot] = first;
                                wess_play_event(field_801AF414);
                            } else {
                                g_live_inventory[second_slot] = INVENTORY_EMPTY;
                                g_live_inventory[slot] = first;
                                wess_play_event(field_801AF414);
                            }
                        } else {
                            wess_play_event(field_800C2844);
                        }
                        picked = INVENTORY_EMPTY;
                    }
                }
                if (PAD & PAD_ITEM_USE) {
                    if (picked == INVENTORY_EMPTY && field_800A6268[g_live_inventory[slot]]()) {
                        g_live_inventory[slot] = INVENTORY_EMPTY;
                        wess_play_event(field_801AF414);
                        if (row) inventory_select_previous(&slot, &row);
                        else if (inventory_item_count() > 0) inventory_find_first(&slot);
                        else if (field_800C1248 > 0) show_powers = 1;
                    }
                }
            }
            if (show_powers == 1) {
                picked = INVENTORY_EMPTY;
                if (inventory_scroll == inventory_scroll_target) {
                    if (PAD & PAD_RIGHT) {
                        if (power < field_800C1248 - 1) {
                            power++;
                            power_row++;
                            if (power_row >= POWER_ROWS) {
                                power_row = POWER_ROWS - 1;
                                inventory_scroll_target += POWER_ROW_STEP;
                            }
                            wess_play_event(field_801AE438);
                        }
                    }
                    if (PAD & PAD_LEFT) {
                        if (power > 0) {
                            power--;
                            power_row--;
                            if (power_row < 0) {
                                power_row = 0;
                                inventory_scroll_target -= POWER_ROW_STEP;
                            }
                            wess_play_event(field_801AE438);
                        }
                    }
                }
            }
            if (field_800C1248 > 0 && inventory_item_count() > 0 && PAD & PAD_VIEW) show_powers ^= 1;
        }
        previous = PAD;
        if (picked == INVENTORY_EMPTY) draw_inventory_panel(slot, power, show_powers);
        else draw_inventory_panel(second_slot, power, show_powers);
        controller_wait(1);
    } while (!(PAD & PAD_CLOSE) || previous & PAD_CLOSE);
    pad_probe_accessory();
    game_mode = 2;
    active_actors = saved;
    controller_rejoin();
    if (items_to_consume & ITEM_USE_EYE) {
        controller_clone_alloc(0x100, expire_eye);
        items_to_consume &= ~ITEM_USE_EYE;
    }
    if (items_to_consume & ITEM_USE_FORMULA) {
        controller_clone_alloc(0x100, expire_formula_on_zero_health);
        items_to_consume &= ~ITEM_USE_FORMULA;
    }
    if (items_to_consume & ITEM_USE_SHIELD) {
        controller_clone_alloc(0x100, expire_shield);
        items_to_consume &= ~ITEM_USE_SHIELD;
    }
    if (items_to_consume & ITEM_USE_STRENGTH) {
        controller_clone_alloc(0x100, expire_strength_urn);
        items_to_consume &= ~ITEM_USE_STRENGTH;
    }
    controller_exit_current();
}
