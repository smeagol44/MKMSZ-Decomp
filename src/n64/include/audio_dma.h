/* O32 DMA message stride used by the queue and cache. */
typedef struct IoMesg { unsigned words[6]; } IoMesg;
typedef struct Queue Queue;
extern Queue field_800BA488;
extern int field_800A7F74;
extern int func_8008E0E0(IoMesg *, int, int, unsigned, void *, unsigned, Queue *);
extern int osRecvMesg(void *, void *, int);
extern void audio_report_diagnostic(unsigned char *message, int arg1, int arg2);
extern unsigned func_8008FAC0(void *address);

typedef struct AudioBlock {
    struct AudioBlock *next, *prev;
    unsigned address, lastFrame;
    unsigned char *data;
} AudioBlock;

extern struct {
    unsigned char ready;
    AudioBlock *active, *free;
} field_800BA440;
extern Queue field_800BA468;
extern unsigned field_800A7F64, D_800A7F60;
extern int field_800A8000;
extern void audio_unlink_node(void *);
extern void audio_insert_after(void *, void *);
typedef unsigned (*AudioDma)(unsigned, int, void *);
extern unsigned audio_cache_sample(unsigned, int, void *);
extern AudioDma audio_create_sample_dma(void *context);
