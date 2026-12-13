#include "state.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

void invalid_input(void)
{
    fputs("Invalid resource input\n", stderr);
    exit(1);
}

static void *array(size_t n, size_t width)
{
    void *result = calloc(n, width);
    if (!result) invalid_input();
    return result;
}

/* Read the next meaningful row, accepting optional section labels. */
static char *row(FILE *file, const char *label)
{
    static char line[65536];
    while (fgets(line, sizeof line, file)) {
        if (!strchr(line, '\n') && !feof(file)) invalid_input();
        char *p = line;
        while (isspace((unsigned char)*p)) p++;
        if (!*p || *p == '#') continue;
        if (label) {
            size_t len = strlen(label);
            size_t i = 0;
            while (i < len && tolower((unsigned char)p[i]) == label[i]) i++;
            if (i == len && (p[i] == ':' || isspace((unsigned char)p[i]))) {
                p += i;
                if (*p == ':') p++;
                while (isspace((unsigned char)*p)) p++;
                if (!*p) continue;
            }
        }
        return p;
    }
    if (ferror(file)) invalid_input();
    return NULL;
}

static int number(char **p)
{
    char *end;
    errno = 0;
    long value = strtol(*p, &end, 10);
    if (end == *p || errno || value < 0 || value > INT_MAX ||
        (*end && !isspace((unsigned char)*end))) invalid_input();
    while (isspace((unsigned char)*end)) end++;
    *p = end;
    return (int)value;
}

static void vector(char *p, long long *dest, int m, int id)
{
    if (!p) invalid_input();
    if (id >= 0 && (*p == 'T' || *p == 'P')) {
        p++;
        if (number(&p) != id) invalid_input();
    }
    for (int j = 0; j < m; j++) dest[j] = number(&p);
    if (*p) invalid_input();
}

static void matrix(FILE *file, State *s, long long *dest, const char *label)
{
    for (int i = 0; i < s->n; i++)
        vector(row(file, i ? NULL : label), dest+i*s->m, s->m, i);
}

void read_state(State *s, FILE *file, int bank)
{
    char *p = row(file, NULL);
    if (!p) invalid_input();
    s->n = number(&p);
    s->m = number(&p);
    if (*p || !s->n || !s->m || s->n > INT_MAX/s->m) invalid_input();
    int cells = s->n*s->m;
    s->available = array(s->m, sizeof(long long));
    s->allocation = array(cells, sizeof(long long));
    s->need = array(cells, sizeof(long long));
    s->finished = array(s->n, 1);
    s->order = array(s->n, sizeof(int));
    vector(row(file, bank ? "total" : "available"), s->available, s->m, -1);
    if (bank) matrix(file, s, s->need, "max");
    matrix(file, s, s->allocation, "allocation");
    if (bank) {
        for (int k = 0; k < cells; k++) {
            s->available[k%s->m] -= s->allocation[k];
            s->need[k] -= s->allocation[k];
            if (s->available[k%s->m] < 0 || s->need[k] < 0) invalid_input();
        }
    } else {
        matrix(file, s, s->need, "request");
        if (row(file, NULL)) invalid_input();
    }
}

int next_request(State *s, FILE *file, long long *request)
{
    char *p = row(file, NULL);
    if (!p) return -1;
    if (strncmp(p, "REQ", 3) || !isspace((unsigned char)p[3])) invalid_input();
    p += 3;
    while (isspace((unsigned char)*p)) p++;
    if (*p != 'T' && *p != 'P') invalid_input();
    p++;
    int id = number(&p);
    if (id >= s->n) invalid_input();
    vector(p, request, s->m, -1);
    return id;
}

int completion_order(State *s, int detection)
{
    long long *work = array(s->m, sizeof *work);
    memcpy(work, s->available, s->m * sizeof *work);
    memset(s->finished, 0, s->n);
    if (detection) {
        /* A process holding no resources cannot participate in a cycle. */
        for (int i = 0; i < s->n; i++) {
            s->finished[i] = 1;
            for (int j = 0; j < s->m; j++)
                if (s->allocation[i*s->m+j]) s->finished[i] = 0;
        }
    }
    int count = 0;
    for (;;) {
        int i;
        for (i = 0; i < s->n; i++) {
            if (s->finished[i]) continue;
            int j = 0;
            while (j < s->m && s->need[i*s->m+j] <= work[j]) j++;
            if (j == s->m) break;
        }
        if (i == s->n) break;
        s->finished[i] = 1;
        s->order[count++] = i;
        for (int j = 0; j < s->m; j++) work[j] += s->allocation[i*s->m+j];
    }
    free(work);
    return count;
}

void print_vector(long long *v, int m)
{
    for (int j = 0; j < m; j++) printf(" %lld", v[j]);
    putchar('\n');
}

void free_state(State *s)
{
    free(s->order);
    free(s->finished);
    free(s->need);
    free(s->allocation);
    free(s->available);
}
