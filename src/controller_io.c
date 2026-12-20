#include "actors.h"

/* The status buffer is shared with the four-port query. These two
 * readers check different bytes of its first result. */
extern byte field_802E72A8[], field_802C1970[], field_802C1888[];
extern byte field_800C1150[];
extern int osContStartQuery(void *), osRecvMesg(void *, void *, int);
extern int osSendMesg(void *, int, int);
extern void osContGetQuery(void *);
extern void func_8008B220(void *), func_8008CB60(void *, void *, int);
extern void func_8008D2F0(void *, void *, int), func_8008CFD0(void *);
extern void controller_remove_masked(u16, u16), func_8000209C(void);
extern Controller *controller_clone_alloc(int, Process);
extern int field_800A0318, field_8009A5A4;
extern short field_802C1118, field_8009AFF6, field_802C19F8, field_800EEB88, field_800BF310;
extern u16 field_802909E4, field_800C1330, field_802C0FF8, field_802E7228;

void display_request_schedule(void)
{
    osSendMesg(field_802C1970, 4, 1);
}

int func_8000196C(void)
{
    osContStartQuery(field_802E72A8);
    osRecvMesg(field_802E72A8, 0, 1);
    osContGetQuery(field_800C1150);
    return field_800C1150[3] == 0;
}

void func_800019C8(void)
{
    func_8008B220(field_802E72A8);
}

int func_80001BA0(void)
{
    osContStartQuery(field_802E72A8);
    osRecvMesg(field_802E72A8, 0, 1);
    osContGetQuery(field_800C1150);
    return (field_800C1150[2] & 1) ^ 1;
}

void func_80001C90(void *state) { func_8008CB60(field_802E72A8, state, 0); }
void func_80001CBC(void *state) { func_8008D2F0(field_802E72A8, state, 0); }

void func_80001F0C(void)
{
    if (!field_800A0318) {
        field_8009A5A4 = 0;
        return;
    }
    func_8008D2F0(field_802E72A8, field_802C1888, 0);
    func_8008CFD0(field_802C1888);
    field_8009A5A4 = 0;
    field_802C1118 = -1;
    controller_remove_masked(0x500, 0xFFFF);
}

/* Cancel the previous process before allocating its replacement.
 * Only a successful allocation publishes the eight halfwords. */
void func_80001F8C(short priority, short b, short c, short d, u16 e, u16 f, u16 g, u16 h)
{
    if (field_800A0318 && priority >= field_802C1118 && !field_8009AFF6) {
        controller_remove_masked(0x500, 0xFFFF);
        if (controller_clone_alloc(0x500, func_8000209C)) {
            field_802C1118 = priority;
            field_802C19F8 = b;
            field_800EEB88 = c;
            field_800BF310 = d;
            field_802909E4 = e;
            field_800C1330 = f;
            field_802C0FF8 = g;
            field_802E7228 = h;
        }
    }
}
