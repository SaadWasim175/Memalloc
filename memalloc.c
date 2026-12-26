//whole memory structure: 
// ---> 8 bytes: pointer to current location
// ---> 8 bytes: size of block
// ===> rest of block
    // ---> ALLOCATED MEMMORY
        // ---> 8 bytes: size
        // ===> rest of memory (address given to user starts here)
// ---> last 8 bytes: address of next block

#include <stdio.h>
#include <sys/mman.h>
#include <stdint.h>

#define BLOCK_SIZE 4096
#define USABLE (BLOCK_SIZE-24)
#define HEADER_LEN (sizeof(size_t))
 
static void *root_block;
static void *current_block; 
static uintptr_t *freed_list;
static size_t freed_len = 0;
static uint32_t iterated = 1;

typedef enum {
    SPEED_EFFICIENT,
    MEMORY_EFFICIENT
} MEMALLOC_TYPE;

static void *heap_create(size_t size) {
    void *heap = mmap(
        NULL, 
        size, 
        PROT_READ | PROT_WRITE, 
        MAP_PRIVATE | MAP_ANONYMOUS,
        -1, 
        0
    );
    return heap;
}

void *memalloc(size_t size, MEMALLOC_TYPE profile);

//must always be called BEFORE using memalloc. 
void memory_init() {
    root_block = heap_create(BLOCK_SIZE);
    *(uintptr_t *)root_block = (uintptr_t)((uint8_t *)root_block + 16); //stores pointer to current place                       
    *(uintptr_t *)((uint8_t *)root_block + 8) = BLOCK_SIZE; //stores size of current block
    *(uintptr_t *)((uint8_t *)root_block + (BLOCK_SIZE - 8)) = 0; //stores address of next block
    current_block = root_block;
    freed_list = memalloc(1024, SPEED_EFFICIENT);
}
//alskdjalskjdklasjdlkajskldjalksjdlkasjldkajskldjkalskjdddddddddddddddddddddoqiwjdioqwbndqwklodnqlkwdjlqkwndqlkwndlkqwndlkqwhdoiqwpehoiqwhejqowiejhwqklenwkleqwlkdnqlwkjhdqowiedjoiwq

static void *new_block(void *heap, size_t size) {
    heap = heap_create(size);
    *(uintptr_t *)heap = (uintptr_t)((uint8_t *)heap + 16); //stores pointer to current place
    *(uintptr_t *)((uint8_t *)heap + 8) = size; //stores size of current block
    *(uintptr_t *)((uint8_t *)heap + (size - 8)) = 0; //stores address of next block

    return heap;
}
//always call init() before using 
void *memalloc(size_t size, MEMALLOC_TYPE profile) {
    //aligning to highest 8 bytes
    if (profile == SPEED_EFFICIENT) {
        
        size += HEADER_LEN;
        size = (size + (sizeof(size_t)-1)) & (~(size_t)(sizeof(size_t)-1));
        if (size == 0) {
            return NULL;
        }
        
        if (size > USABLE) {
            void *heap = 0;
            heap = new_block(heap, size + 24);
            size_t current_size = *(uintptr_t *)((uint8_t *)current_block + 8);
            *(uintptr_t *)((uint8_t *)current_block + (current_size - 8)) = (uintptr_t)heap;
            current_block = heap;
            void *addr_to_return = (*(void **)((uint8_t *)current_block));
            *(uintptr_t *)current_block += size;
            
            //same as said below
            *(uintptr_t *)((uint8_t *)addr_to_return) = size;
            return (void *)((uint8_t *)addr_to_return + HEADER_LEN);
            
        } else {
            size_t usable_space = *(uintptr_t *)((uint8_t *)current_block + 8) - 24;
            if (size <= (usable_space - ((*(uintptr_t *)current_block) - ((uintptr_t)current_block) - 16))) {
                
                void *returned_val = *(void **)current_block;
                *(uintptr_t *)current_block += size;
                
                //same as said below
                *(uintptr_t *)((uint8_t *)returned_val) = size;
                return (void *)((uint8_t *)returned_val + HEADER_LEN);
                
            } else if (size > (usable_space - ((*(uintptr_t *)current_block) - ((uintptr_t)current_block) - 16))) {
                void *heap = 0;
                heap = new_block(heap, BLOCK_SIZE);
                size_t current_size = *(uintptr_t *)((uint8_t *)current_block + 8);
                *(uintptr_t *)((uint8_t *)current_block + (current_size - 8)) = (uintptr_t)heap;
                current_block = heap;
                void *returned_val = *(void **)current_block;
                *(uintptr_t *)current_block += size;
                
                //now this just assigns the size of said sub-block to the start of the sub-block
                *(uintptr_t *)((uint8_t *)returned_val) = size;
                return (void *)((uint8_t *)returned_val + HEADER_LEN);
            }
        }
        return NULL;
    } else if (profile == MEMORY_EFFICIENT) { 
        // adding header len and then aligning
        size += HEADER_LEN;
        size = (size + (sizeof(size_t)-1)) & (~(size_t)(sizeof(size_t)-1));
        
        uint8_t found = 0;
        size_t i = 0;
        void *addr_to_return = NULL;

        while (found == 0 && i < freed_len) {
            void *addr = (void *)freed_list[i];
            size_t sub_size = *(size_t *)((uint8_t *)addr - 8);
            if (size <= sub_size) {
                //putting the last element in place of the one we wanna remove and then decrementing the length
                freed_list[i] = freed_list[freed_len - 1];
                freed_len -= 1;
                
                *(size_t *)((uint8_t *)addr - 8) = size;
                addr_to_return = addr;
            }
            i += 1;
        }

        if (addr_to_return == NULL) {
            return memalloc(size - HEADER_LEN, SPEED_EFFICIENT);
        } else {
            return addr_to_return;
        }
        
    }   
    return NULL;
}

//user calls mem_free()
    //then mem_free() calls rememalloc inside the if block
        //the if block in there then calls rememalloc.
            //the rememalloc then creates a new location at new_addr, copies values over, and then tries calling mem_free() on the old address. however at tis point in time addr is the old address for freed_list, and thus it goes into mem_free() where it goes inside the if block again and it becommes a fking recursive infinite mess 

void *rememalloc(void *addr, size_t size);

static void *private_rememalloc_for_freed_list(void *addr, size_t size) {
    //now
    size_t og_size = *(size_t *)((uint8_t *)addr - 8);

    void *new_addr = memalloc(size, SPEED_EFFICIENT);
    unsigned char *to = (unsigned char *)new_addr;
    const unsigned char *from = (const unsigned char *)addr;

    for (size_t i = 0; i < og_size; i++) {
        to[i] = from[i];
    }

    //add addr to the list taht contains freed addresses
    // mem_free(addr);

    return new_addr;
}

void mem_free(void *ptr) {
    if (freed_len >= (1024*iterated)/sizeof(uintptr_t)) {
        iterated += 1;
        uintptr_t *old_freed_list = freed_list;
        freed_list = private_rememalloc_for_freed_list(freed_list, 1024*iterated);
        freed_list[freed_len] = (uintptr_t)old_freed_list;
        freed_len += 1;
    }
    
    freed_list[freed_len] = (uintptr_t)ptr;
    freed_len += 1;
}

void *rememalloc(void *addr, size_t size) {
    //now
    size_t og_size = *(size_t *)((uint8_t *)addr - 8) - HEADER_LEN;

    void *new_addr = memalloc(size, SPEED_EFFICIENT);
    unsigned char *to = (unsigned char *)new_addr;
    const unsigned char *from = (const unsigned char *)addr;

    size_t size_to_use = size;
    if (size_to_use > og_size) {
        size_to_use = og_size;
    }

    for (size_t i = 0; i < size_to_use; i++) {
        to[i] = from[i];
    }

    //add addr to the list taht contains freed addresses
    mem_free(addr);

    return new_addr;
}

//frees EVERYTHING, so please use carefully or you will nuke everything, also i recommend using once you're done using ur memalloc'ed variables
void free_all() {
    void *now = root_block;
    size_t now_size = *(uintptr_t *)((uint8_t *)root_block + 8);
    void *next = *(void **)((uint8_t *)root_block + (now_size - 8));

    while (now != current_block) {
        //do munmap stuff here
        munmap(now, now_size);

        //now
        now = next;
        now_size = *(uintptr_t *)((uint8_t *)now + 8);
        next = *(void **)((uint8_t *)now + (now_size - 8));
    }
    if (now == current_block) {
        munmap(now, now_size);
    }
    root_block = NULL;
    current_block = NULL;
    
}