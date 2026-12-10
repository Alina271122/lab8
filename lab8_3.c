#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <pthread.h>

#define N            5        
#define MEALS        5        
#define THINK_MIN_MS 100      
#define THINK_MAX_MS 400
#define EAT_MIN_MS   100      
#define EAT_MAX_MS   300
#define STARVE_MS    3000     
#define DEADLOCK_GAP_MS 200   

static pthread_mutex_t forks[N];          
static char            fork_state[N + 1]; 
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

static int opt_fix      = 0;
static int opt_deadlock = 0;

static void log_event(int fork_idx, char val, const char *fmt, ...)
{
    struct timespec ts;
    struct tm       tm;
    va_list         ap;

    pthread_mutex_lock(&log_mutex);
    if (fork_idx >= 0)
        fork_state[fork_idx] = val;

    clock_gettime(CLOCK_REALTIME, &ts);
    localtime_r(&ts.tv_sec, &tm);
    printf("%02d:%02d:%02d.%03ld ", tm.tm_hour, tm.tm_min, tm.tm_sec,
           ts.tv_nsec / 1000000L);

    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);

    printf("\nСтан виделок ");
    for (int i = 0; i < N; i++)
        putchar(fork_state[i]);
    printf("\n");
    fflush(stdout);
    pthread_mutex_unlock(&log_mutex);
}

static int rand_ms(unsigned *seed, int lo, int hi)
{
    return lo + (int)(rand_r(seed) % (unsigned)(hi - lo + 1));
}

static void deadline_after_ms(struct timespec *ts, long ms)
{
    clock_gettime(CLOCK_REALTIME, ts);
    ts->tv_sec  += ms / 1000;
    ts->tv_nsec += (ms % 1000) * 1000000L;
    if (ts->tv_nsec >= 1000000000L) {
        ts->tv_sec++;
        ts->tv_nsec -= 1000000000L;
    }
}

static int take_fork(int phil, int fork, const char *side,
                     const struct timespec *deadline)
{
    if (pthread_mutex_trylock(&forks[fork]) != 0) {
        log_event(-1, 0, "Філософ %d не зміг узяти виделку %d (%s).",
                  phil + 1, fork + 1, side);
        if (pthread_mutex_timedlock(&forks[fork], deadline) != 0)
            return -1;
    }
    log_event(fork, 'X', "Філософ %d узяв виделку %d (%s).",
              phil + 1, fork + 1, side);
    return 0;
}

static void put_fork(int phil, int fork, const char *side)
{
    log_event(fork, 'O', "Філософ %d поклав виделку %d (%s).",
              phil + 1, fork + 1, side);
    pthread_mutex_unlock(&forks[fork]);
}

static void *philosopher(void *arg)
{
    int      id    = (int)(long)arg;         
    unsigned seed  = (unsigned)time(NULL) ^ (unsigned)(id * 7919);
    int      left  = id;                      
    int      right = (id + 1) % N;            

    int first = left, second = right;
    const char *s1 = "ліву", *s2 = "праву";
    if (opt_fix && right < left) {
        first = right;  second = left;
        s1 = "праву";   s2 = "ліву";
    }

    for (int meal = 1; meal <= MEALS; meal++) {
        /* ---- думає ---- */
        log_event(-1, 0, "Філософ %d почав думати.", id + 1);
        usleep(rand_ms(&seed, opt_deadlock ? 50 : THINK_MIN_MS,
                              opt_deadlock ? 50 : THINK_MAX_MS) * 1000);

        struct timespec deadline;
        deadline_after_ms(&deadline, STARVE_MS);

        if (take_fork(id, first, s1, &deadline) != 0)
            goto starve;

        if (opt_deadlock)                     
            usleep(DEADLOCK_GAP_MS * 1000);

        if (take_fork(id, second, s2, &deadline) != 0) {
            put_fork(id, first, s1);          
            goto starve;
        }

        log_event(-1, 0, "Філософ %d почав їсти (порція %d з %d).",
                  id + 1, meal, MEALS);
        usleep(rand_ms(&seed, EAT_MIN_MS, EAT_MAX_MS) * 1000);

        put_fork(id, second, s2);
        put_fork(id, first, s1);
        log_event(-1, 0, "Філософ %d закінчив їсти і поклав обидві виделки.", id + 1);
    }
    log_event(-1, 0, "Філософ %d наївся: лапша закінчилась.", id + 1);
    return NULL;

starve:
    log_event(-1, 0, "Філософ %d не дочекався виделок за %d мс і заснув (потік завершено).",
              id + 1, STARVE_MS);
    return NULL;
}

int main(int argc, char **argv)
{
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--fix") == 0)           opt_fix = 1;
        else if (strcmp(argv[i], "--deadlock") == 0) opt_deadlock = 1;
        else {
            fprintf(stderr, "Використання: %s [--fix] [--deadlock]\n", argv[0]);
            return EXIT_FAILURE;
        }
    }

    for (int i = 0; i < N; i++) {
        pthread_mutex_init(&forks[i], NULL);
        fork_state[i] = 'O';
    }
    fork_state[N] = '\0';

    pthread_t th[N];
    for (long i = 0; i < N; i++)
        pthread_create(&th[i], NULL, philosopher, (void *)i);
    for (int i = 0; i < N; i++)
        pthread_join(th[i], NULL);

    for (int i = 0; i < N; i++)
        pthread_mutex_destroy(&forks[i]);
    printf("Усі потоки завершено.\n");
    return EXIT_SUCCESS;
}
