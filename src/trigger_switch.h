#include "actors.h"

/* Partial views of the 0x3C-byte trigger and 0xB8-byte indexed record. */
typedef struct {
    int x, y, field8, width, height, active, flags;
    int field1C, field20;
    int field24, field28, field2C;
    int field30;
    int field34, field38;
} Trigger;

typedef struct {
    int field0, field4, field8;
    byte padC[4];
    short field10;
    byte pad12[6];
    short field18;
    byte pad1A[0x7A];
    int field94;
    byte pad98[0x20];
} RecordB8;

extern RecordB8 *field_800C2568;
extern int field_8009A914, view_scale;
extern int field_8009FBF4, field_8009FBF8, field_8009FBFC;
extern int field_8009FC04, field_8009FC08, field_8009FC0C, field_8009FC10;
extern int field_802909EC;

/* All three stages copy trigger fields to the same offsets in this prefix. */
extern struct {
    int x, y;
    byte pad8[4];
    int width, height;
    byte pad14[4];
    int flags;
} field_802C0D60;

/* Extends the view in stage_triggers.c through the two trailing words. */
typedef struct {
    int field0, field4, field8, fieldC, field10, field14, field18, field1C;
    int field20, field24;
} TriggerWindow;
extern TriggerWindow trigger_window;

/* Shared cases in the Bridge, Water and Fire dispatchers. Keep the last two
 * stores in each arm so GCC can choose where to merge the common tails. */
#define COMMON_TRIGGER_CASES(p) \
    case 0:                                                                \
        field_8009A914 = 0;                                                \
        view_scale = 0x200;                                                \
        break;                                                             \
    case 1:                                                                \
        field_802C0D60.y = (p)->y;                                         \
        field_802C0D60.height = (p)->height;                               \
        field_802C0D60.flags = (p)->flags;                                 \
        break;                                                             \
    case 2:                                                                \
        field_802C0D60.x = (p)->x;                                         \
        field_802C0D60.width = (p)->width;                                 \
        field_802C0D60.flags = (p)->flags;                                 \
        break;                                                             \
    case 3:                                                                \
        field_8009A914 = 1;                                                \
        break;                                                             \
    case 4:                                                                \
        field_8009FBF8 = 1;                                                \
        field_8009FBF4 = (p)->field1C;                                     \
        field_8009FBFC = (p)->field20;                                     \
        break;                                                             \
    case 5:                                                                \
        trigger_window.fieldC = (u32)(p)->x << 8;                          \
        trigger_window.field8 = 0x90000000;                                \
        trigger_window.field10 = 1;                                        \
        trigger_window.field20 = (p)->field1C;                             \
        trigger_window.field24 = (p)->field20;                             \
        break;                                                             \
    case 6:                                                                \
        trigger_window.fieldC = 0x70000000;                                \
        trigger_window.field8 = (u32)(p)->x << 8;                          \
        trigger_window.field10 = 1;                                        \
        trigger_window.field20 = (p)->field1C;                             \
        trigger_window.field24 = (p)->field20;                             \
        break;                                                             \
    case 7:                                                                \
        trigger_window.field14 = ((u32)(p)->y << 8) - ((u32)(p)->height << 7); \
        trigger_window.field18 = 0x70000000;                               \
        trigger_window.field1C = 1;                                        \
        trigger_window.field20 = (p)->field1C;                             \
        trigger_window.field24 = (p)->field20;                             \
        break;                                                             \
    case 8:                                                                \
        trigger_window.field18 = (u32)(p)->y << 8;                         \
        trigger_window.field14 = 0x90000000;                               \
        trigger_window.field1C = 1;                                        \
        trigger_window.field20 = (p)->field1C;                             \
        trigger_window.field24 = (p)->field20;                             \
        break;                                                             \
    case 9:                                                                \
        field_8009FC08 = 1;                                                \
        field_8009FC04 = (p)->field1C;                                     \
        field_8009FC0C = (p)->field20;                                     \
        break;                                                             \
    case 10:                                                               \
        field_8009FC08 = 1;                                                \
        field_8009FC10 = field_8009FC04 = (p)->field1C;                    \
        field_8009FC0C = (p)->field20;                                     \
        break
