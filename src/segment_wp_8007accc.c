extern int g_live_inventory[10];

void func_8007ACCC(int item)
{
    int i;
    for (i = 0; i < 10; i++) {
        if (g_live_inventory[i] == item)
            g_live_inventory[i] = -1;
    }
}
