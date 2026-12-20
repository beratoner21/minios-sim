#include "memory.h"
#include "../common/input.h"

/* Address ordered, disjoint half-open intervals. Empty pid denotes a hole. */
struct Block {
    int base, size;
    char pid[32];
    Block *next;
};

int memory_init(Memory *mem, int capacity)
{
    *mem = (Memory){.capacity = capacity, .head = calloc(1, sizeof(Block))};
    if (!mem->head) return 0;
    mem->head->size = capacity;
    return 1;
}

void memory_destroy(Memory *mem)
{
    while (mem->head) {
        Block *old = mem->head;
        mem->head = old->next;
        free(old);
    }
}

int reserve(Memory *mem, Fit fit, const char *pid, int size)
{
    Block *hole = NULL, *wrap = NULL;
    int at = 0;
    if (size <= 0 || !pid[0] || strlen(pid) >= sizeof hole->pid ||
        !strcmp(pid, "FREE")) return -2;
    for (Block *b = mem->head; b; b = b->next) {
        if (!strcmp(b->pid, pid)) return -2;
        if (*b->pid || b->size < size) continue;
        if (fit == NEXT) {
            if (!wrap) wrap = b;
            int start = b->base > mem->cursor ? b->base : mem->cursor;
            if (!hole && b->base + b->size - start >= size) {
                hole = b;
                at = start;
            }
        } else if (!hole || (fit == BEST && b->size < hole->size) ||
                            (fit == WORST && b->size > hole->size)) {
            hole = b;
            at = b->base;
        }
    }
    if (!hole && wrap) {
        hole = wrap;
        at = hole->base;
    }
    if (!hole) return -1;

    int left = at - hole->base, right = hole->size - left - size;
    Block *used = left ? calloc(1, sizeof *used) : hole;
    Block *tail = right ? calloc(1, sizeof *tail) : NULL;
    if (!used || (right && !tail)) {
        if (left) free(used);
        free(tail);
        return -2;
    }
    Block *after = hole->next;
    if (left) {
        hole->size = left;
        hole->next = used;
    }
    if (right) *tail = (Block){.base = at + size, .size = right, .next = after};
    *used = (Block){.base = at, .size = size, .next = right ? tail : after};
    strcpy(used->pid, pid);
    mem->cursor = (at + size) % mem->capacity;
    return at;
}

int release(Memory *mem, const char *pid)
{
    Block *prev = NULL, *b = mem->head;
    while (b && strcmp(b->pid, pid)) {
        prev = b;
        b = b->next;
    }
    if (!b) return 0;
    *b->pid = 0;
    if (prev && !*prev->pid) b = prev;
    while (b->next && !*b->next->pid) {
        Block *other = b->next;
        b->size += other->size;
        b->next = other->next;
        free(other);
    }
    return 1;
}

static void report(const Memory *mem, int failed)
{
    int holes = 0, total = 0, largest = 0;
    for (Block *b = mem->head; b; b = b->next) {
        if (*b->pid) continue;
        holes++;
        total += b->size;
        if (b->size > largest) largest = b->size;
    }
    printf("Failed requests: %d\nTotal free: %d\nLargest hole: %d\nHoles: %d\n"
           "External fragmentation: %.6f\n", failed, total, largest, holes,
           total ? 1.0 - (double)largest / total : 0.0);
}

static int requests(FILE *in, Memory *mem, Fit fit)
{
    char row[4096];
    int status, seen = 0, failed = 0;
    while ((status = read_line(in, row, sizeof row)) > 0) {
        char *op = strtok(row, WS);
        if (!op) continue;
        char *pid = strtok(NULL, WS);
        if (!pid) return 0;
        if (!strcmp(op, "A")) {
            int size;
            if (!number(strtok(NULL, WS), 1, &size) || strtok(NULL, WS)) return 0;
            int rc = reserve(mem, fit, pid, size);
            if (rc == -2) return 0;
            if (rc == -1) {
                printf("FAIL A %s %d\n", pid, size);
                failed++;
            }
        } else if (strcmp(op, "F") || strtok(NULL, WS) || !release(mem, pid)) {
            return 0;
        }
        seen = 1;
        for (Block *b = mem->head; b; b = b->next)
            printf("[%d-%d %s]", b->base, b->base+b->size-1, *b->pid ? b->pid : "FREE");
        putchar('\n');
    }
    if (status < 0 || !seen) return 0;
    report(mem, failed);
    return 1;
}

int alloc_command(int argc, char **argv)
{
    int capacity = 0;
    const char *name = NULL;
    for (int i = 3; i < argc-1; i += 2) {
        if (i+1 >= argc-1) return error_line("Missing allocation option value");
        if (!strcmp(argv[i], "-a") && !name) name = argv[i+1];
        else if (!strcmp(argv[i], "-m") && !capacity && number(argv[i+1], 1, &capacity)) continue;
        else return error_line("Invalid allocation option");
    }
    if (!name || !capacity) return error_line("Missing allocation options");
    if (!strcmp(name, "buddy")) return error_line("not implemented");
    const char *names[] = {"first", "best", "worst", "next"};
    int i = 0;
    while (i < 4 && strcmp(name, names[i])) i++;
    if (i == 4) return error_line("Invalid allocation policy");
    FILE *in = fopen(argv[argc-1], "r");
    if (!in) return error_line("Cannot read allocation file");
    Memory mem;
    int ok = memory_init(&mem, capacity) && requests(in, &mem, (Fit)i);
    memory_destroy(&mem);
    fclose(in);
    return ok ? 0 : error_line("Invalid allocation request");
}
