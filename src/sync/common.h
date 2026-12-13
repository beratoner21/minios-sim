#ifndef MINIOS_SYNC_COMMON_H
#define MINIOS_SYNC_COMMON_H
#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static inline void check_thread(int err)
{
    if (err) {
        fprintf(stderr, "pthread: %s\n", strerror(err));
        exit(1);
    }
}

static inline int positive(const char *s)
{
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    return errno || *end || n < 1 || n > INT_MAX ? -1 : (int)n;
}

static inline double now(void)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) {
        perror("clock_gettime");
        exit(1);
    }
    return t.tv_sec + t.tv_nsec * 1e-9;
}
#endif
