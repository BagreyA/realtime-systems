#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <time.h>
#include <pthread.h>
#include <sys/select.h>
#include "common.h"

/* --- глобальные переменные --- */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

/* кнопки */
static int ped_req_ns = 0;
static int ped_req_ew = 0;
static int emergency_mode = 0;

/* перекрестки */
static intersection_t X1 = {0, 10};  // 4 направления
static intersection_t X2 = {0, 10};  // 2 направления

/* количество машин, которые проходят за один зелёный */
#define MAX_PASS 2
#define OVERLOAD_PASS 4

/* синхронизация */
static int wake_pipe[2];
static timer_t main_timer;
static fsm_state_t current_state = STATE_NS_GREEN;

/* --- утилита времени --- */
static long diff_ms(struct timespec a, struct timespec b) {
    return (b.tv_sec - a.tv_sec) * 1000 + (b.tv_nsec - a.tv_nsec) / 1000000;
}

/* --- печать очередей --- */
static void print_intersections() {
    printf("[X1] очередь=%d %s\n",
           X1.queue_length,
           X1.queue_length > X1.max_length ? "(ПЕРЕПОЛНЕНИЕ!)" : "");
    printf("[X2] очередь=%d %s\n",
           X2.queue_length,
           X2.queue_length > X2.max_length ? "(ПЕРЕПОЛНЕНИЕ!)" : "");
}

/* очистка очереди при зелёном */
static void clear_intersection(intersection_t *x, const char *name) {
    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    if (x->queue_length > 0) {
        long elapsed = diff_ms(x->last_clear, now);
        int pass = MAX_PASS;

        if (x->queue_length > 4) {  // перегруз
            pass = OVERLOAD_PASS;
        }

        if (pass > x->queue_length) pass = x->queue_length;

        printf("[ПРОЕЗД] %s пропустил %d машин за %ld мс\n",
               name, pass, elapsed);

        x->queue_length -= pass;
    }

    x->last_clear = now;
}

/* --- печать состояния --- */
static void print_state(fsm_state_t s) {
    const char *ns = "КРАСНЫЙ";
    const char *ew = "КРАСНЫЙ";
    const char *ped = "НЕ ИДТИ";

    switch (s) {
        case STATE_NS_GREEN: ns = "ЗЕЛЁНЫЙ"; break;
        case STATE_NS_YELLOW: ns = "ЖЁЛТЫЙ"; break;
        case STATE_EW_GREEN: ew = "ЗЕЛЁНЫЙ"; break;
        case STATE_EW_YELLOW: ew = "ЖЁЛТЫЙ"; break;
        case STATE_PED_CROSS: ped = "ИДТИ"; break;
        case STATE_ALL_RED: break;
    }

    printf("\n=== СОСТОЯНИЕ: %s ===\n",
           s==STATE_NS_GREEN?"NS — ЗЕЛЁНЫЙ":
           s==STATE_NS_YELLOW?"NS — ЖЁЛТЫЙ":
           s==STATE_EW_GREEN?"EW — ЗЕЛЁНЫЙ":
           s==STATE_EW_YELLOW?"EW — ЖЁЛТЫЙ":
           s==STATE_PED_CROSS?"ПЕШЕХОДНЫЙ ПЕРЕХОД":"ВСЁ КРАСНОЕ");

    printf("NS=%s  EW=%s  ПЕШЕХОД=%s  АВАРИЯ=%s\n",
           ns, ew, ped, emergency_mode?"ВКЛ":"ВЫКЛ");

    print_intersections();
}

/* --- обработчик таймера --- */
static void timer_handler(int sig, siginfo_t *si, void *u) {
    (void)sig; (void)si; (void)u;
    char c = 'T';
    write(wake_pipe[1], &c, 1);
}

static void timer_set(int sec) {
    struct itimerspec its = {0};
    its.it_value.tv_sec = sec;
    timer_settime(main_timer, 0, &its, NULL);
}

/* --- поток контроллера --- */
static void *controller_thread(void *arg) {
    fd_set rfds;
    int maxfd = wake_pipe[0];

    pthread_mutex_lock(&lock);
    clock_gettime(CLOCK_MONOTONIC, &X1.last_clear);
    clock_gettime(CLOCK_MONOTONIC, &X2.last_clear);
    current_state = STATE_NS_GREEN;

    printf("Система управления светофором запущена.\n");
    print_state(current_state);
    timer_set(DURATION_GREEN);
    pthread_mutex_unlock(&lock);

    while (1) {
        FD_ZERO(&rfds);
        FD_SET(wake_pipe[0], &rfds);

        select(maxfd+1, &rfds, NULL, NULL, NULL);

        char buf[64];
        read(wake_pipe[0], buf, sizeof(buf));

        pthread_mutex_lock(&lock);

        if (emergency_mode) {
            current_state = STATE_ALL_RED;
            timer_set(0);
            print_state(current_state);
            pthread_mutex_unlock(&lock);
            continue;
        }

        switch (current_state) {
            case STATE_NS_GREEN:
                clear_intersection(&X1, "X1");  // 4 направления
                current_state = STATE_NS_YELLOW;
                timer_set(DURATION_YELLOW);
                break;

            case STATE_NS_YELLOW:
                if (ped_req_ns || ped_req_ew) {
                    current_state = STATE_PED_CROSS;
                    ped_req_ns = ped_req_ew = 0;
                    timer_set(DURATION_PED);
                } else {
                    current_state = STATE_EW_GREEN;
                    timer_set(DURATION_GREEN);
                }
                break;

            case STATE_EW_GREEN:
                clear_intersection(&X2, "X2");  // 2 направления
                current_state = STATE_EW_YELLOW;
                timer_set(DURATION_YELLOW);
                break;

            case STATE_EW_YELLOW:
                if (ped_req_ns || ped_req_ew) {
                    current_state = STATE_PED_CROSS;
                    ped_req_ns = ped_req_ew = 0;
                    timer_set(DURATION_PED);
                } else {
                    current_state = STATE_NS_GREEN;
                    timer_set(DURATION_GREEN);
                }
                break;

            case STATE_PED_CROSS:
                current_state = STATE_NS_GREEN;
                timer_set(DURATION_GREEN);
                break;

            case STATE_ALL_RED:
                current_state = STATE_NS_GREEN;
                timer_set(DURATION_GREEN);
                break;
        }

        print_state(current_state);
        pthread_mutex_unlock(&lock);
    }
}

/* --- поток ввода --- */
static void *input_thread(void *arg) {
    printf("Управление:\n");
    printf("   n — запрос пешехода (NS)\n");
    printf("   e — запрос пешехода (EW)\n");
    printf("   s — аварийный режим ВКЛ/ВЫКЛ\n");
    printf("   1 — добавить машину на X1\n");
    printf("   2 — добавить машину на X2\n");
    printf("   q — выход\n");

    while (1) {
        int c = getchar();
        if (c == EOF || c == '\n') continue;

        pthread_mutex_lock(&lock);

        switch (c) {
            case 'n': ped_req_ns = 1; break;
            case 'e': ped_req_ew = 1; break;
            case '1': X1.queue_length++; break;
            case '2': X2.queue_length++; break;
            case 's':
                emergency_mode = !emergency_mode;
                if (emergency_mode) timer_set(0);
                break;
            case 'q': exit(0);
        }

        pthread_mutex_unlock(&lock);

        char x='I';
        write(wake_pipe[1], &x, 1);
    }
}

/* --- main --- */
int main() {
    pipe(wake_pipe);

    struct sigaction sa = {0};
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = timer_handler;
    sigaction(SIGRTMIN, &sa, NULL);

    struct sigevent sev = {0};
    sev.sigev_notify = SIGEV_SIGNAL;
    sev.sigev_signo = SIGRTMIN;
    timer_create(CLOCK_REALTIME, &sev, &main_timer);

    pthread_t ctrl, in;
    pthread_create(&ctrl, NULL, controller_thread, NULL);
    pthread_create(&in,   NULL, input_thread, NULL);

    pthread_join(ctrl, NULL);
    pthread_join(in, NULL);

    return 0;
}
