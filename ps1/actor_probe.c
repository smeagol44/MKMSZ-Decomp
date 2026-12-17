typedef struct {
    int unknown;
    short width, height;
    int gap;
    short dx, dy;
} Bounds;

typedef struct {
    char unknown[0x2c];
    int x, y;
    char gap[0x7c - 0x34];
    Bounds *bounds;
} Actor;

int actor_top_pixels(Actor *a)
{
    return (a->y >> 8) - a->bounds->dy;
}

int actor_top_fixed(Actor *a)
{
    return a->y - a->bounds->dy * 512;
}

int actor_bottom_pixels(Actor *a)
{
    return (a->y >> 8) - a->bounds->dy + a->bounds->height;
}

int actor_bottom_fixed(Actor *a)
{
    return a->y - a->bounds->dy * 512 + a->bounds->height * 512;
}

int actor_left_pixels(Actor *a)
{
    return (a->x >> 8) - a->bounds->dx;
}

int actor_left_fixed(Actor *a)
{
    return a->x - a->bounds->dx * 512;
}

int actor_right_pixels(Actor *a)
{
    return (a->x >> 8) - a->bounds->dx + a->bounds->width;
}

int actor_right_fixed(Actor *a)
{
    return a->x - a->bounds->dx * 512 + a->bounds->width * 512;
}
