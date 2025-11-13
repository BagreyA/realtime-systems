/*
  shm_producer.c
 
  Производитель данных в POSIX shared memory.
 
  Сначала запускаем без семафора — можно увидеть "рваные" данные.
  Потом добавляем семафор для корректной синхронизации.
 */

#include "shm_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <string.h>
#include <semaphore.h>

int main() {
    // Открываем или создаём сегмент shared memory
    int fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    if (fd == -1) { perror("shm_open"); exit(1); }

    ftruncate(fd, sizeof(struct shm_data)); // задаём размер

    struct shm_data *shm_ptr = mmap(NULL, sizeof(struct shm_data),
                                    PROT_READ | PROT_WRITE,
                                    MAP_SHARED, fd, 0);
    if (shm_ptr == MAP_FAILED) { perror("mmap"); exit(1); }

    // Создаём именованный семафор
    sem_t *sem = sem_open(SEM_NAME, O_CREAT, 0666, 1);
    if (sem == SEM_FAILED) { perror("sem_open"); exit(1); }

    uint64_t counter = 0;

    while (1) {
        sem_wait(sem); // синхронизация — строка должна быть НЕ закомментирована
        counter++;
        shm_ptr->counter = counter;
        snprintf(shm_ptr->message, MSG_SIZE, "Message %llu", (unsigned long long)counter);
        sem_post(sem); // освобождение

        printf("Produced: %llu\n", (unsigned long long)counter);
        usleep(200000); // 200 ms
    }

    munmap(shm_ptr, sizeof(struct shm_data));
    close(fd);
    sem_close(sem);
    sem_unlink(SEM_NAME);
    shm_unlink(SHM_NAME);

    return 0;
}
