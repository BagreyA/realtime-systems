#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>

int counter = 0;
sem_t sem;

void* increment(void* arg) {
    int id = *(int*)arg;
    for(int i = 0; i < 1000000; i++) {
        sem_wait(&sem);
        counter++;
        sem_post(&sem);

        // Вывод прогресса каждые 200000 итераций
        if (i % 200000 == 0) {
            printf("Thread %d progress: i=%d, counter=%d\n", id, i, counter);
        }
    }
    return NULL;
}

int main() {
    pthread_t t1, t2;
    int id1 = 1, id2 = 2;

    sem_init(&sem, 0, 1);

    pthread_create(&t1, NULL, increment, &id1);
    pthread_create(&t2, NULL, increment, &id2);

    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Final Counter: %d\n", counter);
    sem_destroy(&sem);
    return 0;
}
