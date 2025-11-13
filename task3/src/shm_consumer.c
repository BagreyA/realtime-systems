/*
  shm_consumer.c
 
  Потребитель данных из POSIX shared memory.
 */

#include "shm_common.h"
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <semaphore.h>

int main() {
    // Открываем сегмент shared memory
    int fd = shm_open(SHM_NAME, O_RDWR, 0666);
    if (fd == -1) { perror("shm_open"); exit(1); }

    struct shm_data *shm_ptr = mmap(NULL, sizeof(struct shm_data),
                                    PROT_READ | PROT_WRITE,
                                    MAP_SHARED, fd, 0);
    if (shm_ptr == MAP_FAILED) { perror("mmap"); exit(1); }

    sem_t *sem = sem_open(SEM_NAME, 0);
    if (sem == SEM_FAILED) { perror("sem_open"); exit(1); }

    while (1) {
        sem_wait(sem); // строка должна быть НЕ закомментирована
        uint64_t counter = shm_ptr->counter;
        char msg[MSG_SIZE];
        snprintf(msg, MSG_SIZE, "%s", shm_ptr->message);
        sem_post(sem); // освобождение

        printf("Consumed: %llu, message: %s\n", (unsigned long long)counter, msg);
        usleep(300000); // 300 ms
    }

    munmap(shm_ptr, sizeof(struct shm_data));
    close(fd);
    sem_close(sem);

    return 0;
}
