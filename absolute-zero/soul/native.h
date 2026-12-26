#ifndef AZ_NATIVE_FIGHTER_H
#define AZ_NATIVE_FIGHTER_H
#include "image.h"
#include <byward/regions.h>

/* A roster position is UI only. The original kind identifies the rules
 * and the test arena row tells us which files those rules expect. */
enum { SUB_ZERO = 4, MONK = 1, SCORPION = 0x12, NATIVE_KINDS = 30 };
typedef struct {
    const char *name;
    unsigned char kind, test;
    bool human;
} NativeFighter;
#ifdef __cplusplus
extern "C" {
#endif
extern const NativeFighter natives[];
extern const unsigned native_count;
const NativeFighter *native_fighter(unsigned kind);
uint32_t native_technique(unsigned kind);

typedef struct {
    uint32_t file, slot, extra, extra_slot;
} NativeBody;
bool native_build(NativeBody *body, Regions *layout, Image *clean, unsigned kind, bool player);
#ifdef __cplusplus
}
#endif
#endif
