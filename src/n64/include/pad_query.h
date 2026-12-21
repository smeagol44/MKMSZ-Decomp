#ifndef MKMSZ_PAD_QUERY_H
#define MKMSZ_PAD_QUERY_H
#include "message_queue.h"

/* One status record per port. Stick and button data arrive separately. */
typedef struct {
    unsigned short type;
    unsigned char status, error;
} PadQuery;
typedef char check_pad_query_size[sizeof(PadQuery) == 4 ? 1 : -1];

enum { PAD_CARD_ON = 1 };
extern Queue field_802E72A8;
extern int pad_begin_read(Queue *queue);
extern PadQuery field_800C1150[];
extern int pad_query_card_flag_clear(void *unused);
extern int pad_probe_once(Queue *queue, unsigned char *present, PadQuery *ports);
#endif
