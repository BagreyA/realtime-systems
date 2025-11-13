#ifndef SHM_COMMON_H
#define SHM_COMMON_H

#include <semaphore.h>
#include <stdint.h>

#define SHM_NAME "/my_shm_segment"
#define SEM_NAME "/my_shm_sem"
#define MSG_SIZE 128

struct shm_data {
    uint64_t counter;
    char message[MSG_SIZE];
};

#endif // SHM_COMMON_H
