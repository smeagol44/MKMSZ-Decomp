#ifndef MKMSZ_EFFECT_SPAWN_H
#define MKMSZ_EFFECT_SPAWN_H

/* Both read facing from the inherited actor before replacing it.
 * The wrapper copies that slot's XYZ to +6F4/+6F8/+6FC. The direct
 * entry uses the caller's words. Both subtract one from Z.
 * A zero dimension skips the output and keeps texture 0x23. Otherwise
 * supply a writable texture output. Actor and texture failure exit the
 * current controller. A zero palette handle still becomes 0xFF80. */
extern void spawn_effect_from_args(int kind, int index, int body_height, int width, int height,
                                   int *texture, int palette_offset);
extern void spawn_effect_from_actor(int kind, int index, int body_height, int width, int height,
                                    int *texture, int palette_offset);

#endif
