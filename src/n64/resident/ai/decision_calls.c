#include "actors.h"
/* Each entry has its own frame, saved return and complete epilogue.
 * Identical call sequences still occupy separate addresses. */
extern void enemy_retreat_until_far(int, int);
extern void func_80005524(void);
extern void func_800057E8(void);
extern void func_800058D0(void);
extern void func_800062C0(void);
extern void func_80006DC4(void);
extern void func_80006FB4(int, int, int, int);
extern void func_80007140(int, int, int, int);
extern void func_800072CC(int, int, int, int);
extern void func_80007610(int, int, int, int);
extern void func_800077A0(int, int, int);
extern void func_80007A4C(int);
extern void func_80007FF4(void);
extern void func_800080A4(void);
extern void func_80009A8C(void);
extern void func_80009DAC(void);
extern void func_8000B0E4(int value);
extern void func_8000B208(int value);
extern void enemy_play_stream_with_reactions(int ticks);
extern void enemy_end_action(void);
extern void func_8000B898(void);
extern void player_rise_from_crouch(void);
extern void player_move_high_kick(void);
extern void player_move_sweep(void);
extern void player_move_low_kick(void);
extern void player_somersault_kick(void);
extern void player_somersault_punch(void);
extern void func_8003D3D4(void);
extern void enemy_launch_ground_strike(void);
extern void enemy_launch_ground_projectile(void);
extern void func_8003FFC4(void);
extern void func_80040164(void);
extern void enemy_teleport_beside_player(void);
extern void func_8004078C(void);
extern void enemy_throw_spear(void);
extern void enemy_throw_looping_projectile(void);
extern void func_80042690(void);
extern void func_800427A8(void);
extern void func_800429BC(void);
extern void func_80042FD4(void);
extern void func_8004319C(void);
extern void func_8004323C(void);
extern void func_80043514(void);
extern void func_800436DC(void);
extern void func_800437D8(void);
extern void func_800438D4(void);
extern void func_80043DD4(void);
extern void func_80043E2C(void);
extern void func_80043E58(void);
extern void func_80043E84(void);
extern void func_80044CB4(void);
extern void func_800453C8(void);
extern void func_80046C94(void);
extern void func_800492DC(void);
extern void func_80049540(void);
extern void func_800498A8(void);

void func_80004E20(void)
{
    enemy_retreat_until_far(0x80, 0xE6);
    enemy_end_action();
}

void func_80005718(void)
{
    func_800057E8();
    enemy_end_action();
}

void func_80005A6C(void)
{
    player_somersault_punch();
    enemy_end_action();
}

void func_80005A94(void)
{
    player_somersault_kick();
    enemy_end_action();
}

void func_80006654(void)
{
    player_move_low_kick();
    enemy_end_action();
}

void func_80006B7C(void)
{
    player_move_high_kick();
    enemy_end_action();
}

void func_80006D9C(void)
{
    player_move_sweep();
    enemy_end_action();
}

void func_80006DF4(void)
{
    func_800072CC(3, 0x1A, 0x19, 0xE);
    enemy_end_action();
}

void func_80006E28(void)
{
    func_800077A0(0x10, 2, 0xE);
    enemy_end_action();
}

void func_80006E58(void)
{
    func_800077A0(0x10, 3, 0xF);
    enemy_end_action();
}

void func_80006E88(void)
{
    func_80007140(4, 2, 2, 0xE);
    enemy_end_action();
}

void func_80006EBC(void)
{
    func_80007610(4, 3, 3, 0xF);
    enemy_end_action();
}

void func_80006EF0(void)
{
    func_80007140(4, 0x1A, 2, 0xE);
    enemy_end_action();
}

void func_80006F24(void)
{
    func_80007140(4, 2, 2, 0xE);
    enemy_end_action();
}

void func_80006F58(void)
{
    func_80006FB4(4, 4, 3, 0xF);
    enemy_end_action();
}

void func_80006F8C(void)
{
    func_80006DC4();
    enemy_end_action();
}

void func_80007A1C(void)
{
    func_80007A4C(0x80);
    player_rise_from_crouch();
    enemy_end_action();
}

void func_80007EAC(void)
{
    func_800058D0();
    func_8000B898();
    func_80005524();
}

void func_80007EDC(void)
{
    func_80007FF4();
    func_80007A4C(0x80);
    func_800062C0();
}

void func_80008E7C(void) { enemy_end_action(); }
void func_800095F4(void)
{
    func_800080A4();
    func_80009DAC();
}

void func_8000961C(void)
{
    func_800080A4();
    func_80009A8C();
}

void func_8000B0A4(void) { func_8000B0E4(0x101); }
void func_8000B0C4(void) { func_8000B0E4(0x102); }
void func_8000B1A8(void) { func_8000B208(0x105); }
void func_8000B1C8(void) { func_8000B208(0x103); }
void func_8000B1E8(void) { func_8000B208(0x104); }
void func_8000B56C(void)
{
    enemy_play_stream_with_reactions(2);
    enemy_end_action();
}

void func_8000BE08(void)
{
    enemy_launch_ground_strike();
    enemy_end_action();
}

void func_8000BF10(void)
{
    enemy_launch_ground_projectile();
    enemy_end_action();
}

void func_8000C008(void)
{
    func_8003FFC4();
    enemy_end_action();
}

void func_8000C030(void)
{
    enemy_teleport_beside_player();
    enemy_end_action();
}

void func_8000C0BC(void)
{
    func_80040164();
    enemy_end_action();
}

void func_8000C0E4(void) { func_8004078C(); }
void func_8000C104(void)
{
    enemy_throw_looping_projectile();
    enemy_end_action();
}

void func_8000C12C(void)
{
    func_80042FD4();
    enemy_end_action();
}

void func_8000C154(void)
{
    func_80042690();
    enemy_end_action();
}

void func_8000C17C(void)
{
    func_800427A8();
    enemy_end_action();
}

void func_8000C1A4(void)
{
    func_800429BC();
    enemy_end_action();
}

void func_8000C1CC(void)
{
    func_8004319C();
    enemy_end_action();
}

void func_8000C1F4(void)
{
    func_80007FF4();
    func_8004323C();
    enemy_end_action();
}

void func_8000C224(void)
{
    func_80043514();
    enemy_end_action();
}

void func_8000C24C(void)
{
    func_800436DC();
    enemy_end_action();
}

void func_8000C274(void)
{
    func_800437D8();
    enemy_end_action();
}

void func_8000C29C(void)
{
    func_800438D4();
    enemy_end_action();
}

void func_8000C3E0(void)
{
    enemy_throw_spear();
    enemy_end_action();
}

void func_8000C598(void) { func_8003D3D4(); }
void func_8000C600(void)
{
    func_80043DD4();
    enemy_end_action();
}

void func_8000C658(void)
{
    func_80007FF4();
    func_80043E2C();
    enemy_end_action();
}

void func_8000C688(void)
{
    func_80043E58();
    enemy_end_action();
}

void func_8000C6B0(void)
{
    func_80043E84();
    enemy_end_action();
}

void func_8000CEA4(void)
{
    func_80046C94();
    enemy_end_action();
}

void func_8000CECC(void)
{
    func_80044CB4();
    enemy_end_action();
}

void func_8000CEF4(void)
{
    func_800453C8();
    enemy_end_action();
}

void func_8000CF1C(void)
{
    func_800492DC();
    enemy_end_action();
}

void func_8000CF44(void)
{
    func_80049540();
    enemy_end_action();
}

void func_8000CF6C(void)
{
    func_800498A8();
    enemy_end_action();
}
