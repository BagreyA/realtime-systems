/*
 * timeout_demo.c
 *
 * Демонстрация разных стратегий ожидания с таймаутом.
 *
 * Подходы:
 * 1. poll()          - ожидание на файловом дескрипторе
 * 2. pthread_cond     - межпоточное ожидание на условной переменной
 * 3. mq_timedreceive  - межпроцессное/межпоточное ожидание на POSIX очереди
 * 4. ppoll()          - атомарное ожидание на fd с разблокировкой сигнала
 */

#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <pthread.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

//////////////////////////
// 1. pthread_cond_timedwait
//////////////////////////
static pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static int event_ready = 0;

static void abs_time_after_ms(struct timespec *ts, int ms) {
    clock_gettime(CLOCK_REALTIME, ts);
    ts->tv_sec += ms / 1000;
    ts->tv_nsec += (ms % 1000) * 1000000L;
    if (ts->tv_nsec >= 1000000000L) {
        ts->tv_sec++;
        ts->tv_nsec -= 1000000000L;
    }
}

static void *producer_thread(void *arg) {
    (void)arg;
    usleep(200 * 1000); // 200 ms
    pthread_mutex_lock(&mtx);
    event_ready = 1;
    pthread_cond_signal(&cv);
    pthread_mutex_unlock(&mtx);
    return NULL;
}

static void demo_condvar(void) {
    printf("\n--- pthread_cond_timedwait demo ---\n");

    pthread_mutex_lock(&mtx);
    struct timespec ts;
    abs_time_after_ms(&ts, 100);
    int rc = pthread_cond_timedwait(&cv, &mtx, &ts);
    if (rc == ETIMEDOUT) printf("[CONDVAR] Timed out as expected\n");
    pthread_mutex_unlock(&mtx);

    pthread_t th;
    pthread_create(&th, NULL, producer_thread, NULL);

    pthread_mutex_lock(&mtx);
    abs_time_after_ms(&ts, 1000);
    while (!event_ready && rc != ETIMEDOUT) {
        rc = pthread_cond_timedwait(&cv, &mtx, &ts);
    }
    if (event_ready) printf("[CONDVAR] Condition signaled successfully\n");
    pthread_mutex_unlock(&mtx);

    pthread_join(th, NULL);
}

//////////////////////////
// 2. poll()
//////////////////////////
static void *writer_thread(void *arg) {
    int fd = *(int *)arg;
    usleep(200 * 1000); // 200 ms
    write(fd, "X", 1);
    return NULL;
}

static void demo_poll(void) {
    printf("\n--- poll() demo ---\n");
    int fds[2];
    pipe(fds);
    struct pollfd pfd = {.fd = fds[0], .events = POLLIN};

    int rc = poll(&pfd, 1, 300);
    if (rc == 0) printf("[POLL] Timed out as expected\n");

    pthread_t th;
    pthread_create(&th, NULL, writer_thread, &fds[1]);

    rc = poll(&pfd, 1, 1000);
    if (rc > 0 && (pfd.revents & POLLIN)) {
        char c;
        read(fds[0], &c, 1);
        printf("[POLL] Received byte '%c' within timeout\n", c);
    }

    pthread_join(th, NULL);
    close(fds[0]); close(fds[1]);
}

//////////////////////////
// 3. mq_timedreceive
//////////////////////////
static const char *QNAME = "/rt_timeout_demo_mq";

static void *mq_sender(void *arg) {
    mqd_t mq = *(mqd_t *)arg;
    usleep(300 * 1000); // 300 ms
    mq_send(mq, "H", 2, 0);
    return NULL;
}

static void demo_mq(void) {
    printf("\n--- mq_timedreceive demo ---\n");

    struct mq_attr attr = {0};
    attr.mq_maxmsg = 10; attr.mq_msgsize = 16;
    mqd_t mq = mq_open(QNAME, O_CREAT | O_RDWR | O_CLOEXEC, 0600, &attr);

    char buf[16];
    struct timespec ts;
    abs_time_after_ms(&ts, 100);
    ssize_t n = mq_timedreceive(mq, buf, sizeof(buf), NULL, &ts);
    if (n < 0 && errno == ETIMEDOUT) printf("[MQ] Timed out as expected\n");

    pthread_t th;
    pthread_create(&th, NULL, mq_sender, &mq);

    abs_time_after_ms(&ts, 1000);
    n = mq_timedreceive(mq, buf, sizeof(buf), NULL, &ts);
    if (n >= 0) printf("[MQ] Successfully received '%.*s'\n", (int)n, buf);

    pthread_join(th, NULL);
    mq_close(mq);
    mq_unlink(QNAME);
}

//////////////////////////
// 4. ppoll() с атомарной разблокировкой сигнала
//////////////////////////
static volatile sig_atomic_t signal_received = 0;
static void sig_handler(int signum) { (void)signum; signal_received = 1; }

static void *signal_sender(void *arg) {
    pthread_t main_tid = *(pthread_t *)arg;
    sleep(1);
    pthread_kill(main_tid, SIGUSR1);
    return NULL;
}

static void demo_ppoll(void) {
    printf("\n--- ppoll() demo ---\n");

    struct sigaction sa = {0};
    sa.sa_handler = sig_handler;
    sigaction(SIGUSR1, &sa, NULL);

    sigset_t blocked, orig;
    sigemptyset(&blocked);
    sigaddset(&blocked, SIGUSR1);
    pthread_sigmask(SIG_BLOCK, &blocked, &orig);

    int fds[2];
    if (pipe(fds) != 0) { perror("pipe"); return; } // обработка ошибки

    struct pollfd pfd = {.fd = fds[0], .events = POLLIN};

    pthread_t th;
    pthread_t main_tid = pthread_self();              // сохраняем идентификатор главного потока
    if (pthread_create(&th, NULL, signal_sender, &main_tid) != 0) {
        perror("pthread_create"); return;
    }

    struct timespec timeout = {.tv_sec = 5, .tv_nsec = 0};
    int rc = ppoll(&pfd, 1, &timeout, &orig);
    if (rc == -1 && errno == EINTR) printf("[PPOLL] Interrupted by signal as expected\n");
    if (signal_received) printf("[PPOLL] Signal handler executed\n");

    pthread_join(th, NULL);
    close(fds[0]); close(fds[1]);
}

//////////////////////////
// main
//////////////////////////
int main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);

    demo_condvar();
    demo_poll();
    demo_mq();
    demo_ppoll();

    return 0;
}
