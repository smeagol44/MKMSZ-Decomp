#ifndef SAVE_BUFFER_H
#define SAVE_BUFFER_H

typedef struct {
    int sequence;
    int stage;
    int f8;
    int fC;
    int inventory[10];
    int f38[8];
    int f58;
    int f5C;
    int f60;
    int f64;
    int f68;
    int f6C;
    int stageSequence;
    int lives;
    int f78;
} SaveRecord;

/* The I/O wrappers transfer 0x800 bytes. The checksum helper walks 0x200
 * words with word 22 temporarily cleared. Keep unobserved bytes opaque. */
typedef struct {
    int f0;
    int available[14];  /* Zero is occupied. The erase menu writes one. */
    unsigned char pad3C[0x1C];
    unsigned int checksum;
    SaveRecord records[14];
    unsigned char pad724[0xDC];
} SaveFields;

typedef union {
    SaveFields fields;
    unsigned int words[0x200];
} SaveBuffer;

typedef char SaveFieldsSizeCheck[sizeof(SaveFields) == 0x800 ? 1 : -1];

extern SaveBuffer field_800B9BE0;
extern int save_draw_list(short *width, short *x, short *y, short *ids);
extern int save_read_buffer(SaveBuffer *);
extern int save_write_buffer(SaveBuffer *);

#endif
