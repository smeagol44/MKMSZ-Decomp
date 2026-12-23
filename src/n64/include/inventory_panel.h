#ifndef MKMSZ_INVENTORY_PANEL_H
#define MKMSZ_INVENTORY_PANEL_H

#include "inventory.h"
#include "draw_queue.h"

extern u32 draw_peek_node(void);
extern void draw_submit_by_texture(int key);
extern int view_focal_length;

/* The menu submits untextured nodes in bucket zero. Keep the original
 * vertex store order and leave each vertex's padding untouched. Arguments
 * must be free of side effects. */
#define PANEL_VERTEX(node, n, vx, vy, depth, rgb, opacity) { \
    (node)->vertices.fields[n].x = (vx); \
    (node)->vertices.fields[n].y = (vy); \
    (node)->vertices.fields[n].z = (depth); \
    (node)->vertices.fields[n].s = 0; \
    (node)->vertices.fields[n].t = 0; \
    (node)->vertices.fields[n].r = (rgb)[n][0]; \
    (node)->vertices.fields[n].g = (rgb)[n][1]; \
    (node)->vertices.fields[n].b = (rgb)[n][2]; \
    (node)->vertices.fields[n].a = (opacity); \
}

#endif
