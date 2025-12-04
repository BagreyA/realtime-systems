#include <stdio.h>
#include <pthread.h>
#include "common.h"

extern pthread_mutex_t event_mutex;
extern pthread_cond_t event_cond;
extern int pedestrian_ns, pedestrian_ew, emergency_mode;

void *input_thread(void *arg) {
    int c;
    while(1) {
        c = getchar();
        pthread_mutex_lock(&event_mutex);
        if (c == 'n') pedestrian_ns = 1;
        else if (c == 'e') pedestrian_ew = 1;
        else if (c == 's') emergency_mode = !emergency_mode;
        pthread_cond_signal(&event_cond);
        pthread_mutex_unlock(&event_mutex);
    }
}
