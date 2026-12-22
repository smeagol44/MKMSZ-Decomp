#include "actors.h"
/* Each entry has its own frame, saved return and complete epilogue.
 * Identical call sequences still occupy separate addresses. */
extern void player_run_move(int);

void func_8003CD84(void) { player_run_move(0x18); }
void func_8003CDA4(void) { player_run_move(0xA); }
void func_8003CDC4(void) { player_run_move(9); }
void func_8003CDE4(void) { player_run_move(8); }
void func_8003CE04(void) { player_run_move(7); }
void func_8003CE24(void) { player_run_move(6); }
void func_8003CE44(void) { player_run_move(4); }
void func_8003CE64(void) { player_run_move(3); }
void func_8003CE84(void) { player_run_move(2); }
void func_8003CEA4(void) { player_run_move(1); }
void func_8003CEC4(void) { player_run_move(0); }

extern void (*field_8009FB08[])(void);

void player_run_move(int index)
{
    if (!field_8009FB08[(unsigned short)index])
        for (;;) {}
    field_8009FB08[(unsigned short)index]();
}
