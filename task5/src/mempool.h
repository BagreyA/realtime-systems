#ifndef MEMPOOL_H
#define MEMPOOL_H

#include <stddef.h>

typedef struct pool_t {
    void *memory;
    void *free_list;
    size_t block_size;
    size_t block_count;
} pool_t;

pool_t* pool_create(size_t block_size, size_t block_count);
void* pool_alloc(pool_t* pool);
void pool_free(pool_t* pool, void* block);
void pool_destroy(pool_t* pool);

#endif
