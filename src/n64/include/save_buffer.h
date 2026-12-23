#ifndef SAVE_BUFFER_H
#define SAVE_BUFFER_H

typedef struct {
    int sequence;
    int stage;
    int startLives;
    int experience;
    int inventory[10];
    int buttonMap[8];
    int difficulty;
    int effectsVolume;
    int musicVolume;
    int stereo;
    int undeadScorpion;
    int startContinues;
    int stageSequence;
    int lives;
    int continues;
} SaveRecord;

/* The I/O wrappers transfer 0x800 bytes. The checksum helper walks 0x200
 * words with word 22 temporarily cleared. Keep unobserved bytes opaque. */
typedef struct {
    int nextSequence;
    int available[14];  /* Zero is occupied. The erase menu writes one. */
    int stageSaves[7];  /* Next label number of Wind, Earth, Prison, Water, Fire, Bridge and Fortress. */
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
