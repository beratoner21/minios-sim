#ifndef MINIOS_MEMORY_H
#define MINIOS_MEMORY_H
typedef enum { FIRST, BEST, WORST, NEXT } Fit;
typedef struct Block Block;
typedef struct {
    Block *head;
    int capacity, cursor;
} Memory;
int memory_init(Memory *mem, int capacity);
void memory_destroy(Memory *mem);
/* Returns the base address, -1 if full, or -2 for an invalid request. */
int reserve(Memory *mem, Fit fit, const char *pid, int size);
int release(Memory *mem, const char *pid);
int alloc_command(int argc, char **argv);
#endif
