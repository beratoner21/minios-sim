#include "page.h"
#include "../common/input.h"
#include <stdint.h>

typedef enum { FIFO, LRU, OPT, LFU } Policy;
typedef struct {
    long long page;
    size_t loaded, last, hits, next;
} Frame;
typedef struct {
    long long address, page;
    size_t index, next;
} Ref;

static int compare_page(const void *a, const void *b)
{
    const Ref *x = a, *y = b;
    if (x->page != y->page) return x->page < y->page ? -1 : 1;
    return (x->index > y->index) - (x->index < y->index);
}

/* Sorting a copy by (page, position) makes OPT lookahead a table lookup. */
static int future(Ref *refs, size_t n)
{
    Ref *sorted = malloc(n * sizeof *sorted);
    if (!sorted) return 0;
    memcpy(sorted, refs, n * sizeof *sorted);
    qsort(sorted, n, sizeof *sorted, compare_page);
    for (size_t i = 0; i+1 < n; i++)
        if (sorted[i].page == sorted[i+1].page)
            refs[sorted[i].index].next = sorted[i+1].index;
    free(sorted);
    return 1;
}

static int prefer(const Frame *a, const Frame *b, Policy policy)
{
    if (policy == OPT)
        return a->next != b->next ? a->next > b->next : a->page < b->page;
    if (policy == LRU) return a->last < b->last;
    if (policy == LFU && a->hits != b->hits) return a->hits < b->hits;
    return a->loaded < b->loaded;
}

static int simulate(Ref *refs, size_t n, int frames, int size, int trace, Policy policy)
{
    if (policy == OPT && !future(refs, n)) return 0;
    Frame *table = calloc(n < (size_t)frames ? n : (size_t)frames, sizeof *table);
    if (!table) return 0;
    int used = 0;
    size_t faults = 0;
    for (size_t i = 0; i < n; i++) {
        Ref r = refs[i];
        int j = 0;
        while (j < used && table[j].page != r.page) j++;
        int hit = j < used;
        long long victim = -1;
        if (!hit) {
            faults++;
            if (used < frames) used++;
            else {
                j = 0;
                for (int k = 1; k < used; k++)
                    if (prefer(&table[k], &table[j], policy)) j = k;
                victim = table[j].page;
            }
            table[j] = (Frame){.page = r.page, .loaded = i};
        }
        table[j].last = i;
        table[j].hits++;
        table[j].next = r.next;
        if (trace) {
            printf("page=%lld %s victim=", r.page, hit ? "HIT" : "FAULT");
            if (victim < 0) putchar('-');
            else printf("%lld", victim);
            printf(" frames=[");
            for (int k = 0; k < frames; k++) {
                if (k) putchar(' ');
                if (k < used) printf("%lld", table[k].page);
                else putchar('-');
            }
            putchar(']');
        }
        if (size) {
            long long offset = r.address % size;
            if (trace) printf(" offset=%lld physical=", offset);
            printf("%lld", (long long)j * size + offset);
        }
        if (trace || size) putchar('\n');
    }
    printf("References: %zu\nPage faults: %zu\nHit ratio: %.6f\n", n, faults, (double)(n-faults)/n);
    free(table);
    return 1;
}

static int read_refs(FILE *in, Ref **refs, size_t *n, int size)
{
    char line[65536];
    int rc;
    size_t capacity = 0;
    while ((rc = read_line(in, line, sizeof line)) > 0) {
        for (char *s = strtok(line, WS); s; s = strtok(NULL, WS)) {
            char *end;
            errno = 0;
            long long x = strtoll(s, &end, 10);
            if (errno || *end || *s < '0' || *s > '9') return 0;
            if (*n == capacity) {
                if (capacity > SIZE_MAX / sizeof(Ref) / 2) return 0;
                capacity = capacity ? 2 * capacity : 64;
                Ref *more = realloc(*refs, capacity * sizeof *more);
                if (!more) return 0;
                *refs = more;
            }
            (*refs)[*n] = (Ref){x, size ? x/size : x, *n, SIZE_MAX};
            (*n)++;
        }
    }
    return rc == 0 && *n;
}

int page_command(int argc, char **argv)
{
    const char *name = NULL;
    int frames = 0, size = 0, pages = 0, trace = 0;
    for (int i = 3; i < argc-1; i++) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--trace") && !trace) trace = 1;
        else if (!strcmp(arg, "--pages") && !pages) pages = 1;
        else if (i+1 >= argc-1) return error_line("Missing page option value");
        else if (!strcmp(arg, "-a") && !name) name = argv[++i];
        else if (!strcmp(arg, "-p") && !size && number(argv[++i], 1, &size)) continue;
        else if (!strcmp(arg, "-f") && !frames && number(argv[++i], 1, &frames)) continue;
        else return error_line("Invalid page option");
    }
    if (!name || !frames || pages == !!size) return error_line("Specify frames and one address mode");
    if (!strcmp(name, "clock")) return error_line("not implemented");
    const char *names[] = {"fifo","lru","opt","lfu"};
    int i = 0;
    while (i < 4 && strcmp(name, names[i])) i++;
    if (i == 4) return error_line("Unknown page policy");

    FILE *in = fopen(argv[argc-1], "r");
    if (!in) return error_line("Cannot read reference file");
    Ref *refs = NULL;
    size_t n = 0;
    int ok = read_refs(in, &refs, &n, size);
    fclose(in);
    if (ok) ok = simulate(refs, n, frames, size, trace, (Policy)i);
    free(refs);
    return ok ? 0 : error_line("Invalid page references");
}
