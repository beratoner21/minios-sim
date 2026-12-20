#ifndef MINIOS_BANK_H
#define MINIOS_BANK_H
#include "state.h"
typedef enum { GRANT, EXCEEDS, UNAVAILABLE, UNSAFE } Decision;
Decision bank_request(State *s, int id, long long *r);
void transfer(State *s, int id, long long *r, int sign);
int bank_command(int argc, char **argv);
#endif
