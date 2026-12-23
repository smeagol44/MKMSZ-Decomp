/* Synthetic declarations for the media-free lifter test. Not game code. */
typedef unsigned char u8;
typedef signed char s8;
typedef unsigned short u16;
typedef unsigned int u32;

typedef struct {
    char tag;      /* +0 */
    short half;    /* +2 */
    double wide;   /* +8: O32 aligns doubles to eight */
    u8 *bytes;     /* +16: guest pointer */
    unsigned low : 3, mid : 7; /* +20: big-endian bit order */
    signed sbits : 5;
} Record;
typedef char check_record[sizeof(Record) == 24 ? 1 : -1];

extern Record table_80001000[4];
extern int counter_80000F00;
extern int named_global;
int leaf_sum(short *values, int count);
void play(int event, int level);
