#ifndef MINIOS_SYNC_TOOLS_H
#define MINIOS_SYNC_TOOLS_H
#include "common.h"

static inline int seed_arg(const char *s, unsigned *seed)
{
    char *end;
    errno = 0;
    unsigned long value = strtoul(s, &end, 10);
    if (*s < '0' || *s > '9' || *end || errno || value > UINT32_MAX)
        return 0;
    *seed = (unsigned)value;
    return 1;
}

static inline unsigned draw(unsigned *seed)
{
    *seed = *seed * 1664525u + 1013904223u;
    return *seed >> 8;
}

static inline void jitter(unsigned *seed)
{
    struct timespec delay = {0, 50000L + (long)(draw(seed) % 350000)};
    while (nanosleep(&delay, &delay) && errno == EINTR) {}
}
#endif
