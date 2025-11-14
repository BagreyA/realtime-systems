#include "mempool.h"
#include <stdlib.h>
#include <sys/mman.h>
#include <string.h>
#include <stdio.h>

pool_t* pool_create(size_t block_size, size_t block_count) {
    pool_t* pool = malloc(sizeof(pool_t));
    if (!pool) return NULL;

    pool->block_size = block_size;
    pool->block_count = block_count;

    size_t total_size = block_size * block_count;
    pool->memory = malloc(total_size);
    if (!pool->memory) { free(pool); return NULL; }

    // Запираем память
    if (mlock(pool->memory, total_size) != 0) {
        perror("mlock");
    }

    // Свободные блоки как односвязный список
    pool->free_list = pool->memory;
    for (size_t i = 0; i < block_count - 1; i++) {
        void *current = (char*)pool->memory + i * block_size;
        void *next = (char*)pool->memory + (i + 1) * block_size;
        *(void**)current = next;
    }
    *(void**)((char*)pool->memory + (block_count - 1) * block_size) = NULL;

    return pool;
}

void* pool_alloc(pool_t* pool) {
    if (!pool->free_list) return NULL; // пул исчерпан
    void *block = pool->free_list;
    pool->free_list = *(void**)block;
    return block;
}

void pool_free(pool_t* pool, void* block) {
    *(void**)block = pool->free_list;
    pool->free_list = block;
}

void pool_destroy(pool_t* pool) {
    munlock(pool->memory, pool->block_size * pool->block_count);
    free(pool->memory);
    free(pool);
}
