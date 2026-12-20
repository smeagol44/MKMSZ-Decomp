#include "draw_queue.h"
extern u16 field_800C1F80[];

void draw_scale_node_rgb(DrawNode *node)
{
    int i;
    int brightness = field_800C1F80[0];
    for (i = 0; i < 4; i++) {
        int r = node->vertices[i].r, g = node->vertices[i].g, b = node->vertices[i].b;
        node->vertices[i].r = (r * brightness) / DRAW_RGB_UNITY;
        node->vertices[i].g = (g * brightness) / DRAW_RGB_UNITY;
        node->vertices[i].b = (b * brightness) / DRAW_RGB_UNITY;
    }
}
