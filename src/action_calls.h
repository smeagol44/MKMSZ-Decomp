#include "actors.h"
/* Shared o32 call views. Unnamed fields and argument words are local
 * observations, not a claim about original source types. */
extern Controller *controller_clone_alloc(int, Process);
extern Controller *controller_find_masked(u16, u16);
extern void controller_wait(int), controller_remove(Controller *), func_80028564(void);
extern void actor_clear_motion(Actor *), func_80031EF0(Actor *), func_800328FC(Actor *);
extern void func_80032880(Actor *), func_80030378(int), func_80031070(u16);
extern void func_800321D0(Actor *, int, int, int, int, int);
extern void func_8002B05C(Actor *, int), func_8002E078(int, Controller *);
extern byte *func_8002FE54(u16, short);
extern int animation_advance(byte *);
extern void animation_rate_init(u16), animation_rate_advance(void);
extern void gameplay_sfx_wrapper(int, int, int);
extern signed char func_80064FA4(void);
extern void func_80064B00(int, int, signed char, u16);
extern int func_80016008(int);
extern u32 func_80034B14(Controller *);
extern short difficulty, field_800BF308;
extern Controller *field_802C194C;
extern void func_80009BB4(void), func_80008248(void), func_8000814C(void);
extern void func_800057E8(void), func_80005D74(void), func_800069B0(void), func_80007FF4(void);
extern int func_80004744(void);
extern void func_80031FB4(u32), func_80049F90(Actor *), func_800533C8(void);
extern void func_800534BC(void), func_80054158(void);
extern void func_80005B50(void), func_80005ABC(void), func_8000B830(void);
