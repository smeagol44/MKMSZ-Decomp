#include "actors.h"
/* Each entry has its own frame, saved return and complete epilogue.
 * Identical call sequences still occupy separate addresses. */
extern void player_run_move(int);

void player_move_24_missing(void) { player_run_move(0x18); }
void player_move_10_missing(void) { player_run_move(0xA); }
void player_move_9_missing(void) { player_run_move(9); }
void player_move_8_missing(void) { player_run_move(8); }
void player_move_7_missing(void) { player_run_move(7); }
void player_move_6_missing(void) { player_run_move(6); }
void player_move_4_missing(void) { player_run_move(4); }
void player_move_3_missing(void) { player_run_move(3); }
void player_move_2_missing(void) { player_run_move(2); }
void player_move_1_missing(void) { player_run_move(1); }
void player_move_0_missing(void) { player_run_move(0); }

extern void (*field_8009FB08[])(void);

void player_run_move(int index)
{
    if (!field_8009FB08[(unsigned short)index])
        for (;;) {}
    field_8009FB08[(unsigned short)index]();
}
