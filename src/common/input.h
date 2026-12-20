#ifndef MINIOS_INPUT_H
#define MINIOS_INPUT_H
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#define WS " \t\r\n"
static inline int number(const char *s, int min, int *out)
{
    if (!s || *s < '0' || *s > '9') return 0;
    char *end;
    errno = 0;
    long val = strtol(s, &end, 10);
    if (errno || *end || val < min || val > INT_MAX) return 0;
    *out = (int)val;
    return 1;
}

/* One logical line, including a possible trailing comment. */
static inline int read_line(FILE *in, char *buf, size_t cap)
{
    if (!fgets(buf, (int)cap, in)) return ferror(in) ? -1 : 0;
    if (!strchr(buf, '\n') && !feof(in)) return -1;
    buf[strcspn(buf, "#")] = 0;
    return 1;
}
static inline int error_line(const char *message)
{
    fprintf(stderr, "%s\n", message);
    return 1;
}
#endif
