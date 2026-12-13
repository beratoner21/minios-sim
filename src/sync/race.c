#include "race.h"
#include "common.h"

typedef struct {
    long long total;
    int increments, unsafe;
    pthread_mutex_t lock;
} Counter;

static void *increment(void *data)
{
    Counter *counter = data;
    if (counter->unsafe) {
        /* Deliberate race: volatile keeps the individual accesses visible.
           Only the mutex branch synchronizes the read-modify-write. */
        volatile long long *value = &counter->total;
        for (int i = 0; i < counter->increments; i++)
            (*value)++;
    } else {
        for (int i = 0; i < counter->increments; i++) {
            check_thread(pthread_mutex_lock(&counter->lock));
            counter->total++;
            check_thread(pthread_mutex_unlock(&counter->lock));
        }
    }
    return NULL;
}

int sync_race_command(int argc, char **argv)
{
    int count = 0;
    Counter counter = { .lock = PTHREAD_MUTEX_INITIALIZER };
    for (int i = 3; i < argc; i++) {
        if (!strcmp(argv[i], "--unsafe") && !counter.unsafe)
            counter.unsafe = 1;
        else if (!strcmp(argv[i], "-t") && !count && i+1 < argc)
            count = positive(argv[++i]);
        else if (!strcmp(argv[i], "-n") && !counter.increments && i+1 < argc)
            counter.increments = positive(argv[++i]);
        else
            goto usage;
        if (count < 0 || counter.increments < 0)
            goto usage;
    }
    if (count < 1 || count > 64 || counter.increments < 1)
        goto usage;

    /* Main is one of the T workers, so T=64 still respects the thread cap. */
    pthread_t threads[63];
    double start = now();
    for (int i = 0; i < count-1; i++)
        check_thread(pthread_create(&threads[i], NULL, increment, &counter));
    increment(&counter);
    for (int i = 0; i < count-1; i++)
        check_thread(pthread_join(threads[i], NULL));
    double elapsed = now() - start;
    check_thread(pthread_mutex_destroy(&counter.lock));
    printf("Mode: %s\nExpected: %lld\nActual: %lld\nElapsed: %.6f seconds\n",
           counter.unsafe ? "unsafe" : "mutex",
           (long long)count * counter.increments, counter.total, elapsed);
    return 0;
usage:
    fputs("Usage: ./minios sync race -t THREADS -n INCREMENTS [--unsafe]\n", stderr);
    return 1;
}
