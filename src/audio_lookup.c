#include "audio_message.h"
extern int func_8007DD88(void), func_800817C0(int, int);
extern void func_80082B38(int, int, int);

void func_80083588(int a, int b, int c, int d)
{
    if (func_8007DD88()) {
        int result;
        func_80083C3C();
        result = func_800817C0(a, b);
        if (result) func_80082B38(result, c, d);
        func_80083C7C();
    }
}
