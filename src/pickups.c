extern int inventory_insert(int);
extern void gameplay_sfx_wrapper(int, int, int);
extern unsigned int lives;
extern unsigned char *g_player_controller;

void pickup_potion(void)
{
    inventory_insert(1);
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
}

void pickup_shield(void)
{
    inventory_insert(6);
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
}

void pickup_eye(void)
{
    inventory_insert(3);
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
}

void pickup_formula(void)
{
    inventory_insert(2);
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
}

void pickup_herbs(void)
{
    inventory_insert(4);
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
}

void pickup_health_urn(void)
{
    inventory_insert(5);
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
}

void pickup_extra_life(void)
{
    lives++;
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
}

void pickup_mana(void)
{
    *(unsigned short *)(g_player_controller + 0x656) = 0xA6;
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
}
