#ifndef MEMALLOC_H
#define MEMALLOC_H
#include <stdint.h>
#include <stddef.h>


typedef enum {
    SPEED_EFFICIENT,
    MEMORY_EFFICIENT
} MEMALLOC_TYPE;

void *memalloc(size_t size, MEMALLOC_TYPE profile);
void *rememalloc(void *addr, size_t size);
void memory_init();
void mem_free(void *ptr);
void free_all();

#endif