enum { EMPTY = -1, SLOTS = 10 };
extern int g_live_inventory[SLOTS];
extern int g_default_inventory_template[SLOTS];

int inventory_item_count(void)
{
    int count = 0;
    int i;
    for (i = 0; i < SLOTS; i++) {
        if (g_live_inventory[i] != EMPTY)
            count++;
    }
    return count;
}

/* Leave the output untouched if every slot is empty. */
void inventory_find_first(int *index)
{
    int i = 0;
    if (g_live_inventory[0] != EMPTY) {
        *index = 0;
        return;
    }
next:
    if (++i < SLOTS) {
        if (g_live_inventory[i] == EMPTY)
            goto next;
        *index = i;
    }
}

int inventory_insert(int item)
{
    int inserted = 0;
    int i;
    for (i = 0; i < SLOTS; i++) {
        if (g_live_inventory[i] == EMPTY) {
            g_live_inventory[i] = item;
            inserted = 1;
            break;
        }
    }
    return inserted;
}

void stock_inventory_sanitizer(void)
{
    int i;
    for (i = 0; i < SLOTS; i++) {
        int item = g_live_inventory[i];
        if ((unsigned)(item - 13u) < 34) goto remove;
        if (item != 11) continue;
remove:
        g_live_inventory[i] = EMPTY;
    }
}

void stock_default_inventory_loader(void)
{
    int i;
    for (i = 0; i < SLOTS; i++)
        g_live_inventory[i] = g_default_inventory_template[i];
}
