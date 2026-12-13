#include "bank.h"
#include "state.h"
#include <stdlib.h>

static void transfer(State *s, int id, long long *r, int sign)
{
    for (int j = 0; j < s->m; j++) {
        int k = id*s->m+j;
        s->available[j] -= sign*r[j];
        s->allocation[k] += sign*r[j];
        s->need[k] -= sign*r[j];
    }
}

static const char *decide(State *s, int id, long long *r)
{
    for (int j = 0; j < s->m; j++)
        if (r[j] > s->need[id*s->m+j]) return "DENIED: exceeds need";
    for (int j = 0; j < s->m; j++)
        if (r[j] > s->available[j]) return "WAIT: resources not available";
    transfer(s, id, r, 1);
    if (completion_order(s, 0) == s->n) return "GRANTED";
    transfer(s, id, r, -1);
    return "DENIED: unsafe state";
}

int bank_command(int argc, char **argv)
{
    if (argc != 4) invalid_input();
    FILE *file = fopen(argv[3], "rb");
    if (!file) { perror(argv[3]); return 1; }
    State s = {0};
    read_state(&s, file, 1);
    long long *r = calloc(s.m, sizeof *r);
    if (!r) invalid_input();
    /* Validate the whole file before printing a partial result. */
    long start = ftell(file);
    if (start < 0) invalid_input();
    while (next_request(&s, file, r) >= 0) {}
    if (fseek(file, start, SEEK_SET)) invalid_input();

    printf("Available:");
    print_vector(s.available, s.m);
    puts("Need:");
    for (int i = 0; i < s.n; i++) {
        printf("T%d", i);
        print_vector(s.need+i*s.m, s.m);
    }
    if (completion_order(&s, 0) < s.n) puts("UNSAFE");
    else {
        printf("Safe sequence:");
        for (int i = 0; i < s.n; i++) printf(" T%d", s.order[i]);
        putchar('\n');
    }
    int id;
    while ((id = next_request(&s, file, r)) >= 0)
        puts(decide(&s, id, r));
    free(r);
    free_state(&s);
    fclose(file);
    return 0;
}
