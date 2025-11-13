#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

#define MAX_RESOURCES 3

int available = MAX_RESOURCES;
pthread_mutex_t lock;
pthread_cond_t cond;

void* client(void* arg) {
    int id = *(int*)arg;

    pthread_mutex_lock(&lock);
    while (available == 0) {             // ждать пока ресурс не появится
        printf("Client %d waiting for resource...\n", id);
        pthread_cond_wait(&cond, &lock);
    }

    available--;                         // захват ресурса
    printf("Client %d acquired resource, available = %d\n", id, available);
    pthread_mutex_unlock(&lock);

    sleep(2);                            // использование ресурса

    pthread_mutex_lock(&lock);
    available++;                         // освобождение ресурса
    printf("Client %d released resource, available = %d\n", id, available);
    pthread_cond_signal(&cond);          // сигнал другим клиентам
    pthread_mutex_unlock(&lock);

    return NULL;
}

int main() {
    pthread_t clients[5];
    int ids[5];

    pthread_mutex_init(&lock, NULL);
    pthread_cond_init(&cond, NULL);

    for (int i = 0; i < 5; i++) {
        ids[i] = i + 1;
        pthread_create(&clients[i], NULL, client, &ids[i]);
    }

    for (int i = 0; i < 5; i++) {
        pthread_join(clients[i], NULL);
    }

    pthread_mutex_destroy(&lock);
    pthread_cond_destroy(&cond);

    return 0;
}
