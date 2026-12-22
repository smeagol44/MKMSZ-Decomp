/* Each callback is linked in its own stage. A nonzero first argument skips
 * the award on Bridge, Fire, Water and Earth. Wind uses a different path. */
typedef unsigned char byte;

extern int inventory_insert(int);
extern void gameplay_sfx_wrapper(int, int, int);
extern void pickup_presentation_spawn(void);
struct Controller;
extern struct Controller *controller_clone_alloc(int, void (*)(void));
extern void stage_key_crystal_award(int, int);
extern int sfx_pan_at_fixed_x(int);
extern unsigned short g_stage_selector;
extern byte *g_current_controller;
extern byte *g_player_controller;
extern byte water_802F2980;
extern byte earth_802F5520;
extern unsigned short earth_802F5E22;
extern byte wind_802F60A0;

void bridge_icon_award(int mode, int index)
{
    if (mode == 0) {
        inventory_insert(index + 29);
        gameplay_sfx_wrapper(0x3B, 0, 0x40);
    }
}

void fire_icon_award(int mode, int index)
{
    byte *actor;
    int value;
    if (mode == 0) {
        controller_clone_alloc(0x15, pickup_presentation_spawn);
        inventory_insert(index + 23);
        actor = *(byte **)(g_current_controller + 0x6E0);
        value = *(int *)(actor + 0x2C);
        g_stage_selector = index + 2;
        gameplay_sfx_wrapper(0x3B, 0, (signed char)sfx_pan_at_fixed_x(value));
    }
}

void water_icon_award(int mode, int index)
{
    byte *actor;
    if (mode == 0) {
        inventory_insert(index + 20);
        g_stage_selector++;
        controller_clone_alloc(0x15, pickup_presentation_spawn);
        if (index == 1)
            water_802F2980++;
        actor = *(byte **)(g_player_controller + 0x6E0);
        gameplay_sfx_wrapper(0x3B, 0, (signed char)sfx_pan_at_fixed_x(*(int *)(actor + 0x2C)));
    }
}

void earth_key_award(int mode, int index)
{
    byte *actor;
    if (mode == 0) {
        if (index == 0) {
            controller_clone_alloc(0x15, pickup_presentation_spawn);
            g_stage_selector = 2;
        }
        if (index == 1)
            earth_802F5520 = 1;
        if (index == 2)
            earth_802F5E22 = 1;
        inventory_insert(index + 17);
        actor = *(byte **)(g_current_controller + 0x6E0);
        gameplay_sfx_wrapper(0x3B, 0, (signed char)sfx_pan_at_fixed_x(*(int *)(actor + 0x2C)));
    }
}

void wind_mixed_icon_award(int mode, int index)
{
    if ((unsigned)index < 2) {
        controller_clone_alloc(0x15, pickup_presentation_spawn);
        g_stage_selector++;
    }
    switch (index) {
    case 0:
        inventory_insert(14);
        break;
    case 1:
        inventory_insert(16);
        break;
    case 2:
        wind_802F60A0 = 1;
        inventory_insert(15);
        break;
    }
    stage_key_crystal_award(mode, index);
}

/* These trailing type-8 records are enabled only on the extended-count path. */
void temple_type8_award(int kind, int index)
{
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
    inventory_insert(index + 36);
}

void wind_type8_award(int kind, int index)
{
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
    inventory_insert(index + 39);
}

void earth_type8_award(int kind, int index)
{
    gameplay_sfx_wrapper(0x3B, 0, 0x40);
    inventory_insert(index + 44);
}
