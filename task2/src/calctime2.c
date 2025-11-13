/*
 * calctime2_rewrite.c
 *
 * Демонстрация периодического цикла с шагом 2 мс в Linux
 * с использованием CLOCK_MONOTONIC и TIMER_ABSTIME.
 *
 * Цели:
 * - Показать использование CLOCK_MONOTONIC и clock_getres
 * - Реализовать стабильный периодический цикл без дрейфа
 * - Собрать статистику интервалов пробуждения (дельт)
 * - Рассчитать min, max, avg и стандартное отклонение
 */

#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define BILLION 1000000000LL
#define MILLION 1000000LL
#define NUM_SAMPLES 5000  // 5000 * 2 ms ≈ 10 секунд эксперимента

// Преобразуем struct timespec в наносекунды
static inline int64_t timespec_to_ns(const struct timespec *ts) {
    return (int64_t)ts->tv_sec * BILLION + ts->tv_nsec;
}

// Преобразуем наносекунды в struct timespec
static inline void ns_to_timespec(int64_t ns, struct timespec *ts) {
    ts->tv_sec = ns / BILLION;
    ts->tv_nsec = ns % BILLION;
}

int main(void) {
    struct timespec res_rt = {0}, res_mono = {0};
    struct timespec t_next = {0}, now = {0};
    const int64_t period_ns = 2 * MILLION;  // 2 мс
    int64_t deltas_ns[NUM_SAMPLES];

    // Сравнение разрешения часов
    if (clock_getres(CLOCK_REALTIME, &res_rt) != 0 ||
        clock_getres(CLOCK_MONOTONIC, &res_mono) != 0) {
        fprintf(stderr, "clock_getres failed: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }
    printf("Clock resolution: REALTIME=%ld ns, MONOTONIC=%ld ns\n",
           res_rt.tv_nsec, res_mono.tv_nsec);

    // Получаем текущее время для старта цикла
    if (clock_gettime(CLOCK_MONOTONIC, &t_next) != 0) {
        fprintf(stderr, "clock_gettime failed: %s\n", strerror(errno));
        return EXIT_FAILURE;
    }

    // Начало следующего периода через один шаг
    int64_t next_ns = timespec_to_ns(&t_next) + period_ns;

    // Основной цикл измерений
    for (int i = 0; i < NUM_SAMPLES; ++i) {
        ns_to_timespec(next_ns, &t_next);

        // Абсолютный сон: стабильный период, без накопления ошибки
        int rc;
        do {
            rc = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &t_next, NULL);
        } while (rc == EINTR);

        if (rc != 0) {
            fprintf(stderr, "clock_nanosleep failed: %s\n", strerror(rc));
            return EXIT_FAILURE;
        }

        if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
            fprintf(stderr, "clock_gettime failed: %s\n", strerror(errno));
            return EXIT_FAILURE;
        }

        // Реальный интервал с предыдущего пробуждения
        int64_t now_ns = timespec_to_ns(&now);
        deltas_ns[i] = now_ns - (next_ns - period_ns);

        // Переходим к следующему моменту времени
        next_ns += period_ns;
    }

    // Вычисление статистики
    int64_t min_ns = INT64_MAX, max_ns = INT64_MIN;
    int64_t sum_ns = 0;
    for (int i = 0; i < NUM_SAMPLES; ++i) {
        if (deltas_ns[i] < min_ns) min_ns = deltas_ns[i];
        if (deltas_ns[i] > max_ns) max_ns = deltas_ns[i];
        sum_ns += deltas_ns[i];
    }
    double avg_ns = (double)sum_ns / NUM_SAMPLES;

    // Стандартное отклонение
    double sum_sq_diff = 0;
    for (int i = 0; i < NUM_SAMPLES; ++i) {
        double diff = deltas_ns[i] - avg_ns;
        sum_sq_diff += diff * diff;
    }
    double std_dev_ns = sqrt(sum_sq_diff / NUM_SAMPLES);

    // Вывод результатов
    printf("\nPeriod statistics over %d samples (target: %" PRId64 " ns):\n",
           NUM_SAMPLES, period_ns);
    printf("  min = %" PRId64 " ns, avg = %.1f ns, max = %" PRId64
           " ns, std_dev = %.1f ns\n",
           min_ns, avg_ns, max_ns, std_dev_ns);

    // Первые 10 измерений для наглядности
    printf("\nFirst 10 samples (delta from previous actual wakeup, ns):\n");
    for (int i = 0; i < 10 && i < NUM_SAMPLES; ++i)
        printf("  sample %d: %" PRId64 "\n", i, deltas_ns[i]);

    return EXIT_SUCCESS;
}
