#ifndef MKMSZ_EFFECT_SPAWN_H
#define MKMSZ_EFFECT_SPAWN_H

/* Both read facing from the inherited actor before replacing it.
 * 80047160 copies that slot's position to +6F4/+6F8/+6FC first.
 * 80046F74 uses the caller's words and subtracts one from Z.
 * Supply a texture output for nonzero width and height. The resource
 * failure paths call controller_exit_current, not an error return. */
extern void func_80046F74(int kind, int index, int fieldD8, int width, int height,
                          int *texture, int palette_offset);
extern void func_80047160(int kind, int index, int fieldD8, int width, int height,
                          int *texture, int palette_offset);

#endif
