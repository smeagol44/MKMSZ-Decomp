typedef struct {
    unsigned base, cursor;
} AudioStream;

extern AudioStream *wess_open_rom_stream(void *);
extern unsigned wess_read_rom_stream(void *, unsigned, AudioStream *);
extern int wess_seek_rom_stream(AudioStream *, unsigned, int);
extern unsigned char *wess_decode_delta(unsigned char *, unsigned *);
