#include "variant.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static uint32_t x;
static void gen_seed(uint32_t seed) { x = seed & 0x7fffffffu; }
static uint32_t gen_next(uint32_t k)
{
    x = (x * 1103515245u + 12345u) & 0x7fffffffu;
    return (x >> 16) % k;
}

int variant_command(int argc, char **argv)
{
    if ((argc != 3 && argc != 4) || !argv[2][0]) goto usage;
    unsigned v = 0;
    uint32_t seed = 0;
    for (const char *p = argv[2]; *p; p++) {
        if (*p < '0' || *p > '9') goto usage;
        unsigned d = *p - '0';
        v = (10*v+d)%36;
        seed = seed*10u+d;
    }
    gen_seed(seed);
    if (argc == 3) {
        const char *sched[] = {"hrrn", "lottery", "mlfq"};
        const char *sync[] = {"rw", "barber", "smokers"};
        printf("v = %u -> %s, %s, %s, %s\n", v, sched[v%3], sync[v/3%3],
               v/9%2 ? "buddy" : "next", v/18%2 ? "lfu" : "clock");
    } else if (!strcmp(argv[3], "--workload")) {
        unsigned arrival = 0;
        for (int i = 1; i <= 8; i++) {
            arrival += gen_next(4);
            unsigned priority = gen_next(5);
            unsigned count = 1 + 2*gen_next(3);
            printf("P%d %u %u", i, arrival, priority);
            for (unsigned j = 0; j < count; j++) printf(" %u", 1u+gen_next(8));
            putchar('\n');
        }
    } else if (!strcmp(argv[3], "--refs")) {
        for (int i = 0; i < 30; i++)
            printf("%u%c", gen_next(8), i == 29 ? '\n' : ' ');
    } else goto usage;
    return 0;
usage:
    fputs("Usage: ./minios variant STUDENT_NO [--workload|--refs]\n", stderr);
    return 1;
}
