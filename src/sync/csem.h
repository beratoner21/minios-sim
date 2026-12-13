#ifndef MINIOS_CSEM_H
#define MINIOS_CSEM_H
#include <pthread.h>
typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t ready;
    unsigned count;
} csem_t;

void csem_init(csem_t *s, unsigned count);
void csem_wait(csem_t *s);
void csem_post(csem_t *s);
void csem_destroy(csem_t *s);
#endif
