#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

pthread_mutex_t lock;

void* low_priority(void* arg) {
    pthread_mutex_lock(&lock);
    printf("[L] Low priority thread acquired lock\n");
    sleep(5); // имитация долгой работы
    printf("[L] Low priority thread releasing lock\n");
    pthread_mutex_unlock(&lock);
    return NULL;
}

void* high_priority(void* arg) {
    sleep(1); // дать L захватить мьютекс
    printf("[H] High priority thread trying to acquire lock\n");
    pthread_mutex_lock(&lock);
    printf("[H] High priority thread acquired lock\n");
    pthread_mutex_unlock(&lock);
    return NULL;
}

void* medium_priority(void* arg) {
    printf("[M] Medium priority thread running\n");
    sleep(3); // забирает CPU
    printf("[M] Medium priority thread finished\n");
    return NULL;
}

int main() {
    pthread_t L, M, H;
    pthread_mutexattr_t attr;

    pthread_mutexattr_init(&attr);
    pthread_mutexattr_setprotocol(&attr, PTHREAD_PRIO_INHERIT); // priority inheritance
    pthread_mutex_init(&lock, &attr);

    pthread_create(&L, NULL, low_priority, NULL);
    pthread_create(&H, NULL, high_priority, NULL);
    pthread_create(&M, NULL, medium_priority, NULL);

    pthread_join(L, NULL);
    pthread_join(H, NULL);
    pthread_join(M, NULL);

    pthread_mutex_destroy(&lock);
    pthread_mutexattr_destroy(&attr);
    return 0;
}
