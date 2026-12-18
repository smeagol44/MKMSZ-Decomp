typedef struct {
    unsigned base, cursor;
} AudioStream;

extern AudioStream *func_80083DEC(void *);
extern unsigned func_80083E00(void *, unsigned, AudioStream *);
extern int func_80083E54(AudioStream *, unsigned, int);
extern unsigned char *func_80084860(unsigned char *, unsigned *);
