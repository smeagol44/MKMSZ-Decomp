#ifndef MKMSZ_INVENTORY_PANEL_H
#define MKMSZ_INVENTORY_PANEL_H

#include "inventory.h"
#include "draw_queue.h"

extern u32 draw_peek_node(void);
extern void draw_submit_by_texture(int key);
extern int field_800BF304;

/* The menu submits untextured nodes in bucket zero. Keep the original
 * vertex store order and leave each vertex's padding untouched. Arguments
 * must be free of side effects. */
#define PANEL_VERTEX(node, n, vx, vy, depth, rgb, opacity) { \
    (node)->vertices[n].x = (vx); \
    (node)->vertices[n].y = (vy); \
    (node)->vertices[n].z = (depth); \
    (node)->vertices[n].s = 0; \
    (node)->vertices[n].t = 0; \
    (node)->vertices[n].r = (rgb)[n][0]; \
    (node)->vertices[n].g = (rgb)[n][1]; \
    (node)->vertices[n].b = (rgb)[n][2]; \
    (node)->vertices[n].a = (opacity); \
}

#endif
