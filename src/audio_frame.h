typedef struct {
    unsigned type, flags;
    void *boot;
    unsigned bootSize;
    void *ucode;
    unsigned ucodeSize;
    void *ucodeData;
    unsigned ucodeDataSize;
    void *stack;
    unsigned stackSize;
    void *output, *outputSize;
    void *commands;
    unsigned commandSize;
    void *yield;
    unsigned yieldSize;
} AudioTask;
typedef struct {
    void *samples;
    short length;
    AudioTask task;
} AudioFrame;
extern int field_800A7F68, field_800A7F6C, field_800A7F74;
extern AudioFrame *field_800A7F70, *field_800BA3E8[];
extern int audio_build_task(AudioFrame *);

typedef struct { unsigned words[2]; } AudioCommand;
extern struct {
    AudioCommand *commands[2];
    AudioFrame *frames[3];
} field_800BA3E0;

typedef struct {
    unsigned words[2];
    struct VoiceUnit *unit;
    unsigned fieldC, field10;
    short field14, priority, field18;
    unsigned short field1A;
} SynthVoice;
extern SynthVoice *field_800BA460;

typedef struct {
    short priority, field2;
    unsigned char field4;
} VoiceConfig;
extern int synth_allocate_voice(void *, SynthVoice *, VoiceConfig *);

typedef struct {
    void *next;
    unsigned field4;
    int (*callback)(void *);
    void *context;
    unsigned sample;
} AudioPlayer;
