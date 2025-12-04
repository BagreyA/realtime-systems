#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <sched.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

#define ITERATIONS 1000
#define MATRIX_SIZE 10

// CPU-bound функция: умножение матриц
void multiply_matrices(double a[MATRIX_SIZE][MATRIX_SIZE], 
                       double b[MATRIX_SIZE][MATRIX_SIZE],
                       double c[MATRIX_SIZE][MATRIX_SIZE]) {
    for (int i = 0; i < MATRIX_SIZE; i++)
        for (int j = 0; j < MATRIX_SIZE; j++) {
            c[i][j] = 0.0;
            for (int k = 0; k < MATRIX_SIZE; k++)
                c[i][j] += a[i][k] * b[k][j];
        }
}

int main() {
    double a[MATRIX_SIZE][MATRIX_SIZE];
    double b[MATRIX_SIZE][MATRIX_SIZE];
    double c[MATRIX_SIZE][MATRIX_SIZE];

    // Инициализация матриц случайными числами
    for (int i = 0; i < MATRIX_SIZE; i++)
        for (int j = 0; j < MATRIX_SIZE; j++) {
            a[i][j] = drand48();
            b[i][j] = drand48();
        }

    struct timespec start, end;
    double min_time = 1e9, max_time = 0, sum_time = 0;

    // Установка реального времени SCHED_FIFO
    struct sched_param param;
    param.sched_priority = 50;
    if (sched_setscheduler(0, SCHED_FIFO, &param) == -1) {
        perror("sched_setscheduler");
        exit(1);
    }

    // ==========================
    // Привязка процесса к ядру №1
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(1, &cpuset); // ядро №1
    if (sched_setaffinity(0, sizeof(cpu_set_t), &cpuset) != 0) {
        perror("sched_setaffinity");
        exit(1);
    }
    // ==========================

    // Основной цикл измерений
    for (int i = 0; i < ITERATIONS; i++) {
        clock_gettime(CLOCK_MONOTONIC, &start);
        multiply_matrices(a, b, c);
        clock_gettime(CLOCK_MONOTONIC, &end);

        double duration = (end.tv_sec - start.tv_sec) * 1e6 +
                          (end.tv_nsec - start.tv_nsec) / 1e3; // микросекунды
        if (duration < min_time) min_time = duration;
        if (duration > max_time) max_time = duration;
        sum_time += duration;
    }

    printf("Min time: %.2f us\n", min_time);
    printf("Max time: %.2f us\n", max_time);
    printf("Average time: %.2f us\n", sum_time / ITERATIONS);
    printf("Jitter (max-min): %.2f us\n", max_time - min_time);

    return 0;
}
