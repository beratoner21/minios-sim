#ifndef MINIOS_KERNEL_H
#define MINIOS_KERNEL_H
#include "../deadlock/state.h"
#include "../mem/memory.h"

typedef struct Step {
    int cpu;
    /* After this burst, apply REQ or REL and advance to the next burst. */
    int is_release;
    long long *amount;
    struct Step *next;
} Step;

typedef struct Job {
    char pid[32];
    int arrival, size, id;
    long long admitted, completed, blocked, since;
    long long *max;
    Step *first, *current;
    struct Job *link;
} Job;

typedef struct {
    int capacity, quantum;
    State bank;
    Job *jobs;
} Scenario;

int simulate_kernel(Scenario *scenario);
int run_command(int argc, char **argv);
#endif
