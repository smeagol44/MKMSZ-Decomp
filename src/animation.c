/* Verified byte offsets only. These views do not assert complete layouts. */
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned char byte;
extern byte *g_current_controller;
extern void actor_render_descriptor_bind(byte *, void *);
extern void animation_advance(byte *);
extern void func_800317C8(byte *);

void player_set_horizontal_velocity(byte *actor, u32 velocity)
{
    *(u32 *)(actor + 0x58) = velocity;
    *(u32 *)(actor + 0x14) = velocity;
}

void animation_rate_init(u16 period)
{
    byte *p = g_current_controller;
    *(u16 *)(p + 0x6A6) = period;
    *(u16 *)(p + 0x6A8) = period == 0xFFF ? 0xFFF : 1;
}

void animation_rate_advance(void)
{
    byte *p = g_current_controller;
    byte *actor = *(byte **)(p + 0x6E0);
    if (--*(u16 *)(p + 0x6A8) == 0) {
        *(u16 *)(p + 0x6A8) = *(u16 *)(p + 0x6A6);
        if (**(u32 **)(p + 0x6E4)) {
            if (*(u32 *)(actor + 0x64) & 2)
                animation_advance(actor);
            else
                func_800317C8(actor);
        }
    }
}

void actor_flip_facing(byte *actor)
{
    *(u16 *)(actor + 0x8C) ^= 0x10;
    actor_render_descriptor_bind(actor, *(void **)(actor + 0x74));
}

void actor_flip_vertical(byte *actor)
{
    *(u16 *)(actor + 0x8C) ^= 0x20;
    actor_render_descriptor_bind(actor, *(void **)(actor + 0x74));
}

void projectile_velocity_rate_setup(byte *actor, u32 velocity, u16 period)
{
    if (*(u16 *)(actor + 0x8C) & 0x10)
        *(u32 *)(actor + 0x14) = -velocity;
    else
        *(u32 *)(actor + 0x14) = velocity;
    animation_rate_init(period);
}
