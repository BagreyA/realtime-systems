#include "mempool.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define BLOCK_SIZE 64
#define BLOCK_COUNT 100000
#define ITER 1000000

// Функция для вычисления разницы времени в наносекундах
long time_diff_ns(struct timespec *start, struct timespec *end) {
    return (end->tv_sec - start->tv_sec) * 1e9 + (end->tv_nsec - start->tv_nsec);
}

// Бенчмарк для пула памяти
void benchmark_pool(pool_t *pool) {
    FILE *pool_log = fopen("pool_latencies.log", "w");
    if (!pool_log) { perror("fopen"); return; }

    struct timespec start, end;
    long max_latency = 0;
    long min_latency = 1e12;

    for (int i = 0; i < ITER; i++) {
        clock_gettime(CLOCK_MONOTONIC, &start);

        char *b = (char*)pool_alloc(pool);
        b[0] = i % 256;
        pool_free(pool, b);

        clock_gettime(CLOCK_MONOTONIC, &end);

        long latency = time_diff_ns(&start, &end);
        if (latency > max_latency) max_latency = latency;
        if (latency < min_latency) min_latency = latency;

        fprintf(pool_log, "%ld\n", latency);
    }

    fclose(pool_log);

    printf("Pool memory: max latency = %ld ns, min latency = %ld ns, jitter = %ld ns\n",
           max_latency, min_latency, max_latency - min_latency);
}

void benchmark_malloc() {
    FILE *malloc_log = fopen("malloc_latencies.log", "w");
    if (!malloc_log) { perror("fopen"); return; }

    struct timespec start, end;
    long max_latency = 0;
    long min_latency = 1e12;

    for (int i = 0; i < ITER; i++) {
        clock_gettime(CLOCK_MONOTONIC, &start);

        char *b = (char*)malloc(BLOCK_SIZE);
        b[0] = i % 256;
        free(b);

        clock_gettime(CLOCK_MONOTONIC, &end);

        long latency = time_diff_ns(&start, &end);
        if (latency > max_latency) max_latency = latency;
        if (latency < min_latency) min_latency = latency;

        fprintf(malloc_log, "%ld\n", latency);
    }

    fclose(malloc_log);

    printf("Malloc/free: max latency = %ld ns, min latency = %ld ns, jitter = %ld ns\n",
           max_latency, min_latency, max_latency - min_latency);
}

int main() {
    printf("Starting benchmark with %d iterations...\n", ITER);

    // Создаем пул
    pool_t *pool = pool_create(BLOCK_SIZE, BLOCK_COUNT);
    if (!pool) {
        fprintf(stderr, "Failed to create memory pool\n");
        return 1;
    }

    benchmark_pool(pool);
    benchmark_malloc();

    pool_destroy(pool);
    return 0;
}