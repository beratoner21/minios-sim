#include "sched/sched.h"
#include "mem/memory.h"
#include "mem/page.h"
#include "run/kernel.h"
#include "sync/race.h"
#include "sync/pc.h"
#include "sync/philo.h"
#include "sync/smokers.h"
#include "variant.h"
#include "deadlock/bank.h"
#include "deadlock/detect.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

/* A timed-out worker may hold a lock. Avoid stdio and exit handlers. */
static void time_limit(int sig)
{
    (void)sig;
    static const char message[] = "Command time limit reached\n";
    ssize_t written = write(STDERR_FILENO, message, sizeof message - 1);
    (void)written;
    _exit(1);
}

int main(int argc, char *argv[])
{
    struct sigaction limit = {0};
    limit.sa_handler = time_limit;
    if (sigemptyset(&limit.sa_mask) || sigaction(SIGALRM, &limit, NULL)) {
        perror("sigaction");
        return 1;
    }
    alarm(29);  /* Leave a margin before the 30-second limit. */

    if (argc >= 3 && !strcmp(argv[1], "sync") && !strcmp(argv[2], "race"))
        return sync_race_command(argc, argv);
    if (argc >= 3 && !strcmp(argv[1], "sync") && !strcmp(argv[2], "pc"))
        return pc_command(argc, argv);
    if (argc >= 3 && !strcmp(argv[1], "sync") && !strcmp(argv[2], "philo"))
        return philo_command(argc, argv);
    if (argc >= 3 && !strcmp(argv[1], "sync") && !strcmp(argv[2], "smokers"))
        return smokers_command(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "variant"))
        return variant_command(argc, argv);
    if (argc >= 3 && !strcmp(argv[1], "sync") &&
        (!strcmp(argv[2], "rw") || !strcmp(argv[2], "barber"))) {
        fputs("not implemented\n", stderr);
        return 1;
    }
    if (argc >= 3 && !strcmp(argv[1], "deadlock") && !strcmp(argv[2], "bank"))
        return bank_command(argc, argv);
    if (argc >= 3 && !strcmp(argv[1], "deadlock") && !strcmp(argv[2], "detect"))
        return detect_command(argc, argv);

    if (argc >= 3 && !strcmp(argv[1], "mem") && !strcmp(argv[2], "alloc"))
        return alloc_command(argc, argv);
    if (argc >= 3 && !strcmp(argv[1], "mem") && !strcmp(argv[2], "page"))
        return page_command(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "sched"))
        return sched_command(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "run"))
        return run_command(argc, argv);
    if (argc >= 2 && !strcmp(argv[1], "fs")) {
        fputs("not implemented\n", stderr);
        return 1;
    }
    fputs("Invalid command\n", stderr);
    return 1;
}
