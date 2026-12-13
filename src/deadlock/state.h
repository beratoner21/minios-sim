#ifndef MINIOS_STATE_H
#define MINIOS_STATE_H
#include <stdio.h>

typedef struct {
    int n, m;
    long long *available, *allocation, *need;
    int *order;
    unsigned char *finished;
} State;

void read_state(State *s, FILE *file, int bank);
int next_request(State *s, FILE *file, long long *request);
int completion_order(State *s, int detection);
void free_state(State *s);
void print_vector(long long *vector, int length);
void invalid_input(void);
#endif
