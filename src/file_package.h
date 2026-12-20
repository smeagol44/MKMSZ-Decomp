#ifndef MKMSZ_FILE_PACKAGE_H
#define MKMSZ_FILE_PACKAGE_H

typedef struct {
    unsigned int start, end, flag;
} FileEntry;

extern FileEntry file_table[];

enum {
    FILE_COMPRESSED = 1,
    PACKAGE_CHUNK_BYTES = 0x5000,
    PACKAGE_CLEAR = 256,
    PACKAGE_END = 257,
    PACKAGE_FIRST_PHRASE = 258,
    PACKAGE_INITIAL_BITS = 9,
    PACKAGE_MAX_BITS = 12,
    PACKAGE_SLOTS = 1 << PACKAGE_MAX_BITS
};

/* Literals point into workspace after the table. Longer phrases borrow
 * an already emitted prefix of the destination, including its next byte. */
typedef struct {
    int length;
    unsigned char *data;
} PackagePhrase;
typedef char check_package_phrase[sizeof(void *) != 4 || sizeof(PackagePhrase) == 8 ? 1 : -1];

extern PackagePhrase *field_801114E8;
void load_compressed_package(unsigned int start, unsigned int size, void *dst);
int decode_package_codes(unsigned int start, unsigned int size, unsigned char *dest);
void init_package_dictionary(void);
void add_package_phrase(unsigned char *data, int length, int *next, int *width);
int emit_package_phrase(int index, unsigned char *output);
void file_read_chunk(unsigned int *cursor, unsigned int *left, void *dst);
#endif
