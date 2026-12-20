#include "kernel.h"
#include "../deadlock/bank.h"
#include <stdlib.h>
#include <string.h>

typedef struct { Job *head, *tail; } Queue;
typedef struct { Job *job; long long start, end; } Span;
typedef struct {
    Scenario *s;
    Memory memory;
    Queue ready, blocked;
    Job *running;
    int next, left, done;
    long long now;
    Span *chart;
    size_t used, capacity;
} Kernel;

static void push(Queue *q, Job *job)
{
    job->link = NULL;
    if (q->tail) q->tail->link = job;
    else q->head = job;
    q->tail = job;
}

static Job *pop(Queue *q)
{
    Job *first = q->head;
    if (!first) return NULL;
    q->head = first->link;
    if (!q->head) q->tail = NULL;
    first->link = NULL;
    return first;
}

static int advance(Kernel *k, long long ticks)
{
    if (ticks <= 0) return 0;
    if (!k->used || k->chart[k->used-1].job != k->running) {
        if (k->used == k->capacity) {
            size_t cap = k->capacity ? 2*k->capacity : 16;
            Span *v = realloc(k->chart, cap*sizeof *v);
            if (!v) return 0;
            k->chart = v;
            k->capacity = cap;
        }
        k->chart[k->used++] = (Span){k->running, k->now, k->now};
    }
    k->now += ticks;
    k->chart[k->used-1].end = k->now;
    return 1;
}

static void event(Kernel *k, Job *j, const char *op)
{
    printf("t=%lld %s %s", k->now, j->pid, op);
    for (int r = 0; r < k->s->bank.m; r++) printf(" %lld", j->current->amount[r]);
}

static void terminate(Kernel *k, Job *j, int error)
{
    State *b = &k->s->bank;
    for (int r = 0; r < b->m; r++) {
        int pos = j->id*b->m+r;
        b->available[r] += b->allocation[pos];
        b->allocation[pos] = b->need[pos] = 0;
    }
    release(&k->memory, j->pid);
    j->completed = k->now;
    k->running = NULL;
    k->done++;
    printf("t=%lld %s %s\n", k->now, j->pid, error ? "ERROR" : "TERMINATED");
}

/* A blocked request stays on the completed CPU step until granted. */
static int finish_burst(Kernel *k)
{
    Job *j = k->running;
    Step *p = j->current;
    State *b = &k->s->bank;
    if (!p->next) {
        terminate(k, j, 0);
        return 1;
    }
    if (p->is_release) {
        for (int r = 0; r < b->m; r++) {
            if (p->amount[r] > b->allocation[j->id*b->m+r]) {
                terminate(k, j, 1);
                return 1;
            }
        }
        transfer(b, j->id, p->amount, -1);
        event(k, j, "REL");
        putchar('\n');
    } else {
        Decision d = bank_request(b, j->id, p->amount);
        if (d == EXCEEDS) {
            terminate(k, j, 1);
            return 1;
        }
        event(k, j, "REQ");
        if (d != GRANT) {
            puts(d == UNSAFE ? " BLOCKED (unsafe)" : " BLOCKED (not available)");
            j->since = k->now;
            push(&k->blocked, j);
            k->running = NULL;
            return 0;
        }
        puts(" GRANTED");
    }
    j->current = p->next;
    return p->is_release;
}

static void retry(Kernel *k)
{
    Queue pending = k->blocked;
    k->blocked = (Queue){0};
    Job *j;
    while ((j = pop(&pending))) {
        if (bank_request(&k->s->bank, j->id, j->current->amount) == GRANT) {
            event(k, j, "REQ");
            puts(" GRANTED");
            j->blocked += k->now - j->since;
            j->current = j->current->next;
            push(&k->ready, j);
        } else push(&k->blocked, j);
    }
}

static int admit(Kernel *k)
{
    State *b = &k->s->bank;
    while (k->next < b->n) {
        Job *j = k->s->jobs + k->next;
        if (j->arrival > k->now) break;
        int start = reserve(&k->memory, FIRST, j->pid, j->size);
        if (start == -1) break; /* The head of NEW cannot be bypassed. */
        if (start < 0) return 0;
        memcpy(b->need+j->id*b->m, j->max, b->m*sizeof *j->max);
        printf("t=%lld %s ADMITTED [%d-%d]\n", k->now, j->pid, start, start+j->size-1);
        j->current = j->first;
        j->admitted = k->now;
        push(&k->ready, j);
        k->next++;
    }
    return 1;
}

static int execute(Kernel *k)
{
    Scenario *s = k->s;
    while (k->done < s->bank.n) {
        /* At a boundary, an instantaneous action precedes quantum expiry.
           Retry, admit and only then append the expired process. */
        if (k->running && !k->running->current->cpu && finish_burst(k))
            retry(k);
        if (!admit(k)) return 0;
        if (k->running && !k->left) {
            push(&k->ready, k->running);
            k->running = NULL;
        }
        if (!k->running) {
            k->running = pop(&k->ready);
            k->left = s->quantum;
        }
        if (k->done == s->bank.n) break;

        long long next = k->next < s->bank.n ? s->jobs[k->next].arrival : -1;
        if (!k->running) {
            if (!advance(k, next-k->now)) return 0;
            continue;
        }
        Step *p = k->running->current;
        int ticks = p->cpu < k->left ? p->cpu : k->left;
        if (next > k->now && next-k->now < ticks) ticks = (int)(next-k->now);
        if (!advance(k, ticks)) return 0;
        k->left -= ticks;
        p->cpu -= ticks;
    }
    return 1;
}

int simulate_kernel(Scenario *s)
{
    Kernel k = {.s = s};
    if (!memory_init(&k.memory, s->capacity)) return 0;
    int ok = execute(&k);
    if (ok) {
        for (size_t i = 0; i < k.used; i++) {
            Span r = k.chart[i];
            printf("| %s %lld-%lld ", r.job ? r.job->pid : "IDLE", r.start, r.end);
        }
        puts("|\nPID Arrival Admission Completion Blocked");
        for (int i = 0; i < s->bank.n; i++) {
            Job *j = s->jobs+i;
            printf("%s %d %lld %lld %lld\n", j->pid, j->arrival, j->admitted,
                   j->completed, j->blocked);
        }
    }
    memory_destroy(&k.memory);
    free(k.chart);
    return ok;
}
