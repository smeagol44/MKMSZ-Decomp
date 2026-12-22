/* Echo I: shared log writers. Original code. */
#ifndef ECHO_IO_H
#define ECHO_IO_H
#include "echo_game.h"
#include <stdio.h>

typedef struct { int64_t frame; int64_t wall_ns; } EchoWallMark;

int echo_mkdir_p(const char *dir);
void echo_write_logs(const char *dir, const EchoGame *g, const EchoMixer *m,
                     const EchoWallMark *marks, int nmarks, const char *meta_json);
#endif
