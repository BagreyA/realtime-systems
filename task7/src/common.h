#ifndef COMMON_H
#define COMMON_H

#include <time.h>
#include <signal.h>

/* Состояния конечного автомата */
typedef enum {
    STATE_NS_GREEN,
    STATE_NS_YELLOW,
    STATE_EW_GREEN,
    STATE_EW_YELLOW,
    STATE_PED_CROSS,
    STATE_ALL_RED
} fsm_state_t;

/* Длительности фаз */
#define DURATION_GREEN 15
#define DURATION_YELLOW 8
#define DURATION_PED    15

/* Очереди перекрёстков */
typedef struct {
    int queue_length;             // текущая длина очереди
    int max_length;               // предел, после которого OVERFLOW
    struct timespec last_clear;   // время последнего очищения (когда загорелся зелёный)
} intersection_t;

#endif

