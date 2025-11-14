#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <time.h>
#include <sys/resource.h>

#define ARRAY_SIZE (512 * 1024 * 1024)
#define PAGE_SIZE 4096
#define ITERATIONS 1000

int main() {
    // Блокируем всю память процесса
    if (mlockall(MCL_CURRENT | MCL_FUTURE) != 0) {
        perror("mlockall");
        return 1;
    }

    char *array = malloc(ARRAY_SIZE);
    if (!array) { perror("malloc"); return 1; }

    // "Прогрев" памяти
    for (size_t i = 0; i < ARRAY_SIZE; i += PAGE_SIZE) {
        array[i] = 0;
    }

    struct rusage usage_start, usage_end;
    struct timespec ts_start, ts_end;

    for (int i = 0; i < ITERATIONS; i++) {
        clock_gettime(CLOCK_MONOTONIC, &ts_start);
        array[i * PAGE_SIZE % ARRAY_SIZE] = i % 256;
        clock_gettime(CLOCK_MONOTONIC, &ts_end);

        getrusage(RUSAGE_SELF, &usage_end);

        long latency_ns = (ts_end.tv_sec - ts_start.tv_sec) * 1e9 + (ts_end.tv_nsec - ts_start.tv_nsec);
        long minor_faults = usage_end.ru_minflt - usage_start.ru_minflt;
        long major_faults = usage_end.ru_majflt - usage_start.ru_majflt;

        printf("%d\t%ld\t%ld\t%ld\n", i, latency_ns, minor_faults, major_faults);
        usage_start = usage_end;
    }

    free(array);
    return 0;
}
