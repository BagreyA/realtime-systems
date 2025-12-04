#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include "common.h"

volatile sig_atomic_t timer_flag = 0;

pthread_mutex_t event_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t event_cond = PTHREAD_COND_INITIALIZER;

int pedestrian_ns = 0;
int pedestrian_ew = 0;
int emergency_mode = 0;

TrafficState state = STATE_ALL_RED;

// Обработчик сигнала таймера
void timer_handler(int sig) {
    timer_flag = 1;
    pthread_cond_signal(&event_cond);  // немедленное уведомление главного цикла
}

// Инициализация таймера
timer_t create_timer() {
    struct sigevent sev;
    sev.sigev_notify = SIGEV_SIGNAL;
    sev.sigev_signo = SIGRTMIN;
    sev.sigev_value.sival_ptr = NULL;

    timer_t timerid;
    if (timer_create(CLOCK_REALTIME, &sev, &timerid) == -1) {
        perror("timer_create");
        exit(1);
    }
    return timerid;
}

// Взвод таймера на заданное время (секунды)
void arm_timer(timer_t timerid, int seconds) {
    struct itimerspec its;
    its.it_value.tv_sec = seconds;
    its.it_value.tv_nsec = 0;
    its.it_interval.tv_sec = 0; // одноразовый
    its.it_interval.tv_nsec = 0;

    if (timer_settime(timerid, 0, &its, NULL) == -1) {
        perror("timer_settime");
        exit(1);
    }
}

// Визуализация состояния
void print_state(TrafficState st) {
    switch(st) {
        case STATE_NS_GREEN: printf("NS: GREEN, EW: RED\n"); break;
        case STATE_NS_YELLOW: printf("NS: YELLOW, EW: RED\n"); break;
        case STATE_EW_GREEN: printf("NS: RED, EW: GREEN\n"); break;
        case STATE_EW_YELLOW: printf("NS: RED, EW: YELLOW\n"); break;
        case STATE_ALL_RED: printf("ALL RED\n"); break;
        case STATE_PED_CROSS: printf("ALL RED - PEDESTRIAN WALK\n"); break;
    }
}

// FSM контроллера
void *controller_thread(void *arg) {
    timer_t timerid = create_timer();
    signal(SIGRTMIN, timer_handler);

    while(1) {
        pthread_mutex_lock(&event_mutex);
        while (!timer_flag && !emergency_mode) {
            pthread_cond_wait(&event_cond, &event_mutex);
        }
        timer_flag = 0;
        pthread_mutex_unlock(&event_mutex);

        // Проверка режима ЧС
        if (emergency_mode) {
            state = STATE_ALL_RED;
            print_state(state);
            continue; // остаемся в ALL_RED
        }

        // FSM переходы
        switch(state) {
            case STATE_ALL_RED:
                if (pedestrian_ns || pedestrian_ew) {
                    state = STATE_PED_CROSS;
                    print_state(state);
                    arm_timer(timerid, 10);
                    pedestrian_ns = pedestrian_ew = 0;
                } else {
                    state = STATE_NS_GREEN;
                    print_state(state);
                    arm_timer(timerid, 10);
                }
                break;
            case STATE_NS_GREEN:
                state = STATE_NS_YELLOW;
                print_state(state);
                arm_timer(timerid, 2);
                break;
            case STATE_NS_YELLOW:
                state = STATE_EW_GREEN;
                print_state(state);
                arm_timer(timerid, 10);
                break;
            case STATE_EW_GREEN:
                state = STATE_EW_YELLOW;
                print_state(state);
                arm_timer(timerid, 2);
                break;
            case STATE_EW_YELLOW:
                state = STATE_ALL_RED;
                print_state(state);
                arm_timer(timerid, 2);
                break;
            case STATE_PED_CROSS:
                state = STATE_ALL_RED;
                print_state(state);
                arm_timer(timerid, 2);
                break;
        }
    }
}
