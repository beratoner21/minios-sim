#include "pc.h"
#include "csem.h"
#include "tools.h"

typedef struct {
    csem_t slots, items;
    pthread_mutex_t lock;
    int *ring, size, head, tail, count, produced, consumed;
    unsigned char *seen;
    long long sum;
    double start;
} Buffer;

typedef struct {
    Buffer *b;
    int id, jobs, producer;
    unsigned seed;
} Task;

static void *transfer(void *arg)
{
    Task *t = arg;
    Buffer *b = t->b;
    for (int i = 0; i < t->jobs; i++) {
        jitter(&t->seed);
        csem_wait(t->producer ? &b->slots : &b->items);
        check_thread(pthread_mutex_lock(&b->lock));
        int item;
        if (t->producer) {
            item = ++b->produced;
            b->ring[b->tail] = item;
            b->tail = (b->tail + 1) % b->size;
            b->count++;
        } else {
            item = b->ring[b->head];
            b->head = (b->head + 1) % b->size;
            b->count--;
            assert(item >= 1 && item <= b->produced && !b->seen[item]);
            b->seen[item] = 1;
            b->consumed++;
            b->sum += item;
        }
        assert(b->count >= 0 && b->count <= b->size);
        printf("[%.4f] %c%d %s item %d (count=%d/%d)\n", now()-b->start,
               t->producer ? 'P' : 'C', t->id, t->producer ? "put" : "took",
               item, b->count, b->size);
        check_thread(pthread_mutex_unlock(&b->lock));
        csem_post(t->producer ? &b->items : &b->slots);
    }
    return NULL;
}

int pc_command(int argc, char **argv)
{
    int p = 0, c = 0, n = 0, size = 0, seeded = 0;
    unsigned seed = 1;
    for (int i = 3; i < argc; i += 2) {
        if (i+1 == argc) goto usage;
        const char *s = argv[i+1];
        if (!strcmp(argv[i], "-p") && !p) p = positive(s);
        else if (!strcmp(argv[i], "-c") && !c) c = positive(s);
        else if (!strcmp(argv[i], "-n") && !n) n = positive(s);
        else if (!strcmp(argv[i], "-b") && !size) size = positive(s);
        else if (!strcmp(argv[i], "--seed") && !seeded && seed_arg(s, &seed)) seeded = 1;
        else goto usage;
    }
    if (p < 1 || c < 1 || p > 64-c || n < 1 || size < 1) goto usage;
    Buffer b = {.size = size, .lock = PTHREAD_MUTEX_INITIALIZER};
    b.ring = calloc(size, sizeof(int));
    b.seen = calloc((size_t)n+1, 1);
    if (!b.ring || !b.seen) {
        free(b.ring);
        free(b.seen);
        fputs("Cannot allocate buffer\n", stderr);
        return 1;
    }
    csem_init(&b.slots, size);
    csem_init(&b.items, 0);
    Task tasks[64];
    pthread_t threads[63];
    b.start = now();
    /* Divide work separately within each group. No sentinel items needed. */
    for (int i = 0; i < p+c; i++) {
        int id = i < p ? i : i-p;
        int group = i < p ? p : c;
        tasks[i] = (Task){&b, id+1, n/group + (id < n%group), i < p, seed+i};
        if (i < p+c-1)
            check_thread(pthread_create(&threads[i], NULL, transfer, &tasks[i]));
    }
    transfer(&tasks[p+c-1]);
    for (int i = 0; i < p+c-1; i++)
        check_thread(pthread_join(threads[i], NULL));
    int ok = b.produced == n && b.consumed == n && b.count == 0 &&
             b.sum == n * (n+1LL) / 2;
    for (int i = 0; i < n; i++) ok = ok && b.seen[i+1];
    printf("consumed=%d checksum=%lld count=%d bounds=OK exactly_once=%s\n%s\n",
           b.consumed, b.sum, b.count, ok ? "yes" : "no", ok ? "VERIFIED" : "FAILED");
    csem_destroy(&b.items);
    csem_destroy(&b.slots);
    check_thread(pthread_mutex_destroy(&b.lock));
    free(b.seen);
    free(b.ring);
    return !ok;
usage:
    fputs("Usage: ./minios sync pc -p P -c C -b B -n N [--seed S]\n", stderr);
    return 1;
}
