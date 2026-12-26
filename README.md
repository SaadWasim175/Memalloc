# Memalloc: custom built heap allocator
Memalloc is my own personal implementation of a heap allocator. The library itself consists of 5 functions: 

```
void *memalloc(size_t size, MEMALLOC_TYPE profile);
void *rememalloc(void *addr, size_t size);
void memory_init();
void mem_free(void *ptr);
void free_all();

```
## How it works
Memalloc works by taking a large memory area (by default 4KB) from the operating system. It then divides that larger block into smaller sub-blocks, each of which contains the area that you
assigned using memalloc. The start of the larger block consists of a pointer to the first free location, this pointer gets bumped according to how much area the user requires and so forth until 
the whole block is used up.
Once the block is used up, memalloc receives another block, and puts the address of that new block at the end of the previous block, creating a sort of linked-block structure. The headers of 
the blocks also contain the size of each block (since, while the first block is always 4KB, the other blocks might vary in size depending on if the user requested a huge amount of space). 
Memalloc also aligns everything to the highest 8 bytes (for 64 bit), 4 bytes (for 32 bit), 2 bytes (for 16 bit) and so on. 

## Individual Functions

### void *memalloc(size_t size, MEMALLOC_TYPE profile)
It takes in two parameters, size and a profile. The profile is an enum that consists of 2 values, SPEED_EFFICIENT or MEMORY_EFFICIENT. SPEED_EFFICIENT tells memalloc to avoid scanning the 
freed_list (contains freed values that are inside one of the connected blocks, see mem_free() for more info) and instead attach the data right at the end of the current block. It is extremely 
fast and takes nearly O(1) time. The other profile, MEMORY_EFFICIENT, tells it to scan the freed_list and use whichever address is adequately sized. While this profile might be slightly slower,
it also helps avoid fragmentation by reusing the old space. 

### void *rememalloc(void *addr, size_t size)
It takes in a pointer, addr, that was previously allocated via memalloc, and then resizes it according to the given size. It copies over data from the old address and puts it in a new address, 
while also freeing the old space using mem_free() (see below for info on this function). It supports both shrinking and increasing size of the given pointer.

### void memory_init()
This function must always, and I mean ALWAYS, be called before you begin using memalloc. It initializes all the static variables that memalloc uses for its bookkeeping, and sets up the 
freed_list so it can be used by the mem_free() function.

### void mem_free(void *ptr)
This free function works by taking in the pointer the user passed, and then adding it to the freed_list. The freed_list is a dynamically sized list (uses my own memalloc and rememalloc for 
resizing) that contains all freed addresses. Due to how the OS works, you can't really allow small pieces of data to be made available OS-wide. It works in pages, and each page needs to be
freed, for it to work. Pages are pretty large, so I decided to go with a method which "frees" the data by making it available for reuse through the rememalloc function.

### void free_all()
Back up in the mem_free() function, I mentioned pages that need to be freed. Well, this function does exactly that, it frees EVERYTHING from memory, and not in the "add to freed_list" way 
I mentioned up above; it truly frees everything and makes the data unusable once uve called this function. One beauty of this function is that once you are done using your manually sized
variables, you can free them all, and once you need some more variables, you can re-init memory by calling the memory_init() function.
