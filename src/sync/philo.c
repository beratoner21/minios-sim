#include "philo.h"
#include "tools.h"
#include "csem.h"

enum Strategy { NAIVE, ORDERED, WAITER };
typedef struct {
    int n, meals, owner[64], waiting[64], seated, stop;
    enum Strategy strategy;
    double progress;
    pthread_mutex_t lock;
    pthread_cond_t changed;
    csem_t seats;
} Table;

typedef struct {
    Table *table;
    int id, eaten;
    unsigned seed;
    double longest;
} Philosopher;

/* A fork remains owned while the condition wait releases the monitor. */
static int take(Table *t, int id, int fork)
{
    t->waiting[id] = fork;
    while (t->owner[fork] != -1 && !t->stop)
        check_thread(pthread_cond_wait(&t->changed, &t->lock));
    t->waiting[id] = -1;
    if (t->stop) return 0;
    t->owner[fork] = id;
    t->progress = now();
    return 1;
}

static void *dine(void *data)
{
    Philosopher *p = data;
    Table *t = p->table;
    int id = p->id, a = id, b = (id+1)%t->n;
    if (t->strategy == ORDERED && a > b) {
        a = b;
        b = id;
    }
    while (p->eaten < t->meals) {
        jitter(&p->seed);
        double begin = now();
        if (t->strategy == WAITER) csem_wait(&t->seats);
        check_thread(pthread_mutex_lock(&t->lock));
        if (!take(t, id, a)) {
            check_thread(pthread_mutex_unlock(&t->lock));
            break;
        }
        if (t->strategy == NAIVE) {
            /* Force the legal interleaving where everyone has a left fork. */
            t->seated++;
            check_thread(pthread_cond_broadcast(&t->changed));
            while (t->seated < t->n && !t->stop)
                check_thread(pthread_cond_wait(&t->changed, &t->lock));
        }
        if (!take(t, id, b)) {
            t->owner[a] = -1;
            check_thread(pthread_mutex_unlock(&t->lock));
            break;
        }
        double wait = now()-begin;
        if (wait > p->longest) p->longest = wait;
        check_thread(pthread_mutex_unlock(&t->lock));
        jitter(&p->seed);
        check_thread(pthread_mutex_lock(&t->lock));
        assert(t->owner[a] == id && t->owner[b] == id);
        t->owner[a] = t->owner[b] = -1;
        p->eaten++;
        t->progress = now();
        check_thread(pthread_cond_broadcast(&t->changed));
        check_thread(pthread_mutex_unlock(&t->lock));
        if (t->strategy == WAITER) csem_post(&t->seats);
    }
    return NULL;
}

static void watchdog(Table *t)
{
    for (;;) {
        struct timespec pause = {0, 10000000};
        nanosleep(&pause, NULL);
        check_thread(pthread_mutex_lock(&t->lock));
        if (now()-t->progress >= 2.0) {
            puts("DEADLOCK suspected");
            for (int i = 0; i < t->n; i++)
                printf("P%d holds F%d waits for F%d\n", i, t->owner[i]==i ? i : -1, t->waiting[i]);
            t->stop = 1;
            check_thread(pthread_cond_broadcast(&t->changed));
        }
        int done = t->stop;
        check_thread(pthread_mutex_unlock(&t->lock));
        if (done) return;
    }
}

int philo_command(int argc, char **argv)
{
    Table t = {.lock=PTHREAD_MUTEX_INITIALIZER, .changed=PTHREAD_COND_INITIALIZER};
    unsigned seed = 1;
    int seeded = 0, strategy = 0;
    for (int i = 3; i < argc; i += 2) {
        if (i+1 >= argc) goto usage;
        const char *s = argv[i+1];
        if (!strcmp(argv[i], "-n") && !t.n) t.n = positive(s);
        else if (!strcmp(argv[i], "-m") && !t.meals) t.meals = positive(s);
        else if (!strcmp(argv[i], "--seed") && !seeded && seed_arg(s, &seed)) seeded = 1;
        else if (!strcmp(argv[i], "--strategy") && !strategy) {
            strategy = 1;
            if (!strcmp(s, "ordered")) t.strategy = ORDERED;
            else if (!strcmp(s, "waiter")) t.strategy = WAITER;
            else if (strcmp(s, "naive")) goto usage;
        } else goto usage;
    }
    if (t.n < 2 || t.n > 64-(t.strategy == NAIVE) || t.meals < 1 || !strategy)
        goto usage;
    Philosopher people[64];
    pthread_t workers[63];
    for (int i = 0; i < t.n; i++) {
        t.owner[i] = t.waiting[i] = -1;
        people[i] = (Philosopher){.table=&t, .id=i, .seed=seed+i};
    }
    csem_init(&t.seats, t.n-1);
    t.progress = now();
    int launched = t.strategy == NAIVE ? t.n : t.n-1;
    for (int i = 0; i < launched; i++)
        check_thread(pthread_create(&workers[i], NULL, dine, &people[i]));
    if (t.strategy == NAIVE) watchdog(&t);
    else dine(&people[t.n-1]);
    for (int i = 0; i < launched; i++)
        check_thread(pthread_join(workers[i], NULL));
    if (!t.stop) {
        double longest = 0;
        for (int i = 0; i < t.n; i++) {
            assert(people[i].eaten == t.meals);
            printf("P%d meals=%d longest_wait=%.6f\n", i, people[i].eaten, people[i].longest);
            if (people[i].longest > longest) longest = people[i].longest;
        }
        printf("Longest wait: %.6f seconds\n", longest);
    }
    csem_destroy(&t.seats);
    check_thread(pthread_cond_destroy(&t.changed));
    check_thread(pthread_mutex_destroy(&t.lock));
    return t.stop ? 2 : 0;
usage:
    fputs("Usage: ./minios sync philo -n N -m MEALS --strategy naive|ordered|waiter [--seed S]\n", stderr);
    return 1;
}
