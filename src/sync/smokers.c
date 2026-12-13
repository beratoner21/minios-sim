#include "smokers.h"
#include "tools.h"
#include "csem.h"

static const char *names[] = {"tobacco", "paper", "matches"};
typedef struct {
    csem_t ready[3], done;
    int first, second, smoked, stop;
} Table;
typedef struct { Table *table; int id; unsigned seed; } Smoker;

static void *smoke(void *arg)
{
    Smoker *s = arg;
    Table *t = s->table;
    for (;;) {
        csem_wait(&t->ready[s->id]);
        if (t->stop) break;
        assert(t->first != t->second && t->first != s->id && t->second != s->id);
        jitter(&s->seed);
        t->smoked++;
        printf("Round %d: smoker %s smoked\n", t->smoked, names[s->id]);
        csem_post(&t->done);
    }
    return NULL;
}

int smokers_command(int argc, char **argv)
{
    int n = 0, seeded = 0;
    unsigned seed = 1;
    for (int i = 3; i < argc; i += 2) {
        if (i+1 == argc) goto usage;
        if (!strcmp(argv[i], "-n") && !n) n = positive(argv[i+1]);
        else if (!strcmp(argv[i], "--seed") && !seeded && seed_arg(argv[i+1], &seed)) seeded = 1;
        else goto usage;
    }
    if (n < 1) goto usage;
    Table t = {0};
    pthread_t threads[3];
    Smoker smokers[3];
    csem_init(&t.done, 0);
    for (int i = 0; i < 3; i++) {
        csem_init(&t.ready[i], 0);
        smokers[i] = (Smoker){&t, i, seed+i+1};
        check_thread(pthread_create(&threads[i], NULL, smoke, &smokers[i]));
    }
    /* Only one pair can be pending. The two semaphore handoffs order
       all shared table accesses between the agent and the selected worker. */
    for (int i = 0; i < n; i++) {
        jitter(&seed);
        t.first = draw(&seed)%3;
        t.second = (t.first + 1 + draw(&seed)%2)%3;
        assert(t.first != t.second);
        printf("Round %d: agent put %s and %s\n", i+1, names[t.first], names[t.second]);
        csem_post(&t.ready[3-t.first-t.second]);
        csem_wait(&t.done);
        assert(t.smoked == i+1);
    }
    t.stop = 1;
    for (int i = 0; i < 3; i++) {
        csem_post(&t.ready[i]);
        check_thread(pthread_join(threads[i], NULL));
        csem_destroy(&t.ready[i]);
    }
    csem_destroy(&t.done);
    assert(t.smoked == n);
    printf("Cigarettes: %d\nVERIFIED\n", t.smoked);
    return 0;
usage:
    fputs("Usage: ./minios sync smokers -n ROUNDS [--seed S]\n", stderr);
    return 1;
}
