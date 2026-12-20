#include "kernel.h"
#include "../common/input.h"

static void cleanup(Scenario *s)
{
    for (int i = 0; i < s->bank.n; i++) {
        Job *j = s->jobs + i;
        free(j->max);
        while (j->first) {
            Step *p = j->first;
            j->first = p->next;
            free(p->amount);
            free(p);
        }
    }
    free(s->jobs);
    free_state(&s->bank);
}

static int vector(long long **v, int m)
{
    *v = calloc(m, sizeof **v);
    if (!*v) return 0;
    for (int i = 0; i < m; i++) {
        int value;
        if (!number(strtok(NULL, WS), 0, &value)) return 0;
        (*v)[i] = value;
    }
    return 1;
}

static int parse_job(Scenario *s, const char *pid)
{
    State *b = &s->bank;
    if (strlen(pid) >= sizeof s->jobs->pid || !strcmp(pid, "FREE") ||
        !strcmp(pid, "IDLE") || b->n >= INT_MAX/b->m) return 0;
    for (int i = 0; i < b->n; i++)
        if (!strcmp(pid, s->jobs[i].pid)) return 0;
    Job *more = realloc(s->jobs, (size_t)(b->n+1) * sizeof *more);
    if (!more) return 0;
    s->jobs = more;
    Job *j = more + b->n++;
    *j = (Job){0};
    strcpy(j->pid, pid);
    if (!number(strtok(NULL, WS), 0, &j->arrival) ||
        !number(strtok(NULL, WS), 1, &j->size) || j->size > s->capacity ||
        !vector(&j->max, b->m)) return 0;
    for (int i = 0; i < b->m; i++)
        if (j->max[i] > b->available[i]) return 0;
    Step **dest = &j->first;
    for (;;) {
        char *op = strtok(NULL, WS);
        if (!op || strcmp(op, "CPU")) return 0;
        Step *p = *dest = calloc(1, sizeof *p);
        if (!p || !number(strtok(NULL, WS), 1, &p->cpu)) return 0;
        op = strtok(NULL, WS);
        if (!op) return 1;
        if (strcmp(op, "REQ") && strcmp(op, "REL")) return 0;
        p->is_release = !strcmp(op, "REL");
        if (!vector(&p->amount, b->m)) return 0;
        dest = &p->next;
    }
}

static int by_arrival(const void *a, const void *b)
{
    const Job *x = a, *y = b;
    if (x->arrival != y->arrival) return x->arrival - y->arrival;
    return strcmp(x->pid, y->pid);
}

static int parse(Scenario *s, FILE *in)
{
    State *b = &s->bank;
    char line[65536];
    int status, row = 0;
    while ((status = read_line(in, line, sizeof line)) > 0) {
        char *key = strtok(line, WS);
        if (!key) continue;
        if (row == 0 || row == 2) {
            if (strcmp(key, row ? "QUANTUM" : "MEM") ||
                !number(strtok(NULL, WS), 1, row ? &s->quantum : &s->capacity) ||
                strtok(NULL, WS)) return 0;
        } else if (row == 1) {
            if (strcmp(key, "RES")) return 0;
            for (char *t = strtok(NULL, WS); t; t = strtok(NULL, WS)) {
                int value;
                if (!number(t, 0, &value)) return 0;
                long long *v = realloc(b->available, (b->m+1)*sizeof *v);
                if (!v) return 0;
                b->available = v;
                v[b->m++] = value;
            }
            if (!b->m) return 0;
        } else if (!parse_job(s, key)) return 0;
        row++;
    }
    if (status < 0 || !b->n) return 0;
    qsort(s->jobs, b->n, sizeof(Job), by_arrival);
    for (int i = 0; i < b->n; i++) s->jobs[i].id = i;
    /* Inactive rows have zero need and allocation. They cannot influence
       the safety decision. Admission installs a job's actual maximum. */
    b->allocation = calloc(b->n*b->m, sizeof *b->allocation);
    b->need = calloc(b->n*b->m, sizeof *b->need);
    b->finished = calloc(b->n, 1);
    b->order = calloc(b->n, sizeof *b->order);
    return b->allocation && b->need && b->finished && b->order;
}

int run_command(int argc, char **argv)
{
    if (argc != 3) return error_line("Usage: ./minios run FILE");
    FILE *file = fopen(argv[2], "r");
    if (!file) return error_line("Cannot read kernel file");
    Scenario scenario = {0};
    int ok = parse(&scenario, file);
    fclose(file);
    if (ok) ok = simulate_kernel(&scenario);
    cleanup(&scenario);
    return ok ? 0 : error_line("Invalid kernel scenario");
}
