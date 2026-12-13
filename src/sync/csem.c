#include "csem.h"
#include "common.h"

void csem_init(csem_t *s, unsigned count)
{
    check_thread(pthread_mutex_init(&s->mutex, NULL));
    check_thread(pthread_cond_init(&s->ready, NULL));
    s->count = count;
}

void csem_wait(csem_t *s)
{
    check_thread(pthread_mutex_lock(&s->mutex));
    while (!s->count)
        check_thread(pthread_cond_wait(&s->ready, &s->mutex));
    s->count--;
    check_thread(pthread_mutex_unlock(&s->mutex));
}

void csem_post(csem_t *s)
{
    check_thread(pthread_mutex_lock(&s->mutex));
    s->count++;
    check_thread(pthread_cond_signal(&s->ready));
    check_thread(pthread_mutex_unlock(&s->mutex));
}

void csem_destroy(csem_t *s)
{
    check_thread(pthread_cond_destroy(&s->ready));
    check_thread(pthread_mutex_destroy(&s->mutex));
}
