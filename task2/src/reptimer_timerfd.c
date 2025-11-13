/*
 * reptimer_timerfd.c
 *
 * Демонстрация периодического таймера с использованием timerfd.
 *
 * Цели:
 * - Создать периодический таймер через timerfd (без сигналов)
 * - Первое срабатывание через 5 секунд, далее каждые 1.5 секунды
 * - В цикле выводить количество истечений и текущее время
 *
 * Примечание:
 * timerfd интегрируется с epoll/poll/select, что удобно для асинхронного
 * мониторинга нескольких событий одновременно.
 */

#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifdef __linux__
#include <sys/timerfd.h>
#endif

#ifdef __linux__

int main(void) {
    int tfd;
    struct itimerspec its;
    struct timespec now;
    uint64_t expirations;
    const int iterations_to_run = 5;

    setvbuf(stdout, NULL, _IOLBF, 0); // Линейная буферизация для stdout

    // Создаём таймер, используя CLOCK_MONOTONIC
    // TFD_CLOEXEC — дескриптор не наследуется дочерними процессами
    tfd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC);
    if (tfd == -1) {
        perror("timerfd_create failed");
        return EXIT_FAILURE;
    }

    // Первое срабатывание через 5 секунд
    its.it_value.tv_sec = 5;
    its.it_value.tv_nsec = 0;

    // Периодические срабатывания: 1.5 секунды
    its.it_interval.tv_sec = 1;
    its.it_interval.tv_nsec = 500000000; // 0.5 секунды = 500 млн. нс

    if (timerfd_settime(tfd, 0, &its, NULL) == -1) {
        perror("timerfd_settime failed");
        close(tfd);
        return EXIT_FAILURE;
    }

    printf("Timer configured. Waiting for %d expirations...\n", iterations_to_run);

    for (int i = 0; i < iterations_to_run; ++i) {
        // read() блокируется до следующего срабатывания таймера
        ssize_t rd = read(tfd, &expirations, sizeof(expirations));
        if (rd < 0) {
            if (errno == EINTR) { // Прерван сигналом, повторяем
                --i;
                continue;
            }
            perror("read(timerfd) failed");
            close(tfd);
            return EXIT_FAILURE;
        }

        if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
            perror("clock_gettime failed");
            close(tfd);
            return EXIT_FAILURE;
        }

        printf("Timer expired! Timestamp: [%ld.%09ld], expirations counter: %" PRIu64 "\n",
               now.tv_sec, now.tv_nsec, expirations);
    }

    close(tfd);
    return EXIT_SUCCESS;
}

#else

int main(void) {
    printf("reptimer_timerfd: Linux-only example (timerfd not available on this platform)\n");
    return 0;
}

#endif

/*
 * Сравнение clock_nanosleep и timerfd:
 *
 * - clock_nanosleep:
 *   + Простое использование для одиночных или периодических задержек
 *   + Удобно для "blocking loops" с фиксированным периодом
 *   - Не интегрируется с epoll/poll/select
 *
 * - timerfd:
 *   + Таймер представлен как файловый дескриптор
 *   + Можно интегрировать с epoll, select, poll — удобно для event-driven приложений
 *   + Можно обрабатывать несколько таймеров и I/O одновременно
 *   - Требует использования read() и структуры itimerspec
 *
 * Вывод:
 * - Для простого периодического цикла clock_nanosleep подходит лучше
 * - Для асинхронных событий, нескольких таймеров и интеграции с I/O — timerfd предпочтительнее
 */
