#ifndef BYWARD_FAULTS_H
#define BYWARD_FAULTS_H

#include <stdbool.h>
#include <stddef.h>

enum { REPORT_CAPACITY = 48 * 1024 };
bool faults_claim(const char *path);
void faults_release(void);
bool faults_open(const char *path);
void faults_publish(const char *text, size_t length);
void faults_close(void);

#endif
