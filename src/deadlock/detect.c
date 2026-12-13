#include "detect.h"
#include "state.h"
#include <limits.h>

static int victim(State *s)
{
    int chosen = -1;
    long long fewest = LLONG_MAX;
    completion_order(s, 1);
    for (int i = 0; i < s->n; i++) {
        if (s->finished[i]) continue;
        if (chosen < 0) printf("Deadlocked:");
        printf(" T%d", i);
        long long held = 0;
        for (int j = 0; j < s->m; j++) held += s->allocation[i*s->m+j];
        /* Equal holdings replace the earlier, lower PID. */
        if (held <= fewest) {
            chosen = i;
            fewest = held;
        }
    }
    if (chosen >= 0) putchar('\n');
    return chosen;
}

int detect_command(int argc, char **argv)
{
    if (argc != 4) invalid_input();
    FILE *file = fopen(argv[3], "r");
    if (!file) { perror(argv[3]); return 1; }
    State s = {0};
    read_state(&s, file, 0);
    fclose(file);
    int id;
    while ((id = victim(&s)) >= 0) {
        long long *held = s.allocation + id*s.m;
        printf("Victim: T%d released", id);
        print_vector(held, s.m);
        for (int j = 0; j < s.m; j++) {
            s.available[j] += held[j];
            held[j] = 0;
        }
        printf("Available:");
        print_vector(s.available, s.m);
    }
    puts("NO DEADLOCK");
    free_state(&s);
    return 0;
}
