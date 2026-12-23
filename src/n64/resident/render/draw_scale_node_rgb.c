#include "draw_brightness.h"
#include "draw_queue.h"

void draw_scale_node_rgb(DrawNode *node)
{
    int i;
    int brightness = draw_brightness_table[0];
    for (i = 0; i < 4; i++) {
        int r = node->vertices.fields[i].r, g = node->vertices.fields[i].g, b = node->vertices.fields[i].b;
        node->vertices.fields[i].r = (r * brightness) / DRAW_RGB_UNITY;
        node->vertices.fields[i].g = (g * brightness) / DRAW_RGB_UNITY;
        node->vertices.fields[i].b = (b * brightness) / DRAW_RGB_UNITY;
    }
}
