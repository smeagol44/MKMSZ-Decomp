#ifndef AZ_MAP_H
#define AZ_MAP_H
/* A small picture of a stage, drawn from its own floors, walls and ropes in
 * the owner's image, after the MKMSZ-Randomizer's minimap. */
#include "world.h"
#include <stddef.h>

typedef enum { MAP_CLEAR, MAP_ROOM, MAP_SHAFT, MAP_LINE, MAP_DOOR = 10 } MapCell;
typedef struct {
    int stage;
    int x, y; /* world position of the first cell */
    int width, height;
    uint8_t *cells;
} StageMap;

/* False without memory, or for a stage without a map. */
bool map_open(StageMap *map, const uint8_t *rom, int stage);
void map_close(StageMap *map);
/* World units to cells, as fractions. Earth's hidden room is drawn below the
 * holes that lead there, so a point inside it moves along. */
void map_point(const StageMap *map, int x, int y, float *column, float *row);
/* Where a pickup lies, in world units. */
void map_place(const uint8_t *rom, unsigned place, int *x, int *y);
#endif
