#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <inttypes.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>

#ifndef __linux__
int main(void) {
    printf("sched_fifo_jitter: Linux-only example (SCHED_FIFO not available)\n");
    return 0;
}
#else

struct results {
    int64_t min;
    double avg;
    int64_t p99;
    int64_t max;
};

struct stage {
    const char *label;
    int use_realtime; // SCHED_FIFO
    int cpu_pin;      // CPU affinity
    int lock_mem;     // mlockall
};

static int compare_i64(const void *a, const void *b) {
    int64_t va = *(const int64_t *)a;
    int64_t vb = *(const int64_t *)b;
    return (va > vb) - (va < vb);
}

static inline int64_t ts_to_ns(const struct timespec *ts) {
    return (int64_t)ts->tv_sec * 1000000000LL + ts->tv_nsec;
}

static inline void ns_to_ts(int64_t ns, struct timespec *ts) {
    ts->tv_sec = ns / 1000000000LL;
    ts->tv_nsec = ns % 1000000000LL;
}

void measure_jitter(struct stage *stage, struct results *res) {
    const int64_t period = 2 * 1000000LL; /* 2ms */
    const int samples = 5000;
    int64_t deltas[samples];

    // Настройка этапа
    if (stage->use_realtime) {
        struct sched_param sp = {.sched_priority = 50};
        if (sched_setscheduler(0, SCHED_FIFO, &sp) != 0)
            perror("sched_setscheduler failed");
    }
    if (stage->lock_mem)
        if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0)
            perror("mlockall failed");
    if (stage->cpu_pin) {
        cpu_set_t cpu_set;
        CPU_ZERO(&cpu_set);
        long n_cpus = sysconf(_SC_NPROCESSORS_ONLN);
        CPU_SET(n_cpus - 1, &cpu_set);
        if (pthread_setaffinity_np(pthread_self(), sizeof(cpu_set), &cpu_set) != 0)
            perror("pthread_setaffinity_np failed");
    }

    struct timespec next;
    clock_gettime(CLOCK_MONOTONIC, &next);
    int64_t next_ns = ts_to_ns(&next) + period;

    for (int i = 0; i < samples; ++i) {
        ns_to_ts(next_ns, &next);
        int rc;
        do {
            rc = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
        } while (rc == EINTR);
        if (rc != 0) {
            fprintf(stderr, "clock_nanosleep: %s\n", strerror(rc));
            exit(EXIT_FAILURE);
        }

        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        deltas[i] = ts_to_ns(&now) - next_ns;
        next_ns += period;
    }

    // Статистика
    qsort(deltas, samples, sizeof(int64_t), compare_i64);
    res->min = deltas[0];
    res->max = deltas[samples - 1];
    res->p99 = deltas[(samples * 99) / 100];
    int64_t sum = 0;
    for (int i = 0; i < samples; ++i) sum += deltas[i];
    res->avg = (double)sum / samples;
}

int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);

    struct stage stages[] = {
        {"0. SCHED_OTHER, no CPU, no mlock", 0, 0, 0},
        {"1. SCHED_FIFO only", 1, 0, 0},
        {"2. SCHED_FIFO + CPU pinning", 1, 1, 0},
        {"3. SCHED_FIFO + CPU pinning + mlockall", 1, 1, 1}
    };
    const int num_stages = sizeof(stages)/sizeof(stages[0]);
    struct results results[num_stages];

    // Измеряем джиттер по этапам
    for (int i = 0; i < num_stages; ++i) {
        printf("Running stage: %s\n", stages[i].label);
        measure_jitter(&stages[i], &results[i]);
    }

    printf("\nJitter statistics (2ms period, %d samples):\n", 5000);
    printf("%-50s %-15s %-15s %-15s %-15s\n", "Scenario", "min(ns)", "avg(ns)", "99th(ns)", "max(ns)");
    for (int i = 0; i < num_stages; ++i) {
        printf("%-50s %-15" PRId64 " %-15.1f %-15" PRId64 " %-15" PRId64 "\n",
               stages[i].label,
               results[i].min,
               results[i].avg,
               results[i].p99,
               results[i].max);
    }

    return 0;
}
#endif
