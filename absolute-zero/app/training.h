#ifndef AZ_TRAINING_H
#define AZ_TRAINING_H
#include "picture.h"

typedef struct Training Training;
Training *training_open(const char *path, bool replay, bool verify, bool duel);
void training_close(Training *game);
bool training_advance(Training *game, Session *session, uint64_t now, bool blend, Frame *frame);
uint64_t training_duration(void);
bool training_verify(const char *path, bool duel);
#endif
