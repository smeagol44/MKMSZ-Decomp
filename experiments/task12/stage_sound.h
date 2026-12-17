#ifndef STAGE_SOUND_H
#define STAGE_SOUND_H

typedef struct {
    int kind;
    byte field4;
    byte field5;
    byte pad6[2];
    short field8;
} SoundParams;

/* 80064EC8 sets the prefix. 80080D40 reads 20 bytes, including
 * bytes not explicitly initialized by these stage routines. */
typedef union { SoundParams params; byte message[20]; } StageSound;

extern void func_80064EC8(int, int, int, SoundParams *);
extern void func_80080D40(int, void *);
/* Partial views of the 0x3C-byte trigger and 0xB8-byte indexed record. */
typedef struct {
    int x, y, field8, width, height, active, flags;
    int field1C, field20;
    int field24, field28, field2C;
    int field30;
    int field34, field38;
} Trigger;
#ifndef EVENT_REGION_H
#define EVENT_REGION_H

/* Indexed through 80111FF8. Only the accessed words and halfwords are
 * modeled. Both Bridge callbacks and the dispatcher use a 0x48 stride. */
typedef struct {
    unsigned char pad0[0x2C];
    int x;
    int y;
    unsigned char pad34[4];
    short field38, field3A;
    unsigned char pad3C[0xC];
} EventRegion;

extern EventRegion *field_80111FF8;

#endif
#endif
